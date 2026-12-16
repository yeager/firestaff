#ifndef THERON_V1_SCENE_DRAW_GATES_H
#define THERON_V1_SCENE_DRAW_GATES_H

#include "theron_v1_scene_camera.h"
#include "theron_v1_world.h"

enum { THERON_SCENE_DRAW_GATE_COUNT=14, THERON_SCENE_DRAW_GATE_RAM_SIZE=0x19 };

typedef struct {
    TheronV1SceneCameraSource camera;
    uint8_t commands[THERON_SCENE_DRAW_GATE_COUNT][6];
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneDrawGateSource;

typedef struct {
    unsigned index;
    uint16_t predicate, draw_entry;
    uint8_t predicate_value, forward, right, tile;
    TheronV1SceneCameraTarget target;
} TheronV1SceneDrawGate;

typedef enum {
    THERON_SCENE_DRAW_GATE_INVALID=-1,
    THERON_SCENE_DRAW_GATE_END=0,
    THERON_SCENE_DRAW_GATE_READY=1
} TheronV1SceneDrawGateResult;

bool theron_v1_scene_draw_gates_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDrawGateSource *out);

/* Execute only $A1A9..$A1BD, before the external $43AB/$43AE
 * call. buffer is live $287F..$2896. */
bool theron_v1_scene_draw_gate_clear(const TheronV1SceneDrawGateSource *source,
    uint8_t *buffer,size_t size);

/* Scan $A1DF..$A254 using the live $2702..$271A bytes. A ready
 * result identifies the next nonzero $AFE8 predicate and its source
 * drawing entry. The caller resumes at index+1 after the draw returns.
 * The world must have the authenticated source receipt. This does not
 * execute $5527 or the drawing entry, or modify RAM. */
TheronV1SceneDrawGateResult theron_v1_scene_draw_gate_next(
    const TheronV1SceneDrawGateSource *source,unsigned cursor,
    const uint8_t *ram_2702,size_t ram_size,const Theron_V1_World *world,
    TheronV1SceneDrawGate *out);

#endif
