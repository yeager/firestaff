#ifndef THERON_V1_SCENE_DIRECTION_DISPLAY_H
#define THERON_V1_SCENE_DIRECTION_DISPLAY_H
#include "theron_v1_scene_direction_queue.h"

typedef struct { bool ready,jp; } TheronV1SceneDirectionDisplaySource;
bool theron_v1_scene_direction_display_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionDisplaySource *);

typedef enum {
    THERON_DIRECTION_DISPLAY_INVALID=-1,
    THERON_DIRECTION_DISPLAY_DONE,
    THERON_DIRECTION_DISPLAY_CALL_D2F9
} TheronV1SceneDirectionDisplayRoute;

/* Keep this token with the suspended mode-zero IRQ. A D2F9 call is
 * caller-owned; apply its live writes before resuming. */
typedef struct {
    TheronV1SceneLiveIrq *irq;
    TheronV1SceneDirectionZeroContinuation *parent;
    unsigned stage;
} TheronV1SceneDirectionDisplayContinuation;

/* Enter $D5C1 only after the mode-zero queue has returned CALL_D5C1.
 * Pad input and sprite 0 shadows are shared with the IRQ. Other zero-state
 * fields remain caller-owned. DONE permits zero_finish; CALL_D2F9 requires
 * the caller to execute that external subroutine first. */
TheronV1SceneDirectionDisplayRoute theron_v1_scene_direction_display_begin(
    const TheronV1SceneDirectionDisplaySource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionZeroState *,TheronV1SceneDirectionZeroContinuation *,
    TheronV1SceneDirectionDisplayContinuation *);

/* Resume after the indicated D2F9 return. The caller must first publish
 * its changes to the live IRQ objects and zero-state shadows, including
 * $290D. A second D2F9 call is possible. */
TheronV1SceneDirectionDisplayRoute theron_v1_scene_direction_display_resume(
    const TheronV1SceneDirectionDisplaySource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionZeroState *,TheronV1SceneDirectionZeroContinuation *,
    TheronV1SceneDirectionDisplayContinuation *);
/* $D2F9 saves the old mode and calls $D312. The caller owns that
 * subroutine, including any nested calls and changes to MPR3. */
typedef struct {
    TheronV1SceneDirectionDisplayContinuation *display;
    uint8_t prior_mode;
} TheronV1SceneDirectionRefresh;
bool theron_v1_scene_direction_refresh_begin(
    const TheronV1SceneDirectionDisplaySource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionDisplayContinuation *,TheronV1SceneDirectionRefresh *);
/* After $D312, compare the two live page-3 table entries. The caller
 * supplies the currently mapped 8-KiB page and the separate $2923 shadow.
 * A difference increments $2922/$2923 with byte wrapping. Resume the
 * display continuation after this succeeds. */
bool theron_v1_scene_direction_refresh_finish(
    const TheronV1SceneDirectionDisplaySource *,TheronV1SceneLiveIrq *,
    TheronV1SceneDirectionDisplayContinuation *,TheronV1SceneDirectionRefresh *,
    const uint8_t *page3,size_t page_size,uint8_t *count_2923);
#endif
