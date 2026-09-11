// dbz1 - AFS (ADX File System) parsing and mod override manager.
//
// The game stores its data in AFS containers (data_XX.afs, adx_XX.afs) and
// references entries by position. This module parses the AFS header/table so we
// can map byte ranges to entry indices, and (with mods enabled) redirect reads
// of a specific entry to a file provided by a mod -- allowing model swaps and
// move-set replacements without repacking the .afs.
//
// Format (confirmed from community docs + binary inspection):
//   offset 0: "AFS" magic (3 bytes) + 1 padding byte
//   offset 4: entry count (uint32)
//   offset 8: table of (address uint32, size uint32) -- 8 bytes per entry
//   after table: optional name/metadata block (not needed for indexing)
// Entries are aligned to 0x800 and their data lives at [address, address+size).

#include <rex/filesystem/afs.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

#include <rex/filesystem.h>
#include <rex/logging.h>

namespace rex::filesystem {

namespace {

constexpr char kAfsMagic[3] = {'A', 'F', 'S'};

// Parsed AFS index for one container file.
struct AfsFileIndex {
  std::filesystem::path host_path;
  uint32_t entry_count = 0;
  std::vector<uint64_t> entry_offsets;
  std::vector<uint64_t> entry_sizes;
};

std::mutex g_afs_index_mutex;
std::map<std::string, AfsFileIndex> g_afs_index_cache;

bool LoadAfsIndex(const std::filesystem::path& host_path, AfsFileIndex& out_index) {
  std::ifstream file(host_path, std::ios::binary);
  if (!file) {
    return false;
  }
  char magic[3];
  file.read(magic, 3);
  if (file.gcount() != 3 || std::memcmp(magic, kAfsMagic, 3) != 0) {
    return false;
  }
  file.seekg(1, std::ios::cur);  // padding byte
  uint32_t count = 0;
  file.read(reinterpret_cast<char*>(&count), 4);
  if (!file || count == 0 || count > 1u << 20) {
    return false;
  }
  out_index.host_path = host_path;
  out_index.entry_count = count;
  out_index.entry_offsets.resize(count);
  out_index.entry_sizes.resize(count);
  for (uint32_t i = 0; i < count; ++i) {
    uint32_t addr = 0, size = 0;
    file.read(reinterpret_cast<char*>(&addr), 4);
    file.read(reinterpret_cast<char*>(&size), 4);
    if (!file) {
      return false;
    }
    out_index.entry_offsets[i] = addr;
    out_index.entry_sizes[i] = size;
  }
  return true;
}

const AfsFileIndex* GetOrLoadAfsIndex(const std::filesystem::path& host_path) {
  std::lock_guard<std::mutex> lock(g_afs_index_mutex);
  const std::string key = rex::path_to_utf8(host_path);
  auto it = g_afs_index_cache.find(key);
  if (it != g_afs_index_cache.end()) {
    return &it->second;
  }
  AfsFileIndex index;
  if (LoadAfsIndex(host_path, index)) {
    auto [inserted_it, _] = g_afs_index_cache.emplace(key, std::move(index));
    return &inserted_it->second;
  }
  return nullptr;
}

}  // namespace

// Map a byte offset within the .afs to an entry index, or -1 if not inside any
// entry. Returns the entry whose [address, address+size) contains the offset.
int AfsFindEntry(const std::filesystem::path& host_path, uint64_t byte_offset,
                 uint64_t& out_entry_start, uint64_t& out_entry_size) {
  const AfsFileIndex* index = GetOrLoadAfsIndex(host_path);
  if (!index) {
    return -1;
  }
  // Binary search for the last entry whose start address <= byte_offset.
  int lo = 0, hi = int(index->entry_count) - 1, found = -1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (index->entry_offsets[mid] <= byte_offset) {
      found = mid;
      lo = mid + 1;
    } else {
      hi = mid - 1;
    }
  }
  if (found < 0) {
    return -1;
  }
  const uint64_t start = index->entry_offsets[found];
  const uint64_t size = index->entry_sizes[found];
  if (byte_offset < start + size) {
    out_entry_start = start;
    out_entry_size = size;
    return found;
  }
  return -1;
}

// Root folder where mods live. Mods live next to the project assets
// (project_root/mods), NOT next to the executable: the build output dir is
// wiped on each clean recompile. Derive the project root by walking up from the
// exe until an "assets" folder is found (same heuristic as the app).
std::filesystem::path AfsModsRoot() {
  auto exe_dir = rex::filesystem::GetExecutableFolder();
  std::filesystem::path probe = exe_dir;
  for (int depth = 0; depth < 6; ++depth) {
    if (std::filesystem::is_directory(probe / "assets")) {
      return probe / "mods";
    }
    probe = probe.parent_path();
  }
  return exe_dir / "mods";
}

namespace {

// Cache of enabled mod directories, scanned once (sorted for priority).
std::mutex g_mod_dirs_mutex;
std::vector<std::filesystem::path> g_mod_dirs_cache;
bool g_mod_dirs_scanned = false;

// A mod can be disabled in two equivalent ways:
//   1. Its folder name ends with ".disabled"  (e.g. "foo.disabled")
//   2. It contains a ".disabled" marker file   (mods/foo/.disabled)
// Normalize both so the runtime never loads a disabled folder and the
// launcher shows the real folder name once, with the correct state.
bool EndsWithDotDisabled(const std::string& name) {
  const std::string suffix = ".disabled";
  return name.size() >= suffix.size() &&
         name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::string StripDotDisabled(const std::string& name) {
  return EndsWithDotDisabled(name)
             ? name.substr(0, name.size() - std::string(".disabled").size())
             : name;
}

bool FolderHasDisabledMarker(const std::filesystem::path& dir) {
  return std::filesystem::exists(dir / ".disabled");
}

bool FolderIsDisabled(const std::filesystem::path& dir,
                      const std::string& name) {
  return EndsWithDotDisabled(name) || FolderHasDisabledMarker(dir);
}

void ScanModDirs() {
  std::lock_guard<std::mutex> lock(g_mod_dirs_mutex);
  if (g_mod_dirs_scanned) {
    return;
  }
  g_mod_dirs_cache.clear();
  const std::filesystem::path mods_root = AfsModsRoot();
  std::error_code ec;
  if (std::filesystem::is_directory(mods_root, ec)) {
    for (const auto& mod_entry : std::filesystem::directory_iterator(mods_root, ec)) {
      if (mod_entry.is_directory()) {
        const std::string name = rex::path_to_utf8(mod_entry.path().filename());
        // Disabled: ".disabled" marker file OR folder named "foo.disabled".
        // Also skip a "foo.disabled" duplicate when "foo" exists.
        if (FolderIsDisabled(mod_entry.path(), name)) {
          continue;
        }
        if (EndsWithDotDisabled(name) &&
            std::filesystem::exists(mods_root / StripDotDisabled(name))) {
          continue;
        }
        g_mod_dirs_cache.push_back(mod_entry.path());
      }
    }
  }
  std::sort(g_mod_dirs_cache.begin(), g_mod_dirs_cache.end());
  g_mod_dirs_scanned = true;
}

}  // namespace

// Per-container negative cache: if no mod provides per-entry overrides for an
// AFS container, this returns true so hot read paths can skip AFS parsing
// entirely (audio containers are streamed in many small reads; indexing each
// read causes severe lag).
namespace {
std::mutex g_afs_override_neg_cache_mutex;
std::map<std::string, bool> g_afs_override_neg_cache;
}  // namespace

bool AfsContainerHasNoEntryOverrides(const std::filesystem::path& host_path) {
  const std::string key = rex::path_to_utf8(host_path);
  {
    std::lock_guard<std::mutex> lock(g_afs_override_neg_cache_mutex);
    auto it = g_afs_override_neg_cache.find(key);
    if (it != g_afs_override_neg_cache.end()) {
      return it->second;
    }
  }
  // A container has per-entry overrides only if at least one enabled mod
  // provides a "mods/<mod>/us/<afs_filename>/" directory. This is cheap to
  // check once per container (no AFS indexing); cache the result.
  const std::string afs_name = host_path.filename().string();
  ScanModDirs();
  bool has_any_override = false;
  {
    std::lock_guard<std::mutex> lock(g_mod_dirs_mutex);
    for (const auto& mod_dir : g_mod_dirs_cache) {
      std::error_code ec;
      if (std::filesystem::is_directory(mod_dir / "us" / afs_name, ec)) {
        has_any_override = true;
        break;
      }
    }
  }
  const bool no_overrides = !has_any_override;
  {
    std::lock_guard<std::mutex> lock(g_afs_override_neg_cache_mutex);
    g_afs_override_neg_cache[key] = no_overrides;
  }
  return no_overrides;
}

// Look for a mod-provided replacement for the given AFS entry. A mod is a
// subfolder under <exe>/mods/<mod>/us/<afs_filename>/<entry_index> containing a
// replacement file, OR a plain file at <...>/<entry_index>. The first match
// (alphabetical mod order) wins. Returns true and fills out_path if found.
bool AfsFindModOverride(const std::filesystem::path& host_path, int entry_index,
                        std::filesystem::path& out_path) {
  {
    std::lock_guard<std::mutex> lock(g_afs_override_neg_cache_mutex);
    auto it = g_afs_override_neg_cache.find(rex::path_to_utf8(host_path));
    if (it != g_afs_override_neg_cache.end() && it->second) {
      return false;
    }
  }
  const std::string afs_name = host_path.filename().string();
  const std::string entry_name = std::to_string(entry_index);
  ScanModDirs();
  std::lock_guard<std::mutex> lock(g_mod_dirs_mutex);
  bool found = false;
  for (const auto& mod_dir : g_mod_dirs_cache) {
    auto candidate = mod_dir / "us" / afs_name / entry_name;
    std::error_code ec;
    if (std::filesystem::is_regular_file(candidate, ec)) {
      // Plain-file form: mods/<mod>/us/<afs>/<entry_index>
      out_path = candidate;
      found = true;
      break;
    }
    if (std::filesystem::is_directory(candidate, ec)) {
      // Folder form: mods/<mod>/us/<afs>/<entry_index>/<file>. Use the first
      // regular file inside (lexicographic order).
      for (const auto& mod_file : std::filesystem::directory_iterator(candidate, ec)) {
        if (mod_file.is_regular_file()) {
          out_path = mod_file.path();
          found = true;
          break;
        }
      }
      if (found) {
        break;
      }
    }
  }
  return found;
}

// Look for a mod-provided replacement of an ENTIRE file (not a single AFS
// entry). A mod is a subfolder under <exe>/mods/<mod>/<filename> (or the region
// subfolders mods/<mod>/us/<filename> / mods/<mod>/eu/<filename>). The first
// match (alphabetical mod order) wins. Returns true and fills out_path if found.
bool AfsFindModFileOverride(const std::filesystem::path& host_path,
                            std::filesystem::path& out_path) {
  const std::string file_name = host_path.filename().string();
  ScanModDirs();
  std::lock_guard<std::mutex> lock(g_mod_dirs_mutex);
  for (const auto& mod_dir : g_mod_dirs_cache) {
    std::error_code ec;
    // Preferred: mods/<mod>/<filename>
    auto candidate = mod_dir / file_name;
    if (std::filesystem::is_regular_file(candidate, ec)) {
      out_path = candidate;
      return true;
    }
    // Region subfolders: mods/<mod>/us/<filename> and mods/<mod>/eu/<filename>.
    candidate = mod_dir / "us" / file_name;
    if (std::filesystem::is_regular_file(candidate, ec)) {
      out_path = candidate;
      return true;
    }
    candidate = mod_dir / "eu" / file_name;
    if (std::filesystem::is_regular_file(candidate, ec)) {
      out_path = candidate;
      return true;
    }
  }
  return false;
}

// List mod folders under the mods root. Returns enabled mods first.
// Folder names ending in ".disabled" are reported with the suffix stripped.
std::vector<std::string> AfsListMods() {
  std::vector<std::string> result;
  std::error_code ec;
  const std::filesystem::path mods_root = AfsModsRoot();
  if (!std::filesystem::is_directory(mods_root, ec)) {
    return result;
  }
  std::vector<std::string> enabled, disabled;
  for (const auto& mod_entry : std::filesystem::directory_iterator(mods_root, ec)) {
    if (!mod_entry.is_directory()) {
      continue;
    }
    const std::string raw_name = rex::path_to_utf8(mod_entry.path().filename());
    // Skip duplicates: if both "foo" and "foo.disabled" exist, prefer the
    // non-suffixed entry.
    if (EndsWithDotDisabled(raw_name) &&
        std::filesystem::exists(mods_root / StripDotDisabled(raw_name))) {
      continue;
    }
    const std::string name = StripDotDisabled(raw_name);
    if (FolderIsDisabled(mod_entry.path(), raw_name)) {
      disabled.push_back(name);
    } else {
      enabled.push_back(name);
    }
  }
  std::sort(enabled.begin(), enabled.end());
  std::sort(disabled.begin(), disabled.end());
  result.insert(result.end(), enabled.begin(), enabled.end());
  result.insert(result.end(), disabled.begin(), disabled.end());
  return result;
}

void AfsSetModEnabled(const std::string& mod_name, bool enable) {
  const std::filesystem::path mods_root = AfsModsRoot();
  const std::filesystem::path mod_dir = mods_root / mod_name;
  const std::filesystem::path marker = mod_dir / ".disabled";
  std::error_code ec;
  if (enable) {
    std::filesystem::remove(marker, ec);
    // Also restore a folder that had been renamed "foo.disabled".
    const std::filesystem::path suffixed = mods_root / (mod_name + ".disabled");
    if (!std::filesystem::exists(mod_dir) &&
        std::filesystem::exists(suffixed)) {
      std::filesystem::rename(suffixed, mod_dir, ec);
    }
  } else {
    std::filesystem::create_directories(mod_dir, ec);
    std::ofstream marker_file(marker);
    marker_file << "disabled\n";
  }
  // Force a rescan on next lookup.
  {
    std::lock_guard<std::mutex> lock(g_mod_dirs_mutex);
    g_mod_dirs_scanned = false;
  }
}

void AfsResetModCache() {
  // Force rescan: clear index cache and mod cache so the next file open /
  // launcher refresh picks up new mods and enable/disable changes.
  {
    std::lock_guard<std::mutex> lock(g_mod_dirs_mutex);
    g_mod_dirs_scanned = false;
    g_mod_dirs_cache.clear();
  }
  {
    std::lock_guard<std::mutex> lock(g_afs_index_mutex);
    g_afs_index_cache.clear();
  }
}

// Map an EUR (PAL) asset filename to the name the game expects. The game's
// language filename for English is "data_us.afs" in the US layout but
// "data_en.afs" in the EUR (PAL) layout; all other language files keep their
// names (data_fr, data_sp, data_ge, data_it, data_yah, adx_jp). Returns the
// presented name, or the original if no mapping applies.
std::string AfsRegionFileName(const std::string& region, const std::string& real_name) {
  if (region != "eur") {
    return real_name;
  }
  if (real_name == "data_en.afs") {
    return "data_us.afs";
  }
  return real_name;
}

}  // namespace rex::filesystem
