#ifndef THERON_V1_SCENE_SEED_ENTRY_H
#define THERON_V1_SCENE_SEED_ENTRY_H

#include "theron_v1_scene_startup_wait.h"

/* Architectural state at the bounded startup seed boundaries. Stack, cycles,
 * interrupt arbitration and the $4031 JSR are owned by the caller. */
typedef struct {
    uint16_t pc;
    uint8_t a, p;
} TheronV1SceneSeedCpu;

/* At the first $464A (US $4650) LDA, execute through STA $28B9.
 * The caller may deliver IRQs before the second LDA. Binary arithmetic and
 * the ordinary accumulator operation mode are required. */
bool theron_v1_scene_seed_entry_first(const TheronV1SceneStartupSource *,
    TheronV1SceneClock *, TheronV1SceneSeedCpu *);

/* At the second LDA, finish the seed, return to $4034, execute the two
 * STZ instructions and enter the $4190 call. The timer may have changed
 * since the first read. No IRQ is delivered by this projection. */
bool theron_v1_scene_seed_entry_to_4190(const TheronV1SceneStartupSource *,
    const TheronV1SceneVblankWaitSource *, TheronV1SceneClock *,
    TheronV1SceneSeedCpu *, TheronV1SceneStartupWait *,
    TheronV1SceneStartupWaitRam *);
#endif
