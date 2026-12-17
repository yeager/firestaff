#ifndef THERON_V1_SCENE_POST_COMMANDS_H
#define THERON_V1_SCENE_POST_COMMANDS_H
#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_scene_clip_pipeline.h"
#include "theron_v1_scene_descriptor.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    TheronV1SceneClipPipelineSource clip;
    TheronV1SceneDescriptorSource descriptor;
    uint32_t tag;
    bool jp;
} TheronV1ScenePostCommandsSource;
typedef struct { unsigned phase; uint16_t display_saved_pointer; } TheronV1ScenePostCommands;
typedef struct {
    uint16_t pc, return_pc, inline_address;
    uint8_t a,x,y;
    /* N/Z/C bits from $B075, valid for DISPLAY and NEXT. */
    uint8_t nzcc;
} TheronV1ScenePostCommandsCall;
typedef enum {
    THERON_POST_COMMANDS_INVALID=-1,
    THERON_POST_COMMANDS_LOOKUP,
    THERON_POST_COMMANDS_DISPLAY,
    THERON_POST_COMMANDS_NEXT
} TheronV1ScenePostCommandsAction;
bool theron_v1_scene_post_commands_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePostCommandsSource *);
/* Enter the DONE PC of ground_commands_step with live X/Y and bus.
 * RAM aliases MPR1, binary mode and MPR5=$70. The bounded $FFFE lookup
 * path is projected. Otherwise LOOKUP returns the actual $A61D call site
 * for caller execution. DISPLAY identifies $C188; NEXT identifies the RTS at $B103
 * (JP) / $B186 (US). The caller owns CPU stack, timing and subsequent code.
 * The final call reports A/X/Y and N/Z/C from $B075. DISPLAY has inline
 * data consumed by $C188, so return_pc is zero. */
TheronV1ScenePostCommandsAction theron_v1_scene_post_commands_begin(
    const TheronV1ScenePostCommandsSource *,const TheronV1BitmapBlockBus *,
    uint8_t *ram,size_t size,uint16_t done_pc,uint8_t mpr5,bool decimal,
    uint8_t x,uint8_t y,TheronV1ScenePostCommands *,TheronV1ScenePostCommandsCall *);
/* Resume after the caller executes $A61D and its inline bytes. Supply
 * the actual returned PC and live X/Y. */
TheronV1ScenePostCommandsAction theron_v1_scene_post_commands_resume(
    const TheronV1ScenePostCommandsSource *,const TheronV1BitmapBlockBus *,
    uint8_t *ram,size_t size,uint8_t mpr5,bool decimal,
    uint16_t returned_pc,uint8_t x,uint8_t y,
    TheronV1ScenePostCommands *,TheronV1ScenePostCommandsCall *);
/* Enter the DISPLAY result at $C188. Projects its fixed descriptor setup
 * and $5981 frame, stopping before $C39E. The saved pointer belongs to the
 * source stack until $59A3 completes. Caller owns clipping, direct VDC
 * writes, CPU stack and timing from this boundary onward. */
bool theron_v1_scene_post_commands_display_begin(
    const TheronV1ScenePostCommandsSource *,const TheronV1BitmapBlockBus *,
    uint8_t *ram,size_t size,const TheronV1ScenePostCommandsCall *,
    TheronV1ScenePostCommands *,TheronV1ScenePostCommandsCall *next);
typedef enum {
    THERON_POST_CLIP_INVALID=-1,
    THERON_POST_CLIP_DRAW,
    THERON_POST_CLIP_RETURN
} TheronV1ScenePostClipAction;
/* Continue the $C188 DISPLAY path at $C39E. X/Y are the live $5981
 * result. This runs $C39E's transfer, $C200 and clipping in source order.
 * DRAW stops before the distinct $C19C direct VDC renderer. RETURN
 * executes the $C1D6 cleanup and $59A3 pointer return. The caller owns
 * direct drawing, CPU stack, timing and register flags. MPR5=$70,
 * MPR6=$69 and binary mode are required at entry. Mapping callbacks
 * must immediately affect the live bus. On failure after execution starts,
 * discard the partial state. */
TheronV1ScenePostClipAction theron_v1_scene_post_commands_display_clip(
    const TheronV1ScenePostCommandsSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t *ram,size_t size,uint8_t mpr5,uint8_t mpr6,
    bool decimal,const TheronV1ScenePostCommandsCall *entry,
    TheronV1ScenePostCommands *,TheronV1ScenePostCommandsCall *next);
#endif
