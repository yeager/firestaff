#ifndef THERON_V1_SCENE_BITMAP_LOOP_H
#define THERON_V1_SCENE_BITMAP_LOOP_H
#include "theron_v1_scene_row_callback.h"
typedef struct {
    TheronV1SceneBitmapSource bitmap;
    TheronV1SceneRowCallbackSource row;
    uint32_t tag;
} TheronV1SceneBitmapLoopSource;
typedef struct { TheronV1SceneBitmapState bitmap; } TheronV1SceneBitmapLoop;
typedef enum {
    THERON_BITMAP_LOOP_INVALID=-1,
    THERON_BITMAP_LOOP_TILE,
    THERON_BITMAP_LOOP_DONE
} TheronV1SceneBitmapLoopAction;
typedef struct {
    bool row_called;
    uint8_t caller_a,caller_y;
    TheronV1SceneRowCallbackResult callback;
} TheronV1SceneBitmapLoopResult;
bool theron_v1_scene_bitmap_loop_read(const uint8_t *,size_t,const char *,
    TheronV1SceneBitmapLoopSource *);
/* Enter $C515 through $C522. The source $C4AB setup runs once. */
bool theron_v1_scene_bitmap_loop_begin(const TheronV1SceneBitmapLoopSource *,
    const TheronV1BitmapBlockBus *,uint8_t mpr6,bool decimal,
    TheronV1SceneBitmapLoop *);
/* Execute one $C618 tile, and when the column count expires, the supported
 * $C529 trampoline/callback and $C52E row continuation. The source MPR6
 * must be $69. The bus and VDC obey the underlying bitmap/callback contracts.
 * The caller owns IRQ timing and CPU state. A failed downstream operation
 * may have partial effects. The loop ends at $C546. */
TheronV1SceneBitmapLoopAction theron_v1_scene_bitmap_loop_step(
    const TheronV1SceneBitmapLoopSource *,const TheronV1BitmapBlockBus *,
    Theron_V1_VdcDevice *,TheronV1SceneBitmapMapMpr,uint8_t mpr6,bool decimal,
    TheronV1SceneBitmapLoop *,TheronV1SceneBitmapLoopResult *);
#endif
