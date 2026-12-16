#include "theron_v1_track02.h"
#include "theron_v1_scene_pose_lookup.h"
#include "theron_v1_track02_dungeon_map.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; } Bank;
static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    if (bank!=0x74u) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}
static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1ScenePoseLookupSource source;
    assert(theron_v1_scene_pose_lookup_read(media,(size_t)length,md5,&source));
    assert(!theron_v1_scene_pose_lookup_read(media,16u,md5,&source));
    assert(!theron_v1_scene_pose_lookup_read(media,(size_t)length,"invalid",&source));
    size_t ud_size=raw ? (size_t)length/2352u*2048u :
                            (size_t)length+(jp?224u:225u)*2048u;
    uint8_t *ud=calloc(1,ud_size); assert(ud);
    if (raw) {
        for (size_t i=0;i<ud_size/2048u;++i)
            memcpy(ud+i*2048u,media+i*2352u+16u,2048u);
    } else memcpy(ud+(jp?224u:225u)*2048u,media,(size_t)length);
    Theron_DungeonData *dd=calloc(1,sizeof *dd); assert(dd);
    Theron_Track02Variant variant=jp?THERON_TRACK02_VARIANT_JP_BIN:
                                       THERON_TRACK02_VARIANT_US_BIN;
    Theron_QuestBlockOffsets offsets;
    assert(theron_v1_track02_dungeon_map_quest_block_offsets_for_variant(variant,0,&offsets));
    assert(theron_v1_track02_dungeon_map_load_for_variant(ud,ud_size,variant,0,dd));
    Bank *bank=malloc(sizeof *bank); assert(bank);
    size_t bank_start=(jp?0x81800u:0x82000u)+12u*8192u;
    assert(bank_start+sizeof bank->bytes<=ud_size);
    memcpy(bank->bytes,ud+bank_start,sizeof bank->bytes);
    size_t ref_start=225u*2048u+offsets.ground_refs_offset;
    unsigned ordinal=0, matched=0, column_index=0;
    for (unsigned m=0;m<dd->map_count;++m) {
        const Theron_Map *map=&dd->maps[m];
        assert(2u*column_index==dd->cumulative_column_items[m]);
        for (unsigned x=0;x<map->header.x_dim;++x) {
            uint8_t column[THERON_TRACK02_MAX_MAP_DIM];
            for (unsigned y=0;y<map->header.y_dim;++y) column[y]=map->tiles[x][y];
            uint16_t prefix=dd->column_thing_counts[column_index++];
            assert(prefix==ordinal);
            for (unsigned y=0;y<map->header.y_dim;++y) {
                TheronV1ScenePoseLookup result={0};
                bool found=theron_v1_scene_pose_lookup(&source,0x68,(uint8_t)x,
                    (uint8_t)y,map->header.x_dim,map->header.y_dim,column,
                    map->header.y_dim,prefix,view,bank,&result);
                if (column[y]&0x10u) {
                    assert(found && result.ordinal==ordinal && result.reference_bank==0x74u);
                    assert(result.reference_address==(jp?0x705du:0x7031u)+2u*ordinal);
                    assert(ref_start+2u*ordinal+1u<ud_size);
                    uint16_t expected=(uint16_t)(ud[ref_start+2u*ordinal] |
                        (uint16_t)ud[ref_start+2u*ordinal+1u]<<8u);
                    assert(result.handle==expected);
                    ++ordinal; ++matched;
                } else assert(!found);
            }
        }
    }
    assert(matched>0);
    TheronV1ScenePoseLookup out={0x1234,0x5678,0x9abc,0xde}, saved=out;
    uint8_t column[2]={0,0};
    assert(!theron_v1_scene_pose_lookup(&source,0x69,0,0,1,1,column,2,0,view,bank,&out));
    assert(!theron_v1_scene_pose_lookup(&source,0x68,255,0,1,1,column,2,0,view,bank,&out));
    assert(!memcmp(&out,&saved,sizeof out));
    free(bank); free(dd); free(ud); free(media);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp,raw; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true,false},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false,true},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        check(path,variants[i].md5,variants[i].jp,variants[i].raw);
        ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authentic regional live lookup against all first-dungeon coordinates");
    return 0;
}
