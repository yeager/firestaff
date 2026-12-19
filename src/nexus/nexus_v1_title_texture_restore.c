#include "nexus_v1_title_texture_restore.h"
#include "nexus_v1_title_scene_state.h"
#include "nexus_v1_engine.h"

#include <limits.h>
#include <string.h>

Nexus_V1_SceneTextureResources *nexus_v1_title_texture_restore(
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *vram, size_t vram_size)
{
    Nexus_V1_TitleSceneState state;
    Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
    Nexus_V1_SceneTextureResources *resources;
    const char *hash = nexus_v1_known_file_md5("LEV00.DGN");
    uint8_t header[10] = {0};
    uint32_t head;
    size_t offset, bytes;
    if (!dgn || dgn_size > INT_MAX || !hash ||
        !nexus_v1_dgn_bytes_match_canonical_md5(dgn, (int)dgn_size, hash) ||
        !vram || vram_size != 0x80000u ||
        !nexus_v1_title_scene_state_decode(ram, ram_size, verified, dm, dm_size, &state) ||
        !nexus_v1_scene_grid_texture_flags(dgn, dgn_size, &flags) ||
        flags.descriptor_count != state.descriptor_count ||
        state.material_base > 0x7ffu ||
        state.descriptor_count > 0x800u - state.material_base ||
        !nexus_v1_scene_shade_tables_match(dm + 0x3a180u, 32, 1,
            state.shading.table_base, vram, vram_size)) return NULL;
    offset = 0x4be44u + (size_t)state.material_base * 10u;
    bytes = (size_t)state.descriptor_count * 10u;
    if (offset > ram_size || bytes > ram_size - offset) return NULL;
    header[4] = ram[0x49b06]; header[5] = ram[0x49b07];
    header[8] = ram[0x49b0a]; header[9] = ram[0x49b0b];
    head = ((uint32_t)ram[0x95248] << 24) | ((uint32_t)ram[0x95249] << 16) |
        ((uint32_t)ram[0x9524a] << 8) | ram[0x9524b];
    resources = nexus_v1_scene_texture_resources_create(vram, vram_size, head, state.palette_base);
    if (!resources) return NULL;
    if (!nexus_v1_scene_texture_resources_restore(resources, dgn, dgn_size, 1,
            header, sizeof(header), ram + offset, bytes)) {
        nexus_v1_scene_texture_resources_destroy(resources);
        return NULL;
    }
    return resources;
}
