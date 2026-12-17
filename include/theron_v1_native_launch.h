#ifndef THERON_V1_NATIVE_LAUNCH_H
#define THERON_V1_NATIVE_LAUNCH_H
#include "theron_v1_native_cold_runtime.h"
#include "theron_v1_cd_drive.h"

typedef struct TheronV1NativeLaunch TheronV1NativeLaunch;

/* Bind the verified native $40FA handoff. The caller supplies the actual
 * completed bootstrap machine state, including CPU, MPR, RAM, display,
 * palette, audio and clock phase. These owners must remain live until close.
 * The launcher authenticates and owns copies of the disc data tracks and
 * owns the drive and runtime. It does not manufacture a power-on state or
 * perform the initial BIOS transfer. TOC is the resolved original disc TOC.
 * Track 19 is optional; when present its MD5 and region are validated.
 * Returns NULL on any failure. The supplied profile is needed during bind. */
TheronV1NativeLaunch *theron_v1_native_launch_handoff(
    const Theron_V1_BootProfile *profile,const uint8_t *track02,size_t size02,
    const uint8_t *track19,size_t size19,const char *md5_19,
    const TheronV1CdToc *toc,const TheronV1SceneColdBusStorage *storage,
    const uint8_t mpr[8],const TheronV1ColdCpu *cpu,TheronV1VdcDisplayClock *display,
    TheronV1VcePalettePorts *vce,uint8_t *vce_control,TheronV1AdpcmSchedule *audio,
    uint16_t phase,uint64_t completed_lines,TheronV1HostScanCallback scan,
    void *scan_context,TheronV1CpuClockSpeed speed,TheronColdServiceSpeed speed_changed,
    void *speed_context);

/* Borrowed stable-address owners. Use the startup controller until its
 * boundary, then the appropriate source continuation. Drive and clocks are
 * advanced through the runtime, never independently. */
TheronV1NativeColdRuntime *theron_v1_native_launch_runtime(TheronV1NativeLaunch *);
TheronV1CdDrive *theron_v1_native_launch_drive(TheronV1NativeLaunch *);
void theron_v1_native_launch_close(TheronV1NativeLaunch *);
#endif
