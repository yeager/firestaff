/* Shared M11 controller bridge regression.
 *
 * The SDL event loop resolves a configured gamepad button/axis to an M12
 * action, then this shared M11 mapper emits the same source input token that
 * game-specific input routes consume. Keep this device layer independent
 * from a live controller so every build can verify it.
 */

#include "main_loop_m11.h"
#include "gamepad_config_m12.h"
#include "input_remap_m11.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        ++failures; \
    } \
} while (0)

static void expect_button(const M12_GamepadMap *map, SDL_GamepadButton button,
                          M12_MenuInput expected) {
    M12_InputAction action = M12_GamepadMap_ActionForButton(map, button);
    CHECK(action != M12_ACTION_COUNT);
    CHECK(M11_GamepadActionToMenuInput(action, 1) == expected);
}

static void check_csb_keyboard_cadence(void) {
    int last = -1;
    const int held[] = {1, 0, 0, 1, 0, 1};
    const int expected[] = {0, 3, 5, 0, 3, 5};
    for (int step = 0; step < 6; ++step) {
        for (int offset = 0; offset < 6; ++offset) {
            int index = M11_InputHeldMotionCandidateIndex(last, offset, 6);
            if (index < 0 || index >= 6) { CHECK(0); break; }
            if (held[index]) { last = index; break; }
        }
        CHECK(last == expected[step]);
    }
    CHECK(M11_InputHeldMotionCandidateIndex(-1, 0, 0) == -1);
    CHECK(!M11_InputHeldMotionSampleReady(1, 1, 199, 200));
    CHECK(M11_InputHeldMotionSampleReady(1, 0, 200, 200));
    CHECK(!M11_InputHeldMotionSampleReady(1, 1, 200, 0));
    CHECK(M11_InputHeldMotionSampleReady(0, 1, 0, 200));
    CHECK(!M11_InputHeldMotionSampleReady(0, 0, 200, 200));
    CHECK(!M11_InputHeldMotionRepeats(1000, 1249));
    CHECK(M11_InputHeldMotionRepeats(1000, 1250));
    {
        /* A stick pushed out in many steps is one command, also when it
         * trembles at the limit, and the other side is the next one. */
        const int way[] = { 4000, 15000, 16000, 22000, 32767, 15900, 16100, 12500, 16000 };
        int8_t held = 0;
        int edges = 0;
        for (size_t i = 0; i < sizeof(way) / sizeof(way[0]); ++i)
            edges += M11_GamepadAxisEdge(&held, way[i]);
        CHECK(edges == 1 && held == 1);
        CHECK(M11_GamepadAxisEdge(&held, -16000) && held == -1);
        CHECK(!M11_GamepadAxisEdge(&held, 0) && held == 0);
        CHECK(M11_GamepadAxisEdge(&held, 20000));
        CHECK(!M11_GamepadTriggerHeld(0, 12000) && M11_GamepadTriggerHeld(1, 12000));
        CHECK(M11_GamepadTriggerHeld(0, 16000) && !M11_GamepadTriggerHeld(1, 7999));
        CHECK(M11_GamepadPointerStep(0, 16, 800) == 0.0f);
        CHECK(M11_GamepadPointerStep(32767, 16, 800) > 12.0f &&
              M11_GamepadPointerStep(32767, 16, 800) < 13.0f);
        CHECK(M11_GamepadPointerStep(-16384, 16, 800) < 0.0f &&
              M11_GamepadPointerStep(-16384, 16, 800) > -4.0f);
        CHECK(M11_GamepadPointerStep(32767, 5000, 800) <= 40.0f);
        CHECK(M11_GamepadJumpCost(10.0f, 0.0f, 1, 0) == 10.0f);
        CHECK(M11_GamepadJumpCost(-10.0f, 0.0f, 1, 0) < 0.0f);
        CHECK(M11_GamepadJumpCost(0.0f, -10.0f, 0, -1) == 10.0f);
        CHECK(M11_GamepadJumpCost(10.0f, 20.0f, 1, 0) > M11_GamepadJumpCost(30.0f, 0.0f, 1, 0));
        CHECK(M11_GamepadWeaponButton(SDL_GAMEPAD_BUTTON_WEST) == 0);
        CHECK(M11_GamepadWeaponButton(SDL_GAMEPAD_BUTTON_NORTH) == 1);
        CHECK(M11_GamepadWeaponButton(SDL_GAMEPAD_BUTTON_EAST) == 2);
        CHECK(M11_GamepadWeaponButton(SDL_GAMEPAD_BUTTON_SOUTH) == 3);
        CHECK(M11_GamepadWeaponButton(SDL_GAMEPAD_BUTTON_DPAD_UP) == -1);
    }
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_W) == M11_ACTION_MOVE_FORWARD);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_S) == M11_ACTION_MOVE_BACKWARD);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_A) == M11_ACTION_STRAFE_LEFT);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_D) == M11_ACTION_STRAFE_RIGHT);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_Q) == M11_ACTION_TURN_LEFT);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_E) == M11_ACTION_TURN_RIGHT);
    {
        M12_MenuInput input = M12_MENU_INPUT_NONE;
        const SDL_Scancode keys[] = { SDL_SCANCODE_W, SDL_SCANCODE_A,
            SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_Q, SDL_SCANCODE_E };
        const M12_MenuInput expected[] = { M12_MENU_INPUT_UP,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN,
            M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_TURN_LEFT,
            M12_MENU_INPUT_TURN_RIGHT };
        for (int i = 0; i < 6; ++i) {
            CHECK(M11_CsbMotionInputForScancode(keys[i], 0, &input));
            CHECK(input == expected[i]);
        }
        /* CSB's native Clr/Home turns right with the default binding. */
        CHECK(M11_CsbMotionInputForScancode(SDL_SCANCODE_HOME, 0, &input));
        CHECK(input == M12_MENU_INPUT_TURN_RIGHT);
        M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD, 0, SDL_SCANCODE_J);
        CHECK(M11_CsbMotionInputForScancode(SDL_SCANCODE_J, 0, &input));
        CHECK(input == M12_MENU_INPUT_UP);
        CHECK(M11_CsbMotionInputForScancode(SDL_SCANCODE_UP, 0, &input));
        CHECK(input == M12_MENU_INPUT_NONE);
        M11_Input_SetBinding(M11_ACTION_STRAFE_RIGHT, 0, SDL_SCANCODE_UP);
        CHECK(M11_CsbMotionInputForScancode(SDL_SCANCODE_UP, 0, &input));
        CHECK(input == M12_MENU_INPUT_STRAFE_RIGHT);
        M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD, 0, SDL_SCANCODE_INSERT);
        CHECK(M11_CsbMotionInputForScancode(SDL_SCANCODE_INSERT, 0, &input));
        CHECK(input == M12_MENU_INPUT_UP);
        CHECK(M11_CsbMotionInputForScancode(SDL_SCANCODE_DELETE, 1, &input));
        CHECK(input == M12_MENU_INPUT_TURN_LEFT);
        CHECK(!M11_CsbMotionInputForScancode(SDL_SCANCODE_DELETE, 0, &input));
        CHECK(M11_CsbMotionInputForScancode(SDL_SCANCODE_KP_4, 0, &input));
        CHECK(input == M12_MENU_INPUT_TURN_LEFT);
        M11_Input_SetBinding(M11_ACTION_MOVE_FORWARD, 0, SDL_SCANCODE_F1);
        CHECK(!M11_CsbMotionInputForScancode(SDL_SCANCODE_F1, 0, &input));
        M11_Input_SetDefaults();
    }
}

int main(int argc, char **argv) {
    M12_GamepadMap map;
    M12_GamepadStatus status = {0};

    M11_Input_SetDefaults();
    check_csb_keyboard_cadence();
    if (argc == 2 && strcmp(argv[1], "--csb-controls") == 0)
        return failures ? 1 : 0;
    M12_GamepadMap_SetDefaults(&map);
    CHECK(map.enabled == 1);
    CHECK(M11_GamepadEnabledForInputMode(0, 1) == 1);
    CHECK(M11_GamepadEnabledForInputMode(1, 1) == 0);
    CHECK(M11_GamepadEnabledForInputMode(2, 1) == 0);
    CHECK(M11_GamepadEnabledForInputMode(3, 1) == 1);
    CHECK(M11_GamepadEnabledForInputMode(99, 1) == 1);
    CHECK(M11_GamepadEnabledForInputMode(3, 0) == 0);

    /* Controller routing must initialize SDL's gamepad subsystem before
     * asking SDL for attached devices, and release only its own reference. */
#if SDL_VERSION_ATLEAST(3, 0, 0)
    CHECK(SDL_WasInit(SDL_INIT_GAMEPAD) == 0);
    M12_GamepadStatus_Update(&status);
    CHECK(status.subsystemInitialized == 1);
    CHECK((SDL_WasInit(SDL_INIT_GAMEPAD) & SDL_INIT_GAMEPAD) != 0);
    M12_GamepadStatus_Close(&status);
    CHECK(status.subsystemInitialized == 0);
    CHECK(SDL_WasInit(SDL_INIT_GAMEPAD) == 0);
#endif

    /* ReDMCSB GAMELOOP.C consumes held commands on its source input
     * boundary.  DM1, DM2 and CSB participate in this sampler; a controller
     * axis emits only one SDL motion event while it remains held. */
    CHECK(M11_InputSourceSupportsHeldMotion("dm1", 1) == 1);
    CHECK(M11_InputSourceSupportsHeldMotion("csb", 1) == 1);
    CHECK(M11_InputSourceSupportsHeldMotion("dm2", 1) == 1);
    CHECK(M11_InputSourceSupportsHeldMotion("theron", 1) == 1);
    CHECK(M11_InputSourceSupportsHeldMotion("csb", 0) == 0);
    CHECK(M11_InputSourceSupportsHeldMotion(NULL, 1) == 0);

    /* Default CSB gameplay mapping: these are source input tokens, not a
     * parallel controller simulation.  M11_GameView_HandleInput forwards
     * them to the CSB GAMEBLOCK/COMMAND.C owner. */
    expect_button(&map, SDL_GAMEPAD_BUTTON_DPAD_UP, M12_MENU_INPUT_UP);
    expect_button(&map, SDL_GAMEPAD_BUTTON_DPAD_DOWN, M12_MENU_INPUT_DOWN);
    expect_button(&map, SDL_GAMEPAD_BUTTON_DPAD_LEFT, M12_MENU_INPUT_TURN_LEFT);
    expect_button(&map, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, M12_MENU_INPUT_TURN_RIGHT);
    expect_button(&map, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, M12_MENU_INPUT_STRAFE_LEFT);
    expect_button(&map, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, M12_MENU_INPUT_STRAFE_RIGHT);
    expect_button(&map, SDL_GAMEPAD_BUTTON_SOUTH, M12_MENU_INPUT_ACCEPT);
    expect_button(&map, SDL_GAMEPAD_BUTTON_EAST, M12_MENU_INPUT_BACK);
    expect_button(&map, SDL_GAMEPAD_BUTTON_WEST, M12_MENU_INPUT_ACTION);
    expect_button(&map, SDL_GAMEPAD_BUTTON_NORTH, M12_MENU_INPUT_CYCLE_CHAMPION);
    expect_button(&map, SDL_GAMEPAD_BUTTON_BACK, M12_MENU_INPUT_REST_TOGGLE);
    expect_button(&map, SDL_GAMEPAD_BUTTON_START, M12_MENU_INPUT_INVENTORY_TOGGLE);

    CHECK(M11_GamepadActionToMenuInput(M12_ACTION_TURN_LEFT, 0) ==
          M12_MENU_INPUT_LEFT);
    CHECK(M11_GamepadActionToMenuInput(M12_ACTION_STRAFE_RIGHT, 0) ==
          M12_MENU_INPUT_RIGHT);
    /* Theron's use-item command is distinct from generic Action, which is a
     * wait/tick in its native runtime. */
    CHECK(M11_GamepadActionToMenuInput(M12_ACTION_USE_ITEM, 1) ==
          M12_MENU_INPUT_USE_ITEM);
    CHECK(M11_GamepadActionToMenuInput(M12_ACTION_USE_ITEM, 0) ==
          M12_MENU_INPUT_USE_ITEM);
    CHECK(M11_GamepadAxisToMenuInput(SDL_GAMEPAD_AXIS_LEFTY,
                                     M12_AXIS_ROLE_MOVE, -16000, 1) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_GamepadAxisToMenuInput(SDL_GAMEPAD_AXIS_LEFTX,
                                     M12_AXIS_ROLE_MOVE, 16000, 1) ==
          M12_MENU_INPUT_STRAFE_RIGHT);
    CHECK(M11_GamepadAxisToMenuInput(SDL_GAMEPAD_AXIS_RIGHTX,
                                     M12_AXIS_ROLE_TURN, -16000, 1) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_GamepadAxisToMenuInput(SDL_GAMEPAD_AXIS_LEFTY,
                                     M12_AXIS_ROLE_MOVE, 15999, 1) ==
          M12_MENU_INPUT_NONE);

    /* Theron's retail movement panel has separate turn and side-step
     * commands. Arrows/keypad turn; A/D reach original commands $06/$04. */
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_W) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_S) ==
          M12_MENU_INPUT_DOWN);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_A) ==
          M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_D) ==
          M12_MENU_INPUT_STRAFE_RIGHT);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_KP_8) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_KP_2) ==
          M12_MENU_INPUT_DOWN);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_KP_4) ==
          M12_MENU_INPUT_LEFT);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_KP_6) ==
          M12_MENU_INPUT_RIGHT);

    /* The Ymir ControlPad route in docs/nexus/nexus_input.md maps A/D
     * to turns in Nexus movement mode. Arrows use the shared bindings. */
    CHECK(M11_NexusMovementInputFromScancode(SDL_SCANCODE_A) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_NexusMovementInputFromScancode(SDL_SCANCODE_D) ==
          M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_NexusMovementInputFromScancode(SDL_SCANCODE_LEFT) ==
          M12_MENU_INPUT_NONE);
    CHECK(M11_NexusMovementInputFromScancode(SDL_SCANCODE_RIGHT) ==
          M12_MENU_INPUT_NONE);
    CHECK(M11_NexusMovementInputFromScancode(SDL_SCANCODE_UP) ==
          M12_MENU_INPUT_NONE);
    CHECK(M11_NexusPointerInputFromScancode(SDL_SCANCODE_UP) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_NexusPointerInputFromScancode(SDL_SCANCODE_DOWN) ==
          M12_MENU_INPUT_DOWN);
    CHECK(M11_NexusPointerInputFromScancode(SDL_SCANCODE_LEFT) ==
          M12_MENU_INPUT_LEFT);
    CHECK(M11_NexusPointerInputFromScancode(SDL_SCANCODE_RIGHT) ==
          M12_MENU_INPUT_RIGHT);
    CHECK(M11_NexusPointerInputFromScancode(SDL_SCANCODE_A) ==
          M12_MENU_INPUT_LEFT);
    CHECK(M11_NexusPointerToggleInputFromScancode(SDL_SCANCODE_Z) ==
          M12_MENU_INPUT_NEXUS_POINTER_TOGGLE);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_A) ==
          M11_ACTION_STRAFE_LEFT);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_D) ==
          M11_ACTION_STRAFE_RIGHT);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_LEFT) ==
          M11_ACTION_STRAFE_LEFT);
    CHECK(M11_Input_ActionForScancode(SDL_SCANCODE_RIGHT) ==
          M11_ACTION_STRAFE_RIGHT);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_W) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_S) ==
          M12_MENU_INPUT_DOWN);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_A) ==
          M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_D) ==
          M12_MENU_INPUT_STRAFE_RIGHT);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_UP) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_KP_8) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_DOWN) ==
          M12_MENU_INPUT_DOWN);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_KP_2) ==
          M12_MENU_INPUT_DOWN);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_LEFT) ==
          M12_MENU_INPUT_LEFT);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_KP_4) ==
          M12_MENU_INPUT_LEFT);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_RIGHT) ==
          M12_MENU_INPUT_RIGHT);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_KP_6) ==
          M12_MENU_INPUT_RIGHT);
    /* In the loaded dungeon, Theron's key layout matches DM1 while still
     * producing the Theron movement tokens. */
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_LEFT) ==
          M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_RIGHT) ==
          M12_MENU_INPUT_STRAFE_RIGHT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_HOME) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_Q) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_END) ==
          M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_E) ==
          M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_KP_1) ==
          M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_KP_3) ==
          M12_MENU_INPUT_STRAFE_RIGHT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_KP_4) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_KP_6) ==
          M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_LEFT) ==
          M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_RIGHT) ==
          M12_MENU_INPUT_STRAFE_RIGHT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_Q) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_E) ==
          M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_HOME) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_END) ==
          M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_KP_4) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_KP_6) ==
          M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronMouseButtonToInput(SDL_BUTTON_LEFT) ==
          M12_MENU_INPUT_ACCEPT);
    /* Button II cancels; it is not a world-tick action. A physical middle
     * button is not mouse button 1/2 and must remain inert. */
    CHECK(M11_TheronMouseButtonToInput(SDL_BUTTON_RIGHT) ==
          M12_MENU_INPUT_BACK);
    CHECK(M11_TheronMouseButtonToInput(SDL_BUTTON_MIDDLE) ==
          M12_MENU_INPUT_NONE);
    /* Pointer motion is deliberately not a source command.  The live SDL
     * route only updates the host pointer position; clicks are the sole
     * Button I/II ingress, so moving across HUD/object regions cannot hop
     * between objects as a selection cursor. */
    CHECK(M11_TheronMouseButtonToInput(0) == M12_MENU_INPUT_NONE);
    CHECK(M11_TheronTouchButtonInput(0) == M12_MENU_INPUT_ACCEPT);
    CHECK(M11_TheronTouchButtonInput(1) == M12_MENU_INPUT_BACK);

    if (failures) return 1;
    puts("PASS: m11_gamepad_csb_input_bridge");
    return 0;
}
