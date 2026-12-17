#ifndef THERON_V1_SCENE_OBJECT_DRAW_H
#define THERON_V1_SCENE_OBJECT_DRAW_H

#include "theron_v1_bitmap_blocks.h"
#include <stddef.h>

typedef struct {
    uint32_t tag;
    bool us;
} TheronV1SceneObjectDrawSource;

typedef struct {
    uint16_t saved_pointer;
    uint8_t saved_mpr5;
    bool pending, awaiting_draw;
} TheronV1SceneObjectDraw;

typedef enum {
    THERON_OBJECT_DRAW_INVALID = -1,
    THERON_OBJECT_DRAW_CALL_C39E,
    THERON_OBJECT_DRAW_CALL_C515,
    THERON_OBJECT_DRAW_RETURN
} TheronV1SceneObjectDrawRoute;

bool theron_v1_scene_object_draw_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectDrawSource *out);

/* Enter $C1DF with the raw JSR return address. Project $5981 through
 * its indirect jump to $C1E2. The caller owns the CPU stack and $C39E.
 * X and Y receive the first two inline bytes. */
TheronV1SceneObjectDrawRoute theron_v1_scene_object_draw_begin(
    const TheronV1SceneObjectDrawSource *source,
    const TheronV1BitmapBlockBus *bus, uint16_t caller_return,
    bool decimal_mode, TheronV1SceneObjectDraw *state, uint8_t *x, uint8_t *y);

/* Resume with the actual A returned by $C39E. A nonzero result copies
 * four bytes and yields the $C515 call. The caller owns that routine.
 * A zero result executes the common return path immediately. */
TheronV1SceneObjectDrawRoute theron_v1_scene_object_draw_after_clip(
    const TheronV1BitmapBlockBus *bus, TheronV1SceneObjectDraw *state,
    uint8_t a, uint8_t *mpr5, uint16_t *next_pc);

/* After the caller executes $C515, restore MPR5 and execute the common
 * $5917/$59A3 return path. The continuation is derived from live $272B. */
TheronV1SceneObjectDrawRoute theron_v1_scene_object_draw_after_draw(
    const TheronV1BitmapBlockBus *bus, TheronV1SceneObjectDraw *state,
    uint8_t *mpr5, uint16_t *next_pc);
#endif
