#ifndef FIRESTAFF_DM2_MODERN_BODIES_H
#define FIRESTAFF_DM2_MODERN_BODIES_H

#include "dm2_modern_scene.h"

/* Turns the shared DM1 and CSB models into triangles of a DM2 view. */

typedef struct DM2_ModernMeshVertex {
    float at[3], normal[3], uv[2];
    float color[3];       /* linear, for items */
    float surface[3];     /* roughness, metal and glow, for items */
} DM2_ModernMeshVertex;

/* 1 to 99 are shared with DM1 and CSB. DM2's own are 100 and the GDAT type.
 * 201 to 206 are its items, one pixel wide at size 1. */
enum { DM2_BODY_FILES = 220 };

/* 1 when the model can be drawn. It is loaded on the first call. */
int dm2_modern_body_known(const DM2_ModernBody *body);
/* How far an item that is built from tubes and plates leans, or 0 for others.
 * Its body has kind 2, item and subtype are its GDAT category and type, and
 * width and size those of its picture. */
float dm2_modern_craft_tilt(int category, int type);
/* The number of vertices, at most `capacity`, or zero. */
int dm2_modern_body_build(const DM2_ModernBody *body, DM2_ModernMeshVertex *out,
                          int capacity);
/* The two skin pages of dm1_modern_creature_skin.h. */
const uint8_t *dm2_modern_body_skin(int file);
/* Reads a model and its skin on another thread, one at a time. Returns 1 when
 * they are here, 0 while they are on their way and -1 when there are none. */
int dm2_modern_body_expect(int file);
/* Frees the pages once they are on the graphics card. */
void dm2_modern_body_drop_skin(int file);
void dm2_modern_bodies_free(void);

#endif
