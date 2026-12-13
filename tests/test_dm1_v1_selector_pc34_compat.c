#include "dm1_v1_selector_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>

/* Independent per-column SELECTOR.C F8360_:627-648 oracle. The source
 * draws left, right, then G8231's same-x aperture; expected pixels never
 * call the compositor. Nonperiodic columns expose an erroneous source0. */
static unsigned char selector_expected_pixel(
    unsigned int step, unsigned int x, unsigned int y,
    const unsigned char *entrance, const unsigned char *left,
    const unsigned char *right, const unsigned char *aperture)
{
    unsigned int shift = step * 4u;
    unsigned char pixel = entrance[y * 320u + x];
    if (y < 33u || y >= 194u || x >= 233u) return pixel;
    unsigned int row = y - 33u;
    if (x < 224u && row < 136u) pixel = aperture[row * 224u + x];
    if (shift < 105u && x < 105u - shift)
        pixel = left[row * 105u + x + shift];
    if (shift < 128u && x >= 105u + shift)
        pixel = right[row * 128u + x - 105u - shift];
    if (step && shift <= 128u) {
        unsigned int first = shift < 105u ? 105u - shift : 0u;
        unsigned int end = shift + 105u;
        if (end > 233u) end = 233u;
        if (x >= first && x < end)
            pixel = x < 224u && row < 136u
                ? aperture[row * 224u + x] : entrance[y * 320u + x];
    }
    return pixel;
}

static int test_selector_source_columns(void)
{
    static unsigned char entrance[320u * 200u], left[105u * 161u];
    static unsigned char right[128u * 161u], aperture[224u * 136u];
    static unsigned char frame[320u * 200u];
    static const unsigned int boundaries[][3] = {
        {1u, 101u, 8u}, {15u, 45u, 120u}, {26u, 1u, 208u}, {27u, 0u, 213u}
    };
    for (unsigned int y = 0u; y < 200u; ++y)
        for (unsigned int x = 0u; x < 320u; ++x)
            entrance[y * 320u + x] = (unsigned char)((x * 7u + y * 11u + 17u) % 251u);
    for (unsigned int y = 0u; y < 161u; ++y) {
        for (unsigned int x = 0u; x < 105u; ++x)
            left[y * 105u + x] = (unsigned char)((x * 3u + y * 17u + 31u) % 251u);
        for (unsigned int x = 0u; x < 128u; ++x)
            right[y * 128u + x] = (unsigned char)((x * 5u + y * 19u + 67u) % 251u);
    }
    for (unsigned int y = 0u; y < 136u; ++y)
        for (unsigned int x = 0u; x < 224u; ++x)
            aperture[y * 224u + x] = (unsigned char)((x * 13u + y * 23u + 113u) % 251u);

    /* Original right width128/G8248=4 gives steps0..31, including the
     * closed first frame and four remaining right-panel columns at31. */
    for (unsigned int step = 0u; step < 32u; ++step) {
        if (!DM1_V1_Selector_ComposeFramePc34(
                entrance, 320u, 200u, left, 105u, 161u, right, 128u, 161u,
                aperture, 224u, 136u, step, frame, sizeof(frame))) return 0;
        for (unsigned int y = 0u; y < 200u; ++y)
            for (unsigned int x = 0u; x < 320u; ++x) {
                unsigned char expected = selector_expected_pixel(
                    step, x, y, entrance, left, right, aperture);
                if (frame[y * 320u + x] != expected) {
                    fprintf(stderr, "FAIL: F8360 step%u pixel%u,%u actual%u expected%u\n",
                        step, x, y, (unsigned int)frame[y * 320u + x], (unsigned int)expected);
                    return 0;
                }
            }
        /* Named source boundary controls also cover each region's two
         * neighboring columns; the full image check includes screen crop. */
        for (unsigned int i = 0u; i < sizeof(boundaries) / sizeof(boundaries[0]); ++i)
            if (step == boundaries[i][0]) {
                unsigned int first = boundaries[i][1], end = first + boundaries[i][2];
                if (frame[33u * 320u + first] != aperture[first] ||
                    frame[33u * 320u + end - 1u] != aperture[end - 1u] ||
                    (first && frame[33u * 320u + first - 1u] != left[first - 1u + step * 4u]) ||
                    frame[33u * 320u + end] != right[0]) return 0;
            }
        if (step == 0u && (frame[33u * 320u + 104u] != left[104u] ||
                          frame[33u * 320u + 105u] != right[0])) return 0;
        if (step == 31u && (frame[33u * 320u + 223u] != aperture[223u] ||
                           frame[33u * 320u + 229u] != right[0] ||
                           frame[33u * 320u + 232u] != right[3])) return 0;
    }
    puts("PASS: all32 original F8360 frames preserve independent source columns and crop");
    return 1;
}

int main(void) {
    const char* path = getenv("FIRESTAFF_DM1_I34E_SELECTOR");
    unsigned char* pixels = NULL;
    unsigned int count = 0u;
    unsigned int i;
    unsigned int hash = 2166136261u;
    if (!test_selector_source_columns()) return 1;
    if (!path || !path[0]) {
        puts("SKIP: FIRESTAFF_DM1_I34E_SELECTOR is not configured");
        return 0;
    }
    if (!DM1_V1_Selector_ExtractDungeonViewPc34(path, &pixels, &count) ||
        count != 224u * 136u) {
        fprintf(stderr, "FAIL: could not extract authenticated I34E selector view\n");
        free(pixels);
        return 1;
    }
    for (i = 0u; i < count; ++i) hash = (hash ^ pixels[i]) * 16777619u;
    if (hash != 0x00c6756au) {
        fprintf(stderr, "FAIL: I34E selector view checksum %08x\n", hash);
        return 1;
    }
    {
        unsigned char entrance[320u * 200u];
        unsigned char left[105u * 161u];
        unsigned char right[127u * 161u];
        unsigned char frame[320u * 200u];
        unsigned int i;
        for (i = 0u; i < sizeof(entrance); ++i) entrance[i] = 1u;
        for (i = 0u; i < sizeof(left); ++i) left[i] = (unsigned char)(i % 16u);
        for (i = 0u; i < sizeof(right); ++i) right[i] = (unsigned char)(i % 16u);
        if (!DM1_V1_Selector_ComposeFramePc34(
                entrance, 320u, 200u, left, 105u, 161u, right, 127u, 161u,
                pixels, 224u, 136u, 0u, frame, sizeof(frame)) ||
            frame[33u * 320u] != left[0] ||
            frame[33u * 320u + 105u] != right[0] ||
            !DM1_V1_Selector_ComposeFramePc34(
                entrance, 320u, 200u, left, 105u, 161u, right, 127u, 161u,
                pixels, 224u, 136u, 1u, frame, sizeof(frame)) ||
            frame[33u * 320u] != left[4] ||
            frame[33u * 320u + 109u] != right[0]) {
            fprintf(stderr, "FAIL: source F8360 entrance composition\n");
            free(pixels);
            return 1;
        }
    }
    free(pixels);
    puts("PASS: authenticated I34E selector view matches the DOS IMG3 decode");
    return 0;
}
