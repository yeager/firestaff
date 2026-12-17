#ifndef THERON_V1_SCENE_GROUND_LOOKUP_BRIDGE_H
#define THERON_V1_SCENE_GROUND_LOOKUP_BRIDGE_H
#include "theron_v1_scene_ground_handler.h"
#include "theron_v1_scene_lookup_traversal.h"
#include "theron_v1_scene_lookup_finish.h"

typedef struct {
    TheronV1SceneGroundHandlerSource handler;
    TheronV1SceneLookupTraversalSource lookup;
    TheronV1SceneLookupFinishSource finish;
    uint32_t tag;
} TheronV1SceneGroundLookupBridgeSource;
typedef struct {
    TheronV1SceneLookupTraversal lookup;
    TheronV1SceneObjectRender render;
    uint16_t handler,saved_pointer;
    unsigned phase;
} TheronV1SceneGroundLookupBridge;
typedef enum {
    THERON_LOOKUP_BRIDGE_INVALID=-1,
    THERON_LOOKUP_BRIDGE_UNSUPPORTED,
    THERON_LOOKUP_BRIDGE_SCAN,
    THERON_LOOKUP_BRIDGE_DRAW,
    THERON_LOOKUP_BRIDGE_CONTINUE,
    THERON_LOOKUP_BRIDGE_RETURN,
    THERON_LOOKUP_BRIDGE_EXTERNAL
} TheronV1SceneGroundLookupBridgeAction;
bool theron_v1_scene_ground_lookup_bridge_read(const uint8_t *,size_t,const char *,
    TheronV1SceneGroundLookupBridgeSource *);
/* Enter $B104/$B13E (US $B187/$B1C1) with a non-sentinel $4B/$4C.
 * X/Y are live at the handler. RAM is the bus's MPR1 page. Binary mode,
 * MPR5=$70 and live source mappings are required. The bridge owns the
 * $A61D pointer frame's saved value, while the caller owns the CPU stack. */
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_begin(
    const TheronV1SceneGroundLookupBridgeSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t *ram,size_t size,uint16_t handler,uint8_t mpr5,
    bool decimal_mode,uint8_t x,uint8_t y,TheronV1SceneGroundLookupBridge *,
    uint16_t *next_pc);
/* SCAN executes one lookup iteration. EXTERNAL supplies $A63F or $A686
 * when the bounded helper cannot continue. DRAW supplies $C522 and render
 * state for the existing tile/row APIs. CONTINUE supplies $B111/$B194. */
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_step(
    const TheronV1SceneGroundLookupBridgeSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t *ram,size_t size,TheronV1SceneGroundBankView,
    void *context,uint8_t mpr5,bool decimal_mode,TheronV1SceneGroundLookupBridge *,
    uint16_t *next_pc);
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_draw_return(
    const TheronV1SceneGroundLookupBridgeSource *,uint16_t returned_pc,
    TheronV1SceneGroundLookupBridge *,uint16_t *next_pc);
/* Enter CONTINUE with live Y. Only $51=0 and the bounded lookup entry
 * are admitted. Other paths remain caller-owned at $B111/$B194. */
TheronV1SceneGroundLookupBridgeAction theron_v1_scene_ground_lookup_bridge_continue(
    const TheronV1SceneGroundLookupBridgeSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t *ram,size_t size,uint8_t mpr5,bool decimal_mode,
    uint8_t y,TheronV1SceneGroundLookupBridge *,uint16_t *next_pc);
#endif
