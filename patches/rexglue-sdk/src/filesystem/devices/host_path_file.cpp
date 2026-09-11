/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2013 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <rex/filesystem/devices/host_path_entry.h>
#include <rex/filesystem/devices/host_path_file.h>
#include <rex/filesystem/afs.h>
#include <rex/cvar.h>
#include <rex/logging.h>

#include <fstream>
#include <map>
#include <mutex>
#include <set>

// dbz1 - Diagnostic flag (defined in rexruntime.dll) used to trace AFS reads
// for identifying which entries a character/menu loads.
REXCVAR_DECLARE(bool, dbz1_diag_logging);

namespace rex::filesystem {

HostPathFile::HostPathFile(uint32_t file_access, HostPathEntry* entry,
                           std::unique_ptr<rex::filesystem::FileHandle> file_handle,
                           const std::filesystem::path& host_path)
    : File(file_access, entry),
      file_handle_(std::move(file_handle)),
      afs_container_path_(host_path) {}

HostPathFile::~HostPathFile() = default;

void HostPathFile::Destroy() {
  delete this;
}

bool HostPathFile::ResolveEntryOverride(size_t byte_offset,
                                        rex::filesystem::FileHandle*& out_handle,
                                        size_t& out_relative_offset) {
  if (afs_container_path_.extension().string() != ".afs") {
    return false;
  }
  // Negative cache: if we've confirmed no enabled mod provides per-entry
  // overrides for this container, skip AFS indexing entirely (streamed audio
  // reads this path many times per frame).
  if (AfsContainerHasNoEntryOverrides(afs_container_path_)) {
    return false;
  }
  uint64_t entry_start = 0, entry_size = 0;
  int entry_index = AfsFindEntry(afs_container_path_, byte_offset, entry_start, entry_size);
  if (entry_index < 0) {
    // Header/table region, or read outside any entry - read the real file.
    return false;
  }
  std::filesystem::path override_path;
  if (!AfsFindModOverride(afs_container_path_, entry_index, override_path)) {
    return false;
  }
  REXFS_TRACE("AFS entry override: {} entry={} offset={} -> {}",
              rex::path_to_utf8(afs_container_path_.filename()), entry_index, byte_offset,
              rex::path_to_utf8(override_path));
  // Cache the handle so per-entry reads (possibly many small ones) don't
  // re-open the override file each time.
  auto it = afs_override_paths_.find(entry_index);
  if (it == afs_override_paths_.end() || it->second != override_path) {
    afs_override_handles_[entry_index] = rex::filesystem::FileHandle::OpenExisting(
        override_path, FileAccess::kGenericRead, true);
    afs_override_paths_[entry_index] = override_path;
  }
  rex::filesystem::FileHandle* override_handle = afs_override_handles_[entry_index].get();
  if (!override_handle) {
    return false;
  }
  out_handle = override_handle;
  out_relative_offset = byte_offset - entry_start;
  return true;
}

X_STATUS HostPathFile::ReadSync(std::span<uint8_t> buffer, size_t byte_offset,
                                size_t* out_bytes_read) {
  if (!(file_access_ & (FileAccess::kGenericRead | FileAccess::kFileReadData))) {
    return X_STATUS_ACCESS_DENIED;
  }

  // dbz1 - Character-bin trace: log which entries of the data AFS are being
  // read so we can map a character to its bins. Deduplicated per entry (each
  // entry logged once per session) to avoid spamming; only for data_*.afs.
  {
    static std::mutex g_trace_mutex;
    static std::map<std::string, std::set<int>> g_traced_entries;
    const std::string& afs_filename = afs_container_path_.filename().string();
    if (afs_filename.rfind("data_", 0) == 0 && afs_container_path_.extension() == ".afs") {
      uint64_t entry_start = 0, entry_size = 0;
      int entry_index = AfsFindEntry(afs_container_path_, byte_offset, entry_start, entry_size);
      if (entry_index >= 0) {
        const std::string key = afs_filename;
        std::lock_guard<std::mutex> lock(g_trace_mutex);
        if (g_traced_entries[key].insert(entry_index).second) {
          REXLOG_INFO("AFS BIN READ: {} entry={} entrySize={}", key, entry_index, entry_size);
        }
      }
    }
  }

  // dbz1 - AFS per-entry mod override: if a mod replaces the entry containing
  // this read, serve the bytes from the mod's file (entry-relative offset)
  // instead of the container. Falls back to the real file otherwise.
  rex::filesystem::FileHandle* override_handle = nullptr;
  size_t override_relative_offset = 0;
  if (ResolveEntryOverride(byte_offset, override_handle, override_relative_offset)) {
    if (override_handle->Read(override_relative_offset, buffer.data(), buffer.size(),
                              out_bytes_read)) {
      return X_STATUS_SUCCESS;
    }
    // Override file shorter than requested: report EOF for the remainder.
    *out_bytes_read = 0;
    return X_STATUS_END_OF_FILE;
  }

  if (file_handle_->Read(byte_offset, buffer.data(), buffer.size(), out_bytes_read)) {
    return X_STATUS_SUCCESS;
  } else {
    return X_STATUS_END_OF_FILE;
  }
}

X_STATUS HostPathFile::WriteSync(std::span<const uint8_t> buffer, size_t byte_offset,
                                 size_t* out_bytes_written) {
  if (!(file_access_ &
        (FileAccess::kGenericWrite | FileAccess::kFileWriteData | FileAccess::kFileAppendData))) {
    return X_STATUS_ACCESS_DENIED;
  }

  if (file_handle_->Write(byte_offset, buffer.data(), buffer.size(), out_bytes_written)) {
    return X_STATUS_SUCCESS;
  } else {
    return X_STATUS_END_OF_FILE;
  }
}

X_STATUS HostPathFile::SetLength(size_t length) {
  if (!(file_access_ & (FileAccess::kGenericWrite | FileAccess::kFileWriteData))) {
    return X_STATUS_ACCESS_DENIED;
  }

  if (file_handle_->SetLength(length)) {
    return X_STATUS_SUCCESS;
  } else {
    return X_STATUS_END_OF_FILE;
  }
}

}  // namespace rex::filesystem
