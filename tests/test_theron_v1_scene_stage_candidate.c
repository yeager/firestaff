#include "theron_v1_scene_stage_candidate.h"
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
    TheronV1SceneStageSource source, unchanged;
    uint8_t stage = 0xff;
    /* Descriptor bytes observed through $D806/$D807/$D808. */
    const uint8_t descriptors[][5] = {
        {0x35,0x06,0x00,0x20,0x04},
        {0x2a,0x12,0x00,0x10,0x04},
        {0x1f,0x11,0x00,0x08,0x04}
    };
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
    assert(theron_v1_scene_stage_read(bytes,(size_t)length,md5,&source));
    for (unsigned i=0; i<3; ++i) {
        assert(theron_v1_scene_stage_candidate(&source,descriptors[i],5,&stage));
        assert(stage == 5u-i);
    }
    for (unsigned mask=0; mask<65536; ++mask) {
        uint8_t desc[5] = {0,0,0,(uint8_t)mask,(uint8_t)(mask>>8)};
        unsigned expected = mask & 2 ? 2 : mask & 8 ? 3 :
                            mask & 16 ? 4 : mask & 32 ? 5 : 255;
        stage = 0xff;
        bool found = theron_v1_scene_stage_candidate(&source,desc,5,&stage);
        assert(found == (expected != 255));
        assert(stage == expected);
    }
    stage = 0xff;
    assert(!theron_v1_scene_stage_candidate(&source,descriptors[0],4,&stage));
    assert(!theron_v1_scene_stage_candidate(NULL,descriptors[0],5,&stage));
    assert(stage == 0xff);
    unchanged = source;
    bytes[(size_t)length / 2] ^= 1u;
    assert(!theron_v1_scene_stage_read(bytes,(size_t)length,md5,&source));
    assert(!memcmp(&source,&unchanged,sizeof source));
    free(bytes);
    return 0;
}
