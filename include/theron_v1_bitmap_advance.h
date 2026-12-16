#ifndef THERON_V1_BITMAP_ADVANCE_H
#define THERON_V1_BITMAP_ADVANCE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t source_base; /* $A0/$A1 */
    uint16_t destination; /* $21/$22 */
    uint8_t cursor;       /* $20 */
    uint8_t step;         /* $96, signed byte */
    uint8_t call_flag;    /* $92 */
} TheronV1BitmapAdvance;

typedef enum {
    THERON_BITMAP_ADVANCE_DONE,
    THERON_BITMAP_ADVANCE_CALL_CA98
} TheronV1BitmapAdvanceAction;

/* Model $C71A through $C745 with decimal mode clear. If $92 is nonzero,
 * the caller must execute $CA98 before resuming with its actual state.
 * Invalid arguments leave state and action unchanged. */
bool theron_v1_bitmap_advance_begin(TheronV1BitmapAdvance *state,
    bool decimal_mode, TheronV1BitmapAdvanceAction *action);

/* Resume only after the caller has completed the $CA98 call. */
bool theron_v1_bitmap_advance_after_ca98(TheronV1BitmapAdvance *state,
    bool decimal_mode);

#endif
