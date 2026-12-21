#ifndef NEXUS_V1_SCENE_TEXTURE_UPLOAD_H
#define NEXUS_V1_SCENE_TEXTURE_UPLOAD_H
#include <stddef.h>
#include <stdint.h>
#include "nexus_v1_floor_decoration_placement.h"

/* Upload one source-owned Structure2 image and its CLUT. The caller supplies
 * an allocated VDP1 byte offset, the palette pool byte offset and palette
 * index base. This does not allocate or establish scene lifetime. The caller
 * must attest the DGN source and keep output buffers distinct from it.
 * Failure leaves the descriptor and VRAM unchanged. */
int nexus_v1_scene_texture_upload(const uint8_t *dgn, size_t dgn_size,
    int source_hash_verified, uint16_t source_id, uint32_t image_vram_offset,
    uint32_t palette_vram_base, uint16_t palette_index_base,
    uint8_t *vram, size_t vram_size, uint8_t descriptor[10]);
/* Bind a texture-backed floor record to its own Structure2 image and CLUT.
 * The caller owns allocation and draw state. Failure leaves all outputs
 * unchanged, including VRAM. */
int nexus_v1_floor_texture_upload(const uint8_t *dgn, size_t dgn_size,
    int source_hash_verified, uint32_t record_index, uint32_t image_vram_offset,
    uint32_t palette_vram_base, uint16_t palette_index_base, uint8_t *vram,
    size_t vram_size, uint8_t descriptor[10], Nexus_V1_FloorTexturePlacement *placement);

/* Use the live slot's image selector while retaining the source extents.
 * The caller validates slot ownership and the RAM snapshot. */
int nexus_v1_floor_texture_upload_live(const uint8_t *dgn, size_t dgn_size,
    int source_hash_verified, uint32_t record_index, const uint8_t slot[20],
    uint32_t image_vram_offset, uint32_t palette_vram_base,
    uint16_t palette_index_base, uint8_t *vram, size_t vram_size,
    uint8_t descriptor[10], Nexus_V1_FloorTexturePlacement *placement);
typedef struct {
    uint16_t flags[32];
    uint32_t written_mask, descriptor_count, allocated_count;
} Nexus_V1_GridTextureFlags;

/* Build the grid render-flag table from the Structure2 descriptor stream.
 * The caller initializes flags with the previous table. Entries absent from
 * this resource retain their values. Failure leaves the result unchanged. */
int nexus_v1_scene_grid_texture_flags(const uint8_t *dgn, size_t size,
    Nexus_V1_GridTextureFlags *result);
#endif
