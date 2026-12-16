#include "theron_v1_scene_idle_dispatch.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* JP/US share these authenticated code/data lookup bytes. */
static const uint8_t lookup[26]={
    0x0c,0xff,0x0b,0xa2,0x8a,0x86,0x89,0x71,0x88,0x5e,0x87,0x4b,0x05,
    0x40,0x12,0xff,0x11,0x88,0x10,0x76,0x0f,0x62,0x0e,0x4f,0x0d,0x3d
};

static void cases(void)
{
    TheronV1SceneIdleDispatchSource source={.ready=true,.jp=true};
    memcpy(source.lookup,lookup,sizeof lookup);
    for (unsigned db=0;db<2;db++)
    for (unsigned x=0;x<256;x++)
    for (unsigned y=0;y<256;y++)
    for (unsigned flag=0;flag<2;flag++)
    for (unsigned vis=0;vis<2;vis++) {
        TheronV1SceneIdleDispatchState s={
            .zp_db=db,.mode_290d=7,.repeat_2920=19,
            .sprite_x_2e7a=x,.sprite_y_2e3a=y,
            .sprite_flags_2eba=(uint8_t)(0xa0|flag),.visibility_2e1c=vis};
        TheronV1SceneIdleDispatchState e=s;
        if (!db) {
            e.mode_290d=0; e.repeat_2920=0;
            e.sprite_x_2e7a=x<46?46:x;
            if (flag || y>=222) {
                e.sprite_flags_2eba=0; e.sprite_y_2e3a=222;
            }
        } else if (!flag && y<222) {
            e.mode_290d=y<170?14:13;
        } else if (x==255) {
            e.mode_290d=255;
        } else {
            /* Execute the descending threshold search from X=$18. */
            unsigned index=24;
            while (x>=lookup[index+1]) index-=2;
            uint8_t value=lookup[index];
            e.mode_290d=(value&0x80)?(vis?(value&0x7f):6):value;
        }
        assert(theron_v1_scene_idle_dispatch(&source,&s)==
            (db?THERON_IDLE_DISPATCH_SEARCH:THERON_IDLE_DISPATCH_RETURN));
        assert(!memcmp(&s,&e,sizeof s));
    }
    TheronV1SceneIdleDispatchState s={0}, before=s;
    assert(theron_v1_scene_idle_dispatch(NULL,&s)==THERON_IDLE_DISPATCH_INVALID);
    assert(!memcmp(&s,&before,sizeof s));
}

static void media(const char *env,const char *md5,bool jp)
{
    const char *path=getenv(env);
    if (!path) return;
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END)); long length=ftell(f); assert(length>0);
    rewind(f);
    uint8_t *bytes=malloc((size_t)length); assert(bytes);
    assert(fread(bytes,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1SceneIdleDispatchSource s={0};
    assert(theron_v1_scene_idle_dispatch_read(bytes,(size_t)length,md5,&s));
    assert(s.ready && s.jp==jp && !memcmp(s.lookup,lookup,sizeof lookup));
    bytes[(size_t)length/2]^=1;
    assert(!theron_v1_scene_idle_dispatch_read(bytes,(size_t)length,md5,&s));
    free(bytes);
}

int main(void)
{
    cases();
    if (!getenv("FIRESTAFF_THERON_TRACK02_JP_RAW") &&
        !getenv("FIRESTAFF_THERON_TRACK02_JP_ISO") &&
        !getenv("FIRESTAFF_THERON_TRACK02_US_RAW") &&
        !getenv("FIRESTAFF_THERON_TRACK02_US_ISO")) {
        puts("SKIP: authenticated Theron media required");
        return 77;
    }
    media("FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true);
    media("FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true);
    media("FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false);
    media("FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false);
    puts("PASS: bounded Theron idle dispatch");
    return 0;
}
