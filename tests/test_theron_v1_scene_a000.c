#include "theron_v1_scene_a000.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned calls; bool fail; } Reader;

static bool tile_read(void *context, uint8_t x, uint8_t y, uint8_t *tile)
{
    Reader *r = context;
    assert(x < 32 && y < 32);
    ++r->calls;
    if (r->fail) return false;
    *tile = (uint8_t)(x * 7u + y * 13u);
    return true;
}

static int run(const char *path, const char *md5)
{
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 1;
    long size = ftell(f);
    if (size <= 0 || fseek(f, 0, SEEK_SET)) return 1;
    uint8_t *bytes = malloc((size_t)size);
    if (!bytes || fread(bytes, 1, (size_t)size, f) != (size_t)size) return 1;
    fclose(f);
    TheronV1SceneA000Source source;
    assert(theron_v1_scene_a000_read(bytes, (size_t)size, md5, &source));
    bytes[0] ^= 1;
    TheronV1SceneA000Source saved = source;
    assert(!theron_v1_scene_a000_read(bytes, (size_t)size, md5, &source));
    assert(!memcmp(&source, &saved, sizeof source));
    free(bytes);
    static const int dx[4] = {0,1,0,-1}, dy[4] = {-1,0,1,0};
    for (unsigned call = 0; call < 2; ++call)
        for (unsigned facing = 0; facing < 4; ++facing)
            for (unsigned x = 0; x < 128; ++x)
                for (unsigned y = 0; y < 128; ++y) {
                    unsigned right = (facing + 1u) & 3u;
                    uint8_t a = source.calls[call][3], b = source.calls[call][4];
                    uint8_t tx = (uint8_t)(x + dx[facing]*a + dx[right]*b);
                    uint8_t ty = (uint8_t)(y + dy[facing]*a + dy[right]*b);
                    bool inside = tx < 32 && ty < 32;
                    Reader reader = {0};
                    TheronV1SceneA000Result out;
                    assert(theron_v1_scene_a000_project(&source, call, x, y, facing,
                        32, 32, tile_read, &reader, &out));
                    assert(out.target.x == tx && out.target.y == ty);
                    assert(out.target.final_direction == right && reader.calls == (unsigned)inside);
                    uint8_t value = inside ? (uint8_t)(tx*7u + ty*13u) : 0;
                    assert(out.tile == value && out.returned_x == (value & 0xe0u));
                }
    Reader reader = {0, true};
    TheronV1SceneA000Result out, before;
    memset(&out, 0x55, sizeof out); before = out;
    assert(!theron_v1_scene_a000_project(&source, 0, 10, 10, 0, 32, 32,
        tile_read, &reader, &out));
    assert(reader.calls == 1 && !memcmp(&out, &before, sizeof out));
    assert(!theron_v1_scene_a000_project(&source, 2, 0, 0, 0, 32, 32, tile_read, &reader, &out));
    assert(!theron_v1_scene_a000_project(&source, 0, 0, 0, 4, 32, 32, tile_read, &reader, &out));
    return 0;
}

int main(void)
{
    const char *jp = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us = getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp, "b7afb338ad31be1025b53f9aff12d73a")) return 1;
    if (us && run(us, "f23601102138f87c33025877767ebf76")) return 1;
    puts("PASS: authenticated A000 target and tile projection");
    return 0;
}
