#ifndef NEXUS_V1_FACE_BIN_H
#define NEXUS_V1_FACE_BIN_H

#include <stdint.h>

#define NEXUS_FACE_BIN_PORTRAIT_COUNT 20
#define NEXUS_FACE_BIN_PORTRAIT_WIDTH 56
#define NEXUS_FACE_BIN_PORTRAIT_HEIGHT 56
#define NEXUS_FACE_BIN_PALETTE_COLORS 64
#define NEXUS_FACE_BIN_TILE_SIZE 8
#define NEXUS_FACE_BIN_TILES_PER_ROW 7
#define NEXUS_FACE_BIN_TILE_COUNT 49
#define NEXUS_FACE_VDP2_TILE_BASE 0x23c80U
#define NEXUS_FACE_VDP2_TILE_STRIDE 0xc40U
#define NEXUS_FACE_VDP2_PALETTE_BASE 0x400U
#define NEXUS_FACE_VDP2_PALETTE_STRIDE 0x80U

typedef struct {
    int valid;
    int portrait_count;
    uint32_t file_size;
    uint16_t offsets[NEXUS_FACE_BIN_PORTRAIT_COUNT];
} Nexus_V1_FaceBinHeader;

typedef struct {
    int valid;
    int index;
    uint32_t palette_rgba[NEXUS_FACE_BIN_PALETTE_COLORS];
    uint8_t pixels[NEXUS_FACE_BIN_PORTRAIT_WIDTH *
                   NEXUS_FACE_BIN_PORTRAIT_HEIGHT];
    uint32_t pixel_hash;
} Nexus_V1_FaceBinPortrait;

typedef struct {
    int valid;
    int portrait_count;
    int decoded_count;
    int failed_count;
    Nexus_V1_FaceBinPortrait portraits[NEXUS_FACE_BIN_PORTRAIT_COUNT];
} Nexus_V1_FaceBinDecodeResult;

/* Retail FUN_060355c4 stages one 56x56 portrait in 8x8 tile order,
 * ORing the party slot into the upper two bits of each pixel. The palette
 * words remain in Saturn order as numeric values. Display placement and
 * palette upload timing are caller-owned. */
typedef struct {
    uint16_t palette[NEXUS_FACE_BIN_PALETTE_COLORS];
    uint8_t tiles[NEXUS_FACE_BIN_PORTRAIT_WIDTH * NEXUS_FACE_BIN_PORTRAIT_HEIGHT];
} Nexus_V1_FaceBinSlot;

int nexus_v1_face_bin_prepare_slot(const uint8_t *data, int data_size,
    const Nexus_V1_FaceBinHeader *header, int portrait_index, unsigned slot,
    Nexus_V1_FaceBinSlot *out);

/* Write the retail portrait staging spans into byte-addressed VDP2 memory.
 * CRAM is the canonical 2 KiB view. The caller owns mirroring and timing.
 * Failure leaves both memory views unchanged. */
int nexus_v1_face_bin_upload_slot(const uint8_t *data, int data_size,
    const Nexus_V1_FaceBinHeader *header, int portrait_index, unsigned slot,
    uint8_t *vram, unsigned vram_size, uint8_t *cram, unsigned cram_size);

/* Upload the first count party slots together, leaving memory unchanged if
 * any portrait or destination is invalid. */
int nexus_v1_face_bin_upload_party(const uint8_t *data, int data_size,
    const Nexus_V1_FaceBinHeader *header, const int *portrait_indices, unsigned count,
    uint8_t *vram, unsigned vram_size, uint8_t *cram, unsigned cram_size);

int nexus_v1_face_bin_parse_header(const uint8_t *data, int data_size,
                                   Nexus_V1_FaceBinHeader *out);

int nexus_v1_face_bin_decode_portrait(const uint8_t *data, int data_size,
                                      const Nexus_V1_FaceBinHeader *header,
                                      int portrait_index,
                                      Nexus_V1_FaceBinPortrait *out);

int nexus_v1_face_bin_decode_all(const uint8_t *data, int data_size,
                                 Nexus_V1_FaceBinDecodeResult *out);

#endif
