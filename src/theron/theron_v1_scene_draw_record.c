#include "theron_v1_scene_draw_record.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

#define RECORD_TAG UINT32_C(0x44525231)

bool theron_v1_scene_draw_record_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDrawRecordSource *out)
{
    TheronV1SceneDrawRecordSource result={0};
    uint8_t actual[64];
    uint8_t path[]={
        0x20,0xe4,0x5b,0xc9,0x40,0xd0,0x0f,0x20,0xfc,0x52,0x20,0x97,0x5d,
        0x73,0x8a,0x20,0xb7,0x5c,0x02,0x00,0x80,0x1f,
        0xa8,0xa9,0x0b,0x20,0xf1,0x44,0xb9,0xc5,0x94,0x85,0x8a,
        0xb9,0x1e,0x95,0x85,0x8b,0x20,0xdd,0x45,0x7a,0x45,
        0xa9,0xf3,0x8d,0xb7,0x5c,0xa9,0x27,0x8d,0xb8,0x5c,
        0xa9,0x0c,0xa2,0x80,0x20,0xe1,0x5d,0x20,0x93,0x5e
    };
    static const uint8_t setup[]={0x85,0x07,0x86,0x09,0x60};
    uint8_t render[]={0x20,0x81,0x59,0x43,0x20,0x48};
    if (!out || !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !theron_v1_scene_draw_dispatch_read(track,size,md5,&result.dispatch))
        return false;
    bool jp=scene_media_jp(md5);
    size_t base=jp ? 0x81800u : 0x82000u;
    if (!jp) {
        path[1]=0xe6; path[8]=0x01; path[9]=0x53; path[11]=0x99;
        path[16]=0xb9; path[26]=0xf7; path[29]=0x65; path[34]=0xbe; path[35]=0x94;
        path[39]=0xe3; path[41]=0x5c; path[46]=0xb9; path[51]=0xba;
        path[58]=0xe3; path[61]=0x60; render[1]=0x83;
    }
    if (!scene_media_copy_user(track,size,md5,base+(jp?0x1c76u:0x1c78u),
                                actual,sizeof path) ||
        memcmp(actual,path,sizeof path) ||
        !scene_media_copy_user(track,size,md5,base+(jp?0x1de1u:0x1de3u),
                                actual,sizeof setup) ||
        memcmp(actual,setup,sizeof setup) ||
        !scene_media_copy_user(track,size,md5,base+(jp?0x1e93u:0x1e60u),
                                actual,sizeof render) ||
        memcmp(actual,render,sizeof render))
        return false;
    result.tag=RECORD_TAG;
    result.jp=jp;
    *out=result;
    return true;
}

TheronV1SceneDrawRecordRoute theron_v1_scene_draw_record_prepare(
    const TheronV1SceneDrawRecordSource *source,uint8_t selector,
    const uint8_t *page4,size_t size,uint8_t base,bool decimal,uint8_t *scratch,
    size_t capacity,TheronV1SceneDrawRecordResult *out)
{
    const uint8_t *record;
    size_t length,written;
    if (!source || source->tag!=RECORD_TAG || !out || base!=0x68u || decimal)
        return THERON_DRAW_RECORD_INVALID;
    if (selector==0x40u) return THERON_DRAW_RECORD_SPECIAL_40;
    if (!page4 || size>8192u || selector>=THERON_SCENE_DRAW_DISPATCH_ENTRIES ||
        !theron_v1_scene_draw_dispatch_record(&source->dispatch,selector,&record,&length))
        return THERON_DRAW_RECORD_INVALID;
    size_t table=0x14c5u;
    /* Regional table addresses differ; retain the region in the tag source. */
    if (!source->jp) table=0x1465u;
    if (table+THERON_SCENE_DRAW_DISPATCH_ENTRIES+selector>=size)
        return THERON_DRAW_RECORD_INVALID;
    uint16_t pointer=(uint16_t)(page4[table+selector] |
        (uint16_t)page4[table+THERON_SCENE_DRAW_DISPATCH_ENTRIES+selector]<<8u);
    if (pointer!=source->dispatch.pointers[selector] || pointer<0x8000u ||
        pointer>=0xa000u || (size_t)(pointer-0x8000u)+length+1u>size ||
        memcmp(page4+(pointer-0x8000u),record,length+1u) ||
        !theron_v1_scene_draw_dispatch_copy(&source->dispatch,selector,scratch,
                                             capacity,&written))
        return THERON_DRAW_RECORD_INVALID;
    TheronV1SceneDrawRecordResult result={pointer,0x27f3u,0x73u,0x0cu,0x80u,
                                          source->jp?0x5e93u:0x5e60u,written};
    *out=result;
    return THERON_DRAW_RECORD_RENDER;
}
