#ifndef THERON_V1_SCENE_ROW_PREFIX_H
#define THERON_V1_SCENE_ROW_PREFIX_H
#include "theron_v1_scene_descriptor.h"

typedef struct { uint32_t tag; bool jp; } TheronV1SceneRowPrefixSource;
typedef struct {
    uint16_t saved_pointer;
    uint8_t saved_y;
    bool shared;
} TheronV1SceneRowPrefix;
typedef struct {
    uint16_t pc,return_pc,source;
    uint8_t a,x,y;
    bool staged;
} TheronV1SceneRowPrefixCall;
typedef enum {
    THERON_ROW_PREFIX_INVALID=-1,
    THERON_ROW_PREFIX_EMPTY,
    THERON_ROW_PREFIX_NEXT
} TheronV1SceneRowPrefixAction;
bool theron_v1_scene_row_prefix_read(const uint8_t *,size_t,const char *,
    TheronV1SceneRowPrefixSource *);
/* Enter $CC9B with live MPR6=$69 and binary arithmetic. This maps
 * MPR3/4, parses the first mask record and, when selected, stages its
 * eight bytes at $2082 via TII. It increments $9B, executes $C570's
 * cursor skip and restores the shared pointer before yielding $CD0A.
 * The result's staged flag and source describe the TII when taken.
 * EMPTY yields $CC90 (caller owns its $CBF9 A=1 path). Caller owns
 * CPU stack, timing and subsequent rendering. */
TheronV1SceneRowPrefixAction theron_v1_scene_row_prefix_begin(
    const TheronV1SceneRowPrefixSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t mpr6,bool decimal,TheronV1SceneRowPrefix *,
    TheronV1SceneRowPrefixCall *);
#endif
