#ifndef THERON_V1_SCENE_JOYPAD_IRQ_SOURCE_H
#define THERON_V1_SCENE_JOYPAD_IRQ_SOURCE_H

#include "theron_v1_scene_sprite_irq_source.h"

/* Live source shadows used by $4701 (US $4707). The caller also owns
 * $28B8, which can change during the external calls. */
typedef struct {
    uint8_t input_28b8, last_291d, repeat_290c, mode_290d;
    uint8_t byte_2920, byte_2921, gate_2e06;
    uint8_t zp_c5, zp_c7, zp_c9, zp_cb, zp_cd;
} TheronV1SceneJoypadIrq;

typedef enum {
    THERON_JOYPAD_INVALID = -1,
    THERON_JOYPAD_DONE,
    THERON_JOYPAD_CALL_D26B,
    THERON_JOYPAD_POST_READY,
    THERON_JOYPAD_CALL_CC4D
} TheronV1SceneJoypadRoute;

typedef enum {
    THERON_PAD_INVALID = -1,
    THERON_PAD_RETURN,
    THERON_PAD_RESET_E000
} TheronV1ScenePadResult;

/* $44B0/$44B6 writes $01,$03,$01 to $1000, reads the first
 * sample, writes $00 and reads the second. The caller owns those port
 * operations. Project the latch and the possible jump to $E000. A reset
 * does not return to the IRQ's timer increment or gameplay consumer. */
TheronV1ScenePadResult theron_v1_scene_pad_latch(
    TheronV1SceneJoypadIrq *state, uint8_t first_read, uint8_t second_read);

/* At the IRQ's gameplay joypad consumer, after the timer increment.
 * CALL_D26B requires the caller to execute $D26B (US $D279) before
 * post. POST_READY proceeds directly to post. DONE returns to the IRQ. */
TheronV1SceneJoypadRoute theron_v1_scene_joypad_begin(
    TheronV1SceneJoypadIrq *state, TheronV1SceneSpriteIrq *sprites);

/* Continue at $4728 (US $472E) using the live bytes. CALL_CC4D
 * requires the caller to perform the banked $CC4D call, then finish.
 * DONE has already written $291D. */
TheronV1SceneJoypadRoute theron_v1_scene_joypad_post(
    TheronV1SceneJoypadIrq *state, const TheronV1SceneSpriteIrq *sprites);

/* After the banked call returns, sample the current $28B8 for $291D. */
bool theron_v1_scene_joypad_finish(TheronV1SceneJoypadIrq *state);

#endif
