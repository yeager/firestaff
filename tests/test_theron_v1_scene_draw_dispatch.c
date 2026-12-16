#include "theron_v1_scene_draw_dispatch.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned user_byte(const unsigned char *raw, size_t offset)
{
    return raw[(offset / 2048u) * 2352u + 16u + offset % 2048u];
}

int main(int argc, char **argv)
{
    TheronV1SceneDrawDispatchSource source, before;
    const uint8_t *record;
    size_t length;
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long size = ftell(f);
    assert(size > 0 && !fseek(f, 0, SEEK_SET));
    unsigned char *raw = malloc((size_t)size);
    assert(raw && fread(raw, 1, (size_t)size, f) == (size_t)size);
    fclose(f);
    int jp = !strcmp(argv[2], "b7afb338ad31be1025b53f9aff12d73a");
    size_t bank = (jp ? 0x81800u : 0x82000u) + 11u * 8192u;
    size_t table = bank + (jp ? 0x14c5u : 0x1465u);
    assert(theron_v1_scene_draw_dispatch_read(raw, (size_t)size, argv[2], &source));
    assert(source.pointers[0] == (jp ? 0x9577u : 0x9517u));
    assert(source.pointers[88] == (jp ? 0x9898u : 0x981au));
    for (unsigned i = 0; i < THERON_SCENE_DRAW_DISPATCH_ENTRIES; ++i) {
        unsigned pointer = user_byte(raw, table + i) |
                           (user_byte(raw, table + 89u + i) << 8);
        assert(source.pointers[i] == pointer);
        if (i == 0x40u) continue;
        assert(theron_v1_scene_draw_dispatch_record(&source, (uint8_t)i,
                                                    &record, &length));
        uint8_t scratch[256], untouched[256];
        size_t written = 999;
        memset(scratch, 0x5a, sizeof scratch);
        memcpy(untouched, scratch, sizeof scratch);
        assert(!theron_v1_scene_draw_dispatch_copy(&source, (uint8_t)i,
                                                   scratch, length, &written));
        assert(written == 999 && !memcmp(scratch, untouched, sizeof scratch));
        assert(theron_v1_scene_draw_dispatch_copy(&source, (uint8_t)i,
                                                 scratch, sizeof scratch, &written));
        assert(written == length + 1 && !memcmp(scratch, record, written));
        size_t j = 0;
        do {
            assert(record[j] == user_byte(raw, bank + (pointer & 0x1fffu) + j));
        } while (record[j++] && j < 256u);
        assert(j == length + 1u && !record[length]);
    }
    before = source;
    assert(!theron_v1_scene_draw_dispatch_read(raw, (size_t)size, "unknown", &source));
    assert(!memcmp(&source, &before, sizeof source));
    record = NULL; length = 123;
    assert(!theron_v1_scene_draw_dispatch_record(&source, 0x40u, &record, &length));
    assert(!theron_v1_scene_draw_dispatch_record(&source, 0x59u, &record, &length));
    assert(!record && length == 123);
    free(raw);
    puts("PASS: authentic indexed scene draw records");
    return 0;
}
