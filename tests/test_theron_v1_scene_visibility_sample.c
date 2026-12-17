#include "theron_v1_scene_visibility_sample.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_ground_lookup.h"
#include "theron_v1_track02_dungeon_loader.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint16_t handle; unsigned calls; bool fail; } Lookup;
static bool lookup(void *context,uint8_t x,uint8_t y,uint16_t *handle)
{
    Lookup *state=context;
    ++state->calls;
    assert(x==2 && y==3);
    if (state->fail) return false;
    *handle=state->handle;
    return true;
}

typedef struct {
    const TheronV1SceneGroundLookupSource *source;
    const Theron_V1_World *world;
} WorldLookup;

/* Bind the authenticated initial map and reference table for the cold
 * fixture. Live mutable reference tables require their own owner. */
static bool world_lookup(void *context,uint8_t x,uint8_t y,uint16_t *handle)
{
    const WorldLookup *ctx=context;
    const Theron_V1_Level *map=&ctx->world->levels[0][0];
    uint8_t column[THERON_MAX_MAP_SIZE];
    if (x>=map->width || y>=map->height) return false;
    for (int row=0;row<map->height;++row) column[row]=map->source_tiles[row][x];
    unsigned index=map->source_cumulative_column_items/2u+x;
    TheronV1SceneGroundLookup found;
    if (!theron_v1_scene_ground_lookup_jp(ctx->source,ctx->world,1,0,x,y,
            column,(size_t)map->height,ctx->world->source_initial_ground_columns[0][index],
            ctx->world->source_initial_ground_refs[0],
            ctx->world->source_initial_ground_ref_count[0],&found)) return false;
    *handle=found.handle;
    return true;
}

static void check_cold_world(const uint8_t *media,size_t size,const char *md5,
    const TheronV1SceneVisibilitySampleSource *source)
{
    bool iso=!strcmp(md5,THERON_TRACK02_MD5_JP_ISO);
    size_t ud_size=iso ? size+224u*2048u : size/2352u*2048u;
    uint8_t *ud=calloc(1,ud_size);
    Theron_V1_World *world=calloc(1,sizeof *world);
    Theron_DungeonLoadResult *loaded=calloc(1,sizeof *loaded);
    assert(ud && world && loaded);
    if (iso) memcpy(ud+224u*2048u,media,size);
    else for (size_t i=0;i<size/2352u;++i)
        memcpy(ud+i*2048u,media+i*2352u+16u,2048u);
    theron_v1_world_init(world);
    assert(theron_v1_track02_load_full_dungeon_for_variant(world,1,ud,ud_size,
        THERON_TRACK02_VARIANT_JP_BIN,loaded)==0);
    TheronV1SceneGroundLookupSource ground;
    assert(theron_v1_scene_ground_lookup_read_jp(media,size,md5,&ground));
    WorldLookup ctx={&ground,world};
    TheronV1SceneVisibilitySample sample;
    assert(theron_v1_scene_visibility_sample_begin(source,2,3,world_lookup,&ctx,&sample)==
           THERON_VIS_SAMPLE_FOLLOW_C8C0);
    assert(sample.handle_36==0x0401 && sample.type==1);
    free(loaded); free(world); free(ud);
}

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length);
    assert(media && fread(media,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneVisibilitySampleSource source={0};
    assert(!theron_v1_scene_visibility_sample_read(media,16,md5,&source));
    assert(!theron_v1_scene_visibility_sample_read(media,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_visibility_sample_read(media,(size_t)length,md5,&source));
    if (!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(md5,THERON_TRACK02_MD5_JP_ISO))
        check_cold_world(media,(size_t)length,md5,&source);
    Lookup l={0x0401,0,false};
    TheronV1SceneVisibilitySample sample, saved;
    assert(theron_v1_scene_visibility_sample_begin(&source,2,3,lookup,&l,&sample)==
           THERON_VIS_SAMPLE_FOLLOW_C8C0);
    assert(l.calls==1 && sample.a9==2 && sample.a8==3 && sample.handle_36==0x0401 &&
           sample.saved_valid && sample.saved_a6==0x0401 && sample.type==1);
    /* Observed cold chain: $0401 -> $0C05 -> $FFFE. */
    assert(theron_v1_scene_visibility_sample_handle(&source,0x0c05,&sample)==
           THERON_VIS_SAMPLE_FOLLOW_C8C0);
    assert(sample.saved_a6==0x0c05 && sample.type==3);
    assert(theron_v1_scene_visibility_sample_handle(&source,0xfffe,&sample)==
           THERON_VIS_SAMPLE_FINISH_C8CC && !sample.saved_valid);
    for (unsigned h=0;h<65536u;++h) {
        TheronV1SceneSampleRoute route=theron_v1_scene_visibility_sample_handle(
            &source,(uint16_t)h,&sample);
        unsigned type=(h>>10u)&15u;
        assert(route==(h==0xfffeu ? THERON_VIS_SAMPLE_FINISH_C8CC :
            type==14 ? THERON_VIS_SAMPLE_DESCRIPTOR_C87B : THERON_VIS_SAMPLE_FOLLOW_C8C0));
        assert(sample.handle_36==h && sample.saved_valid==(h!=0xfffeu));
        if (sample.saved_valid) assert(sample.saved_a6==h && sample.type==type);
    }
    saved=sample; l.fail=true;
    assert(theron_v1_scene_visibility_sample_begin(&source,2,3,lookup,&l,&sample)==
           THERON_VIS_SAMPLE_INVALID);
    assert(!memcmp(&sample,&saved,sizeof sample));
    media[0]^=1;
    assert(!theron_v1_scene_visibility_sample_read(media,(size_t)length,md5,&source));
    free(media);
}
static void trace(void)
{
    FILE *f=fopen(getenv("FIRESTAFF_THERON_VISIBILITY_SAMPLE_TRACE"),"r"); assert(f);
    const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"); assert(path);
    FILE *media=fopen(path,"rb"); assert(media && !fseek(media,0,SEEK_END));
    long length=ftell(media); assert(length>0 && !fseek(media,0,SEEK_SET));
    uint8_t *data=malloc((size_t)length); assert(data);
    assert(fread(data,1,(size_t)length,media)==(size_t)length); fclose(media);
    TheronV1SceneVisibilitySampleSource source;
    assert(theron_v1_scene_visibility_sample_read(data,(size_t)length,
        THERON_TRACK02_MD5_JP_BIN,&source)); free(data);
    char line[1024]; unsigned count=0;
    while (fgets(line,sizeof line,f)) {
        unsigned pc; assert(sscanf(line,"pc=%x",&pc)==1);
        if (pc!=0xc861) continue;
        char *saved=strstr(line,"saved="); unsigned lo,hi;
        assert(saved && sscanf(saved+6,"%x,%x",&lo,&hi)==2);
        TheronV1SceneVisibilitySample sample;
        TheronV1SceneSampleRoute route=theron_v1_scene_visibility_sample_handle(
            &source,(uint16_t)(lo|(hi<<8)),&sample);
        assert(route==(count==2 ? THERON_VIS_SAMPLE_FINISH_C8CC :
                                  THERON_VIS_SAMPLE_FOLLOW_C8C0));
        assert(sample.handle_36==(lo|(hi<<8)));
        ++count;
    }
    assert(!ferror(f)); fclose(f); assert(count==3);
}

int main(int argc,char **argv)
{
    if (argc==2 && !strcmp(argv[1],"--trace")) {
        if (!getenv("FIRESTAFF_THERON_VISIBILITY_SAMPLE_TRACE") ||
            !getenv("FIRESTAFF_THERON_TRACK02_JP_RAW")) return 77;
        trace(); return 0;
    }
    if (argc!=1) return 2;
    static const struct { const char *env,*md5; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (unsigned i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (path) { check(path,variants[i].md5); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated visibility sample routing");
    return 0;
}
