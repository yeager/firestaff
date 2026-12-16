#ifndef THERON_V1_SCENE_A000_H
#define THERON_V1_SCENE_A000_H

#include "theron_v1_scene_camera.h"

typedef struct {
    TheronV1SceneCameraSource camera;
    uint8_t calls[8][5];
    uint32_t tag;
} TheronV1SceneA000Source;

/* Authenticate the source camera transform and the first eight $A097
 * call sites, including their inline arguments. */
bool theron_v1_scene_a000_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA000Source *out);

/* Read the live map byte addressed by $50F1. False means the caller
 * cannot establish the mapped byte at these coordinates. */
typedef bool (*TheronV1SceneTileRead)(void *context, uint8_t x, uint8_t y,
                                     uint8_t *tile);

typedef struct {
    TheronV1SceneCameraTarget target;
    uint8_t tile, returned_x;
} TheronV1SceneA000Result;

/* Project the returned X for one of the first eight $A097 calls. The
 * caller owns live $40/$41/$3F, $2D/$2E and the mapped tile reader.
 * Out-of-bounds coordinates return zero without reading a tile.
 * This projects the return value, not the bank or scratch writes of
 * $50F1. Failure leaves out unchanged. */
bool theron_v1_scene_a000_project(const TheronV1SceneA000Source *source,
    unsigned call_index, uint8_t party_x, uint8_t party_y, uint8_t facing,
    uint8_t width, uint8_t height, TheronV1SceneTileRead read_tile,
    void *context, TheronV1SceneA000Result *out);

#endif
