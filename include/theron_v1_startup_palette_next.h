#ifndef THERON_V1_STARTUP_PALETTE_NEXT_H
#define THERON_V1_STARTUP_PALETTE_NEXT_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct { uint32_t tag; bool jp; uint8_t code[0x12]; } TheronV1StartupPaletteNextSource;
typedef struct { uint16_t next_pc; bool active; } TheronV1StartupPaletteNext;
typedef enum { THERON_START_PNEXT_INVALID=-1, THERON_START_PNEXT_STEP,
    THERON_START_PNEXT_WAIT } TheronV1StartupPaletteNextResult;
bool theron_v1_startup_palette_next_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupPaletteNextSource *);
/* After the first wait returns to $D637, execute the live TAI and
 * shadow setup through the second wait JSR. Caller owns IRQ/timing.
 * WAIT leaves the live return address on the stack. */
TheronV1StartupPaletteNextResult theron_v1_startup_palette_next_step(
    const TheronV1StartupPaletteNextSource *,TheronV1StartupPaletteNext *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
