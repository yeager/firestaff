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
} Nexus_V1_StabgNbg2Panels;

/* Build 8bpp NBG2 character data and two-word names from the cached,
 * retail-verified STABG panels. character_base is a byte address aligned
 * to 32 bytes in VDP2 VRAM. Names refer to that address. The caller owns
 * the VRAM reservation, map placement, CRAM reservation and display state.
 * Output is unchanged on failure. */
int nexus_v1_stabg_nbg2_build(Nexus_V1_StabgNbg2Panels *output,
    const Nexus_UI_Manager *manager, const int *maps, size_t count,
    uint32_t character_base);

#endif
