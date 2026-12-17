#include "theron_v1_scene_collision_probe.h"
#include "theron_v1_track02_dungeon_map.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t *ud; size_t size,base; } Media;
static bool view(void *opaque,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Media *m=opaque;
    if (bank<0x68) return false;
    size_t off=m->base+(size_t)(bank-0x68u)*8192u;
    if (off>m->size || 8192u>m->size-off) return false;
    *out=(TheronV1SceneGroundBank){bank,m->ud+off,8192};
    return true;
}

/* Independent source-table walk of the original media. */
static bool oracle(const Media *m,bool jp,TheronV1SceneCollisionProbeLive start,
    TheronV1SceneCollisionProbeResult *out)
{
    TheronV1SceneCollisionProbeResult r={.live=start};
    const uint8_t *tables=m->ud+m->base+12u*8192u+(jp?0x9e3u:0x9b7u);
    uint16_t visited[64];
    for (;;) {
        uint16_t h=r.live.handle_0036;
        if (h==0xfffeu) { r.returned_a=0; *out=r; return true; }
        unsigned type=(h>>10)&15u;
        if (type==4u) { r.returned_a=1; *out=r; return true; }
        if (r.followed==64) return false;
        for (unsigned i=0;i<r.followed;++i) if (visited[i]==h) return false;
        visited[r.followed++]=h;
        uint16_t ptr=(uint16_t)((tables[0x10u+type]|tables[0x20u+type]<<8u)+
                                (h&1023u)*tables[type]);
        unsigned bank=0x68u+tables[0x30u+type];
        if (ptr<0x6000u || ptr>0x7ffeu || bank>255u) return false;
        size_t off=m->base+(bank-0x68u)*8192u+(ptr-0x6000u);
        if (off+2u>m->size) return false;
        r.live=(TheronV1SceneCollisionProbeLive){
            (uint16_t)(m->ud[off]|m->ud[off+1u]<<8u),ptr,(uint8_t)bank};
    }
}
static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneCollisionProbeSource source={0};
    assert(theron_v1_scene_collision_probe_read(media,(size_t)len,md5,&source));
    size_t size=raw?(size_t)len/2352u*2048u:(size_t)len+(jp?224u:225u)*2048u;
    uint8_t *ud=calloc(1,size); assert(ud);
    if (raw) {
        for (size_t i=0;i<size/2048u;++i)
            memcpy(ud+i*2048u,media+i*2352u+16u,2048u);
    } else memcpy(ud+(jp?224u:225u)*2048u,media,(size_t)len);
    Media m={ud,size,jp?0x81800u:0x82000u};
    Theron_DungeonData *d=calloc(1,sizeof *d); assert(d);
    Theron_Track02Variant variant=jp?THERON_TRACK02_VARIANT_JP_BIN:
                                       THERON_TRACK02_VARIANT_US_BIN;
    unsigned zero=0,one=0,follow=0,rejected=0;
    for (unsigned dungeon=0;dungeon<7;++dungeon) {
        Theron_QuestBlockOffsets offsets;
        assert(theron_v1_track02_dungeon_map_quest_block_offsets_for_variant(
            variant,dungeon,&offsets));
        assert(theron_v1_track02_dungeon_map_load_for_variant(ud,size,variant,dungeon,d));
        size_t ref=225u*2048u+offsets.ground_refs_offset;
        unsigned ordinal=0;
        for (unsigned map=0;map<d->map_count;++map) {
            const Theron_Map *mapdata=&d->maps[map];
            for (unsigned x=0;x<mapdata->header.x_dim;++x)
            for (unsigned y=0;y<mapdata->header.y_dim;++y) {
                if (!(mapdata->tiles[x][y]&0x10u)) continue;
                assert(ref+2u*ordinal+1u<size);
                uint16_t h=(uint16_t)(ud[ref+2u*ordinal]|ud[ref+2u*ordinal+1u]<<8u);
                TheronV1SceneCollisionProbeLive in={h,
                    (uint16_t)((jp?0x705du:0x7031u)+2u*ordinal),0x74};
                ++ordinal;
                TheronV1SceneCollisionProbeResult a={0},b={0};
                bool expected=oracle(&m,jp,in,&a);
                bool actual=theron_v1_scene_collision_probe(&source,0x68,&in,view,&m,&b);
                assert(actual==expected);
                if (!actual) { ++rejected; continue; }
                assert(a.returned_a==b.returned_a && a.followed==b.followed &&
                    a.live.handle_0036==b.live.handle_0036 &&
                    a.live.pointer_003a==b.live.pointer_003a && a.live.mpr3==b.live.mpr3);
                if (b.returned_a) ++one; else ++zero;
                if (b.followed) ++follow;
            }
        }
    }
    assert(zero && one && follow);
    TheronV1SceneCollisionProbeLive end={0xfffe,0x1234,0x74};
    TheronV1SceneCollisionProbeResult r={0};
    assert(theron_v1_scene_collision_probe(&source,0x68,&end,view,&m,&r));
    assert(!r.returned_a && !r.followed && r.live.pointer_003a==0x1234);
    TheronV1SceneCollisionProbeResult saved=r;
    assert(!theron_v1_scene_collision_probe(&source,0x69,&end,view,&m,&r));
    assert(!memcmp(&r,&saved,sizeof r));
    TheronV1SceneCollisionProbeSource old=source;
    media[(size_t)len/2u]^=1;
    assert(!theron_v1_scene_collision_probe_read(media,(size_t)len,md5,&source));
    assert(!memcmp(&source,&old,sizeof source));
    printf("probe %s: A0=%u A1=%u followed=%u unsupported=%u\n",
           jp?"JP":"US",zero,one,follow,rejected);
    free(d); free(ud); free(media);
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
