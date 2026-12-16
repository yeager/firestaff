#include "theron_v1_boot_scene_runtime.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"
#include "theron_v1_map_chain_step.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static Theron_V1_Viewport viewport;

int main(int argc, char **argv)
{
    if (argc != 4) return 77;
    bool jp = !strcmp(argv[1], "jp"), iso = !strcmp(argv[2], "iso");
    if ((!jp && strcmp(argv[1], "us")) || (!iso && strcmp(argv[2], "bin"))) return 77;
    const char *md5 = jp ? (iso ? THERON_TRACK02_MD5_JP_ISO : THERON_TRACK02_MD5_JP_BIN)
                         : (iso ? THERON_TRACK02_MD5_US_ISO : THERON_TRACK02_MD5_US_BIN);
    FILE *f = fopen(argv[3], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    Theron_V1_BootStartupLaunch launch;
    assert(theron_v1_boot_startup_launch_alloc(".", argv[3], md5, NULL, &launch));
    Theron_V1_BootProfile *profile = launch.profile;
    Theron_V1_World *world = launch.world;
    assert(profile && world && profile->assets_verified &&
        profile->scene_stage_text_source.ready && profile->scene_record_streams.ready);
    if (jp) assert(profile->scene_stage_text_names_jp.ready);
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world, raw,
        length, md5, THERON_DUNGEON_1_AKUTUBA, NULL, 0));
    free(raw); /* All source data needed below is retained by the profile/world. */

    TheronV1BootSceneRuntime runtime = {0}, saved;
    TheronV1BootSceneGate gate = {0};
    TheronV1SceneRecordPayload receipt, old_receipt;
    memset(&receipt, 0xa5, sizeof receipt);
    old_receipt = receipt;
    gate.gate_seed = 0x2943;
    gate.decimal_mode = false;
    const Theron_V1_Level *level = &world->levels[0][0];
    bool found = false;
    for (int y = 0; y < level->height && !found; ++y) {
        for (int x = 0; x < level->width && !found; ++x) {
            world->party.leader_x = x;
            world->party.leader_y = y;
            world->party.leader_dir = 1;
            saved = runtime;
            assert(!theron_v1_boot_scene_begin(profile, world, &runtime, &gate, &receipt));
            assert(!memcmp(&saved, &runtime, sizeof saved));
            assert(!memcmp(&receipt, &old_receipt, sizeof receipt));
            gate.gate_seed = 0x2942;
            found = theron_v1_boot_scene_begin(profile, world, &runtime, &gate, &receipt);
            gate.gate_seed = 0x2943;
        }
    }
    assert(found && runtime.region == (jp ? 1 : 2));
    assert(jp ? runtime.owner.jp.active_count == 1 : runtime.owner.us.active_count == 1);
    assert(!theron_v1_boot_scene_begin(profile, world, &runtime, &gate, &receipt));
    Theron_V1_MapChainStep step = theron_v1_map_chain_step(receipt.record.selected_handle);
    assert(step.type == 2 && step.index < 17 && profile->scene_record_streams.valid[step.index]);
    assert(profile->scene_record_streams.packed[step.index] == receipt.record.packed);
    if (!jp) {
        TheronV1SceneStageTextMeasureUS measure;
        assert(theron_v1_scene_stage_text_measure_us(&profile->scene_stage_text_source,
            &runtime.text_ram_us, 0, &measure));
    }
    if (jp) {
        TheronV1SceneStageTextMeasure measure;
        assert(theron_v1_scene_stage_text_measure_jp(&profile->scene_stage_text_source,
            &runtime.text_ram_jp, 0, &measure));
    }

    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    /* Explicit display register input from the cold-frame geometry test. */
    vdc.ports.registers[0x0b] = 0x27;
    vdc.ports.registers[0x0d] = 0xc7;
    viewport.initialized = 1;
    viewport.fb.data = calloc(1, 1);
    assert(viewport.fb.data);
    uint8_t previous = 0xff, flags[6], rows[16] = {0};
    memcpy(flags, profile->scene_assets.neighbors.initial_flags, sizeof flags);
    int direction = runtime.direction;
    int x = world->party.leader_x;
    world->party.leader_x = x + 1;
    assert(!theron_v1_boot_scene_publish(profile, world, &runtime, &viewport,
        &vdc, &vce, &previous, 0, flags, direction, rows));
    assert(previous == 0xff && !viewport.native_vdc_frame_ready);
    world->party.leader_x = x;
    assert(theron_v1_boot_scene_publish(profile, world, &runtime, &viewport,
        &vdc, &vce, &previous, 0, flags, direction, rows));
    assert(previous == 0 && viewport.native_vdc_frame_ready &&
        viewport.fb.w == 320 && viewport.fb.h == 200);
    TrAssetBundle bundle = {0};
    unsigned char *frame = malloc(320 * 200);
    assert(frame && theron_v1_boot_runtime_render_frame(world, &viewport, &bundle,
        0, 0, frame, 320, 200));
    assert(!memcmp(frame, viewport.fb.data, 320 * 200));
    free(frame); free(viewport.fb.data);
    theron_v1_boot_startup_launch_cleanup(&launch);
    printf("PASS: %s %s authenticated world-to-boot viewport publication\n", argv[1], argv[2]);
    return 0;
}
