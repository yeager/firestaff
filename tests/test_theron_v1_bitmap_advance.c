#include "theron_v1_bitmap_advance.h"
#include <assert.h>


static bool equal(TheronV1BitmapAdvance a, TheronV1BitmapAdvance b)
{
    return a.source_base==b.source_base && a.destination==b.destination &&
           a.cursor==b.cursor && a.step==b.step && a.call_flag==b.call_flag;
}

int main(void)
{
    for (unsigned cursor=0; cursor<256; ++cursor)
        for (unsigned step=0; step<256; ++step)
            for (unsigned edge=0; edge<4; ++edge) {
                uint16_t base = edge & 1u ? 0xfff0u : 0x12f0u;
                uint16_t dest = edge & 2u ? 0xfff0u : 0x1200u;
                TheronV1BitmapAdvance state = {base,dest,(uint8_t)cursor,
                    (uint8_t)step,0}, saved = state;
                TheronV1BitmapAdvanceAction action = THERON_BITMAP_ADVANCE_CALL_CA98;
                assert(!theron_v1_bitmap_advance_begin(&state,true,&action));
                assert(equal(state,saved));
                assert(theron_v1_bitmap_advance_begin(&state,false,&action));
                int signed_step = step < 128 ? (int)step : (int)step - 256;
                assert(action == THERON_BITMAP_ADVANCE_DONE);
                assert(state.source_base == (uint16_t)(base + (cursor >= 200 ? cursor : 0)));
                assert(state.cursor == (cursor >= 200 ? 0 : cursor));
                assert(state.destination == (uint16_t)((int)dest + signed_step));
                assert(state.step == step && state.call_flag == 0);
            }
    TheronV1BitmapAdvance state = {0x1234,0x0001,0xc8,0xff,1}, saved = state;
    TheronV1BitmapAdvanceAction action = THERON_BITMAP_ADVANCE_DONE;
    assert(theron_v1_bitmap_advance_begin(&state,false,&action));
    assert(action == THERON_BITMAP_ADVANCE_CALL_CA98 && equal(state,saved));
    /* The caller can change state during $CA98. */
    state.source_base=0xfffe; state.cursor=0xff; state.destination=0; state.step=0x80;
    assert(!theron_v1_bitmap_advance_after_ca98(&state,true));
    assert(theron_v1_bitmap_advance_after_ca98(&state,false));
    assert(state.source_base==0x00fd && state.cursor==0 && state.destination==0xff80);
    return 0;
}
