#include "dm2_v2_door_material_rgba.h"
#include <stdint.h>
#include <stdlib.h>

static uint32_t hash_bytes(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0u; i < count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

int dm2_v2_door_material_expand_rgba(
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3], uint8_t *rgba,
    size_t rgba_size, size_t row_stride)
{
    size_t width, height;
    if (!command || !rgb8 || !rgba || !command->pixels ||
        !command->decoded_hash || !command->palette_hash ||
        !command->width || !command->height ||
        command->width > 1024u || command->height > 1024u ||
        !command->source_width || !command->source_height ||
        (unsigned)command->source_x + command->source_width > command->width ||
        (unsigned)command->source_y + command->source_height > command->height)
        return 0;
    width = command->width;
    height = command->height;
    if (row_stride < width * 4u ||
        (height > 1u &&
         row_stride > (SIZE_MAX - width * 4u) / (height - 1u)) ||
        rgba_size < (height - 1u) * row_stride + width * 4u ||
        hash_bytes(command->pixels, width * height) != command->decoded_hash ||
        hash_bytes(command->palette16, 16u) != command->palette_hash)
        return 0;
    /* SKProject QUERY_GDAT_IMAGE_LOCALPAL is applied only after the raw
     * colorkey check, as in the V1 DRAW_DOOR blit. */
    for (size_t y = 0u; y < height; ++y) {
        for (size_t x = 0u; x < width; ++x) {
            uint8_t raw = command->pixels[y * width + x];
            uint8_t index = raw < 16u ? command->palette16[raw] : raw;
            uint8_t *dst = rgba + y * row_stride + x * 4u;
            dst[0] = rgb8[index][0];
            dst[1] = rgb8[index][1];
            dst[2] = rgb8[index][2];
            dst[3] = raw == (uint8_t)command->color_key ? 0u : 255u;
        }
    }
    return 1;
}

DM2_V2_DoorMaterialSnapshot *dm2_v2_door_material_snapshot_create(
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3])
{
    DM2_V2_DoorMaterialSnapshot *snapshot;
    size_t byte_count;
    if (!command || !rgb8 || !command->width || !command->height ||
        command->width > 1024u || command->height > 1024u) return NULL;
    byte_count = (size_t)command->width * command->height * 4u;
    snapshot = calloc(1u, sizeof(*snapshot));
    if (!snapshot) return NULL;
    snapshot->rgba = malloc(byte_count);
    if (!snapshot->rgba || !dm2_v2_door_material_expand_rgba(command, rgb8,
            snapshot->rgba, byte_count, (size_t)command->width * 4u)) {
        dm2_v2_door_material_snapshot_free(snapshot);
        return NULL;
    }
    snapshot->rgba_size = byte_count;
    snapshot->width = command->width;
    snapshot->height = command->height;
    snapshot->source_x = command->source_x;
    snapshot->source_y = command->source_y;
    snapshot->source_width = command->source_width;
    snapshot->source_height = command->source_height;
    snapshot->rect_x = command->rect_x;
    snapshot->rect_y = command->rect_y;
    snapshot->rect_width = command->rect_width;
    snapshot->rect_height = command->rect_height;
    snapshot->kind = command->kind;
    snapshot->field = command->field;
    snapshot->gdat_index = command->gdat_index;
    snapshot->decoded_hash = command->decoded_hash;
    snapshot->palette_hash = command->palette_hash;
    snapshot->scene_rgb8_hash = hash_bytes((const uint8_t *)rgb8, 256u * 3u);
    snapshot->material_receipt_hash = command->material_receipt_hash;
    snapshot->geometry_hash = command->geometry_hash;
    snapshot->selection_hash = command->selection_hash;
    return snapshot;
}

void dm2_v2_door_material_snapshot_free(
    DM2_V2_DoorMaterialSnapshot *snapshot)
{
    if (!snapshot) return;
    free(snapshot->rgba);
    free(snapshot);
}
