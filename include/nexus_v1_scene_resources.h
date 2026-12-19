#ifndef NEXUS_V1_SCENE_RESOURCES_H
#define NEXUS_V1_SCENE_RESOURCES_H
#include <stddef.h>
#include <stdint.h>

struct Nexus_V1_Engine;

/* Return the engine-owned, canonical DM.BIN bytes. The pointer remains valid
 * until engine shutdown. Failure returns NULL and sets size to zero. */
const uint8_t *nexus_v1_engine_scene_dm(struct Nexus_V1_Engine *engine,
    size_t *size);
#endif
