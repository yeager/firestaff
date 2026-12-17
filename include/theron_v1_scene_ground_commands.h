#ifndef THERON_V1_SCENE_GROUND_COMMANDS_H
#define THERON_V1_SCENE_GROUND_COMMANDS_H
#include "theron_v1_scene_ground_lookup_bridge.h"
#include "theron_v1_scene_ground_dispatch.h"
#include "theron_v1_scene_ground_owner.h"
typedef struct {
    TheronV1SceneGroundLookupBridgeSource handlers;
    TheronV1SceneGroundDispatchSource dispatch;
    uint8_t commands[19];
    uint32_t tag;
} TheronV1SceneGroundCommandsSource;
typedef struct {
    TheronV1SceneGroundHandler simple;
    TheronV1SceneGroundLookupBridge lookup;
    uint16_t saved_pointer;
    uint8_t cursor, phase, mode;
} TheronV1SceneGroundCommands;
typedef enum {
    THERON_COMMANDS_INVALID=-1,
    THERON_COMMANDS_NEXT,
    THERON_COMMANDS_SCAN,
    THERON_COMMANDS_DRAW,
    THERON_COMMANDS_CONTINUE,
    THERON_COMMANDS_RTS,
    THERON_COMMANDS_EXTERNAL,
    THERON_COMMANDS_DONE
} TheronV1SceneGroundCommandsAction;
bool theron_v1_scene_ground_commands_read(const uint8_t *,size_t,const char *,
    TheronV1SceneGroundCommandsSource *);
/* Enter the $B02D/$B0B0 call after the ground owner yields HANDLERS.
 * RAM aliases bus MPR1. This saves the old $01/$02 and sets up the
 * source inline command pointer. The caller owns the CPU stack. */
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_begin(
    const TheronV1SceneGroundCommandsSource *,const TheronV1BitmapBlockBus *,
    uint8_t *ram,size_t size,TheronV1SceneGroundCommands *,uint16_t *pc);
/* Use the ground owner's HANDLERS result to enter the parser. */
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_after_owner(
    const TheronV1SceneGroundCommandsSource *,const TheronV1SceneGroundOwnerCall *,
    const TheronV1BitmapBlockBus *,uint8_t *ram,size_t size,
    TheronV1SceneGroundCommands *,uint16_t *pc);
/* Execute one parser candidate or one pending lookup step. live_x is the
 * actual X at the parser boundary. The parser reads live $47/$48 for each
 * triple. DRAW exposes the active renderer, RTS exposes the handler's
 * RTS instruction, EXTERNAL supplies a source PC for caller execution. */
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_step(
    const TheronV1SceneGroundCommandsSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t *ram,size_t size,TheronV1SceneGroundBankView,
    void *context,uint8_t mpr5,bool decimal_mode,uint8_t live_x,
    TheronV1SceneGroundCommands *,uint16_t *pc);
/* Supply the actual source return PC after the renderer finishes. */
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_draw_return(
    const TheronV1SceneGroundCommandsSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t mpr5,bool decimal_mode,uint16_t returned_pc,
    TheronV1SceneGroundCommands *,uint16_t *pc);
/* At $B111/$B194 supply live Y after the draw. */
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_continue(
    const TheronV1SceneGroundCommandsSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t *ram,size_t size,uint8_t mpr5,bool decimal_mode,
    uint8_t y,TheronV1SceneGroundCommands *,uint16_t *pc);
/* Call after executing the handler RTS (or an external handler returning
 * to the parser). The parser restores its saved Y. */
bool theron_v1_scene_ground_commands_rts(const TheronV1SceneGroundCommandsSource *,
    uint16_t returned_pc,TheronV1SceneGroundCommands *);
/* Execute one tile of the pending DRAW, including its supported row
 * callback. A finished renderer is handed back to the ground command
 * owner. DRAW may be returned again for another tile or another draw.
 * The caller supplies live MPR6 and owns timing and IRQs. Failures after
 * execution starts can leave partial bus/device effects. */
TheronV1SceneGroundCommandsAction theron_v1_scene_ground_commands_draw_step(
    const TheronV1SceneGroundCommandsSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,Theron_V1_VdcDevice *,uint8_t mpr6,bool decimal_mode,
    TheronV1SceneGroundCommands *,uint16_t *pc);
#endif
