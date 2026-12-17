#include "theron_v1_scene_handler_return.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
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
    TheronV1SceneHandlerReturnSource source;
    assert((us ? theron_v1_scene_handler_return_read_us : theron_v1_scene_handler_return_read_jp)(track,(size_t)size,md5,&source));
    TheronV1SceneHandlerReturn out;
    /* Frame 4233: the far frame restores B9=3,4,5 and stacked Y=0. */
    for (unsigned i=0; i<3; ++i) {
        uint16_t handle=(uint16_t)(0xd808u-i);
        assert((us ? theron_v1_scene_handler_return_us : theron_v1_scene_handler_return_jp)(&source,handle,0,(uint8_t)(3+i),&out));
        assert(out.handle==handle && out.pose_y==0 && out.cursor==4+i && out.scan_again);
    }
    assert((us ? theron_v1_scene_handler_return_us : theron_v1_scene_handler_return_jp)(&source,0xd806,7,29,&out));
    assert(out.handle==0xd806 && out.pose_y==7 && out.cursor==30 && !out.scan_again);
    assert(!(us ? theron_v1_scene_handler_return_us : theron_v1_scene_handler_return_jp)(&source,0xd806,0,30,&out));
    assert(!(us ? theron_v1_scene_handler_return_us : theron_v1_scene_handler_return_jp)(&source,0xffff,0,3,&out));
    assert(!(us ? theron_v1_scene_handler_return_us : theron_v1_scene_handler_return_jp)(&source,0xcc02,0,3,&out));
    assert(out.handle==0xd806 && out.pose_y==7 && out.cursor==30 && !out.scan_again);
    assert(!(us ? theron_v1_scene_handler_return_read_jp :
        theron_v1_scene_handler_return_read_us)(track,(size_t)size,md5,&source));
    track[0]^=1u;
    assert(!(us ? theron_v1_scene_handler_return_read_us : theron_v1_scene_handler_return_read_jp)(track,(size_t)size,md5,&source));
    free(track);
    return 0;
}
