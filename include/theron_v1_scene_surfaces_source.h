#ifndef THERON_V1_SCENE_SURFACES_SOURCE_H
#define THERON_V1_SCENE_SURFACES_SOURCE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_V1_SCENE_SURFACE_ENTRIES 11u

typedef struct {
    uint8_t entries[THERON_V1_SCENE_SURFACE_ENTRIES][8];
} TheronV1SceneSurfaces;

/* Read the bank $68 surface table used by the source rectangle helper.
 * The caller supplies verified original raw Track 02 bytes and their MD5.
 * Only JP and US BIN layouts are supported. Output is unchanged on failure.
 * Entries 3..10 cover the host planner's bounded stage range 0..7. */
bool theron_v1_scene_read_surfaces(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1SceneSurfaces *out);

#endif
