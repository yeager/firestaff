#include "theron_v1_scene_joypad_irq_source.h"

TheronV1ScenePadResult theron_v1_scene_pad_latch(
    TheronV1SceneJoypadIrq *state, uint8_t first, uint8_t second)
{
    if (!state) return THERON_PAD_INVALID;
    state->input_28b8 = (uint8_t)(first << 4u);
    state->input_28b8 = (uint8_t)~(state->input_28b8 | (second & 15u));
    return state->input_28b8 == 15u ? THERON_PAD_RESET_E000 : THERON_PAD_RETURN;
}

TheronV1SceneJoypadRoute theron_v1_scene_joypad_begin(
    TheronV1SceneJoypadIrq *s, TheronV1SceneSpriteIrq *sprites)
{
    if (!s || !sprites) return THERON_JOYPAD_INVALID;
    if (sprites->gate_2922) {
        ++sprites->partial_2927;
        return THERON_JOYPAD_DONE;
    }
    if (s->mode_290d || !(s->input_28b8 & 15u))
        return THERON_JOYPAD_CALL_D26B;
    s->byte_2920 = s->byte_2921 = 0;
    return THERON_JOYPAD_POST_READY;
}

bool theron_v1_scene_joypad_finish(TheronV1SceneJoypadIrq *s)
{
    if (!s) return false;
    s->last_291d = s->input_28b8 & 0x0du;
    return true;
}

TheronV1SceneJoypadRoute theron_v1_scene_joypad_post(
    TheronV1SceneJoypadIrq *s, const TheronV1SceneSpriteIrq *sprites)
{
    if (!s || !sprites) return THERON_JOYPAD_INVALID;
    uint8_t input = s->input_28b8;
    if ((input & 2u) && (input & 0xf0u)) {
        s->zp_cd = input & 0xf0u;
        if (s->repeat_290c) {
            theron_v1_scene_joypad_finish(s);
            return THERON_JOYPAD_DONE;
        }
        ++s->repeat_290c;
        /* LDA $290C was zero. INC leaves A unchanged. */
        s->zp_cb = 0;
    } else {
        s->repeat_290c = s->zp_cd = 0;
        s->zp_c5 = s->last_291d & 0x0du;
        uint8_t next = input & 0x0du;
        if (!s->gate_2e06 && next == s->zp_c5) {
            theron_v1_scene_joypad_finish(s);
            return THERON_JOYPAD_DONE;
        }
        s->zp_cb = next;
    }
    /* LSR flags then ROR x_low rotate the source low bit into bit 7. */
    s->zp_c7 = (uint8_t)(((sprites->flags[0] & 1u) << 7u) |
                         (sprites->x_low[0] >> 1u));
    s->zp_c9 = sprites->y_low[0];
    return THERON_JOYPAD_CALL_CC4D;
}
