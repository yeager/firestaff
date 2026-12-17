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
    bool bound, faulted, irq_window;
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
 * last cycle of CSH. Boundary means the RAM clear at $CB0F has completed, at the next unimplemented VDC setup path ($E2C9, $E2FE or $E292).
 * No subsequent instructions are executed. */
TheronV1NativeResetResult theron_v1_native_reset_step(TheronV1NativeReset *,
    unsigned *cycles,bool *speed_high);
/* After CLI, advance its cycles and arbitrate with live hardware. If an IRQ
 * wins, the caller executes the existing IRQ entry/handler/RTI machinery first.
 * Resume only at the restored $CB27 instruction boundary with a fresh sample
 * that accepts no vector. Continue sampling after each subsequent instruction. */
bool theron_v1_native_reset_irq_resume(TheronV1NativeReset *,TheronV1CpuIrqSample);
#endif
