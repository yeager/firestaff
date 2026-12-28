#include "nexus_v1_scene_flush_plan.h"
#include <stdlib.h>
#include <string.h>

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

static uint16_t sequence_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t sequence_long(const uint8_t *p)
{
    return ((uint32_t)sequence_word(p) << 16) | sequence_word(p + 2);
}

static int sequence_span(uint32_t address, size_t bytes, unsigned alignment, size_t *offset)
{
    if (address < UINT32_C(0x06000000) || address >= UINT32_C(0x06100000) ||
        address % alignment || bytes > UINT32_C(0x06100000) - address) return 0;
    *offset = address - UINT32_C(0x06000000);
    return 1;
}

int nexus_v1_scene_bucket_sequence(const uint8_t *ram, size_t size, int verified,
    uint32_t *output, size_t capacity, size_t *count)
{
    size_t tables[2], packets[2], counts[2], buckets, total, used = 0;
    uint8_t *seen = NULL;
    uint32_t *ordered = NULL;
    int ok = 0;
    if (!verified || !ram || size != 0x100000u || !count || (!output && capacity)) return 0;
    buckets = sequence_long(ram + 0x951bc);
    counts[0] = sequence_long(ram + 0x951dc);
    counts[1] = sequence_long(ram + 0x951e8);
    if (!buckets || buckets > 32768u || counts[0] > INT16_MAX || counts[1] > INT16_MAX)
        return 0;
    total = counts[0] + counts[1];
    if ((output && capacity < total) ||
        !sequence_span(sequence_long(ram + 0x951d4), buckets * 4u, 2, &tables[0]) ||
        !sequence_span(sequence_long(ram + 0x951e0), buckets * 4u, 2, &tables[1]) ||
        !sequence_span(sequence_long(ram + 0x951d8), counts[0] * 32u, 4, &packets[0]) ||
        !sequence_span(sequence_long(ram + 0x951e4), counts[1] * 32u, 4, &packets[1]))
        return 0;
    seen = calloc(total ? total : 1u, 1);
    ordered = malloc((total ? total : 1u) * sizeof(*ordered));
    if (!seen || !ordered) goto done;
    /* 0608D678 visits buckets in ascending order. Within a bucket the
     * first worker's chain precedes the second worker's chain. */
    for (size_t bucket = 0; bucket < buckets; ++bucket) {
        for (size_t worker = 0; worker < 2; ++worker) {
            const uint8_t *entry = ram + tables[worker] + bucket * 4u;
            uint16_t head = sequence_word(entry), tail = sequence_word(entry + 2);
            if (head == UINT16_MAX) continue;
            if (head >= counts[worker] || tail >= counts[worker]) goto done;
            for (size_t index = head;;) {
                size_t mark, packet;
                if (index >= counts[worker] || used >= total) goto done;
                mark = (worker ? counts[0] : 0u) + index;
                packet = packets[worker] + index * 32u;
                if (seen[mark]) goto done;
                seen[mark] = 1;
                ordered[used++] = UINT32_C(0x06000000) + (uint32_t)packet;
                if (index == tail) break;
                index = sequence_word(ram + packet + 2u);
            }
        }
    }
    if (used != total) goto done;
    if (output && total) memcpy(output, ordered, total * sizeof(*output));
    *count = total;
    ok = 1;
done:
    free(ordered);
    free(seen);
    return ok;
}

int nexus_v1_scene_bucket_link(uint8_t *ram, size_t size, int verified,
    Nexus_V1_SceneBucketLinks *output)
{
    Nexus_V1_SceneBucketLinks result;
    size_t count, buckets, first_count, tables[2], pools[2];
    size_t starts[4], lengths[4];
    uint32_t base, *order = NULL;
    int ok = 0;
    if (!output || !nexus_v1_scene_bucket_sequence(ram, size, verified, NULL, 0, &count))
        return 0;
    buckets = sequence_long(ram + 0x951bc);
    first_count = sequence_long(ram + 0x951dc);
    if (!sequence_span(sequence_long(ram + 0x951d4), buckets * 4u, 2, &tables[0]) ||
        !sequence_span(sequence_long(ram + 0x951e0), buckets * 4u, 2, &tables[1]) ||
        !sequence_span(sequence_long(ram + 0x951d8), first_count * 32u, 4, &pools[0]) ||
        !sequence_span(sequence_long(ram + 0x951e4), (count - first_count) * 32u, 4, &pools[1]))
        return 0;
    starts[0] = tables[0]; lengths[0] = buckets * 4u;
    starts[1] = tables[1]; lengths[1] = buckets * 4u;
    starts[2] = pools[0]; lengths[2] = first_count * 32u;
    starts[3] = pools[1]; lengths[3] = (count - first_count) * 32u;
    for (size_t i = 0; i < 4; ++i) {
        if (lengths[i] && starts[i] < 0x951ecu && starts[i] + lengths[i] > 0x951bcu)
            return 0;
        for (size_t j = 0; j < i; ++j)
            if (lengths[i] && lengths[j] && starts[i] < starts[j] + lengths[j] &&
                starts[j] < starts[i] + lengths[i]) return 0;
    }
    /* SH-2 sign extends the word at 951d0 and adds the long at 951c0
     * shifted by two. The packet stores retain the low 16 bits. */
    base = sequence_word(ram + 0x951d0);
    if (base & 0x8000u) base |= UINT32_C(0xffff0000);
    base += sequence_long(ram + 0x951c0) * 4u;
    order = malloc((count ? count : 1u) * sizeof(*order));
    if (!order || !nexus_v1_scene_bucket_sequence(ram, size, verified, order, count, &count))
        goto done;
    result.count = count;
    result.last_packet = count ? order[count - 1u] : 0;
    result.first_link = 0;
    for (size_t i = 0; i < count; ++i) {
        size_t packet = order[i] - UINT32_C(0x06000000);
        size_t index = packet >= pools[0] && packet < pools[0] + first_count * 32u
            ? (packet - pools[0]) / 32u : first_count + (packet - pools[1]) / 32u;
        uint32_t link = base + (uint32_t)index * 4u;
        if (!i) result.first_link = link;
        if (i) flush_word(ram + (order[i - 1u] - UINT32_C(0x06000000)) + 2u, link);
    }
    for (size_t worker = 0; worker < 2; ++worker)
        for (size_t bucket = 0; bucket < buckets; ++bucket)
            flush_word(ram + tables[worker] + bucket * 4u, UINT16_MAX);
    *output = result;
    ok = 1;
done:
    free(order);
    return ok;
}

int nexus_v1_scene_bucket_materialize(uint8_t *ram, size_t size, int verified,
    uint8_t *vram, size_t vram_size, Nexus_V1_SceneBucketLinks *output)
{
    const uint32_t vdp1_base = UINT32_C(0x25c00000);
    Nexus_V1_SceneBucketLinks links;
    size_t count, first, pools[2], destination;
    uint32_t bus, commands;
    uintptr_t a = (uintptr_t)ram, b = (uintptr_t)vram;
    if (!ram || !vram || !output || size != 0x100000u || vram_size != 0x80000u ||
        (a <= b && b - a < size) || (b < a && a - b < vram_size) ||
        !nexus_v1_scene_bucket_sequence(ram, size, verified, NULL, 0, &count)) return 0;
    bus = sequence_long(ram + 0x951cc);
    commands = sequence_long(ram + 0x951c0);
    first = sequence_long(ram + 0x951dc);
    if (bus < vdp1_base || bus - vdp1_base >= vram_size || ((bus - vdp1_base) & 31u) ||
        sequence_word(ram + 0x951d0) != (bus - vdp1_base) / 8u ||
        (uint64_t)(bus - vdp1_base) + ((uint64_t)commands + count) * 32u > vram_size ||
        !sequence_span(sequence_long(ram + 0x951d8), first * 32u, 4, &pools[0]) ||
        !sequence_span(sequence_long(ram + 0x951e4), (count - first) * 32u, 4, &pools[1]))
        return 0;
    destination = (size_t)(bus - vdp1_base) + (size_t)commands * 32u;
    if (!nexus_v1_scene_bucket_link(ram, size, verified, &links)) return 0;
    /* Physical command positions follow pool indices. The links determine
     * execution order independently of this contiguous host copy. */
    if (first) memcpy(vram + destination, ram + pools[0], first * 32u);
    if (count > first)
        memcpy(vram + destination + first * 32u, ram + pools[1], (count - first) * 32u);
    *output = links;
    return 1;
}
