#include "theron_v1_scene_scan_resume.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void slot(uint8_t *ram, unsigned stage, unsigned direction, uint16_t handle)
{
    unsigned i=stage*4u+direction;
    ram[i]=(uint8_t)handle;
    ram[0x78u+i]=(uint8_t)(handle>>8);
}

int main(int argc, char **argv)
{
    if (argc!=3) return 2;
    bool us=!strcmp(argv[1],"us-bin") || !strcmp(argv[1],"us-iso");
    const char *md5=!strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN :
                      !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO :
                      !strcmp(argv[1],"us-bin") ? THERON_TRACK02_MD5_US_BIN :
                      !strcmp(argv[1],"us-iso") ? THERON_TRACK02_MD5_US_ISO : NULL;
    FILE *f;
    if (!md5 || !(f=fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long size=ftell(f);
    if (size<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *track=malloc((size_t)size);
    if (!track || fread(track,1,(size_t)size,f)!=(size_t)size) {
        free(track); fclose(f); return 2;
    }
    fclose(f);
    TheronV1SceneScanResumeSource source;
    assert((us ? theron_v1_scene_scan_resume_read_us : theron_v1_scene_scan_resume_read_jp)(track,(size_t)size,md5,&source));
    /* Format-only slot RAM representing the observed cold scan route. */
    uint8_t ram[THERON_SCENE_RENDER_SLOT_RAM_SIZE];
    memset(ram,0xff,sizeof ram);
    slot(ram,4,0,0xd807);
    slot(ram,5,0,0xd806);
    TheronV1SceneScanResume out;
    assert((us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xd808,0,3,1,0,ram,sizeof ram,&out));
    assert(out.kind==THERON_SCAN_RESUME_ITEM && out.handle==0xd807 &&
           out.cursor==4 && out.index==16 && out.x==1 && out.y==0);
    assert((us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xd807,0,4,1,0,ram,sizeof ram,&out));
    assert(out.kind==THERON_SCAN_RESUME_ITEM && out.handle==0xd806 &&
           out.cursor==5 && out.index==20);
    assert((us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xd806,0,5,1,0,ram,sizeof ram,&out));
    assert(out.kind==THERON_SCAN_RESUME_GROUND && out.handle==0xffff &&
           out.cursor==30 && out.index==0xff && out.x==1 && out.y==0);
    /* Last slot returns directly to $CDC8 without reloading $36/$37. */
    assert((us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xd806,7,29,2,0,ram,sizeof ram,&out));
    assert(out.kind==THERON_SCAN_RESUME_GROUND && out.handle==0xd806 && out.y==7);
    TheronV1SceneScanResume before=out;
    assert(!(us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xd806,0,30,1,0,ram,sizeof ram,&out));
    assert(!(us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xd806,0,3,1,4,ram,sizeof ram,&out));
    assert(!(us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xd806,0,3,1,0,ram,sizeof ram-1,&out));
    assert(!(us ? theron_v1_scene_scan_resume_us : theron_v1_scene_scan_resume_jp)(&source,0xffff,0,3,1,0,ram,sizeof ram,&out));
    assert(out.kind==before.kind && out.handle==before.handle && out.x==before.x &&
           out.y==before.y && out.cursor==before.cursor && out.index==before.index);
    assert(!(us ? theron_v1_scene_scan_resume_read_jp :
        theron_v1_scene_scan_resume_read_us)(track,(size_t)size,md5,&source));
    track[0]^=1u;
    assert(!(us ? theron_v1_scene_scan_resume_read_us : theron_v1_scene_scan_resume_read_jp)(track,(size_t)size,md5,&source));
    free(track);
    return 0;
}
