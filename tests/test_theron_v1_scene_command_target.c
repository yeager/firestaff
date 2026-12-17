#include "theron_v1_scene_command_target.h"
#include "theron_v1_track02_dungeon_map.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const Theron_Map *map; bool fail; } MapView;
static bool read_tile(void *opaque, uint8_t x, uint8_t y, uint8_t *tile)
{
    MapView *v=opaque;
    if (v->fail || x>=v->map->header.x_dim || y>=v->map->header.y_dim) return false;
    *tile=v->map->tiles[x][y];
    return true;
}
static uint8_t tile_at(const Theron_Map *m, int x, int y)
{
    return x<0 || y<0 || x>=m->header.x_dim || y>=m->header.y_dim ?
        0 : m->tiles[x][y];
}
static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SceneCommandTargetSource src={0};
    assert(theron_v1_scene_command_target_read(media,(size_t)len,md5,&src));
    size_t ud_size=raw?(size_t)len/2352u*2048u:(size_t)len+(jp?224u:225u)*2048u;
    uint8_t *ud=calloc(1,ud_size); assert(ud);
    if (raw) {
        for (size_t i=0;i<ud_size/2048u;++i)
            memcpy(ud+i*2048u,media+i*2352u+16u,2048u);
    } else memcpy(ud+(jp?224u:225u)*2048u,media,(size_t)len);
    Theron_DungeonData *d=calloc(1,sizeof *d); assert(d);
    Theron_Track02Variant variant=jp?THERON_TRACK02_VARIANT_JP_BIN:
                                       THERON_TRACK02_VARIANT_US_BIN;
    assert(theron_v1_track02_dungeon_map_load_for_variant(ud,ud_size,variant,0,d));
    /* Independent cardinal vectors in world grid coordinates. */
    static const int dx[4]={0,1,0,-1}, dy[4]={-1,0,1,0};
    unsigned early=0,special=0,ordinary=0;
    for (unsigned m=0;m<d->map_count;++m) {
        MapView view={&d->maps[m],false};
        const Theron_Map *map=view.map;
        for (unsigned y=0;y<map->header.y_dim;++y)
        for (unsigned x=0;x<map->header.x_dim;++x)
        for (unsigned facing=0;facing<4;++facing)
        for (unsigned command=3;command<=6;++command) {
            uint8_t origin=map->tiles[x][y];
            TheronV1SceneCommandTargetResult r;
            TheronV1SceneCommandTargetRoute route=theron_v1_scene_command_target(
                &src,(uint8_t)command,(uint8_t)x,(uint8_t)y,(uint8_t)facing,
                map->header.x_dim,map->header.y_dim,read_tile,&view,&r);
            assert(r.selector==command-3 && r.origin_tile==origin &&
                   r.origin_class==(origin&0xe0));
            if ((origin&0xe0)==0x60 && command==5) {
                assert(route==THERON_COMMAND_TARGET_ORIGIN_RETURN);
                assert(r.staged_x==x && r.staged_y==y && r.early_return_a==(origin&4));
                ++early; continue;
            }
            unsigned axis=(facing+command-3u)&3u;
            uint8_t tx=(uint8_t)((int)x+dx[axis]);
            uint8_t ty=(uint8_t)((int)y+dy[axis]);
            uint8_t target=tile_at(map,tx,ty);
            assert(r.staged_x==tx && r.staged_y==ty && r.target_tile==target &&
                   r.target_class==(target&0xe0));
            assert(route==((target&0xe0)==0x60?THERON_COMMAND_TARGET_SPECIAL:
                                                 THERON_COMMAND_TARGET_CONTINUE));
            if (route==THERON_COMMAND_TARGET_SPECIAL) ++special; else ++ordinary;
        }
    }
    assert(early && special && ordinary);
    MapView view={&d->maps[0],false};
    TheronV1SceneCommandTargetResult r,saved;
    assert(theron_v1_scene_command_target(&src,3,2,3,1,view.map->header.x_dim,
        view.map->header.y_dim,read_tile,&view,&r)!=THERON_COMMAND_TARGET_INVALID);
    assert(r.staged_x==3 && r.staged_y==3); /* JP observed II+UP trace */
    saved=r; view.fail=true;
    assert(theron_v1_scene_command_target(&src,3,2,3,1,5,7,read_tile,&view,&r)==
           THERON_COMMAND_TARGET_INVALID && !memcmp(&r,&saved,sizeof r));
    assert(theron_v1_scene_command_target(&src,2,2,3,1,5,7,read_tile,&view,&r)==
           THERON_COMMAND_TARGET_INVALID && !memcmp(&r,&saved,sizeof r));
    assert(theron_v1_scene_command_target(&src,3,2,3,4,5,7,read_tile,&view,&r)==
           THERON_COMMAND_TARGET_INVALID && !memcmp(&r,&saved,sizeof r));
    TheronV1SceneCommandTargetSource old=src;
    media[(size_t)len/2u]^=1u;
    assert(!theron_v1_scene_command_target_read(media,(size_t)len,md5,&src));
    assert(!memcmp(&src,&old,sizeof src));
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
        const char *p=getenv(cases[i].env);
        if (p) { check(p,cases[i].md5,cases[i].jp,cases[i].raw); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authentic command target against regional first-dungeon maps");
    return 0;
}
