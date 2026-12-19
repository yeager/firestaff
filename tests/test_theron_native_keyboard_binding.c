#include "engine/theron_native_keyboard_binding.h"
#undef NDEBUG
#include <assert.h>

static void check(SDL_Scancode key, bool owned, uint8_t expected)
{
    uint8_t bits=0xff;
    assert(theron_native_keyboard_motion(key,true,&bits)==owned);
    if (owned) assert(bits==expected);
}
int main(void)
{
    M11_Input_SetDefaults();
    check(SDL_SCANCODE_W,true,THERON_PAD_UP);
    check(SDL_SCANCODE_A,true,THERON_PAD_LEFT);
    check(SDL_SCANCODE_Q,true,THERON_PAD_II|THERON_PAD_LEFT);
    uint8_t title_bits=0;
    assert(theron_native_keyboard_motion(SDL_SCANCODE_Q,false,&title_bits));
    assert(title_bits==THERON_PAD_LEFT);
    check(SDL_SCANCODE_KP_8,false,0);
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,0,SDL_SCANCODE_J);
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,1,SDL_SCANCODE_K);
    check(SDL_SCANCODE_J,true,THERON_PAD_UP);
    check(SDL_SCANCODE_K,true,THERON_PAD_UP);
    check(SDL_SCANCODE_W,true,0);
    check(SDL_SCANCODE_UP,true,0);
    M11_Input_SetBinding(M11_ACTION_TURN_LEFT,0,SDL_SCANCODE_KP_7);
    check(SDL_SCANCODE_KP_7,true,THERON_PAD_II|THERON_PAD_LEFT);
    M11_Input_SetBinding(M11_ACTION_STRAFE_RIGHT,0,SDL_SCANCODE_L);
    check(SDL_SCANCODE_L,true,THERON_PAD_RIGHT);
    check(SDL_SCANCODE_RIGHT,true,0);
    M11_Input_SetBinding(M11_ACTION_ATTACK,0,SDL_SCANCODE_KP_8);
    check(SDL_SCANCODE_KP_8,true,0);
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,0,SDL_SCANCODE_R);
    check(SDL_SCANCODE_R,false,0);
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,0,SDL_SCANCODE_TAB);
    check(SDL_SCANCODE_TAB,false,0);
    check(SDL_SCANCODE_UNKNOWN,false,0);
    return 0;
}
