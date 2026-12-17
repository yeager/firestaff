#ifndef THERON_V1_SCENE_COLD_SHADOWS_SOURCE_JP_H
#define THERON_V1_SCENE_COLD_SHADOWS_SOURCE_JP_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Immutable JP instruction evidence retained from authenticated Track 02. */
typedef struct { uint32_t tag; } TheronV1SceneColdShadowsSource;
bool theron_v1_scene_cold_shadows_read_jp(const uint8_t *,size_t,
    const char *,TheronV1SceneColdShadowsSource *);
#endif
