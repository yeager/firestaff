#include "theron_v1_scene_pose_lookup_world.h"
#include "theron_v1_scene_world_source_internal.h"

#include <string.h>

#define WORLD_LOOKUP_TAG UINT32_C(0x50574c31)

bool theron_v1_scene_pose_lookup_world_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1ScenePoseLookupWorldSource *out)
{
    TheronV1ScenePoseLookupWorldSource result={0};
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_scene_pose_lookup_read(track,size,md5,&result.lookup)) return false;
    memcpy(result.track02_md5,md5,33u);
    result.tag=WORLD_LOOKUP_TAG; *out=result;
    return true;
}

bool theron_v1_scene_pose_lookup_world(const TheronV1ScenePoseLookupWorldSource *source,
    const Theron_V1_World *world,const char *world_md5,int dungeon,int level,
    int x,int y,TheronV1SceneGroundBankView view,void *ctx,TheronV1ScenePoseLookup *out)
{
    TheronV1ScenePoseLookup result;
    uint16_t initial_ref,initial_ordinal;
    uint8_t column[THERON_MAX_MAP_SIZE];
    if (!source || source->tag!=WORLD_LOOKUP_TAG || !world || !world_md5 || !out ||
        !memchr(source->track02_md5,0,sizeof source->track02_md5) ||
        strcmp(source->track02_md5,world_md5) ||
        !theron_scene_world_source_matches(world,source->track02_md5) ||
        dungeon<1 || dungeon>THERON_DUNGEON_COUNT ||
        level<0 || level>=THERON_MAX_LEVELS_PER_DUNGEON ||
        world->source_square_state_count>THERON_MAX_SOURCE_SQUARE_STATES ||
        !theron_v1_world_initial_ground_ref(world,dungeon,level,x,y,
                                            &initial_ref,&initial_ordinal) ||
        initial_ordinal==UINT16_MAX) return false;
    unsigned slot=(unsigned)dungeon-1u;
    const Theron_V1_Level *map=&world->levels[slot][level];
    if ((map->source_cumulative_column_items&1u) ||
        map->width<=0 || map->height<=0 ||
        map->width>THERON_MAX_MAP_SIZE || map->height>THERON_MAX_MAP_SIZE ||
        x<0 || x>=map->width || y<0 || y>=map->height) return false;
    unsigned ci=map->source_cumulative_column_items/2u+(unsigned)x;
    if (ci>=world->source_column_thing_count_total[slot] || ci>=256u) return false;
    for (int row=0;row<map->height;++row) {
        if (!theron_v1_world_track02_runtime_tile(world,dungeon,level,x,row,&column[row]) ||
            ((column[row]^map->source_tiles[row][x])&0x10u)) return false;
    }
    if (!theron_v1_scene_pose_lookup(&source->lookup,0x68u,(uint8_t)x,(uint8_t)y,
            (uint8_t)map->width,(uint8_t)map->height,column,(size_t)map->height,
            world->source_initial_ground_columns[slot][ci],view,ctx,&result) ||
        result.ordinal!=initial_ordinal || result.handle!=initial_ref) return false;
    *out=result;
    return true;
}

TheronV1ScenePoseLoopRoute theron_v1_scene_pose_world_step(
    const TheronV1ScenePoseLookupWorldSource *source,const Theron_V1_World *world,
    const char *world_md5,int dungeon,int level,int x,int y,uint8_t ad,uint8_t b3,
    uint8_t base,uint16_t counter,const TheronV1SceneRecordPoseState *before,
    TheronV1SceneGroundBankView view,void *ctx,TheronV1ScenePoseWorldStep *out)
{
    TheronV1ScenePoseWorldStep result={0};
    if (!source || source->tag!=WORLD_LOOKUP_TAG || !world || !world_md5 || !out ||
        !memchr(source->track02_md5,0,sizeof source->track02_md5) ||
        strcmp(source->track02_md5,world_md5) ||
        world->source_square_state_count>THERON_MAX_SOURCE_SQUARE_STATES ||
        !theron_scene_world_source_matches(world,source->track02_md5) ||
        !theron_v1_world_track02_runtime_tile(world,dungeon,level,x,y,&result.tile))
        return THERON_POSE_LOOP_INVALID;
    TheronV1ScenePoseLoopRoute route=
        theron_v1_scene_pose_loop_tile(&source->lookup.loop,result.tile);
    if (route==THERON_POSE_LOOP_LOOKUP_502F) {
        if (!theron_v1_scene_pose_lookup_world(source,world,world_md5,dungeon,level,x,y,
                                               view,ctx,&result.lookup))
            return THERON_POSE_LOOP_INVALID;
        route=theron_v1_scene_pose_loop_after_lookup(&source->lookup.loop,result.tile,
            ad,b3,base,result.lookup.handle,counter,before,view,ctx,&result.descriptor);
    }
    if (route!=THERON_POSE_LOOP_INVALID) *out=result;
    return route;
}
