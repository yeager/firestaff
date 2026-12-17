#include "theron_v1_scene_post_ground.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc!=3) return 2;
    const char *md5=!strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN :
        !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO :
        !strcmp(argv[1],"us-bin") ? THERON_TRACK02_MD5_US_BIN :
        !strcmp(argv[1],"us-iso") ? THERON_TRACK02_MD5_US_ISO : NULL;
    FILE *f;
    if (!md5 || !(f=fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END)) { fclose(f); return 2; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    uint8_t *media=malloc((size_t)n);
    if (!media || fread(media,1,(size_t)n,f)!=(size_t)n) {
        free(media); fclose(f); return 2;
    }
    fclose(f);
    bool us=!strcmp(argv[1],"us-bin") || !strcmp(argv[1],"us-iso");
    TheronV1ScenePostGroundSource source;
    if (us) {
        assert(theron_v1_scene_post_ground_read_us(media,(size_t)n,md5,&source));
        TheronV1ScenePostGroundStateUS state={1,0,0xff,0xaf,{1,2,3},{4,5,6}};
        assert(theron_v1_scene_post_ground_initial_us(&source,&state));
        assert(!memcmp(state.old_292b,state.new_292e,3));
        TheronV1ScenePostGroundStateUS before=state;
        state.selected_2df4=1;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        state=before; state.previous_2e3a=0;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        state=before; state.stage0_bounds=0;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        state=before; state.count_da=2;
        assert(!theron_v1_scene_post_ground_initial_us(&source,&state));
        assert(!memcmp(state.new_292e,before.new_292e,3));
        TheronV1ScenePostGroundState jp={1,0,0xff,0xaf,{1,2,3},{4,5,6}};
        assert(!theron_v1_scene_post_ground_initial_jp(&source,&jp));
        media[0]^=1u;
        assert(!theron_v1_scene_post_ground_read_us(media,(size_t)n,md5,&source));
        free(media);
        return 0;
    }
    assert(theron_v1_scene_post_ground_read_jp(media,(size_t)n,md5,&source));
    /* Cold path inputs, with distinct bytes to exercise the TII copy. */
    TheronV1ScenePostGroundState state={1,0,0xff,0xaf,{1,2,3},{4,5,6}};
    assert(theron_v1_scene_post_ground_initial_jp(&source,&state));
    assert(!memcmp(state.old_292b,state.new_292e,3));
    TheronV1ScenePostGroundState before=state;
    state.selected_2df3=1;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    state=before; state.previous_2e39=0;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    state=before; state.stage0_bounds=0;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    state=before; state.count_da=2;
    assert(!theron_v1_scene_post_ground_initial_jp(&source,&state));
    assert(!memcmp(state.new_292e,before.new_292e,3));
    media[0]^=1u;
    assert(!theron_v1_scene_post_ground_read_jp(media,(size_t)n,md5,&source));
    free(media);
    return 0;
}
