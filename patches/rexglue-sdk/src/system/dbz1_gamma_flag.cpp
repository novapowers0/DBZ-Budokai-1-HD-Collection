// dbz1 - User gamma override flag living in the shared rexruntime.dll.
//
// The game writes its own gamma ramp (DC_LUT registers); this is a user-level
// multiplier on top of it. The GPU plugin (rexgpu-xenos.dll) reads it through
// REXCVAR_DECLARE(double, gamma_override) declared in include/rex/graphics/flags.h;
// the launcher forwards dbz1_gamma onto it in ApplyUserSettingsToSdk().

#include <rex/cvar.h>

REXCVAR_DEFINE_DOUBLE(gamma_override, 1.0, "GPU",
                      "User gamma correction applied on top of the game's gamma ramp.\n"
                      "Values below 1.0 brighten the image; values above 1.0 darken it.\n"
                      "1.0 = no change")
    .range(0.5, 2.0)
    .lifecycle(rex::cvar::Lifecycle::kHotReload);
