#ifndef FIRESTAFF_TEST_DM1_MODERN_T447_WALL_PROBE_H
#define FIRESTAFF_TEST_DM1_MODERN_T447_WALL_PROBE_H

#include "m11_game_view.h"
#include <stddef.h>
#include <stdint.h>

typedef struct Dm1ModernT447WallProbeResult {
    int wallSet;
    int floorSet;
    unsigned int finalOwned;
    unsigned int floorOwned;
    unsigned int ceilingOwned;
    unsigned int loadedGraphics;
} Dm1ModernT447WallProbeResult;

/* Test-only F0104 wall-bank differential; decoded art is restored. */
int dm1_modern_t447_wall_probe(M11_GameViewState *state,
    Dm1ModernT447WallProbeResult *out, uint8_t *finalMask,
    uint8_t *floorMask, uint8_t *ceilingMask, size_t maskCapacity);

#endif
