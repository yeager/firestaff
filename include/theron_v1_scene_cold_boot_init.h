#ifndef THERON_V1_SCENE_COLD_BOOT_INIT_H
#define THERON_V1_SCENE_COLD_BOOT_INIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_SCENE_COLD_BOOT_INIT_CODE_BYTES 36u
#define THERON_SCENE_COLD_BOOT_INIT_STORES 8u

typedef struct {
    uint16_t pc;
    uint16_t address;
    uint8_t value;
} TheronV1SceneColdBootStore;

typedef struct {
    TheronV1SceneColdBootStore stores[THERON_SCENE_COLD_BOOT_INIT_STORES];
    uint16_t next_pc;
    uint8_t accumulator;
} TheronV1SceneColdBootInit;

/* Validate live bytes at $40FA and project the eight stores before JSR $42D1.
 * The caller owns the live MPR mapping, ordered bus writes and timing. */
bool theron_v1_scene_cold_boot_init(const uint8_t *code, size_t size,
    TheronV1SceneColdBootInit *out);

#endif
