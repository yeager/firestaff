#include "nexus_v1_scene_flush_plan.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <limits.h>
#include <string.h>

static void rejected(Nexus_V1_SceneFlushInput input)
{
    Nexus_V1_SceneFlushPlan result, before;
    memset(&result, 0x5a, sizeof(result));
    memcpy(&before, &result, sizeof(result));
    assert(!nexus_v1_scene_flush_plan(&input, &result));
    assert(memcmp(&result, &before, sizeof(result)) == 0);
}

static void put_word(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)(value >> 8);
    p[1] = (unsigned char)value;
}

static void put_long(unsigned char *p, unsigned value)
{
    put_word(p, value >> 16);
    put_word(p + 2, value);
}

static void verify_bucket_sequence(void)
{
    static unsigned char ram[0x100000];
    static unsigned char snapshot[0x100000];
    static unsigned char vram[0x80000];
    uint32_t order[4] = {0}, before[4];
    Nexus_V1_SceneBucketLinks links;
    size_t count = 99;
    put_long(ram + 0x951bc, 3);
    put_long(ram + 0x951d4, 0x060a2000);
    put_long(ram + 0x951d8, 0x060a0000);
    put_long(ram + 0x951dc, 2);
    put_long(ram + 0x951e0, 0x060a2100);
    put_long(ram + 0x951e4, 0x060a1000);
    put_long(ram + 0x951e8, 2);
    memset(ram + 0xa2000, 0xff, 12);
    memset(ram + 0xa2100, 0xff, 12);
    put_word(ram + 0xa2000, 1); put_word(ram + 0xa2002, 0);
    put_word(ram + 0xa0000 + 32 + 2, 0);
    put_word(ram + 0xa2100 + 4, 0); put_word(ram + 0xa2100 + 6, 0);
    put_word(ram + 0xa2000 + 8, 0xffff);
    put_word(ram + 0xa2100 + 8, 1); put_word(ram + 0xa2100 + 10, 1);
    assert(nexus_v1_scene_bucket_sequence(ram, sizeof(ram), 1, NULL, 0, &count) && count == 4);
    assert(nexus_v1_scene_bucket_sequence(ram, sizeof(ram), 1, order, 4, &count));
    assert(order[0] == 0x060a0020 && order[1] == 0x060a0000 &&
        order[2] == 0x060a1000 && order[3] == 0x060a1020);
    memcpy(before, order, sizeof(order));
    put_word(ram + 0xa0020 + 2, 1);
    count = 99;
    assert(!nexus_v1_scene_bucket_sequence(ram, sizeof(ram), 1, order, 4, &count));
    assert(count == 99 && !memcmp(before, order, sizeof(order)));
    assert(!nexus_v1_scene_bucket_sequence(ram, sizeof(ram), 0, order, 4, &count));
    memset(&links, 0x5a, sizeof(links));
    memcpy(snapshot, ram, sizeof(ram));
    assert(!nexus_v1_scene_bucket_link(ram, sizeof(ram), 1, &links));
    assert(!memcmp(snapshot, ram, sizeof(ram)));
    put_word(ram + 0xa0020 + 2, 0);
    put_word(ram + 0x951d0, 0x100);
    put_long(ram + 0x951c0, 5);
    memcpy(snapshot, ram, sizeof(ram));
    memset(vram, 0x5a, sizeof(vram));
    assert(!nexus_v1_scene_bucket_materialize(ram, sizeof(ram), 1, vram, sizeof(vram), &links));
    assert(!memcmp(snapshot, ram, sizeof(ram)) && vram[0x800] == 0x5a);
    put_long(ram + 0x951cc, 0x25c00800);
    assert(nexus_v1_scene_bucket_materialize(ram, sizeof(ram), 1, vram, sizeof(vram), &links));
    assert(!memcmp(vram + 0x8a0, ram + 0xa0000, 64));
    assert(!memcmp(vram + 0x8e0, ram + 0xa1000, 64));
    assert(vram[0x89f] == 0x5a && vram[0x920] == 0x5a);
    memcpy(ram, snapshot, sizeof(ram));
    assert(nexus_v1_scene_bucket_link(ram, sizeof(ram), 1, &links));
    assert(links.count == 4 && links.first_link == 0x118 && links.last_packet == 0x060a1020);
    assert(ram[0xa0022] == 1 && ram[0xa0023] == 0x14);
    assert(ram[0xa0002] == 1 && ram[0xa0003] == 0x1c);
    assert(ram[0xa1002] == 1 && ram[0xa1003] == 0x20);
    assert(ram[0xa2000] == 0xff && ram[0xa2104] == 0xff);
    assert(ram[0xa1022] == 0 && ram[0xa1023] == 0);
}

int main(void)
{
    verify_bucket_sequence();
    static unsigned char vram[0x80000], expected[0x80000];
    /* Frame 1605 flush stores observed 0x91 -> 0x92 and 0x94 -> 0x95.
     * Other inputs here exercise arithmetic, without asserting draw ownership. */
    Nexus_V1_SceneFlushInput in = {0x91u, 0x25c0c3a0u, 0, 0, 0x1874u,
                                   0x0032u, 0x1234u};
    Nexus_V1_SceneFlushPlan out;
    assert(nexus_v1_scene_flush_plan(&in, &out));
    assert(out.previous_address == 0x25c0d5a0u);
    assert(out.end_marker_address == 0x25c0d5c0u);
    assert(out.count_before_increment == 0x91u && out.updated_count == 0x92u);
    assert(out.previous_control == 0x1032u && out.previous_link == 0x1234u);
    assert(out.stack_link == 0x1ab8u && out.end_marker == 0x4000u);
    in.count = 0x94u;
    assert(nexus_v1_scene_flush_plan(&in, &out) && out.updated_count == 0x95u);
    in.pending = 2;
    in.extra = 3;
    assert(nexus_v1_scene_flush_plan(&in, &out));
    assert(out.count_before_increment == 0x99u && out.updated_count == 0x9au);
    assert(out.end_marker_address == 0x25c0d6c0u);
    assert(out.stack_link == 0x1ad8u);

    memset(vram, 0x5a, sizeof(vram));
    vram[0xd600] = 0;
    vram[0xd601] = 0x32;
    memcpy(expected, vram, sizeof(vram));
    expected[0xd600] = 0x10; expected[0xd601] = 0x32;
    expected[0xd602] = 0x12; expected[0xd603] = 0x34;
    expected[0xd6c0] = 0x40; expected[0xd6c1] = 0;
    assert(nexus_v1_scene_flush_apply(&in, vram, sizeof(vram), &out));
    assert(!memcmp(vram, expected, sizeof(vram)));
    memset(&out, 0x5a, sizeof(out));
    assert(!nexus_v1_scene_flush_apply(&in, vram, sizeof(vram), &out));
    assert(!memcmp(vram, expected, sizeof(vram)));
    assert(!nexus_v1_scene_flush_apply(&in, vram, sizeof(vram) - 1u, &out));

    assert(!nexus_v1_scene_flush_plan(NULL, &out));
    assert(!nexus_v1_scene_flush_plan(&in, NULL));
    in.count = 0;
    rejected(in);
    in.count = 1;
    in.vdp1_bus = 0x25c00001u;
    rejected(in);
    in.vdp1_bus = 0x25bfffe0u;
    rejected(in);
    in.vdp1_bus = 0x25c7ffe0u;
    rejected(in);
    in.vdp1_bus = 0x25c00000u;
    in.pending = UINT_MAX;
    rejected(in);
    in.pending = 0;
    in.link_base = UINT16_MAX;
    rejected(in);
    return 0;
}
