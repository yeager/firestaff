#ifndef THERON_NATIVE_RELATIVE_MOUSE_H
#define THERON_NATIVE_RELATIVE_MOUSE_H

#include <SDL3/SDL.h>
#include <stdbool.h>

/* Own only a relative mode we enabled. Window IDs allow safe cleanup
 * when the renderer has already destroyed or replaced its window. */
typedef struct { SDL_WindowID owned_window; } TheronNativeRelativeMouse;

static inline bool theron_native_relative_mouse_update(
    TheronNativeRelativeMouse *state, SDL_Window *wanted)
{
    if (!state) return false;
    SDL_WindowID id=wanted ? SDL_GetWindowID(wanted) : 0;
    if (state->owned_window && state->owned_window!=id) {
        SDL_Window *old=SDL_GetWindowFromID(state->owned_window);
        if (old && SDL_GetWindowRelativeMouseMode(old) &&
            !SDL_SetWindowRelativeMouseMode(old,false)) return false;
        state->owned_window=0;
    }
    if (!wanted) return true;
    if (SDL_GetWindowRelativeMouseMode(wanted)) return true;
    if (!SDL_SetWindowRelativeMouseMode(wanted,true)) return false;
    state->owned_window=id;
    /* Discard motion accumulated while the native mouse was inactive. */
    (void)SDL_GetRelativeMouseState(NULL,NULL);
    return true;
}
#endif
