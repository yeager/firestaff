#ifndef NEXUS_V1_STABG_NBG2_H
#define NEXUS_V1_STABG_NBG2_H

#include "nexus_v1_ui_surfaces.h"

#define NEXUS_STABG_NBG2_MAX_SLOTS 4U
#define NEXUS_STABG_NBG2_TILES_PER_SLOT 48U

typedef struct {
    /* Saturn bus-order two-word pattern names, arranged in slot order.
     * Each slot contains six rows of eight names. */
    uint8_t names[NEXUS_STABG_NBG2_MAX_SLOTS][6][8][4];
    /* Each tile contains 8x8 palette indices in row-major order. */
    uint8_t characters[NEXUS_STABG_NBG2_MAX_SLOTS * NEXUS_STABG_NBG2_TILES_PER_SLOT][64];
    uint8_t cram[512];
    size_t slot_count;
    uint32_t character_base;
} Nexus_V1_StabgNbg2Panels;

/* Build 8bpp NBG2 character data and two-word names from the cached,
 * retail-verified STABG panels. character_base is a byte address aligned
 * to 32 bytes in VDP2 VRAM. Names refer to that address. The caller owns
 * the VRAM reservation, map placement, CRAM reservation and display state.
 * Output is unchanged on failure. */
int nexus_v1_stabg_nbg2_build(Nexus_V1_StabgNbg2Panels *output,
    const Nexus_UI_Manager *manager, const int *maps, size_t count,
    uint32_t character_base);

/* Copy the generated tiles into a caller-reserved 64x64 two-word name
 * page and VRAM character span. The caller grants the CRAM entries used
 * by the nontransparent panel pixels.
 * All addresses are byte offsets. The page and character span must not
 * overlap. Buffers must not alias each other or the source. Failure leaves
 * both memories unchanged. Register configuration remains with the caller. */
int nexus_v1_stabg_nbg2_upload(const Nexus_V1_StabgNbg2Panels *panels,
    uint8_t *vram, size_t vram_size, uint8_t *cram, size_t cram_size,
    uint32_t name_page_base, unsigned first_column, unsigned first_row);

#endif
