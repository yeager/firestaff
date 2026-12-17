#ifndef NEXUS_V1_SCENE_VRAM_INIT_H
#define NEXUS_V1_SCENE_VRAM_INIT_H
#include <stddef.h>
#include <stdint.h>
/* Reset the free list from the 26-byte BE runtime configuration.
 * SH-2 06083476..06083494 reads base at +20 and block count at +24.
 * The caller supplies the initialized configuration and owns the VRAM.
 * The bounded host helper rejects invalid ranges without modifying outputs. */
int nexus_v1_scene_vram_init(uint8_t *vram, size_t size,
    const uint8_t *config, size_t config_size, uint32_t *head);
#endif
