#ifndef FIRESTAFF_CSB_V22_SCENE_MESH_INTERNAL_H
#define FIRESTAFF_CSB_V22_SCENE_MESH_INTERNAL_H

#include "csb_v22_scene_mesh.h"

/* Emit one Modern cell using the same geometry rules as the source view.
 * The resulting source_square is zero until the caller assigns its identity. */
int csb_v22_scene_mesh_build_cell(const CSB_V22_SnapshotCell *cell,
                                  int party_direction, CSB_V22_SceneMesh *output);

#endif
