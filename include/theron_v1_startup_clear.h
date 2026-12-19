#ifndef THERON_V1_STARTUP_CLEAR_H
#define THERON_V1_STARTUP_CLEAR_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct {
    uint32_t tag;
    bool jp;
    uint8_t code[0x1b];
    uint8_t tail[0x38];
    uint8_t post_call[3],post_code[5];
} TheronV1StartupClearSource;
bool theron_v1_startup_clear_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupClearSource *);
typedef struct { uint16_t next_pc; uint8_t saved_mpr6; bool active; } TheronV1StartupClear;
typedef enum { THERON_START_CLEAR_INVALID=-1, THERON_START_CLEAR_STEP,
    THERON_START_CLEAR_MAPPER } TheronV1StartupClearResult;
/* Zero initialize per invocation. Executes $D5FA through the live JSR
 * to the mapper. Caller owns IRQ/timing between instructions and mapper
 * execution after MAPPER. The JSR return is pushed onto the live stack. */
TheronV1StartupClearResult theron_v1_startup_clear_step(
    const TheronV1StartupClearSource *,TheronV1StartupClear *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
/* CPU cycles for the next clear instruction, before stepping. Zero means
 * outside the supported prefix. The BPL duration depends on P. */
unsigned theron_v1_startup_clear_cycles(uint16_t pc,uint8_t p);

typedef struct { uint16_t next_pc; bool active; } TheronV1StartupClearTail;
typedef enum {
    THERON_START_TAIL_INVALID=-1, THERON_START_TAIL_STEP,
    THERON_START_TAIL_WAIT, THERON_START_TAIL_RETURN
} TheronV1StartupClearTailResult;
/* Enter at $D615 after the mapper returns. The caller owns clock debt and
 * IRQ arbitration after each instruction. WAIT has executed the JSR and
 * leaves the CPU at $4526/$452C. Resume after startup_wait returns.
 * RETURN has executed RTS and leaves the CPU in the far wrapper. */
TheronV1StartupClearTailResult theron_v1_startup_clear_tail_step(
    const TheronV1StartupClearSource *,TheronV1StartupClearTail *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *,unsigned *cycles);
/* Execute the JSR $421D/$4220 and its three-instruction callee.
 * The far wrapper must have returned to $41E3/$41E6 first. */
typedef enum { THERON_START_POST_INVALID=-1, THERON_START_POST_STEP,
    THERON_START_POST_RETURN } TheronV1StartupPostResult;
TheronV1StartupPostResult theron_v1_startup_post_clear_step(
    const TheronV1StartupClearSource *,TheronV1SystemIrq1Cpu *,
    const uint8_t mpr[8],const TheronV1HostCpuIrqBus *,unsigned *cycles);
#endif
