#include "main_loop_m11.h"
#include "theron_v1_host_pad_adapter.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        ++failures; \
    } \
} while (0)

int main(void)
{
    /* The native held sampler must include right Y when the user
     * remaps it to MOVE. Its default LOOK role remains inactive. */
    {
        M12_GamepadMap map;
        M12_GamepadMap_SetDefaults(&map);
        size_t count=0;
        const SDL_GamepadAxis *axes=M11_TheronGamepadMovementAxes(&count);
        unsigned right_y_count=0;
        for (size_t i=0;i<count;i++) {
            if (axes[i]!=SDL_GAMEPAD_AXIS_RIGHTY) continue;
            right_y_count++;
            const M12_GamepadAxisConfig *cfg=M12_GamepadMap_GetAxisConfig(&map,axes[i]);
            CHECK(cfg && cfg->role==M12_AXIS_ROLE_LOOK);
            CHECK(M11_GamepadAxisToMenuInput(axes[i],cfg->role,
                M12_GamepadAxis_Process(cfg,32767),1)==M12_MENU_INPUT_NONE);
            map.axes[SDL_GAMEPAD_AXIS_RIGHTY].role=M12_AXIS_ROLE_MOVE;
            cfg=M12_GamepadMap_GetAxisConfig(&map,axes[i]);
            CHECK(M11_GamepadAxisToMenuInput(axes[i],cfg->role,
                M12_GamepadAxis_Process(cfg,32767),1)==M12_MENU_INPUT_DOWN);
            CHECK(M11_GamepadAxisToMenuInput(axes[i],cfg->role,
                M12_GamepadAxis_Process(cfg,-32767),1)==M12_MENU_INPUT_UP);
            CHECK(M11_GamepadAxisToMenuInput(axes[i],cfg->role,
                M12_GamepadAxis_Process(cfg,0),1)==M12_MENU_INPUT_NONE);
        }
        CHECK(right_y_count==1u);
    }

    uint8_t heldKeys[SDL_SCANCODE_COUNT];

    memset(heldKeys, 0, sizeof(heldKeys));
    heldKeys[SDL_SCANCODE_KP_8] = 1;
    CHECK(M11_TheronHeldMotionInputFromKeyboardState(
              heldKeys, (int)sizeof(heldKeys), 0) == M12_MENU_INPUT_UP);
    CHECK(M11_TheronHeldMotionInputFromKeyboardState(
              heldKeys, (int)sizeof(heldKeys), 1) == M12_MENU_INPUT_UP);
    memset(heldKeys, 0, sizeof(heldKeys));
    heldKeys[SDL_SCANCODE_TAB] = 1;
    CHECK(M11_TheronHeldMotionInputFromKeyboardState(
              heldKeys, (int)sizeof(heldKeys), 0) == M12_MENU_INPUT_NONE);

    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_Z) ==
          M12_MENU_INPUT_ACTION);
    /* Title activation must enter the hold handler for every desktop alias. */
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_RETURN) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_KP_ENTER) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_SPACE) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_RETURN) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_KP_ENTER) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_SPACE) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromScancode(SDL_SCANCODE_X) ==
          M12_MENU_INPUT_BACK);

    CHECK(M11_TheronNativeControlBitFromScancode(SDL_SCANCODE_R) == THERON_PAD_RUN);
    CHECK(M11_TheronNativeControlBitFromScancode(SDL_SCANCODE_TAB) == THERON_PAD_SELECT);
    CHECK(M11_TheronNativeControlBitFromScancode(SDL_SCANCODE_Z) == 0);

    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_UP) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_KP_8) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronHeldMotionInputFromScancode(SDL_SCANCODE_KP_8, 0) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronHeldMotionInputFromScancode(SDL_SCANCODE_KP_8, 1) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronHeldMotionInputFromScancode(SDL_SCANCODE_TAB, 0) ==
          M12_MENU_INPUT_NONE);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_LEFT) ==
          M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_Q) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_TAB) ==
          M12_MENU_INPUT_CYCLE_CHAMPION);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_G) ==
          M12_MENU_INPUT_PICKUP_ITEM);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_I) ==
          M12_MENU_INPUT_INVENTORY_TOGGLE);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_P) ==
          M12_MENU_INPUT_DROP_ITEM);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_U) ==
          M12_MENU_INPUT_USE_ITEM);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_Z) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_X) ==
          M12_MENU_INPUT_BACK);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_SPACE) ==
          M12_MENU_INPUT_ACCEPT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_RETURN) ==
          M12_MENU_INPUT_ACCEPT);
    CHECK(M11_TheronGameplayInputFromScancode(SDL_SCANCODE_KP_ENTER) ==
          M12_MENU_INPUT_ACCEPT);

    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_UP) ==
          M12_MENU_INPUT_UP);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_LEFT) ==
          M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_Q) ==
          M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_TAB) ==
          M12_MENU_INPUT_CYCLE_CHAMPION);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_G) ==
          M12_MENU_INPUT_PICKUP_ITEM);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_I) ==
          M12_MENU_INPUT_INVENTORY_TOGGLE);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_P) ==
          M12_MENU_INPUT_DROP_ITEM);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_U) ==
          M12_MENU_INPUT_USE_ITEM);
#if SDL_VERSION_ATLEAST(3, 0, 0)
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_Z) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_X) ==
          M12_MENU_INPUT_BACK);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_Z) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_X) ==
          M12_MENU_INPUT_BACK);
#else
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_z) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronNavigationInputFromKeycode(SDLK_x) ==
          M12_MENU_INPUT_BACK);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_z) ==
          M12_MENU_INPUT_ACTION);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_x) ==
          M12_MENU_INPUT_BACK);
#endif
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_SPACE) ==
          M12_MENU_INPUT_ACCEPT);
    CHECK(M11_TheronGameplayInputFromKeycode(SDLK_RETURN) ==
          M12_MENU_INPUT_ACCEPT);

    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_LEFT, 0) == M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_LEFT, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_A, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_RIGHT, 1) == M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_D, 1) == M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_KP_1, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_KP_3, 1) == M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromScancodeWithButtonII(
              SDL_SCANCODE_UP, 1) == M12_MENU_INPUT_UP);
    CHECK(M11_TheronControlPanelInputWithButtonII(
              M12_MENU_INPUT_STRAFE_LEFT, 0) == M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronControlPanelInputWithButtonII(
              M12_MENU_INPUT_STRAFE_RIGHT, 0) == M12_MENU_INPUT_STRAFE_RIGHT);
    CHECK(M11_TheronControlPanelInputWithButtonII(
              M12_MENU_INPUT_STRAFE_LEFT, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronControlPanelInputWithButtonII(
              M12_MENU_INPUT_STRAFE_RIGHT, 1) == M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronControlPanelInputWithButtonII(
              M12_MENU_INPUT_UP, 1) == M12_MENU_INPUT_UP);
    CHECK(M11_TheronControlPanelInputWithButtonII(
              M12_MENU_INPUT_NONE, 1) == M12_MENU_INPUT_NONE);

    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_LEFT, 0) == M12_MENU_INPUT_STRAFE_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_LEFT, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_RIGHT, 1) == M12_MENU_INPUT_TURN_RIGHT);
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_KP_1, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_KP_3, 1) == M12_MENU_INPUT_TURN_RIGHT);
#if SDL_VERSION_ATLEAST(3, 0, 0)
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_A, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_D, 1) == M12_MENU_INPUT_TURN_RIGHT);
#else
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_a, 1) == M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_TheronGameplayInputFromKeycodeWithButtonII(
              SDLK_d, 1) == M12_MENU_INPUT_TURN_RIGHT);
#endif

    if (failures) return 1;
    puts("PASS: native Theron gameplay keyboard mapping");
    return 0;
}
