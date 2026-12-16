#ifndef THERON_V1_SCENE_MAIN_DISPLAY_H
#define THERON_V1_SCENE_MAIN_DISPLAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
} TheronV1SceneMainDisplaySource;

bool theron_v1_scene_main_display_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneMainDisplaySource *out);

typedef struct {
    uint8_t mpr5, zp05, zp06, pending_27a0, redraw_2926, palette_2dfe;
    bool irq_enabled;
} TheronV1SceneMainDisplayRam;

typedef enum {
    THERON_MAIN_DISPLAY_INVALID = -1,
    THERON_MAIN_DISPLAY_DONE = 0,
    THERON_MAIN_DISPLAY_CALL_A097,
    THERON_MAIN_DISPLAY_MERGE,
    THERON_MAIN_DISPLAY_CALL_4398
} TheronV1SceneMainDisplayRoute;

typedef struct {
    TheronV1SceneMainDisplayRoute route;
} TheronV1SceneMainDisplay;

/* JP $4222 / US $4225. $44FB/$4501 maps MPR5 to base+8
 * preserving A and P. The next call is $A097 with A=$08. */
TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_begin(
    TheronV1SceneMainDisplay *state, const TheronV1SceneMainDisplaySource *source,
    TheronV1SceneMainDisplayRam *ram, uint8_t bank_base);

/* After the caller executes $A097, $43C5/$43C8 performs SEI,
 * INC $05, INC $06, CLI. Resume before the redraw-byte merge. */
TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_after_a097(
    TheronV1SceneMainDisplay *state, TheronV1SceneMainDisplayRam *ram);

/* Sample live RAM after IRQs may have run. OR $27A0 into $2926,
 * clear $27A0 and test $2DFE (US $2DFF). */
TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_merge(
    TheronV1SceneMainDisplay *state, TheronV1SceneMainDisplayRam *ram);

/* After the caller executes $4398/$439B, clear the live pending byte. */
TheronV1SceneMainDisplayRoute theron_v1_scene_main_display_after_4398(
    TheronV1SceneMainDisplay *state, TheronV1SceneMainDisplayRam *ram);

#endif
