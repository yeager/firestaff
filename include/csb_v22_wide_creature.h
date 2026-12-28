#ifndef FIRESTAFF_CSB_V22_WIDE_CREATURE_H
#define FIRESTAFF_CSB_V22_WIDE_CREATURE_H

#include "csb_v22_scene_things_pc34.h"

typedef struct CSB_V22_WideCreaturePlacement {
    int visible;
    int heading_delta; /* (party direction - creature direction) & 3. */
    uint8_t aspect; /* Raw live F0115 aspect byte for the selected member. */
    float x, z;
} CSB_V22_WideCreaturePlacement;

/* Requires a group resolved from the live active-group owner. Source view
 * cells retain F0115 admission and position. Extra cells use the same live
 * quarter-square positions without a source view ID. Wall occlusion remains
 * the caller's responsibility. */
int csb_v22_wide_creature_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction, int creature_index,
    CSB_V22_WideCreaturePlacement *output);

/* Translate a local, already headed actor template in 8-float layout.
 * Capacity is measured in floats. Input and output may be identical. */
int csb_v22_wide_creature_translate(
    const CSB_V22_WideCreaturePlacement *placement, const float *local_vertices,
    int vertex_count, float *output, size_t capacity);

#endif
