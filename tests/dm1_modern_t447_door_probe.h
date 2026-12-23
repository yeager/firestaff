#ifndef FIRESTAFF_TEST_DM1_MODERN_T447_DOOR_PROBE_H
#define FIRESTAFF_TEST_DM1_MODERN_T447_DOOR_PROBE_H

#include "m11_game_view.h"
#include <stddef.h>
#include <stdint.h>

typedef struct Dm1ModernT447DoorProbeResult {
    int graphic[3];
    int x[3], y[3], width[3], height[3];
    unsigned int finalOwned[3];
    unsigned int unionOwned;
} Dm1ModernT447DoorProbeResult;

/* Test-only source-frame differential. Original decoded art is restored. */
int dm1_modern_t447_door_probe(M11_GameViewState *state,
    Dm1ModernT447DoorProbeResult *out,
    uint8_t *finalMask, size_t maskCapacity);

#endif
