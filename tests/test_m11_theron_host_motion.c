#include "m11_game_view.h"
#include "main_loop_m11.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_startup_flow.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdlib.h>

static void check_gamepad(void)
{
    assert(SDL_Init(SDL_INIT_GAMEPAD));
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;
    desc.naxes=SDL_GAMEPAD_AXIS_COUNT;
    desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1u;
    desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1u;
    SDL_JoystickID id=SDL_AttachVirtualJoystick(&desc);
    assert(id);
    SDL_Gamepad *gamepad=SDL_OpenGamepad(id);
    assert(gamepad);
    SDL_Joystick *joystick=SDL_GetGamepadJoystick(gamepad);
    assert(joystick);
    M12_GamepadStatus status={.connected=1,.handle=gamepad};
    M12_GamepadMap map={0};
    M12_GamepadMap_SetDefaults(&map);
    for (int i=0;i<M12_ACTION_COUNT;++i) {
        map.buttons[i].primary=SDL_GAMEPAD_BUTTON_INVALID;
        map.buttons[i].secondary=SDL_GAMEPAD_BUTTON_INVALID;
    }
    for (int i=0;i<SDL_GAMEPAD_AXIS_COUNT;++i) map.axes[i].role=M12_AXIS_ROLE_NONE;
    map.enabled=1;
    map.buttons[M12_ACTION_MOVE_FORWARD].primary=SDL_GAMEPAD_BUTTON_DPAD_UP;
    map.buttons[M12_ACTION_ACTION].secondary=SDL_GAMEPAD_BUTTON_SOUTH;
    map.axes[SDL_GAMEPAD_AXIS_LEFTX].role=M12_AXIS_ROLE_MOVE;
    map.axes[SDL_GAMEPAD_AXIS_LEFTX].deadzone=4000;
    map.axes[SDL_GAMEPAD_AXIS_LEFTX].sensitivity=5;
    map.axes[SDL_GAMEPAD_AXIS_LEFTX].inverted=0;
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_DPAD_UP,true));
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,true));
    assert(SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,30000));
    SDL_UpdateJoysticks();
    assert(M11_TheronHeldGamepadPad(&status,&map,THERON_PAD_II)==
        (THERON_PAD_II|THERON_PAD_UP|THERON_PAD_I|THERON_PAD_RIGHT));
    map.enabled=0;
    assert(M11_TheronHeldGamepadPad(&status,&map,THERON_PAD_LEFT)==THERON_PAD_LEFT);
    map.enabled=1;
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_DPAD_UP,false));
    assert(SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,false));
    assert(SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,0));
    SDL_UpdateJoysticks();
    assert(M11_TheronHeldGamepadPad(&status,&map,0)==0);
    assert(M11_TheronHeldGamepadPad(NULL,&map,THERON_PAD_UP)==THERON_PAD_UP);
    SDL_CloseGamepad(gamepad);
    assert(SDL_DetachVirtualJoystick(id));
    SDL_Quit();
}

int main(void)
{
    check_gamepad();
    /* Host panel cells correspond to real physical bits, including chords.
     * Bounds use the same 320x200 canvas as the visible overlay. */
    assert(!M11_GameView_TheronNativePanelBitsAt(181,123));
    assert(!M11_GameView_TheronNativePanelBitsAt(182,122));
    assert(!M11_GameView_TheronNativePanelBitsAt(314,130));
    assert(!M11_GameView_TheronNativePanelBitsAt(190,199));
    assert(M11_GameView_TheronNativePanelBitsAt(182,123)==(THERON_PAD_LEFT|THERON_PAD_II));
    assert(M11_GameView_TheronNativePanelBitsAt(248,130)==THERON_PAD_UP);
    assert(M11_GameView_TheronNativePanelBitsAt(313,141)==(THERON_PAD_RIGHT|THERON_PAD_II));
    assert(M11_GameView_TheronNativePanelBitsAt(185,150)==THERON_PAD_LEFT);
    assert(M11_GameView_TheronNativePanelBitsAt(185,162)==THERON_PAD_I);
    assert(M11_GameView_TheronNativePanelBitsAt(230,162)==THERON_PAD_II);
    assert(M11_GameView_TheronNativePanelBitsAt(280,162)==THERON_PAD_SELECT);
    assert(M11_GameView_TheronNativePanelBitsAt(185,181)==THERON_PAD_RUN);
    assert(!M11_GameView_TheronNativePanelBitsAt(230,181));
    M11_GameViewState *view=calloc(1,sizeof *view);
    assert(view);
    view->active=1;
    view->sourceKind=M11_GAME_SOURCE_THERON_TRACK02;
    view->theronState.startup_phase=THERON_STARTUP_PHASE_IN_DUNGEON;
    view->theronState.level_loaded=1;
    view->pointerPositionKnown=1;
    view->pointerX=248; /* middle column, first row: forward */
    view->pointerY=130;
    uint32_t tick=view->world.gameTick;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_LEFT,1,1);
    assert(view->theronHostMotionSampleValid);
    assert(view->theronHostMotionPad==(THERON_PAD_LEFT|THERON_PAD_UP));
    assert(view->world.gameTick==tick);
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_RIGHT,0,1);
    assert(view->theronHostMotionPad==THERON_PAD_RIGHT);
    view->pointerX=185; /* first column, first row: turn left */
    M11_GameView_TheronObserveHostMotion(view,0,1,1);
    assert(view->theronHostMotionPad==(THERON_PAD_II|THERON_PAD_LEFT));
    view->pointerX=185; view->pointerY=150; /* step left */
    M11_GameView_TheronObserveHostMotion(view,0,1,1);
    assert(view->theronHostMotionSampleValid && view->theronHostMotionPad==THERON_PAD_LEFT);
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,1,0);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->graphicsPopupActive=1;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,0,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->graphicsPopupActive=0;
    view->pauseReasons=1;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,0,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    view->pauseReasons=0;
    view->theronState.level_loaded=0;
    M11_GameView_TheronObserveHostMotion(view,THERON_PAD_UP,0,1);
    assert(!view->theronHostMotionSampleValid && !view->theronHostMotionPad);
    M11_GameView_TheronObserveHostMotion(NULL,0,0,0);
    free(view);
    return 0;
}
