#ifndef THERON_V1_SCENE_INITIAL_SPRITE_H
#define THERON_V1_SCENE_INITIAL_SPRITE_H

#include "theron_v1_rect_draw.h"
#include "theron_v1_vdc_device.h"

typedef struct {
    uint8_t mask[3][8];
    uint8_t plane3[3][8];
    bool ready;
} TheronV1SceneInitialSprite;

/* Retains the bounded source sprite drawn after the initial outline list.
 * JP/US BIN and ISO are authenticated before any output is published. */
bool theron_v1_scene_initial_sprite_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneInitialSprite *out);

/* Draw the three source-authored tiles on surface 8. The caller owns ordering
 * after the initial outline and before the next scene stage. */
bool theron_v1_scene_initial_sprite_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1RectSurface *surface, const TheronV1SceneInitialSprite *sprite);

#endif
