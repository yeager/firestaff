#include "theron_v1_scene_selector_world.h"
#include "theron_v1_scene_world_source_internal.h"
#include <string.h>

#define SELECTOR_WORLD_TAG UINT32_C(0x53574c31)

bool theron_v1_scene_selector_world_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneSelectorWorldSource *out)
{
    TheronV1SceneSelectorWorldSource r={0};
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_scene_palette_selector_read(track,size,md5,&r.selector)) return false;
    memcpy(r.track02_md5,md5,33u);
    r.tag=SELECTOR_WORLD_TAG;
    *out=r;
    return true;
}

TheronV1ScenePaletteDirectionRoute theron_v1_scene_selector_world_prefix(
    const TheronV1SceneSelectorWorldSource *source,const Theron_V1_World *world,
    uint8_t x,uint8_t base,const TheronV1ScenePaletteBank *bank,
    TheronV1SceneDirectionPrefix *state)
{
    if (!source || source->tag!=SELECTOR_WORLD_TAG || !world || !state ||
        x>3u || !theron_scene_world_source_matches(world,source->track02_md5) ||
        world->current_dungeon<1 || world->current_dungeon>THERON_DUNGEON_COUNT ||
        world->current_level<0 || world->current_level>=THERON_MAX_LEVELS_PER_DUNGEON)
        return THERON_PALETTE_DIRECTION_INVALID;
    int d=world->current_dungeon-1,l=world->current_level;
    const Theron_V1_Level *map=&world->levels[d][l];
    if (!world->level_loaded[d][l] || !map->source_header_verified ||
        map->width<=0 || map->height<=0 || map->width>255 || map->height>255)
        return THERON_PALETTE_DIRECTION_INVALID;
    if (x!=state->direction_29 && (!bank || !bank->bytes || bank->size>8192u ||
        bank->bank!=(uint8_t)(base+12u))) return THERON_PALETTE_DIRECTION_INVALID;
    TheronV1SceneDirectionPrefix next=*state;
    TheronV1ScenePaletteDirectionRoute route=theron_v1_scene_direction_prefix(
        &source->selector,x,base,bank,&next);
    if (route==THERON_PALETTE_DIRECTION_INVALID || next.extent_2d!=map->width ||
        next.extent_2e!=map->height) return THERON_PALETTE_DIRECTION_INVALID;
    *state=next;
    return route;
}
