#ifndef FIRESTAFF_CSB_V22_WIDE_POTION_H
#define FIRESTAFF_CSB_V22_WIDE_POTION_H

#include "csb_v22_scene_things_pc34.h"

typedef struct CSB_V22_WidePotionPlacement {
    int visible;
    int variant; /* Modern potion template 0, 1, 2 or 3. */
    float x, z;
} CSB_V22_WidePotionPlacement;

/* Central cells retain F0115's source admission and placement. Additional
 * cells use the same quarter-square world coordinates without a source view
 * ID. Visibility here excludes wall occlusion and pile offsets. */
int csb_v22_wide_potion_placement(
    const CSB_V22_WideThings *things, int thing_index,
    const CSB_V22_WideCells *cells, int party_direction,
    CSB_V22_WidePotionPlacement *output);

/* Translate the matching local potion template in the common 8-float
 * vertex layout. Capacity is in floats. The caller applies any pile offset
 * to placement.x/z before calling. Input and output may be identical. */
int csb_v22_wide_potion_translate(
    const CSB_V22_WidePotionPlacement *placement, const float *local_vertices,
    int vertex_count, float *output, size_t capacity);

#endif
