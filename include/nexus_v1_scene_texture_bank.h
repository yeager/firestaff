#ifndef NEXUS_V1_SCENE_TEXTURE_BANK_H
#define NEXUS_V1_SCENE_TEXTURE_BANK_H
#include <stddef.h>
#include <stdint.h>
/* Load consecutive Structure2 descriptors in source order using the caller's
 * initialized free list and palette configuration. All outputs remain
 * unchanged on failure. Buffers must be distinct and source hash verified.
 * Descriptors are packed 10-byte big-endian records in source order. */
int nexus_v1_scene_texture_bank_load(const uint8_t *dgn, size_t dgn_size,
    int source_hash_verified, uint16_t first, size_t count,
    uint32_t palette_vram_base, uint16_t palette_index_base,
    uint8_t *vram, size_t vram_size, uint32_t *head,
    uint8_t *descriptors, size_t descriptor_size);
/* Release the image allocations owned by a loaded descriptor bank. Palette
 * storage is caller-owned and is not released. Descriptors remain unchanged.
 * The caller must retire all references before releasing the bank. Invalid
 * descriptors or a conflicting free list leave VRAM and head unchanged. */
int nexus_v1_scene_texture_bank_release(uint8_t *vram, size_t vram_size,
    uint32_t *head, const uint8_t *descriptors, size_t descriptor_size,
    size_t count);
#endif
