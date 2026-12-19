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

int main(void)
{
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
