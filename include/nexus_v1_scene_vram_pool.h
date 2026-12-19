#ifndef NEXUS_V1_SCENE_VRAM_POOL_H
#define NEXUS_V1_SCENE_VRAM_POOL_H
#include <stddef.h>
#include <stdint.h>

/* SH-2 06083cfa / 06083d8c free-list operations. Nodes are in VDP1 VRAM
 * bus order, with a 32-bit next bus address and a 16-bit count of 32-byte
 * blocks. The caller owns initialization and lifetime of the pool.
 * Failed operations leave the pool and output unchanged. */
int nexus_v1_scene_vram_allocate(uint8_t *vram, size_t size,
    uint32_t *head, uint16_t blocks, uint32_t *offset);
int nexus_v1_scene_vram_release(uint8_t *vram, size_t size,
    uint32_t *head, uint32_t offset, uint16_t blocks);
/* Check that a bounded byte range does not intersect the valid free list. */
int nexus_v1_scene_vram_range_outside_free_list(const uint8_t *vram, size_t size,
    uint32_t head, uint32_t offset, uint32_t bytes);
#endif
