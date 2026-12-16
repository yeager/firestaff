#ifndef THERON_V1_SCENE_A097_H
#define THERON_V1_SCENE_A097_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
    uint8_t fill_pair[2], first_args[2], second_args[2];
} TheronV1SceneA097Source;

/* Authenticate Track 02 and retain the source bytes used by the prelude. */
bool theron_v1_scene_a097_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneA097Source *out);

typedef struct {
    /* Live $2702..$27BE, inclusive. */
    uint8_t *ram_2702;
    size_t ram_size;
    uint8_t zp3f, zp40, zp41, zp28, mpr5;
} TheronV1SceneA097Ram;

typedef enum {
    THERON_A097_INVALID = -1, THERON_A097_IDLE = 0,
    THERON_A097_CALL_FIRST_A000, THERON_A097_CALL_SECOND_A000
} TheronV1SceneA097Route;

typedef struct {
    TheronV1SceneA097Route route;
} TheronV1SceneA097;

/* At $A097, project the prelude through the first $A000 call boundary.
 * Source $00 is bank_base. The caller owns IRQ delivery between source
 * boundaries and the external call. Binary arithmetic only. */
TheronV1SceneA097Route theron_v1_scene_a097_begin(TheronV1SceneA097 *state,
    const TheronV1SceneA097Source *source, TheronV1SceneA097Ram *ram,
    uint8_t bank_base, bool decimal_mode);

/* After the first $A000 returns, STX $2702 and yield the second call.
 * The caller supplies the returned X and retains ownership of later work. */
TheronV1SceneA097Route theron_v1_scene_a097_after_first(
    TheronV1SceneA097 *state, TheronV1SceneA097Ram *ram, uint8_t returned_x);

#endif
