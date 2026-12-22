#ifndef FIRESTAFF_CSB_V22_MUMMY_ASPECT_PC34_H
#define FIRESTAFF_CSB_V22_MUMMY_ASPECT_PC34_H

#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_scene_things_pc34.h"

/* Select an original F31 mummy front/side/back/attack bitmap from a resolved
 * current-map group, with optional horizontal mirroring. */
int csb_v22_mummy_aspect_for_group_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, CSB_V22_F31_MummyAspect *out_aspect,
    int *out_mirror);

#endif
