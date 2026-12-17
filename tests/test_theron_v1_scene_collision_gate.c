#include "theron_v1_scene_collision_gate.h"
#include "theron_v1_track02_dungeon_map.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check_tile(const TheronV1SceneCollisionGateSource *source,uint8_t tile)
{
    static const uint8_t accepted80[]={0,1,5};
    static const uint8_t flagged_c0[]={0,2,8,10};
    uint8_t cls=tile&0xe0u, low=tile&15u, flag=0;
    if (cls==0) flag=1;
    if (cls==0x80) {
        flag=1;
        for (unsigned i=0;i<sizeof accepted80;++i)
            if ((tile&7u)==accepted80[i]) flag=0;
    }
    if (cls==0xc0) {
        flag=0;
        for (unsigned i=0;i<sizeof flagged_c0;++i)
            if (low==flagged_c0[i]) flag=1;
    }
    static const uint8_t da_values[]={0,1,255};
    for (unsigned i=0;i<sizeof da_values;++i) {
        TheronV1SceneCollisionGateResult r={0x12,0x34,0x5678},old=r;
        bool ok=theron_v1_scene_collision_gate(source,tile,da_values[i],&r);
        if (cls==0x60) {
            assert(!ok && !memcmp(&r,&old,sizeof r));
            continue;
        }
        assert(ok && r.target_class==cls && r.flag_b6==flag);
        assert(r.continuation==(da_values[i]?(flag?0xce4e:0xce83):
                                           (flag?0xce9e:0xcea4)));
    }
}

static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneCollisionGateSource source={0};
    assert(theron_v1_scene_collision_gate_read(media,(size_t)len,md5,&source));
    size_t ud_size=raw?(size_t)len/2352u*2048u:(size_t)len+(jp?224u:225u)*2048u;
    uint8_t *ud=calloc(1,ud_size); assert(ud);
    if (raw) {
        for (size_t i=0;i<ud_size/2048u;++i)
            memcpy(ud+i*2048u,media+i*2352u+16u,2048u);
    } else memcpy(ud+(jp?224u:225u)*2048u,media,(size_t)len);
    Theron_DungeonData *d=calloc(1,sizeof *d); assert(d);
    assert(theron_v1_track02_dungeon_map_load_for_variant(ud,ud_size,
        jp?THERON_TRACK02_VARIANT_JP_BIN:THERON_TRACK02_VARIANT_US_BIN,0,d));
    unsigned tiles=0;
    for (unsigned m=0;m<d->map_count;++m) {
        const Theron_Map *map=&d->maps[m];
        for (unsigned x=0;x<map->header.x_dim;++x)
            for (unsigned y=0;y<map->header.y_dim;++y) {
                check_tile(&source,map->tiles[x][y]);
                ++tiles;
            }
    }
    assert(tiles);
    /* Exhaustive byte-domain checks supplement the authentic map census. */
    for (unsigned tile=0;tile<256;++tile) check_tile(&source,(uint8_t)tile);
    TheronV1SceneCollisionGateSource saved=source;
    media[(size_t)len/2u]^=1;
    assert(!theron_v1_scene_collision_gate_read(media,(size_t)len,md5,&source));
    assert(!memcmp(&source,&saved,sizeof source));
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
    if (!ran) return 77;
    puts("PASS: authentic source collision gate and byte domain");
    return 0;
}
