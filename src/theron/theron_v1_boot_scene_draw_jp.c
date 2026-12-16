#include "theron_v1_boot_scene_draw_jp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool theron_v1_boot_scene_jp_load_font(Theron_V1_BootProfile *profile,
    const uint8_t *track,size_t size,const char *path)
{
    if (!profile || !profile->assets_verified || !path || !path[0] ||
        !memchr(profile->graphics_md5,0,sizeof profile->graphics_md5)) return false;
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    size_t n=THERON_V1_JP_SYSTEM_CARD_SIZE;
    uint8_t *card=malloc(n);
    bool complete=card && fread(card,1u,n,f)==n && fgetc(f)==EOF && !ferror(f);
    fclose(f);
    TheronV1SceneDrawJpOwned *result=complete?malloc(sizeof *result):NULL;
    bool ok=result && theron_v1_scene_draw_jp_owned_read(track,size,
        profile->graphics_md5,card,n,result);
    if (ok) profile->scene_draw_jp=*result;
    free(result);
    free(card);
    return ok;
}

TheronV1SceneDrawRecordRoute theron_v1_boot_scene_draw_record_jp(
    const Theron_V1_BootProfile *profile,uint8_t selector,const uint8_t *page4,
    size_t page4_size,uint8_t base,bool decimal,const uint8_t *surface,
    size_t surface_size,const TheronV1SceneDrawJpLive *live,Theron_V1_VdcDevice *d)
{
    if (!profile || !profile->assets_verified ||
        !memchr(profile->graphics_md5,0,sizeof profile->graphics_md5) ||
        !memchr(profile->scene_draw_jp.draw.track02_md5,0,
                sizeof profile->scene_draw_jp.draw.track02_md5) ||
        strcmp(profile->graphics_md5,profile->scene_draw_jp.draw.track02_md5))
        return THERON_DRAW_RECORD_INVALID;
    return theron_v1_scene_draw_jp_owned_record(&profile->scene_draw_jp,selector,
        page4,page4_size,base,decimal,surface,surface_size,live,d);
}
