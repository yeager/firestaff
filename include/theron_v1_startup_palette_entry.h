#ifndef THERON_V1_STARTUP_PALETTE_ENTRY_H
#define THERON_V1_STARTUP_PALETTE_ENTRY_H
#include "theron_v1_system_irq1_dispatch.h"
typedef struct { uint32_t tag; bool jp; uint8_t code[0x22]; } TheronV1StartupPaletteEntrySource;
typedef struct { uint16_t next_pc; bool active; } TheronV1StartupPaletteEntry;
typedef enum { THERON_START_PALETTE_INVALID=-1, THERON_START_PALETTE_STEP,
    THERON_START_PALETTE_WAIT } TheronV1StartupPaletteEntryResult;
bool theron_v1_startup_palette_entry_source_read(const uint8_t *,size_t,const char *,
    TheronV1StartupPaletteEntrySource *);
/* Zero initialize per invocation. Executes the source TII, scratch/shadow
 * setup and JSR after the mapper returns to $D615. The caller owns hardware
 * timing and IRQs between instructions. TII is an indivisible CPU instruction
 * with ordered live bus operations. WAIT stops at the $4526/$452C entry,
 * after pushing the actual return address. */
TheronV1StartupPaletteEntryResult theron_v1_startup_palette_entry_step(
    const TheronV1StartupPaletteEntrySource *,TheronV1StartupPaletteEntry *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
#endif
