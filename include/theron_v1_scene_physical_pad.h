#ifndef THERON_V1_SCENE_PHYSICAL_PAD_H
#define THERON_V1_SCENE_PHYSICAL_PAD_H
#include "theron_v1_scene_cold_mapped_bus.h"

/* One standard two-button pad. Bits 0–7 are I, II, Select, Run,
 * Up, Right, Down, Left. The host may update held between CPU steps.
 * Unhandled physical accesses are passed to the optional fallback. */
typedef struct {
    uint8_t held, select;
    TheronColdBusReadOther read_fallback;
    TheronColdBusWriteOther write_fallback;
    void *fallback_context;
} TheronV1ScenePhysicalPad;
void theron_v1_scene_physical_pad_bind(TheronV1ScenePhysicalPad *,uint8_t held,
    TheronColdBusReadOther,TheronColdBusWriteOther,void *context);
bool theron_v1_scene_physical_pad_read(void *,uint32_t physical,uint8_t *);
bool theron_v1_scene_physical_pad_write(void *,uint32_t physical,uint8_t);
#endif
