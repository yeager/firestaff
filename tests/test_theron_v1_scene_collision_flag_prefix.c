#include "theron_v1_scene_collision_flag_prefix.h"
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
    TheronV1SceneCollisionFlagSource source={0};
    assert(theron_v1_scene_collision_flag_read(media,(size_t)len,md5,&source));
    Bank bank={0};
    size_t off=(jp?0x81800u:0x82000u)+3u*8192u;
    for (size_t i=0;i<sizeof bank.bytes;++i) {
        size_t pos=off+i;
        size_t physical=raw?(pos/2048u)*2352u+16u+pos%2048u:
                            pos-(jp?224u:225u)*2048u;
        assert(physical<(size_t)len); bank.bytes[i]=media[physical];
    }
    static const uint8_t modes[]={0,1,2,255};
    static const uint8_t coords[]={0,1,127,255};
    unsigned routes[3]={0};
    for (unsigned a=0;a<256;++a)
    for (unsigned m=0;m<sizeof modes;++m)
    for (unsigned i=0;i<sizeof coords;++i)
    for (unsigned j=0;j<sizeof coords;++j)
    for (unsigned eq=0;eq<2;++eq) {
        TheronV1SceneCollisionFlagLive s={.a=(uint8_t)a,.x=coords[i],.y=coords[j],
            .mode_8a=modes[m],.byte_29=3,.byte_3e=eq?3:4,
            .party_40=127,.party_41=1,.zp_c4=0xad};
        TheronV1SceneCollisionFlagResult r={0};
        TheronV1SceneCollisionFlagRoute route=theron_v1_scene_collision_flag_prefix(
            &source,&s,true,view,&bank,&r);
        assert(route>=0 && route<=2); ++routes[route];
        assert(r.zp_8b==a && r.zp_8c==s.x && r.zp_8d==s.y && r.y==s.y);
        unsigned t=a*2u;
        t=(uint8_t)t+a+(t>>8u);
        t=(uint8_t)t*2u;
        t=(uint8_t)t+a+(t>>8u);
        uint8_t index=(uint8_t)t;
        if (s.mode_8a && !eq) {
            assert(route==THERON_COLLISION_FLAG_RETURN && r.a==3 &&
                   r.x==index && r.zp_c4==0xad && !r.call_address);
        } else if (s.mode_8a>=2) {
            assert(route==THERON_COLLISION_FLAG_CALL_479C && r.a==(uint8_t)(s.mode_8a-1u) &&
                   r.x==3 && r.zp_c4==0xad && r.call_address==(jp?0x479c:0x47a2));
        } else {
            unsigned dx=s.x>=127?s.x-127u:127u-s.x;
            unsigned dy=s.y>=1?s.y-1u:1u-s.y;
            uint8_t distance=(uint8_t)(dx+dy);
            uint8_t threshold=bank.bytes[(jp?0x1035u:0x1043u)+index];
            assert(r.x==index && r.zp_c4==dx);
            if (distance<threshold) {
                assert(route==THERON_COLLISION_FLAG_CALL_D18B && r.a==a &&
                    r.call_address==(jp?0xd18b:0xd199));
            } else assert(route==THERON_COLLISION_FLAG_RETURN &&
                          r.a==distance && !r.call_address);
        }
    }
    assert(routes[0] && routes[1] && routes[2]);
    TheronV1SceneCollisionFlagLive live={.a=0x12,.x=2,.y=3};
    TheronV1SceneCollisionFlagResult r={0},saved=r;
    assert(theron_v1_scene_collision_flag_prefix(&source,&live,false,view,&bank,&r)==
           THERON_COLLISION_FLAG_INVALID && !memcmp(&r,&saved,sizeof r));
    bank.fail=true;
    assert(theron_v1_scene_collision_flag_prefix(&source,&live,true,view,&bank,&r)==
           THERON_COLLISION_FLAG_INVALID && !memcmp(&r,&saved,sizeof r));
    TheronV1SceneCollisionFlagSource old=source;
    media[(size_t)len/2u]^=1;
    assert(!theron_v1_scene_collision_flag_read(media,(size_t)len,md5,&source));
    assert(!memcmp(&source,&old,sizeof source));
    printf("flag %s: return=%u call479C=%u callD18B=%u\n",
           jp?"JP":"US",routes[0],routes[1],routes[2]);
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
