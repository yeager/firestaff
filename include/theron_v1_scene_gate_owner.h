#ifndef THERON_V1_SCENE_GATE_OWNER_H
#define THERON_V1_SCENE_GATE_OWNER_H
#include "theron_v1_scene_draw_gates.h"
#include "theron_v1_bitmap_blocks.h"

typedef struct {
    TheronV1SceneDrawGateSource gates;
    bool jp;
    uint32_t tag;
} TheronV1SceneGateOwnerSource;

typedef struct {
    uint16_t saved_pointer, raw_return;
    unsigned index;
    bool pending;
    TheronV1SceneDrawGate gate;
} TheronV1SceneGateOwner;

typedef enum {
    THERON_GATE_OWNER_INVALID=-1,
    THERON_GATE_OWNER_SETUP,
    THERON_GATE_OWNER_END
} TheronV1SceneGateOwnerAction;

bool theron_v1_scene_gate_owner_read(const uint8_t *,size_t,const char *,
    TheronV1SceneGateOwnerSource *);

/* Execute $A1DF/$A1ED inline gate dispatch through $B022/$B0A5, before
 * $5527/$5529. Work RAM aliases bus MPR1 ($2000..$3FFF). MPR2=$68,
 * MPR5=$70 and MPR6=$69 must be live. $40/$41/$3F must match the world
 * pose. The caller owns $5527, the selected draw entry and CPU timing.
 * On SETUP, state identifies the pending gate. END has scanned all gates.
 * The state must be zero initialized before the first call. */
TheronV1SceneGateOwnerAction theron_v1_scene_gate_owner_begin(
    const TheronV1SceneGateOwnerSource *,unsigned cursor,
    const Theron_V1_World *,uint8_t *work_ram,size_t,
    const TheronV1BitmapBlockBus *,uint8_t mpr2,uint8_t mpr5,uint8_t mpr6,
    bool decimal,TheronV1SceneGateOwner *,uint16_t *next_pc);

/* After the selected draw entry returns to $B028/$B0AB, execute
 * $59A3's pointer advance and restore. Resume begin at the returned cursor.
 * The caller must preserve the live work RAM and restore $01/$02 to the
 * raw gate return as the source callee does. */
bool theron_v1_scene_gate_owner_after_draw(TheronV1SceneGateOwner *,
    uint8_t *work_ram,size_t,unsigned *cursor,uint16_t *next_pc);
#endif
