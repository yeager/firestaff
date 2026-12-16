#include "theron_v1_scene_initial_chain.h"
#include "theron_v1_scene_camera.h"
#include "theron_v1_scene_object_selector.h"
#include "theron_v1_startup_runtime_entry.h"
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
    Theron_V1_World *world;
    TheronV1SceneInitialType6 result, before;
    static const uint16_t handles[] = {0xd806,0xd807,0xd808};
    static const uint8_t fields[] = {0x84,0x96,0x90};
    if (argc != 3) return 2;
    md5 = !strcmp(argv[1],"iso") ? THERON_TRACK02_MD5_JP_ISO :
          !strcmp(argv[1],"bin") ? THERON_TRACK02_MD5_JP_BIN : NULL;
    if (!md5 || !(f = fopen(argv[2],"rb"))) return 2;
    if (fseek(f,0,SEEK_END) || (length = ftell(f)) <= 0 ||
        fseek(f,0,SEEK_SET)) { fclose(f); return 2; }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes,1,(size_t)length,f) != (size_t)length) {
        free(bytes); fclose(f); return 2;
    }
    fclose(f);
    world = calloc(1,sizeof *world);
    if (!world) { free(bytes); return 2; }
    theron_v1_world_init(world);
    TheronV1SceneObjectSelectorSource selectors;
    TheronV1SceneCameraSource camera;
    TheronV1SceneCameraTarget adjacent;
    assert(theron_v1_scene_camera_read(bytes, (size_t)length, md5, &camera));
    /* The observed cold query uses party (0,0), facing 1. */
    assert(theron_v1_scene_camera_adjacent(&camera, 0, 0, 1, &adjacent));
    assert(adjacent.x == 1 && adjacent.y == 0);
    assert(theron_v1_scene_object_selector_read(bytes, (size_t)length, md5, &selectors));
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(
        world,bytes,(size_t)length,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    for (unsigned i = 0; i < 3; ++i) {
        assert(theron_v1_scene_initial_type6(world,1,0,adjacent.x,adjacent.y,i,&result));
        assert(result.ground_ref == 0xcc02 && result.ground_ordinal == 3);
        assert(result.handle == handles[i] && result.record_byte2 == fields[i]);
        assert(result.chain_depth == i + 1);
        assert(result.next_ref == (i == 2 ? 0xfffe : handles[i+1]));
        TheronV1SceneObjectSelector selected;
        static const uint8_t expected[] = {0x35, 0x2a, 0x1f};
        assert(theron_v1_scene_object_selector_resolve(&selectors, result.handle,
                                                       result.record_byte2, &selected));
        assert(selected.selector == expected[i]);
        static const uint8_t slots[] = {5,4,3};
        uint8_t slot = 0xff;
        assert(theron_v1_scene_object_selector_slot(&selectors,&selected,true,&slot));
        assert(slot == slots[i]);
    }
    before = result;
    assert(!theron_v1_scene_initial_type6(world,1,0,1,0,3,&result));
    assert(!memcmp(&result,&before,sizeof result));
    assert(!theron_v1_scene_initial_type6(world,1,0,-1,0,0,&result));
    assert(!theron_v1_scene_initial_type6(world,1,0,1,0,100,&result));
    assert(!memcmp(&result,&before,sizeof result));
    /* Reject inconsistent source bytes before publishing a result. */
    for (unsigned i = 0; i < world->source_object_count; ++i) {
        Theron_V1_SourceObjectRecord *record = &world->source_objects[i];
        if (record->dungeon_id == 1 && record->level == 0 &&
            record->x == 1 && record->y == 0 && record->source_ref == 0xcc02) {
            record->raw[0] ^= 1u;
            assert(!theron_v1_scene_initial_type6(world,1,0,1,0,0,&result));
            assert(!memcmp(&result,&before,sizeof result));
            free(world); free(bytes); return 0;
        }
    }
    assert(!"source ground record missing");
    return 1;
}
