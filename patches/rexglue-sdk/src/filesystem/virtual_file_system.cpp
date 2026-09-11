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

#include <rex/filesystem/vfs.h>
#include <rex/logging.h>
#include <rex/string.h>

#include <rex/cvar.h>
#include <rex/filesystem/afs.h>
#include <rex/filesystem/devices/host_path_entry.h>

#include <string_view>

// dbz1_region is defined in src/system/dbz1_region_flag.cpp (shared storage).
REXCVAR_DECLARE(std::string, dbz1_region);

REXCVAR_DEFINE_BOOL(allow_game_relative_writes, false, "Filesystem",
                    "Not useful to non-developers. Allows code to write to paths "
                    "relative to game://. Used for "
                    "generating test data to compare with original hardware.");

namespace rex::filesystem {

VirtualFileSystem::VirtualFileSystem() {}

VirtualFileSystem::~VirtualFileSystem() {
  // Delete all devices.
  // This will explode if anyone is still using data from them.
  devices_.clear();
  symlinks_.clear();
}

bool VirtualFileSystem::RegisterDevice(std::unique_ptr<Device> device) {
  auto global_lock = global_critical_region_.Acquire();
  devices_.emplace_back(std::move(device));
  return true;
}

bool VirtualFileSystem::UnregisterDevice(const std::string_view path) {
  auto global_lock = global_critical_region_.Acquire();
  for (auto it = devices_.begin(); it != devices_.end(); ++it) {
    if ((*it)->mount_path() == path) {
      REXFS_DEBUG("Unregistered device: {}", (*it)->mount_path());
      devices_.erase(it);
      return true;
    }
  }
  return false;
}

bool VirtualFileSystem::RegisterSymbolicLink(const std::string_view path,
                                             const std::string_view target) {
  auto global_lock = global_critical_region_.Acquire();
  symlinks_.insert({std::string(path), std::string(target)});
  REXFS_DEBUG("Registered symbolic link: {} => {}", path, target);

  return true;
}

bool VirtualFileSystem::UnregisterSymbolicLink(const std::string_view path) {
  auto global_lock = global_critical_region_.Acquire();
  auto it = std::find_if(symlinks_.cbegin(), symlinks_.cend(), [&](const auto& s) {
    return rex::string::utf8_equal_case(path, s.first);
  });
  if (it == symlinks_.end()) {
    return false;
  }
  REXFS_DEBUG("Unregistered symbolic link: {} => {}", it->first, it->second);

  symlinks_.erase(it);
  return true;
}

bool VirtualFileSystem::FindSymbolicLink(const std::string_view path, std::string& target) {
  auto it = std::find_if(symlinks_.cbegin(), symlinks_.cend(), [&](const auto& s) {
    return rex::string::utf8_starts_with_case(path, s.first);
  });
  if (it == symlinks_.cend()) {
    return false;
  }
  target = (*it).second;
  return true;
}

bool VirtualFileSystem::ResolveSymbolicLink(const std::string_view path, std::string& result) {
  result = path;
  bool was_resolved = false;
  while (true) {
    auto it = std::find_if(symlinks_.cbegin(), symlinks_.cend(), [&](const auto& s) {
      return rex::string::utf8_starts_with_case(result, s.first);
    });
    if (it == symlinks_.cend()) {
      break;
    }
    // Found symlink!
    auto target_path = (*it).second;
    auto relative_path = result.substr((*it).first.size());
    result = target_path + relative_path;
    was_resolved = true;
  }
  return was_resolved;
}

Entry* VirtualFileSystem::ResolvePath(const std::string_view path) {
  auto global_lock = global_critical_region_.Acquire();

  // Resolve relative paths
  auto normalized_path(rex::string::utf8_canonicalize_guest_path(path));

  // Resolve symlinks.
  std::string resolved_path;
  bool had_symlink = ResolveSymbolicLink(normalized_path, resolved_path);
  if (had_symlink) {
    normalized_path = resolved_path;
  }

  // Find the device with the longest matching mount path, so a more specific
  // device (e.g. game:\us overridden for a different region) wins over the
  // general game:\ mount.
  auto it = std::max_element(devices_.cbegin(), devices_.cend(), [&](const auto& a, const auto& b) {
    const bool a_match = rex::string::utf8_starts_with_case(normalized_path, a->mount_path());
    const bool b_match = rex::string::utf8_starts_with_case(normalized_path, b->mount_path());
    if (a_match != b_match) {
      return !a_match;  // a_match should sort after non-matches.
    }
    return a->mount_path().size() < b->mount_path().size();
  });
  if (it == devices_.cend() ||
      !rex::string::utf8_starts_with_case(normalized_path, (*it)->mount_path())) {
    REXFS_WARN("VFS: '{}' -> [no device]", path);
    // Supress logging the error for ShaderDumpxe:\CompareBackEnds as this is
    // not an actual problem nor something we care about.
    if (path != "ShaderDumpxe:\\CompareBackEnds") {
      REXFS_ERROR("ResolvePath({}) failed - device not found", path);
    }
    return nullptr;
  }

  const auto& device = *it;
  auto relative_path = normalized_path.substr(device->mount_path().size());
  auto* entry = device->ResolvePath(relative_path);

  if (entry) {
    if (had_symlink) {
      REXFS_TRACE("VFS resolved '{}' via symlink '{}' on device '{}' -> '{}'", path,
                  normalized_path, device->mount_path(), entry->absolute_path());
    } else {
      REXFS_TRACE("VFS resolved '{}' on device '{}' -> '{}'", path, device->mount_path(),
                  entry->absolute_path());
    }
  } else {
    if (had_symlink) {
      REXFS_DEBUG("VFS: entry not found for '{}' (via symlink '{}') on device '{}'", path,
                  normalized_path, device->mount_path());
    } else {
      REXFS_DEBUG("VFS: entry not found for '{}' on device '{}'", path, device->mount_path());
    }
  }

  return entry;
}

Entry* VirtualFileSystem::CreatePath(const std::string_view path, uint32_t attributes) {
  // Create all required directories recursively.
  auto path_parts = rex::string::utf8_split_path(path);
  if (path_parts.empty()) {
    return nullptr;
  }
  auto partial_path = std::string(path_parts[0]);
  auto partial_entry = ResolvePath(partial_path);
  if (!partial_entry) {
    return nullptr;
  }
  auto parent_entry = partial_entry;
  for (size_t i = 1; i < path_parts.size() - 1; ++i) {
    partial_path = rex::string::utf8_join_guest_paths(partial_path, path_parts[i]);
    auto child_entry = ResolvePath(partial_path);
    if (!child_entry) {
      child_entry = parent_entry->CreateEntry(path_parts[i], kFileAttributeDirectory);
    }
    if (!child_entry) {
      return nullptr;
    }
    parent_entry = child_entry;
  }
  return parent_entry->CreateEntry(path_parts[path_parts.size() - 1], attributes);
}

bool VirtualFileSystem::DeletePath(const std::string_view path) {
  auto entry = ResolvePath(path);
  if (!entry) {
    return false;
  }
  auto parent = entry->parent();
  if (!parent) {
    // Can't delete root.
    return false;
  }
  return parent->Delete(entry);
}

X_STATUS VirtualFileSystem::OpenFile(Entry* root_entry, const std::string_view path,
                                     FileDisposition creation_disposition, uint32_t desired_access,
                                     bool is_directory, bool is_non_directory, File** out_file,
                                     FileAction* out_action) {
  REXFS_TRACE("VFS OpenFile: path='{}' is_dir={}", path, is_directory);
  // TODO(gibbed): should 'is_directory' remain as a bool or should it be
  // flipped to a generic FileAttributeFlags?

  // Cleanup access.
  if (desired_access & FileAccess::kGenericRead) {
    desired_access |= FileAccess::kFileReadData;
  }
  if (desired_access & FileAccess::kGenericWrite) {
    desired_access |= FileAccess::kFileWriteData;
  }
  if (desired_access & FileAccess::kGenericAll) {
    desired_access |= FileAccess::kFileReadData | FileAccess::kFileWriteData;
  }

  // Lookup host device/parent path.
  // If no device or parent, fail.
  Entry* parent_entry = nullptr;
  Entry* entry = nullptr;

  auto base_path = rex::string::utf8_find_base_guest_path(path);
  if (is_directory) {
    // Directories must resolve through the longest-matching mount. Splitting
    // base+name would resolve the parent (D:\) on the base device and then
    // GetChild("us") there, which enumerates assets\us instead of the region
    // device's assets\eur when a region override is mounted. Resolving the full
    // path lets the region device (game:\us -> assets\<region>) win.
    entry = !root_entry ? ResolvePath(path) : root_entry->ResolvePath(path);
  } else if (!base_path.empty()) {
    parent_entry = !root_entry ? ResolvePath(base_path) : root_entry->ResolvePath(base_path);
    if (!parent_entry) {
      *out_action = FileAction::kDoesNotExist;
      return X_STATUS_NO_SUCH_FILE;
    }

    auto file_name = rex::string::utf8_find_name_from_guest_path(path);
    entry = parent_entry->GetChild(file_name);

    // Region naming override + whole-file mod override. The game hardcodes
    // US-style asset filenames (data_us.afs, adx_us.afs) regardless of region,
    // while the EUR layout ships data_en.afs / adx_jp.afs. Resolve the region
    // mapping FIRST so a mod replaces the region-appropriate file: EUR must pick
    // the mod's adx_jp.afs, US the mod's adx_us.afs (og_music ships both).
    //
    // AUDIO (adx_us.afs) for EUR: the EUR audio pack (adx_jp.afs) has its tracks
    // in a different internal order than the US pack (1541 entries). The engine
    // indexes audio tracks by position calibrated to the US layout, so the EUR
    // pack plays mismatched tracks (menu music = noise). Keep using the US audio
    // pack for EUR so audio always plays correctly; only text/language files
    // (data_*.afs) come from the EUR layout.
    if (!entry && !is_directory) {
      if (auto* host_parent = dynamic_cast<HostPathEntry*>(parent_entry)) {
        std::string real_name = file_name;
        std::filesystem::path real_file;
        if (REXCVAR_GET(dbz1_region) == "eu") {
          if (file_name == "data_us.afs") {
            real_name = "data_en.afs";
            real_file = host_parent->host_path() / rex::to_path(real_name);
          } else if (file_name == "adx_us.afs") {
            // Present as adx_us.afs (the engine's expected name/layout) but read
            // the US pack (assets/us/adx_us.afs), which the engine indexes fine.
            real_name = "adx_us.afs";
            real_file = host_parent->host_path().parent_path() / "us" / "adx_us.afs";
          }
        } else {
          real_file = host_parent->host_path() / rex::to_path(real_name);
        }

        std::filesystem::path open_file = real_file;
        std::filesystem::path mod_path;
        if (AfsFindModFileOverride(real_file, mod_path)) {
          open_file = mod_path;
          REXFS_INFO("VFS mod override resolved: {} -> {}", path, rex::path_to_utf8(mod_path));
        }

        // Reuse an existing entry that already presents this real file under its
        // region name (e.g. the natural assets/<region>/adx_jp.afs entry, or a
        // synthetic entry created for the mod file). This avoids duplicating the
        // entry on repeated opens while keeping the presented name the one the
        // game uses to interpret the AFS layout (adx_jp.afs for EUR).
        for (auto& child : host_parent->children_) {
          auto* host_child = dynamic_cast<HostPathEntry*>(child.get());
          if (host_child && host_child->name() == real_name &&
              host_child->host_path() == open_file) {
            entry = host_child;
            break;
          }
        }

        if (!entry && std::filesystem::is_regular_file(open_file)) {
          rex::filesystem::FileInfo fi;
          if (rex::filesystem::GetInfo(open_file, &fi)) {
            // Present the entry under the region-appropriate file name (not the
            // name the game requested): the game indexes the AFS audio pack by
            // its filename, so adx_us.afs must resolve to an entry presented as
            // adx_jp.afs for EUR, otherwise the JP pack is misindexed.
            auto* new_entry = HostPathEntry::CreateWithName(
                parent_entry->device(), parent_entry, open_file, fi, real_name);
            host_parent->children_.push_back(std::unique_ptr<Entry>(new_entry));
            entry = new_entry;
            REXFS_INFO("VFS resolved missing entry {} -> {}", path, rex::path_to_utf8(open_file));
          }
        }
      }
    }
  } else {
    entry = !root_entry ? ResolvePath(path) : root_entry->GetChild(path);
  }

  if (entry) {
    if (entry->attributes() & kFileAttributeDirectory && is_non_directory) {
      return X_STATUS_FILE_IS_A_DIRECTORY;
    }

    // If the cached entry does not exist on host anymore, invalidate it. Use the
    // entry's own host path when it is a HostPathEntry (its presented name may
    // differ from the on-disk file, e.g. EUR's adx_us.afs -> adx_jp.afs, so
    // deriving the path from parent + name would wrongly report it missing).
    if (parent_entry) {
      const auto* host_entry = dynamic_cast<const HostPathEntry*>(entry);
      if (host_entry) {
        if (!std::filesystem::exists(host_entry->host_path())) {
          entry->Delete();
          entry = nullptr;
        }
      } else {
        const auto* host_path_entry = dynamic_cast<const HostPathEntry*>(parent_entry);
        if (host_path_entry) {
          const auto file_path = host_path_entry->host_path() / rex::to_path(entry->name());
          if (!std::filesystem::exists(file_path)) {
            entry->Delete();
            entry = nullptr;
          }
        }
      }
    }
  }

  // Check if exists (if we need it to), or that it doesn't (if it shouldn't).
  switch (creation_disposition) {
    case FileDisposition::kOpen:
    case FileDisposition::kOverwrite:
      // Must exist.
      if (!entry) {
        *out_action = FileAction::kDoesNotExist;
        return X_STATUS_NO_SUCH_FILE;
      }
      break;
    case FileDisposition::kCreate:
      // Must not exist.
      if (entry) {
        *out_action = FileAction::kExists;
        return X_STATUS_OBJECT_NAME_COLLISION;
      }
      break;
    default:
      // Either way, ok.
      break;
  }

  // Verify permissions.
  bool wants_write =
      desired_access & FileAccess::kFileWriteData || desired_access & FileAccess::kFileAppendData;
  if (wants_write &&
      ((parent_entry && parent_entry->is_read_only()) || (entry && entry->is_read_only()))) {
    // Match Xenia behavior: downgrade to read access instead of failing.
    REXFS_WARN("Attempted to open read-only file/dir for write: {}", path);
    desired_access = FileAccess::kGenericRead | FileAccess::kFileReadData;
  }

  bool created = false;
  if (!entry) {
    // Remember that we are creating this new, instead of replacing.
    created = true;
    *out_action = FileAction::kCreated;
  } else {
    // May need to delete, if it exists.
    switch (creation_disposition) {
      case FileDisposition::kCreate:
        // Shouldn't be possible to hit this.
        assert_always();
        return X_STATUS_ACCESS_DENIED;
      case FileDisposition::kSuperscede:
        // Replace (by delete + recreate).
        if (!entry->Delete()) {
          return X_STATUS_ACCESS_DENIED;
        }
        entry = nullptr;
        *out_action = FileAction::kSuperseded;
        break;
      case FileDisposition::kOpen:
      case FileDisposition::kOpenIf:
        // Normal open.
        *out_action = FileAction::kOpened;
        break;
      case FileDisposition::kOverwrite:
      case FileDisposition::kOverwriteIf:
        // Overwrite by delete + recreate, or truncate if delete fails
        // (host file may be briefly locked by cloud sync, AV, etc.).
        if (entry->Delete()) {
          entry = nullptr;
        } else if (!entry->Truncate()) {
          return X_STATUS_ACCESS_DENIED;
        }
        *out_action = FileAction::kOverwritten;
        break;
    }
  }
  if (!entry) {
    // Create if needed (either new or as a replacement).
    entry = CreatePath(path, !is_directory ? kFileAttributeNormal : kFileAttributeDirectory);
    if (!entry) {
      return X_STATUS_ACCESS_DENIED;
    }
  }

  // Open.
  auto result = entry->Open(desired_access, out_file);
  if (XFAILED(result)) {
    *out_action = FileAction::kDoesNotExist;
  }
  return result;
}

}  // namespace rex::filesystem
