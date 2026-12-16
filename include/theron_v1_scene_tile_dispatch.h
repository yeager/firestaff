#ifndef THERON_V1_SCENE_TILE_DISPATCH_H
#define THERON_V1_SCENE_TILE_DISPATCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_SCENE_TILE_DISPATCH_ENTRIES 0x59u

typedef struct {
    uint16_t pointers[THERON_SCENE_TILE_DISPATCH_ENTRIES];
} TheronV1SceneTileDispatchSource;

typedef struct {
    uint16_t source_pointer;
    uint8_t bank;
    uint16_t address;
} TheronV1SceneTileDispatchTarget;

/* Read the two indexed pointer columns used by $68:5C8C after selecting
 * bank $0B relative to the source base bank. The caller verifies the media. */
bool theron_v1_scene_tile_dispatch_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneTileDispatchSource *out);

/* Resolve the ordinary indexed path. Selector $40 takes a separate branch
 * before the table lookup and is deliberately not admitted here. */
bool theron_v1_scene_tile_dispatch_target(
    const TheronV1SceneTileDispatchSource *source, uint8_t selector,
    TheronV1SceneTileDispatchTarget *out);

#endif
