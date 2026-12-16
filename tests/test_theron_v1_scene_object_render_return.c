#include "theron_v1_scene_object_render_return.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    const char *md5 = !strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN :
                      !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO : NULL;
    FILE *f;
    if (!md5 || !(f = fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long length = ftell(f);
    if (length <= 0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *track = malloc((size_t)length);
    if (!track || fread(track,1,(size_t)length,f) != (size_t)length) {
        free(track); fclose(f); return 2;
    }
    fclose(f);
    TheronV1SceneObjectRenderReturnSource source;
    assert(theron_v1_scene_object_render_return_read_jp(track,(size_t)length,md5,&source));
    uint8_t counter = 0xfe;
    /* Cold JP: stages 5,4,3, direction 0, DB=0, bounds=$00AF, B8=0. */
    for (unsigned stage = 5; stage >= 3; --stage)
        assert(theron_v1_scene_object_render_return_jp(&source,stage,0,0,0x00af,0,&counter));
    assert(counter == 1);
    assert(!theron_v1_scene_object_render_return_jp(&source,1,0,0,0xaf,0,&counter));
    assert(!theron_v1_scene_object_render_return_jp(&source,10,0,0,0xaf,0,&counter));
    assert(!theron_v1_scene_object_render_return_jp(&source,5,0,1,0xaf,0,&counter));
    assert(!theron_v1_scene_object_render_return_jp(&source,5,0,0,0,0,&counter));
    assert(!theron_v1_scene_object_render_return_jp(&source,5,0,0,0xaf,1,&counter));
    assert(counter == 1);
    track[0] ^= 1u;
    assert(!theron_v1_scene_object_render_return_read_jp(track,(size_t)length,md5,&source));
    free(track);
    return 0;
}
