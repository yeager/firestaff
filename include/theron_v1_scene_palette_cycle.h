#ifndef THERON_V1_SCENE_PALETTE_CYCLE_H
#define THERON_V1_SCENE_PALETTE_CYCLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1ScenePaletteCycleSource;

/* JP only. Authenticate the original $68 mapper and $6D cycle routine. */
bool theron_v1_scene_palette_cycle_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1ScenePaletteCycleSource *out);

typedef struct {
    uint8_t bank;
    const uint8_t *bytes;
    size_t size;
} TheronV1ScenePaletteCycleSourceBank;

typedef struct {
    uint8_t bank;
    uint8_t *bytes;
    size_t size;
} TheronV1ScenePaletteCycleLiveBank;

/* At $6D:DB91, A and X are the live entry registers. For A=1..128,
 * map MPR3 to base+$0E and write six pairs, one per 32-byte row.
 * The source is the caller's live MPR6 bank (base+$05). X=0..15
 * is supported. A=0 or $81..$FF returns without mapping or writes.
 * Caller owns the bank lifetimes, mapping before entry, and IRQ timing. */
bool theron_v1_scene_palette_cycle_jp(
    const TheronV1ScenePaletteCycleSource *source, uint8_t a, uint8_t x,
    uint8_t base, const TheronV1ScenePaletteCycleSourceBank *mapped_mpr6,
    TheronV1ScenePaletteCycleLiveBank *mapped_target, uint8_t *mpr3);

#endif
