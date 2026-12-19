#ifndef THERON_V1_STARTUP_C7_PREFIX_H
#define THERON_V1_STARTUP_C7_PREFIX_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct {
    uint8_t caller[10], child[12], mapper[10];
    uint32_t tag;
    bool jp;
} TheronV1StartupC7PrefixSource;
bool theron_v1_startup_c7_prefix_read(const uint8_t *,size_t,const char *,
    TheronV1StartupC7PrefixSource *);
typedef enum {
    THERON_START_C7_INVALID=-1, THERON_START_C7_STEP,
    THERON_START_C7_BITMAP, THERON_START_C7_FAR_BOUNDARY
} TheronV1StartupC7PrefixResult;
/* Execute one instruction. The bitmap JSR is pushed before BITMAP.
 * FAR_BOUNDARY leaves the next far JSR unexecuted. */
TheronV1StartupC7PrefixResult theron_v1_startup_c7_prefix_step(
    const TheronV1StartupC7PrefixSource *,const TheronV1HostCpuIrqBus *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],unsigned *);
#endif
