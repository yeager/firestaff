#include "theron_v1_scene_visibility_target.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Expected values checked against execution of the authenticated JP opcodes
 * with HuC6280 TII/SXY semantics. The US source differs in call addresses. */
typedef struct {
    uint8_t vx,vy,x,y,seed, s32,s33,c4,dir,a,write32,writec4, b9,ba;
} Vector;
static const Vector vectors[]={
    {2,3,2,2,100,9,8,7,3,2,0,0,44,26},
    {10,10,9,14,66,6,10,7,0,3,1,0,232,85},
    {10,10,6,13,132,6,13,7,0,1,1,0,98,219},
    {10,10,14,9,98,10,10,2,2,3,1,1,40,22},
    {10,10,13,14,243,6,10,7,3,0,1,0,12,58},
    {10,10,6,10,15,9,8,7,2,1,0,0,86,239},
    {10,10,6,8,253,4,6,2,0,1,1,1,112,206},
    {10,10,11,7,176,3,10,2,1,2,1,1,138,179}
};

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length);
    assert(media && fread(media,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneVisibilityTargetSource source={0};
    assert(!theron_v1_scene_visibility_target_read(media,16,md5,&source));
    assert(!theron_v1_scene_visibility_target_read(media,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_visibility_target_read(media,(size_t)length,md5,&source));
    for (unsigned i=0;i<sizeof vectors/sizeof vectors[0];++i) {
        const Vector *v=&vectors[i];
        Theron_V1_RngState rng={v->seed,122,18},saved=rng;
        TheronV1SceneVisibilityTarget result={0},before=result;
        assert(!theron_v1_scene_visibility_target(&source,v->vx,v->vy,v->x,v->y,
            9,8,7,true,&rng,&result));
        assert(!memcmp(&rng,&saved,sizeof rng) && !memcmp(&result,&before,sizeof result));
        assert(theron_v1_scene_visibility_target(&source,v->vx,v->vy,v->x,v->y,
            9,8,7,false,&rng,&result));
        assert(result.scratch_32==v->s32 && result.scratch_33==v->s33 &&
            result.scratch_c4==v->c4 && result.direction_2877==v->dir &&
            result.returned_a==v->a && result.wrote_32_33==v->write32 &&
            result.wrote_c4==v->writec4);
        assert(rng.state_28b9==v->b9 && rng.state_28ba==v->ba && rng.state_28bb==18);
    }
    free(media);
}

int main(void)
{
    const char *names[]={"FIRESTAFF_THERON_TRACK02_JP_RAW",
        "FIRESTAFF_THERON_TRACK02_JP_ISO","FIRESTAFF_THERON_TRACK02_US_RAW",
        "FIRESTAFF_THERON_TRACK02_US_ISO"};
    const char *md5[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    for (unsigned i=0;i<4u;++i) if (!getenv(names[i])) return 77;
    for (unsigned i=0;i<4u;++i) check(getenv(names[i]),md5[i]);
    puts("Theron visibility target source checks passed");
    return 0;
}
