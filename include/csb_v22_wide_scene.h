#ifndef FIRESTAFF_CSB_V22_WIDE_SCENE_H
#define FIRESTAFF_CSB_V22_WIDE_SCENE_H

#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v22_scene_things_pc34.h"
#include "csb_v22_wide_visible_packet.h"

/* Caller-owned scratch storage. Allocate outside the render stack and reuse
 * between frames. A failed prepare invalidates the previous contents. */
typedef struct CSB_V22_WideScene {
    int valid;
    int unresolved_groups;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_WideCells cells;
    CSB_V22_WideMesh mesh;
    CSB_V22_WideDrawPacket packet;
    CSB_V22_WideThings things;
} CSB_V22_WideScene;

/* Prepare read-only F31 scene geometry and candidates at the requested
 * aperture aspect. The packet retains all wall shadow segments. Things are
 * candidates, not draw commands. Unresolved live groups are counted and
 * remain marked unresolved. The caller must handle them before presenting.
 * This API does not advance simulation or enable the active presenter. */
int csb_v22_wide_scene_prepare(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace);

/* Prepare full geometry for the live projection. The standalone visibility
 * filter is calibrated to the original eye, so the live renderer retains
 * every wall and quad until that calibration is verified. */
int csb_v22_wide_scene_prepare_full(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace);

struct CSB_V1_F31DoorFrame;
/* Live F31 page. The source panel and its shadow share F0111's flip. */
int csb_v22_wide_scene_prepare_frame(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, const struct CSB_V1_F31DoorFrame *doors);

#endif
