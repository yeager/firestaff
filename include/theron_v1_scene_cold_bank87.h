#ifndef THERON_V1_SCENE_COLD_BANK87_H
#define THERON_V1_SCENE_COLD_BANK87_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_SCENE_COLD_BANK87_BYTES 8192u

typedef struct {
    uint8_t bytes[THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBank87;

/* Project the initial regional CD transfer's last 8 KiB into caller-owned storage.
 * This is a cold-load receipt. Subsequent writes belong to the live bus. */
bool theron_v1_scene_cold_bank87_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBank87 *out);

#define THERON_SCENE_COLD_BANKS84_86_COUNT 3u

typedef struct {
    /* Index 0 is bank $84, index 2 is bank $86. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS84_86_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks84To86;

/* Project the preceding 24 KiB of the same observed cold CD transfer. */
bool theron_v1_scene_cold_banks84_86_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks84To86 *out);

#endif
