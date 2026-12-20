#include "csb_v1_fmtowns_swoosh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)
static unsigned hash(const uint8_t *p, size_t n) {
    unsigned h = 2166136261u;
    while (n--) { h ^= *p++; h *= 16777619u; }
    return h;
}
static int test_timing_and_pcm(void)
{
    CSB_V1_FmtownsSwoosh s;
    unsigned i;
    memset(&s, 0, sizeof(s));
    {
        const uint8_t input[] = {0, 127, 128, 255};
        int8_t output[4];
        CHECK(csb_v1_fmtowns_swoosh_signed_pcm(input, 4, output, 4));
        CHECK(output[0] == 127 && output[1] == 0 &&
              output[2] == 0 && output[3] == -127);
    }
    { const uint8_t input[] = {128, 255}; int8_t output[2];
      CHECK(!csb_v1_fmtowns_swoosh_signed_pcm(input, 2, output, 1)); }
    /* SWSH.C:2946-2963,3010-3031: F31 pre-decrements.
     * The initial 20 waits 19 blanks; 0/1 waits zero and 2 waits one. */
    {
        static const unsigned at[] = {19, 19, 19, 19, 19, 20, 21, 22, 23, 23};
        int step = 0;
        for (i = 1; i <= 40; ++i) {
            int event = csb_v1_fmtowns_swoosh_vbl(&s, 1);
            while (step < 10 && i == at[step]) ++step;
            CHECK(event == (i == 19 ? CSB_FMTOWNS_SWOOSH_START_AUDIO : 0));
            CHECK(s.palette_step == step);
            CHECK(s.sound_wait_finished == (i >= 23));
        }
    }
    /* ANIMTOWN.C G8170/G8171 entries persist in the final palette. */
    for (unsigned c = 0; c < 3; ++c) {
        CHECK(s.palette_rgb6[11][c] == 63);
        CHECK(s.palette_rgb6[12][c] == 47);
        CHECK(s.palette_rgb6[13][c] == 31);
    }
    CHECK(s.palette_step == 10 && s.palette_rgb6[8][0] == 0 &&
          s.palette_rgb6[15][0] == 63 && s.palette_rgb6[15][2] == 0);
    memset(&s, 0, sizeof(s));
    for (i = 0; i < 23; ++i) CHECK(csb_v1_fmtowns_swoosh_vbl(&s, 0) >= 0);
    CHECK(s.palette_step == 10 && !s.sound_wait_finished);
    for (i = 0; i < 300; ++i) CHECK(csb_v1_fmtowns_swoosh_vbl(&s, 0) == 0);
    CHECK(csb_v1_fmtowns_swoosh_vbl(&s, 1) == 0);
    for (i = 0; i < 119; ++i) CHECK(csb_v1_fmtowns_swoosh_vbl(&s, 1) == 0);
    CHECK(csb_v1_fmtowns_swoosh_vbl(&s, 1) == CSB_FMTOWNS_SWOOSH_START_TITLE);
    CHECK(csb_v1_fmtowns_swoosh_vbl(&s, 1) == 0);
    return 0;
}
int main(int argc, char **argv)
{
    CSB_V1_FmtownsSwoosh s;
    uint8_t pixels[CSB_FMTOWNS_SWOOSH_PIXELS];
    uint8_t *exe;
    const uint8_t *pcm;
    size_t pcm_size, n;
    int8_t signed_pcm[CSB_FMTOWNS_SWOOSH_PCM_BYTES];
    FILE *f;
    const char *path = argc == 2 ? argv[1] : getenv("FIRESTAFF_CSB_FMTOWNS_ANIMTW");
    CHECK(test_timing_and_pcm() == 0);
    if (argc == 2 && strcmp(argv[1], "--synthetic") == 0) {
        puts("F31 FTL synthetic palette, audio and VBL sequencing passed");
        return 0;
    }
    if (!path || !(f = fopen(path, "rb"))) return 77;
    CHECK(fseek(f, 0, SEEK_END) == 0);
    { long length = ftell(f); CHECK(length > 0 && length < 4000000); n = (size_t)length; }
    CHECK(fseek(f, 0, SEEK_SET) == 0);
    exe = malloc(n); CHECK(exe);
    CHECK(fread(exe, 1, n, f) == n); fclose(f);
    CHECK(!csb_v1_fmtowns_swoosh_init(&s, exe, 100, pixels, sizeof(pixels), &pcm, &pcm_size));
    CHECK(!pcm && !pcm_size);
    CHECK(csb_v1_fmtowns_swoosh_init(&s, exe, n, pixels, sizeof(pixels), &pcm, &pcm_size));
    CHECK(hash(pixels, sizeof(pixels)) == 0xb197c4d4u);
    CHECK(pcm_size == CSB_FMTOWNS_SWOOSH_PCM_BYTES);
    CHECK(csb_v1_fmtowns_swoosh_signed_pcm(pcm, pcm_size, signed_pcm, sizeof(signed_pcm)));
    CHECK(signed_pcm[0] == 0);
    exe[53420] ^= 1;
    CHECK(!csb_v1_fmtowns_swoosh_init(&s, exe, n, pixels, sizeof(pixels), &pcm, &pcm_size));
    free(exe);
    puts("F31 FTL source, palette, audio and VBL sequencing passed");
    return 0;
}
