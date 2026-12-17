#ifndef THERON_V1_NATIVE_STAGE2_HANDOFF_H
#define THERON_V1_NATIVE_STAGE2_HANDOFF_H
#include "theron_v1_native_cold_stage2.h"

/* Transfer ownership at the live $4002 boundary after the actual bootstrap.
 * The old clock must be drained, at an instruction boundary, and not between
 * frames. The caller has already arbitrated interrupts. raw_storage supplies
 * the original non-video I/O fallback and the identical backing memory.
 * The live CD drive, timer, ADPCM DMA and audio/display/palette owners are
 * preserved as borrowed owners. Keep them alive after handoff. On
 * success the old clock is disabled and the CPU/bus state moves into out.
 * Do not use the old CPU, bus or clock for execution after success.
 * The pad latch and held buttons are preserved in the new runtime.
 * out must have fresh stable storage. */
bool theron_v1_native_stage2_handoff(TheronV1NativeColdStage2 *out,
    const Theron_V1_BootProfile *profile,const TheronV1SceneColdMappedBus *bus,
    const TheronV1ColdCpu *cpu,const TheronV1SceneColdBusStorage *raw_storage,
    const TheronV1ScenePhysicalPad *pad,
    TheronV1HostAudioClockBridge *clock,TheronV1VcePalettePorts *vce,uint8_t *control,
    TheronColdServiceSpeed speed_changed,void *speed_context,
    TheronV1CpuClockSpeed speed);
#endif
