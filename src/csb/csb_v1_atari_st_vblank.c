#include "csb_v1_atari_st_vblank.h"

#include <string.h>

int csb_v1_atari_st_palette_rgb6_to_rgb8(const uint8_t rgb6[256][3],
                                         uint8_t rgb8[256][3])
{
    if (!rgb6 || !rgb8) return 0;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c) {
            unsigned int value = rgb6[i][c];
            if (value > 63u || value % 9u != 0u) return 0;
            /* Hatari screen.c Screen_SetupRGBTable rotates the STE nibble
             * and replicates it. An ST channel has its low bit clear. */
            rgb8[i][c] = (uint8_t)((value / 9u) * 34u);
        }
    return 1;
}

void csb_v1_atari_st_vblank_init(
    CSB_V1_AtariStVBlank *state,
    CSB_V1_AtariStVBlankCallback start_palette_switch,
    CSB_V1_AtariStVBlankCallback run_original_handler,
    void *context)
{
    if (state == NULL) return;
    memset(state, 0, sizeof(*state));
    state->start_palette_switch = start_palette_switch;
    state->run_original_handler = run_original_handler;
    state->context = context;
    /* The processor enters a level-4 autovector with this mask. */
    state->interrupt_priority_mask = 4;
}

int csb_v1_atari_st_vblank_deliver(CSB_V1_AtariStVBlank *state)
{
    if (state == NULL || state->run_original_handler == NULL) return 0;

    ++state->received_count;

    /* BASE.C:E0017:T0017001 runs before CHANGE7_01's concurrent-handler
     * guard. Therefore each VBlank begins palette setup even when the rest
     * of the prior handler is still running. */
    ++state->palette_start_count;
    if (state->start_palette_switch != NULL)
        state->start_palette_switch(state->context);

    if (state->handling) {
        ++state->concurrent_count;
        if (state->concurrent_count > state->maximum_concurrent_count)
            state->maximum_concurrent_count = state->concurrent_count;
        return 1;
    }

    state->handling = 1;
    state->concurrent_count = 1;
    state->maximum_concurrent_count = 1;
    do {
        /* CHANGE7_01 lowers SR's interrupt-priority mask from 4 to 3,
         * allowing level-4 VBlanks to increment the counter. */
        state->interrupt_priority_mask = 3;
        ++state->original_handler_count;
        state->run_original_handler(state->context);
        state->interrupt_priority_mask = 4;
        --state->concurrent_count;
    } while (state->concurrent_count != 0u);
    state->handling = 0;
    return 1;
}

void csb_v1_atari_st_vblank_advance_ms(CSB_V1_AtariStVBlank *state,
                                     uint16_t *remainder, uint32_t elapsed_ms)
{
    uint64_t units, count;
    if (!state || !remainder) return;
    units = (uint64_t)*remainder + (uint64_t)elapsed_ms * 50u;
    count = units / 1000u;
    *remainder = (uint16_t)(units % 1000u);
    while (count-- != 0u) {
        if (!csb_v1_atari_st_vblank_deliver(state)) break;
    }
}

void csb_v1_atari_st_palette_encode_screen(uint8_t *pixels, int width, int height,
                                           const uint8_t middle_rgb6[256][3],
                                           const uint8_t top_rgb6[256][3],
                                           uint8_t screen_rgb6[256][3])
{
    if (!middle_rgb6 || !top_rgb6 || !screen_rgb6) return;
    memcpy(screen_rgb6, middle_rgb6, 256u * 3u);
    memcpy(screen_rgb6 + 16, top_rgb6, 16u * 3u);
    if (!pixels || width < 320 || height < 200) return;
    for (int y = 0; y < 200; ++y) {
        if (y >= 31 && y < 170) continue;
        uint8_t *row = pixels + (size_t)y * (size_t)width;
        for (int x = 0; x < 320; ++x)
            if (row[x] < 16u) row[x] += 16u;
    }
}
