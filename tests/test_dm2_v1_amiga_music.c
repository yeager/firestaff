/* Device-independent ProTracker render and optional SDL transport regression. */
#include "dm2_v1_amiga_music.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static void check(int ok, const char *what)
{
    if (!ok) { fprintf(stderr, "FAIL: %s\n", what); ++failures; }
}
static void put32(uint8_t *p, unsigned n)
{
    p[0] = (uint8_t)(n >> 24); p[1] = (uint8_t)(n >> 16);
    p[2] = (uint8_t)(n >> 8); p[3] = (uint8_t)n;
}
int main(void)
{
    /* An original-data-free P41A with one looping square-wave sample. */
    uint8_t input[365] = {0};
    int16_t a[8192], b[8192];
    DM2_V1_AmigaMusicDecoder *first, *second;
    memcpy(input, "P41A", 4);
    input[5] = 1; input[6] = 1;
    put32(input + 8, 40);  /* tracks at 44 */
    put32(input + 12, 32); /* table at 36 */
    put32(input + 16, 296); /* samples at 300 */
    input[24] = 0; input[25] = 32; /* sample size in words */
    input[30] = 0; input[31] = 32; /* loop size in words */
    input[33] = 64;
    input[44] = 2; input[45] = 0x10;
    for (unsigned i = 0; i < 64; ++i)
        input[300 + i] = (i & 8u) ? 64 : 192;
    first = dm2_v1_amiga_music_decoder_open(input, sizeof(input));
    second = dm2_v1_amiga_music_decoder_open(input, sizeof(input));
    check(first && second, "synthetic P41A opens in libxmp");
    if (first && second) {
        check(dm2_v1_amiga_music_decoder_render(first, a, sizeof(a)) &&
              dm2_v1_amiga_music_decoder_render(second, b, sizeof(b)),
              "stereo PCM renders");
        check(memcmp(a, b, sizeof(a)) == 0, "independent renders agree");
        int nonzero = 0;
        for (size_t i = 0; i < sizeof(a) / sizeof(a[0]); ++i)
            nonzero |= a[i] != 0;
        check(nonzero, "render contains audible sample data");
        check(!dm2_v1_amiga_music_decoder_render(first, a, 3),
              "reject unaligned stereo output");
    }
    dm2_v1_amiga_music_decoder_close(first);
    dm2_v1_amiga_music_decoder_close(second);
    check(!dm2_v1_amiga_music_decoder_open(input, 16), "reject truncated input");
    if (getenv("FIRESTAFF_TEST_SDL_MUSIC")) {
        DM2_V1_AmigaMusic *music = dm2_v1_amiga_music_create();
        check(music && dm2_v1_amiga_music_play(music, input, sizeof(input),
                                                2, 128, 64, 1),
              "open paused SDL music stream");
        check(dm2_v1_amiga_music_track(music) == 2, "track ownership");
        dm2_v1_amiga_music_set_paused(music, 0);
        dm2_v1_amiga_music_set_volume(music, 0, 128);
        dm2_v1_amiga_music_stop(music);
        check(dm2_v1_amiga_music_track(music) == -1, "stop releases track");
        dm2_v1_amiga_music_destroy(music);
    }
    return failures ? 1 : 0;
}
