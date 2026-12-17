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
#endif
