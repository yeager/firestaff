#ifndef NEXUS_V1_SCENE_POOL_LAYOUT_H
#define NEXUS_V1_SCENE_POOL_LAYOUT_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t words[7]; /* Logical words at offsets 0,2,4,6,8,10,24 */
    uint32_t pointers[4]; /* 06095228, 06095230, 06095238, 06095240 */
    uint32_t free_head;
} Nexus_V1_ScenePoolLayout;

/* Resolve the title initializer's header through the retail caller at
 * 0601166e..06011674. The source must already be hash-verified. The returned
 * 36 bytes borrow the DM.BIN buffer. Outputs remain unchanged on failure. */
int nexus_v1_scene_title_pool_header(const uint8_t *dm, size_t size,
    int source_verified, const uint8_t **header, size_t *header_size);

/* Decode the layout built by DM.BIN 060830d4..06083198.
 * header is the caller-owned six-word input at r13; base is the value
 * at 06095200. The caller must establish their active scene ownership.
 * This only computes layout. It does not initialize or attest VRAM. */
int nexus_v1_scene_pool_layout(const uint8_t *header, size_t size,
    uint32_t base, Nexus_V1_ScenePoolLayout *out);
/* Initialize the free-list node as 06083476..06083492 does. The caller
 * supplies the active header and VDP1 VRAM bus image. Other VRAM bytes are
 * preserved. On failure neither VRAM nor the output head changes. */
int nexus_v1_scene_pool_initialize(const uint8_t *header, size_t header_size,
    uint8_t *vram, size_t vram_size, uint32_t *head);

#endif
