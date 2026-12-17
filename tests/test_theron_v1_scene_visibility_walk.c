#include "theron_v1_scene_visibility_walk.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t banks[24][8192]; } Banks;
static bool view(void *context,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Banks *b=context;
    if (bank<0x68u || bank>0x7fu) return false;
    *out=(TheronV1SceneGroundBank){bank,b->banks[bank-0x68u],8192};
    return true;
}

static void check(const char *path,const char *md5,bool jp,bool iso)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1SceneVisibilityWalkSource source;
    assert(theron_v1_scene_visibility_walk_read(media,(size_t)length,md5,&source));
    Banks *banks=malloc(sizeof *banks); assert(banks);
    for (unsigned bank=0;bank<24;++bank) for (unsigned i=0;i<8192;++i) {
        size_t pos=(jp ? 0x81800u : 0x82000u)+bank*8192u+i;
        pos=iso ? pos-(jp ? 224u : 225u)*2048u :
            pos/2048u*2352u+16u+pos%2048u;
        assert(pos<(size_t)length); banks->banks[bank][i]=media[pos];
    }
    uint8_t masks[4]={1,0,3,255};
    TheronV1SceneVisibilityWalk result,saved;
    assert(theron_v1_scene_visibility_walk(&source,0x0401,0x68,masks,0,0,0,0,0,
        view,banks,1,&result)==THERON_VIS_WALK_YIELD);
    assert(result.steps==1 && result.handle==0x0c05 && result.saved_handle==0x0401 &&
           result.mapping_valid && result.mpr3==0x74 && result.follow_valid);
    assert(theron_v1_scene_visibility_walk(&source,result.handle,0x68,masks,0,0,0,0,0,
        view,banks,2,&result)==THERON_VIS_WALK_FINISH);
    assert(result.steps==2 && result.handle==0xfffe && result.saved_handle==0x0c05);
    assert(theron_v1_scene_visibility_walk(&source,0xfffe,0x68,masks,0,0,0,0,0,
        view,banks,1,&result)==THERON_VIS_WALK_FINISH && !result.saved_valid);
    assert(theron_v1_scene_visibility_walk(&source,0x0401,0x68,masks,0,0,0,0,0,
        view,banks,0,&result)==THERON_VIS_WALK_YIELD &&
        result.handle==0x0401 && !result.steps);
    saved=result;
    assert(theron_v1_scene_visibility_walk(&source,0x0401,0x67,masks,0,0,0,0,0,
        view,banks,1,&result)==THERON_VIS_WALK_INVALID);
    assert(!memcmp(&result,&saved,sizeof result));
    /* Find a source-backed type-14 record with an enabled direction. */
    unsigned trampolines=0;
    for (unsigned h=0x3800;h<0x3c00;++h) {
        TheronV1SceneVisibilityResolved direct;
        TheronV1SceneVisibilityDescriptorRoute route=
            theron_v1_scene_visibility_descriptor_resolve(&source.descriptor,(uint16_t)h,
                0x68,masks,1,2,3,4,5,view,banks,&direct);
        if (route!=THERON_VIS_DESC_TRAMPOLINE) continue;
        assert(theron_v1_scene_visibility_walk(&source,(uint16_t)h,0x68,masks,1,2,3,4,5,
            view,banks,1,&result)==THERON_VIS_WALK_TRAMPOLINE);
        assert(result.descriptor_valid && result.mpr3==0x76 &&
               result.descriptor.record_pointer==direct.record_pointer &&
               result.descriptor.descriptor.scratch_8a==direct.descriptor.scratch_8a);
        ++trampolines;
    }
    assert(trampolines);
    free(banks); free(media);
}

int main(void)
{
    static const struct { const char *env,*md5; bool jp,iso; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true,false},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true,true},
        {"FIRESTAFF_THERON_TRACK02_RAW",THERON_TRACK02_MD5_US_BIN,false,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false,true}
    };
    bool ran=false;
    for (unsigned i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (path) { check(path,variants[i].md5,variants[i].jp,variants[i].iso); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated visibility walk");
    return 0;
}
