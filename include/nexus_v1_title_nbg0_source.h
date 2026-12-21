#ifndef NEXUS_V1_TITLE_NBG0_SOURCE_H
#define NEXUS_V1_TITLE_NBG0_SOURCE_H

#include <stddef.h>
#include <stdint.h>

/* Authenticate the complete regional TITLE.BIN before loading it into
 * the source resource directory. */
int nexus_v1_title_nbg0_source_valid(const uint8_t *title_bin, size_t title_size);

/*
 * Copy the authenticated Japanese TITLE.BIN span observed at VDP2 VRAM
 * 0x0d404. The destination uses bus byte order and must contain all 512 KiB.
 * This only updates the observed span. It does not construct the full layer.
 * Return zero without modifying VRAM when the source or destination is invalid.
 */
int nexus_v1_title_nbg0_copy_source(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *vram, size_t vram_size);

#define NEXUS_V1_TITLE_NBG0_BITMAP_BYTES (512U * 256U)

/* Copy one source TITL/PP plane to a 512-byte-stride NBG0 bitmap.
 * x and y are the source region coordinates from the title state.
 * The authenticated source and destination must not overlap. Other bitmap
 * bytes are preserved. Failure leaves the bitmap unchanged. */
int nexus_v1_title_nbg0_copy_titl(const uint8_t *title_bin, size_t title_size,
    unsigned titl_id, unsigned x, unsigned y, uint8_t *bitmap, size_t bitmap_size);

/* Compare a loaded TITL record with its complete authenticated source range.
 * The supplied span starts at the record header. */
int nexus_v1_title_nbg0_titl_record_matches(const uint8_t *title_bin, size_t title_size,
    unsigned titl_id, const uint8_t *record, size_t available);

/* Build the regional title's 512x256 NBG0 bitmap using the retained
 * frame-8037 endpoint. The bitmap is cleared and populated from the retail
 * TITLE.BIN transfer spans in their observed order. This reconstructs the
 * endpoint and does not model intermediate VDP2 writes or other VRAM regions.
 * Source and destination must not overlap. Failure leaves output unchanged. */
int nexus_v1_title_nbg0_build_bitmap(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *bitmap, size_t bitmap_size);

#define NEXUS_V1_TITLE_NBG0_PALETTE_BYTES (256U * 2U)

/* Copy the regional title's NBG0 CRAM bank in Saturn bus order.
 * This supplies only the first 256 color words. Other CRAM banks remain
 * independently owned. Failure leaves output unchanged. */
int nexus_v1_title_nbg0_build_palette(const uint8_t *title_bin, size_t title_size,
                                      uint8_t *palette, size_t palette_size);

/* Reproduce the Japanese DM.BIN initialization of the 224-word back table
 * at VRAM 0x7f000. Other VRAM remains unchanged. This represents the
 * initialized endpoint and does not model the timing of the writes. */
int nexus_v1_title_build_back_table(const uint8_t *dm, size_t dm_size,
                                    uint8_t *vram, size_t vram_size);

#endif
