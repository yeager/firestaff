#ifndef THERON_V1_STAGE2_POLL_H
#define THERON_V1_STAGE2_POLL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint8_t first, second; } TheronV1Stage2PadRead;
typedef enum {
    THERON_STAGE2_POLL_INVALID=-1,
    THERON_STAGE2_POLL_RETURN,
    THERON_STAGE2_POLL_CALLBACK
} TheronV1Stage2PollRoute;
typedef struct {
    uint16_t next_pc;
    uint8_t a, y, mpr3;
    TheronV1Stage2PollRoute route;
} TheronV1Stage2Poll;

/* Project the System Card 3 $4AF7/$E063 path called by $40CC.
 * The verified card's $FFF5 byte is $80, so TAM #$08 maps bank $81
 * with binary ADC. No firmware is read or executed at runtime.
 * samples are five caller-owned pairs of $1000 reads in source strobe
 * order. work_ram is the live $2000..$3FFF window. This updates
 * $2228..$2236 and MPR3, and stops before $40D2 or the indirect callback
 * at ($2284). The caller owns hardware timing, X, stack and callback.
 * Decimal mode is unsupported. Inputs and outputs must be disjoint.
 * Invalid input leaves all state unchanged. */
TheronV1Stage2PollRoute theron_v1_stage2_syscard3_poll(
    uint8_t *work_ram, size_t size, uint8_t *mpr3, bool decimal_mode,
    const TheronV1Stage2PadRead samples[5], TheronV1Stage2Poll *out);

typedef struct {
    TheronV1Stage2Poll poll;
    uint16_t next_pc;
    uint8_t a, y;
    bool gate_executed, zero, branch_taken;
} TheronV1Stage2PollGate;

/* Continue the normal $E063 return through $40D2 LDA $2228,
 * AND #$0C, BEQ $40DC (or three NOPs). Stops before CLY at $40DC.
 * A callback stops at its original target without executing the gate.
 * The poll contract and caller-owned timing restrictions still apply.
 * zero and branch_taken describe the gate only when gate_executed. */
TheronV1Stage2PollRoute theron_v1_stage2_poll_gate(
    uint8_t *work_ram, size_t size, uint8_t *mpr3, bool decimal_mode,
    const TheronV1Stage2PadRead samples[5], TheronV1Stage2PollGate *out);
#endif
