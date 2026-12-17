#ifndef THERON_V1_NATIVE_BOOT_ENTRY_H
#define THERON_V1_NATIVE_BOOT_ENTRY_H
#include "theron_v1_native_boot_transport.h"
#include "theron_v1_native_stage2_handoff.h"
#include "theron_v1_native_power_on.h"

/* Execute the source $EC02 JMP ($2282), then the game's $4000 STZ $00.
 * The caller owns clock advancement and IRQ arbitration after each step.
 * The transport must have completed on this same bus. No CPU flags or
 * registers are synthesized. */
typedef enum {
    THERON_BOOT_ENTRY_INVALID=-1,
    THERON_BOOT_ENTRY_STEP=0,
    THERON_BOOT_ENTRY_JUMP,
    THERON_BOOT_ENTRY_READY
} TheronV1NativeBootEntryResult;
TheronV1NativeBootEntryResult theron_v1_native_boot_entry_step(
    const TheronV1NativeBootTransport *,TheronV1ColdCpu *,unsigned *cycles);

/* Transfer at $4002 after the caller has drained the last instruction's
 * clock and arbitrated interrupts. The existing stage-two owner retains
 * live RAM, device state and clock ownership. */
bool theron_v1_native_boot_stage2_handoff(TheronV1NativeColdStage2 *,
    const Theron_V1_BootProfile *,const TheronV1NativeBootTransport *,
    const TheronV1ColdCpu *,const TheronV1SceneColdBusStorage *,
    const TheronV1ScenePhysicalPad *,TheronV1HostAudioClockBridge *,
    TheronV1VcePalettePorts *,uint8_t *,TheronColdServiceSpeed,void *,
    TheronV1CpuClockSpeed);
/* Transfer the live power-on owner and its peripheral callbacks. The power
 * owner must remain alive through stage-two execution. */
bool theron_v1_native_boot_power_handoff(TheronV1NativeColdStage2 *,
    const Theron_V1_BootProfile *,const TheronV1NativeBootTransport *,
    TheronV1NativePowerOn *,TheronColdServiceSpeed,void *,TheronV1CpuClockSpeed);
#endif
