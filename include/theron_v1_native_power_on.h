#ifndef THERON_V1_NATIVE_POWER_ON_H
#define THERON_V1_NATIVE_POWER_ON_H
#include "theron_v1_native_reset_timed.h"
#include "theron_v1_native_stage2_handoff.h"
#include "theron_v1_scene_physical_video_io.h"

/* Stable-address owner. Hardware, media, CD and raw storage remain borrowed.
 * The caller initializes hardware at power-on and binds the authenticated CD
 * at epoch zero. The raw callbacks own remaining devices including IRQs. */
typedef struct {
    TheronV1SceneColdBusStorage raw;
    TheronV1SceneColdMappedBus bus;
    TheronV1ColdCpu cpu;
    TheronV1ScenePhysicalVideoIo video;
    TheronV1ScenePhysicalPad pad;
    TheronV1HostLineClock line;
    TheronV1HostAudioClockBridge audio;
    TheronV1NativeResetTimed reset;
    bool bound,handed_off;
} TheronV1NativePowerOn;
bool theron_v1_native_power_on_bind(TheronV1NativePowerOn *,
    const TheronV1SceneColdBusStorage *,TheronV1CdDrive *,
    TheronV1VdcDisplayClock *,TheronV1VcePalettePorts *,uint8_t *,
    TheronV1AdpcmSchedule *,TheronV1HostScanCallback,void *);
/* Sample the live IRQ controller and device lines at a CPU sampling boundary.
 * previous_p is the CPU's status latch for that boundary. The raw controller
 * owns timer status and mask registers $1402/$1403. Reading them must be
 * non-acknowledging. */
bool theron_v1_native_power_on_irq_sample(TheronV1NativePowerOn *,
    uint8_t previous_p,TheronV1CpuIrqSample *);
/* Attach a borrowed timer before advancing the power-on clock. */
bool theron_v1_native_power_on_attach_timer(TheronV1NativePowerOn *,TheronV1HucTimer *);
typedef enum {
    THERON_POWER_IRQ_INVALID=-1,
    THERON_POWER_IRQ_HANDLER=0,
    THERON_POWER_IRQ_RESUMED
} TheronV1PowerIrqResult;
/* Call after the timed CLI window or after a handler has restored the
 * interrupted CPU state. A winning vector leaves reset suspended. */
TheronV1PowerIrqResult theron_v1_native_power_on_irq_resume(
    TheronV1NativePowerOn *,uint8_t previous_p,uint16_t *vector);
#endif
