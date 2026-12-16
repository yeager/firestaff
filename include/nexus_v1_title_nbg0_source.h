#ifndef NEXUS_V1_TITLE_NBG0_SOURCE_H
#define NEXUS_V1_TITLE_NBG0_SOURCE_H

#include <stddef.h>
#include <stdint.h>

/*
 * Copy the authenticated Japanese TITLE.BIN span observed at VDP2 VRAM
 * 0x0d404. The destination uses bus byte order and must contain all 512 KiB.
 * This only updates the observed span. It does not construct the full layer.
 * Return zero without modifying VRAM when the source or destination is invalid.
 */
int nexus_v1_title_nbg0_copy_source(const uint8_t *title_bin, size_t title_size,
                                    uint8_t *vram, size_t vram_size);

#endif
