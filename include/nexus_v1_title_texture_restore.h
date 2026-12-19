#ifndef NEXUS_V1_TITLE_TEXTURE_RESTORE_H
#define NEXUS_V1_TITLE_TEXTURE_RESTORE_H

#include "nexus_v1_scene_texture_resources.h"

/* Restore the title's entire texture bank from the verified Japanese source
 * and same-scene hardware state. The caller establishes the capture boundary.
 * Every descriptor and uploaded image and palette must match. The returned
 * resources belong to the caller. Failure returns NULL. */
Nexus_V1_SceneTextureResources *nexus_v1_title_texture_restore(
    const uint8_t *dgn, size_t dgn_size, const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    const uint8_t *vram, size_t vram_size);

#endif
