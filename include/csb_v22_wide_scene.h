#ifndef FIRESTAFF_CSB_V22_WIDE_SCENE_H
#define FIRESTAFF_CSB_V22_WIDE_SCENE_H

#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v22_door_glide.h"
#include "csb_v22_scene_things_pc34.h"
#include "csb_v22_wide_visible_packet.h"

/* Squares from the third row ahead to the eighth, and around the party for an
 * eye on its way, that the carved stone view draws as plain walls, floor and
 * ceiling in the dark. `faces` has bit 0 for the floor and ceiling, bits 1, 2
 * and 3 for a wall ahead, to the left and to the right, bits 4 and 5 for a
 * closed door across or along the view, and bit 6 for a wall at the near side. */
#define CSB_V22_WIDE_FAR_DEPTH 8
#define CSB_V22_WIDE_FAR_MAX 297
typedef struct CSB_V22_WideFar {
    int count;
    struct { int8_t depth, lateral; uint8_t faces, door_set; } cells[CSB_V22_WIDE_FAR_MAX];
} CSB_V22_WideFar;

/* Caller-owned scratch storage. Allocate outside the render stack and reuse
 * between frames. A failed prepare invalidates the previous contents. */
typedef struct CSB_V22_WideScene {
    int valid;
    int unresolved_groups;
    const void *cache_owner;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_WideCells cells;
    CSB_V22_WideMesh mesh;
    CSB_V22_WideDrawPacket packet;
    CSB_V22_WideFar beyond; /* Empty without carved stone. */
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

/* Cache only the static geometry and draw packet. Source Things and live
 * groups are resolved on every frame. Keep the cache and workspace together
 * and zero-initialize the cache before its first use. Do not modify the
 * workspace's geometry between cached calls. Other
 * prepare functions invalidate its association automatically. */
typedef struct CSB_V22_WideGeometryCache {
    int valid, reused, width, height, has_doors;
    const CSB_V22_WideScene *owner;
    const CSB_V1_DungeonData *dungeon;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_WideCells cells;
    CSB_V22_WideFar beyond;
    int8_t door_vertical[CSB_V22_WIDE_MAX_CELLS];
    int8_t door_set[CSB_V22_WIDE_MAX_CELLS];
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    int door_pose[4];
    uint8_t door_flip[3], door_state[3];
    /* Set by the caller, once. Stairs ahead become closed walls, because the
     * carved stone shader builds the flight behind them. */
    int carved_stone;
    /* Set by the caller for an eye on its way through a step or a turn. Also
     * builds the squares around the party that the still view leaves out. */
    int passing;
    /* Set the clock by the caller with csb_v22_door_glide_frame. How far each
     * door is closed in this frame, from 0 to 4, and -1 for the door as the
     * game has it. */
    CSB_V22_DoorGlide doors;
    float door_place[CSB_V22_WIDE_MAX_CELLS];
} CSB_V22_WideGeometryCache;

int csb_v22_wide_scene_prepare_frame_cached(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, const struct CSB_V1_F31DoorFrame *doors,
    CSB_V22_WideGeometryCache *cache);

#endif
