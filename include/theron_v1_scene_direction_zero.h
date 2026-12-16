#ifndef THERON_V1_SCENE_DIRECTION_ZERO_H
#define THERON_V1_SCENE_DIRECTION_ZERO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Retained regional $D616/$D626/$D666 tables (US $D624/$D634/$D674).
 * The latter two windows overlap. No live RAM is retained here. */
typedef struct {
    bool ready,jp;
    uint8_t rows[16], table[320];
} TheronV1SceneDirectionZeroSource;

bool theron_v1_scene_direction_zero_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionZeroSource *);

/* Source RAM at $D280, after $44E7 has returned with $290D zero.
 * Coordinates are the original byte shadows. The $291E/$291F bytes are
 * retained independently because the source uses them as ADC operands. */
typedef struct {
    uint8_t input_28b8,last_2911,last_dirs_2912;
    uint8_t phase_2920,step_2921,partial_2927;
    uint8_t tmp_291e,tmp_291f,x_2e7a,x_hi_2e7b,y_2e3a,flags_2eba;
} TheronV1SceneDirectionZeroState;

typedef enum {
    THERON_DIRECTION_ZERO_INVALID=-1,
    THERON_DIRECTION_ZERO_RETURN,
    THERON_DIRECTION_ZERO_CALL_D5C1
} TheronV1SceneDirectionZeroRoute;

/* Execute the mode-zero path through the call to $D5C1, or its
 * negative-table-entry return. The caller owns $D5C1 and the subsequent
 * $D2EA increment of $2927. Decimal mode is excluded. No world movement
 * or display state is inferred. Invalid inputs leave state unchanged. */
TheronV1SceneDirectionZeroRoute theron_v1_scene_direction_zero_begin(
    const TheronV1SceneDirectionZeroSource *,TheronV1SceneDirectionZeroState *,
    bool decimal_mode);
#endif
