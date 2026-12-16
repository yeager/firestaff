#include "theron_v1_scene_direction_special.h"
#include "theron_v1_scene_media_internal.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static int run(const char *kind,const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneDirectionSpecialSource source;
    assert(theron_v1_scene_direction_special_read(track,(size_t)length,md5,&source));
    uint8_t table[14];
    size_t base=(source.jp?0x81800u:0x82000u)+3u*8192u;
    assert(scene_media_copy_user(track,(size_t)length,md5,
        base+((source.jp?0xd5a7u:0xd5b5u)&8191u),table,sizeof table));
    free(track);
    static const uint8_t visibility[]={0,1,0x80,0xff};
    for (unsigned x=0;x<256;++x) {
        for (size_t v=0;v<sizeof visibility;++v) {
            TheronV1SceneDirectionSpecialResult r;
            assert(theron_v1_scene_direction_special(&source,table,sizeof table,
                (uint8_t)x,visibility[v],&r));
            unsigned reg=x==255?12:x<0x40?12:x<0x4b?10:x<0x5e?8:
                x<0x71?6:x<0x86?4:x<0xa2?2:0;
            bool read=x>=0x40 && x<0x86;
            unsigned a=x==255?255:reg==12?5:reg==2?11:reg==0?12:
                visibility[v]?12-reg/2:6;
            assert(r.x==reg && r.a==a && r.read_visibility==read);
            assert(r.y==(read?visibility[v]:2));
            assert(r.n==(read && (visibility[v]&0x80u)!=0));
            assert(r.z==(x==255) && r.c==(x==255));
        }
    }
    TheronV1SceneDirectionSpecialResult r={.a=123};
    assert(!theron_v1_scene_direction_special(&source,table,13,0,0,&r) && r.a==123);
    table[0]^=1;
    assert(!theron_v1_scene_direction_special(&source,table,sizeof table,0,0,&r) && r.a==123);
    printf("PASS: %s authenticated special direction setup\n",kind);
    return 0;
}

int main(void)
{
    static const struct { const char *kind,*env,*md5; } variants[]={
        {"jp-bin","FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"jp-iso","FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"us-bin","FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"us-iso","FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (path) {
            int result=run(variants[i].kind,path,variants[i].md5);
            if (result) return result;
            ran=true;
        }
    }
    return ran?0:77;
}
