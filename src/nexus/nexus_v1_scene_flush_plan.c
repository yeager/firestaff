#include "nexus_v1_scene_flush_plan.h"

static void flush_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

int nexus_v1_scene_flush_plan(const Nexus_V1_SceneFlushInput *in,
                              Nexus_V1_SceneFlushPlan *out)
{
    const uint64_t base = UINT64_C(0x25c00000);
    const uint64_t limit = base + UINT64_C(0x80000);
    Nexus_V1_SceneFlushPlan next;
    uint64_t previous, marker, count, link;
    if (!in || !out || !in->count || in->vdp1_bus < base ||
        in->vdp1_bus >= limit || (in->vdp1_bus & 31u)) return 0;

    /* 06083ee4..06083f02 addresses the preceding 32-byte command.
     * 06083efc sets bit 12 and 06083f02 writes its link word. */
    previous = (uint64_t)in->vdp1_bus + ((uint64_t)in->count - 1u) * 32u;
    /* 06083f04..06083f1c adds the two pending counts, then encodes
     * the link in eight-byte units. The final increment is 06083f22. */
    count = (uint64_t)in->count + in->pending + in->extra;
    marker = (uint64_t)in->vdp1_bus + count * 32u;
    link = (uint64_t)in->link_base + count * 4u;
    if (previous + 32u > limit || marker + 32u > limit ||
        count >= UINT32_MAX || link > UINT16_MAX) return 0;

    next.previous_address = (uint32_t)previous;
    next.count_before_increment = (uint32_t)count;
    next.updated_count = (uint32_t)(count + 1u);
    next.end_marker_address = (uint32_t)marker;
    next.previous_control = (uint16_t)(in->previous_control | 0x1000u);
    next.previous_link = in->link_word;
    next.stack_link = (uint16_t)link;
    /* 06083f28..06083f32 stores 0x4000 at the next command. */
    next.end_marker = 0x4000u;
    *out = next;
    return 1;
}

int nexus_v1_scene_flush_apply(const Nexus_V1_SceneFlushInput *in,
    uint8_t *vram, size_t size, Nexus_V1_SceneFlushPlan *out)
{
    Nexus_V1_SceneFlushPlan plan;
    size_t previous, marker;
    if (!vram || size != 0x80000u || !out ||
        !nexus_v1_scene_flush_plan(in, &plan)) return 0;
    previous = plan.previous_address - UINT32_C(0x25c00000);
    marker = plan.end_marker_address - UINT32_C(0x25c00000);
    if ((((uint16_t)vram[previous] << 8) | vram[previous + 1u]) !=
        in->previous_control) return 0;
    flush_word(vram + previous, plan.previous_control);
    flush_word(vram + previous + 2u, plan.previous_link);
    flush_word(vram + marker, plan.end_marker);
    *out = plan;
    return 1;
}
