#ifndef THERON_V1_STARTUP_MAPPER_H
#define THERON_V1_STARTUP_MAPPER_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct { uint32_t tag; bool jp; uint8_t code[10]; } TheronV1StartupMapperSource;
typedef struct { uint16_t next_pc; bool active; } TheronV1StartupMapper;
typedef enum { THERON_START_MAPPER_INVALID=-1, THERON_START_MAPPER_STEP,
    THERON_START_MAPPER_RETURN } TheronV1StartupMapperResult;
bool theron_v1_startup_mapper_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupMapperSource *);
/* Enter at the live JSR target from $D612. Zero initialize per call.
 * The bus owns the live stack and $2000 base. MPR3 changes at TAM.
 * Caller owns IRQ/timing between instructions. RETURN stops at $D615. */
TheronV1StartupMapperResult theron_v1_startup_mapper_step(
    const TheronV1StartupMapperSource *,TheronV1StartupMapper *,
    TheronV1SystemIrq1Cpu *,uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
