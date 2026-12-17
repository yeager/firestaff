#ifndef THERON_V1_SCENE_OBJECT_RENDER_H
#define THERON_V1_SCENE_OBJECT_RENDER_H

#include "theron_v1_scene_object_pipeline.h"
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_row_callback.h"

typedef struct {
    TheronV1SceneObjectPipelineSource object;
    TheronV1SceneBitmapSource bitmap;
    TheronV1SceneRowCallbackSource row;
    uint32_t tag;
} TheronV1SceneObjectRenderSource;

typedef struct {
    TheronV1SceneObjectDraw object;
    TheronV1SceneBitmapState bitmap;
} TheronV1SceneObjectRender;

typedef enum {
    THERON_OBJECT_RENDER_INVALID=-1,
    THERON_OBJECT_RENDER_TILE,
    THERON_OBJECT_RENDER_ROW_CALL,
    THERON_OBJECT_RENDER_RETURN
} TheronV1SceneObjectRenderAction;

bool theron_v1_scene_object_render_read(const uint8_t *,size_t,const char *,
    TheronV1SceneObjectRenderSource *);

/* Execute $C1DF through clipping and, when accepted, $C515 setup.
 * The caller owns live mappings, source scratch and the initial MPR5.
 * A return action supplies the continuation PC. */
TheronV1SceneObjectRenderAction theron_v1_scene_object_render_begin(
    const TheronV1SceneObjectRenderSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint16_t caller_return,uint8_t mpr5,bool decimal_mode,
    TheronV1SceneObjectRender *,uint16_t *next_pc);

/* Execute one tile. A row call yields at $C529. The caller must execute
 * that source callback before resuming the row. */
TheronV1SceneObjectRenderAction theron_v1_scene_object_render_tile(
    const TheronV1SceneObjectRenderSource *,Theron_V1_VdcDevice *,
    const TheronV1BitmapBlockBus *,TheronV1SceneBitmapMapMpr,bool decimal_mode,
    TheronV1SceneObjectRender *);

/* Resume after the actual row callback. On return, restore the original
 * MPR5 through the bus mapping callback and supply the continuation PC. */
TheronV1SceneObjectRenderAction theron_v1_scene_object_render_row_resume(
    const TheronV1SceneObjectRenderSource *,const TheronV1BitmapBlockBus *,
    bool decimal_mode,TheronV1SceneObjectRender *,uint16_t *next_pc);
/* Execute the supported source row callback, then resume $C52E.
 * Register and MPR6 values must be live at $C529. The result reports the
 * callback registers. Unsupported callback targets leave the row pending. */
TheronV1SceneObjectRenderAction theron_v1_scene_object_render_row_callback(
    const TheronV1SceneObjectRenderSource *,Theron_V1_VdcDevice *,
    const TheronV1BitmapBlockBus *,TheronV1SceneBitmapMapMpr,uint8_t mpr6,
    uint8_t caller_a,uint8_t caller_y,bool decimal_mode,
    TheronV1SceneObjectRender *,TheronV1SceneRowCallbackResult *,uint16_t *next_pc);
/* Execute one $C522 tile and the supported $C529 callback when the row
 * ends. This projects the source A/Y handoff using the live bus. On TILE,
 * next_pc is $C522; on RETURN it is the caller continuation. The caller
 * owns CPU timing and IRQs. A failure after execution starts may leave
 * partial bus/device effects. */
TheronV1SceneObjectRenderAction theron_v1_scene_object_render_step(
    const TheronV1SceneObjectRenderSource *,Theron_V1_VdcDevice *,
    const TheronV1BitmapBlockBus *,TheronV1SceneBitmapMapMpr,uint8_t mpr6,
    bool decimal_mode,TheronV1SceneObjectRender *,uint16_t *next_pc);
#endif
