#ifndef THERON_V1_NATIVE_RESET_H
#define THERON_V1_NATIVE_RESET_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_host.h"
#include "theron_v1_scene_host_irq.h"

/* Source-derived System Card reset prefix. The bus and CPU remain borrowed.
 * No ROM is read at runtime. Hardware and memory remain caller-owned. */
typedef struct {
    TheronV1SceneColdMappedBus *bus;
    TheronV1ColdCpu *cpu;
    bool bound, faulted, irq_window, poll_dispatched;
    uint16_t irq_pc;
} TheronV1NativeReset;

typedef enum {
    THERON_NATIVE_RESET_FAULT,
    THERON_NATIVE_RESET_STEP,
    THERON_NATIVE_RESET_IRQ_WINDOW,
    THERON_NATIVE_RESET_BOUNDARY
} TheronV1NativeResetResult;

/* Set the reset vector and MPR7. Other registers and RAM are preserved.
 * Caller owns reset clock phase and speed. */
bool theron_v1_native_reset_bind(TheronV1NativeReset *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *);
/* One source instruction. cycles is CPU cycles. speed_high changes on the
 * last cycle of CSH. The current boundary is the $CBC3 call target or the live
 * controller dispatch target. No subsequent instructions are executed. */
TheronV1NativeResetResult theron_v1_native_reset_step(TheronV1NativeReset *,
    unsigned *cycles,bool *speed_high);
/* Advance the instruction's cycles and arbitrate with live hardware. If an
 * IRQ wins, execute its handler and RTI before resuming at irq_pc with a fresh
 * sample that accepts no vector. */
bool theron_v1_native_reset_irq_resume(TheronV1NativeReset *,TheronV1CpuIrqSample);
/* Suspend at a completed instruction boundary before entering an IRQ. */
bool theron_v1_native_reset_irq_suspend(TheronV1NativeReset *);
#endif
