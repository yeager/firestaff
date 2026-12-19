#include "engine/theron_native_relative_mouse.h"
#undef NDEBUG
#include <assert.h>

int main(void)
{
    assert(SDL_Init(SDL_INIT_VIDEO));
    SDL_Window *a=SDL_CreateWindow("relative-a",100,100,0);
    SDL_Window *b=SDL_CreateWindow("relative-b",100,100,0);
    assert(a && b);
    TheronNativeRelativeMouse state={0};
    assert(theron_native_relative_mouse_update(&state,NULL));
    assert(!state.owned_window && !SDL_GetWindowRelativeMouseMode(a));
    assert(theron_native_relative_mouse_update(&state,a));
    assert(state.owned_window==SDL_GetWindowID(a));
    assert(SDL_GetWindowRelativeMouseMode(a));
    assert(theron_native_relative_mouse_update(&state,a));
    /* Pause or focus loss releases the owned window. */
    assert(theron_native_relative_mouse_update(&state,NULL));
    assert(!state.owned_window && !SDL_GetWindowRelativeMouseMode(a));
    assert(theron_native_relative_mouse_update(&state,a));
    assert(theron_native_relative_mouse_update(&state,b));
    assert(!SDL_GetWindowRelativeMouseMode(a) && SDL_GetWindowRelativeMouseMode(b));
    assert(state.owned_window==SDL_GetWindowID(b));
    assert(theron_native_relative_mouse_update(&state,NULL));
    /* An existing host owner must retain its relative mode. */
    assert(SDL_SetWindowRelativeMouseMode(a,true));
    assert(theron_native_relative_mouse_update(&state,a));
    assert(!state.owned_window);
    assert(theron_native_relative_mouse_update(&state,NULL));
    assert(SDL_GetWindowRelativeMouseMode(a));
    assert(SDL_SetWindowRelativeMouseMode(a,false));
    assert(theron_native_relative_mouse_update(&state,b));
    SDL_DestroyWindow(b);
    assert(theron_native_relative_mouse_update(&state,NULL));
    assert(!state.owned_window);
    SDL_DestroyWindow(a);
    SDL_Quit();
    return 0;
}
