#include "theron_v1_boot_scene_cold_shadows_us.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_track02.h"
#include <string.h>

#define US_SHADOW_TAG UINT32_C(0x43534832)

static bool check_us(const uint8_t *track,size_t size,const char *md5,
    unsigned bank,unsigned address,const uint8_t *code,size_t n)
{
    uint8_t actual[32];
    size_t off=0x82000u+(bank-0x68u)*8192u+(address&8191u);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,off,actual,n) &&
        !memcmp(actual,code,n);
}

bool theron_v1_scene_cold_shadows_read_us(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneColdShadowsSource *out)
{
    static const uint8_t start[]={0xa9,0xff,0x8d,0x2d,0x2e,0x8d,0x3a,0x2e};
    static const uint8_t stage[]={0xa6,0xbb,0x62,0x9d,0x58,0x29,0x9d,0xfc,
        0x2c,0xa5,0x3f,0x9d,0x44,0x29};
    static const uint8_t draw[]={0xa6,0xbb,0x8e,0x3a,0x2e,0xa6,0xbb,0x20,
        0x1e,0xc7,0xae,0x3a,0x2e,0xbd,0x58,0x29,0x20,0x2c,0xc8,0x20,0x6b,0xc8,0x60};
    static const uint8_t rows[]={0xa6,0xbb,0xa5,0xba,0xc9,0x04,0xb0,0x1f,
        0x20,0x8f,0x5b,0xb9,0xfc,0x2c,0xf0,0x17,0x8d,0xb4,0xc8,0x20,0x60,0x5e};
    if (!out || !md5 || (strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
        strcmp(md5,THERON_TRACK02_MD5_US_ISO)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !check_us(track,size,md5,0x68,0x4195,start,sizeof start) ||
        !check_us(track,size,md5,0x6e,0xd4ae,stage,sizeof stage) ||
        !check_us(track,size,md5,0x6b,0xc815,draw,sizeof draw) ||
        !check_us(track,size,md5,0x6b,0xc88c,rows,sizeof rows)) return false;
    out->tag=US_SHADOW_TAG;
    return true;
}

bool theron_v1_scene_cold_shadows_start_us(const TheronV1SceneColdShadowsSource *source,
    TheronV1SceneColdShadows *s)
{
    if (!source || source->tag!=US_SHADOW_TAG || !s) return false;
    s->previous_stage=0xff;
    return true;
}

bool theron_v1_scene_cold_shadows_stage_us(const TheronV1SceneColdShadowsSource *source,
    TheronV1SceneColdShadows *s,uint8_t stage)
{
    if (!source || source->tag!=US_SHADOW_TAG || !s || stage>=4u) return false;
    s->direction[stage]=0;
    s->rows[stage]=0;
    return true;
}

bool theron_v1_boot_scene_cold_draw_us(const TheronV1SceneColdShadowsSource *source,
    const Theron_V1_BootProfile *p,const Theron_V1_World *w,
    const TheronV1BootSceneRuntime *r,Theron_V1_VdcDevice *vdc,
    TheronV1SceneColdShadows *s,uint8_t flags[6],uint8_t mode,uint8_t selected_bb)
{
    if (!source || source->tag!=US_SHADOW_TAG || !p || !w || !r || !vdc ||
        !s || !flags || mode!=1u || selected_bb || s->previous_stage!=0xffu ||
        s->direction[0] || s->rows[0] || !p->assets_verified ||
        !p->scene_assets.ready || !p->compact_font.ready || !p->scene_stage_text_source.ready ||
        !memchr(p->graphics_md5,0,sizeof p->graphics_md5) ||
        !memchr(p->scene_assets.track02_md5,0,sizeof p->scene_assets.track02_md5) ||
        !memchr(r->track02_md5,0,sizeof r->track02_md5) ||
        (strcmp(p->graphics_md5,THERON_TRACK02_MD5_US_BIN) &&
         strcmp(p->graphics_md5,THERON_TRACK02_MD5_US_ISO)) ||
        strcmp(p->graphics_md5,p->scene_assets.track02_md5) ||
        strcmp(p->graphics_md5,r->track02_md5) || r->region!=2u ||
        w->current_dungeon!=r->dungeon || w->current_level!=r->level ||
        w->party.leader_x!=r->world_x || w->party.leader_y!=r->world_y ||
        w->party.leader_dir!=r->world_direction) return false;
    const TheronV1SceneStageOwnerUS *owner=&r->owner.us;
    if (owner->enabled!=1u || owner->busy || owner->active_count!=1u ||
        owner->slots[0].flags!=4u || !(owner->slots[0].bound_2977|owner->slots[0].bound_297b))
        return false;
    return theron_v1_scene_initial_draw_with_ram_us(vdc,&p->scene_assets,&p->compact_font,
        &p->scene_stage_text_source,&r->text_ram_us,owner->slots,owner->active_count,
        &s->previous_stage,selected_bb,flags,s->direction[0],s->rows);
}
