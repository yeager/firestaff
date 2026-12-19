#ifndef NEXUS_V1_TITLE_CG_H
#define NEXUS_V1_TITLE_CG_H

#include <stdint.h>
#include <stddef.h>

#define NEXUS_TITLE_CG_TILE_SIZE     8
#define NEXUS_TITLE_CG_TILE_BYTES    32
#define NEXUS_TITLE_CG_TILE_COUNT    5249

typedef struct {
    int valid;
    int tile_count;
    uint32_t tile_hash;
} Nexus_V1_TitleCgDecodeResult;

int nexus_v1_title_cg_decode(const uint8_t *data, int data_size,
                              Nexus_V1_TitleCgDecodeResult *out);

int nexus_v1_title_cg_render_tile(const uint8_t *data, int data_size,
                                   int tile_index,
                                   const uint32_t palette[16],
                                   uint32_t *rgba_out);

/* Copy the complete verified TITLE.CG member to VDP2 bus-order VRAM.
 * The 32-byte prefix is included. Other VRAM remains unchanged.
 * This reconstructs the upload endpoint without modeling its timing. */
#define NEXUS_TITLE_CG_MEMBER_BYTES 167968U
#define NEXUS_TITLE_CG_VDP2_OFFSET 0x24000U
int nexus_v1_title_cg_is_retail(const uint8_t *source, size_t source_size);
int nexus_v1_title_cg_upload(const uint8_t *source, size_t source_size,
                             uint8_t *vram, size_t vram_size);

#endif
