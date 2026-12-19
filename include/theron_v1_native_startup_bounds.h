#ifndef THERON_V1_NATIVE_STARTUP_BOUNDS_H
#define THERON_V1_NATIVE_STARTUP_BOUNDS_H
#include "theron_v1_scene_cold_host.h"

typedef struct {
    uint8_t code[0x6f],call[3];
    bool jp;
    uint32_t tag;
} TheronV1NativeStartupBoundsSource;

bool theron_v1_native_startup_bounds_read(const uint8_t *,size_t,const char *,
    TheronV1NativeStartupBoundsSource *);
/* Execute the live $4245/$4248 bounds update through its RTS. The caller
 * supplies the JSR frame and owns IRQ arbitration and clock advancement. */
bool theron_v1_native_startup_bounds_step(const TheronV1NativeStartupBoundsSource *,
    TheronV1SceneColdMappedBus *,TheronV1ColdCpu *,unsigned *);
#endif
