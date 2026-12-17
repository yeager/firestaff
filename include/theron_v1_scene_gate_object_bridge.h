#ifndef THERON_V1_SCENE_GATE_OBJECT_BRIDGE_H
#define THERON_V1_SCENE_GATE_OBJECT_BRIDGE_H
#include "theron_v1_scene_gate_owner.h"
#include "theron_v1_scene_object_entry.h"

/* Enter the selected object draw after the caller has executed $5527 and
 * returned to $B025/$B0A8. The live gate and self-patched JSR must match.
 * The object entry owns the coordinate stores, $47 branch and renderer
 * setup. Non-object gates are unsupported. The gate remains pending until
 * the caller finishes drawing and invokes gate_owner_after_draw. */
TheronV1SceneObjectEntryAction theron_v1_scene_gate_object_bridge(
    const TheronV1SceneGateOwnerSource *,const TheronV1SceneGateOwner *,
    const TheronV1SceneObjectEntrySource *,const Theron_V1_World *,
    uint8_t *work_ram,size_t,const TheronV1BitmapBlockBus *,TheronV1SceneMapMpr,
    uint8_t mpr5,uint8_t mpr6,bool decimal,
    TheronV1SceneObjectEntry *,uint16_t *next_pc);
#endif
