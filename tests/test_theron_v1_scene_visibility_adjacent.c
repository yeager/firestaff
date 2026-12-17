#include "theron_v1_scene_visibility_adjacent.h"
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
    TheronV1SceneVisibilityAdjacentSource source={0};
    assert(!theron_v1_scene_visibility_adjacent_read(media,16,md5,&source));
    assert(!theron_v1_scene_visibility_adjacent_read(media,(size_t)length,"invalid",&source));
    assert(theron_v1_scene_visibility_adjacent_read(media,(size_t)length,md5,&source));
    TheronV1SceneVisibilityAdjacentCall call={0},before;
    assert(theron_v1_scene_visibility_adjacent_call(&source,3,3,2,3,&call));
    assert(call.view_x_45==2 && call.view_y_46==3 && call.a==1 &&
        call.x==3 && call.y==3 && call.logical_target==0x8c2b);
    before=call;
    assert(!theron_v1_scene_visibility_adjacent_call(&source,2,3,2,3,&call));
    assert(!memcmp(&before,&call,sizeof call));
    assert(!theron_v1_scene_visibility_adjacent_call(&source,3,3,0x82,3,&call));
    assert(!memcmp(&before,&call,sizeof call));
    for (unsigned ab=0;ab<4u;++ab) for (unsigned bits=0;bits<16u;++bits) {
        uint8_t ae[4],original[4];
        for (unsigned i=0;i<4u;++i) ae[i]=(bits&(1u<<i)) ? (uint8_t)(i+11u) : 0;
        memcpy(original,ae,4);
        TheronV1SceneVisibilityAdjacentMasks r={0},saved;
        assert(theron_v1_scene_visibility_adjacent_masks(&source,(uint8_t)ab,255,ae,&r));
        unsigned ac=(ab+1u)%4u,p=(ab+3u)%4u,n=(ac+1u)%4u;
        uint8_t expected[4]={0};
        expected[p]=original[ab]; expected[n]=original[ac];
        assert(r.ab==ab && r.ac==ac);
        assert(!memcmp(r.b2,expected,4));
        assert(r.aa==(uint8_t)(255u+(original[ab]!=0)+(original[ac]!=0)));
        if (!ae[ab]) ae[ab]=ae[p];
        if (!ae[ac]) ae[ac]=ae[n];
        assert(!memcmp(r.ae,ae,4));
        saved=r;
        assert(!theron_v1_scene_visibility_adjacent_masks(&source,4,0,ae,&r));
        assert(!memcmp(&saved,&r,sizeof r));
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
    puts("Theron adjacent visibility source checks passed");
    return 0;
}
