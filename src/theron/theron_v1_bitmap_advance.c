#include "theron_v1_bitmap_advance.h"

static void advance(TheronV1BitmapAdvance *state)
{
    if (state->cursor >= 0xc8u) {
        state->source_base = (uint16_t)(state->source_base + state->cursor);
        state->cursor = 0;
    }
    /* $C732..C745 adds the signed $96 to $21/$22 with byte carry. */
    int step = state->step < 0x80u ? state->step : (int)state->step - 256;
    state->destination = (uint16_t)((int)state->destination + step);
}

bool theron_v1_bitmap_advance_begin(TheronV1BitmapAdvance *state,
    bool decimal_mode, TheronV1BitmapAdvanceAction *action)
{
    if (!state || !action || decimal_mode) return false;
    if (state->call_flag) {
        *action = THERON_BITMAP_ADVANCE_CALL_CA98;
        return true;
    }
    advance(state);
    *action = THERON_BITMAP_ADVANCE_DONE;
    return true;
}

bool theron_v1_bitmap_advance_after_ca98(TheronV1BitmapAdvance *state,
    bool decimal_mode)
{
    if (!state || decimal_mode) return false;
    advance(state);
    return true;
}
