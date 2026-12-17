#ifndef THERON_V1_SCENE_GROUND_HANDLER_H
#define THERON_V1_SCENE_GROUND_HANDLER_H
#include "theron_v1_scene_object_render.h"
typedef struct {
    TheronV1SceneObjectRenderSource render;
    bool jp;
    uint32_t tag;
} TheronV1SceneGroundHandlerSource;
typedef struct {
    TheronV1SceneObjectRender render;
    uint16_t handler, expected_pc;
    bool pending;
} TheronV1SceneGroundHandler;
typedef enum {
    THERON_GROUND_HANDLER_INVALID=-1,
    THERON_GROUND_HANDLER_UNSUPPORTED,
    THERON_GROUND_HANDLER_DRAW,
    THERON_GROUND_HANDLER_RETURN
} TheronV1SceneGroundHandlerAction;

bool theron_v1_scene_ground_handler_read(const uint8_t *,size_t,const char *,
    TheronV1SceneGroundHandlerSource *);
/* Enter one selected ground handler with its live code/mappings. Supports
 * $B120, $B128 and $B29C (US regional equivalents). DRAW yields the
 * embedded object renderer at $C522. RETURN supplies the handler RTS
 * address, whose stack execution remains caller-owned. Other handlers
 * return UNSUPPORTED without effects. Binary mode, MPR5=$70 required. */
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_begin(
    const TheronV1SceneGroundHandlerSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint16_t handler,uint8_t mpr5,bool decimal_mode,
    TheronV1SceneGroundHandler *,uint16_t *next_pc);
/* After the existing object renderer has returned, pass its actual next
 * PC. This may start the second draw in $B128. The caller owns tile/row
 * execution, CPU stack, flags, mappings and timing. A divergent return is
 * rejected. Bus effects after execution starts are not rolled back. */
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_resume(
    const TheronV1SceneGroundHandlerSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t mpr5,bool decimal_mode,uint16_t returned_pc,
    TheronV1SceneGroundHandler *,uint16_t *next_pc);
#endif
