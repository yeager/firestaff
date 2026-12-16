#ifndef THERON_V1_SCENE_OBJECT_CALL_H
#define THERON_V1_SCENE_OBJECT_CALL_H

#include "theron_v1_scene_tile_setup.h"

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneObjectCallSource;

typedef struct {
    uint16_t next_pc, call_pc, inline_pc;
    uint8_t inline_bytes[7], inline_size;
} TheronV1SceneObjectCall;

bool theron_v1_scene_object_call_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectCallSource *out);

/* Execute the first part of the three source-selected object drawing
 * entries at gate indices 5, 6 and 7. work_ram is the live $2000..$3FFF
 * page, with $47 reflecting the completed $5527 scan. MPR5 must map bank $70.
 * The first two entries copy their source coordinates to $271D/$271E.
 * The result identifies either the $C1DF call and its inline bytes or the
 * branch past the call when $47 is nonzero. The caller owns the call stack,
 * $C1DF execution and subsequent drawing. Failure changes nothing. */
bool theron_v1_scene_object_call_begin(
    const TheronV1SceneObjectCallSource *source,
    const TheronV1SceneTileSetup *setup, const Theron_V1_World *world,
    uint8_t mpr5, uint8_t *work_ram, size_t ram_size,
    TheronV1SceneObjectCall *out);

#endif
