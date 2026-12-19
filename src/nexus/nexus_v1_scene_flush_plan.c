#include "nexus_v1_scene_flush_plan.h"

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
