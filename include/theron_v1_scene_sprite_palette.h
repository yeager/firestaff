#ifndef THERON_V1_SCENE_SPRITE_PALETTE_H
#define THERON_V1_SCENE_SPRITE_PALETTE_H

#include "theron_v1_scene_palette_owner.h"

typedef struct { uint32_t tag; } TheronV1SceneSpritePaletteSource;
typedef enum {
    THERON_SPRITE_PALETTE_INVALID = -1,
    THERON_SPRITE_PALETTE_IDLE,
    THERON_SPRITE_PALETTE_WAIT_FIRST,
    THERON_SPRITE_PALETTE_WAIT_SECOND,
    THERON_SPRITE_PALETTE_DONE
} TheronV1SceneSpritePalettePhase;

typedef struct {
    TheronV1SceneSpritePalettePhase phase;
} TheronV1SceneSpritePalette;

/* Authenticate the regional $6D:D610 routine and its inline transfers. */
bool theron_v1_scene_sprite_palette_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneSpritePaletteSource *out);

/* At $D610, map MPR3 to base+$0E and copy 32 bytes from $6BF7 to
 * $28BC. Clear $28BE/$28BF and queue 32 colors at $100. The upper 32
 * scratch bytes are live and remain unchanged. The caller owns IRQ timing. */
TheronV1SceneSpritePalettePhase theron_v1_scene_sprite_palette_begin(
    TheronV1SceneSpritePalette *state, const TheronV1SceneSpritePaletteSource *source,
    uint8_t bank_base, const TheronV1ScenePaletteBank *bank, uint8_t *mpr3,
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue);

/* After the first $4526 wait, $D637 TAI copies the live $411D/$411E
 * pair repeatedly into the first 32 scratch bytes. Only the low destination
 * byte and count are changed. The caller supplies the pair from live MPR2. */
TheronV1SceneSpritePalettePhase theron_v1_scene_sprite_palette_after_first(
    TheronV1SceneSpritePalette *state, const uint8_t pair_411d[2],
    uint8_t scratch[64], TheronV1SceneIrqPalette *queue);

/* After the second wait, INC $2926. The caller owns the live byte. */
TheronV1SceneSpritePalettePhase theron_v1_scene_sprite_palette_after_second(
    TheronV1SceneSpritePalette *state, uint8_t *redraw_2926);

#endif
