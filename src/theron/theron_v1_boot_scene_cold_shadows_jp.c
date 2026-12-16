#include "theron_v1_boot_scene_cold_shadows_jp.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define COLD_SHADOW_TAG UINT32_C(0x43534831)

static bool check(const uint8_t *track,size_t size,const char *md5,
    unsigned bank,unsigned address,const uint8_t *code,size_t n)
{
    uint8_t actual[32];
    size_t off=0x81800u+(bank-0x68u)*8192u+(address&8191u);
    return n<=sizeof actual && scene_media_copy_user(track,size,md5,off,actual,n) &&
        !memcmp(actual,code,n);
}

bool theron_v1_scene_cold_shadows_read_jp(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneColdShadowsSource *out)
{
    static const uint8_t start[]={0xa9,0xff,0x8d,0x2c,0x2e,0x8d,0x39,0x2e};
    static const uint8_t stage[]={0xa6,0xbb,0x62,0x9d,0x57,0x29,0x9d,0xfb,
        0x2c,0xa5,0x3f,0x9d,0x43,0x29};
    static const uint8_t draw[]={0xa6,0xbb,0x8e,0x39,0x2e,0xa6,0xbb,0x20,
        0x10,0xc7,0xae,0x39,0x2e,0xbd,0x57,0x29,0x20,0x1e,0xc8,0x20,0x5d,
        0xc8,0x60};
    static const uint8_t rows[]={0xa6,0xbb,0xa5,0xba,0xc9,0x04,0xb0,0x1f,
        0x20,0x8d,0x5b,0xb9,0xfb,0x2c,0xf0,0x17};
    if (!out || !scene_media_jp(md5) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !check(track,size,md5,0x68,0x4195,start,sizeof start) ||
        !check(track,size,md5,0x6e,0xd4ae,stage,sizeof stage) ||
        !check(track,size,md5,0x6b,0xc807,draw,sizeof draw) ||
        !check(track,size,md5,0x6b,0xc87e,rows,sizeof rows)) return false;
    out->tag=COLD_SHADOW_TAG;
    return true;
}

bool theron_v1_scene_cold_shadows_start_jp(
    const TheronV1SceneColdShadowsSource *source,TheronV1SceneColdShadows *s)
{
    if (!source || source->tag!=COLD_SHADOW_TAG || !s) return false;
    s->previous_stage=0xff;
    return true;
}

bool theron_v1_scene_cold_shadows_stage_jp(
    const TheronV1SceneColdShadowsSource *source,TheronV1SceneColdShadows *s,
    uint8_t stage)
{
    if (!source || source->tag!=COLD_SHADOW_TAG || !s || stage>=4u) return false;
    s->direction[stage]=0;
    s->rows[stage]=0;
    return true;
}

bool theron_v1_boot_scene_cold_draw_jp(
    const TheronV1SceneColdShadowsSource *source,const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,const TheronV1BootSceneRuntime *runtime,
    Theron_V1_VdcDevice *vdc,TheronV1SceneColdShadows *s,uint8_t flags[6],
    uint8_t mode,uint8_t selected_bb)
{
    if (!source || source->tag!=COLD_SHADOW_TAG || !s || !flags ||
        s->previous_stage!=0xffu || s->direction[0] || s->rows[0]) return false;
    return theron_v1_boot_scene_draw_c807_jp(profile,world,runtime,vdc,mode,selected_bb,
            &s->previous_stage,flags,s->direction[0],s->rows);
}
