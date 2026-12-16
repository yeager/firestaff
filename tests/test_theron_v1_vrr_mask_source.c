#include "theron_v1_vrr_mask_source.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Protocol used by verify_theron_pce_fast_vram_rmw.py. */
static int tiles(void) {
    unsigned int n, mask, control;
    int status;
    while ((status = scanf("%u", &n)) != EOF) {
        uint8_t source[32], result[32];
        if (status != 1 || n > 255) return 1;
        source[0] = (uint8_t)n;
        for (unsigned int i = 1; i < 32; ++i) {
            if (scanf("%u", &n) != 1 || n > 255) return 1;
            source[i] = (uint8_t)n;
        }
        if (scanf("%u %u", &mask, &control) != 2 || mask > 255 || control > 255 ||
            !theron_v1_vrr_mask_buffer(source, 0, 8, (uint8_t)mask,
                                       (uint8_t)control, result)) return 1;
        for (unsigned int i = 0; i < 32; ++i)
            if (printf("%u%c", result[i], i == 31 ? '\n' : ' ') < 0) return 1;
    }
    return ferror(stdin) || ferror(stdout);
}

int main(int argc, char **argv) {
    uint8_t source[32], result[32];
    if (argc == 2 && strcmp(argv[1], "--tiles") == 0) return tiles();
    if (argc != 1) return 1;
    for (unsigned int i = 0; i < 32; ++i) source[i] = (uint8_t)(i * 73 + 19);
    for (unsigned int first = 0; first < 8; ++first)
        for (unsigned int height = 1; height <= 8; ++height)
            for (unsigned int mask = 0; mask < 256; ++mask)
                for (unsigned int control = 0; control < 16; ++control) {
                    assert(theron_v1_vrr_mask_buffer(source, (uint8_t)first,
                        (uint8_t)height, (uint8_t)mask, (uint8_t)control, result));
                    for (unsigned int i = 0; i < 32; ++i) {
                        unsigned int row = (i % 16) / 2;
                        unsigned int plane = (i / 16) * 2 + i % 2;
                        unsigned int expected = source[i];
                        if (row >= first && row < first + height)
                            expected = (source[i] & (mask ^ 255)) |
                                ((control & (1u << plane)) ? mask : 0);
                        assert(result[i] == expected);
                    }
                }
    memset(result, 0x55, sizeof(result));
    assert(!theron_v1_vrr_mask_buffer(NULL, 0, 1, 0, 0, result));
    assert(!theron_v1_vrr_mask_buffer(source, 8, 1, 0, 0, result));
    assert(!theron_v1_vrr_mask_buffer(source, 0, 0, 0, 0, result));
    assert(!theron_v1_vrr_mask_buffer(source, 0, 9, 0, 0, result));
    assert(!theron_v1_vrr_mask_buffer(source, 0, 1, 0, 0, NULL));
    for (unsigned int i = 0; i < 32; ++i) assert(result[i] == 0x55);
    assert(theron_v1_vrr_mask_buffer(source, 0, 8, 0, 0, source));
    return 0;
}
