#ifndef FIRESTAFF_DM2_V22_DOOR_MESH_H
#define FIRESTAFF_DM2_V22_DOOR_MESH_H

#include "csb_v22_mummy_mesh.h"

/* Closed panel in local coordinates for the Modern PBR pass. The source
 * image supplies the face UVs and silhouette. Thickness and bevels are
 * presentation choices. Height matches the shared local volume shader. */
int dm2_v22_door_mesh_build(float half_width, CSB_V22_MummyMesh *out);

#endif
