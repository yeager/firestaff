#ifndef THERON_V1_NATIVE_POWER_MACHINE_H
#define THERON_V1_NATIVE_POWER_MACHINE_H
#include "theron_v1_native_reset_irq.h"
#include "theron_v1_native_reset_splash_loop.h"
#include "theron_v1_native_reset_ui.h"

/* Stable-address controller for the source-backed power-on path. The power
 * owner and its devices remain borrowed. A boundary leaves the live CPU and
 * bus available to the caller. */
typedef struct {
    TheronV1NativePowerOn *owner;
    TheronV1NativeResetIrqEntry irq;
    uint64_t restore_remaining, splash_remaining;
    TheronV1ResetSplashOpaque splash_opaque;
    unsigned splash_phase, cold_cd_phase;
    uint8_t boot_sector[2048];
    bool boot_sector_ready;
    unsigned direct_start_phase;
    bool direct_start;
    unsigned phase, interrupted_phase, irq_depth;
    struct {
        unsigned phase;
        uint16_t pc,vector;
        bool shadow;
    } irq_parent[4];
    /* During a proven non-dispatching IRQ1, saved A and/or N/Z may be
     * opaque. Their stack slots are private to the IRQ/RTI owner. */
    bool bound, boundary, sample_due, splash_irq_shadow;
    uint8_t previous_p;
    uint16_t vector;
} TheronV1NativePowerMachine;

typedef enum {
    THERON_POWER_MACHINE_FAILED=-3,
    THERON_POWER_MACHINE_INVALID=-2,
    THERON_POWER_MACHINE_BLOCKED=-1,
    THERON_POWER_MACHINE_STEP=0,
    THERON_POWER_MACHINE_FRAME,
    THERON_POWER_MACHINE_BOUNDARY
} TheronV1PowerMachineResult;

bool theron_v1_native_power_machine_bind(TheronV1NativePowerMachine *,
    TheronV1NativePowerOn *);
/* Opt in before the first instruction. Publish a physical Run press when
 * the firmware title loop is ready and release it after acceptance. */
bool theron_v1_native_power_machine_enable_direct_start(TheronV1NativePowerMachine *);
/* Advance one source instruction or drain pending clock time. At FRAME call
 * next_frame before continuing. BOUNDARY preserves the live target and, for
 * an unsupported interrupt, records its vector in machine->vector. */
TheronV1PowerMachineResult theron_v1_native_power_machine_step(
    TheronV1NativePowerMachine *,uint64_t boundary_budget);
bool theron_v1_native_power_machine_next_frame(TheronV1NativePowerMachine *);
#endif
