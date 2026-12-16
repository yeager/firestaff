#ifndef THERON_V1_BOOT_SCENE_RUNTIME_H
#define THERON_V1_BOOT_SCENE_RUNTIME_H

#include "theron_v1_boot.h"
#include "theron_v1_display_frame.h"
#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_scene_clock_source.h"

/* Caller-owned live source shadows at the initial scene gate. Before begin,
 * fill the regional owner with the source values at that boundary, including
 * $2DF9. Begin writes the party's $3F direction and the bounded source stage.
 * The owner union is interpreted using the authenticated profile's region. */
typedef struct {
    union {
        TheronV1SceneStageOwnerJP jp;
        TheronV1SceneStageOwnerUS us;
    } owner;
    /* JP: initialize this from live $2D14..$2D83 before begin. */
    TheronV1SceneStageTextRamJP text_ram_jp;
    /* US: initialize from live $2D15..$2D84 before begin. */
    TheronV1SceneStageTextRamUS text_ram_us;
    uint8_t region;
    char track02_md5[33];
    int dungeon, level, x, y, direction; /* pose at the scene gate */
    int world_x, world_y, world_direction; /* native world snapshot */
} TheronV1BootSceneRuntime;

typedef struct {
    uint8_t first_timer_sample, second_timer_sample;
    uint16_t gate_seed;
    uint8_t override_267c[7];
    bool decimal_mode;
} TheronV1BootSceneGate;

/* Call at the original startup gate with live timer/RNG and $267C values.
 * Resolve $40/$41 from the current authenticated world. This only handles
 * the first allocation. Failure leaves runtime and receipt unchanged. */
bool theron_v1_boot_scene_begin(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1BootSceneGate *gate, TheronV1SceneRecordPayload *receipt);

/* Bind the first scene allocation to the live startup clock after the
 * source wait and timer clear. This bounded route requires the seeded RNG
 * to remain unchanged until the gate. The caller owns the live $267C bytes
 * and processor decimal flag. Failure leaves all state unchanged. */
bool theron_v1_boot_scene_begin_clock(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneClock *clock, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt);

/* Explicit source gate variant of the cold pose projection. The caller
 * owns the gate timing and live samples. */
bool theron_v1_boot_scene_begin_cold_at_gate(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1BootSceneGate *gate, TheronV1SceneRecordPayload *receipt);

/* At the cold initializer's first scene gate, use its authenticated
 * pre-teleport pose. The staged native world may already contain the
 * teleport result. Its pose is preserved and checked during publication.
 * The caller owns the source gate timing and must not use this for later
 * scene updates. */
bool theron_v1_boot_scene_begin_cold(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneClock *clock, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt);

/* At the source $C807/$C710 draw boundary, draw the initialized stage into
 * the caller's live VDC and publish at a stable display start. The caller
 * owns the selected stage, $2CFB and the remaining scratch
 * shadows. The world pose must still match the initialization. A failed
 * publication can leave successful VDC writes and draw shadows in place.
 * The ordinary boot render path presents the published viewport. */
bool theron_v1_boot_scene_publish(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, const TheronV1BootSceneRuntime *runtime,
    Theron_V1_Viewport *viewport, Theron_V1_VdcDevice *vdc,
    const TheronV1VcePalettePorts *vce,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction_2957, const uint8_t rows_2cfb[16]);

#endif
