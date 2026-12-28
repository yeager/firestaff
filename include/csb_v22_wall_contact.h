#ifndef FIRESTAFF_CSB_V22_WALL_CONTACT_H
#define FIRESTAFF_CSB_V22_WALL_CONTACT_H

#include "csb_v22_draw_packet.h"
#include <stdint.h>

/* One four-bit edge mask per party-relative source square. The wide source
 * candidate cone spans x=-16..16, z=-4..0. Six GLSL uvec4s hold 165 masks. */
#define CSB_V22_CONTACT_WORDS 24
#define CSB_V22_CONTACT_RADIUS 0.16f

/* Only full-height, unit-length solid source walls contribute. Moving
 * masked doors and partial panels deliberately leave the grid empty.
 * Edge bits are left, right, near (+z), far (-z), respectively.
 * Coordinates outside the supported view are ignored. */
int csb_v22_wall_contact_build(const CSB_V22_DrawWall *walls, int count,
                               uint32_t words[CSB_V22_CONTACT_WORDS]);

#endif
