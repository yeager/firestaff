#include "theron_v1_boot_scene_runtime.h"
#include "theron_v1_boot_scene_initializing_jp.h"
#include "theron_v1_boot_scene_initializing_us.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"
#include "theron_v1_map_chain_step.h"
#include "theron_v1_startup_display.h"
#include "theron_v1_startup_bat_wait.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static Theron_V1_Viewport viewport;
static uint16_t source_pixels[320 * 200];

static void initialize_display(const Theron_V1_BootProfile *profile)
{
    /* Exercise the source display initialization and its two DMA waits
     * before publishing the scene. The BIOS shadows are explicit inputs. */
    Theron_V1_StartupDisplay display = {0};
    Theron_V1_DisplayGeometryShadows geometry = {0};
    Theron_V1_ColdDisplayShadows cold = {.cr_low = 8};
    uint8_t control = 0;
    assert(theron_v1_startup_display_begin(&display, &profile->scene_assets,
        &geometry, &cold, &vdc, &control));
    assert(theron_v1_startup_display_vblank(&display, &cold, &vdc));
    assert(theron_v1_startup_display_vblank(&display, &cold, &vdc));
    assert(theron_v1_startup_display_bat_call(&display, &profile->scene_assets, &vdc));
    TheronV1SceneClock display_clock = {0};
    Theron_V1_CddaSequence display_sequence = {0};
    TheronV1StartupBatWait wait = {0};
    bool irq_enabled = false;
    for (unsigned pass = 0; pass < 2; ++pass) {
        assert(theron_v1_startup_bat_wait_enter(&wait, &display,
            &profile->scene_vblank_wait_source, &irq_enabled) == THERON_VBLANK_WAIT_SAMPLE);
        assert(irq_enabled);
        assert(theron_v1_scene_vblank_wait_sample(&profile->scene_vblank_wait_source,
            &wait.wait, &display_clock) == THERON_VBLANK_WAIT_PENDING);
        assert(theron_v1_startup_bat_wait_poll(&wait, &display,
            &profile->scene_vblank_wait_source, &display_clock, &irq_enabled,
            &profile->scene_assets, &vdc) == THERON_VBLANK_WAIT_PENDING);
        if (pass) {
            while (vdc.dma.running)
                assert(theron_v1_vdc_device_dma_cycle(&vdc) != THERON_V1_DMA_INVALID);
        }
        assert(theron_v1_scene_clock_irq_begin(&display_clock, &display_sequence, 0));
        (void)theron_v1_scene_clock_irq_route(&display_clock, 0);
        assert(theron_v1_scene_clock_irq_finish(&display_clock));
        assert(theron_v1_startup_bat_wait_poll(&wait, &display,
            &profile->scene_vblank_wait_source, &display_clock, &irq_enabled,
            &profile->scene_assets, &vdc) == THERON_VBLANK_WAIT_DONE);
        assert(!irq_enabled);
    }
    assert(theron_v1_startup_bat_wait_enter(&wait, &display,
        &profile->scene_vblank_wait_source, &irq_enabled) == THERON_VBLANK_WAIT_INVALID);
    assert(display.phase == THERON_STARTUP_DISPLAY_READY);
}

/* The independently retained stream and stage projections must agree for
 * every record admitted to the bounded stage-copy path. */
static void check_stage_streams(const Theron_V1_BootProfile *profile, bool jp)
{
    const TheronV1SceneRecordStreams *streams = &profile->scene_record_streams;
    const uint8_t *valid = jp ? profile->scene_stage_text_names_jp.valid :
                                profile->scene_stage_text_names_us.valid;
    const uint8_t *name_size = jp ? profile->scene_stage_text_names_jp.name_size :
                                    profile->scene_stage_text_names_us.name_size;
    const uint8_t *aux_size = jp ? profile->scene_stage_text_names_jp.auxiliary_size :
                                   profile->scene_stage_text_names_us.auxiliary_size;
    const uint16_t *packed = jp ? profile->scene_stage_text_names_jp.packed :
                                  profile->scene_stage_text_names_us.packed;
    const uint8_t (*names)[8] = jp ? profile->scene_stage_text_names_jp.names :
                                     profile->scene_stage_text_names_us.names;
    const uint8_t (*aux)[20] = jp ? profile->scene_stage_text_names_jp.auxiliary :
                                      profile->scene_stage_text_names_us.auxiliary;
    unsigned admitted = 0;
    for (unsigned i = 0; i < 17; ++i) {
        if (!valid[i]) continue;
        ++admitted;
        assert(streams->valid[i] && streams->first_three_fit[i] &&
               streams->packed[i] == packed[i]);
        uint8_t fields[2][20] = {{0}};
        unsigned field = 0, n = 0, a = 0;
        for (unsigned j = 0; j < streams->length[i] && field < 3; ++j) {
            uint8_t c = streams->bytes[i][j];
            if (c == 0x0a) { ++field; continue; }
            if (!field) { assert(n < 7); fields[0][n++] = c; }
            else { assert(a < 19); fields[1][a++] = c; }
        }
        assert(field == 3 && name_size[i] == n + 1 && aux_size[i] == a + 1);
        assert(!memcmp(names[i], fields[0], n + 1));
        assert(!memcmp(aux[i], fields[1], a + 1));
    }
    assert(admitted == 8);
}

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
    else assert(profile->scene_stage_text_names_us.ready);
    check_stage_streams(profile, jp);
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world, raw,
        length, md5, THERON_DUNGEON_1_AKUTUBA, NULL, 0));
    free(raw); /* All source data needed below is retained by the profile/world. */
    assert(profile->scene_vblank_wait_source.ready);
    assert(profile->scene_vblank_wait_source.jp == jp);
    assert(profile->scene_palette_selector_source.region == (jp ? 1u : 2u));
    assert(profile->scene_sprite_palette_source.tag != 0u);
    assert((profile->scene_palette_cycle_source.tag != 0u) == jp);
    assert((profile->scene_ground_write_source.tag != 0u) == jp);
    assert((profile->scene_ground_chain_source.tag != 0u) == jp);
    assert((profile->scene_post_ground_source.tag != 0) == jp);

    TheronV1BootSceneRuntime cold_runtime;
    memset(&cold_runtime, 0, sizeof cold_runtime);
    /* The staged world has already resolved the initial teleporter. The
     * source gate at frame 4232 used the earlier initializer pose. */
    {
        assert(world->party.leader_x == 2 && world->party.leader_y == 3 &&
               world->party.leader_dir == 1);
        TheronV1SceneClock clock = {0};
        Theron_V1_CddaSequence sequence = {0};
        TheronV1BootSceneRuntime unchanged = {0};
        TheronV1SceneRecordPayload cold_receipt;
        uint8_t overrides[7] = {0};
        assert(!theron_v1_boot_scene_begin_cold(profile, world, &cold_runtime, &clock,
            overrides, false, &cold_receipt));
        assert(!memcmp(&cold_runtime, &unchanged, sizeof cold_runtime));
        assert(theron_v1_scene_clock_seed_first(&clock));
        assert(theron_v1_scene_clock_seed_second(&clock));
        assert(theron_v1_scene_clock_wait_begin(&clock));
        assert(theron_v1_scene_clock_irq_begin(&clock, &sequence, 0));
        (void)theron_v1_scene_clock_irq_route(&clock, 0);
        assert(theron_v1_scene_clock_irq_finish(&clock));
        assert(theron_v1_scene_clock_wait_poll(&clock));
        assert(theron_v1_scene_clock_clear(&clock));
        assert(!theron_v1_boot_scene_begin_clock(profile, world, &cold_runtime, &clock,
            overrides, false, &cold_receipt));
        ++world->party.leader_x;
        assert(!theron_v1_boot_scene_begin_cold(profile, world, &cold_runtime, &clock,
            overrides, false, &cold_receipt));
        --world->party.leader_x;
        {
            TheronV1SceneStartupWait startup = {0};
            TheronV1SceneStartupWaitRam ram = {0};
            memset(&clock, 0, sizeof clock);
            assert(theron_v1_scene_clock_seed_first(&clock));
            assert(theron_v1_scene_clock_seed_second(&clock));
            assert(theron_v1_scene_startup_wait_begin(&profile->scene_startup_source,
                &profile->scene_vblank_wait_source, &startup, &clock, &ram) ==
                THERON_STARTUP_CALL_4190);
            bool initialized = jp
                ? theron_v1_boot_scene_initializing_jp(profile, world, &cold_runtime,
                    &startup, &clock, overrides, false, &cold_receipt)
                : theron_v1_boot_scene_initializing_us(profile, world, &cold_runtime,
                    &startup, &clock, overrides, false, &cold_receipt);
            assert(initialized);
            assert(clock.phase == THERON_SCENE_CLOCK_SEEDED);
            assert((uint16_t)(clock.rng.state_28b9 | clock.rng.state_28ba << 8u) ==
                (jp ? cold_runtime.owner.jp.random_seed : cold_runtime.owner.us.random_seed));
        }
        assert(cold_runtime.x == 0 && cold_runtime.y == 0 && cold_runtime.direction == 1);
        assert(cold_receipt.ground_ref == 0x0400u);
        assert(cold_runtime.world_x == 2 && cold_runtime.world_y == 3 && cold_runtime.world_direction == 1);
        assert(world->party.leader_x == 2 && world->party.leader_y == 3 &&
               world->party.leader_dir == 1);
    }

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
    {
        TheronV1SceneClock clock = {0};
        Theron_V1_CddaSequence sequence = {0};
        TheronV1BootSceneRuntime from_clock = {0}, unchanged = {0};
        TheronV1SceneRecordPayload clock_receipt;
        assert(!theron_v1_boot_scene_begin_clock(profile, world, &from_clock,
            &clock, gate.override_267c, false, &clock_receipt));
        assert(!memcmp(&from_clock, &unchanged, sizeof unchanged));
        assert(theron_v1_scene_clock_seed_first(&clock));
        assert(theron_v1_scene_clock_seed_second(&clock));
        assert(theron_v1_scene_clock_wait_begin(&clock));
        assert(!theron_v1_scene_clock_wait_poll(&clock));
        assert(theron_v1_scene_clock_irq_begin(&clock, &sequence, 0));
        (void)theron_v1_scene_clock_irq_route(&clock, 0);
        assert(theron_v1_scene_clock_irq_finish(&clock));
        assert(theron_v1_scene_clock_wait_poll(&clock));
        assert(theron_v1_scene_clock_clear(&clock));
        ++clock.rng.state_28bb;
        assert(!theron_v1_boot_scene_begin_clock(profile, world, &from_clock,
            &clock, gate.override_267c, false, &clock_receipt));
        assert(!memcmp(&from_clock, &unchanged, sizeof unchanged));
        --clock.rng.state_28bb;
        assert(theron_v1_boot_scene_begin_clock(profile, world, &from_clock,
            &clock, gate.override_267c, false, &clock_receipt));
        assert(!memcmp(&from_clock, &runtime, sizeof runtime));
        assert(!memcmp(&clock_receipt, &receipt, sizeof receipt));
    }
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
    if (jp) {
        TheronV1ScenePaletteInitialBank live = profile->scene_palette_initial;
        TheronV1ScenePaletteBank bank;
        TheronV1ScenePaletteOwner palette = {0};
        TheronV1SceneIrqPalette queue = {0};
        uint8_t mpr3 = 0, scratch[64];
        assert(theron_v1_scene_palette_initial_bank_view(&live, &bank));
        assert(theron_v1_scene_background_begin(&palette,
            &profile->scene_palette_owner_source, 0x68, &bank, &mpr3, scratch,
            &queue) == THERON_PALETTE_OWNER_WAIT_FIRST);
        assert(theron_v1_scene_irq_palette_flush(&queue, scratch, sizeof scratch, &vce));
        assert(theron_v1_scene_background_after_first_wait(&palette, scratch, &queue) ==
            THERON_PALETTE_OWNER_WAIT_SECOND);
        assert(theron_v1_scene_irq_palette_flush(&queue, scratch, sizeof scratch, &vce));
        assert(theron_v1_scene_background_after_second_wait(&palette) ==
            THERON_PALETTE_OWNER_DONE);
        assert(vce.colors[0x10] == ((live.bytes[0xbf7] |
            (uint16_t)live.bytes[0xbf8] << 8u) & 0x1ffu));
    }
    initialize_display(profile);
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
    assert(theron_v1_vdc_device_render_frame(&vdc,
        vdc.ports.registers[7] & 0x3ffu, vdc.ports.registers[8] & 0x1ffu,
        320, 200, source_pixels, 320, 320 * 200));
    bool nonzero = false;
    for (size_t i = 0; i < 320 * 200; ++i) {
        assert(viewport.fb.data[i] < viewport.host_palette_source_count);
        assert(viewport.host_palette_source_indices[viewport.fb.data[i]] == source_pixels[i]);
        nonzero |= source_pixels[i] != 0;
    }
    assert(nonzero);
    TrAssetBundle bundle = {0};
    unsigned char *frame = malloc(320 * 200);
    assert(frame && theron_v1_boot_runtime_render_frame(world, &viewport, &bundle,
        0, 0, frame, 320, 200));
    assert(!memcmp(frame, viewport.fb.data, 320 * 200));
    /* Re-enter the actual cold scene with its separate initializer pose.
     * The native world remains at its already staged teleport destination. */
    world->party.leader_x = 2;
    world->party.leader_y = 3;
    world->party.leader_dir = 1;
    theron_v1_vdc_device_init(&vdc);
    initialize_display(profile);
    previous = 0xffu;
    memcpy(flags, profile->scene_assets.neighbors.initial_flags, sizeof flags);
    assert(theron_v1_boot_scene_publish(profile, world, &cold_runtime, &viewport,
        &vdc, &vce, &previous, 0, flags, cold_runtime.direction, rows));
    assert(previous == 0 && viewport.native_vdc_frame_ready);
    assert(world->party.leader_x == 2 && world->party.leader_y == 3 &&
           world->party.leader_dir == 1);
    free(frame); free(viewport.fb.data);
    theron_v1_boot_startup_launch_cleanup(&launch);
    printf("PASS: %s %s authenticated world-to-boot viewport publication\n", argv[1], argv[2]);
    return 0;
}
