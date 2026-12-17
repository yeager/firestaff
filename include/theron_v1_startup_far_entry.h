#ifndef THERON_V1_STARTUP_FAR_ENTRY_H
#define THERON_V1_STARTUP_FAR_ENTRY_H
#include "theron_v1_system_irq1_dispatch.h"

typedef struct {
    uint32_t tag;
    bool jp;
    uint8_t call[5],wrapper[0x4d];
} TheronV1StartupFarSource;

/* Zero initialize per invocation. The bus must observe the supplied MPRs
 * and writable trampoline operand. */
typedef struct {
    uint16_t next_pc;
    uint8_t saved_mpr6;
    bool active;
} TheronV1StartupFarEntry;
typedef enum {
    THERON_START_FAR_INVALID=-1,
    THERON_START_FAR_STEP,
    THERON_START_FAR_CALLEE
} TheronV1StartupFarResult;

bool theron_v1_startup_far_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupFarSource *);
/* One source instruction at a time, beginning at $41DE/$41E1. The
 * caller owns CPU timing and IRQs between calls. On CALLEE the JSR has
 * pushed its live return address and MPR6 selects the target. Decimal
 * and transfer-mode arithmetic are outside this bounded route. */
TheronV1StartupFarResult theron_v1_startup_far_entry_step(
    const TheronV1StartupFarSource *,TheronV1StartupFarEntry *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
