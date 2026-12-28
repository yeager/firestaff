#ifndef FIRESTAFF_CSB_V22_WIDE_VISIBLE_PACKET_H
#define FIRESTAFF_CSB_V22_WIDE_VISIBLE_PACKET_H

#include "csb_v22_wide_draw_packet.h"
#include "csb_v22_wide_visibility.h"

/* Omit only camera-occluded opaque cell geometry. Keep every shadow
 * segment from the full mesh because lights can see behind camera walls.
 * Cells and mesh must come from the same wide build. Output is unchanged
 * on failure. Things and transparent effects are not part of this packet. */
int csb_v22_wide_visible_packet_build(
    const CSB_V22_WideCells *cells, const CSB_V22_WideMesh *mesh,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideDrawPacket *output);

#endif
