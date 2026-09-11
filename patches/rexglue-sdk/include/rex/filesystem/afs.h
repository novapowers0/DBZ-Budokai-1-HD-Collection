#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace rex::filesystem {

// Find the AFS entry containing the given byte offset. Returns the entry index
// (0-based) or -1 if the file is not an AFS / the offset is not inside an entry.
// On success fills out_entry_start/out_entry_size with the entry's data range.
int AfsFindEntry(const std::filesystem::path& host_path, uint64_t byte_offset,
                 uint64_t& out_entry_start, uint64_t& out_entry_size);

// Root folder where mods live (next to the executable, "mods").
std::filesystem::path AfsModsRoot();

// Look for a mod-provided replacement for the given AFS entry. A mod is a
// subfolder under <exe>/mods/<mod>/us/<afs_filename>/<entry_index>. Returns true
// and fills out_path if a replacement exists.
bool AfsFindModOverride(const std::filesystem::path& host_path, int entry_index,
                        std::filesystem::path& out_path);

// Returns true once we've confirmed that no enabled mod provides per-entry
// overrides for the given AFS container. Hot read paths use this to skip AFS
// indexing entirely for containers with no mods (e.g. streamed audio).
bool AfsContainerHasNoEntryOverrides(const std::filesystem::path& host_path);

// Look for a mod-provided replacement of an ENTIRE file (e.g. adx_us.afs).
// A mod is a subfolder under <exe>/mods/<mod>/us/<filename>. Returns true and
// fills out_path if a replacement exists.
bool AfsFindModFileOverride(const std::filesystem::path& host_path,
                            std::filesystem::path& out_path);

// List mod folders under the mods root. Returns mod folder names; enabled ones
// first. Rescans the directory (used by the launcher UI).
std::vector<std::string> AfsListMods();

// Reset the mod cache so the next lookup rescans the mods folder (used by the
// launcher to refresh enable/disable without restarting the app).
void AfsResetModCache();

// Enable (enable=true) or disable a mod by name via a ".disabled" marker file.
void AfsSetModEnabled(const std::string& mod_name, bool enable);

// Map an EUR (PAL) asset filename to the US-style name the game expects. When
// running the EUR asset layout, the game looks for US names; this returns the
// name to present for a given real file. Returns the input if no mapping.
std::string AfsRegionFileName(const std::string& region, const std::string& real_name);

}  // namespace rex::filesystem
