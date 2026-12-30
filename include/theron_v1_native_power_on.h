#ifndef THERON_V1_NATIVE_POWER_ON_H
#define THERON_V1_NATIVE_POWER_ON_H
#include "theron_v1_native_reset_timed.h"
#include "theron_v1_native_stage2_handoff.h"
#include "theron_v1_scene_physical_video_io.h"
#include "theron_v1_incremental_scanout.h"

/* Stable-address owner. Hardware, media, CD and raw storage remain borrowed.
 * The caller initializes hardware at power-on and binds the authenticated CD
 * at epoch zero. The raw callbacks own remaining I/O devices. */
typedef struct {
    TheronV1SceneColdBusStorage raw;
    TheronV1SceneColdMappedBus bus;
    TheronV1ColdCpu cpu;
    TheronV1ScenePhysicalVideoIo video;
    TheronV1ScenePhysicalPad pad;
    TheronV1HostLineClock line;
    /* The peripheral callbacks follow the clock after stage-two handoff. */
    TheronV1HostLineClock *io_line;
    TheronV1HostAudioClockBridge audio;
    TheronV1NativeResetTimed reset;
    TheronV1IncrementalScanout scanout;
    uint8_t irq_disable_mask;
    /* Native ADPCM RAM and timed CD transfer owner. */
    uint8_t adpcm_dma;
    TheronV1AdpcmDma adpcm_bus;
    Theron_V1_AdpcmDevice adpcm_device;
    bool bound,handed_off;
    /* Tracks only bytes established by live bus writes from reset onward.
     * The owner stays alive through stage-two handoff. */
    TheronV1ColdMemoryValidity validity;
} TheronV1NativePowerOn;
bool theron_v1_native_power_on_bind(TheronV1NativePowerOn *,
    const TheronV1SceneColdBusStorage *,TheronV1CdDrive *,
    TheronV1VdcDisplayClock *,TheronV1VcePalettePorts *,uint8_t *,
    TheronV1AdpcmSchedule *,TheronV1HostScanCallback,void *);
/* Transfer at the drained $4002 entry. The power owner remains alive as
 * the stage-two peripheral I/O owner. Its CPU and clock must not be used
 * for execution after success. All live device latches and clocks survive. */
bool theron_v1_native_power_on_stage2_handoff(TheronV1NativePowerOn *,
    TheronV1NativeColdStage2 *,const Theron_V1_BootProfile *,
    TheronColdServiceSpeed,void *,TheronV1CpuClockSpeed);
/* Scan the live VDC/VCE during one power-on frame. Begin at frame origin,
 * finish after the power machine reports FRAME, then advance to the next
 * frame. Abort discards staging without rewinding hardware. */
bool theron_v1_native_power_on_scanout_begin(TheronV1NativePowerOn *,
    const TheronV1HostScanout *);
bool theron_v1_native_power_on_scanout_finish(TheronV1NativePowerOn *);
bool theron_v1_native_power_on_scanout_abort(TheronV1NativePowerOn *);
/* Borrow the native ADPCM RAM/decoder for System Card playback dispatch.
 * Keep the power-on owner at a stable address. */
Theron_V1_AdpcmDevice *theron_v1_native_power_on_adpcm_device(TheronV1NativePowerOn *);
/* Borrow the live physical pad for host sampling. Publish held buttons before
 * executing CPU steps. The port remains owned by the power-on machine. */
TheronV1ScenePhysicalPad *theron_v1_native_power_on_pad(TheronV1NativePowerOn *);
/* Select the PCE mouse on port 1. Its clock follows the live master
 * through stage-two handoff. Standard pad remains the default. */
bool theron_v1_native_power_on_enable_mouse(TheronV1NativePowerOn *);
/* Sample the live IRQ controller and device lines at a CPU sampling boundary.
 * previous_p is the CPU's status latch for that boundary. The owner tracks
 * the IRQ mask and samples the live device lines. */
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
typedef enum {
    THERON_POWER_RESTORE_INVALID=-1,
    THERON_POWER_RESTORE_STEP=0,
    THERON_POWER_RESTORE_FRAME,
    THERON_POWER_RESTORE_READY
} TheronV1PowerRestoreResult;
/* Execute the verified System Card PLY/PLX/PLA/RTI epilogue at $E8DF.
 * Keep remaining_master across calls and frame wraps. READY leaves the
 * reset window suspended at $CB27. Sample again through irq_resume before
 * running reset. The caller must execute the preceding handler first. */
TheronV1PowerRestoreResult theron_v1_native_power_on_irq_restore(
    TheronV1NativePowerOn *,uint64_t *remaining_master,uint64_t budget);
/* Execute the timer vector prefix through its acknowledged, non-nesting
 * return path. BOUNDARY leaves indirect dispatch, CLI and the timer callback
 * to their owners. Use irq_restore at $E6CB. */
typedef enum {
    THERON_POWER_TIMER_INVALID=-1, THERON_POWER_TIMER_STEP=0,
    THERON_POWER_TIMER_FRAME, THERON_POWER_TIMER_BOUNDARY
} TheronV1PowerTimerResult;
TheronV1PowerTimerResult theron_v1_native_power_on_timer_irq_step(
    TheronV1NativePowerOn *,uint64_t *remaining_master,uint64_t budget);
#endif
