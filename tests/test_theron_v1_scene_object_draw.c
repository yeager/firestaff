#include "theron_v1_scene_object_draw.h"
#include "theron_v1_track02.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t rd(void *ctx,uint16_t a) { return ((uint8_t *)ctx)[a]; }
static void wr(void *ctx,uint16_t a,uint8_t v) { ((uint8_t *)ctx)[a]=v; }

static void exercise(const TheronV1SceneObjectDrawSource *source)
{
    uint8_t mem[65536]={0};
    TheronV1BitmapBlockBus bus={.context=mem,.read=rd,.write=wr};
    for (unsigned a=0;a<256;++a) {
        TheronV1SceneObjectDraw state={0};
        uint8_t x=0,y=0,mpr=0x70;
        uint16_t pc=0;
        uint16_t caller=0xb2b3;
        uint16_t saved=(uint16_t)(0x2f80u+a);
        mem[0x2001]=(uint8_t)saved; mem[0x2002]=(uint8_t)(saved>>8);
        mem[caller+1]=0x53; mem[caller+2]=0x67;
        mem[0x272b]=(uint8_t)a;
        for (unsigned i=0;i<4;++i) {
            mem[0x2090+i]=(uint8_t)(a+i);
            mem[0x2897+i]=0;
        }
        assert(theron_v1_scene_object_draw_begin(source,&bus,caller,true,
            &state,&x,&y)==THERON_OBJECT_DRAW_INVALID);
        assert(theron_v1_scene_object_draw_begin(source,&bus,caller,false,
            &state,&x,&y)==THERON_OBJECT_DRAW_CALL_C39E);
        assert(x==0x53 && y==0x67 && mem[0x2003]==0xe2 && mem[0x2004]==0xc1);
        assert(mem[0x2001]==(uint8_t)caller && mem[0x2002]==(caller>>8));
        TheronV1SceneObjectDrawRoute route=theron_v1_scene_object_draw_after_clip(
            &bus,&state,(uint8_t)a,&mpr,&pc);
        if (a) {
            assert(route==THERON_OBJECT_DRAW_CALL_C515 && pc==0xc515);
            for (unsigned i=0;i<4;++i) assert(mem[0x2897+i]==(uint8_t)(a+i));
            mpr=0x83;
            assert(theron_v1_scene_object_draw_after_draw(&bus,&state,&mpr,&pc)==
                THERON_OBJECT_DRAW_RETURN);
            assert(mpr==0x70);
        } else {
            assert(route==THERON_OBJECT_DRAW_RETURN);
            for (unsigned i=0;i<4;++i) assert(mem[0x2897+i]==0);
        }
        assert(pc==(uint16_t)(caller+a));
        assert(mem[0x2001]==(uint8_t)saved && mem[0x2002]==(saved>>8));
        assert(mem[0x2003]==(uint8_t)pc && mem[0x2004]==(pc>>8));
        assert(mem[0x2727]==0 && mem[0x2720]==0 && mem[0x2721]==0 &&
               mem[0x271b]==0xff);
        assert(theron_v1_scene_object_draw_after_draw(&bus,&state,&mpr,&pc)==
            THERON_OBJECT_DRAW_INVALID);
    }
}

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n);
    if (!data || fread(data,1,(size_t)n,f)!=(size_t)n) return 1;
    fclose(f);
    TheronV1SceneObjectDrawSource source,save;
    assert(theron_v1_scene_object_draw_read(data,(size_t)n,md5,&source));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_object_draw_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source));
    exercise(&source);
    free(data);
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        if (run(paths[i],ids[i])) return 1;
        ++count;
    }
    if (!count) return 77;
    puts("PASS: source object draw entry and return");
    return 0;
}
