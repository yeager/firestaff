#ifndef THERON_V1_SCENE_GROUND_LOOKUP_H
#define THERON_V1_SCENE_GROUND_LOOKUP_H

#include "theron_v1_world.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1SceneGroundLookupSource;
typedef struct {
    uint16_t handle, ordinal;
} TheronV1SceneGroundLookup;

bool theron_v1_scene_ground_lookup_read_jp(const uint8_t *, size_t,
    const char *, TheronV1SceneGroundLookupSource *);
/* $5034/$503B/$504B: resolve X/Y to $36/$37. The caller binds the world
 * and live inputs to the authenticated JP image and active level. live_column
 * contains the current tile bytes for X, column_prefix is the word at
 * $34+2*X, and live_refs is the current word table at $705D. The source
 * counts bit $10 in rows preceding Y. An unflagged or out-of-map square
 * returns $FFFE with ordinal $FFFF. No chain traversal or object dispatch
 * occurs. Invalid/unbound input leaves output unchanged. */
bool theron_v1_scene_ground_lookup_jp(const TheronV1SceneGroundLookupSource *,
    const Theron_V1_World *, int dungeon, int level, uint8_t x, uint8_t y,
    const uint8_t *live_column, size_t column_size, uint16_t column_prefix,
    const uint16_t *live_refs, size_t count, TheronV1SceneGroundLookup *out);
#endif
