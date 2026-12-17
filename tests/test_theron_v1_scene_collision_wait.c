#include "theron_v1_scene_collision_wait.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; bool fail; } Bank;
static bool view(void *opaque,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=opaque;
    if (b->fail || bank!=0x6b) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}
static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneCollisionWaitSource source={0};
    assert(theron_v1_scene_collision_wait_read(media,(size_t)len,md5,&source));
    Bank bank={0};
    size_t off=(jp?0x81800u:0x82000u)+3u*8192u;
    for (size_t i=0;i<sizeof bank.bytes;++i) {
        size_t pos=off+i;
        size_t physical=raw?(pos/2048u)*2352u+16u+pos%2048u:
                            pos-(jp?224u:225u)*2048u;
        assert(physical<(size_t)len); bank.bytes[i]=media[physical];
    }
    for (unsigned a=0;a<256;++a) {
        TheronV1SceneCollisionWait w={0};
        TheronV1SceneCollisionRegisters r={(uint8_t)a,0x33,0x44};
        assert(theron_v1_scene_collision_wait_begin(&source,jp?0xd18b:0xd199,r,&w)==
               THERON_COLLISION_WAIT_CALL_E042);
        assert(w.saved_a==a && w.phase==1);
        assert(theron_v1_scene_collision_wait_begin(&source,jp?0xd18b:0xd199,r,&w)==
               THERON_COLLISION_WAIT_INVALID);
        TheronV1SceneCollisionWaitResult out={0},saved=out;
        r=(TheronV1SceneCollisionRegisters){0x80,0x22,0x11};
        assert(theron_v1_scene_collision_wait_resume(&source,&w,r,false,view,&bank,&out)==
               THERON_COLLISION_WAIT_CALL_E045 && w.phase==2);
        for (unsigned poll=1;poll<256;poll+=37) {
            r.a=(uint8_t)poll;
            assert(theron_v1_scene_collision_wait_resume(&source,&w,r,false,view,&bank,&out)==
                   THERON_COLLISION_WAIT_CALL_E045);
            assert(!memcmp(&out,&saved,sizeof out));
        }
        r=(TheronV1SceneCollisionRegisters){0,0x99,0x55};
        bank.fail=true;
        assert(theron_v1_scene_collision_wait_resume(&source,&w,r,true,view,&bank,&out)==
               THERON_COLLISION_WAIT_INVALID && w.phase==2);
        bank.fail=false;
        assert(theron_v1_scene_collision_wait_resume(&source,&w,r,false,view,&bank,&out)==
               THERON_COLLISION_WAIT_INVALID && w.phase==2);
        assert(!memcmp(&out,&saved,sizeof out));
        assert(theron_v1_scene_collision_wait_resume(&source,&w,r,true,view,&bank,&out)==
               THERON_COLLISION_WAIT_JUMP_E03C);
        unsigned twice=a*2u;
        unsigned thrice=(uint8_t)twice+a+(twice>>8u);
        twice=(uint8_t)thrice*2u;
        uint8_t index=(uint8_t)((uint8_t)twice+a+(twice>>8u));
        const uint8_t *p=bank.bytes+(jp?0x102fu:0x103du)+index;
        assert(out.index==index && out.regs.x==index && out.regs.y==0x55 &&
            out.regs.a==p[4] && out.fa==p[0] && out.fb==p[1] &&
            out.f8==p[2] && out.f9==p[3] && out.ff==p[4] && !out.fe);
        assert(!w.phase && !w.source);
    }
    TheronV1SceneCollisionWaitSource old=source;
    media[(size_t)len/2u]^=1;
    assert(!theron_v1_scene_collision_wait_read(media,(size_t)len,md5,&source));
    assert(!memcmp(&source,&old,sizeof source));
    printf("wait %s: 256 saved A values and live bank table verified\n",jp?"JP":"US");
    free(media);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp,raw; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true,false},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false,true},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if (path) { check(path,cases[i].md5,cases[i].jp,cases[i].raw); ran=true; }
    }
    return ran?0:77;
}
