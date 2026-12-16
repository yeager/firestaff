#ifndef THERON_V1_SCENE_WAIT_SOURCE_H
#define THERON_V1_SCENE_WAIT_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    THERON_WAIT_IDLE, THERON_WAIT_SAMPLE, THERON_WAIT_COMPARE,
    THERON_WAIT_RESTORE, THERON_WAIT_BETWEEN, THERON_WAIT_DONE
} TheronV1SceneWaitStage;

/* CPU boundary shadows. p is the caller's processor status. IRQ delivery
 * and timer updates remain owned by the caller. Initialize to zero. */
typedef struct {
    TheronV1SceneWaitStage stage;
    uint8_t p, saved_p, x, sample;
    bool counted;
} TheronV1SceneWait;

/* $4526 (US $452C) saves P and enables IRQs. The counted entry $4532
 * (US $4538) first tests the incoming Z flag, independently of X.
 * A clear Z with X=0 performs 256 waits. Starts only when idle or done. */
bool theron_v1_scene_wait_begin(TheronV1SceneWait *wait, uint8_t p);
bool theron_v1_scene_wait_counted_begin(TheronV1SceneWait *wait,
    uint8_t p, uint8_t x);

/* Call at the LDA $28B7 boundary. A subsequent IRQ may change the timer
 * before the CMP boundary. Repeated equal comparisons retain the sample. */
bool theron_v1_scene_wait_sample(TheronV1SceneWait *wait, uint8_t timer);
bool theron_v1_scene_wait_compare(TheronV1SceneWait *wait, uint8_t timer);

/* At PLP/RTS, restore P. The counted caller then executes DEX and either
 * returns or reaches the next $4532 iteration. BETWEEN keeps IRQs under
 * the restored P until next is called. */
bool theron_v1_scene_wait_restore(TheronV1SceneWait *wait);
bool theron_v1_scene_wait_next(TheronV1SceneWait *wait);

/* The main loop at $4050 waits once, clears $28B7 and tests $44.
 * External calls remain caller-owned. After $411F/$4210, $44 becomes
 * $FF. After $47D3 the live $44 may loop back to initialization. */
typedef enum {
    THERON_MAIN_INVALID = -1, THERON_MAIN_IDLE = 0,
    THERON_MAIN_INIT_411F_4210, THERON_MAIN_STEP_47D3,
    THERON_MAIN_DISPLAY_4222, THERON_MAIN_CONTINUE_4DBD
} TheronV1SceneMainRoute;

typedef struct {
    TheronV1SceneMainRoute route;
} TheronV1SceneMainWait;

/* Consume a completed single wait. Clear the live timer at $4053.
 * A zero-initialized main continuation is required. */
TheronV1SceneMainRoute theron_v1_scene_main_after_wait(TheronV1SceneMainWait *main,
    TheronV1SceneWait *wait, uint8_t *timer, uint8_t zp44);
/* After the caller executes $411F and $4210, store $FF to live $44. */
TheronV1SceneMainRoute theron_v1_scene_main_after_init(TheronV1SceneMainWait *main,
    uint8_t *zp44);
/* After the caller executes $47D3, sample the live $44, $DB and $2DFA. */
TheronV1SceneMainRoute theron_v1_scene_main_after_step(TheronV1SceneMainWait *main,
    uint8_t zp44, uint8_t zpdb, uint8_t byte_2dfa);
/* After the optional $4222 call, continue at $4077 (JSR $4DBD). */
TheronV1SceneMainRoute theron_v1_scene_main_after_display(TheronV1SceneMainWait *main);

#endif
