#ifndef THERON_V1_SCENE_CC9E_RETURN_H
#define THERON_V1_SCENE_CC9E_RETURN_H
#include "theron_v1_scene_cc88_return.h"

/* Registers at $CCBE before PHX. The source has pushed saved_y once.
 * The caller owns the stack and the following $5A74 call. */
typedef struct {
    uint8_t a,x,y,saved_y;
    bool negative,zero,carry;
} TheronV1SceneCcbeEntry;

typedef struct {
    TheronV1SceneCc88Source cc88;
    bool ready;
} TheronV1SceneCc9eSource;

bool theron_v1_scene_cc9e_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCc9eSource *);
typedef enum {
    THERON_CC9E_INVALID=-1,
    THERON_CC9E_CONTINUE_CCBE,
    THERON_CC9E_IRQ_DONE
} TheronV1SceneCc9eRoute;

/* Continue $CC88 with $CD zero. value_2911 is the live source byte.
 * For $CCBE, no queue or IRQ changes are committed and entry describes
 * the caller-owned CPU continuation. Invalid inputs leave state unchanged. */
TheronV1SceneCc9eRoute theron_v1_scene_cc9e_return(
    const TheronV1SceneCc9eSource *,TheronV1SceneLiveIrq *,
    TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *,uint8_t value_2911,
    TheronV1SceneCcbeEntry *);
#endif
