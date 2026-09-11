// dbz1 - Vertical sync flag living in the shared rexruntime.dll.
//
// The "vsync" cvar was originally defined in the GPU plugin (rexgpu-xenos.dll),
// which only exports its 4 plugin entry symbols. The launcher (exe) cannot link
// the plugin's accessor FLAGS_vsync_storage_(), so defining the flag here in
// rexruntime.dll (WINDOWS_EXPORT_ALL_SYMBOLS TRUE) makes the accessor available
// to both the exe and the GPU plugin through the same shared storage.
//
// The GPU plugin keeps reading it through REXCVAR_DECLARE(bool, vsync) declared
// in include/rex/graphics/flags.h; the launcher forwards dbz1_vsync onto it in
// ApplyUserSettingsToSdk().

#include <rex/cvar.h>

REXCVAR_DEFINE_BOOL(vsync, true, "GPU", "Enable vertical sync");
