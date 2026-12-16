#ifndef THERON_V1_SCENE_DIRECTION_DISPATCH_H
#define THERON_V1_SCENE_DIRECTION_DISPATCH_H

#include "theron_v1_scene_direction_coordinates.h"

typedef struct {
    TheronV1SceneCoordinateSource coordinates;
    bool ready;
} TheronV1SceneDirectionDispatchSource;

/* Authenticate the regional $D54C..$D587 control and sprite-shadow
 * stores in addition to the preceding coordinate reader. */
bool theron_v1_scene_direction_dispatch_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneDirectionDispatchSource *out);

typedef struct {
    uint8_t zp_cd, sprite_y_2e3a, sprite_flags_2eba, last_2911, sprite_x_2e7a;
} TheronV1SceneDirectionSprite;

typedef struct {
    uint8_t c9, ca, x, y, a; /* CPU return or stop state */
} TheronV1SceneDirectionDispatch;

typedef enum {
    THERON_DIRECTION_DISPATCH_INVALID=-1,
    THERON_DIRECTION_DISPATCH_RETURN,
    THERON_DIRECTION_DISPATCH_SPRITE_WRITTEN
} TheronV1SceneDirectionDispatchRoute;

/* Enter at JP $D54C / US $D55A after the coordinate reader returned
 * CONTINUE. x is the live $290E loaded into X at $D536 / $D544.
 * Follow the three-byte skips and $FF coordinate records. Return the final A/X/Y
 * and C9/CA. The sprite shadows change only on the $D57E return path.
 * No collision decision or party movement is performed. The caller owns
 * the live pointer window and subsequent search/validation continuation.
 * Unsupported inputs and nonterminating loops leave outputs unchanged. */
TheronV1SceneDirectionDispatchRoute theron_v1_scene_direction_dispatch(
    const TheronV1SceneDirectionDispatchSource *source,
    const uint8_t *window, size_t size,
    const TheronV1SceneCoordinateResult *coordinates, uint8_t x,
    TheronV1SceneDirectionSprite *sprite, TheronV1SceneDirectionDispatch *out);
#endif
