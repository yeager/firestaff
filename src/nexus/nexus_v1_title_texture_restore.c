#include "nexus_v1_title_texture_restore.h"
#include "nexus_v1_title_scene_state.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_scene_vram_pool.h"

#include <limits.h>
#include <stdlib.h>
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
            state.shading.table_base, vram, vram_size) ||
        !nexus_v1_scene_shade_tables_match(dm + 0x3a180u, 32, 1,
            (uint16_t)(((unsigned)ram[0x95244] << 8) | ram[0x95245]), vram, vram_size)) return NULL;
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

Nexus_V1_SceneTextureResources *nexus_v1_title_texture_build(
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified)
{
    Nexus_V1_TitleSceneState state;
    Nexus_V1_SceneTextureResources *resources = NULL;
    Nexus_V1_SceneBankCandidateState candidates = {0};
    Nexus_V1_SceneVdp1Bank bank;
    Nexus_V1_SceneVdp1RasterState raster = {0};
    const Nexus_V1_GridTextureFlags *flags;
    const Nexus_V1_LoaderBases *bases;
    uint8_t header[10] = {0}, *vram = NULL;
    size_t offset, bytes;
    uint32_t head, first, blocks, end, reserved, allocation;
    const char *hash = nexus_v1_known_file_md5("LEV00.DGN");
    if (!dgn || dgn_size > INT_MAX || !hash ||
        !nexus_v1_dgn_bytes_match_canonical_md5(dgn, (int)dgn_size, hash) ||
        !nexus_v1_title_scene_state_decode(ram, ram_size, verified, dm, dm_size, &state)) return NULL;
    offset = 0x4be44u + (size_t)state.material_base * 10u;
    bytes = (size_t)state.descriptor_count * 10u;
    if (offset > ram_size || bytes > ram_size - offset) return NULL;
    header[4] = ram[0x49b06]; header[5] = ram[0x49b07];
    header[8] = ram[0x49b0a]; header[9] = ram[0x49b0b];
    vram = calloc(1, 0x80000u);
    if (!vram || !nexus_v1_scene_shade_tables_load_pair(dm + 0x3a180u, 32, 1,
            state.shading.table_base, (uint16_t)(((unsigned)ram[0x95244] << 8) | ram[0x95245]),
            vram, 0x80000u)) goto fail;
    if (!nexus_v1_scene_pool_initialize_from_work_ram(ram, ram_size, verified,
            vram, 0x80000u, &head)) goto fail;
    /* Earlier title allocations occupy the suffix above the first bank
     * allocation. Their contents are outside this reconstructed bank. */
    first = (uint32_t)(((unsigned)ram[offset] << 8) | ram[offset + 1]) * 8u;
    blocks = ((uint32_t)ram[offset + 8] << 8) | ram[offset + 9];
    if (!blocks || first > 0x80000u || blocks > (0x80000u - first) / 32u) goto fail;
    end = first + blocks * 32u;
    if (end & 31u) goto fail;
    reserved = (0x80000u - end) / 32u;
    if (reserved && (reserved > UINT16_MAX ||
        !nexus_v1_scene_vram_allocate(vram, 0x80000u, &head, (uint16_t)reserved, &allocation) ||
        allocation != end)) goto fail;
    resources = nexus_v1_scene_texture_resources_create(vram, 0x80000u, head, state.palette_base);
    if (!resources || !nexus_v1_scene_texture_resources_load(resources, dgn, dgn_size, 1,
            header, sizeof(header)) ||
        !nexus_v1_scene_texture_resources_bind(resources, &candidates, &bank, &raster, &flags, &bases) ||
        bank.first != state.material_base || bank.count != state.descriptor_count ||
        bank.palette_vram_base != state.palette_base || memcmp(bank.descriptors, ram + offset, bytes) ||
        !nexus_v1_scene_shade_tables_match(dm + 0x3a180u, 32, 1, state.shading.table_base,
            bank.vram_bus, bank.vram_size) ||
        !nexus_v1_scene_shade_tables_match(dm + 0x3a180u, 32, 1,
            (uint16_t)(((unsigned)ram[0x95244] << 8) | ram[0x95245]), bank.vram_bus, bank.vram_size)) goto fail;
    free(vram);
    return resources;
fail:
    free(vram);
    nexus_v1_scene_texture_resources_destroy(resources);
    return NULL;
}
