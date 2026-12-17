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

#define THERON_SCENE_COLD_BANKS80_83_COUNT 4u

typedef struct {
    /* Index 0 is bank $80, index 3 is bank $83. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS80_83_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks80To83;

/* Project the preceding 16-sector cold CD transfer. */
bool theron_v1_scene_cold_banks80_83_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks80To83 *out);

#define THERON_SCENE_COLD_BANKS7C_7F_COUNT 4u

typedef struct {
    /* Index 0 is bank $7C, index 3 is bank $7F. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS7C_7F_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks7CTo7F;

/* Project the preceding 16-sector cold CD transfer. */
bool theron_v1_scene_cold_banks7c_7f_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks7CTo7F *out);

#define THERON_SCENE_COLD_BANKS78_7B_COUNT 4u

typedef struct {
    /* Index 0 is bank $78, index 3 is bank $7B. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS78_7B_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks78To7B;

/* Project the preceding 16-sector cold CD transfer. */
bool theron_v1_scene_cold_banks78_7b_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks78To7B *out);

#define THERON_SCENE_COLD_BANKS74_77_COUNT 4u

typedef struct {
    /* Index 0 is bank $74, index 3 is bank $77. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS74_77_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks74To77;

/* Project the preceding 16-sector cold CD transfer. */
bool theron_v1_scene_cold_banks74_77_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks74To77 *out);

#define THERON_SCENE_COLD_BANKS70_73_COUNT 4u

typedef struct {
    /* Index 0 is bank $70, index 3 is bank $73. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS70_73_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks70To73;

/* Project the preceding 16-sector cold CD transfer. */
bool theron_v1_scene_cold_banks70_73_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks70To73 *out);

#define THERON_SCENE_COLD_BANKS6C_6F_COUNT 4u

typedef struct {
    /* Index 0 is bank $6C, index 3 is bank $6F. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS6C_6F_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks6CTo6F;

/* Project the preceding 16-sector cold CD transfer. */
bool theron_v1_scene_cold_banks6c_6f_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks6CTo6F *out);

#define THERON_SCENE_COLD_BANKS68_6B_COUNT 4u

typedef struct {
    /* Index 0 is bank $68, index 3 is bank $6B. */
    uint8_t bytes[THERON_SCENE_COLD_BANKS68_6B_COUNT][THERON_SCENE_COLD_BANK87_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBanks68To6B;

/* Project the preceding 16-sector cold CD transfer. */
bool theron_v1_scene_cold_banks68_6b_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBanks68To6B *out);

/* First observed CD load into the start of bank $80. This is a receipt
 * before the game modifies that bank and before the later scene reload. */
#define THERON_SCENE_COLD_BOOTSTRAP_BYTES (3u * 2048u)
typedef struct {
    uint8_t bytes[THERON_SCENE_COLD_BOOTSTRAP_BYTES];
    char track02_md5[33];
    bool ready;
} TheronV1SceneColdBootstrap;
bool theron_v1_scene_cold_bootstrap_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneColdBootstrap *out);

#endif
