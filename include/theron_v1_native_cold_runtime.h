#ifndef THERON_V1_NATIVE_COLD_RUNTIME_H
#define THERON_V1_NATIVE_COLD_RUNTIME_H

#include "theron_v1_host_line_clock.h"
#include "theron_v1_scene_physical_pad.h"
#include "theron_v1_cd_drive.h"
#include "theron_v1_cold_start_controller.h"
#include "theron_v1_scene_host_irq.h"
#include "theron_v1_scene_physical_video_io.h"
#include "theron_v1_incremental_scanout.h"

#include "theron_v1_boot.h"

/* Owns the mapped CPU and startup controllers. The display, palette,
 * audio schedule, backing memory and callback contexts remain borrowed.
 * Do not copy or move a bound runtime. */
typedef struct {
    TheronV1SceneColdHost host;
    TheronV1ScenePhysicalVideoIo video;
    TheronV1HostLineClock line;
    TheronV1HostAudioClockBridge audio;
    TheronV1ColdLineBridge cold;
    TheronV1ColdAudioExecution execution;
    TheronV1ColdStartController startup;
    TheronV1IncrementalScanout scanout;
    TheronV1HostScanCallback scan_callback;
    void *scan_context;
    bool bound;
    /* Optional live CD owner. These fields are borrowed and stable. */
    TheronV1CdDrive *cd;
    TheronColdBusReadOther cd_read_fallback;
    TheronColdBusWriteOther cd_write_fallback;
    void *cd_fallback_context;
    /* Stable-address physical pad, owned by this runtime when attached. */
    TheronV1ScenePhysicalPad pad;
    bool pad_attached;
} TheronV1NativeColdRuntime;

/* Attach a bound CD drive after runtime bind at the same master epoch.
 * The drive and its media must outlive the runtime. No device is reset. */
bool theron_v1_native_cold_runtime_attach_cd(TheronV1NativeColdRuntime *,
    TheronV1CdDrive *);
/* Install the runtime-owned standard pad ahead of the existing I/O fallback.
 * Attach CD first when present. This does not sample the host or reset the
 * source IRQ latch. The returned pointer remains valid until runtime teardown. */
bool theron_v1_native_cold_runtime_attach_pad(TheronV1NativeColdRuntime *);
TheronV1ScenePhysicalPad *theron_v1_native_cold_runtime_pad(TheronV1NativeColdRuntime *);
/* Select port 1's physical mouse or standard pad at an idle host boundary.
 * This changes the peripheral only. SDL motion is published by the frontend
 * after event pumping and consumed on the guest's serial reads. */
bool theron_v1_native_cold_runtime_set_mouse(TheronV1NativeColdRuntime *,bool enabled);
/* Add the live CD level to the CPU's supplied IRQ sample. The CPU owner
 * arbitrates the returned sample and executes the IRQ2 handler. */
TheronV1CpuIrqSample theron_v1_native_cold_runtime_cd_irq_sample(
    const TheronV1NativeColdRuntime *,TheronV1CpuIrqSample);

/* Call at the alternate $40FA boundary with live CPU/MPR state,
 * horizontal phase, hardware owners and fallback CD I/O. The caller
 * owns the initial CD transfer. The live $40FA instruction window must
 * match the authenticated bootstrap. Binding preserves all CD RAM.
 * No BIOS, timing phase, backup contents or CD loads are synthesized.
 * out must be fresh storage and remain at the same address. */
bool theron_v1_native_cold_runtime_bind(TheronV1NativeColdRuntime *out,
    const Theron_V1_BootProfile *profile,
    const TheronV1SceneColdBusStorage *storage,const uint8_t mpr[8],
    const TheronV1ColdCpu *cpu,TheronV1VdcDisplayClock *display,
    TheronV1VcePalettePorts *vce,uint8_t *vce_control,
    TheronV1AdpcmSchedule *audio,uint16_t phase,uint64_t completed_lines,
    TheronV1HostScanCallback scan,void *scan_context,
    TheronV1CpuClockSpeed speed,TheronColdServiceSpeed speed_changed,void *speed_context);

/* Begin at the live frame origin using the runtime's existing line,
 * display and palette owners. The original scan callback is forwarded.
 * Finish after FRAME and before next_frame. Abort discards staging only. */
bool theron_v1_native_cold_runtime_scanout_begin(TheronV1NativeColdRuntime *,
    const TheronV1HostScanout *);
bool theron_v1_native_cold_runtime_scanout_finish(TheronV1NativeColdRuntime *);
bool theron_v1_native_cold_runtime_scanout_abort(TheronV1NativeColdRuntime *);
bool theron_v1_native_cold_runtime_next_frame(TheronV1NativeColdRuntime *);

/* The ordinary launch can inspect media readiness without claiming a live
 * machine is bound. This never executes or changes game state. */
const char *theron_v1_native_cold_runtime_profile_status(const Theron_V1_BootProfile *profile);
#endif
