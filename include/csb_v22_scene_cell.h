#ifndef FIRESTAFF_CSB_V22_SCENE_CELL_H
#define FIRESTAFF_CSB_V22_SCENE_CELL_H

typedef struct CSB_V22_SceneCell {
    int depth;
    int lateral;
} CSB_V22_SceneCell;

/* ReDMCSB DEFS.H MEDIA720 PC/I34 view-square IDs 0..18. The party is D0C.
 * Returns zero for non-PC/I34 or unused IDs; does not infer a floor map. */
int csb_v22_scene_cell_from_pc34_view_square(int view_square,
                                              CSB_V22_SceneCell *out_cell);

#endif
