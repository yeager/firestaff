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
    /* Valid for the extended sentinel-only RETURN paths. */
    uint8_t return_a, return_x, return_y;
    bool pending;
} TheronV1SceneGroundHandler;
typedef enum {
    THERON_GROUND_HANDLER_INVALID=-1,
    THERON_GROUND_HANDLER_UNSUPPORTED,
    THERON_GROUND_HANDLER_DRAW,
    THERON_GROUND_HANDLER_RETURN,
    THERON_GROUND_HANDLER_CONTINUE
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
/* Extended entry for $B104/$B13E. X/Y are live at handler entry.
 * Only the $A61D immediate $FFFE path is supported. Other list
 * traversals return UNSUPPORTED before effects. Existing handlers
 * are also accepted. */
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_begin_xy(
    const TheronV1SceneGroundHandlerSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint16_t handler,uint8_t mpr5,bool decimal_mode,
    uint8_t x,uint8_t y,TheronV1SceneGroundHandler *,uint16_t *next_pc);
/* After $B104's draw, resume yields CONTINUE at $B111. Supply the live
 * Y there. Only $AC7D's $51=0 and the second $A61D sentinel path are
 * supported. RETURN identifies the handler RTS. */
TheronV1SceneGroundHandlerAction theron_v1_scene_ground_handler_continue_b104(
    const TheronV1SceneGroundHandlerSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t mpr5,bool decimal_mode,uint8_t y,
    TheronV1SceneGroundHandler *,uint16_t *next_pc);
#endif
