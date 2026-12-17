#ifndef M11_THERON_PHYSICAL_PAD_H
#define M11_THERON_PHYSICAL_PAD_H
#include "m11_game_view.h"
#include "gamepad_config_m12.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_native_cold_runtime.h"

/* Opt-in SDL sample for a bound native physical port. Call after SDL event
 * pumping. mode comes from the live native state. This does not execute the
 * game, dispatch commands or change the compatibility input path. When the
 * port has explicitly selected a PCE mouse, sample relative SDL motion and
 * left/right buttons instead. The caller must sample once per event pump. */
bool M11_TheronSamplePhysicalPad(const M11_GameViewState *,
    const M12_GamepadStatus *,const M12_GamepadMap *,TheronV1HostPadMode,
    TheronV1ScenePhysicalPad *);
/* Explicit frontend device selection. Call at an idle native runtime
 * boundary before sampling. The default device remains a standard pad. */
bool M11_TheronSetNativeMouse(TheronV1NativeColdRuntime *,bool enabled);
/* Sample into the live runtime port installed by the native launcher.
 * The caller owns mode selection and invokes this after SDL event pumping,
 * before source pad reads. It never advances CPU/device time. */
bool M11_TheronSampleNativePad(const M11_GameViewState *,
    const M12_GamepadStatus *,const M12_GamepadMap *,TheronV1HostPadMode,
    TheronV1NativeColdRuntime *);
#endif
