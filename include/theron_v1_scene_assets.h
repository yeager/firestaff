#ifndef THERON_V1_SCENE_ASSETS_H
#define THERON_V1_SCENE_ASSETS_H

#include "theron_v1_scene_initial.h"
#include "theron_v1_scene_bat_init.h"
#include "theron_v1_scene_camera.h"
#include "theron_v1_scene_object_selector.h"
#include "theron_v1_scene_stage_bands.h"
#include "theron_v1_scene_draw_dispatch.h"
#include "theron_v1_scene_neighbors.h"
#include "theron_v1_scene_surfaces_source.h"

/* Owned copies of the source commands and surface table. These values
 * describe available source data only. They do not select a scene or
 * establish a palette, VDC state, or input event. */
typedef struct {
    int ready;
    char track02_md5[33];
    TheronV1SceneInitialSource initial;
    TheronV1SceneStageBandsSource stage_bands;
    TheronV1SceneDrawDispatchSource draw_dispatch;
    TheronV1SceneNeighborSource neighbors;
    TheronV1SceneSurfaces surfaces;
    TheronV1SceneBatInitSource bat_init;
    /* The ordinary object selector is currently source-bound for JP only. */
    bool object_selector_ready;
    TheronV1SceneObjectSelectorSource object_selector;
    TheronV1SceneCameraSource camera;
} TheronV1SceneAssets;

/* Verify the complete image identity and copy the bounded source data.
 * Supports JP/US MODE1/2352 and the exact JP/US ISO projections.
 * The output is unchanged on failure and borrows no input storage. */
bool theron_v1_scene_assets_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1SceneAssets *out);

#endif
