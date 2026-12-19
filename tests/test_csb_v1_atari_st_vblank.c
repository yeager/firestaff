#include "csb_v1_atari_st_vblank.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    CSB_V1_AtariStVBlank *vblank;
    unsigned palette_calls;
    unsigned original_calls;
    int inject_two_vblanks;
} TestState;

static void palette_start(void *context)
{
    TestState *state = context;
    ++state->palette_calls;
}

static void original_handler(void *context)
{
    TestState *state = context;
    ++state->original_calls;
    if (state->inject_two_vblanks && state->original_calls == 1u) {
        if (!csb_v1_atari_st_vblank_deliver(state->vblank) ||
            !csb_v1_atari_st_vblank_deliver(state->vblank))
            state->inject_two_vblanks = 0;
    }
}

static int check_pal_cadence(unsigned display_hz)
{
    CSB_V1_AtariStVBlank vblank;
    TestState state = { &vblank, 0u, 0u, 0 };
    uint32_t previous_ms = 0u;
    uint16_t remainder = 0u;
    unsigned frame;

    csb_v1_atari_st_vblank_init(&vblank, palette_start, original_handler, &state);
    /* Feed simulated SDL millisecond timestamps to the source clock.
     * Skipped host frames must leave the same number of PAL interrupts. */
    for (frame = 1u; frame <= display_hz * 10u; ++frame) {
        uint32_t now_ms;
        if (frame % 23u == 0u && frame != display_hz * 10u) continue;
        now_ms = (uint32_t)((uint64_t)frame * 1000u / display_hz);
        csb_v1_atari_st_vblank_advance_ms(&vblank, &remainder,
                                         now_ms - previous_ms);
        previous_ms = now_ms;
        if (vblank.received_count != now_ms / 20u ||
            remainder != (now_ms % 20u) * 50u) return 0;
    }
    return previous_ms == 10000u && remainder == 0u &&
        vblank.received_count == 500u && state.palette_calls == 500u &&
        state.original_calls == 500u;
}

int main(void)
{
    CSB_V1_AtariStVBlank vblank;
    TestState state = { &vblank, 0u, 0u, 1 };
    uint16_t remainder = 0u;

    {
        static const unsigned display_rates[] = {50u, 60u, 70u, 120u, 144u};
        for (size_t i = 0; i < sizeof(display_rates) / sizeof(display_rates[0]); ++i) {
            if (!check_pal_cadence(display_rates[i])) {
                fprintf(stderr, "Atari PAL cadence failed at %u Hz display rate\n",
                        display_rates[i]);
                return 1;
            }
        }
    }

    {
        /* ST channel values 0..7 become STE nibbles 0,2,..14 in
         * Hatari screen.c Screen_SetupRGBTable, then replicate to RGB8. */
        static const uint8_t expected[8] = {0, 34, 68, 102, 136, 170, 204, 238};
        uint8_t rgb6[256][3] = {{0}}, rgb8[256][3] = {{0}};
        for (int i = 0; i < 256; ++i)
            for (int c = 0; c < 3; ++c)
                rgb6[i][c] = (uint8_t)(((i + c) % 8) * 9);
        if (!csb_v1_atari_st_palette_rgb6_to_rgb8(rgb6, rgb8)) return 1;
        for (int i = 0; i < 256; ++i)
            for (int c = 0; c < 3; ++c)
                if (rgb8[i][c] != expected[(i + c) % 8]) return 1;
        rgb6[0][0] = 8;
        if (csb_v1_atari_st_palette_rgb6_to_rgb8(rgb6, rgb8)) return 1;
    }

    csb_v1_atari_st_vblank_init(&vblank, palette_start, original_handler,
                                 &state);
    if (!csb_v1_atari_st_vblank_deliver(&vblank) ||
        state.palette_calls != 3u || state.original_calls != 3u ||
        vblank.received_count != 3u || vblank.palette_start_count != 3u ||
        vblank.original_handler_count != 3u ||
        vblank.maximum_concurrent_count != 3u || vblank.concurrent_count != 0u ||
        vblank.handling || vblank.interrupt_priority_mask != 4) {
        return 1;
    }
    if (csb_v1_atari_st_vblank_deliver(NULL)) return 1;
    state.palette_calls = state.original_calls = 0u;
    state.inject_two_vblanks = 0;
    csb_v1_atari_st_vblank_init(&vblank, palette_start, original_handler,
                                 &state);
    /* A 220 ms idle wait and the same elapsed time split by early input
     * must deliver the same eleven PAL interrupts. */
    csb_v1_atari_st_vblank_advance_ms(&vblank, &remainder, 220u);
    if (vblank.received_count != 11u || remainder != 0u) return 1;
    csb_v1_atari_st_vblank_init(&vblank, palette_start, original_handler,
                                 &state);
    csb_v1_atari_st_vblank_advance_ms(&vblank, &remainder, 19u);
    if (vblank.received_count != 0u || remainder != 950u) return 1;
    csb_v1_atari_st_vblank_advance_ms(&vblank, &remainder, 1u);
    csb_v1_atari_st_vblank_advance_ms(&vblank, &remainder, 37u);
    csb_v1_atari_st_vblank_advance_ms(&vblank, &remainder, 163u);
    if (vblank.received_count != 11u || remainder != 0u ||
        vblank.palette_start_count != 11u ||
        vblank.original_handler_count != 11u) return 1;
    {
        static uint8_t pixels[320 * 200];
        uint8_t middle[256][3] = {{0}}, top[256][3] = {{0}};
        uint8_t screen[256][3];
        memset(pixels, 3, sizeof(pixels));
        pixels[0] = 0x80u; /* Host indices remain unchanged. */
        middle[3][0] = 9u;
        top[3][0] = 63u;
        csb_v1_atari_st_palette_encode_screen(pixels, 320, 200,
                                               middle, top, screen);
        if (pixels[0] != 0x80u || pixels[30 * 320] != 19u ||
            pixels[31 * 320] != 3u || pixels[169 * 320] != 3u ||
            pixels[170 * 320] != 19u || pixels[199 * 320] != 19u ||
            screen[3][0] != 9u || screen[19][0] != 63u) return 1;
    }
    csb_v1_atari_st_vblank_init(&vblank, NULL, NULL, NULL);
    if (csb_v1_atari_st_vblank_deliver(&vblank)) return 1;
    puts("csb_atari_vblank: retained concurrent VBlanks and palette starts");
    return 0;
}
