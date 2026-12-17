#ifndef THERON_V1_SCENE_PALETTE_OWNER_H
#define THERON_V1_SCENE_PALETTE_OWNER_H

#include "theron_v1_scene_irq_display_source.h"

typedef struct {
    uint32_t tag;
    uint8_t region;
} TheronV1ScenePaletteOwnerSource;

/* Authenticate the regional caller, mapper and palette routines. */
bool theron_v1_scene_palette_owner_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePaletteOwnerSource *out);

/* A caller-owned live physical bank view. It must reflect the source
 * mapping at the boundary, including any prior writes. */
typedef struct {
    uint8_t bank;
    const uint8_t *bytes;
    size_t size;
} TheronV1ScenePaletteBank;

typedef enum {
    THERON_PALETTE_OWNER_INVALID = -1, THERON_PALETTE_OWNER_DONE = 0,
    THERON_PALETTE_OWNER_WAIT_FIRST, THERON_PALETTE_OWNER_WAIT_SECOND,
    THERON_PALETTE_OWNER_CONTINUE_C1E4
} TheronV1ScenePaletteOwnerRoute;

typedef struct {
    TheronV1ScenePaletteOwnerRoute route;
} TheronV1ScenePaletteOwner;

/* At $D9B5/$D9F0, map MPR3 to bank_base+$0E and prepare the first
 * background upload. scratch is live $28BC..$28FB. The caller schedules
 * $4526 and IRQ palette flushing before each continuation. No IRQ is
 * delivered within a projection call. */
TheronV1ScenePaletteOwnerRoute theron_v1_scene_background_begin(
    TheronV1ScenePaletteOwner *state, const TheronV1ScenePaletteOwnerSource *source,
    uint8_t bank_base, const TheronV1ScenePaletteBank *bank,
    uint8_t *mpr3, uint8_t scratch[64], TheronV1SceneIrqPalette *queue);
TheronV1ScenePaletteOwnerRoute theron_v1_scene_background_after_first_wait(
    TheronV1ScenePaletteOwner *state, uint8_t scratch[64],
    TheronV1SceneIrqPalette *queue);
TheronV1ScenePaletteOwnerRoute theron_v1_scene_background_after_second_wait(
    TheronV1ScenePaletteOwner *state);

/* $C1D1 saves X, loads A=$0C and calls the mapper. Project only
 * its MPR3 result. The caller owns the far-call stack and IRQ timing. */
bool theron_v1_scene_base_map(const TheronV1ScenePaletteOwnerSource *source,
    uint8_t base, uint8_t *mpr3);

/* At $6A:C1D1. Map $00+$0C and test the byte at $693D,X (US $6911,X),
 * X=$29. A nonzero byte continues at $C1E4. A zero byte clears the
 * selector, calls $D9FF/$DA3A, maps $00+$0E, copies $6BF7 to $28BC and
 * increments the counter. Nonzero branch work is caller-owned. The
 * caller owns the temporary MPR6 far-call mapping and stack. */
TheronV1ScenePaletteOwnerRoute theron_v1_scene_base_zero(
    const TheronV1ScenePaletteOwnerSource *source, uint8_t bank_base, uint8_t zp29,
    const TheronV1ScenePaletteBank *bank74, const TheronV1ScenePaletteBank *bank76,
    uint8_t *mpr3, uint8_t *selector, uint8_t scratch[32], uint8_t *counter);

/* At $C26C, clamp the live Y to 0..8, read the live $C283 table,
 * store the selector and execute the bounded $D9FF/$DA3A copy. The
 * caller owns the preceding calculation and the mapped $C283 table.
 * Selectors outside the six source pointers are unsupported. */
TheronV1ScenePaletteOwnerRoute theron_v1_scene_base_index(
    const TheronV1ScenePaletteOwnerSource *source, uint8_t bank_base, uint8_t y,
    const uint8_t *table_c283, size_t table_size,
    const TheronV1ScenePaletteBank *bank76, uint8_t *mpr3,
    uint8_t *selector, uint8_t scratch[32], uint8_t *counter);

#endif
