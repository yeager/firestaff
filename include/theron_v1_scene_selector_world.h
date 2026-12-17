#ifndef THERON_V1_SCENE_SELECTOR_WORLD_H
#define THERON_V1_SCENE_SELECTOR_WORLD_H

#include "theron_v1_scene_palette_selector.h"
#include "theron_v1_world.h"

typedef struct {
    TheronV1ScenePaletteSelectorSource selector;
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneSelectorWorldSource;

bool theron_v1_scene_selector_world_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneSelectorWorldSource *out);

/* Bounded $4F6E/$4F73 producer. caller_x is the actual incoming X,
 * not the party facing. $00 is bank_base. For a changed index, bank
 * is the live MPR3 window after $00+$0C is mapped. For an unchanged
 * index no bank access occurs. This world-bound subset requires the
 * resulting extents to match the currently loaded world header.
 * On failure state is unchanged. Caller owns X and other CPU effects. */
TheronV1ScenePaletteDirectionRoute theron_v1_scene_selector_world_prefix(
    const TheronV1SceneSelectorWorldSource *source,const Theron_V1_World *world,
    uint8_t caller_x,uint8_t bank_base,const TheronV1ScenePaletteBank *bank,
    TheronV1SceneDirectionPrefix *state);

#endif
