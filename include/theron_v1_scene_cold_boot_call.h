#ifndef THERON_V1_SCENE_COLD_BOOT_CALL_H
#define THERON_V1_SCENE_COLD_BOOT_CALL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_SCENE_COLD_BOOT_CALL_CODE_BYTES 29u
#define THERON_SCENE_COLD_BOOT_CALL_STORES 4u

typedef struct {
    uint16_t pc;
    uint16_t address;
    uint8_t value;
} TheronV1SceneColdCallStore;

typedef struct {
    TheronV1SceneColdCallStore stores[THERON_SCENE_COLD_BOOT_CALL_STORES];
    uint16_t call_pc, target, resume_pc;
    uint8_t accumulator;
} TheronV1SceneColdCallEntry;

typedef struct {
    bool store;
    TheronV1SceneColdCallStore write;
    uint16_t next_pc;
    uint8_t accumulator, nz_value;
    bool carry;
} TheronV1SceneColdCallReturn;

/* Code is the live $42D1–$42ED window. Addresses are CPU logical addresses,
 * including $20xx for direct-page stores. Caller owns MPR, bus and JSR stack. */
bool theron_v1_scene_cold_call_entry(const uint8_t *code, size_t size,
    TheronV1SceneColdCallEntry *out);

/* Supply the actual A and $20F8 after the BIOS call. next_pc identifies the
 * pending RTS or the unimplemented $42EE fallback. Caller owns stack and flags. */
bool theron_v1_scene_cold_call_return(const uint8_t *code, size_t size,
    uint8_t bios_a, uint8_t bios_f8, TheronV1SceneColdCallReturn *out);

typedef enum {
    THERON_COLD_BOOT_BRANCH_CARRY,
    THERON_COLD_BOOT_BRANCH_ZERO,
    THERON_COLD_BOOT_FALLTHROUGH
} TheronV1SceneColdBootBranch;

typedef struct {
    TheronV1SceneColdBootBranch branch;
    uint16_t next_pc;
    bool call;
    uint16_t call_target, call_resume_pc;
} TheronV1SceneColdBootRoute;

/* Validate the live branch at $4121 and common call at $413F. The longer
 * fallthrough sequence is left to the caller. */
bool theron_v1_scene_cold_boot_route(const uint8_t *branch, size_t branch_size,
    const uint8_t *common, size_t common_size, bool carry, bool zero,
    TheronV1SceneColdBootRoute *out);

#endif
