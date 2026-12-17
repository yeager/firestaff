#ifndef M11_THERON_NATIVE_H
#define M11_THERON_NATIVE_H
#include "theron_v1_native_frontend.h"
#include "m11_game_view.h"
/* Borrowed live session. NULL for legacy or inactive views. */
TheronV1NativeFrontend *M11_GameView_TheronNative(const M11_GameViewState *);
TheronV1ScenePhysicalPad *M11_GameView_TheronNativePort(const M11_GameViewState *);
/* Advance against the host clock. True when a source frame was published. */
bool M11_GameView_TheronNativeAdvance(M11_GameViewState *);
#endif
