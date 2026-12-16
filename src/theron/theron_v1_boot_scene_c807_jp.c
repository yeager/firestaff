#include "theron_v1_boot_scene_c807_jp.h"
#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_track02.h"
#include <string.h>

bool theron_v1_boot_scene_draw_c807_jp(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,const TheronV1BootSceneRuntime *runtime,
    Theron_V1_VdcDevice *vdc,uint8_t mode,uint8_t selected_bb,
    uint8_t *previous_stage,uint8_t neighbor_flags[6],uint8_t direction_2957,
    const uint8_t rows_2cfb[16])
{
    if (!profile || !world || !runtime || !vdc || !previous_stage ||
        !neighbor_flags || !rows_2cfb || mode!=1u || selected_bb!=0u ||
        *previous_stage!=0xffu || direction_2957>=4u || rows_2cfb[0] ||
        !profile->assets_verified || !profile->scene_assets.ready ||
        !profile->compact_font.ready || !profile->scene_stage_text_source.ready ||
        !memchr(profile->graphics_md5,0,sizeof profile->graphics_md5) ||
        !memchr(profile->scene_assets.track02_md5,0,sizeof profile->scene_assets.track02_md5) ||
        !memchr(runtime->track02_md5,0,sizeof runtime->track02_md5) ||
        (strcmp(profile->graphics_md5,THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(profile->graphics_md5,THERON_TRACK02_MD5_JP_ISO)) ||
        strcmp(profile->graphics_md5,profile->scene_assets.track02_md5) ||
        strcmp(profile->graphics_md5,runtime->track02_md5) || runtime->region!=1u ||
        world->current_dungeon!=runtime->dungeon || world->current_level!=runtime->level ||
        world->party.leader_x!=runtime->world_x || world->party.leader_y!=runtime->world_y ||
        world->party.leader_dir!=runtime->world_direction)
        return false;
    const TheronV1SceneStageOwnerJP *owner=&runtime->owner.jp;
    if (owner->enabled!=1u || owner->busy || owner->active_count!=1u ||
        owner->slots[0].flags!=4u ||
        !(owner->slots[0].bound_2977 | owner->slots[0].bound_297b))
        return false;
    /* $C807 commits $BB to $2E39 inside the draw. $CE55 has not
     * updated the stage flag yet. The live $2957 byte is independent. */
    return theron_v1_scene_initial_draw_with_ram_jp(vdc,&profile->scene_assets,
        &profile->compact_font,&profile->scene_stage_text_source,&runtime->text_ram_jp,
        owner->slots,owner->active_count,previous_stage,selected_bb,neighbor_flags,
        direction_2957,rows_2cfb);
}
