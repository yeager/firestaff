#include "theron_v1_scene_draw_cache_clear.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define CLEAR_TAG UINT32_C(0x44434331)

static bool check(const uint8_t *track,size_t size,const char *md5,size_t base,
    unsigned bank,unsigned address,const uint8_t *expected,size_t n)
{
    uint8_t bytes[64];
    return n<=sizeof bytes && scene_media_copy_user(track,size,md5,
        base+(bank-0x68u)*8192u+(address&8191u),bytes,n) &&
        !memcmp(bytes,expected,n);
}

bool theron_v1_scene_draw_cache_clear_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDrawCacheClearSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) ||
                      !strcmp(md5,THERON_TRACK02_MD5_US_ISO));
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    uint8_t gate[]={
        0x20,0x3a,0x45,0x04,0xa5,0xdb,0x85,0xbb,0xd0,0x06,0xad,
        0xf9,0x2d,0xf0,0x01,0x60,0xad,0xf6,0x2d,0x85,0xba,0x20,
        0xff,0x58,0xf0,0x17,0x73,0xf4,0x2d,0x36,0x20,0x02,0x00,
        0x20,0xe4,0x5b,0xc5,0xba,0xf0,0x09,0x8d,0xf6,0x2d,
        0xee,0x23,0x29,0x20,0x73,0x5c
    };
    uint8_t chain[]={0x20,0xba,0x5c,0x20,0xe4,0x5b};
    uint8_t clear[]={0xa0,0x0c,0x84,0x07,0xa9,0x08,0x20,0xfb,0x44,
                     0x20,0x20,0xb9,0x00,0x00,0x00,0xe0,0x10,0x60};
    static const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
    uint8_t surface_code[]={0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,
                            0x42,0x48,0x64,0xb3};
    uint8_t rect_code[]={0x73,0xa7,0x20,0x2c,0x2f,0x15,0x00,0x20,0x81,0x59};
    static const uint8_t upload[]={0xe3,0x62,0x20,0x02,0x00,0x20,0x00,0x58,0x60};
    if (us) {
        gate[1]=0x40; gate[11]=0xfa; gate[17]=0xf7; gate[22]=0x01;
        gate[23]=0x59; gate[27]=0xf5; gate[34]=0xe6; gate[41]=0xf7;
        gate[47]=0x75;
        chain[1]=0xbc; chain[4]=0xe6;
        clear[7]=0x01; clear[8]=0x45; clear[10]=0xa3;
        surface_code[9]=0x48; rect_code[3]=0x09; rect_code[8]=0x83;
    }
    if (!check(track,size,md5,base,0x6a,jp?0xdbfa:0xdc0d,gate,sizeof gate) ||
        !check(track,size,md5,base,0x68,jp?0x5c73:0x5c75,chain,sizeof chain) ||
        !check(track,size,md5,base,0x68,jp?0x5cba:0x5cbc,clear,sizeof clear) ||
        !check(track,size,md5,base,0x68,jp?0x44fb:0x4501,map,sizeof map) ||
        !check(track,size,md5,base,0x70,jp?0xb8c3:0xb946,surface_code,sizeof surface_code) ||
        !check(track,size,md5,base,0x70,jp?0xb920:0xb9a3,rect_code,sizeof rect_code) ||
        !check(track,size,md5,base,0x70,jp?0xb9fc:0xba7f,upload,sizeof upload))
        return false;
    TheronV1SceneDrawCacheClearSource result={0};
    result.jp=jp;
    size_t table=base+((jp?0x4842u:0x4848u)-0x4000u)+12u*8u;
    if (!scene_media_copy_user(track,size,md5,table,result.surface_0c,8u))
        return false;
    memcpy(result.rectangle,clear+12,5u);
    result.tag=CLEAR_TAG;
    *out=result;
    return true;
}

TheronV1SceneDrawCacheClearRoute theron_v1_scene_draw_cache_clear_to_vdc(
    const TheronV1SceneDrawCacheClearSource *source,Theron_V1_VdcDevice *device,
    uint8_t old_ba,uint8_t selector,uint8_t cached,uint8_t count,
    const uint8_t *live_surface,size_t surface_size,uint8_t base,bool decimal,
    TheronV1SceneDrawCacheClearResult *out)
{
    if (!source || source->tag!=CLEAR_TAG || !out) return THERON_DRAW_CACHE_INVALID;
    TheronV1SceneDrawCacheClearResult result={cached,count,0,0};
    if (old_ba==selector) {
        *out=result;
        return THERON_DRAW_CACHE_UNCHANGED_DC2B;
    }
    TheronV1RectSurface surface;
    if (!device || !live_surface || surface_size<8u ||
        memcmp(live_surface,source->surface_0c,8u) || base!=0x68u || decimal ||
        !theron_v1_rect_surface_decode(source->surface_0c,&surface) ||
        !theron_v1_rect_draw_to_vdc(device,&surface,source->rectangle))
        return THERON_DRAW_CACHE_INVALID;
    result.selector_2df6=selector;
    result.redraw_count_2923=(uint8_t)(count+1u);
    result.surface_07=0x0c; result.mpr5=0x70;
    *out=result;
    return THERON_DRAW_CACHE_CLEARED_5C76;
}
