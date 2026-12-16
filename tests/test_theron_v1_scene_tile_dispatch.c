#include "theron_v1_scene_tile_dispatch.h"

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
    TheronV1SceneTileDispatchSource source, before;
    TheronV1SceneTileDispatchTarget target, unchanged;
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    unsigned char *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    int jp = !strcmp(argv[2], "b7afb338ad31be1025b53f9aff12d73a");
    size_t table = (jp ? 0x81800u : 0x82000u) + 11u * 8192u +
                   (jp ? 0x14c5u : 0x1465u);
    assert(theron_v1_scene_tile_dispatch_read(raw, (size_t)length, argv[2], &source));
    assert(source.pointers[0] == (jp ? 0x9577u : 0x9517u));
    assert(source.pointers[88] == (jp ? 0x9898u : 0x981au));
    for (unsigned i = 0; i < THERON_SCENE_TILE_DISPATCH_ENTRIES; ++i) {
        unsigned pointer = user_byte(raw, table + i) |
                           (user_byte(raw, table + 89u + i) << 8);
        assert(source.pointers[i] == pointer);
        if (i == 0x40u) continue;
        assert(theron_v1_scene_tile_dispatch_target(&source, (uint8_t)i, &target));
        assert(target.source_pointer == pointer && target.bank == 0x6cu &&
               target.address == (0xc000u | (pointer & 0x1fffu)));
    }
    before = source;
    assert(!theron_v1_scene_tile_dispatch_read(raw, (size_t)length, "unknown", &source));
    assert(!memcmp(&source, &before, sizeof source));
    memset(&target, 0x5a, sizeof target);
    unchanged = target;
    assert(!theron_v1_scene_tile_dispatch_target(&source, 0x40u, &target));
    assert(!theron_v1_scene_tile_dispatch_target(&source, 0x59u, &target));
    assert(!memcmp(&target, &unchanged, sizeof target));
    free(raw);
    puts("PASS: authentic indexed scene tile dispatch");
    return 0;
}
