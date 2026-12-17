#ifndef THERON_V1_STAGE2_INDEXED_STORE_H
#define THERON_V1_STAGE2_INDEXED_STORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* A live physical bank view. It may alias work_ram or another view.
 * The callback must not mutate memory. Views remain valid for the call. */
typedef bool (*TheronV1Stage2BankRead)(void *context, uint8_t bank,
                                      const uint8_t **bytes, size_t *size);

typedef struct {
    uint16_t source, destination, next_pc;
    uint8_t a, x, y;
    bool zero, negative;
} TheronV1Stage2IndexedStore;

/* Project only $425C LDA ($1C),Y / $425E STA $2780,X.
 * The caller owns the preceding $41F8 operand reader and supplies its
 * resulting X/Y, the live MPRs and $2000..$3FFF work RAM. The source pointer
 * lives at $201C/$201D. Reads precede the store even when views alias.
 * No cursor advance, interrupts or other bytecode handlers are executed.
 * On failure RAM and output remain unchanged. */
bool theron_v1_stage2_indexed_store(const uint8_t mpr[8], uint8_t *work_ram,
    size_t ram_size, uint8_t x, uint8_t y, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2IndexedStore *out);

typedef struct {
    uint8_t x, y, a, operand;
    bool carry, zero, negative;
} TheronV1Stage2Operand;

/* $41F8 starts with INY and ends at RTS. initial_y is the caller’s
 * incoming Y. CMP flags describe A minus the second stream operand.
 * All memory and mappings are caller-owned, stable during the call. */
bool theron_v1_stage2_operand_reader(const uint8_t mpr[8], const uint8_t *ram,
    size_t size, uint8_t initial_y, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2Operand *out);

typedef struct {
    TheronV1Stage2Operand reader;
    TheronV1Stage2IndexedStore store;
} TheronV1Stage2Id0B;

/* $4259 JSR $41F8, then $425C/$425E. Stops at $4261 before BRA.
 * Carry survives the final LDA/STA from the reader CMP. The final N/Z
 * are store.negative/store.zero. No dispatch or cursor update occurs.
 * Failure leaves RAM and output unchanged. */
bool theron_v1_stage2_id0b_store(const uint8_t mpr[8], uint8_t *ram,
    size_t size, uint8_t initial_y, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2Id0B *out);

typedef struct {
    TheronV1Stage2Id0B id0b;
    uint16_t cursor, next_pc;
    uint8_t a;
    bool carry, zero, negative, overflow;
} TheronV1Stage2Id0BAdvance;

/* Execute the selected ID $0B and its $427D/$40F9/$40E4 cursor tail.
 * $40DC cleared Y before dispatch. The caller must own the live stage-two
 * mappings and CPU decimal flag. Decimal mode is unsupported and rejected.
 * The next PC is $40CC, before the external JSR $4AF7 and JSR $E063.
 * No interrupt, external call or next dispatch is executed. On failure
 * work RAM and output remain unchanged. */
bool theron_v1_stage2_id0b_advance(const uint8_t mpr[8], uint8_t *ram,
    size_t size, bool decimal_mode, TheronV1Stage2BankRead read_bank,
    void *context, TheronV1Stage2Id0BAdvance *out);
#endif
