// dbz1 - Anisotropic filtering override flag living in the shared rexruntime.dll.
//
// The "anisotropic_override" cvar was originally defined in the GPU plugin
// (rexgpu-xenos.dll), which only exports its 4 plugin entry symbols. The
// launcher (exe) cannot link the plugin's accessor FLAGS_anisotropic_override_storage_(),
// so defining the flag here in rexruntime.dll (WINDOWS_EXPORT_ALL_SYMBOLS TRUE)
// makes the accessor available to both the exe and the GPU plugin through the
// same shared storage.
//
// The GPU plugin keeps reading it through REXCVAR_DECLARE(int32_t,
// anisotropic_override) declared in include/rex/graphics/flags.h; the launcher
// forwards dbz1_anisotropic onto it in ApplyUserSettingsToSdk().

#include <rex/cvar.h>

REXCVAR_DEFINE_INT32(anisotropic_override, 3, "GPU",
                     "Forces anisotropic filtering for eligible textures.\n"
                     "Higher values keep textures sharper at oblique angles, but increase texture "
                     "sampling cost.\n"
                     " -1 = No override\n"
                     "  0 = Disable anisotropic filtering\n"
                     "  1 = Force 1x anisotropic filtering\n"
                     "  2 = Force 2x anisotropic filtering\n"
                     "  3 = Force 4x anisotropic filtering\n"
                     "  4 = Force 8x anisotropic filtering\n"
                     "  5 = Force 16x anisotropic filtering")
    .range(-1, 5)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
