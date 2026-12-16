#include "theron_v1_scene_record_pose.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Read an authenticated initial bank's user-data bytes from either container. */
static void read_user(const uint8_t *media,size_t size,bool raw,bool jp,size_t offset,
    uint8_t *out,size_t count)
{
    while (count--) {
        size_t at=raw ? (offset/2048u)*2352u+16u+offset%2048u :
                         offset-((jp?224u:225u)*2048u);
        assert(at<size);
        *out++=media[at];
        ++offset;
    }
}

static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1SceneRecordPoseSource source={0};
    assert(theron_v1_scene_record_pose_source_read(media,(size_t)length,md5,&source));
    assert(source.jp==jp);
    TheronV1SceneRecordPoseSource saved=source;
    assert(!theron_v1_scene_record_pose_source_read(media,(size_t)length,"invalid",&source));
    assert(source.tag==saved.tag && source.jp==saved.jp);
    assert(!theron_v1_scene_record_pose_source_read(media,16,md5,&source));

    size_t base=(jp?0x81800u:0x82000u)+12u*8192u;
    size_t first=base+((jp?0x75b7u:0x758bu)&8191u);
    for (unsigned i=0;i<68u;++i) {
        uint8_t record[6], next_record[6];
        read_user(media,(size_t)length,raw,jp,first+6u*i,record,sizeof record);
        read_user(media,(size_t)length,raw,jp,first+6u*((i+1u)%68u),
                  next_record,sizeof next_record);
        TheronV1SceneRecordPoseState before={0}, decoded={0}, repeated={0};
        before.repeat_00a6=255u;
        assert(theron_v1_scene_record_pose_decode(&source,record,sizeof record,&before,&decoded));
        assert(decoded.x_00b4==(record[2]&31u));
        assert(decoded.y_00b5==((record[2]>>5u)|((record[3]&3u)<<3u)));
        assert(decoded.value_00b0==record[5]);
        assert(decoded.repeat_00a6==
            ((decoded.x_00b4==before.x_00b4 && decoded.y_00b5==before.y_00b5 &&
              decoded.value_00b0==before.value_00b0)?0u:255u));
        assert(theron_v1_scene_record_pose_decode(&source,record,sizeof record,&decoded,&repeated));
        assert(repeated.repeat_00a6==(uint8_t)(decoded.repeat_00a6+1u));
        assert(!theron_v1_scene_record_pose_decode(&source,record,5,&before,&repeated));

        /* The caller owns the state after $C72F and the following read. */
        TheronV1SceneRecordPoseState next;
        assert(theron_v1_scene_record_pose_decode(&source,next_record,sizeof next_record,&before,&next));
        TheronV1SceneRecordPoseAfterCalls live={
            next.x_00b4,next.y_00b5,0xffu,0xffu
        };
        TheronV1SceneRecordPoseXY pose={0x91u,0x92u};
        live.gate_00ba=0;
        assert(theron_v1_scene_record_pose_copy(&source,&live,&pose)==THERON_RECORD_POSE_SKIPPED);
        assert(pose.x==0x91u && pose.y==0x92u);
        live.gate_00ba=0xffu; live.gate_00bb=0;
        assert(theron_v1_scene_record_pose_copy(&source,&live,&pose)==THERON_RECORD_POSE_SKIPPED);
        assert(pose.x==0x91u && pose.y==0x92u);
        live.gate_00bb=0xffu;
        assert(theron_v1_scene_record_pose_copy(&source,&live,&pose)==THERON_RECORD_POSE_COPIED);
        assert(pose.x==next.x_00b4 && pose.y==next.y_00b5);
        assert(theron_v1_scene_record_pose_copy(NULL,&live,&pose)==THERON_RECORD_POSE_INVALID);
        if (!i) assert(decoded.x_00b4==2u && decoded.y_00b5==3u);
    }
    free(media);
}

int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true,true);
    check(argv[3],argv[4],true,false);
    check(argv[5],argv[6],false,true);
    check(argv[7],argv[8],false,false);
    puts("PASS: authenticated regional record pose decode and guarded copy");
    return 0;
}
