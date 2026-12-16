#ifndef THERON_V1_SCENE_TAIL_H
#define THERON_V1_SCENE_TAIL_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    THERON_SCENE_TAIL_DBCF,
    THERON_SCENE_TAIL_DADE,
    THERON_SCENE_TAIL_5D97,
    THERON_SCENE_TAIL_43BF,
    THERON_SCENE_TAIL_CLEAR_RECT,
    THERON_SCENE_TAIL_D961,
    THERON_SCENE_TAIL_DB31,
    THERON_SCENE_TAIL_DRAW_45DD
} TheronV1SceneTailAction;

typedef struct {
    uint8_t port_flags; /* $09 */
    uint8_t surface_index; /* $07, written only on CLEAR_RECT */
    uint8_t draw_argument_y; /* Y for the $DB02 bank call */
    TheronV1SceneTailAction action;
} TheronV1SceneTail;

/* Model $DA5B..$DA85 through the call to $5D97. stage is X at
 * $DA5B, flags is $B9, bounds contains $2977,X | $297B,X, and
 * comparison is $2DF3. port_flags is the previous value of $09.
 * A zero bound transfers to $DBCF. A clear flag bit 0 transfers to
 * $DADE. The remaining path writes $09 and calls $5D97. */
bool theron_v1_scene_tail_begin(TheronV1SceneTail *tail, uint8_t stage,
    uint8_t flags, uint16_t bounds, uint8_t comparison, uint8_t port_flags);

/* Resume after $5D97 using its actual $BA, $09 and $BB values. The
 * nonzero selector calls $43BF. The zero selector prepares the clear
 * rectangle and transfers to its caller at $DAB6. No VDC writes occur. */
bool theron_v1_scene_tail_after_5d97(TheronV1SceneTail *tail,
    uint8_t selector, uint8_t port_flags, uint8_t stage);
/* Continue at $DADE with the current $B9. The caller has completed
 * any intervening clear-rectangle or $43BF path calls. Bit 1 calls $D961.
 * Otherwise execution transfers to $DB31. */
bool theron_v1_scene_tail_begin_dade(TheronV1SceneTail *tail, uint8_t flags);
/* Resume using $BA and the bytes at $29B3,X | $29BB,X and $2963,X
 * after $D961. A nonzero selector prepares Y for the $45DD call at $DB02.
 * The caller owns that call and subsequent rendering. */
bool theron_v1_scene_tail_after_d961(TheronV1SceneTail *tail,
    uint8_t selector, uint8_t flags_or, uint8_t state_byte);
#endif
