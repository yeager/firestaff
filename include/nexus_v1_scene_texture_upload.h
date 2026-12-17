#ifndef NEXUS_V1_SCENE_TEXTURE_UPLOAD_H
#define NEXUS_V1_SCENE_TEXTURE_UPLOAD_H
#include <stddef.h>
#include <stdint.h>

/* Upload one source-owned Structure2 image and its CLUT. The caller supplies
 * an allocated VDP1 byte offset, the palette pool byte offset and palette
 * index base. This does not allocate or establish scene lifetime. The caller
 * must attest the DGN source and keep output buffers distinct from it.
 * Failure leaves the descriptor and VRAM unchanged. */
int nexus_v1_scene_texture_upload(const uint8_t *dgn, size_t dgn_size,
    int source_hash_verified, uint16_t source_id, uint32_t image_vram_offset,
    uint32_t palette_vram_base, uint16_t palette_index_base,
    uint8_t *vram, size_t vram_size, uint8_t descriptor[10]);
#endif
