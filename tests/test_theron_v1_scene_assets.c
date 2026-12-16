#include "theron_v1_scene_assets.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    TheronV1SceneAssets assets, before;
    TheronV1SceneInitialSource initial;
    TheronV1SceneStageBandsSource bands;
    TheronV1SceneDrawDispatchSource dispatch;
    TheronV1SceneNeighborSource neighbors;
    TheronV1SceneSurfaces surfaces;
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    assert(theron_v1_scene_initial_read(raw, (size_t)length, argv[2], &initial));
    assert(theron_v1_scene_read_surfaces(raw, (size_t)length, argv[2], &surfaces));
    assert(theron_v1_scene_stage_bands_read(raw, (size_t)length, argv[2], &bands));
    assert(theron_v1_scene_draw_dispatch_read(raw, (size_t)length, argv[2], &dispatch));
    assert(theron_v1_scene_neighbors_read(raw, (size_t)length, argv[2], &neighbors));
    assert(theron_v1_scene_assets_read(raw, (size_t)length, argv[2], &assets));
    assert(assets.ready && !strcmp(assets.track02_md5, argv[2]));
    TheronV1SceneBatInitSource bat_init;
    assert(theron_v1_scene_bat_init_read(raw, (size_t)length, argv[2], &bat_init));
    assert(!memcmp(&assets.bat_init, &bat_init, sizeof bat_init));
    bool jp = !strcmp(argv[2], THERON_TRACK02_MD5_JP_BIN) ||
              !strcmp(argv[2], THERON_TRACK02_MD5_JP_ISO);
    assert(assets.object_selector_ready == jp);
    if (jp) {
        TheronV1SceneObjectSelector selected;
        assert(theron_v1_scene_object_selector_resolve(&assets.object_selector,
                                                      0xd806u, 0x84u, &selected));
        assert(selected.selector == 0x35u && selected.descriptor_address == 0x7c4cu);
        TheronV1SceneCameraTarget target;
        assert(theron_v1_scene_camera_adjacent(&assets.camera, 0, 0, 1, &target));
        assert(target.x == 1 && target.y == 0 && target.final_direction == 1);
    }
    before = assets;
    /* A change outside the decoded windows must fail whole-image identity. */
    raw[0] ^= 1u;
    assert(!theron_v1_scene_assets_read(raw, (size_t)length, argv[2], &assets));
    assert(!memcmp(&assets, &before, sizeof assets));
    assert(!theron_v1_scene_assets_read(raw, (size_t)length - 1u, argv[2], &assets));
    free(raw);
    assert(!memcmp(&assets.initial, &initial, sizeof initial));
    assert(!memcmp(&assets.stage_bands, &bands, sizeof bands));
    assert(!memcmp(&assets.draw_dispatch, &dispatch, sizeof dispatch));
    assert(!memcmp(&assets.neighbors, &neighbors, sizeof neighbors));
    assert(!memcmp(&assets.surfaces, &surfaces, sizeof surfaces));
    puts("PASS: verified scene assets survive source buffer release");
    return 0;
}
