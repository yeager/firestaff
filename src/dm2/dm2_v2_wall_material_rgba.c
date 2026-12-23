#include "dm2_v2_wall_material_rgba.h"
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

DM2_V2_WallMaterialSnapshot *dm2_v2_wall_material_snapshot_create(
    const DM2_V1_GdatWallM11Command *command, uint8_t color_key,
    const uint8_t rgb8[256][3])
{
    DM2_V2_WallMaterialSnapshot *snapshot;
    size_t count;
    if (!command || !rgb8 || !command->pixels ||
        !command->width || !command->height ||
        command->width > 1024u || command->height > 1024u ||
        !command->source_width || !command->source_height ||
        (unsigned)command->source_x + command->source_width > command->width ||
        (unsigned)command->source_y + command->source_height > command->height ||
        !command->destination_width || !command->destination_height ||
        command->mirror_flip > 3u || !command->decoded_hash ||
        !command->palette_hash || !command->geometry_hash)
        return NULL;
    count = (size_t)command->width * command->height;
    if (hash_bytes(command->pixels, count) != command->decoded_hash ||
        hash_bytes(command->palette16, 16u) != command->palette_hash)
        return NULL;
    snapshot = calloc(1u, sizeof(*snapshot));
    if (!snapshot) return NULL;
    snapshot->rgba = malloc(count * 4u);
    if (!snapshot->rgba) {
        free(snapshot);
        return NULL;
    }
    /* SKProject c_gui_vp.cpp::DM2_DRAW_WALL checks the raw color key before
     * QUERY_GDAT_IMAGE_LOCALPAL maps indexed IMG3 pixels. */
    for (size_t i = 0u; i < count; ++i) {
        uint8_t raw = command->pixels[i];
        uint8_t index = raw < 16u ? command->palette16[raw] : raw;
        snapshot->rgba[i * 4u] = rgb8[index][0];
        snapshot->rgba[i * 4u + 1u] = rgb8[index][1];
        snapshot->rgba[i * 4u + 2u] = rgb8[index][2];
        snapshot->rgba[i * 4u + 3u] = raw == color_key ? 0u : 255u;
    }
    snapshot->rgba_size = count * 4u;
    snapshot->width = command->width;
    snapshot->height = command->height;
    snapshot->source_x = command->source_x;
    snapshot->source_y = command->source_y;
    snapshot->source_width = command->source_width;
    snapshot->source_height = command->source_height;
    snapshot->destination_x = command->destination_x;
    snapshot->destination_y = command->destination_y;
    snapshot->destination_width = command->destination_width;
    snapshot->destination_height = command->destination_height;
    snapshot->skproject_cell = command->skproject_cell;
    snapshot->field = command->field;
    snapshot->mirror_flip = command->mirror_flip;
    snapshot->color_key = color_key;
    snapshot->decoded_hash = command->decoded_hash;
    snapshot->palette_hash = command->palette_hash;
    snapshot->geometry_hash = command->geometry_hash;
    snapshot->rgb8_hash = hash_bytes((const uint8_t *)rgb8, 256u * 3u);
    return snapshot;
}

void dm2_v2_wall_material_snapshot_free(
    DM2_V2_WallMaterialSnapshot *snapshot)
{
    if (!snapshot) return;
    free(snapshot->rgba);
    free(snapshot);
}
