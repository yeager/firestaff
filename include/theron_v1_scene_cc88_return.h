#ifndef THERON_V1_SCENE_CC88_RETURN_H
#define THERON_V1_SCENE_CC88_RETURN_H
#include "theron_v1_scene_cc80_return.h"

typedef struct {
    TheronV1SceneCc80Source cc80;
    uint8_t table[16];
    bool ready;
} TheronV1SceneCc88Source;

/* Caller-owned live queue and bank mapping shadows. */
typedef struct {
    uint8_t x_28fc[4],y_2900[4],value_2904[4];
    uint8_t read_2908,write_2909,base_00,mpr3;
} TheronV1SceneCc88Queue;

bool theron_v1_scene_cc88_read(const uint8_t *,size_t,const char *,
    TheronV1SceneCc88Source *);
typedef enum {
    THERON_CC88_INVALID=-1,
    THERON_CC88_CONTINUE_CC9E,
    THERON_CC88_IRQ_DONE
} TheronV1SceneCc88Route;

/* At the unequal-index $CC88 continuation. Nonzero $CD uses the
 * source table and returns through the IRQ. Zero $CD yields $CC9E
 * with the IRQ and queue unchanged. Only the authenticated $00=$68
 * mapping and write slots 0..3 are supported. Invalid inputs are atomic. */
TheronV1SceneCc88Route theron_v1_scene_cc88_return(
    const TheronV1SceneCc88Source *,TheronV1SceneLiveIrq *,
    TheronV1ScenePendingInput *,TheronV1SceneCc88Queue *);
#endif
