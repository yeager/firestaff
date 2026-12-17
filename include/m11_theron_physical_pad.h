#ifndef M11_THERON_PHYSICAL_PAD_H
#define M11_THERON_PHYSICAL_PAD_H
#include "m11_game_view.h"
#include "gamepad_config_m12.h"
#include "theron_v1_host_physical_pad.h"

/* Opt-in SDL sample for a bound native physical port. Call after SDL event
 * pumping. mode comes from the live native state. This does not execute the
 * game, dispatch commands or change the compatibility input path. */
bool M11_TheronSamplePhysicalPad(const M11_GameViewState *,
    const M12_GamepadStatus *,const M12_GamepadMap *,TheronV1HostPadMode,
    TheronV1ScenePhysicalPad *);
#endif
