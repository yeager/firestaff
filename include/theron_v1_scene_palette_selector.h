#ifndef THERON_V1_SCENE_PALETTE_SELECTOR_H
#define THERON_V1_SCENE_PALETTE_SELECTOR_H

#include "theron_v1_scene_palette_owner.h"

typedef struct { uint32_t tag; uint8_t region; } TheronV1ScenePaletteSelectorSource;

bool theron_v1_scene_palette_selector_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePaletteSelectorSource *out);

typedef struct {
    uint8_t direction_29, extent_2d, extent_2e, mpr3;
} TheronV1SceneDirectionPrefix;

typedef enum {
    THERON_PALETTE_DIRECTION_INVALID = -1, THERON_PALETTE_DIRECTION_UNCHANGED = 0,
    THERON_PALETTE_DIRECTION_CONTINUE_4F83
} TheronV1ScenePaletteDirectionRoute;

/* At JP $4F6E / US $4F73. X is caller-owned. For a changed direction,
 * map base+$0C and read the live bank's regional extent tables. Continue
 * the remaining source routine separately. Directions 0..3 are supported. */
TheronV1ScenePaletteDirectionRoute theron_v1_scene_direction_prefix(
    const TheronV1ScenePaletteSelectorSource *source, uint8_t x, uint8_t bank_base,
    const TheronV1ScenePaletteBank *bank, TheronV1SceneDirectionPrefix *state);

/* Bounded $C1E4..$C218 continuation. Each action requests an external
 * source subroutine. The caller executes it and supplies its returned A/X/Z,
 * while keeping $BB and $B1..$B8 live across calls. No subroutine or IRQ is
 * simulated here. Stores outside the eight slots and a second store whose
 * X changes the loop index are unsupported. Call names use JP addresses. */
typedef enum {
    THERON_BASE_CALL_INVALID = -1, THERON_BASE_CALL_DONE = 0,
    THERON_BASE_CALL_5B60, THERON_BASE_CALL_5BC6_FIRST,
    THERON_BASE_CALL_58E0_FIRST, THERON_BASE_CALL_52A1_FIRST,
    THERON_BASE_CALL_5B62, THERON_BASE_CALL_5BC6_SECOND,
    THERON_BASE_CALL_58E0_SECOND, THERON_BASE_CALL_52A1_SECOND
} TheronV1SceneBaseCall;
typedef struct { TheronV1SceneBaseCall call; uint8_t loop_x; } TheronV1SceneBaseContinuation;
/* Only A, X and Z are represented. The caller owns other CPU state. */
typedef struct { uint8_t a, x; bool zero; } TheronV1SceneBaseRegisters;

bool theron_v1_scene_base_continue_begin(
    const TheronV1ScenePaletteSelectorSource *source,
    TheronV1SceneBaseContinuation *state, TheronV1SceneBaseRegisters *registers,
    uint8_t *bb);
bool theron_v1_scene_base_continue_return(
    const TheronV1ScenePaletteSelectorSource *source,
    TheronV1SceneBaseContinuation *state, TheronV1SceneBaseRegisters *registers,
    uint8_t *bb, uint8_t slots[8]);

/* At $C219 after the preceding nonzero $C1D1 path. slots are live
 * $20B1..$20B8. Sort descending in place, increment $B1, and calculate
 * $B9 and the clamped Y used by base_index. offset is the live $C28C
 * table, limited to its 14 declared bytes. Negative adjustment outside
 * that table is unsupported and leaves outputs untouched. */
bool theron_v1_scene_palette_selector_y(
    const TheronV1ScenePaletteSelectorSource *source, uint8_t slots[8],
    uint8_t adjustment_2d84, const uint8_t *offset, size_t offset_size,
    uint8_t *b9, uint8_t *y);
/* Continue the changed-direction path at JP $4F83 / US $4F88.
 * bank is the live MPR3 window after direction_prefix. The source doubles
 * X, normalizes the high tile offset and computes the $34/$35 pointer.
 * IRQ scheduling and the preceding prefix remain caller-owned. */
typedef struct {
    uint8_t low_2a, offset_2b, bank_index_2c, x_doubled;
    uint16_t pointer_3435;
} TheronV1SceneDirectionContinuation;

bool theron_v1_scene_direction_continue(
    const TheronV1ScenePaletteSelectorSource *source, uint8_t x,
    const TheronV1ScenePaletteBank *bank, const TheronV1SceneDirectionPrefix *prefix,
    TheronV1SceneDirectionContinuation *out);

#endif
