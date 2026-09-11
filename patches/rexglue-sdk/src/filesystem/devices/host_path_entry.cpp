/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2020 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <rex/filesystem/devices/host_path_entry.h>
#include <rex/filesystem/devices/host_path_file.h>

#include <rex/filesystem.h>
#include <rex/filesystem/device.h>
#include <rex/filesystem/devices/host_path_device.h>
#include <rex/filesystem/afs.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/math.h>
#include <rex/memory/mapped_memory.h>

#include <spdlog/sinks/basic_file_sink.h>

#include <string>

// dbz1_region is defined in src/system/dbz1_region_flag.cpp (shared storage).
REXCVAR_DECLARE(std::string, dbz1_region);
#include <rex/string.h>

namespace rex::filesystem {

// The filesystem's spdlog category logger lives in the shared rexruntime
// registry, which is configured without a file sink (the app's own logging
// copy owns that). Attach a file sink so REXFS_* messages land in a dedicated
// diagnostic file we can inspect after a run.
static void RexDiagInstallFsFileSink() {
  static bool installed = false;
  if (installed) {
    return;
  }
  auto* fs_logger = rex::GetLoggerRaw(rex::log::fs());
  if (!fs_logger) {
    return;
  }
  installed = true;
  try {
    auto file_path = (rex::filesystem::GetExecutableFolder() / "dbz1_fs_spdlog.log").string();
    auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(file_path, false);
    file_sink->set_level(spdlog::level::trace);
    file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
    fs_logger->sinks().push_back(file_sink);
    fs_logger->set_level(spdlog::level::trace);
  } catch (const std::exception&) {
  }
}

HostPathEntry::HostPathEntry(Device* device, Entry* parent, const std::string_view path,
                             const std::filesystem::path& host_path)
    : Entry(device, parent, path), host_path_(host_path) {}

HostPathEntry::~HostPathEntry() = default;

HostPathEntry* HostPathEntry::Create(Device* device, Entry* parent,
                                     const std::filesystem::path& full_path,
                                     rex::filesystem::FileInfo file_info) {
  // Present the region-mapped name (EUR files appear under the names the game
  // expects, e.g. data_en.afs as data_us.afs) while keeping the real host path
  // for opening data.
  std::string presented_name = rex::path_to_utf8(file_info.name);
  std::string region = REXCVAR_GET(dbz1_region);
  if (!region.empty() && region != "us") {
    presented_name = AfsRegionFileName(region, presented_name);
  }
  return CreateWithName(device, parent, full_path, file_info, presented_name);
}

HostPathEntry* HostPathEntry::CreateWithName(Device* device, Entry* parent,
                                             const std::filesystem::path& full_path,
                                             rex::filesystem::FileInfo file_info,
                                             const std::string& presented_name) {
  auto path = rex::string::utf8_join_guest_paths(parent->path(), presented_name);
  auto entry = new HostPathEntry(device, parent, path, full_path);

  entry->create_timestamp_ = file_info.create_timestamp;
  entry->access_timestamp_ = file_info.access_timestamp;
  entry->write_timestamp_ = file_info.write_timestamp;
  if (file_info.type == rex::filesystem::FileInfo::Type::kDirectory) {
    entry->attributes_ = kFileAttributeDirectory;
  } else {
    entry->attributes_ = kFileAttributeNormal;
    if (device->is_read_only()) {
      entry->attributes_ |= kFileAttributeReadOnly;
    }
    entry->size_ = file_info.total_size;
    entry->allocation_size_ = rex::round_up(file_info.total_size, device->bytes_per_sector());
  }
  return entry;
}

X_STATUS HostPathEntry::Open(uint32_t desired_access, File** out_file) {
  RexDiagInstallFsFileSink();
  if (is_read_only() &&
      (desired_access & (FileAccess::kFileWriteData | FileAccess::kFileAppendData))) {
    REXFS_ERROR("Attempting to open file for write access on read-only device");
    return X_STATUS_ACCESS_DENIED;
  }

  // Region naming + audio resolution happens in the VFS (VirtualFileSystem::
  // OpenFile), which maps the hardcoded adx_us.afs / data_us.afs names to the
  // EUR pack (adx_jp.afs / data_en.afs) when the region is eur and presents the
  // entry under the region-appropriate name. Do NOT re-map here: a second
  // redirect makes the game misindex the audio pack (see docs section 7).

  std::filesystem::path open_path = host_path_;

  // Mod override (whole file): if a mod provides a full replacement for this
  // file (mods/<mod>/<filename>), open the mod's file instead. This is how
  // fan-made packs (e.g. Japanese audio as adx_us.afs) are applied.
  {
    std::filesystem::path mod_path;
    if (AfsFindModFileOverride(open_path, mod_path)) {
      open_path = mod_path;
    }
  }

  auto file_handle = rex::filesystem::FileHandle::OpenExisting(
      open_path, desired_access, static_cast<HostPathDevice*>(device_)->allow_share_delete());
  if (!file_handle) {
    REXFS_ERROR("Open FAILED: guest={} host={}", path(), rex::path_to_utf8(open_path));
    // TODO(benvanik): pick correct response.
    return X_STATUS_NO_SUCH_FILE;
  }
  REXFS_TRACE("Open OK: guest={} host={}", path(), rex::path_to_utf8(open_path));
  *out_file = new HostPathFile(desired_access, this, std::move(file_handle), host_path_);
  return X_STATUS_SUCCESS;
}

std::unique_ptr<memory::MappedMemory> HostPathEntry::OpenMapped(memory::MappedMemory::Mode mode,
                                                                size_t offset, size_t length) {
  return memory::MappedMemory::Open(host_path_, mode, offset, length);
}

bool HostPathEntry::Truncate() {
  if (is_read_only() || (attributes_ & kFileAttributeDirectory)) {
    return false;
  }
  auto file = rex::filesystem::OpenFile(host_path_, "wb");
  if (!file) {
    return false;
  }
  fclose(file);
  size_ = 0;
  allocation_size_ = 0;
  return true;
}

std::unique_ptr<Entry> HostPathEntry::CreateEntryInternal(const std::string_view name,
                                                          uint32_t attributes) {
  auto full_path = host_path_ / rex::to_path(name);
  if (attributes & kFileAttributeDirectory) {
    if (!std::filesystem::create_directories(full_path)) {
      return nullptr;
    }
  } else {
    auto file = rex::filesystem::OpenFile(full_path, "wb");
    if (!file) {
      return nullptr;
    }
    fclose(file);
  }
  rex::filesystem::FileInfo file_info;
  if (!rex::filesystem::GetInfo(full_path, &file_info)) {
    return nullptr;
  }
  return std::unique_ptr<Entry>(HostPathEntry::Create(device_, this, full_path, file_info));
}

bool HostPathEntry::DeleteEntryInternal(Entry* entry) {
  auto full_path = host_path_ / rex::to_path(entry->name());
  std::error_code ec;  // avoid exception on remove/remove_all failure
  if (entry->attributes() & kFileAttributeDirectory) {
    // Delete entire directory and contents.
    auto removed = std::filesystem::remove_all(full_path, ec);
    return removed >= 1 && removed != static_cast<std::uintmax_t>(-1);
  } else {
    // Delete file.
    return !std::filesystem::is_directory(full_path) && std::filesystem::remove(full_path, ec);
  }
}

X_STATUS HostPathEntry::RenameEntryInternal(const std::vector<std::string_view>& path_parts) {
  auto new_host_path = static_cast<HostPathDevice*>(device_)->host_path();
  for (const auto& path_part : path_parts) {
    new_host_path /= rex::to_path(path_part);
  }

  std::error_code ec;
  std::filesystem::rename(host_path_, new_host_path, ec);
  if (ec) {
    REXFS_ERROR("RenameEntryInternal: failed to rename '{}' to '{}': {}",
                rex::path_to_utf8(host_path_), rex::path_to_utf8(new_host_path), ec.message());
    return X_STATUS_ACCESS_DENIED;
  }

  host_path_ = new_host_path;
  return X_STATUS_SUCCESS;
}

void HostPathEntry::update() {
  rex::filesystem::FileInfo file_info;
  if (!rex::filesystem::GetInfo(host_path_, &file_info)) {
    return;
  }
  if (file_info.type == rex::filesystem::FileInfo::Type::kFile) {
    size_ = file_info.total_size;
    allocation_size_ = rex::round_up(file_info.total_size, device()->bytes_per_sector());
  }
}

bool HostPathEntry::SetAttributes(uint64_t attributes) {
  if (device_->is_read_only()) {
    return false;
  }
  attributes_ = static_cast<uint32_t>(attributes);
  return true;
}

bool HostPathEntry::SetCreateTimestamp(uint64_t timestamp) {
  if (device_->is_read_only()) {
    return false;
  }
  create_timestamp_ = timestamp;
  return true;
}

bool HostPathEntry::SetAccessTimestamp(uint64_t timestamp) {
  if (device_->is_read_only()) {
    return false;
  }
  access_timestamp_ = timestamp;
  return true;
}

bool HostPathEntry::SetWriteTimestamp(uint64_t timestamp) {
  if (device_->is_read_only()) {
    return false;
  }
  write_timestamp_ = timestamp;
  return true;
}

}  // namespace rex::filesystem
