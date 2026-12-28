#include "nexus_v1_scene_packet_plan.h"
#include "nexus_v1_scene_flush_plan.h"
#include "nexus_v1_title_scene_graph.h"
#include <limits.h>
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

static uint16_t plan_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t plan_long(const uint8_t *p)
{
    return ((uint32_t)plan_word(p) << 16) | plan_word(p + 2);
}

int nexus_v1_title_rasterize_recorded_packets(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t directory,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const Nexus_V1_ScenePacketOrigin *origins, size_t origin_count,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace, Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    Nexus_V1_SceneVdp1BatchReceipt result = {0};
    Nexus_V1_SceneBoundPacket *plan = NULL;
    size_t payload_offset, payload_size, count = 0;
    uintptr_t a = (uintptr_t)output, b = (uintptr_t)scratch;
    int ok = 0;
    if (!verified || !output || !scratch || (a <= b ? b - a : a - b) < sizeof(*output) ||
        !ram || ram_size != 0x100000u || !dgn || dgn_size < 36u || dgn_size > INT_MAX ||
        !dm || !bank || !state || !workspace || !receipt || !state->state_verified ||
        !state->single_density || origin_count > 65534u ||
        (uint64_t)state->command_index + origin_count > UINT16_MAX) return 0;
    payload_offset = (size_t)plan_word(dgn + 28) * 2048u;
    payload_size = plan_long(dgn + 32);
    if (payload_size < 12u || payload_offset > dgn_size || payload_size > dgn_size - payload_offset)
        return 0;
    plan = calloc(origin_count ? origin_count : 1u, sizeof(*plan));
    if (!plan || !nexus_v1_scene_packet_plan(ram, ram_size, verified, directory,
            dgn + payload_offset, payload_size, plan_word(ram + 0x49b0a), origins,
            origin_count, plan, origin_count, &count)) goto done;
    *scratch = *output;
    for (size_t i = 0; i < count; ++i) {
        Nexus_V1_DgnStructure3Face face = {0};
        Nexus_V1_SceneVdp1RasterState draw = *state;
        Nexus_V1_SceneVdp1RasterReceipt raster;
        const uint8_t *row;
        uint16_t selector;
        if ((plan[i].packet[1] & 15u) != 2u) goto done;
        if (plan[i].ownership == NEXUS_SCENE_DIRECTORY_BOUND) {
            if (plan[i].owner.payload_face_offset > payload_size - 12u) goto done;
            row = dgn + payload_offset + plan[i].owner.payload_face_offset;
            selector = plan_word(row + 10);
        } else if (plan[i].ownership == NEXUS_SCENE_DIRECTORY_EXTERNAL) {
            Nexus_V1_TitleGridFaceOwner grid;
            if (!nexus_v1_title_scene_grid_face_bind(dgn, dgn_size, dm, dm_size, verified,
                    ram, ram_size, plan[i].origin.scene_node, plan[i].origin.face_address, &grid) ||
                (grid.selector & 0x3800u)) goto done;
            row = ram + (plan[i].origin.face_address - UINT32_C(0x06000000));
            selector = grid.selector & 0x7ffu;
        } else goto done;
        for (size_t j = 0; j < 4; ++j) face.vertex_indexes[j] = plan_word(row + j * 2u);
        face.flags = row[8]; face.raw_byte_9 = row[9]; face.fill_selector = selector;
        face.triangle = face.vertex_indexes[2] == face.vertex_indexes[3];
        draw.command_index = (uint16_t)(state->command_index + i);
        if (!nexus_v1_scene_vdp1_rasterize_bank_relocated_packet_words(scratch, dgn,
                (int)dgn_size, verified, &face, plan[i].packet, sizeof(plan[i].packet),
                plan_long(ram + 0x968bc), bank, &draw, workspace, &raster)) goto done;
        if (raster.pixels_written < 0 || raster.transparent_texels < 0 || raster.clipped_pixels < 0 ||
            result.pixels_written > SIZE_MAX - (size_t)raster.pixels_written ||
            result.transparent_texels > SIZE_MAX - (size_t)raster.transparent_texels ||
            result.clipped_pixels > SIZE_MAX - (size_t)raster.clipped_pixels) goto done;
        ++result.commands;
        result.pixels_written += (size_t)raster.pixels_written;
        result.transparent_texels += (size_t)raster.transparent_texels;
        result.clipped_pixels += (size_t)raster.clipped_pixels;
    }
    *output = *scratch;
    *receipt = result;
    ok = 1;
done:
    free(plan);
    return ok;
}
