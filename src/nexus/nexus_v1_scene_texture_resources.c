#include "nexus_v1_scene_texture_resources.h"
#include "nexus_v1_scene_load.h"
#include "nexus_v1_scene_texture_bank.h"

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

void nexus_v1_scene_texture_resources_destroy(Nexus_V1_SceneTextureResources *r)
{
    if (!r) return;
    free(r->state->descriptors);
    free(r->state);
    free(r);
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
