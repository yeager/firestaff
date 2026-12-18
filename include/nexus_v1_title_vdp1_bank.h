#ifndef NEXUS_V1_TITLE_VDP1_BANK_H
#define NEXUS_V1_TITLE_VDP1_BANK_H

#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_title_menu_layout.h"

/* Render a mode-0 colour-bank sprite from an authenticated Japanese TITLE.BIN byte span.
 * The packet is in Saturn bus order. The caller must establish that the
 * packet and TITLE.BIN offset belong to the same live scene instance.
 * The source bytes are already in Saturn texture byte order. Failure
 * leaves the word surface unchanged. No presentation permission is implied. */
int nexus_v1_title_vdp1_bank_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t packet[32], size_t packet_size,
    const uint8_t *title_bin, size_t title_size,
    size_t source_offset, int source_join_verified,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterReceipt *receipt);

/* Draw the five Japanese title-menu sprites in source emission order over
 * an existing VDP1 scene. Descriptors must belong to this layout and the
 * supplied CRAM must be the same display state. Failure leaves the surface
 * and receipt unchanged. The caller owns scene ordering and presentation. */
int nexus_v1_title_menu_vdp1_draw_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *descriptors, size_t descriptor_size, int descriptors_verified,
    const uint8_t *title_bin, size_t title_size, const uint8_t *cram, size_t cram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1BatchReceipt *receipt);

/* Draw from uploaded Saturn bus-order VRAM after checking each image against
 * its authenticated TITLE.BIN span and its palette against CRAM. Failure
 * leaves the surface and receipt unchanged. */
int nexus_v1_title_menu_vdp1_draw_vram_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *descriptors, size_t descriptor_size, int descriptors_verified,
    const uint8_t *title_bin, size_t title_size, const uint8_t *cram, size_t cram_size,
    const uint8_t *vram_bus, size_t vram_size,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1BatchReceipt *receipt);

#endif
