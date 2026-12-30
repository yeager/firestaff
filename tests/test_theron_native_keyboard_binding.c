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
    /* Turn uses II+direction on a pad. On a mouse, II is a
     * mouse button, so neither the direction nor the chord may leak. */
    const SDL_Scancode motions[]={SDL_SCANCODE_Q,SDL_SCANCODE_E,
        SDL_SCANCODE_W,SDL_SCANCODE_A};
    for (unsigned i=0;i<sizeof motions/sizeof motions[0];++i) {
        uint8_t pad=0xff, mouse=0xff;
        assert(theron_native_keyboard_motion_for_device(motions[i],true,false,&pad));
        assert(pad!=0);
        assert(theron_native_keyboard_motion_for_device(motions[i],true,true,&mouse));
        assert(mouse==0);
    }
    uint8_t attack=0xff;
    assert(!theron_native_keyboard_motion_for_device(SDL_SCANCODE_SPACE,true,true,&attack));
    assert(theron_native_keyboard_button_i(SDL_SCANCODE_SPACE,true,&attack));
    assert(attack==THERON_PAD_I);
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
    check(SDL_SCANCODE_KP_8,false,0);
    uint8_t rebound=0;
    assert(theron_native_keyboard_button_i(SDL_SCANCODE_KP_8,true,&rebound));
    assert(rebound==THERON_PAD_I);
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,0,SDL_SCANCODE_R);
    check(SDL_SCANCODE_R,true,THERON_PAD_UP);
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,0,SDL_SCANCODE_TAB);
    check(SDL_SCANCODE_TAB,true,THERON_PAD_UP);
    /* A former movement alias can be rebound to Attack. The movement
     * resolver must leave it for the Button I resolver in both SDL paths. */
    M11_Input_SetDefaults();
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,0,SDL_SCANCODE_UNKNOWN);
    M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD,1,SDL_SCANCODE_UNKNOWN);
    const SDL_Scancode attacks[]={SDL_SCANCODE_UP,SDL_SCANCODE_W,
        SDL_SCANCODE_KP_8};
    for (unsigned i=0;i<sizeof attacks/sizeof attacks[0];++i) {
        M11_Input_SetBinding(M11_ACTION_ATTACK,0,attacks[i]);
        check(attacks[i],false,0);
        uint8_t bits=0;
        assert(theron_native_keyboard_button_i(attacks[i],true,&bits));
        assert(bits==THERON_PAD_I);
    }
    M11_Input_SetDefaults();
    uint8_t button=0;
    assert(theron_native_keyboard_button_i(SDL_SCANCODE_SPACE,true,&button));
    assert(button==THERON_PAD_I);
    M11_Input_SetBinding(M11_ACTION_ATTACK,0,SDL_SCANCODE_J);
    assert(theron_native_keyboard_button_i(SDL_SCANCODE_J,true,&button));
    assert(button==THERON_PAD_I);
    assert(theron_native_keyboard_button_i(SDL_SCANCODE_SPACE,true,&button));
    assert(button==0);
    assert(!theron_native_keyboard_button_i(SDL_SCANCODE_J,false,&button));
    assert(!theron_native_keyboard_button_i(SDL_SCANCODE_RETURN,true,&button));
    M11_Input_SetDefaults();
    /* Default Run/Select fall through to the native control mapper.
     * Explicit movement and Attack bindings take priority over those aliases. */
    assert(!theron_native_keyboard_button_i(SDL_SCANCODE_R,true,&button));
    assert(!theron_native_keyboard_button_i(SDL_SCANCODE_TAB,true,&button));
    for (unsigned i=0;i<2;++i) {
        SDL_Scancode key=i ? SDL_SCANCODE_TAB : SDL_SCANCODE_R;
        M11_Input_SetBinding(M11_ACTION_ATTACK,0,key);
        check(key,false,0);
        assert(theron_native_keyboard_button_i(key,true,&button));
        assert(button==THERON_PAD_I);
        assert(!theron_native_keyboard_button_i(key,false,&button));
    }
    check(SDL_SCANCODE_UNKNOWN,false,0);
    return 0;
}
