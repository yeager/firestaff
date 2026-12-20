#ifndef NEXUS_V1_SCENE_TEXTURE_RESOURCES_H
#define NEXUS_V1_SCENE_TEXTURE_RESOURCES_H

#include "nexus_v1_scene_bank_candidates.h"
#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_scene_texture_upload.h"
#include "nexus_v1_loader_bases.h"

typedef struct Nexus_V1_SceneTextureResources Nexus_V1_SceneTextureResources;

/* Copy a caller-owned, initialized VDP1 VRAM image and its free-list head.
 * The palette address and allocator state must belong to the same scene.
 * No source or hardware state is inferred by this object. */
Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create(
    const uint8_t *vram, size_t size, uint32_t head, uint32_t palette_base);
/* Initialize a new pool in a copy of the supplied VRAM image using the
 * active pool header and the retail layout. The caller establishes ownership
 * of the header and reserved VRAM. The palette base is derived from the pool.
 * This must only be used before loading the scene's texture bank. */
Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create_from_pool(
    const uint8_t *vram, size_t size, const uint8_t *pool_header,
    size_t pool_header_size);
/* Reset a private VRAM copy using validated pool slots from the same
 * verified scene. This starts a new allocation history. */
Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create_from_work_ram(
    const uint8_t *vram, size_t size, const uint8_t *work_ram_high,
    size_t work_ram_size, int scene_verified);
/* Construct an empty texture pool and rebuild its reserved Gouraud table
 * from verified retail DM.BIN. This owns a fresh VRAM image. Other reserved
 * regions remain zero and must be populated by their respective owners. */
Nexus_V1_SceneTextureResources *nexus_v1_scene_texture_resources_create_from_source(
    const uint8_t *work_ram_high, size_t work_ram_size, int scene_verified,
    const uint8_t *dm, size_t dm_size, int dm_verified);
void nexus_v1_scene_texture_resources_destroy(Nexus_V1_SceneTextureResources *resources);
/* Return the current VDP1 free-list head in Saturn bus address units. */
/* Restore a captured, already loaded bank. Every descriptor and uploaded
 * image and palette must match the verified source and VRAM image. */
int nexus_v1_scene_texture_resources_restore(Nexus_V1_SceneTextureResources *resources,
    const uint8_t *dgn, size_t dgn_size, int verified, const uint8_t *header,
    size_t header_size, const uint8_t *descriptors, size_t descriptor_size);

/* Replace the previous level's allocations with the verified DGN bank.
 * The header contains the live palette and material base words used by the
 * retail loader. Failure preserves the previous bank and all published views.
 * Successful replacement invalidates previously obtained views. */
int nexus_v1_scene_texture_resources_load(Nexus_V1_SceneTextureResources *resources,
    const uint8_t *dgn, size_t size, int source_verified,
    const uint8_t *header, size_t header_size);

/* Bind only the texture-owned fields. The caller retains responsibility for
 * the other candidate and raster state, including verified clip registers.
 * The returned flags and bases remain owned by resources. */
int nexus_v1_scene_texture_resources_bind(const Nexus_V1_SceneTextureResources *resources,
    Nexus_V1_SceneBankCandidateState *candidates, Nexus_V1_SceneVdp1Bank *bank,
    Nexus_V1_SceneVdp1RasterState *raster, const Nexus_V1_GridTextureFlags **flags,
    const Nexus_V1_LoaderBases **bases);
#endif
