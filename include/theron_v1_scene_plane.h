#ifndef THERON_V1_SCENE_PLANE_H
#define THERON_V1_SCENE_PLANE_H
#include "theron_v1_scene_descriptor.h"

typedef struct { uint32_t tag; bool jp; } TheronV1ScenePlaneSource;
typedef struct { uint8_t a,x,y,carry; uint16_t pc; } TheronV1ScenePlaneResult;
bool theron_v1_scene_plane_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePlaneSource *);
/* Execute the $CBF9 A=4 cursor scan called by direct dispatch. MPR6=$69,
 * binary arithmetic and live source mappings are required. The mapping
 * callback must immediately update the bus. This routine makes no VDC
 * writes. It updates $9E, $BE/$BF and $C0, and returns at $CB81.
 * CPU stack, interrupts and timing remain caller-owned. */
bool theron_v1_scene_plane_execute(const TheronV1ScenePlaneSource *,
    const TheronV1BitmapBlockBus *,TheronV1SceneMapMpr,uint8_t mpr6,
    bool decimal,TheronV1ScenePlaneResult *);
#endif
