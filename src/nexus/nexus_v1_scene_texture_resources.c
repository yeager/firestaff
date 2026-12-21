#include "nexus_v1_scene_texture_resources.h"
#include "nexus_v1_scene_load.h"
#include "nexus_v1_scene_texture_bank.h"
#include "nexus_v1_scene_vram_pool.h"
#include "nexus_v1_scene_pool_layout.h"
#include "nexus_v1_scene_vdp1_raster.h"

#include <stdlib.h>
#include <string.h>

enum { VRAM_BYTES = 0x80000 };

typedef struct {
    uint8_t bus[VRAM_BYTES], little[VRAM_BYTES];
    uint8_t *descriptors;
    uint32_t head;
    Nexus_V1_GridTextureFlags flags;
    Nexus_V1_LoaderBases bases;
} TextureState;

struct Nexus_V1_SceneTextureResources {
    TextureState *state;
    uint32_t palette_base;
};

Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create(
    const uint8_t *vram, size_t size, uint32_t head, uint32_t palette_base)
{
    Nexus_V1_SceneTextureResources *r;
    if (!vram || size != VRAM_BYTES || palette_base >= VRAM_BYTES) return NULL;
    r = calloc(1, sizeof(*r));
    if (!r) return NULL;
    r->state = calloc(1, sizeof(*r->state));
    if (!r->state) { free(r); return NULL; }
    memcpy(r->state->bus, vram, size);
    r->state->head = head;
    r->palette_base = palette_base;
    return r;
}

Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create_from_pool(
    const uint8_t *vram, size_t size, const uint8_t *header, size_t header_size)
{
    const uint32_t base = UINT32_C(0x25c00000);
    Nexus_V1_ScenePoolLayout layout;
    Nexus_V1_SceneTextureResources *resources;
    uint32_t palette;
    if (!vram || size != VRAM_BYTES ||
        !nexus_v1_scene_pool_layout(header, header_size, base, &layout)) return NULL;
    /* SH-2 06083156..06083164 stores the palette base at 06095218. */
    palette = layout.pointers[3] + (uint32_t)layout.words[3] * 32u;
    if (palette < base || palette - base >= VRAM_BYTES) return NULL;
    resources = nexus_v1_scene_texture_resources_create(vram, size, 0, palette - base);
    if (!resources) return NULL;
    if (!nexus_v1_scene_pool_initialize(header, header_size, resources->state->bus,
            sizeof(resources->state->bus), &resources->state->head)) {
        nexus_v1_scene_texture_resources_destroy(resources);
        return NULL;
    }
    return resources;
}

Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create_from_work_ram(
    const uint8_t *vram, size_t size, const uint8_t *ram, size_t ram_size,
    int verified)
{
    const uint32_t base = UINT32_C(0x25c00000);
    Nexus_V1_ScenePoolLayout layout;
    Nexus_V1_SceneTextureResources *resources;
    uint32_t palette;
    if (!vram || size != VRAM_BYTES ||
        !nexus_v1_scene_pool_layout_from_work_ram(ram, ram_size, verified, &layout))
        return NULL;
    palette = layout.pointers[3] + (uint32_t)layout.words[3] * 32u;
    if (palette < base || palette - base >= VRAM_BYTES) return NULL;
    resources = nexus_v1_scene_texture_resources_create(vram, size, 0, palette - base);
    if (!resources) return NULL;
    if (!nexus_v1_scene_pool_initialize_from_work_ram(ram, ram_size, verified,
            resources->state->bus, sizeof(resources->state->bus), &resources->state->head)) {
        nexus_v1_scene_texture_resources_destroy(resources);
        return NULL;
    }
    return resources;
}

Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create_from_source(
    const uint8_t *ram, size_t ram_size, int scene_verified,
    const uint8_t *dm, size_t dm_size, int dm_verified)
{
    const uint32_t base = UINT32_C(0x25c00000);
    Nexus_V1_ScenePoolLayout layout;
    Nexus_V1_SceneTextureResources *resources;
    uint32_t offset;
    if (!dm || !dm_verified || dm_size < 0x3a1a0u ||
        !nexus_v1_scene_pool_layout_from_work_ram(ram, ram_size, scene_verified, &layout) ||
        layout.pointers[1] < base || layout.pointers[2] < layout.pointers[1])
        return NULL;
    /* The initializer stores the second pool pointer at 06095230.
     * The Gouraud table occupies 256 bytes within that reserved span. */
    offset = layout.pointers[1] - base;
    if ((offset & 7u) || offset / 8u > UINT16_MAX ||
        layout.pointers[2] - layout.pointers[1] < 256u ||
        offset > VRAM_BYTES - 256u) return NULL;
    /* The texture loader and shade writer own their respective regions.
     * Allocate the backing store directly, without copying captured VRAM. */
    resources = calloc(1, sizeof(*resources));
    if (!resources) return NULL;
    resources->state = calloc(1, sizeof(*resources->state));
    if (!resources->state) { free(resources); return NULL; }
    resources->palette_base = layout.pointers[3] +
        (uint32_t)layout.words[3] * 32u - base;
    if (resources->palette_base >= VRAM_BYTES ||
        !nexus_v1_scene_pool_initialize_from_work_ram(ram, ram_size, scene_verified,
            resources->state->bus, VRAM_BYTES, &resources->state->head)) {
        nexus_v1_scene_texture_resources_destroy(resources);
        return NULL;
    }
    if (!nexus_v1_scene_shade_tables_load(dm + 0x3a180u, 32, dm_verified,
            (uint16_t)(offset / 8u), resources->state->bus, VRAM_BYTES)) {
        nexus_v1_scene_texture_resources_destroy(resources);
        return NULL;
    }
    return resources;
}

void nexus_v1_scene_texture_resources_destroy(Nexus_V1_SceneTextureResources *r)
{
    if (!r) return;
    free(r->state->descriptors);
    free(r->state);
    free(r);
}

int nexus_v1_scene_texture_resources_restore(Nexus_V1_SceneTextureResources *r,
    const uint8_t *dgn, size_t size, int verified, const uint8_t *header,
    size_t header_size, const uint8_t *descriptors, size_t descriptor_size)
{
    TextureState *next = NULL, *old;
    uint8_t *scratch = NULL, decoded[10];
    Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
    Nexus_V1_LoaderBases bases;
    size_t i;
    if (!r || !(old = r->state) || !verified || !descriptors ||
        !nexus_v1_scene_grid_texture_flags(dgn, size, &flags) ||
        !flags.descriptor_count || descriptor_size != (size_t)flags.descriptor_count * 10u ||
        !nexus_v1_loader_bases(header, header_size, flags.descriptor_count,
            flags.allocated_count, &bases)) return 0;
    next = calloc(1, sizeof(*next));
    scratch = malloc(VRAM_BYTES);
    if (!next || !scratch || !(next->descriptors = malloc(descriptor_size))) goto fail;
    memcpy(next->bus, old->bus, VRAM_BYTES);
    memcpy(scratch, old->bus, VRAM_BYTES);
    next->head = old->head;
    for (i = 0; i < flags.descriptor_count; ++i) {
        const uint8_t *d = descriptors + i * 10u;
        uint32_t offset = (uint32_t)(((unsigned)d[0] << 8) | d[1]) * 8u;
        uint32_t blocks = ((uint32_t)d[8] << 8) | d[9];
        unsigned encoding = ((unsigned)d[4] << 8) | d[5];
        uint32_t palette = r->palette_base + ((((uint32_t)d[6] << 8) | d[7]) * 32u);
        if (!nexus_v1_scene_vram_range_outside_free_list(old->bus, VRAM_BYTES,
                old->head, offset, blocks * 32u) ||
            (encoding == 8u && !nexus_v1_scene_vram_range_outside_free_list(old->bus,
                VRAM_BYTES, old->head, palette, 32u)) ||
            !nexus_v1_scene_texture_upload(dgn, size, 1, (uint16_t)i, offset,
                r->palette_base, bases.palette_base, scratch, VRAM_BYTES, decoded) ||
            memcmp(decoded, d, 10) || memcmp(scratch, old->bus, VRAM_BYTES)) goto fail;
    }
    memcpy(next->descriptors, descriptors, descriptor_size);
    for (i = 0; i < VRAM_BYTES; i += 2) {
        next->little[i] = next->bus[i + 1];
        next->little[i + 1] = next->bus[i];
    }
    next->flags = flags;
    next->bases = bases;
    r->state = next;
    free(old->descriptors);
    free(old);
    free(scratch);
    return 1;
fail:
    if (next) free(next->descriptors);
    free(next);
    free(scratch);
    return 0;
}

int nexus_v1_scene_texture_resources_load(Nexus_V1_SceneTextureResources *r,
    const uint8_t *dgn, size_t size, int verified,
    const uint8_t *header, size_t header_size)
{
    TextureState *old, *next;
    Nexus_V1_GridTextureFlags flags;
    size_t i, descriptor_bytes;
    if (!r || !verified || !header || header_size < 10) return 0;
    old = r->state;
    flags = old->flags;
    if (!nexus_v1_scene_grid_texture_flags(dgn, size, &flags) ||
        !flags.descriptor_count || flags.descriptor_count > UINT16_MAX) return 0;
    descriptor_bytes = (size_t)flags.descriptor_count * 10u;
    next = calloc(1, sizeof(*next));
    if (!next) return 0;
    next->descriptors = malloc(descriptor_bytes);
    if (!next->descriptors) goto fail;
    memcpy(next->bus, old->bus, sizeof(next->bus));
    next->head = old->head;
    next->flags = old->flags;
    if (old->descriptors &&
        !nexus_v1_scene_texture_bank_release(next->bus, sizeof(next->bus),
            &next->head, old->descriptors, (size_t)old->bases.descriptor_count * 10u,
            old->bases.descriptor_count)) goto fail;
    if (!nexus_v1_scene_load(dgn, size, verified, header, header_size, r->palette_base,
            next->bus, sizeof(next->bus), &next->head, next->descriptors,
            descriptor_bytes, &next->flags, &next->bases)) goto fail;
    for (i = 0; i < VRAM_BYTES; i += 2) {
        next->little[i] = next->bus[i + 1];
        next->little[i + 1] = next->bus[i];
    }
    r->state = next;
    free(old->descriptors);
    free(old);
    return 1;
fail:
    free(next->descriptors);
    free(next);
    return 0;
}

int nexus_v1_scene_texture_resources_bind(const Nexus_V1_SceneTextureResources *r,
    Nexus_V1_SceneBankCandidateState *candidates, Nexus_V1_SceneVdp1Bank *bank,
    Nexus_V1_SceneVdp1RasterState *raster, const Nexus_V1_GridTextureFlags **flags,
    const Nexus_V1_LoaderBases **bases)
{
    const TextureState *s;
    if (!r || !candidates || !bank || !raster || !flags || !bases ||
        !(s = r->state) || !s->descriptors) return 0;
    candidates->material_base = s->bases.material_base;
    candidates->bank.descriptors = s->descriptors;
    candidates->bank.first = s->bases.material_base;
    candidates->bank.count = s->bases.descriptor_count;
    candidates->bank.colour_base = r->palette_base / 8u;
    *bank = (Nexus_V1_SceneVdp1Bank){s->descriptors, s->bases.descriptor_count,
        s->bases.material_base, r->palette_base, s->bus, sizeof(s->bus)};
    raster->vram_le = s->little;
    raster->vram_size = sizeof(s->little);
    *flags = &s->flags;
    *bases = &s->bases;
    return 1;
}
