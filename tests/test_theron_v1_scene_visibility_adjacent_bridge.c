#include "theron_v1_scene_visibility_adjacent_bridge.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length);
    assert(media && fread(media,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneVisibilityAdjacentBridgeSource source={0};
    assert(!theron_v1_scene_visibility_adjacent_bridge_read(media,16,md5,&source));
    assert(!theron_v1_scene_visibility_adjacent_bridge_read(media,(size_t)length,
        "invalid",&source));
    assert(theron_v1_scene_visibility_adjacent_bridge_read(media,(size_t)length,
        md5,&source));
    uint8_t ae[4]={0,4,0,8};
    Theron_V1_RngState rng={100,122,18},saved=rng;
    TheronV1SceneVisibilityAdjacentBridge r={0},before=r;
    assert(!theron_v1_scene_visibility_adjacent_bridge(&source,3,3,2,3,9,ae,
        9,8,7,true,&rng,&r));
    assert(!memcmp(&r,&before,sizeof r) && !memcmp(&rng,&saved,sizeof rng));
    assert(!theron_v1_scene_visibility_adjacent_bridge(&source,2,3,2,3,9,ae,
        9,8,7,false,&rng,&r));
    assert(!memcmp(&r,&before,sizeof r) && !memcmp(&rng,&saved,sizeof rng));
    assert(theron_v1_scene_visibility_adjacent_bridge(&source,3,3,2,3,9,ae,
        9,8,7,false,&rng,&r));
    assert(r.call.view_x_45==2 && r.call.view_y_46==3 &&
        r.target.returned_a==3 && r.target.direction_2877==2 &&
        r.target.scratch_32==9 && r.target.scratch_33==8 &&
        !r.target.wrote_32_33 && !r.target.wrote_c4);
    assert(r.masks.ab==3 && r.masks.ac==0 && r.masks.aa==10);
    const uint8_t b2[4]={0,0,8,0},masks[4]={4,4,0,8};
    assert(!memcmp(r.masks.b2,b2,4) && !memcmp(r.masks.ae,masks,4));
    assert(rng.state_28b9==44 && rng.state_28ba==26 && rng.state_28bb==18);

    /* Compare the composed route with the three source-scoped operations
     * for every cardinal neighbor and mask occupancy in a small map. */
    for (unsigned vx=0;vx<16u;++vx) for (unsigned vy=0;vy<16u;++vy)
    for (unsigned d=0;d<4u;++d) for (unsigned bits=0;bits<16u;++bits) {
        uint8_t x=(uint8_t)(vx+(d==0u)-(d==1u));
        uint8_t y=(uint8_t)(vy+(d==2u)-(d==3u));
        for (unsigned i=0;i<4u;++i) ae[i]=(bits&(1u<<i)) ? (uint8_t)(i+1u) : 0;
        Theron_V1_RngState actual={17,123,45},expected=actual;
        TheronV1SceneVisibilityAdjacentCall call;
        TheronV1SceneVisibilityTarget target;
        TheronV1SceneVisibilityAdjacentMasks result;
        assert(theron_v1_scene_visibility_adjacent_call(&source.adjacent,x,y,
            (uint8_t)vx,(uint8_t)vy,&call));
        assert(theron_v1_scene_visibility_target(&source.target,
            call.view_x_45,call.view_y_46,call.x,call.y,9,8,7,false,&expected,&target));
        assert(theron_v1_scene_visibility_adjacent_masks(&source.adjacent,
            target.returned_a,255,ae,&result));
        assert(theron_v1_scene_visibility_adjacent_bridge(&source,x,y,
            (uint8_t)vx,(uint8_t)vy,255,ae,9,8,7,false,&actual,&r));
        assert(r.target.returned_a==target.returned_a &&
            r.target.direction_2877==target.direction_2877 &&
            r.target.scratch_32==target.scratch_32 &&
            r.target.scratch_33==target.scratch_33 &&
            r.target.scratch_c4==target.scratch_c4);
        assert(r.masks.ab==result.ab && r.masks.ac==result.ac &&
            r.masks.aa==result.aa && !memcmp(r.masks.ae,result.ae,4) &&
            !memcmp(r.masks.b2,result.b2,4));
        assert(!memcmp(&actual,&expected,sizeof actual));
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
    puts("Theron adjacent visibility bridge source checks passed");
    return 0;
}
