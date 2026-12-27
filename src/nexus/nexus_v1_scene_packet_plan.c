#include "nexus_v1_scene_packet_plan.h"
#include "nexus_v1_scene_flush_plan.h"
#include <stdlib.h>
#include <string.h>

static int origin_compare(const void *a, const void *b)
{
    uint32_t x = ((const Nexus_V1_ScenePacketOrigin *)a)->command_address;
    uint32_t y = ((const Nexus_V1_ScenePacketOrigin *)b)->command_address;
    return x < y ? -1 : x > y;
}

int nexus_v1_scene_packet_plan(const uint8_t *ram, size_t size, int verified,
    uint32_t directory, const uint8_t *payload, size_t payload_size,
    uint16_t material_base, const Nexus_V1_ScenePacketOrigin *origins, size_t origin_count,
    Nexus_V1_SceneBoundPacket *output, size_t capacity, size_t *count)
{
    Nexus_V1_ScenePacketOrigin *sorted = NULL;
    Nexus_V1_SceneBoundPacket *pending = NULL;
    uint32_t *order = NULL;
    size_t packets;
    int ok = 0;
    if (!verified || !ram || size != 0x100000u || !payload || payload_size < 4u ||
        !count || origin_count > 65534u || capacity < origin_count ||
        (origin_count && (!origins || !output)) ||
        !nexus_v1_scene_bucket_sequence(ram, size, verified, NULL, 0, &packets) ||
        packets != origin_count) return 0;
    if (!packets) { *count = 0; return 1; }
    sorted = malloc(packets * sizeof(*sorted));
    pending = calloc(packets, sizeof(*pending));
    order = malloc(packets * sizeof(*order));
    if (!sorted || !pending || !order ||
        !nexus_v1_scene_bucket_sequence(ram, size, verified, order, packets, &packets)) goto done;
    memcpy(sorted, origins, packets * sizeof(*sorted));
    qsort(sorted, packets, sizeof(*sorted), origin_compare);
    for (size_t i = 1; i < packets; ++i)
        if (sorted[i-1].command_address == sorted[i].command_address) goto done;
    for (size_t i = 0; i < packets; ++i) {
        Nexus_V1_ScenePacketOrigin key = {0};
        const Nexus_V1_ScenePacketOrigin *origin;
        key.command_address = order[i];
        origin = bsearch(&key, sorted, packets, sizeof(*sorted), origin_compare);
        if (!origin) goto done;
        pending[i].origin = *origin;
        memcpy(pending[i].packet, ram + (order[i] - UINT32_C(0x06000000)), 32);
        pending[i].ownership = nexus_v1_relocated_scene_face_bind(ram, size,
            UINT32_C(0x06000000), directory, payload, payload_size, origin->scene_node,
            origin->face_address, material_base, &pending[i].owner);
    }
    memcpy(output, pending, packets * sizeof(*output));
    *count = packets;
    ok = 1;
done:
    free(order);
    free(pending);
    free(sorted);
    return ok;
}
