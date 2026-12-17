#ifndef THERON_V1_SCENE_COLD_BIOS_GUARD_H
#define THERON_V1_SCENE_COLD_BIOS_GUARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t next_pc;
    uint8_t accumulator, x, nz_value;
    bool carry;
} TheronV1SceneColdBiosGuardStep;

/* One System Card 3 $FC36 comparison after the $FC32 mapping setup.
 * Supply the live CPU reads at $8000+X and $F8A9+X. The caller owns
 * mapping, stack, timing, and the $FC42 failure or $FC41 RTS path. */
bool theron_v1_scene_cold_bios_guard_step(const uint8_t *code, size_t size,
    uint8_t x, uint8_t ram_byte, uint8_t rom_byte,
    TheronV1SceneColdBiosGuardStep *out);

#endif
