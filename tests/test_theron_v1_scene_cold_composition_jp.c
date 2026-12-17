/* Optional authentic-media integration test. Usage
 *   test_theron_v1_scene_cold_composition_jp bin|iso TRACK RUN30_BEFORE_RAM
 * Returns 77 for an unsupported identity. Track identity is checked by
 * the source readers. The private RAM capture is not shipped with the test.
 *
 * The captured RAM independently checks the source-derived scan window,
 * first-stage selection and fill bytes. Physical banks are initialized from
 * authenticated Track 02 and mutated by the native detach/ground path.
 * IRQ delivery and BIOS display shadows are explicit test inputs.
 * This is not a full CPU or hardware-frame replay.
 */
#include "theron_v1_boot_scene_initializing_jp.h"
#include "theron_v1_boot_scene_c807_jp.h"
#include "theron_v1_boot_scene_cold_shadows_jp.h"
#include "theron_v1_scene_cold_schedule_jp.h"
#include "theron_v1_scene_draw_gate_source.h"
#include "theron_v1_scene_cold_scan_jp.h"
#include "theron_v1_scene_cold_scan_run_jp.h"
#include "theron_v1_scene_initial_slots_jp.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_scene_live_stages.h"
#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_startup_display.h"
#include "theron_v1_startup_bat_wait.h"
#include "theron_v1_track02.h"
#include "asset_status_m12.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Theron_V1_VdcDevice vdc,reference_vdc;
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

typedef struct {
    const Theron_V1_BootProfile *profile;
    const Theron_V1_World *world;
    TheronV1BootSceneRuntime *runtime;
    TheronV1SceneClock *clock;
    TheronV1SceneRecordPayload *receipt;
    const TheronV1SceneColdScanSource *scan_source;
    const TheronV1SceneColdRunSource *run_source;
    const TheronV1SceneInitialSlotsSource *initial_slots;
    const uint8_t *ram;
    struct Bank *bank;
    unsigned outer,inner,writes;
    uint64_t hash;
    const TheronV1SceneColdShadowsSource *shadow_source;
    TheronV1SceneColdShadows shadows;
    uint8_t flags[6],mode;
    uint8_t cold_fill[2]; /* $3985/$3986 from the cold-loaded Track 02 sector. */
    uint8_t override_267c[7];
} Context;
typedef struct Bank { uint8_t bytes[2][8192]; } Bank;
/* This cold fixture supplies the initial map's columns and reference table.
 * A live scene must instead expose its current source-owned values. */
typedef struct {
    const Theron_V1_World *world;
    uint8_t column[THERON_MAX_MAP_SIZE];
} SquareFixture;
static bool square_view(void *opaque,uint8_t x,uint8_t y,TheronV1SceneColdSquare *out)
{
    SquareFixture *f=opaque;
    const Theron_V1_World *w=f->world;
    unsigned d=(unsigned)w->current_dungeon-1u, l=(unsigned)w->current_level;
    if (d>=THERON_DUNGEON_COUNT || l>=THERON_MAX_LEVELS_PER_DUNGEON) return false;
    const Theron_V1_Level *map=&w->levels[d][l];
    if (x>=map->width || y>=map->height || map->height>THERON_MAX_MAP_SIZE) return false;
    unsigned col=map->source_cumulative_column_items/2u+x;
    if (col>=w->source_column_thing_count_total[d] || col>=256u) return false;
    for (int row=0;row<map->height;++row) f->column[row]=map->source_tiles[row][x];
    *out=(TheronV1SceneColdSquare){f->column,(size_t)map->height,
        w->source_initial_ground_columns[d][col],w->source_initial_ground_refs[d],
        w->source_initial_ground_ref_count[d]};
    return true;
}

static bool bank_view(void *opaque, uint8_t bank, TheronV1SceneGroundBank *out)
{
    if (bank<0x74u || bank>0x75u) return false;
    Bank *b=opaque;
    *out=(TheronV1SceneGroundBank){bank,b->bytes[bank-0x74u],sizeof b->bytes[0]};
    return true;
}
/* Fresh BRAM fixture, following Mednafen 1.32.1 pce_fast/huc.cpp
 * BRAM_Init_String and its initialization before LoadSaveMemory.
 * No external .sav is supplied in this test. Saved BRAM is caller-owned
 * and must be loaded separately for a resumed session. */
static void cold_fresh_override(uint8_t out[7],uint8_t entry_a)
{
    uint8_t bram[2048];
    static const uint8_t header[8]={'H','U','B','M',0x00,0x88,0x10,0x80};
    memset(bram,0,sizeof bram);
    memcpy(bram,header,sizeof header);
    /* BIOS $FD1B/$FD1D copies BRAM $20..$26 to $267C..$2682.
     * $3892 masks the first byte to bit 7, then $3895..$3899
     * ORs the A saved at $3808. entry_a is a controlled CPU input,
     * observed as $00 in the private cold replay. */
    memcpy(out,bram+0x20,7);
    out[0]=(uint8_t)((out[0]&0x80u)|entry_a);
}
static void tick(TheronV1SceneClock *clock)
{
    Theron_V1_CddaSequence sequence={0};
    assert(theron_v1_scene_clock_irq_begin(clock,&sequence,0));
    assert(theron_v1_scene_clock_irq_route(clock,1)==THERON_V1_CDDA_IRQ_BUSY);
    assert(theron_v1_scene_clock_irq_finish(clock));
}
static void observe(void *opaque,uint16_t address,uint16_t word)
{
    Context *c=opaque;
    c->hash=(c->hash ^ (((uint32_t)address<<16)|word))*UINT64_C(1099511628211);
    ++c->writes;
}
static bool allocator(void *opaque,TheronV1SceneColdScheduleJP *s)
{
    Context *c=opaque;
    ++c->inner;
    assert(theron_v1_scene_cold_schedule_in_4200_jp(s) && c->mode==1);
    assert(!memcmp(c->override_267c,c->ram+0x67c,sizeof c->override_267c));
    assert(theron_v1_boot_scene_initializing_jp(c->profile,c->world,c->runtime,
        &s->startup,c->clock,c->override_267c,false,c->receipt));
    TheronV1SceneStageOwnerJP *owner=&c->runtime->owner.jp;
    assert(owner->busy==1 && owner->active_count==1 && owner->slots[0].flags==4);
    assert(theron_v1_scene_cold_shadows_stage_jp(c->shadow_source,&c->shadows,0));
    assert(c->clock->rng.state_28b9==0x1a && c->clock->rng.state_28ba==0x62);
    /* The source has not yet reached the $CD8C busy clear. */
    assert(!theron_v1_boot_scene_draw_c807_jp(c->profile,c->world,c->runtime,
        &vdc,c->mode,0,&c->shadows.previous_stage,c->flags,0,c->shadows.rows));
    assert(c->shadows.previous_stage==0xff && !c->writes);
    TheronV1SceneDrawGate gate={.mode=c->mode,.count_00da=owner->active_count,
        .busy=owner->busy,.x_0040=(uint8_t)c->runtime->x,
        .y_0041=(uint8_t)c->runtime->y,.direction_003f=(uint8_t)c->runtime->direction};
    TheronV1SceneDrawGateCall call;
    assert(theron_v1_scene_draw_gate_source(&gate,false,&call));
    assert(call.route==THERON_SCENE_DRAW_GATE_CALL_50AF && gate.selector_00bb==0xa0 &&
           gate.index_00ba==0 && !gate.busy);
    owner->busy=gate.busy; /* $CD8C clears $2DF9 before $50AF. */
    const uint8_t *ram=c->ram;
    assert(ram[0xefb]==c->mode && ram[0xda]==owner->active_count &&
           ram[0x40]==gate.x_0040 && ram[0x41]==gate.y_0041 &&
           ram[0x3f]==gate.direction_003f);
    assert(ram[0xe39]==c->shadows.previous_stage &&
           ram[0x957]==c->shadows.direction[0] &&
           ram[0xcfb]==c->shadows.rows[0] &&
           ram[0x977]==owner->slots[0].bound_2977 &&
           ram[0x97b]==owner->slots[0].bound_297b);
    TheronV1SceneColdScan scan;
    uint8_t mpr=0;
    TheronV1SceneCameraTarget target;
    assert(theron_v1_scene_camera_adjacent(&c->scan_source->scan.scan.camera,
        gate.x_0040,gate.y_0041,gate.direction_003f,&target));
    uint8_t slots[THERON_SCENE_INITIAL_SLOTS_WINDOW_SIZE];
    /* $3810 TAI fills $2702..$37FF from $3985/$3986.
     * The cold writer trace shows only direction zero is subsequently
     * overwritten by $D54D/$D552 and $D811/$D816 in this window. */
    for (unsigned i=0;i<sizeof slots;++i)
        slots[i]=c->cold_fill[(0x2c0bu+i-0x2702u)&1u];
    unsigned slot_count=0;
    assert(theron_v1_scene_initial_slots_jp(c->initial_slots,c->world,
        c->world->current_dungeon,c->world->current_level,target.x,target.y,
        (uint8_t)(owner->active_count-1u),slots,sizeof slots,&slot_count));
    assert(slot_count==3 && !memcmp(slots,ram+0xc0b,0xf0u));
    assert(theron_v1_scene_cold_scan_begin_jp(c->scan_source,c->mode,
        owner->active_count,gate.x_0040,gate.y_0041,gate.direction_003f,
        slots,0xf0,&scan));
    Bank initial_bank=*c->bank;
    static const uint16_t handles[]={0xd808,0xd807,0xd806};
    for (unsigned i=0;i<3;i++) {
        assert(scan.route==THERON_COLD_SCAN_HANDLER && scan.handle==handles[i] &&
            scan.cursor==i+3u && scan.x==1u && scan.y==0u);
        uint16_t ground;
        assert(theron_v1_world_initial_ground_ref(c->world,c->world->current_dungeon,
            c->world->current_level,scan.x,scan.y,&ground,NULL) && ground==0xcc02u);
        Bank before=*c->bank;
        /* $50AF stores incoming X to $32 at $50BA. The sampled
         * $D806..$D808 cold handlers do not rewrite it before return. */
        assert(target.x==ram[0x32]);
        assert(theron_v1_scene_cold_scan_detach_resume_jp(c->scan_source,&scan,
            ground,target.x,slots,0xf0,bank_view,c->bank,&mpr,&scan));
        assert(memcmp(&before,c->bank,sizeof before)!=0);
    }
    assert(scan.route==THERON_COLD_SCAN_GROUND && scan.cursor==30u);
    int dungeon=c->world->current_dungeon, level=c->world->current_level;
    assert(dungeon==1 && level==0 && scan.x<THERON_MAX_MAP_SIZE);
    const Theron_V1_Level *map=&c->world->levels[0][level];
    unsigned column=map->source_cumulative_column_items/2u+scan.x;
    assert(column<c->world->source_column_thing_count_total[0] &&
        column<256u && scan.y<(unsigned)map->height);
    /* $DA, $2E39 and the stage-zero bounds are owned by the
     * initialization/shadow projections. Check them against the capture
     * independently before passing their live values to the ground path. */
    uint16_t bounds=(uint16_t)(owner->slots[0].bound_2977 |
        (uint16_t)owner->slots[0].bound_297b<<8);
    assert(owner->active_count==ram[0xda] &&
        c->shadows.previous_stage==ram[0xe39] &&
        bounds==(uint16_t)(ram[0x977]|(uint16_t)ram[0x97b]<<8));
    /* $CC00 increments $DA. With $DA=1, $CC08 CLX supplies
     * X=0 to the $CC09 far call. $CF02 preserves X through $453A,
     * stores it to $BB and $CF46/$CF48 commits it to $2DF3. */
    assert(owner->active_count==1u);
    uint8_t first_stage=(uint8_t)(owner->active_count-1u);
    assert(first_stage==ram[0xdf3]);
    TheronV1ScenePostGroundState post={.count_da=owner->active_count,
        .selected_2df3=first_stage,.previous_2e39=c->shadows.previous_stage,
        .stage0_bounds=bounds};
    /* $3810 TAI $3985,$2702,$10FE writes $292B from
     * $3986, then $292C from $3985 and $292D from $3986.
     * The cold-loaded sector supplies the source pair. The old
     * destination is independently checked against the capture. */
    post.old_292b[0]=c->cold_fill[1];
    post.old_292b[1]=c->cold_fill[0];
    post.old_292b[2]=c->cold_fill[1];
    assert(!memcmp(post.old_292b,ram+0x92b,3));
    /* $CDF9 overwrites all three $292E bytes before any consumer. */
    uint8_t live_column[THERON_MAX_MAP_SIZE];
    for (int y=0;y<map->height;y++) live_column[y]=map->source_tiles[y][scan.x];
    assert(theron_v1_scene_cold_scan_ground_jp(c->scan_source,&scan,c->world,
        dungeon,level,live_column,(size_t)map->height,
        c->world->source_initial_ground_columns[0][column],
        c->world->source_initial_ground_refs[0],
        c->world->source_initial_ground_ref_count[0],bank_view,c->bank,&mpr,
        &post,&scan));
    SquareFixture squares={.world=c->world};
    TheronV1ScenePostGroundState run_post={.count_da=owner->active_count,
        .selected_2df3=first_stage,.previous_2e39=c->shadows.previous_stage,
        .stage0_bounds=bounds};
    run_post.old_292b[0]=c->cold_fill[1];
    run_post.old_292b[1]=c->cold_fill[0];
    run_post.old_292b[2]=c->cold_fill[1];
    TheronV1SceneColdScan run_scan={0};
    uint8_t run_mpr=0;
    assert(theron_v1_scene_cold_run_jp(c->run_source,c->world,c->mode,
        owner->active_count,gate.x_0040,gate.y_0041,gate.direction_003f,
        target.x,slots,0xf0,square_view,&squares,bank_view,&initial_bank,
        &run_mpr,&run_post,&run_scan));
    assert(run_scan.route==scan.route && run_scan.handle==scan.handle &&
        run_mpr==mpr && !memcmp(&initial_bank,c->bank,sizeof initial_bank) &&
        !memcmp(&run_post,&post,sizeof post));
    assert(scan.route==THERON_COLD_SCAN_DRAW_C807 && scan.handle==0xcc02u &&
        mpr==0x74u && !memcmp(post.old_292b,post.new_292e,3));
    assert(post.previous_2e39==c->shadows.previous_stage && post.selected_2df3==0);
    /* The trace supplies the live scan/handler-return RAM, not an IRQ
     * emulation. The two IRQs below are explicit calls at the measured
     * boundaries, not inferred from host time. */
    tick(c->clock); tick(c->clock);
    assert(c->clock->timer_28b7==9 && c->mode==1);
    /* Compare the adapter's ordered writes and final device with the
     * independent direct source-ordered draw at the same live boundary. */
    reference_vdc=vdc;
    Context reference={0};
    uint8_t ref_previous=c->shadows.previous_stage,ref_flags[6];
    memcpy(ref_flags,c->flags,sizeof ref_flags);
    theron_v1_vdc_device_set_vwr_observer(&reference_vdc,observe,&reference);
    assert(theron_v1_scene_initial_draw_with_ram_jp(&reference_vdc,
        &c->profile->scene_assets,&c->profile->compact_font,
        &c->profile->scene_stage_text_source,&c->runtime->text_ram_jp,
        owner->slots,owner->active_count,&ref_previous,0,ref_flags,0,c->shadows.rows));
    assert(theron_v1_boot_scene_cold_draw_jp(c->shadow_source,c->profile,c->world,
        c->runtime,&vdc,&c->shadows,c->flags,c->mode,0));
    assert(c->shadows.previous_stage==0 && c->writes==3392 && owner->slots[0].flags==4);
    assert(c->writes==reference.writes && c->hash==reference.hash &&
        c->shadows.previous_stage==ref_previous && !memcmp(c->flags,ref_flags,sizeof ref_flags));
    assert(!memcmp(vdc.vram,reference_vdc.vram,sizeof vdc.vram) &&
        !memcmp(&vdc.ports,&reference_vdc.ports,sizeof vdc.ports));
    tick(c->clock);
    assert(theron_v1_scene_stage_mark_ce55(owner->slots,0));
    assert(owner->slots[0].flags==0x5f && c->mode==1);
    return true;
}
static bool startup(void *opaque,TheronV1SceneColdScheduleJP *s)
{
    Context *c=opaque;
    ++c->outer;
    return theron_v1_scene_cold_schedule_allocator_jp(s,allocator,c);
}
int main(int argc,char **argv)
{
    if (argc!=4) return 77;
    bool iso=!strcmp(argv[1],"iso");
    if (!iso && strcmp(argv[1],"bin")) return 77;
    const char *md5=iso?THERON_TRACK02_MD5_JP_ISO:THERON_TRACK02_MD5_JP_BIN;
    FILE *f=fopen(argv[2],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneColdScanSource scan;
    TheronV1SceneColdRunSource run_source;
    TheronV1SceneInitialSlotsSource initial_slots;
    TheronV1SceneColdShadowsSource shadow_source;
    assert(theron_v1_scene_initial_slots_read_jp(raw,(size_t)len,md5,&initial_slots));
    assert(theron_v1_scene_cold_shadows_read_jp(raw,(size_t)len,md5,&shadow_source));
    assert(theron_v1_scene_cold_scan_read_jp(raw,(size_t)len,md5,&scan));
    assert(theron_v1_scene_cold_run_read_jp(raw,(size_t)len,md5,&run_source));
    /* Private PCE Fast run30 capture, not redistributable game data.
     * SHA-256 372709ce1342a0c1c2687c59458c34a078ab4576577da96d72e506a2a1de7b20.
     * This guards capture identity, independently of the Track 02 identity. */
    char capture_md5[33];
    if (!m12_file_md5_hex(argv[3],capture_md5) ||
        strcmp(capture_md5,"a979e50e2f294dcf2db96e18719a5cc3")) return 77;
    FILE *rf=fopen(argv[3],"rb");
    static uint8_t captured_ram[8192];
    assert(rf && fread(captured_ram,1,sizeof captured_ram,rf)==sizeof captured_ram &&
        fgetc(rf)==EOF);
    fclose(rf);
    Bank bank;
    assert(scene_media_copy_user(raw,(size_t)len,md5,0x81800u+12u*8192u,
        bank.bytes[0],sizeof bank.bytes[0]));
    assert(scene_media_copy_user(raw,(size_t)len,md5,0x81800u+13u*8192u,
        bank.bytes[1],sizeof bank.bytes[1]));
    Theron_V1_BootStartupLaunch launch;
    assert(theron_v1_boot_startup_launch_alloc(".",argv[2],md5,NULL,&launch));
    Theron_V1_BootProfile *profile=launch.profile;
    Theron_V1_World *world=launch.world;
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,raw,
        (size_t)len,md5,THERON_DUNGEON_1_AKUTUBA,NULL,0));
    /* The private cold CD-port trace reads Track 02 INDEX 01 + 2
     * through BIOS $EA99. The first 512 destination bytes at $3800
     * match this sector, including the $3810 TAI and $3985/$3986.
     * This load is separate from the stage-two dynamic record. */
    /* Verify the first-stage branch and its far-call operand. */
    static const uint8_t expected_first_stage[]={
        0xe6,0xda,0xa5,0xda,0xc9,0x01,0xd0,0x08,0x82,0x20,0xdd,0x45,0x02,0xaf
    };
    uint8_t first_stage_code[sizeof expected_first_stage];
    assert(scene_media_copy_user(raw,(size_t)len,md5,
        0x81800u+2u*8192u+0xc00u,first_stage_code,sizeof first_stage_code));
    assert(!memcmp(first_stage_code,expected_first_stage,sizeof first_stage_code));
    /* Coordinates use the raw JP INDEX 01 sector origin. The media
     * adapter adjusts that origin for the corresponding ISO. */
    const size_t cold_sector_user=(224u+2u)*2048u;
    uint8_t loaded_tai[7],loaded_fill[2];
    static const uint8_t expected_tai[]={0xf3,0x85,0x39,0x02,0x27,0xfe,0x10};
    assert(scene_media_copy_user(raw,(size_t)len,md5,cold_sector_user+0x10u,
        loaded_tai,sizeof loaded_tai));
    assert(!memcmp(loaded_tai,expected_tai,sizeof loaded_tai));
    assert(scene_media_copy_user(raw,(size_t)len,md5,cold_sector_user+0x185u,
        loaded_fill,sizeof loaded_fill));
    static const uint8_t override_code[]={
        0xad,0x7c,0x26,0x29,0x80,0x8d,0x7c,0x26,0x68,0x0d,0x7c,0x26,0x8d,0x7c,0x26
    };
    uint8_t check_override[sizeof override_code];
    assert(scene_media_copy_user(raw,(size_t)len,md5,cold_sector_user+0x8du,
        check_override,sizeof check_override));
    assert(!memcmp(check_override,override_code,sizeof check_override));
    free(raw);
    theron_v1_vdc_device_init(&vdc);
    initialize_display(profile);
    TheronV1SceneClock clock={0};
    assert(theron_v1_scene_clock_seed_first(&clock));
    assert(theron_v1_scene_clock_seed_second(&clock));
    for (unsigned i=0;i<7;++i) tick(&clock);
    TheronV1SceneColdScheduleJP schedule={0};
    TheronV1SceneStartupWaitRam ram={0};
    TheronV1BootSceneRuntime runtime={0};
    TheronV1SceneRecordPayload receipt;
    Context c={.profile=profile,.world=world,.scan_source=&scan,.run_source=&run_source,.runtime=&runtime,
        .clock=&clock,.receipt=&receipt,.shadow_source=&shadow_source,
        .initial_slots=&initial_slots,
        .ram=captured_ram,.bank=&bank};
    memcpy(c.cold_fill,loaded_fill,sizeof c.cold_fill);
    /* The cold entry's A is a controlled CPU input for this fixture. */
    cold_fresh_override(c.override_267c,0x00u);
    assert(theron_v1_scene_cold_shadows_start_jp(&shadow_source,&c.shadows));
    memcpy(c.flags,profile->scene_assets.neighbors.initial_flags,sizeof c.flags);
    bool irq=false;
    theron_v1_vdc_device_set_vwr_observer(&vdc,observe,&c);
    assert(theron_v1_scene_cold_schedule_start_jp(&profile->scene_startup_source,
        &profile->scene_vblank_wait_source,&schedule,&clock,&ram,&c.mode,&irq,
        startup,&c)==THERON_STARTUP_WAIT_SAMPLE);
    assert(c.outer==1 && c.inner==1 && c.mode==0 && c.shadows.previous_stage==0 && c.writes);
    assert(clock.timer_28b7==10 && clock.phase==THERON_SCENE_CLOCK_SEEDED);
    assert(theron_v1_scene_startup_wait_sample(&profile->scene_vblank_wait_source,
        &schedule.startup,&clock)==THERON_STARTUP_WAIT_PENDING);
    tick(&clock);
    assert(theron_v1_scene_startup_wait_poll(&profile->scene_vblank_wait_source,
        &schedule.startup,&clock,&irq)==THERON_STARTUP_WAIT_CLEAR);
    assert(theron_v1_scene_startup_wait_clear(&schedule.startup,&clock)==THERON_STARTUP_CONTINUE);
    assert(!clock.timer_28b7 && !irq);
    theron_v1_boot_startup_launch_cleanup(&launch);
    printf("PASS: %s cold nested scene with captured scan, %u VWR commits\n",argv[1],c.writes);
    return 0;
}
