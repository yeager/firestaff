#ifndef THERON_V1_STARTUP_FAR_RETURN_H
#define THERON_V1_STARTUP_FAR_RETURN_H
#include "theron_v1_startup_far_entry.h"
#include "theron_v1_native_loaded_entry.h"
typedef enum { THERON_START_FRET_INVALID=-1, THERON_START_FRET_STEP,
    THERON_START_FRET_CALLER } TheronV1StartupFarReturn;
/* At the wrapper after the callee RTS, execute the live restore and final
 * return to the authenticated BAT or table-clear caller. saved_mpr6 is the value captured by the original far entry.
 * Caller owns IRQ/timing between instructions. */
TheronV1StartupFarReturn theron_v1_startup_far_return_step(
    const TheronV1StartupFarSource *,uint8_t saved_mpr6,TheronV1SystemIrq1Cpu *,
    uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
/* The selected $CE07/$CE1A gateway returns to a BRA over the alternate
 * gateway. Execute that branch only with the original selected-slot frame. */
bool theron_v1_startup_selected_next_resume(const TheronV1StartupFarSource *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *);
bool theron_v1_startup_selected_mapper_step(const TheronV1StartupFarSource *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *,
    unsigned *cycles);
/* Resume the selected glyph mapper after its far bank restore. The US
 * mapper includes a timed overlapping TII before STZ and RTS. */
bool theron_v1_startup_selected_glyph_resume_step(const TheronV1StartupFarSource *,
    TheronV1SystemIrq1Cpu *,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *,
    unsigned *cycles);
bool theron_v1_startup_selected_glyph_resume_tii(TheronV1NativeLoadedTia *,
    const TheronV1StartupFarSource *,TheronV1SceneColdMappedBus *,
    const TheronV1ColdCpu *,unsigned ratio);
/* The $5DD3/$5DD5 far wrapper resumes at its RTS after the inline
 * descriptor. Execute that RTS only with the authenticated startup frame. */
bool theron_v1_startup_sprite_resume_step(bool jp,TheronV1SystemIrq1Cpu *,
    const TheronV1HostCpuIrqBus *);
#endif
