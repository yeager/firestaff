#ifndef THERON_V1_NATIVE_SCENE_VDC_KERNEL_H
#define THERON_V1_NATIVE_SCENE_VDC_KERNEL_H
#include "theron_v1_scene_cold_host.h"
typedef struct { uint8_t kernel[0x38b],mask[0x3c]; uint32_t tag; }
    TheronV1NativeSceneVdcKernelSource;
bool theron_v1_native_scene_vdc_kernel_read(const uint8_t *,size_t,const char *,
    TheronV1NativeSceneVdcKernelSource *);
typedef enum {
    THERON_NATIVE_VDC_KERNEL_INVALID=-1,
    THERON_NATIVE_VDC_KERNEL_STEP,
    THERON_NATIVE_VDC_KERNEL_DONE
} TheronV1NativeVdcKernelResult;
/* Execute $C70D and the live patched plain/masked VDC kernel.
 * DONE stops at $C71A, before the partial-row and cursor continuation.
 * MPR0=$FF and live VDC read/write callbacks are required. */
TheronV1NativeVdcKernelResult theron_v1_native_scene_vdc_kernel_step(
    const TheronV1NativeSceneVdcKernelSource *,TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,unsigned *cycles);
#endif
