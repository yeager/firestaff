#ifndef THERON_V1_NATIVE_RESET_IRQ_H
#define THERON_V1_NATIVE_RESET_IRQ_H
#include "theron_v1_native_power_on.h"

typedef struct {
    uint64_t remaining_master;
    bool entered,dispatched,completed;
    /* HuC6280 block transfer state, retained across host frame boundaries. */
    uint32_t transfer_left;
    uint16_t transfer_source,transfer_destination;
    uint8_t transfer_mode,transfer_phase;
    bool reset_palette;
} TheronV1NativeResetIrqEntry;
/* Enter the selected System Card IRQ using the live stack and clock.
 * The sample must come from the hardware at the instruction boundary.
 * On a frame wrap, acknowledge the next frame and drain remaining_master
 * through the audio clock before executing the handler. Handler execution
 * and IRQ acknowledgement remain caller owned. */
bool theron_v1_native_reset_irq_enter(TheronV1NativePowerOn *,
    TheronV1CpuIrqSample,TheronV1NativeResetIrqEntry *,uint64_t budget);
/* Accept a sampled IRQ1 on the live game-stage bus. The caller owns
 * execution until the handler and RTI complete. A frame boundary leaves
 * remaining_master for the next step. */
bool theron_v1_native_irq1_enter_live(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed,
    TheronV1CpuIrqSample,TheronV1NativeResetIrqEntry *,uint64_t budget);
int theron_v1_native_irq1_step_live(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed,
    TheronV1NativeResetIrqEntry *,uint64_t budget);
/* Execute one System Card IRQ1 prefix instruction. Advance the shared
 * hardware clock, retaining any frame remainder in entry. Returns 1 at
 * the first transfer/call boundary, 0 after a step, -1 on failure. */
int theron_v1_native_reset_irq1_step(TheronV1NativePowerOn *,
    TheronV1NativeResetIrqEntry *,uint64_t budget);
/* Execute the non-dispatching IRQ2 path one instruction at a time.
 * Other CD service branches remain live boundaries. */
TheronV1PowerTimerResult theron_v1_native_reset_irq2_step(
    TheronV1NativePowerOn *,uint64_t *remaining_master,uint64_t budget);
/* After CLI, sample live hardware at each instruction boundary. A winning
 * nested interrupt leaves the CPU untouched and returns BOUNDARY. Drain any
 * remaining clock ticks before sampling again. The caller owns nested entry
 * and restoration. Stops at service calls and hardware polling loops. */
TheronV1PowerTimerResult theron_v1_native_reset_irq2_cd_step(
    TheronV1NativePowerOn *,uint64_t *remaining_master,uint64_t budget,
    uint8_t previous_p);
/* Live CD IRQ2 entry and the bounded System Card data-ready handler.
 * A step returns 0 for progress, 1 after RTI, 2 at an unsupported
 * service branch, and -1 on failure. Drain remaining_master before
 * interpreting completion or sampling another IRQ. */
bool theron_v1_native_irq2_enter_live(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed,
    TheronV1CpuIrqSample,TheronV1NativeResetIrqEntry *,uint64_t budget);
int theron_v1_native_irq2_step_live(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,TheronV1HostAudioClockBridge *,TheronV1CpuClockSpeed,
    TheronV1NativeResetIrqEntry *,uint64_t budget);
#endif
