#include "dm2_v2_scene_material_rgba.h"
#include <stdlib.h>

static uint32_t hash_bytes(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

DM2_V2_SceneMaterialSnapshot *dm2_v2_scene_material_snapshot_create(
    const DM2_V1_GdatSceneM11Command *command,
    const uint8_t rgb8[256][3])
{
    DM2_V2_SceneMaterialSnapshot *snapshot;
    size_t count;
    if (!command || !rgb8 || !command->pixels ||
        !command->width || !command->height ||
        command->width > 1024u || command->height > 1024u ||
        !command->decoded_hash || !command->palette_hash ||
        !command->geometry_hash ||
        dm2_v1_gdat_scene_m11_command_pixel_hash(command) !=
            command->decoded_hash ||
        hash_bytes(command->palette16, 16u) != command->palette_hash ||
        (command->lit_palette256_hash &&
         hash_bytes(command->lit_palette256, 256u) !=
             command->lit_palette256_hash))
        return NULL;
    count = (size_t)command->width * command->height;
    snapshot = calloc(1u, sizeof(*snapshot));
    if (!snapshot) return NULL;
    snapshot->rgba = malloc(count * 4u);
    if (!snapshot->rgba) {
        free(snapshot);
        return NULL;
    }
    for (size_t i = 0; i < count; ++i) {
        uint8_t raw = command->pixels[i];
        uint8_t index = command->lit_palette256_hash
            ? command->lit_palette256[raw]
            : raw < 16u ? command->palette16[raw] : raw;
        snapshot->rgba[i * 4u] = rgb8[index][0];
        snapshot->rgba[i * 4u + 1u] = rgb8[index][1];
        snapshot->rgba[i * 4u + 2u] = rgb8[index][2];
        snapshot->rgba[i * 4u + 3u] = 255u;
    }
    snapshot->rgba_size = count * 4u;
    snapshot->width = command->width;
    snapshot->height = command->height;
    snapshot->field = command->field;
    snapshot->decoded_hash = command->decoded_hash;
    snapshot->palette_hash = command->palette_hash;
    snapshot->geometry_hash = command->geometry_hash;
    snapshot->lit_palette256_hash = command->lit_palette256_hash;
    snapshot->rgb8_hash = hash_bytes((const uint8_t *)rgb8, 256u * 3u);
    return snapshot;
}

void dm2_v2_scene_material_snapshot_free(
    DM2_V2_SceneMaterialSnapshot *snapshot)
{
    if (!snapshot) return;
    free(snapshot->rgba);
    free(snapshot);
}
