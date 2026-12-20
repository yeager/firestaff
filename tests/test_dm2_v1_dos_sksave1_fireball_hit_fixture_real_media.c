/* Original DOS SKSAVE1 DB4 and an in-memory strengthened caster.
 * The retail Fireball rejection baseline remains a separate test. The
 * original DB4 0x1091 absorbs missiles, so use woundable DB4 0x1106. */
#include "dm2_v1_boot.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_caii_alloc_pc34_compat.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_spell.h"
#include "dm2_v1_viewport_renderer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int readable(const char *path)
{
    FILE *file = path ? fopen(path, "rb") : NULL;
    if (!file) return 0;
    fclose(file);
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_GameLoadMoverecCaiiReceipt activation = {0};
    DM2_V1_RuntimeSpellCastReceipt cast = {0};
    DM2_V1_CreatureScheduleReceipt schedule = {0};
    DM2_V1_RuntimeMissileImpactReceipt impact = {0};
    DM2_V1_RuntimeCreatureRecordReceipt before = {0};
    DM2_V1_RuntimeCreatureRecordReceipt after = {0};
    DM2_V1_RuntimeCreatureDamageReceipt wound = {0};
    DM2_V1_G1DirectMissileReceipt missile = {0};
    DM2_V1_G1FlyingItemSelectorReceipt selector = {0};
    DM2_V1_G1MissileTimerReceipt timer = {0};
    DM2_V1_ViewportState viewport = {0};
    DM2_V1_IndoorLiveMissilePlan live_plan = {0};
    DM2_V1_IndoorLiveMissileDrawPlan live_draw_plan = {0};
    DM2_V1_IndoorLiveMissilePicstPlan picst = {0};
    DM2_V1_BootRuntimeRenderReceipt render = {0};
    DM2_V1_BootExpandedRectReceipt rect7 = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    uint8_t frame_before[320u * 200u];
    uint8_t frame_after[320u * 200u];
    uint8_t creature_draw_success[DM2_V1_INDOOR_STATIC_OBJECT_PASS_COUNT]
                                 [DM2_V1_INDOOR_STATIC_OBJECT_SLOT_COUNT] = {{0}};
    uint8_t runes[4] = {DM2_RUNE_YA, DM2_RUNE_FUL, DM2_RUNE_IR, 0};
    int stage = 0, ok = 0;
    uint16_t ai_flags = 0;
#define REQUIRE(cond) do { if (!(cond)) goto done; } while (0)
    if (!archive || !save || !readable(archive)) return 77;
    stage = 1;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
        launch.profile && dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate && candidate->party.heros_in_party >= 4 &&
        dm2_v1_get_creature_at(&candidate->record_pools,
            &candidate->dungeon, 2, 15, 7) == 0x1106);
    {
        const uint8_t *record = dm2_v1_record_pool_address(
            &candidate->record_pools, 0x1106);
        const DM2_AIDefinition *ai = NULL;
        REQUIRE(record &&
            dm2_v1_creature_ai_spec_flags(record[4], &ai_flags) &&
            dm2_v1_creature_ai_spec_def(record[4], &ai) && ai &&
            ai->ArmorClass != 0xffu &&
            (ai_flags & (DM2_AIFLAG_ABSORBS_MISSILE |
                         DM2_AIFLAG_REFLECTOR |
                         DM2_AIFLAG_NONMATERIAL)) == 0 &&
            dm2_v1_dungeon_get_square_type(&candidate->dungeon,
                2, 15, 8) == 1);
    }
    stage = 2;
    /* Select the original target map in the candidate and move the party
     * only in memory. The saved SKSAVE1 archive is read-only. */
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
        candidate, 2) &&
        dm2_v1_game_load_runtime_session_candidate_activate_moverec_caii(
            candidate, 0x1106, 15, 7, &activation) &&
        activation.valid && activation.allocation_performed);
    candidate->party.hero[3].skill[0][3] = 65536;
    candidate->party.hero[3].curMP = 999;
    candidate->party.hero[3].maxMP = 999;
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    stage = 3;
    dm2_v1_runtime_set_position(2, 15, 8, 0);
    REQUIRE(dm2_v1_boot_runtime_render_frame(launch.profile,
        frame_before, 320, 320, 200, NULL, NULL, &render) &&
        render.v1_succeeded);
    REQUIRE(dm2_v1_runtime_activate_action_hand(3, 0) &&
        dm2_v1_runtime_set_spell_runes(3, runes, 3) &&
        dm2_v1_runtime_cast_spell_player(3, 0, &cast) &&
        cast.valid && cast.applied && cast.cast.cast_success &&
        cast.cast.spell_index == 16 && cast.timer_enqueued &&
        dm2_v1_runtime_live_missile_selector_receipt(
            cast.missile_record, &missile, &selector) &&
        dm2_v1_runtime_live_missile_timer_receipt(
            cast.missile_record, &timer));
    stage = 4;
    viewport.party_x = 15;
    viewport.party_y = 8;
    viewport.party_dir = 0;
    viewport.dungeon_level = 2;
    viewport.asset_loader = dm2_v1_boot_asset_loader(launch.profile);
    viewport.asset_profile = launch.profile;
    REQUIRE(dm2_v1_viewport_build_indoor_live_missile_plan(
        &viewport, &live_plan) && live_plan.valid && live_plan.partial &&
        dm2_v1_viewport_build_indoor_live_missile_draw_plan(
            &live_plan, creature_draw_success, &live_draw_plan) &&
        live_draw_plan.valid && live_draw_plan.partial);
    {
        int found = 0;
        for (int i = 0; i < live_draw_plan.event_count; ++i) {
            const DM2_V1_IndoorLiveMissileDrawEvent *draw =
                &live_draw_plan.events[i];
            const DM2_V1_IndoorLiveMissileEvent *event =
                &live_plan.events[draw->missile_event_index];
            if (event->live.source.object_id == (uint16_t)cast.missile_record &&
                draw->draw_kind == DM2_V1_INDOOR_LIVE_MISSILE_DRAW_CURRENT &&
                event->source_cell == 0 && event->source_pass == 20 &&
                event->selector.identity_hash == selector.identity_hash) {
                REQUIRE(dm2_v1_viewport_plan_indoor_live_missile_picst(
                    &viewport, event, &picst) && picst.valid &&
                    picst.missile_object_id == (uint16_t)cast.missile_record &&
                    picst.category == 0x0du && picst.index == 0u &&
                    picst.field == 10u && picst.frame_class == 1u &&
                    picst.flip_flags == 1u && picst.color_key == 10u &&
                    picst.base_scale64 == 64u && picst.scale64 == 8u &&
                    picst.rect_id == 5006u &&
                    picst.source_width == 39u &&
                    picst.source_height == 28u &&
                    picst.destination.x == 65 &&
                    picst.destination.y == 34 &&
                    picst.destination.w == 4 &&
                    picst.destination.h == 3 &&
                    picst.source_offset_x == 0 &&
                    picst.source_offset_y == 0 &&
                    picst.raw_material_hash != 0u &&
                    picst.decoded_pixel_hash != 0u &&
                    picst.palette_hash != 0u);
                found = 1;
                break;
            }
        }
        REQUIRE(found);
    }
    REQUIRE(dm2_v1_boot_runtime_render_frame(launch.profile,
        frame_after, 320, 320, 200, NULL, NULL, &render) &&
        render.v1_succeeded &&
        dm2_v1_runtime_last_frame_ownership(&ownership));
    REQUIRE(ownership.live_missile_picst_gdat_blits > 0 &&
        ownership.live_missile_picst_material_hash == picst.raw_material_hash &&
        dm2_v1_boot_query_expanded_rect_receipt(launch.profile, 7u, &rect7) &&
        rect7.valid);
    {
        int changed = 0;
        int source_pixels = 0, source_width = 0, source_height = 0;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t palette[16];
        uint32_t palette_hash = 0u;
        uint8_t *source = dm2_v1_asset_load_image_field(
            viewport.asset_loader, picst.category, picst.index, picst.field,
            &source_width, &source_height, &format);
        REQUIRE(source && source_width == picst.source_width &&
            source_height == picst.source_height &&
            dm2_v1_asset_load_image_local_palette(viewport.asset_loader,
                picst.category, picst.index, picst.field, palette,
                &palette_hash) && palette_hash == picst.palette_hash);
        for (int y = picst.destination.y + rect7.rect.y;
             y < picst.destination.y + rect7.rect.y +
                     picst.destination.h; ++y)
            for (int x = picst.destination.x + rect7.rect.x;
                 x < picst.destination.x + rect7.rect.x +
                     picst.destination.w; ++x) {
                int dx = x - picst.destination.x - rect7.rect.x;
                int dy = y - picst.destination.y - rect7.rect.y;
                int sx = (dx * source_width) / picst.destination.w;
                int sy = (dy * source_height) / picst.destination.h;
                uint8_t pixel;
                if (picst.flip_flags & 1u) sx = source_width - 1 - sx;
                if (picst.flip_flags & 2u) sy = source_height - 1 - sy;
                pixel = source[sy * source_width + sx];
                if (pixel != picst.color_key) {
                    ++source_pixels;
                    REQUIRE(frame_after[y * 320 + x] ==
                        (pixel >= 16u ? pixel : palette[pixel]));
                }
                changed += frame_before[y * 320 + x] !=
                           frame_after[y * 320 + x];
            }
        dm2_v1_asset_free_pixels(source);
        REQUIRE(source_pixels > 0 && changed > 0);
    }
    dm2_v1_runtime_set_position(2, 15, 9, 0);
    viewport.party_y = 9;
    memset(&live_plan, 0, sizeof(live_plan));
    memset(&live_draw_plan, 0, sizeof(live_draw_plan));
    stage = 7;
    REQUIRE(dm2_v1_viewport_build_indoor_live_missile_plan(
        &viewport, &live_plan) &&
        dm2_v1_viewport_build_indoor_live_missile_draw_plan(
            &live_plan, creature_draw_success, &live_draw_plan));
    {
        int found = 0;
        for (int i = 0; i < live_plan.event_count; ++i) {
            const DM2_V1_IndoorLiveMissileEvent *event = &live_plan.events[i];
            if (event->live.source.object_id != (uint16_t)cast.missile_record)
                continue;
            REQUIRE(event->source_cell == 3 && event->source_pass == 17 &&
                event->display_index == 7 &&
                dm2_v1_viewport_plan_indoor_live_missile_picst(
                    &viewport, event, &picst) && picst.valid);
            found = 1;
        }
        REQUIRE(found);
    }
    REQUIRE(dm2_v1_boot_runtime_render_frame(launch.profile,
        frame_after, 320, 320, 200, NULL, NULL, &render) &&
        dm2_v1_runtime_last_frame_ownership(&ownership));
    REQUIRE(render.v1_succeeded &&
        ownership.live_missile_picst_gdat_blits == 1 &&
        ownership.live_missile_picst_material_hash == picst.raw_material_hash);
    {
        int source_width = 0, source_height = 0, opaque = 0;
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        uint8_t palette[16];
        uint32_t palette_hash = 0u;
        uint8_t *source = dm2_v1_asset_load_image_field(
            viewport.asset_loader, picst.category, picst.index, picst.field,
            &source_width, &source_height, &format);
        REQUIRE(source && source_width == picst.source_width &&
            source_height == picst.source_height &&
            dm2_v1_asset_load_image_local_palette(viewport.asset_loader,
                picst.category, picst.index, picst.field, palette,
                &palette_hash) && palette_hash == picst.palette_hash);
        for (int dy = 0; dy < picst.destination.h; ++dy)
            for (int dx = 0; dx < picst.destination.w; ++dx) {
                int sx = dx * source_width / picst.destination.w;
                int sy = dy * source_height / picst.destination.h;
                uint8_t pixel;
                if (picst.flip_flags & 1u) sx = source_width - 1 - sx;
                if (picst.flip_flags & 2u) sy = source_height - 1 - sy;
                pixel = source[sy * source_width + sx];
                if (pixel == picst.color_key) continue;
                ++opaque;
                REQUIRE(frame_after[(picst.destination.y + rect7.rect.y + dy) * 320 +
                    picst.destination.x + rect7.rect.x + dx] ==
                    (pixel >= 16u ? pixel : palette[pixel]));
            }
        dm2_v1_asset_free_pixels(source);
        REQUIRE(opaque > 0);
    }
    dm2_v1_runtime_set_position(2, 15, 8, 0);
    viewport.party_y = 8;
    stage = 5;
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1106, &before) &&
        before.valid && before.caii_slot != 255 && before.hp == 30);
    REQUIRE(dm2_v1_runtime_schedule_creature_at(2, 15, 7, &schedule) &&
        schedule.valid && schedule.enqueued);
    for (int tick = 0; tick < 8; ++tick) {
        dm2_v1_runtime_tick();
        dm2_v1_runtime_last_missile_impact_receipt(&impact);
        if (impact.valid) break;
    }
    REQUIRE(impact.valid && impact.creature_record == 0x1106 &&
        impact.destination_hit && impact.hp_applied &&
        impact.missile_consumed && impact.damage_amount == 4 &&
        impact.missile_record == cast.missile_record &&
        !dm2_v1_runtime_live_missile_timer_receipt(
            cast.missile_record, &timer));
    /* ATTACK_CREATURE queues damage in CAII; THINK_CREATURE transfers that
     * exact amount to DB4 HP on its source timer. */
    stage = 5;
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1106, &after) &&
        after.valid && after.hp == before.hp &&
        after.pending_damage == impact.damage_amount);
    stage = 6;
    memset(&schedule, 0, sizeof(schedule));
    REQUIRE(dm2_v1_runtime_schedule_creature_at(2, 15, 7, &schedule) &&
        schedule.valid && schedule.enqueued);
    for (int tick = 0; tick < 32; ++tick) {
        dm2_v1_runtime_tick();
        memset(&after, 0, sizeof(after));
        if (dm2_v1_runtime_creature_record_receipt(0x1106, &after) &&
            after.hp < before.hp) break;
    }
    REQUIRE(after.valid && after.hp == 26 &&
        before.hp - after.hp == impact.damage_amount &&
        after.pending_damage == 0 &&
        dm2_v1_runtime_last_creature_damage_receipt(&wound) &&
        wound.valid && wound.creature_record == 0x1106 &&
        wound.wound_applied && !wound.lethal &&
        wound.pending_damage == impact.damage_amount &&
        wound.hp_before == before.hp && wound.hp_after == after.hp);
    ok = 1;
done:
    if (!ok) fprintf(stderr,
        "FAIL: DOS Fireball fixture stage=%d HP=%u->%u pending=%u\n",
        stage, before.hp, after.hp, after.pending_damage);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok) printf("PASS: original DOS DB4 Fireball reduces HP %u -> %u\n",
                   before.hp, after.hp);
    return ok ? 0 : 1;
#undef REQUIRE
}
