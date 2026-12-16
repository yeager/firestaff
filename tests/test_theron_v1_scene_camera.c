#include "theron_v1_scene_camera.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    FILE *f;
    long length;
    uint8_t *bytes;
    const char *md5;
    TheronV1SceneCameraSource source, unchanged;
    TheronV1SceneCameraTarget result, before;
    uint8_t cmd[5] = {0};
    if (argc != 3) return 2;
    md5 = !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO :
          !strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN :
          !strcmp(argv[1],"us-iso") ? THERON_TRACK02_MD5_US_ISO :
          !strcmp(argv[1],"us-bin") ? THERON_TRACK02_MD5_US_BIN : NULL;
    if (!md5 || !(f = fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END) || (length = ftell(f)) <= 0 ||
        fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes,1,(size_t)length,f) != (size_t)length) {
        free(bytes); fclose(f); return 2;
    }
    fclose(f);
    assert(theron_v1_scene_camera_read(bytes,(size_t)length,md5,&source));
    for (unsigned facing=0; facing<4; ++facing) {
        for (unsigned forward=0; forward<256; ++forward) {
            for (unsigned lateral=0; lateral<256; ++lateral) {
                unsigned x=249, y=3;
                cmd[3]=(uint8_t)forward; cmd[4]=(uint8_t)lateral;
                switch (facing) {
                case 0: x+=lateral; y-=forward; break;
                case 1: x+=forward; y+=lateral; break;
                case 2: x-=lateral; y+=forward; break;
                case 3: x-=forward; y-=lateral; break;
                }
                assert(theron_v1_scene_camera_target(&source,249,3,(uint8_t)facing,
                                                     cmd,sizeof cmd,&result));
                assert(result.x == (uint8_t)x && result.y == (uint8_t)y);
                assert(result.final_direction == ((facing+1u)&3u));
            }
        }
    }
    static const uint8_t adjacent_x[4] = {0,1,0,255};
    static const uint8_t adjacent_y[4] = {255,0,1,0};
    for (unsigned facing=0; facing<4; ++facing) {
        assert(theron_v1_scene_camera_adjacent(&source,0,0,(uint8_t)facing,&result));
        assert(result.x == adjacent_x[facing] && result.y == adjacent_y[facing]);
    }
    before = result;
    assert(!theron_v1_scene_camera_adjacent(&source,0,0,4,&result));
    assert(!theron_v1_scene_camera_target(&source,0,0,4,cmd,sizeof cmd,&result));
    assert(!theron_v1_scene_camera_target(&source,0,0,0,cmd,4,&result));
    assert(!memcmp(&result,&before,sizeof result));
    unchanged = source;
    bytes[(size_t)length / 2] ^= 1u;
    assert(!theron_v1_scene_camera_read(bytes,(size_t)length,md5,&source));
    assert(!memcmp(&source,&unchanged,sizeof source));
    free(bytes);
    return 0;
}
