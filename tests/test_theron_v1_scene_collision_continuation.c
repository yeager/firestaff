#include "theron_v1_scene_collision_continuation.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneCollisionContinuationSource src={0};
    assert(theron_v1_scene_collision_continuation_read(media,(size_t)len,md5,&src));
    assert(src.jp==jp);
    /* Controlled return bytes exercise each external-call boundary. */
    for (unsigned scenario=0;scenario<3;++scenario) {
        TheronV1SceneCollisionLive s={.b8=2,.b6=1,.dir_3f=3,.ba=2,.b9=3,
            .x40=4,.y41=5,.da=1,.zp8a=9,.zp8b=9,.ram27cc=0xff};
        TheronV1SceneCollisionContinuation c={0};
        TheronV1SceneCollisionCall call={0};
        assert(theron_v1_scene_collision_continue_begin(&src,&s,&c,false,&call)==
               THERON_COLLISION_CONT_INVALID && s.b8==2 && !c.phase);
        assert(theron_v1_scene_collision_continue_begin(&src,&s,&c,true,&call)==
               THERON_COLLISION_CONT_CALL);
        assert(s.b8==7 && call.address==(jp?0x591f:0x5932) &&
               call.a==3 && call.x==2 && call.y==3);
        assert(theron_v1_scene_collision_continue_resume(&src,&s,&c,7,&call)==
               THERON_COLLISION_CONT_CALL);
        assert(s.b3==7 && s.zp8a==1 && s.zp8b==0 &&
               call.address==0xd1b8 && call.a==7 && call.x==0x18 && call.y==2);
        s.ba=8; s.b9=9;
        assert(theron_v1_scene_collision_continue_resume(&src,&s,&c,
            scenario==2?1:0,&call)==THERON_COLLISION_CONT_CALL);
        assert(call.address==(jp?0x591f:0x5932) && call.a==0 &&
               call.x==8 && call.y==9);
        if (scenario==1) {
            assert(theron_v1_scene_collision_continue_resume(&src,&s,&c,6,&call)==
                   THERON_COLLISION_CONT_CALL);
            assert(call.address==0xd1b8 && call.a==6);
            assert(theron_v1_scene_collision_continue_resume(&src,&s,&c,2,&call)==
                   THERON_COLLISION_CONT_CALL);
            assert(s.b6==2);
        } else {
            TheronV1SceneCollisionContinuationRoute r=
                theron_v1_scene_collision_continue_resume(&src,&s,&c,7,&call);
            if (scenario==0) {
                assert(r==THERON_COLLISION_CONT_CEA4 && !c.phase && !s.b6);
                continue;
            }
            assert(r==THERON_COLLISION_CONT_CALL);
        }
        assert(call.address==(jp?0x5d62:0x5d64) && call.a==0x12 &&
               call.x==4 && call.y==5 && s.zp8a==0);
        TheronV1SceneCollisionLive wrong=s;
        assert(theron_v1_scene_collision_continue_resume(&src,&wrong,&c,0,&call)==
               THERON_COLLISION_CONT_INVALID);
        if (scenario==2) s.b6=0;
        assert(theron_v1_scene_collision_continue_resume(&src,&s,&c,1,&call)==
               (scenario==2?THERON_COLLISION_CONT_CEA4:THERON_COLLISION_CONT_CE9E));
        assert(!c.phase && !c.source && !c.live);
    }
    for (unsigned nonzero=0;nonzero<2;++nonzero) {
        TheronV1SceneCollisionLive s={.ba=2,.b9=3,.da=1,.ram27cc=0xff};
        TheronV1SceneCollisionContinuation c={0};
        TheronV1SceneCollisionCall call={0};
        assert(theron_v1_scene_collision_clear_begin(&src,&s,&c,&call)==
               THERON_COLLISION_CONT_CALL);
        assert(call.address==(jp?0x5d5c:0x5d5e) && call.a==0 &&
               call.x==2 && call.y==3);
        TheronV1SceneCollisionContinuationRoute r=
            theron_v1_scene_collision_continue_resume(&src,&s,&c,(uint8_t)nonzero,&call);
        if (nonzero) {
            assert(r==THERON_COLLISION_CONT_CALL && call.address==(jp?0x5da3:0x5da5) &&
                   call.a==255 && s.b6==1 && s.ram27cc==0);
            r=theron_v1_scene_collision_continue_resume(&src,&s,&c,0,&call);
        }
        assert(r==(nonzero?THERON_COLLISION_CONT_CE9E:THERON_COLLISION_CONT_CEA4));
    }
    TheronV1SceneCc88Queue q={.x_28fc={1,2,3,4},.y_2900={5,6,7,8},
        .value_2904={9,10,11,12},.read_2908=3,.write_2909=2,.base_00=0x68,.mpr3=0x6b};
    uint8_t zp=0xff;
    assert(!theron_v1_scene_collision_return(&src,0xcea4,&q,&zp) && zp==0xff);
    assert(theron_v1_scene_collision_return(&src,0xce9e,&q,&zp));
    assert(zp==0xfe && q.read_2908==0 && q.write_2909==1 &&
           q.x_28fc[0]==1 && q.y_2900[3]==8 && q.base_00==0x68 && q.mpr3==0x6b);
    for (unsigned i=0;i<4;++i) assert(!q.value_2904[i]);
    TheronV1SceneCollisionContinuationSource old=src;
    media[(size_t)len/2u]^=1;
    assert(!theron_v1_scene_collision_continuation_read(media,(size_t)len,md5,&src));
    assert(!memcmp(&src,&old,sizeof src));
    free(media);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if (path) { check(path,cases[i].md5,cases[i].jp); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated collision continuation and controlled call returns");
    return 0;
}
