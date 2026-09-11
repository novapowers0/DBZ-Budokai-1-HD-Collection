// dbz1 - Native 2x MSAA flag living in the shared rexruntime.dll.
//
// The "native_2x_msaa" cvar was originally defined in the GPU plugin
// (rexgpu-xenos.dll), which only exports its 4 plugin entry symbols. The
// launcher (exe) cannot link the plugin's accessor FLAGS_native_2x_msaa_storage_(),
// so defining the flag here in rexruntime.dll (WINDOWS_EXPORT_ALL_SYMBOLS TRUE)
// makes the accessor available to both the exe and the GPU plugin through the
// same shared storage.
//
// The GPU plugin keeps reading it through REXCVAR_DECLARE(bool, native_2x_msaa)
// declared in include/rex/graphics/flags.h; the launcher forwards dbz1_msaa_2x
// onto it in ApplyUserSettingsToSdk().

#include <rex/cvar.h>

REXCVAR_DEFINE_BOOL(native_2x_msaa, true, "GPU", "Enable native 2x MSAA");
