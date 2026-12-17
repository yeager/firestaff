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

typedef struct {
    uint16_t next_pc;
    bool store, carry, overflow;
    uint16_t store_address;
    uint8_t accumulator, nz_value;
} TheronV1SceneCold4179Result;

/* Validate the live caller, branch target and $4512 routine. Supply $20FC,
 * $20FD and D after BIOS $E04B. Binary SBC only. The caller owns BIOS,
 * stack, flags outside C/V/N/Z, and the optional zero store. */
bool theron_v1_scene_cold_4179_finish(const uint8_t *caller, size_t caller_size,
    const uint8_t *routine, size_t routine_size, uint8_t rts_opcode,
    uint8_t fc, uint8_t fd, bool decimal, TheronV1SceneCold4179Result *out);

typedef struct {
    uint16_t source, destination, length, next_pc;
} TheronV1SceneColdClearTransfer;

/* Validate the live TII at $4181. Execute each forward read/write against
 * the live bus. The ranges overlap and must retain sequential semantics. */
bool theron_v1_scene_cold_clear_transfer(const uint8_t *code, size_t size,
    TheronV1SceneColdClearTransfer *out);

typedef struct {
    uint16_t pc, address;
    uint8_t value;
} TheronV1SceneColdParameterStore;

typedef struct {
    TheronV1SceneColdParameterStore stores[8];
    uint16_t call_pc, target, resume_pc;
    uint8_t accumulator;
} TheronV1SceneColdParameters;

/* Validate $4188–$41AA and project the direct-page stores preceding BIOS. */
bool theron_v1_scene_cold_parameters(const uint8_t *code, size_t size,
    TheronV1SceneColdParameters *out);

#endif
