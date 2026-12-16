#include "theron_v1_scene_record_bounds.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    uint8_t table[64], expected[64];
    memset(table, 0xa5, sizeof table);
    memset(expected, 0xa5, sizeof expected);
    if (!strcmp(argv[2], "f23601102138f87c33025877767ebf76")) {
        assert(!theron_v1_scene_record_bounds_jp(raw, (size_t)length, argv[2],
            0, 0, table, sizeof table));
        assert(!memcmp(table, expected, sizeof table));
        free(raw);
        puts("PASS: US source is outside the JP record mapping");
        return 0;
    }
    /* Cold JP $6D:DA6D selects $75:71D8, then $D55F stores
     * $00AF, $05DC, $0032. Compare every destination byte. */
    const uint16_t words[] = {0x00af, 0x05dc, 0x0032};
    for (unsigned i = 0; i < 3; ++i) {
        unsigned base = 3u + i * 16u;
        expected[base] = expected[base + 8] = (uint8_t)words[i];
        expected[base + 4] = expected[base + 12] = (uint8_t)(words[i] >> 8);
    }
    assert(theron_v1_scene_record_bounds_jp(raw, (size_t)length, argv[2],
        0, 3, table, sizeof table));
    assert(!memcmp(table, expected, sizeof table));
    memset(table, 0xa5, sizeof table);
    assert(theron_v1_scene_record_bounds_jp(raw, (size_t)length, argv[2],
        7, 3, table, sizeof table));
    assert(!memcmp(table, expected, sizeof table));
    memset(expected, 0xa5, sizeof expected);
    memset(table, 0xa5, sizeof table);
    assert(!theron_v1_scene_record_bounds_jp(raw, (size_t)length, "unknown",
        0, 3, table, sizeof table));
    assert(!theron_v1_scene_record_bounds_jp(raw, (size_t)length, argv[2],
        0xffff, 3, table, sizeof table));
    assert(!theron_v1_scene_record_bounds_jp(raw, (size_t)length, argv[2],
        0, 3, table, 46));
    raw[0] ^= 1u;
    assert(!theron_v1_scene_record_bounds_jp(raw, (size_t)length, argv[2],
        0, 3, table, sizeof table));
    assert(!theron_v1_scene_record_bounds_jp(raw, 32, argv[2],
        0, 3, table, sizeof table));
    assert(!memcmp(table, expected, sizeof table));
    free(raw);
    puts("PASS: authenticated JP scene record bounds");
    return 0;
}
