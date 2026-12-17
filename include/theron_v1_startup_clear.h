#ifndef THERON_V1_STARTUP_CLEAR_H
#define THERON_V1_STARTUP_CLEAR_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct {
    uint32_t tag;
    bool jp;
    uint8_t code[0x1b];
} TheronV1StartupClearSource;
bool theron_v1_startup_clear_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupClearSource *);
typedef struct { uint16_t next_pc; bool active; } TheronV1StartupClear;
typedef enum { THERON_START_CLEAR_INVALID=-1, THERON_START_CLEAR_STEP,
    THERON_START_CLEAR_MAPPER } TheronV1StartupClearResult;
/* Zero initialize per invocation. Executes $D5FA through the live JSR
 * to the mapper. Caller owns IRQ/timing between instructions and mapper
 * execution after MAPPER. The JSR return is pushed onto the live stack. */
TheronV1StartupClearResult theron_v1_startup_clear_step(
    const TheronV1StartupClearSource *,TheronV1StartupClear *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
