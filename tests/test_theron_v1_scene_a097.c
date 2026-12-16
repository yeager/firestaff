#include "theron_v1_scene_a097.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path, const char *md5)
{
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 1;
    long size = ftell(f);
    if (size <= 0 || fseek(f, 0, SEEK_SET)) return 1;
    uint8_t *bytes = malloc((size_t)size);
    if (!bytes || fread(bytes, 1, (size_t)size, f) != (size_t)size) return 1;
    fclose(f);
    TheronV1SceneA097Source src;
    assert(theron_v1_scene_a097_read(bytes, (size_t)size, md5, &src));
    assert(src.fill_pair[0] == 0 && src.fill_pair[1] == 0);
    assert(src.first_args[0] == 3 && src.first_args[1] == 0xfe);
    assert(src.second_args[0] == 3 && src.second_args[1] == 2);
    bytes[0] ^= 1;
    TheronV1SceneA097Source saved = src;
    assert(!theron_v1_scene_a097_read(bytes, (size_t)size, md5, &src));
    assert(!memcmp(&saved, &src, sizeof src));
    free(bytes);

    for (unsigned a = 0; a < 4; ++a)
        for (unsigned b = 0; b < 4; ++b)
            for (unsigned c = 0; c < 4; ++c) {
                uint8_t memory[0xbe]; memset(memory, 0x55, sizeof memory);
                TheronV1SceneA097 state = {0};
                TheronV1SceneA097Ram ram = {memory, 0xbd, a,b,c,0xff,0};
                assert(theron_v1_scene_a097_begin(&state, &src, &ram, 0x68, true)
                    == THERON_A097_INVALID);
                assert(memory[0] == 0x55 && ram.zp28 == 0xff);
                ram.ram_size = 0xbc;
                assert(theron_v1_scene_a097_begin(&state, &src, &ram, 0x68, false)
                    == THERON_A097_INVALID);
                ram.ram_size = 0xbd;
                assert(theron_v1_scene_a097_begin(&state, &src, &ram, 0x68, false)
                    == THERON_A097_CALL_FIRST_A000);
                assert(ram.zp28 == ((a+b+c)&1u) && ram.mpr5 == 0x70);
                for (unsigned i = 0; i < sizeof memory; ++i) {
                    unsigned want = i >= 13 && i < 19 ? src.fill_pair[(i-13)&1u] :
                        i >= 19 && i < 25 ? 0xdfu : i == 0xbc ? 0u : 0x55u;
                    assert(memory[i] == want);
                }
                /* The external call may change live RAM. Only STX follows. */
                memory[1] = 0x88;
                assert(theron_v1_scene_a097_after_first(&state, &ram, 0xa5)
                    == THERON_A097_CALL_SECOND_A000);
                assert(memory[0] == 0xa5 && memory[1] == 0x88);
                assert(theron_v1_scene_a097_after_first(&state, &ram, 0)
                    == THERON_A097_INVALID);
            }
    return 0;
}

int main(void)
{
    const char *jp = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us = getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp, "b7afb338ad31be1025b53f9aff12d73a")) return 1;
    if (us && run(us, "f23601102138f87c33025877767ebf76")) return 1;
    puts("PASS: authenticated A097 prelude and A000 call boundaries");
    return 0;
}
