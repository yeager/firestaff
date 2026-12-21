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

/* Execute the retail NBG2 page initializer's 4096-byte name fill.
 * The destination is derived from the verified DM.BIN address table.
 * The caller owns the VRAM image and the remaining page and character data.
 * Failure leaves VRAM unchanged. */
int nexus_v1_stabg_nbg2_initialize_names(const uint8_t *dm, size_t dm_size,
    int dm_verified, uint8_t *vram, size_t vram_size);

/* Reinitialize the source-owned name fill after checking that every name
 * outside the active panel slots already has the retail blank value.
 * The caller uploads the active panels afterward. Other names are preserved
 * by rejecting an incompatible page. Failure leaves VRAM unchanged. */
int nexus_v1_stabg_nbg2_rebuild_names(const uint8_t *dm, size_t dm_size,
    int dm_verified, size_t panel_count, uint8_t *vram, size_t vram_size);

/* Restore the complete retail STABG character bank at 0x64000. The caller
 * must reserve the 791-tile span for STABG before calling. */
int nexus_v1_stabg_nbg2_initialize_tiles(const Nexus_UI_Manager *manager,
    uint8_t *vram, size_t vram_size);
/* Restore the eight source colors used by the four live stat groups.
 * The caller reserves these CRAM entries. Failure leaves CRAM unchanged. */
int nexus_v1_stabg_nbg2_initialize_stat_palette(const Nexus_UI_Manager *manager,
    uint8_t *cram, size_t cram_size);
/* Borrow the authenticated 791-tile bank while the manager remains alive. */
const uint8_t *nexus_v1_stabg_nbg2_tiles(const Nexus_UI_Manager *manager);

/* Write retail pattern names and palette entries using the resident STABG
 * tile bank. The bank must exactly match the source. Failure changes nothing. */
int nexus_v1_stabg_nbg2_upload_retail(const Nexus_UI_Manager *manager,
    const int *maps, size_t count, uint8_t *vram, size_t vram_size,
    uint8_t *cram, size_t cram_size, uint32_t page);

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

/* Identify the captured panels at the retail HUD positions. The caller
 * verifies the NBG2 8x8, two-word, unscrolled profile and page ownership.
 * Every pixel and used palette entry must match STABG. Empty slots must be
 * transparent. A completely empty page reports count zero and leader -1.
 * Outputs remain unchanged on failure. */
int nexus_v1_stabg_nbg2_detect_panels(const Nexus_UI_Manager *manager,
    const uint8_t *vram, size_t vram_size, const uint8_t *cram, size_t cram_size,
    uint32_t name_page_base, size_t *count, int *leader);

#endif
