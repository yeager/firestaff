#include "theron_v1_source_plane_mask.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Text protocol for the original-instruction differential test. */
static int process_cases(void) {
    unsigned int a, b, c, d, mask, color;
    int fields;
    while ((fields = scanf("%u %u %u %u %u %u", &a, &b, &c, &d,
                            &mask, &color)) != EOF) {
        uint8_t planes[4];
        if (fields != 6 || (a | b | c | d | mask | color) > 255u) return 1;
        planes[0] = (uint8_t)a;
        planes[1] = (uint8_t)b;
        planes[2] = (uint8_t)c;
        planes[3] = (uint8_t)d;
        theron_v1_source_plane_mask(planes, (uint8_t)mask, (uint8_t)color);
        if (printf("%u %u %u %u\n", planes[0], planes[1],
                   planes[2], planes[3]) < 0) return 1;
    }
    return ferror(stdin) || ferror(stdout);
}

static int process_tiles(void) {
    unsigned int value, mask, color;
    int status;
    while ((status = scanf("%u", &value)) != EOF) {
        uint8_t tile[32];
        if (status != 1 || value > 255u) return 1;
        tile[0] = (uint8_t)value;
        for (unsigned int i = 1u; i < 32u; ++i) {
            if (scanf("%u", &value) != 1 || value > 255u) return 1;
            tile[i] = (uint8_t)value;
        }
        if (scanf("%u %u", &mask, &color) != 2 || mask > 255u || color > 255u)
            return 1;
        theron_v1_source_plane_mask_tile(tile, (uint8_t)mask, (uint8_t)color);
        for (unsigned int i = 0u; i < 32u; ++i)
            if (printf("%u%c", (unsigned int)tile[i], i == 31u ? '\n' : ' ') < 0)
                return 1;
    }
    return ferror(stdin) || ferror(stdout);
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--cases") == 0) return process_cases();
    if (argc == 2 && strcmp(argv[1], "--tiles") == 0) return process_tiles();
    if (argc != 1) return 1;
    theron_v1_source_plane_mask(0, 0u, 0u);
    theron_v1_source_plane_mask_tile(0, 0u, 0u);
    for (unsigned int mask = 0u; mask < 256u; ++mask)
        for (unsigned int color = 0u; color < 16u; ++color) {
            uint8_t tile[32];
            for (unsigned int i = 0u; i < 32u; ++i)
                tile[i] = (uint8_t)(i * 73u + mask);
            theron_v1_source_plane_mask_tile(tile, (uint8_t)mask, (uint8_t)color);
            for (unsigned int i = 0u; i < 32u; ++i) {
                unsigned int plane = (i >= 16u ? 2u : 0u) + i % 2u;
                unsigned int old = (uint8_t)(i * 73u + mask);
                assert(tile[i] == ((old & (mask ^ 255u)) |
                    ((color & (1u << plane)) ? mask : 0u)));
            }
        }
    for (unsigned int old = 0u; old < 256u; ++old)
        for (unsigned int mask = 0u; mask < 256u; ++mask)
            for (unsigned int color = 0u; color < 16u; ++color) {
                uint8_t planes[4], original[4];
                for (unsigned int p = 0u; p < 4u; ++p)
                    original[p] = planes[p] = (uint8_t)(old ^ (p * 0x55u));
                theron_v1_source_plane_mask(planes, (uint8_t)mask, (uint8_t)color);
                for (unsigned int p = 0u; p < 4u; ++p)
                    for (unsigned int bit = 0u; bit < 8u; ++bit) {
                        unsigned int expected = (mask & (1u << bit))
                            ? ((color >> p) & 1u) : ((original[p] >> bit) & 1u);
                        assert(((planes[p] >> bit) & 1u) == expected);
                    }
            }
    return 0;
}
