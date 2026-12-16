#include "theron_v1_scene_cold_pose.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneColdPoseSource source={0};
    TheronV1SceneColdPose pose={0};
    assert(!theron_v1_scene_cold_pose_project(&source,&pose));
    assert(theron_v1_scene_cold_pose_source_read(raw,(size_t)len,md5,&source));
    assert(source.ready && source.jp==jp);
    assert(!theron_v1_scene_cold_pose_source_read(raw,(size_t)len,"invalid",&source));
    assert(theron_v1_scene_cold_pose_project(&source,&pose));
    assert(pose.x==0 && pose.y==0 && pose.direction==1 &&
        pose.phase==THERON_COLD_POSE_INITIALIZER);
    free(raw);
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    puts("PASS: authenticated regional initializer pose");
    return 0;
}
