#ifndef THERON_V1_MAP_CHAIN_STEP_H
#define THERON_V1_MAP_CHAIN_STEP_H

#include <stdbool.h>
#include <stdint.h>

typedef enum Theron_V1_MapChainKind {
    THERON_MAP_CHAIN_END,
    THERON_MAP_CHAIN_OTHER_TYPE,
    THERON_MAP_CHAIN_NEXT,
    THERON_MAP_CHAIN_ATTRIBUTE_NEXT
} Theron_V1_MapChainKind;

typedef struct Theron_V1_MapChainStep {
    Theron_V1_MapChainKind kind;
    uint8_t type;
    uint16_t index;
    uint16_t stride_table, base_low_table, base_high_table, bank_table;
} Theron_V1_MapChainStep;

typedef struct Theron_V1_MapChainAddress {
    uint16_t next_low, next_high, attribute;
    uint8_t mpr3;
} Theron_V1_MapChainAddress;

/* Plan one iteration of the $568D chain walk. No memory is read. */
Theron_V1_MapChainStep theron_v1_map_chain_step(uint16_t handle);

/* Resolve $5142's tables after the caller reads the selected entries.
 * Requires binary CPU arithmetic (D clear). Only NEXT and ATTRIBUTE_NEXT
 * steps are valid. The caller owns memory mapping and traversal bounds. */
bool theron_v1_map_chain_address(uint16_t handle, uint8_t stride,
                                 uint16_t base, uint8_t bank,
                                 uint8_t page1_zero,
                                 Theron_V1_MapChainAddress *out);

#endif
