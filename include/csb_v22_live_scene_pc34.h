#ifndef FIRESTAFF_CSB_V22_LIVE_SCENE_PC34_H
#define FIRESTAFF_CSB_V22_LIVE_SCENE_PC34_H

#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v22_scene_mesh.h"

/* Read the current PC/I34-style CSB runtime dungeon without advancing game
 * state. Both outputs are left untouched when the view is unsupported. */
int csb_v22_live_scene_build_pc34(
    const CSB_V1_RuntimeProfile *runtime,
    CSB_V22_SceneSnapshot *snapshot,
    CSB_V22_SceneMesh *mesh);

#endif
