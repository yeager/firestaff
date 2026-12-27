#ifndef DM1_MODERN_ITEM_NORMALS_H
#define DM1_MODERN_ITEM_NORMALS_H

#include "dm1_modern_creature_mesh.h"

/* Smooth coincident corners of the same material below a crease angle.
 * Call once after constructing a static item mesh. */
void dm1_modern_item_smooth_normals(DM1ModernCreatureMesh *mesh, float minDot);

#endif
