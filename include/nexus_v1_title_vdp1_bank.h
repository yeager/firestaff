#ifndef NEXUS_V1_TITLE_VDP1_BANK_H
#define NEXUS_V1_TITLE_VDP1_BANK_H

#include "nexus_v1_scene_vdp1_raster.h"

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

#endif
