#include "dm2_v1_gdat_hud_m11_command.h"
#include "m11_game_view.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_spell_cast_player.h"
#include "dm2_v1_skill_query_pc34_compat.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_viewport_renderer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* DOS rune icons are direct-colour images. Compare the presented pixels
 * with the decoded GDAT entry, including values above the 16-colour range. */
static int test_map_rune_icon(DM2_V1_BootProfile *profile, uint8_t cls2,
                              int field, const uint8_t *frame)
{
    uint8_t *pixels = NULL;
    int w = 0, h = 0, stride = 0, ok = 0;
    DM2_V1_InterfaceRect rect, labels[4];
    int label_valid[4];
    if (dm2_v1_boot_gdat_image_asset_fetch(profile, DM2_GDAT_CATEGORY_CONTAINERS,
            cls2, field, &pixels, &w, &h, &stride) != 0 || !pixels ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 101, w, h, &rect)) goto done;
    for (int i = 0; i < 4; ++i)
        label_valid[i] = dm2_v1_boot_query_blit_rect_for_dimensions(profile,
            (uint16_t)(105 + i), 5, 5, &labels[i]);
    for (int y = 0; y < rect.h; ++y)
        for (int x = 0; x < rect.w; ++x) {
            int dx = rect.x + x, dy = rect.y + y;
            int covered = 0;
            /* DRAW_SIMPLE_STR paints the rune label over its icon. */
            for (int i = 0; i < 4; ++i) {
                const DM2_V1_InterfaceRect *label = &labels[i];
                if (label_valid[i] && dx >= label->x && dx < label->x + 6 &&
                    dy >= label->y + label->h - 5 && dy < label->y + label->h + 1)
                    covered = 1;
            }
            if (covered) continue;
            if (dx < 0 || dx >= 320 || dy < 0 || dy >= 200 ||
                frame[dy * 320 + dx] != pixels[y * stride + x]) {
                fprintf(stderr, "Icon field=%d cls=%d at %d,%d frame=%d source=%d\n", field, cls2, x, y, frame[dy * 320 + dx], pixels[y * stride + x]);
                goto done;
            }
        }
    ok = 1;
done:
    dm2_v1_boot_gdat_image_asset_free(pixels);
    return ok;
}

/* The save keeps the moneybox in champion 1's slot 22.  Loading numbers the
 * records, so the handle is read from that slot.  These fixtures move the box
 * to champion 3's second hand. */
static uint16_t test_box_to_hand(DM2_V1_SksaveGameLoadOwner *source)
{
    const uint16_t box = (uint16_t)source->heroes[1].item[22];
    if ((box & 0x3c00u) != 0x2400u) return 0;
    source->heroes[1].item[22] = DM2_V1_RECORD_HANDLE_NULL;
    source->heroes[3].item[1] = (int16_t)box;
    return box;
}

static uint8_t *test_map_unused_record(DM2_V1_SksaveGameLoadOwner *source,
                                       int pool, uint16_t *handle)
{
    for (int i = source->record_pools.pools[pool].record_count - 1; i >= 0; --i) {
        uint16_t link = (uint16_t)((pool << 10) | i);
        uint8_t *record = dm2_v1_record_pool_address_mut(&source->record_pools, (int16_t)link);
        if (record && record[0] == 0xff && record[1] == 0xff) {
            record[0] = 0xfe; record[1] = 0xff;
            *handle = link;
            return record;
        }
    }
    return NULL;
}

/* The loaded pools have no spare records, so a fixture adds its own, before
 * it takes pointers into the pool. */
static int test_map_grow_pool(DM2_V1_SksaveGameLoadOwner *source, int id,
                              int extra)
{
    DM2_V1_RecordPool *pool = &source->record_pools.pools[id];
    size_t bytes = (size_t)pool->record_count * pool->record_size;
    size_t added = (size_t)extra * pool->record_size;
    uint8_t *grown;
    if (!pool->bytes || pool->record_size < 4 ||
        pool->record_count + extra > 1024 ||
        !(grown = realloc(pool->bytes, bytes + added))) return 0;
    pool->bytes = grown;
    memset(grown + bytes, 0xff, added);
    pool->record_count += extra;
    return 1;
}

/* Install a linked pair of teleporters and a creature in the saved map's
 * in-memory owners. The original dungeon and save remain unchanged. */
static int test_map_teleporter_pair(DM2_V1_SksaveGameLoadOwner *source,
    int *origin_x, int *origin_y)
{
    const DM2_V1_DungeonData *dungeon = &source->source_dungeon;
    DM2_V1_SksaveMapRestoreContext context = { &source->map_owner, &source->record_pools };
    int map = source->state.party_map, x = source->state.party_x, y = source->state.party_y;
    uint16_t root, tp[2], act[2], creature;
    uint8_t *t[2], *a[2], *c;
    int ox = x + 1, kind = -1;
    if (ox >= dungeon->level_widths[map] ||
        !dm2_v1_sksave_map_owner_tile_record_link(&source->map_owner, map, x, y, &root) || root == 0xfffe ||
        !dm2_v1_sksave_map_owner_tile_record_link(&source->map_owner, map, ox, y, &root) || root == 0xfffe)
        return 0;
    for (int id = 1; id <= 3; id += 2)
        if (!test_map_grow_pool(source, id, 2)) return 0;
    for (int i = 0; i < 2; ++i) {
        t[i] = test_map_unused_record(source, 1, &tp[i]);
        a[i] = test_map_unused_record(source, 3, &act[i]);
        if (!t[i] || !a[i]) return 0;
    }
    c = test_map_unused_record(source, 4, &creature);
    if (!c) return 0;
    for (int i = 0; i < 128; ++i) {
        uint16_t flags;
        if (dm2_v1_creature_ai_spec_flags(i, &flags) && !(flags & DM2_AIFLAG_STATIC)) {
            kind = i; break;
        }
    }
    if (kind < 0) return 0;
    dm2_v1_sksave_map_owner_change_current_map(&source->map_owner, map);
    for (int i = 0; i < 2; ++i) {
        int sx = i ? ox : x, dx = i ? x : ox;
        uint16_t position = (uint16_t)(dx | (y << 5));
        size_t offset = source->map_owner.map_tile_offsets[map] +
            (size_t)sx * dungeon->level_heights[map] + y;
        if (offset >= source->map_owner.map_tiles_size) return 0;
        source->map_owner.map_tiles[offset] = 0xbc;
        t[i][0] = (uint8_t)act[i]; t[i][1] = (uint8_t)(act[i] >> 8);
        t[i][2] = (uint8_t)position; t[i][3] = (uint8_t)(position >> 8);
        t[i][4] = 0; t[i][5] = (uint8_t)map;
        uint16_t next = i ? 0xfffeu : creature;
        a[i][0] = (uint8_t)next; a[i][1] = (uint8_t)(next >> 8);
        a[i][2] = 0x27; a[i][3] = 0;
        dm2_v1_sksave_map_restore_set_tile_record_link(&context, sx, y, tp[i]);
    }
    memset(c, 0, (size_t)source->record_pools.pools[4].record_size);
    c[0] = 0xfe; c[1] = 0xff; c[2] = c[3] = 0xff;
    c[4] = (uint8_t)kind; c[5] = 0xff; c[6] = 100;
    *origin_x = ox; *origin_y = y;
    return 1;
}

/* SKProject LOCATE_OTHER_LEVEL uses the saved map origins and the saved
 * c_map tiles when a magic map scouts the next vertical level. */
static int test_map_vertical_destination(const DM2_V1_SksaveGameLoadOwner *source,
    int map, int x, int y, int delta, int *out_map, int *out_x, int *out_y)
{
    const DM2_V1_DungeonData *dungeon = &source->source_dungeon;
    DM2_V1_SkprojectMapDescriptor maps[DM2_V1_MAX_LEVELS] = {0};
    uint8_t cursor[DM2_V1_MAX_LEVELS + 1];
    unsigned count = 0;
    int16_t tx = (int16_t)x, ty = (int16_t)y;
    int target;
    int source_world_x, source_world_y;
    if (map < 0 || map >= dungeon->level_count ||
        dungeon->level_count > DM2_V1_MAX_LEVELS ||
        !source->map_owner.raw_body ||
        source->map_owner.raw_body_size < 44u +
            (size_t)dungeon->level_count * 16u) return 0;
    source_world_x = source->map_owner.raw_body[44u + (size_t)map * 16u + 6u];
    source_world_y = source->map_owner.raw_body[44u + (size_t)map * 16u + 7u];
    for (int other = 0; other < dungeon->level_count; ++other) {
        int world_x = source->map_owner.raw_body[44u + (size_t)other * 16u + 6u];
        int world_y = source->map_owner.raw_body[44u + (size_t)other * 16u + 7u];
        int lx = x + source_world_x - world_x;
        int ly = y + source_world_y - world_y;
        int tile = -1;
        maps[other].map_id = (uint8_t)other;
        maps[other].level = dungeon->map_level_number[other];
        maps[other].world_x = (int16_t)world_x;
        maps[other].world_y = (int16_t)world_y;
        maps[other].width = (int16_t)(dungeon->level_widths[other] - 1);
        maps[other].height = (int16_t)(dungeon->level_heights[other] - 1);
        maps[other].tile_type_at_local = 7u;
        if (lx >= 0 && ly >= 0 && lx < dungeon->level_widths[other] &&
            ly < dungeon->level_heights[other]) {
            size_t offset = source->map_owner.map_tile_offsets[other] +
                (size_t)lx * dungeon->level_heights[other] + ly;
            if (offset < source->map_owner.map_tiles_size)
                tile = source->map_owner.map_tiles[offset];
        }
        if (tile >= 0) maps[other].tile_type_at_local = (uint8_t)(tile >> 5);
        if ((int)maps[other].level == (int)dungeon->map_level_number[map] + delta)
            cursor[count++] = (uint8_t)other;
    }
    if (!count) return 0;
    cursor[count] = 0xffu;
    target = dm2_v1_skproject_locate_other_level(maps,
        (uint16_t)dungeon->level_count, (int16_t)map, (int16_t)delta,
        &tx, &ty, cursor, (uint16_t)(count + 1u), 0, NULL, NULL);
    if (target < 0 || target >= dungeon->level_count) {
        fprintf(stderr, "map vertical source locator rejected map=%d xy=%d,%d delta=%d candidates=%u\n",
            map, x, y, delta, count);
        for (unsigned i = 0; i < count; ++i) {
            unsigned m = cursor[i];
            fprintf(stderr, "candidate=%u level=%u world=%d,%d local=%d,%d tile=%u bounds=%d,%d\n",
                m, maps[m].level, maps[m].world_x, maps[m].world_y,
                x + source_world_x - maps[m].world_x,
                y + source_world_y - maps[m].world_y,
                maps[m].tile_type_at_local, maps[m].width, maps[m].height);
        }
        return 0;
    }
    *out_map = target; *out_x = tx; *out_y = ty;
    return 1;
}

/* Build a synthetic currency stack from the retail backup in memory.
 * The original file is never modified. */
static int test_coin_round_trip(const char *archive, const char *path,
                                int stack_count)
{
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    uint8_t *record, *container;
    uint16_t box, values[10], ids[10], word, stored, coin;
    uint8_t cls2;
    int16_t order[10], counts[10], after[10];
    int ok = 0, leader;

    memset(&launch, 0, sizeof(launch));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) || !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate || !(stored = test_box_to_hand(source)) ||
        !(container = dm2_v1_record_pool_address_mut(&source->record_pools,
                                                     (int16_t)stored)))
        goto done;
    coin = (uint16_t)(container[2] | ((uint16_t)container[3] << 8));
    if ((coin & 0x3c00u) != 0x2800u ||
        !(record = dm2_v1_record_pool_address_mut(&source->record_pools,
                                                  (int16_t)coin)))
        goto done;
    record[0] = 0xfe; record[1] = 0xff; /* a single stack in the box */
    /* Retail slot 5 maps to distinctive type 0x106 (miscellaneous index 6).
     * Set the contained DB10 record to that type and direct its ObjectID. */
    word = (uint16_t)((record[2] | ((uint16_t)record[3] << 8)) & 0xc080u);
    word |= (uint16_t)(((stack_count - 1) << 8) | 6);
    record[2] = (uint8_t)word;
    record[3] = (uint8_t)(word >> 8);
    leader = source->state.leader_index;
    if (leader < 0 || leader >= source->state.champion_count) goto done;
    /* Exercise a directed ObjectID whose signed word is negative. */
    source->heroes[3].item[1] = (int16_t)(stored | 0x8000u);
    coin = (uint16_t)(coin | 0x8000u);
    container[2] = (uint8_t)coin;
    container[3] = (uint8_t)(coin >> 8);
    source->leader_hand_root = DM2_V1_RECORD_HANDLE_NULL;
    source->heroes[leader].item[0] = DM2_V1_RECORD_HANDLE_NULL;
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_active_moneybox(&box, &cls2) ||
        !dm2_v1_runtime_get_active_moneybox_coins(order, counts, values, ids) ||
        order[5] != 0 || ids[0] != 0x106u || counts[0] != stack_count)
        goto done;
    if (!dm2_v1_runtime_click_moneybox_slot(5) ||
        dm2_v1_runtime_get_leader_hand_object() == 0xffffu ||
        (stack_count == 1 && dm2_v1_runtime_get_leader_hand_object() != coin) ||
        !dm2_v1_runtime_get_active_moneybox_coins(order, after, values, ids) ||
        after[0] != stack_count - 1) goto done;
    {
        uint32_t held = dm2_v1_runtime_get_leader_hand_object();
        int switched = 0;
        for (int i = 0; i < dm2_v1_runtime_get_champion_count(); ++i) {
            DM2_V1_RuntimeSourceHeroStateReceipt hero;
            int relative;
            if (!dm2_v1_runtime_get_source_hero_state((uint8_t)i, &hero) ||
                hero.cur_hp <= 0) continue;
            relative = (hero.party_position - dm2_v1_runtime_get_party_dir()) & 3;
            if (dm2_v1_runtime_select_leader_at_position(relative)) {
                switched = 1;
                break;
            }
        }
        if (!switched || dm2_v1_runtime_get_leader_hand_object() != held)
            goto done;
    }
    if (!dm2_v1_runtime_click_moneybox_slot(5) ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_active_moneybox_coins(order, after, values, ids) ||
        after[0] != stack_count) goto done;
    /* Slot zero has a valid denomination but no coins in this fixture. */
    if (!dm2_v1_runtime_click_moneybox_slot(0) ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        !dm2_v1_runtime_get_active_moneybox_coins(order, after, values, ids) ||
        after[0] != stack_count) goto done;
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* Use the retail save and GDAT with an in-memory map in the selected hand.
 * No original media is modified. */
static int test_magic_map_panel(const char *archive, const char *path, int scout)
{
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_SkprojectSetItemtypeReceipt itemtype;
    DM2_V1_BootRuntimeRenderReceipt render;
    DM2_V1_BootExpandedRectReceipt dimensions;
    DM2_V1_InterfaceRect rect;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    uint8_t closed[320 * 200] = {0}, opened[320 * 200] = {0};
    uint8_t colors[256] = {0};
    uint8_t *record;
    uint16_t map_link;
    int changed = 0, ok = 0, stage = 0;
    int origin_x = -1, origin_y = -1;
    int stair_map = -1, stair_x = -1, stair_y = -1;
    memset(&launch, 0, sizeof(launch));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) || !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    stage = 1;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate || !(map_link = test_box_to_hand(source)) ||
        !(record = dm2_v1_record_pool_address_mut(&source->record_pools,
                                                  (int16_t)map_link)) ||
        !dm2_v1_skproject_set_itemtype(map_link, scout ? 9 : 8, &source->record_pools, &itemtype) ||
        !itemtype.valid) goto done;
    stage = 2;
    if (!test_map_grow_pool(source, 4, 2) || !test_map_grow_pool(source, 14, 1))
        goto done;
    record[4] = (uint8_t)((record[4] & ~6u) | 2u);
    source->heroes[3].curMP = 10;
    if (source->heroes[3].maxMP < 10) source->heroes[3].maxMP = 10;
    {
        /* Resume replaces File_header map flags with saved dungeon flags. */
        const DM2_V1_DungeonData *dungeon = &source->source_dungeon;
        int placed = 0;
        for (int level = 0; level < dungeon->level_count && !placed; ++level) {
            if (dm2_v1_dungeon_is_outdoor(dungeon, level)) continue;
            for (int x = 1; x < dungeon->level_widths[level] - 1 && !placed; ++x)
                for (int y = 1; y < dungeon->level_heights[level] - 1 && !placed; ++y) {
                    int tile = dm2_v1_dungeon_get_tile_raw(dungeon, level, x, y);
                    uint16_t root;
                    if ((scout == 2 || scout == 3) && (!dm2_v1_sksave_map_owner_tile_record_link(
                            &source->map_owner, level, x, y, &root) ||
                            (scout == 2 ? root != 0xfffeu : root == 0xfffeu))) continue;
                    if (scout == 3 && (x + 1 >= dungeon->level_widths[level] ||
                        (dm2_v1_dungeon_get_tile_raw(dungeon, level, x + 1, y) >> 5) != 1 ||
                        !dm2_v1_sksave_map_owner_tile_record_link(&source->map_owner,
                            level, x + 1, y, &root) || root == 0xfffeu)) continue;
                    if (scout >= 4) {
                        stair_map = -1;
                        if (!dm2_v1_sksave_map_owner_tile_record_link(
                                &source->map_owner, level, x, y, &root) ||
                            root != 0xfffeu) continue;
                        if (scout == 6) {
                            int empty = 1;
                            const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
                            for (int d = 0; d < 4; ++d)
                                if (!dm2_v1_sksave_map_owner_tile_record_link(
                                        &source->map_owner, level, x + dx[d], y + dy[d], &root) ||
                                    root != 0xfffeu) empty = 0;
                            if (!empty) continue;
                        }
                        for (int other = 0; other < dungeon->level_count; ++other) {
                            const uint8_t *saved = source->map_owner.raw_body;
                            size_t source_desc = 44u + (size_t)level * 16u;
                            size_t other_desc = 44u + (size_t)other * 16u;
                            if (!saved || other_desc + 16u > source->map_owner.raw_body_size ||
                                source_desc + 16u > source->map_owner.raw_body_size) continue;
                            int tx = x + saved[source_desc + 6u] - saved[other_desc + 6u];
                            int ty = y + saved[source_desc + 7u] - saved[other_desc + 7u];
                            if (dungeon->map_level_number[other] != dungeon->map_level_number[level] + (scout == 6 ? -1 : 1) ||
                                tx < 0 || ty < 0 || tx >= dungeon->level_widths[other] ||
                                ty >= dungeon->level_heights[other] ||
                                (dm2_v1_dungeon_get_tile_raw(dungeon, other, tx, ty) >> 5) != 1)
                                continue;
                            if (scout == 6 &&
                                (!dm2_v1_sksave_map_owner_tile_record_link(
                                    &source->map_owner, other, tx, ty, &root) || root != 0xfffeu))
                                continue;
                            stair_map = other; stair_x = tx; stair_y = ty; break;
                        }
                        if (stair_map < 0) continue;
                    }
                    if (tile >= 0 && (tile >> 5) == 1)
                        {
                            source->state.party_map = (uint16_t)level;
                            source->state.party_x = (uint16_t)x;
                            source->state.party_y = (uint16_t)y;
                            placed = 1;
                        }
                }
        }
        if (!placed) goto done;
    }
    if (scout == 2) {
        /* Source subtype 2 uses the stored destination directly. */
        record[5] = (uint8_t)((record[5] & 0x1fu) | 0x40u);
        uint16_t position = (uint16_t)(source->state.party_x |
            (source->state.party_y << 5) | (source->state.party_map << 10));
        record[6] = (uint8_t)position;
        record[7] = (uint8_t)(position >> 8);
    }
    if (scout >= 4) {
        const DM2_V1_DungeonData *dungeon = &source->source_dungeon;
        int map = source->state.party_map;
        size_t offset = source->map_owner.map_tile_offsets[map] +
            (size_t)source->state.party_x * dungeon->level_heights[map] +
            source->state.party_y;
        uint16_t position = (uint16_t)(source->state.party_x |
            (source->state.party_y << 5) | (map << 10));
        if (offset >= source->map_owner.map_tiles_size || stair_map < 0) goto done;
        source->map_owner.map_tiles[offset] = scout == 4 ? 0x60 : scout == 5 ? 0x48 : 0x22;
        if (scout == 6) {
            size_t target_offset = source->map_owner.map_tile_offsets[stair_map] +
                (size_t)stair_x * dungeon->level_heights[stair_map] + stair_y;
            if (target_offset >= source->map_owner.map_tiles_size) goto done;
            source->map_owner.map_tiles[target_offset] = 0x48;
        }
        if (!test_map_vertical_destination(source,
                source->state.party_map, source->state.party_x,
                source->state.party_y, scout == 6 ? -1 : 1,
                &stair_map, &stair_x, &stair_y)) goto done;
        record[6] = (uint8_t)position; record[7] = (uint8_t)(position >> 8);
    }
    if (scout == 3) {
        if (!test_map_teleporter_pair(source, &origin_x, &origin_y)) {
            fprintf(stderr, "teleporter fixture setup failed\n"); goto done;
        }
        stage = 20;
    }
    if (scout == 1 || scout == 3 || scout >= 4) {
        /* Construct a bounded minion/missile chain in unused retail pool
         * slots. The original save and dungeon files remain unchanged. */
        int mi = source->record_pools.pools[4].record_count - 1;
        int si = source->record_pools.pools[14].record_count - 1;
        uint16_t mh, sh;
        uint8_t *minion = NULL, *missile = NULL;
        while (mi >= 0) {
            minion = dm2_v1_record_pool_address_mut(&source->record_pools, (int16_t)(0x1000 | mi));
            if (minion && minion[0] == 0xff && minion[1] == 0xff) break;
            --mi;
        }
        while (si >= 0) {
            missile = dm2_v1_record_pool_address_mut(&source->record_pools, (int16_t)(0x3800 | si));
            if (missile && missile[0] == 0xff && missile[1] == 0xff) break;
            --si;
        }
        mh = (uint16_t)(0x1000 | mi); sh = (uint16_t)(0x3800 | si);
        uint16_t position = (uint16_t)((scout == 3 ? origin_x : source->state.party_x) |
            ((scout == 3 ? origin_y : source->state.party_y) << 5) | (source->state.party_map << 10));
        if (mi < 0 || si < 0 || mi > 1023 || si > 1023 ||
            !(minion = dm2_v1_record_pool_address_mut(&source->record_pools, (int16_t)mh)) ||
            !(missile = dm2_v1_record_pool_address_mut(&source->record_pools, (int16_t)sh))) goto done;
        record[2] = (uint8_t)mh; record[3] = (uint8_t)(mh >> 8);
        record[5] = (uint8_t)((record[5] & 0x1fu) | 0x20u);
        minion[0] = 0xfe; minion[1] = 0xff;
        minion[2] = (uint8_t)sh; minion[3] = (uint8_t)(sh >> 8);
        missile[0] = 0xfe; missile[1] = 0xff;
        missile[2] = 0x01; missile[3] = 0x24;
        missile[4] = (uint8_t)position; missile[5] = (uint8_t)(position >> 8);
    }
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source)) goto done;
    stage = 21;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    stage = 22;
    if (!dm2_v1_runtime_get_source_hero_state(3, &before) || before.cur_mp <= 0) goto done;
    stage = 3;
    memset(&render, 0, sizeof(render));
    (void)dm2_v1_boot_runtime_render_frame(launch.profile, closed, 320, 320, 200,
                                           NULL, NULL, &render);
    if (!render.v1_succeeded || !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_source_hero_state(3, &after) || after.cur_mp != before.cur_mp - 1 ||
        !dm2_v1_boot_query_expanded_rect_receipt(launch.profile, 99, &dimensions) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(launch.profile, 99,
            dimensions.rect.w, dimensions.rect.h, &rect)) goto done;
    stage = 4;
    memset(&render, 0, sizeof(render));
    (void)dm2_v1_boot_runtime_render_frame(launch.profile, opened, 320, 320, 200,
                                           NULL, NULL, &render);
    if (!render.v1_succeeded) goto done;
    if (!scout) {
        const uint8_t *font = NULL;
        uint32_t hash = 0;
        DM2_V1_InterfacePalette palette;
        if (!dm2_v1_boot_interface_font_table(launch.profile, &font, &hash) || !hash ||
            !dm2_v1_boot_interface_palette(launch.profile, &palette)) goto done;
        for (int i = 0; i < 4; ++i) {
            DM2_V1_InterfaceRect label;
            if (!dm2_v1_boot_query_blit_rect_for_dimensions(launch.profile,
                    (uint16_t)(105 + i), 5, 5, &label)) goto done;
            for (int row = 0; row < 6; ++row)
                for (int col = 0; col < 6; ++col) {
                    int x = label.x + col, y = label.y + label.h - 5 + row;
                    uint8_t bits = font[row * 128 + 'r' + i];
                    uint8_t expected = palette.palette16[0];
                    /* The button shows through around the letter. */
                    if (col >= 5 || !(bits & (0x10u >> col))) continue;
                    if (x < 0 || x >= 320 || y < 0 || y >= 200 ||
                        opened[y * 320 + x] != expected) goto done;
                }
        }
    }
    for (int y = rect.y; y < rect.y + rect.h; ++y)
        for (int x = rect.x; x < rect.x + rect.w; ++x)
            if (opened[y * 320 + x] != closed[y * 320 + x]) ++changed;
    for (int y = rect.y + 1; y < rect.y + rect.h - 1; ++y)
        for (int x = rect.x + 1; x < rect.x + rect.w - 1; ++x)
            colors[opened[y * 320 + x]] = 1;
    stage = 5;
    {
        int unique = 0;
        for (int i = 0; i < 256; ++i) unique += colors[i];
        if (unique < 2) goto done;
    }
    if (scout == 2 || scout == 3) {
        uint8_t cls2, palette[16], *pixels = NULL;
        uint32_t hash;
        int w, h, stride, matches = 0, expected = 0;
        int marker_x = rect.x + 25, marker_y = rect.y + 25;
        DM2_V1_SkprojectQueryCls2Receipt cls_receipt;
        if (scout == 3) {
            DM2_V1_RuntimeMagicMapGridReceipt grid;
            int located = 0;
            (void)dm2_v1_runtime_collect_magic_map_grid(origin_x, origin_y,
                source->state.party_map, dm2_v1_runtime_get_party_dir(), 0, 0, &grid);
            for (unsigned i = 0; i < grid.cell_count; ++i) {
                const DM2_V1_RuntimeMagicMapCell *cell = &grid.cells[i];
                if (cell->valid && cell->map == source->state.party_map &&
                    cell->x == source->state.party_x && cell->y == source->state.party_y) {
                    marker_x = rect.x + 1 + (cell->side + 3) * 8;
                    marker_y = rect.y + 1 + (3 - cell->forward) * 8;
                    located = 1; break;
                }
            }
            if (!located) goto done;
        }
        if ((scout == 2 && dm2_v1_runtime_click_magic_map(rect.x + 28, rect.y + 28)) ||
            !dm2_v1_skproject_query_cls2_from_record(map_link, &source->record_pools,
                &cls2, &cls_receipt) ||
            !dm2_v1_asset_load_image_local_palette(dm2_v1_boot_asset_loader(launch.profile),
                DM2_GDAT_CATEGORY_CONTAINERS, cls2, 0x40, palette, &hash) ||
            dm2_v1_boot_gdat_image_asset_fetch(launch.profile, DM2_GDAT_CATEGORY_CONTAINERS,
                cls2, 0x40, &pixels, &w, &h, &stride)) goto done;
        if (w < (scout == 3 ? 35 : 21) || h < 7 || stride < w) {
            dm2_v1_boot_gdat_image_asset_free(pixels);
            goto done;
        }
        for (int frame = scout == 3 ? 3 : 2; frame <= (scout == 3 ? 4 : 2); ++frame) {
            int count = 0, total = 0;
            for (int y = 0; y < 7; ++y)
                for (int x = 0; x < 7; ++x) {
                    uint8_t color = pixels[y * stride + frame * 7 + x];
                    if (color != 10) {
                        ++total;
                        if (opened[(marker_y + y) * 320 + marker_x + x] ==
                            (color < 16 ? palette[color] : color)) ++count;
                    }
                }
            if (count > matches) { matches = count; expected = total; }
        }
        dm2_v1_boot_gdat_image_asset_free(pixels);
        if (expected < 10 || matches != expected) {
            fprintf(stderr, "teleporter marker scout=%d matches=%d expected=%d\n", scout, matches, expected);
            goto done;
        }
    }
    if (scout == 1) {
        DM2_V1_RuntimeMagicMapGridReceipt grid;
        uint8_t moved[320 * 200] = {0};
        int clicked = 0, marker_changed = 0;
        (void)dm2_v1_runtime_collect_magic_map_grid(
            source->state.party_x, source->state.party_y, source->state.party_map,
            dm2_v1_runtime_get_party_dir(), 0, 0, &grid);
        stage = 51;
        if (dm2_v1_runtime_click_magic_map(rect.x + 8, rect.y + 2)) goto done;
        for (unsigned i = 0; i < grid.cell_count && !clicked; ++i) {
            const DM2_V1_RuntimeMagicMapCell *c = &grid.cells[i];
            if (!c->valid || !c->tile_summary_valid || (c->tile_value >> 5) != 1 ||
                (c->side == 0 && c->forward == 0)) continue;
            clicked = dm2_v1_runtime_click_magic_map(
                rect.x + 1 + (c->side + 3) * 8 + 3,
                rect.y + 1 + (3 - c->forward) * 8 + 3);
        }
        stage = 52;
        if (!clicked) goto done;
        memset(&render, 0, sizeof(render));
        (void)dm2_v1_boot_runtime_render_frame(launch.profile, moved, 320, 320, 200,
                                               NULL, NULL, &render);
        if (!render.v1_succeeded) goto done;
        for (int y = rect.y; y < rect.y + rect.h; ++y)
            for (int x = rect.x; x < rect.x + rect.w; ++x)
                marker_changed += moved[y * 320 + x] != opened[y * 320 + x];
        stage = 53;
        if (!marker_changed) goto done;
    }
    if (scout >= 4) {
        const DM2_V1_DungeonData *dungeon;
        const DM2_V1_RecordPoolSet *pools;
        const DM2_V1_AssetLoader *loader;
        const uint8_t *live;
        uint16_t destination;
        stage = 55;
        if (!dm2_v1_runtime_click_magic_map(rect.x + 28, rect.y + 28)) {
            fprintf(stderr, "map vertical click rejected scout=%d\n", scout);
            goto done;
        }
        if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader) ||
            !(live = dm2_v1_record_pool_address(pools, (int16_t)map_link))) goto done;
        destination = dungeon->words_big_endian ?
            (uint16_t)((live[6] << 8) | live[7]) : (uint16_t)(live[6] | (live[7] << 8));
        if ((destination >> 10) != stair_map || (destination & 31) != stair_x ||
            ((destination >> 5) & 31) != stair_y) {
            fprintf(stderr, "map vertical destination scout=%d got=%d:%d,%d want=%d:%d,%d\n",
                scout, destination >> 10, destination & 31, (destination >> 5) & 31,
                stair_map, stair_x, stair_y);
            goto done;
        }
    }
    stage = 54;
    if (!scout) {
        uint8_t toggled[320 * 200] = {0};
        DM2_V1_InterfaceRect icon;
        DM2_V1_SkprojectQueryCls2Receipt cls_receipt;
        uint8_t cls2;
        int icon_changed = 0;
        if (!dm2_v1_skproject_query_cls2_from_record(map_link, &source->record_pools,
                &cls2, &cls_receipt) || !test_map_rune_icon(launch.profile, cls2, 0x49, opened) ||
            !dm2_v1_boot_query_blit_rect_for_dimensions(launch.profile, 101, 9, 9, &icon) ||
            !dm2_v1_runtime_click_magical_map_rune(0)) goto done;
        memset(&render, 0, sizeof(render));
        (void)dm2_v1_boot_runtime_render_frame(launch.profile, toggled, 320, 320, 200,
                                               NULL, NULL, &render);
        if (!render.v1_succeeded) goto done;
        for (int y = icon.y; y < icon.y + icon.h; ++y)
            for (int x = icon.x; x < icon.x + icon.w; ++x)
                icon_changed += toggled[y * 320 + x] != opened[y * 320 + x];
        if (!icon_changed || !test_map_rune_icon(launch.profile, cls2, 0x4a, toggled) ||
            !dm2_v1_runtime_click_magical_map_rune(0)) goto done;
    }
    if (!changed ||
        (!scout && dm2_v1_runtime_click_magic_map(rect.x + 5, rect.y + 5)) ||
        !dm2_v1_runtime_click_magical_map_rune(0) ||
        !dm2_v1_runtime_enter_spell_mode(3, 0) ||
        dm2_v1_runtime_click_magical_map_rune(0) ||
        dm2_v1_runtime_click_magic_map(rect.x + 5, rect.y + 5)) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "Magic map fixture stage=%d changed=%d\n", stage, changed);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* Find a retail floor object in the saved map and compare the map with
 * the object rune off and on. The source save remains untouched. */
static int test_magic_map_overlay(const char *archive, const char *path, int mode)
{
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeMagicMapGridReceipt grid;
    DM2_V1_BootRuntimeRenderReceipt render;
    DM2_V1_BootExpandedRectReceipt dimensions;
    DM2_V1_InterfaceRect rect;
    uint8_t before[320 * 200] = {0}, after[320 * 200] = {0};
    int found = 0, ok = 0, changed = 0, stage = 0;
    memset(&launch, 0, sizeof(launch));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) || !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate ||
        !test_map_grow_pool(source, 4, 1) || !test_map_grow_pool(source, 5, 1) ||
        !test_map_grow_pool(source, 14, 1) || !test_map_grow_pool(source, 15, 1))
        goto done;
    {
        const DM2_V1_DungeonData *dungeon = launch.profile->dungeon_data;
        const uint16_t map_link = test_box_to_hand(source);
        uint8_t *map = map_link ? dm2_v1_record_pool_address_mut(
            &source->record_pools, (int16_t)map_link) : NULL;
        DM2_V1_SkprojectSetItemtypeReceipt itemtype;
        if (!map || !dm2_v1_skproject_set_itemtype(map_link, 8, &source->record_pools, &itemtype))
            goto done;
        map[4] = (uint8_t)((map[4] & ~6u) | 2u);
        source->heroes[3].curMP = source->heroes[3].maxMP = 10;
        for (int level = 0; level < dungeon->level_count && !found; ++level) {
            if (dm2_v1_dungeon_is_outdoor(dungeon, level)) continue;
            for (int x = 1; x < dungeon->level_widths[level] - 1 && !found; ++x)
                for (int y = 1; y < dungeon->level_heights[level] - 1 && !found; ++y) {
                    uint16_t root;
                    int tile = dm2_v1_dungeon_get_tile_raw(dungeon, level, x, y);
                    if (tile < 0 || (tile >> 5) != 1 ||
                        !dm2_v1_sksave_map_owner_tile_record_link(&source->map_owner,
                            level, x, y, &root)) continue;
                    int pool = dm2_v1_record_handle_pool((int16_t)root);
                    if (pool < 5 || pool > 10) continue;
                    {
                        DM2_V1_SksaveMapRestoreContext context = {
                            &source->map_owner, &source->record_pools
                        };
                        int pool_id = mode == 5 ? 14 : mode == 4 ? 15 : mode ? 4 : 5;
                        int base = pool_id << 10;
                        int slot = source->record_pools.pools[pool_id].record_count - 1;
                        int weapon = -1;
                        uint8_t *item = NULL;
                        for (int i = 0; i < 128; ++i) {
                            size_t size = 0;
                            uint16_t ai_flags = 0;
                            const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(launch.profile);
                            DM2_V1_GdatImageMetadata metadata;
                            const DM2_AIDefinition *ai = mode == 3 ? dm2_v1_creature_ai_spec(i) : NULL;
                            if (mode > 0 && mode < 4 && (!dm2_v1_creature_ai_spec_flags(i, &ai_flags) ||
                                !!(ai_flags & DM2_AIFLAG_STATIC) != (mode >= 2))) continue;
                            if (mode == 3 && (!ai || !(ai->w30 & 0x0f))) continue;
                            if (mode > 0 && mode < 4 && (!dm2_v1_asset_load_image_metadata(loader,
                                DM2_GDAT_CATEGORY_CREATURES, i, DM2_GDAT_IMG_MAP_CHIP, &metadata) ||
                                metadata.width < 14 || metadata.height < 7)) continue;
                            if (mode == 4 && (!dm2_v1_asset_load_image_metadata(loader,
                                DM2_GDAT_CATEGORY_SPELL_MISSILES, i, DM2_GDAT_IMG_MAP_CHIP, &metadata) ||
                                metadata.width < 21 || metadata.height < 7)) continue;
                            if (dm2_v1_asset_load_typed_sized(loader,
                                mode == 4 ? DM2_GDAT_CATEGORY_SPELL_MISSILES :
                                mode && mode != 5 ? DM2_GDAT_CATEGORY_CREATURES : DM2_GDAT_CATEGORY_WEAPONS,
                                i, DM2_GDAT_ENTRY_TYPE_IMAGE, DM2_GDAT_IMG_MAP_CHIP, &size) && size) {
                                weapon = i;
                                break;
                            }
                        }
                        while (slot >= 0) {
                            item = dm2_v1_record_pool_address_mut(&source->record_pools,
                                (int16_t)(base | slot));
                            if (item && item[0] == 0xff && item[1] == 0xff) break;
                            --slot;
                        }
                        if (slot < 0 || slot > 1023 || !item || weapon < 0) goto done;
                        if (mode == 4) {
                            memset(item, 0, (size_t)source->record_pools.pools[pool_id].record_size);
                            item[2] = (uint8_t)weapon;
                        } else if (mode == 5) {
                            int n = source->record_pools.pools[5].record_count - 1;
                            uint8_t *payload = NULL;
                            while (n >= 0) {
                                payload = dm2_v1_record_pool_address_mut(&source->record_pools,
                                    (int16_t)(0x1400 | n));
                                if (payload && payload[0] == 0xff && payload[1] == 0xff) break;
                                --n;
                            }
                            if (n < 0 || n > 1023 || !payload ||
                                !dm2_v1_skproject_set_itemtype((uint16_t)(0x1400 | n),
                                    (uint8_t)weapon, &source->record_pools, &itemtype)) goto done;
                            memset(item, 0, (size_t)source->record_pools.pools[pool_id].record_size);
                            payload[0] = 0xfe; payload[1] = 0xff;
                            uint16_t link = (uint16_t)(0x1400 | n);
                            item[2] = (uint8_t)link; item[3] = (uint8_t)(link >> 8);
                            DM2_V1_TimerEntry entry;
                            dm2_v1_timer_entry_init(&entry);
                            dm2_v1_timer_set_mticks(&entry, (int16_t)level, 0x7fffff);
                            entry.ttype = 0x1d;
                            uint16_t missile = (uint16_t)(base | slot);
                            entry.xA = (int8_t)missile; entry.yA = (int8_t)(missile >> 8);
                            entry.wvalueB = 0;
                            int timer = dm2_v1_timer_queue(&source->runtime_timer_queue, &entry);
                            if (timer < 0) goto done;
                            item[6] = (uint8_t)timer; item[7] = (uint8_t)(timer >> 8);
                        } else if (mode) {
                            memset(item, 0, (size_t)source->record_pools.pools[pool_id].record_size);
                            item[2] = item[3] = 0xff;
                            item[4] = (uint8_t)weapon; item[5] = 0xff; item[6] = 100;
                            if (mode == 3) {
                                int n = source->record_pools.pools[5].record_count - 1;
                                uint8_t *held = NULL;
                                while (n >= 0) {
                                    held = dm2_v1_record_pool_address_mut(&source->record_pools,
                                        (int16_t)(0x1400 | n));
                                    if (held && held[0] == 0xff && held[1] == 0xff) break;
                                    --n;
                                }
                                if (n < 0 || n > 1023 || !held) goto done;
                                uint16_t kind = 0;
                                for (; kind < 128; ++kind) {
                                    size_t size = 0;
                                    if (dm2_v1_asset_load_typed_sized(dm2_v1_boot_asset_loader(launch.profile),
                                        DM2_GDAT_CATEGORY_WEAPONS, kind, DM2_GDAT_ENTRY_TYPE_IMAGE,
                                        DM2_GDAT_IMG_MAP_CHIP, &size) && size) break;
                                }
                                if (kind == 128 || !dm2_v1_skproject_set_itemtype(
                                    (uint16_t)(0x1400 | n), (uint8_t)kind, &source->record_pools,
                                    &itemtype)) goto done;
                                held[0] = 0xfe; held[1] = 0xff;
                                uint16_t link = (uint16_t)(0x1400 | n);
                                item[2] = (uint8_t)link; item[3] = (uint8_t)(link >> 8);
                            }
                        } else if (!dm2_v1_skproject_set_itemtype((uint16_t)(base | slot),
                                (uint8_t)weapon, &source->record_pools, &itemtype)) goto done;
                        item[0] = (uint8_t)root; item[1] = (uint8_t)(root >> 8);
                        dm2_v1_sksave_map_owner_change_current_map(&source->map_owner, level);
                        dm2_v1_sksave_map_restore_set_tile_record_link(&context, x, y,
                            (uint16_t)(base | slot));
                    }
                    source->state.party_map = (uint16_t)level;
                    source->state.party_x = (uint16_t)x;
                    source->state.party_y = (uint16_t)y;
                    found = 1;
                }
        }
    }
    if (!found) goto done;
    stage = 1;
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_boot_query_expanded_rect_receipt(launch.profile, 99, &dimensions) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(launch.profile, 99,
            dimensions.rect.w, dimensions.rect.h, &rect)) goto done;
    stage = 2;
    (void)dm2_v1_runtime_collect_magic_map_grid(source->state.party_x, source->state.party_y,
        source->state.party_map, dm2_v1_runtime_get_party_dir(), 0, 0, &grid);
    if (!dm2_v1_boot_runtime_render_frame(launch.profile, before, 320, 320, 200,
            NULL, NULL, &render) ||
        !dm2_v1_runtime_click_magical_map_rune(mode && mode < 4 ? 0 : 2) ||
        (mode == 3 && !dm2_v1_runtime_click_magical_map_rune(2)) ||
        !dm2_v1_boot_runtime_render_frame(launch.profile, after, 320, 320, 200,
            NULL, NULL, &render)) goto done;
    stage = 3;
    for (unsigned i = 0; i < grid.cell_count; ++i) {
        const DM2_V1_RuntimeMagicMapCell *c = &grid.cells[i];
        if (!c->valid || !c->tile_summary_valid || c->tile_summary_words[0] != 1 ||
            c->map != source->state.party_map || c->x != source->state.party_x ||
            c->y != source->state.party_y) continue;
        int px = rect.x + 1 + (c->side + 3) * 8;
        int py = rect.y + 1 + (3 - c->forward) * 8;
        if (mode == 4) {
            uint8_t *pixels = NULL, palette[16];
            uint32_t hash;
            int w, h, stride;
            uint8_t *cloud = dm2_v1_record_pool_address_mut(&source->record_pools,
                (int16_t)c->tile_summary_words[2]);
            if (!cloud || !dm2_v1_asset_load_image_local_palette(dm2_v1_boot_asset_loader(launch.profile),
                DM2_GDAT_CATEGORY_SPELL_MISSILES, cloud[2] & 127, DM2_GDAT_IMG_MAP_CHIP, palette, &hash) ||
                dm2_v1_boot_gdat_image_asset_fetch(launch.profile, DM2_GDAT_CATEGORY_SPELL_MISSILES,
                    cloud[2] & 127, DM2_GDAT_IMG_MAP_CHIP, &pixels, &w, &h, &stride)) goto done;
            if (w >= 21 && h >= 7)
                for (int frame = 1; frame <= 2; ++frame)
                    for (int flip = 0; flip < 4; ++flip) {
                        int matches = 0;
                        for (int y = 0; y < 7; ++y)
                            for (int x = 0; x < 7; ++x) {
                                int sx = (flip & 1) ? 6 - x : x;
                                int sy = (flip & 2) ? 6 - y : y;
                                uint8_t color = pixels[sy * stride + frame * 7 + sx];
                                if (color < 16 && color != 10 &&
                                    after[(py + y) * 320 + px + x] == palette[color]) ++matches;
                            }
                        if (matches > changed) changed = matches;
                    }
            dm2_v1_boot_gdat_image_asset_free(pixels);
        } else if (mode == 3 || mode == 5) {
            uint8_t *pixels = NULL, palette[16], cls1, cls2;
            uint32_t hash;
            int w, h, stride;
            DM2_V1_SkprojectQueryCls1Receipt r1;
            DM2_V1_SkprojectQueryCls2Receipt r2;
            uint8_t *creature = dm2_v1_record_pool_address_mut(&source->record_pools,
                (int16_t)c->tile_summary_words[2]);
            uint16_t held = creature ? (uint16_t)(creature[2] | (creature[3] << 8)) : 0xffff;
            if (!creature || !dm2_v1_skproject_query_cls1_from_record_ex(held, &source->record_pools, &cls1, &r1) ||
                !dm2_v1_skproject_query_cls2_from_record(held, &source->record_pools, &cls2, &r2) ||
                !dm2_v1_asset_load_image_local_palette(dm2_v1_boot_asset_loader(launch.profile),
                    cls1, cls2, DM2_GDAT_IMG_MAP_CHIP, palette, &hash) ||
                dm2_v1_boot_gdat_image_asset_fetch(launch.profile, cls1, cls2,
                    DM2_GDAT_IMG_MAP_CHIP, &pixels, &w, &h, &stride)) goto done;
            int flip = (int)((((mode == 5 ? c->tile_summary_words[2] : held) >> 14) -
                               dm2_v1_runtime_get_party_dir()) & 3);
            static const int flips[4] = {0, 1, 3, 2};
            int frame = 0;
            if (mode == 5 && w >= 28) {
                const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(launch.profile);
                int e8 = dm2_v1_query_gdat_entry_if_loadable(loader, cls1, cls2, DM2_GDAT_ENTRY_TYPE_IMAGE, 8, NULL);
                int ec = dm2_v1_query_gdat_entry_if_loadable(loader, cls1, cls2, DM2_GDAT_ENTRY_TYPE_IMAGE, 12, NULL);
                int ea = dm2_v1_query_gdat_entry_if_loadable(loader, cls1, cls2, DM2_GDAT_ENTRY_TYPE_IMAGE, 10, NULL);
                int e9 = dm2_v1_query_gdat_entry_if_loadable(loader, cls1, cls2, DM2_GDAT_ENTRY_TYPE_IMAGE, 9, NULL);
                int frame_class = !e8 ? -1 : !ec ? 3 : ea ? 1 : e9 ? 0 : 2;
                frame = dm2_v1_viewport_projectile_frame_for_map_chip(
                    0, 0, 0, dm2_v1_runtime_get_party_dir(), w / 7, frame_class);
            }
            if ((frame + 1) * 7 <= w && h >= 7)
                for (int y = 0; y < 7; ++y)
                    for (int x = 0; x < 7; ++x) {
                        int sx = (flips[flip] & 1) ? 6 - x : x;
                        int sy = (flips[flip] & 2) ? 6 - y : y;
                        uint8_t color = pixels[sy * stride + frame * 7 + sx];
                        if (color < 16 && color != 10 &&
                            after[(py + y) * 320 + px + x] == palette[color]) ++changed;
                    }
            dm2_v1_boot_gdat_image_asset_free(pixels);
        } else if (mode) {
            uint8_t *pixels = NULL, palette[16];
            uint32_t hash;
            int w, h, stride;
            uint8_t *record = dm2_v1_record_pool_address_mut(&source->record_pools,
                (int16_t)c->tile_summary_words[2]);
            if (!record || !dm2_v1_asset_load_image_local_palette(dm2_v1_boot_asset_loader(launch.profile),
                DM2_GDAT_CATEGORY_CREATURES, record[4], DM2_GDAT_IMG_MAP_CHIP, palette, &hash) ||
                dm2_v1_boot_gdat_image_asset_fetch(launch.profile, DM2_GDAT_CATEGORY_CREATURES,
                    record[4], DM2_GDAT_IMG_MAP_CHIP, &pixels, &w, &h, &stride)) goto done;
            if (w >= 14 && h >= 7) {
                for (int frame = 0; frame < (mode == 2 && w >= 70 ? 10 : 2); ++frame) {
                    if (mode == 2 && frame > 1 && frame < 8) continue;
                    int matches = 0;
                    for (int y = 0; y < 7; ++y)
                        for (int x = 0; x < 7; ++x) {
                            int flip = (dm2_v1_runtime_get_party_dir() - record[15]) & 3;
                            int sx = flip >= 2 ? 6 - x : x;
                            int sy = flip >= 2 ? 6 - y : y;
                            uint8_t color = pixels[sy * stride + frame * 7 + sx];
                            if (color < 16 && color != 10 &&
                                after[(py + y) * 320 + px + x] == palette[color]) ++matches;
                        }
                    if (matches > changed) changed = matches;
                }
            }
            dm2_v1_boot_gdat_image_asset_free(pixels);
        } else {
            for (int y = py; y < py + 7; ++y)
                for (int x = px; x < px + 7; ++x)
                    changed += before[y * 320 + x] != after[y * 320 + x];
        }
    }
    ok = changed >= (mode ? 5 : 1);
done:
    if (!ok) fprintf(stderr, "Magic map object mode=%d stage=%d found=%d changed=%d\n", mode, stage, found, changed);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

static int test_hud_bar_pixels(DM2_V1_BootProfile *profile,
    const DM2_V1_HudPartyState *hud, const uint8_t *frame, int slot,
    const DM2_V1_InterfaceRect *bar, const DM2_V1_InterfaceRect *fill,
    uint8_t fill_color, uint8_t shadow_color)
{
    DM2_V1_GdatHudM11CommandPlan plan = {0};
    int ok = 0;
    if (!dm2_v1_boot_gdat_hud_m11_command_plan(profile, hud, &plan)) return 0;
    for (int i = 0; i < plan.command_count; ++i) {
        const DM2_V1_GdatHudM11Command *cmd = &plan.commands[i];
        if (cmd->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MAC_STATUS_PANE ||
            cmd->destination_rect_id != 161 + slot || !cmd->pixels) continue;
        if (cmd->width != cmd->destination.w ||
            cmd->height != cmd->destination.h ||
            bar->x < cmd->destination.x || bar->y < cmd->destination.y ||
            bar->x + bar->w > cmd->destination.x + cmd->width ||
            bar->y + bar->h > cmd->destination.y + cmd->height) break;
        ok = 1;
        for (int y = bar->y; y < bar->y + bar->h; ++y)
            for (int x = bar->x; x < bar->x + bar->w; ++x) {
                uint8_t pixel = cmd->pixels[(y - cmd->destination.y) * cmd->width +
                                             x - cmd->destination.x];
                uint8_t expected;
                if (pixel >= 16) { ok = 0; continue; }
                expected = cmd->palette16[pixel];
                if (fill && x >= fill->x + 1 && x < fill->x + fill->w + 1 &&
                    y >= fill->y + 1 && y < fill->y + fill->h + 1)
                    expected = shadow_color;
                if (fill && x >= fill->x && x < fill->x + fill->w &&
                    y >= fill->y && y < fill->y + fill->h)
                    expected = fill_color;
                if (frame[y * 320 + x] != expected) {
                    fprintf(stderr, "HUD pixel slot=%d xy=%d,%d got=%u expected=%u\n",
                        slot, x, y, frame[y * 320 + x], expected);
                    ok = 0;
                }
            }
        break;
    }
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    return ok;
}

/* SKProject DM2_DRAW_PLAYER_3STAT_HEALTH_BAR uses the source RAW4
 * rectangles and the champion's color. Verify the fill, offset shadow and
 * visible source pane after a physical HUD composition. */
static int test_hud_stat_pixels(DM2_V1_BootProfile *profile,
    const DM2_V1_HudPartyState *hud, const uint8_t *frame)
{
    static const uint8_t colors[4] = { 7, 11, 8, 14 };
    DM2_V1_InterfaceHudLayout layout;
    DM2_V1_InterfacePalette palette;
    int checked = 0;
    if (!profile || !hud || !frame ||
        !dm2_v1_boot_interface_hud_layout(profile, &layout) ||
        !dm2_v1_boot_interface_palette(profile, &palette)) return 0;
    for (int slot = 0; slot < hud->champion_count && slot < 4; ++slot) {
        const DM2_V1_HudChampionState *hero = &hud->champions[slot];
        if (!hero->occupied || !hero->state_source_bound ||
            !hero->current_hp_source_bound || hero->current_hp <= 0 ||
            !hero->stat_scale_source_bound) continue;
        if (hero->stat_bar_color != colors[slot]) return 0;
        for (int stat = 0; stat < 3; ++stat) {
            const DM2_V1_InterfaceRect *raw = &layout.status[slot][stat];
            DM2_V1_InterfaceRect bar, fill = {0};
            int height = (int)((uint32_t)raw->h * hero->stat_scale[stat] / 10000u);
            if (!(layout.status_valid_mask[slot] & (1u << stat)) ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(profile,
                    (uint16_t)(193 + slot + stat * 4), raw->w, raw->h, &bar))
                return 0;
            if (hero->stat_scale[stat]) {
                if (!height) height = 1;
                if (!dm2_v1_boot_query_blit_rect_for_dimensions(profile,
                        (uint16_t)(193 + slot + stat * 4), raw->w, height, &fill))
                    return 0;
            }
            if (bar.x < 0 || bar.y < 0 || bar.x + bar.w > 320 ||
                bar.y + bar.h > 200) return 0;
            if (!test_hud_bar_pixels(profile, hud, frame, slot, &bar,
                    hero->stat_scale[stat] ? &fill : NULL,
                    palette.palette16[colors[slot]], palette.palette16[0]))
                return 0;
            ++checked;
        }
    }
    if (!checked) fprintf(stderr, "HUD pixel test has no bound live bars\n");
    return checked > 0;
}

static int test_hud_portrait_pixels(DM2_V1_BootProfile *profile,
    const DM2_V1_HudPartyState *hud, const uint8_t *frame)
{
    DM2_V1_GdatHudM11CommandPlan plan = {0};
    int checked = 0, ok = 0;
    if (!profile || !hud || !frame ||
        !dm2_v1_boot_gdat_hud_m11_command_plan(profile, hud, &plan)) return 0;
    for (int i = 0; i < plan.command_count; ++i) {
        const DM2_V1_GdatHudM11Command *cmd = &plan.commands[i];
        DM2_V1_InterfaceRect rect;
        int16_t sx = 0, sy = 0;
        /* A champion type's own picture, or the generic one if it has none. */
        if (cmd->kind != DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT)
            continue;
        if (cmd->destination_rect_id < 173 || cmd->destination_rect_id > 176 ||
            !dm2_v1_boot_query_blit_rect_details(profile, cmd->destination_rect_id,
                cmd->width, cmd->height, &rect, &sx, &sy) ||
            sx < 0 || sy < 0 || sx + rect.w > cmd->width ||
            sy + rect.h > cmd->height || !cmd->pixels) goto done;
        /* The champion's name is written over the top of the picture. */
        const int slot = cmd->destination_rect_id - 173;
        DM2_V1_InterfaceRect name = {0};
        int length = 0;
        while (length < DM2_V1_HUD_CHAMPION_NAME_MAX &&
               hud->champions[slot].name[length]) ++length;
        if (length && !dm2_v1_boot_query_blit_rect_for_dimensions(profile,
                (uint16_t)(165 + slot), length * 6 - 1, 5, &name)) goto done;
        for (int y = 0; y < rect.h; ++y)
            for (int x = 0; x < rect.w; ++x) {
                uint8_t pixel = cmd->pixels[(sy + y) * cmd->width + sx + x];
                const int fx = rect.x + x, fy = rect.y + y;
                if (length && fx >= name.x && fx < name.x + length * 6 + 1 &&
                    fy >= name.y && fy < name.y + 7) continue;
                /* Type pictures are direct-colour, like the rune icons. */
                if (frame[fy * 320 + fx] !=
                    (pixel < 16 ? cmd->palette16[pixel] : pixel)) {
                    fprintf(stderr, "Portrait mismatch cat=%u rect=%u xy=%d,%d\n",
                        cmd->gdat_category, cmd->destination_rect_id, x, y);
                    goto done;
                }
            }
        ++checked;
    }
    {
        /* The DOS program draws the picture only for the champion whose
         * sheet is open (SkWinCore.cpp:14588,14661). */
        const int shown = hud->status_hero_index;
        const int expected = shown >= 0 && shown < hud->champion_count &&
            shown < 4 && hud->champions[shown].occupied &&
            (!hud->champions[shown].current_hp_source_bound ||
             hud->champions[shown].current_hp != 0);
        ok = checked == expected;
    }
done:
    dm2_v1_gdat_hud_m11_command_plan_free(&plan);
    return ok;
}

/* QUERY_FONT expands the six-row source table. DRAW_STRONG_TEXT draws
 * the foreground last, after its two shadow passes. Check those foreground
 * pixels independently of the portrait and panel underneath. */
static int test_hud_name_pixels(DM2_V1_BootProfile *profile,
    const DM2_V1_HudPartyState *hud, const uint8_t *frame)
{
    const uint8_t *rows = NULL;
    uint32_t hash = 0;
    DM2_V1_InterfacePalette palette;
    DM2_V1_InterfaceActionTable actions;
    uint8_t colors[16];
    int checked = 0;
    if (!profile || !hud || !frame ||
        !dm2_v1_boot_interface_font_table(profile, &rows, &hash) || !hash ||
        !dm2_v1_boot_interface_palette(profile, &palette) ||
        !dm2_v1_boot_interface_action_table(profile, &actions)) return 0;
    memcpy(colors, palette.palette16, sizeof(colors));
    if (!dm2_v1_interface_action_table_remap_palette(
            &actions, colors, 16, 0, -1, -1)) return 0;
    for (int slot = 0; slot < hud->champion_count && slot < 4; ++slot) {
        const DM2_V1_HudChampionState *hero = &hud->champions[slot];
        DM2_V1_InterfaceRect rect;
        uint8_t mask[7][DM2_V1_HUD_CHAMPION_NAME_MAX * 6 + 1] = {{0}};
        size_t length = 0;
        if (!hero->occupied) continue;
        /* The name of the champion whose sheet is open stands on the sheet. */
        if (hud->status_hero_source_bound && hud->status_hero_index == slot)
            continue;
        while (length < DM2_V1_HUD_CHAMPION_NAME_MAX && hero->name[length]) ++length;
        if (!length) continue;
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(profile,
                (uint16_t)(165 + slot), (int)length * 6 - 1, 5, &rect))
            return 0;
        for (int pass = 0; pass < 3; ++pass)
            for (size_t glyph = 0; glyph < length; ++glyph) {
                unsigned char character = (unsigned char)hero->name[glyph];
                if (character >= 128) return 0;
                for (int row = 0; row < 6; ++row)
                    for (int col = 0; col < 5; ++col) {
                        if (!(rows[row * 128 + character] & (0x10u >> col))) continue;
                        mask[row + (pass < 2)][glyph * 6 + col + (pass == 1)] =
                            pass == 2 ? 2 : 1;
                    }
            }
        for (int row = 0; row < 7; ++row)
            for (size_t col = 0; col < length * 6 + 1; ++col) {
                int x = rect.x + (int)col, y = rect.y + row;
                if (!mask[row][col]) continue;
                if (x < 0 || x >= 320 || y < 0 || y >= 200 ||
                    frame[y * 320 + x] != colors[mask[row][col] == 1 ? 0 :
                                                hero->leader ? 9 : 15]) {
                    fprintf(stderr, "HUD name pixel slot=%d xy=%d,%d\n", slot, x, y);
                    return 0;
                }
                ++checked;
            }
    }
    return checked > 0;
}

/* Two ways of entering the same spell panel must produce the same HUD.
 * No game tick runs between frames. The last physical hand must not
 * overwrite the source-selected spell sentinel in the hand graphics. */
static int test_spell_hand_overlay(DM2_V1_BootProfile *profile)
{
    uint8_t first[320 * 200] = {0}, second[320 * 200] = {0};
    DM2_V1_BootRuntimeRenderReceipt render;
    int selected = 0;
    for (int hero = 0; hero < 4 && !selected; ++hero)
        selected = dm2_v1_runtime_activate_action_hand(hero, 0);
    if (!selected || !dm2_v1_runtime_select_spell_champion(3) ||
        !dm2_v1_boot_runtime_render_frame(profile, first, 320, 320, 200,
                                         NULL, NULL, &render) ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_select_spell_champion(3) ||
        !dm2_v1_boot_runtime_render_frame(profile, second, 320, 320, 200,
                                         NULL, NULL, &render)) return 0;
    return memcmp(first, second, sizeof(first)) == 0;
}

/* The source skill array contains 32-bit experience values. Exercise the
 * public cast owner with XP above INT16_MAX to catch narrowing at the bridge. */
static int test_spell_skill_experience(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext = {0};
    DM2_V1_RuntimeSpellCastReceipt receipt = {0};
    DM2_V1_HeroSkills direct = {0};
    const uint8_t runes[] = {DM2_RUNE_YA, DM2_RUNE_FUL, 0};
    int ok = 0, index, skill, expected;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_SksaveGameLoadOwner *source = launch.profile->sksave_game_load_source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    index = dm2_v1_spell_cast_player_find_by_runes(&table, runes);
    if (!source || !candidate || index < 0) goto done;
    skill = table.records[index].skill;
    if (skill < 4 || skill >= DM2_V1_SKILL_ARRAY_SIZE) goto done;
    memset(source->heroes[3].skill, 0, sizeof(source->heroes[3].skill));
    memset(source->heroes[3].sbonus, 0, sizeof(source->heroes[3].sbonus));
    source->heroes[3].skill[skill / 4][skill % 4] = 100000;
    direct.skill[skill] = 100000;
    expected = dm2_v1_query_player_skill_lv(&direct, skill, 1, 0);
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_set_spell_runes(3, runes, 2) ||
        !dm2_v1_runtime_cast_spell_player(3, 0, &receipt)) goto done;
    ok = receipt.cast.wizard_skill == expected && expected == 8;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* SKProject IS_ITEM_HAND_ACTIVABLE queries the full 32-bit skill.
 * A high XP value must not wrap to zero when selecting an action. */
static int test_hand_skill_high_xp(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    uint16_t item = 0;
    uint8_t *record;
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate) goto done;
    if (!test_map_grow_pool(source, 5, 1)) goto done;
    record = test_map_unused_record(source, 5, &item);
    if (!record) goto done;
    /* Allocate this unused record in the isolated save fixture. */
    memset(record, 0, (size_t)dm2_v1_record_pool_record_size(5));
    record[0] = 0xfe;
    record[1] = 0xff;
    record[2] = 0x28;
    record[3] = 0x3c;
    for (int major = 0; major < 5; ++major)
        for (int minor = 0; minor < 4; ++minor)
            source->heroes[2].skill[major][minor] = 65536;
    memset(source->heroes[2].sbonus, 0, sizeof(source->heroes[2].sbonus));
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        dm2_v1_runtime_set_champion_inventory_object(2, 0, item) != 0) goto done;
    ok = dm2_v1_runtime_is_item_hand_activable(2, 0);
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* SKProject startend.cpp schedules UPDATE_CHAMPIONS_STATS every 64
 * ticks awake and 16 asleep. skhero.cpp:1777-1838 owns the mana branch. */
static int test_mana_recovery_ticks(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate) goto done;
    source->heroes[0].curHP = 100;
    source->heroes[0].curMP = 10;
    source->heroes[0].maxMP = 80;
    source->heroes[0].curStamina = 100;
    source->heroes[0].maxStamina = 100;
    source->heroes[0].food = -1024;
    source->heroes[0].water = -1024;
    source->heroes[0].ability[3][0] = 60;
    source->heroes[0].eability[3] = 0;
    source->heroes[0].ench_power = 0;
    memset(source->heroes[0].skill, 0, sizeof(source->heroes[0].skill));
    memset(source->heroes[0].sbonus, 0, sizeof(source->heroes[0].sbonus));
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source))
        goto done;
    candidate->source_game_tick = 0;
    candidate->source_last_champion_tick = 0;
    candidate->source_next_champion_number = 0;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    dm2_v1_runtime_set_sleeping(0);
    for (int tick = 1; tick <= 192; ++tick) {
        int expected = tick < 64 ? 10 : tick < 192 ? 13 : 16;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_source_hero_state(0, &hero) ||
            hero.cur_mp != expected ||
            (tick == 64 && hero.cur_stamina != 50)) goto done;
    }
    dm2_v1_runtime_set_sleeping(1);
    for (int tick = 193; tick <= 224; ++tick) {
        int expected = tick < 224 ? 16 : 22;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_source_hero_state(0, &hero) ||
            hero.cur_mp != expected) goto done;
    }
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* SKWINSPX skhero.cpp:1839-1947 updates stamina, food and water
 * together. Restore v1e01a0 from the save header before ticking. */
static int test_stamina_recovery_ticks(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate) goto done;
    memset(source->savegame_buffer + 0x1a, 0, 4);
    if (source->state.dungeon.words_big_endian) source->savegame_buffer[0x1d] = 40;
    else source->savegame_buffer[0x1a] = 40;
    source->heroes[0].curHP = 100;
    source->heroes[0].curMP = source->heroes[0].maxMP;
    source->heroes[0].curStamina = 50;
    source->heroes[0].maxStamina = 100;
    source->heroes[0].food = 100;
    source->heroes[0].water = 100;
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source) ||
        candidate->source_last_champion_tick != 40) goto done;
    candidate->source_game_tick = 0;
    candidate->source_next_champion_number = 0;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    dm2_v1_runtime_set_sleeping(0);
    for (int tick = 1; tick <= 192; ++tick) {
        int stamina = tick < 64 ? 50 : tick < 128 ? 58 : tick < 192 ? 74 : 90;
        int food = tick < 64 ? 100 : tick < 128 ? 92 : tick < 192 ? 84 : 76;
        int water = tick < 64 ? 100 : tick < 128 ? 96 : tick < 192 ? 92 : 88;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_source_hero_state(0, &hero) ||
            hero.cur_stamina != stamina || hero.food != food || hero.water != water)
            goto done;
    }
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* skhero.cpp:1919-1927 tests projected stamina after each
 * iteration, so food/water consumption stops at the projected cap. */
static int test_stamina_recovery_cap(const char *archive, const char *path,
                                     int initial, int food, int water)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate) goto done;
    source->heroes[0].curHP = 100;
    source->heroes[0].curMP = source->heroes[0].maxMP;
    source->heroes[0].curStamina = (int16_t)initial;
    source->heroes[0].maxStamina = 100;
    source->heroes[0].food = 100;
    source->heroes[0].water = 100;
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source))
        goto done;
    candidate->source_game_tick = 0;
    candidate->source_last_champion_tick = 0;
    candidate->source_next_champion_number = 0;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    dm2_v1_runtime_set_sleeping(0);
    for (int tick = 0; tick < 64; ++tick) dm2_v1_runtime_tick();
    ok = dm2_v1_runtime_get_source_hero_state(0, &hero) &&
         hero.cur_stamina == 100 && hero.food == food && hero.water == water;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* SKWINDOS/dm2byf.cpp:1140-1179 restores HP using maximum HP
 * and stamina, then recovers ability bytes on the 256/64 tick cadence. */
static int test_health_ability_ticks(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_SksaveGameLoadOwner *source;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!source || !candidate) goto done;
    source->heroes[0].curHP = 130;
    source->heroes[0].maxHP = 400;
    source->heroes[0].curMP = source->heroes[0].maxMP;
    source->heroes[0].curStamina = 100;
    source->heroes[0].maxStamina = 100;
    source->heroes[0].ench_power = 0;
    memset(source->heroes[0].eability, 0, sizeof(source->heroes[0].eability));
    for (int a = 0; a < DM2_NUM_ABILITIES; ++a) {
        source->heroes[0].ability[a][0] = 50;
        source->heroes[0].ability[a][1] = 60;
    }
    source->heroes[0].ability[4][0] = 60;
    source->heroes[0].ability[0][0] = 90;
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    if (!dm2_v1_game_load_runtime_session_candidate_init_from_sksave(candidate, source))
        goto done;
    candidate->source_game_tick = 0;
    candidate->source_last_champion_tick = 0;
    candidate->source_next_champion_number = 0;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    dm2_v1_runtime_set_sleeping(0);
    for (int tick = 1; tick <= 256; ++tick) {
        int hp = tick < 64 ? 130 : tick < 192 ? 134 : 138;
        dm2_v1_runtime_tick();
        if (!dm2_v1_runtime_get_source_hero_state(0, &hero) ||
            hero.cur_hp != hp ||
            hero.ability_current[0] != (tick < 256 ? 90 : 89) ||
            hero.ability_current[1] != (tick < 256 ? 50 : 51) ||
            hero.ability_current[4] != 60) goto done;
    }
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* UI event 142 cannot enter sleep while the source next-champion
 * selection is pending. Exercise the same public setter used by M11. */
static int test_sleep_selection_guard(const char *archive, const char *path,
                                      int next_champion)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    candidate->source_next_champion_number = (int16_t)next_champion;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    dm2_v1_runtime_set_sleeping(0);
    dm2_v1_runtime_set_sleeping(1);
    if (dm2_v1_runtime_is_sleeping() != (next_champion == 0)) goto done;
    dm2_v1_runtime_set_sleeping(0);
    ok = !dm2_v1_runtime_is_sleeping();
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

static int test_remove_rune_panel(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    uint8_t runes[] = {0x60, 0x66};
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    candidate->party.curacthero = 1;
    candidate->party.hero[0].curHP = 100;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    int hero = dm2_v1_runtime_get_active_champion_index();
    if (hero < 0 || !dm2_v1_runtime_set_spell_runes(hero, runes, 2) ||
        !dm2_v1_runtime_remove_spell_rune(hero)) goto done;
    ok = dm2_v1_runtime_active_hand_panel_visible();
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

static int test_add_rune_panel(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    uint8_t runes[] = {0x60, 0x66};
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    candidate->party.curacthero = 1;
    candidate->party.hero[0].curHP = 100;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    int hero = dm2_v1_runtime_get_active_champion_index();
    if (hero < 0 || !dm2_v1_runtime_set_spell_runes(hero, runes, 2) ||
        !dm2_v1_runtime_add_spell_rune(hero, 0)) goto done;
    ok = dm2_v1_runtime_active_hand_panel_visible();
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

static int test_turn_panel(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    candidate->party.curacthero = 1;
    candidate->party.hero[0].curHP = 100;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_turn_active_champion(1)) goto done;
    ok = dm2_v1_runtime_active_hand_panel_visible();
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

/* SKWINSPX gfxstr.cpp:42-60, 98-132, 145-162 uses six glyph rows
 * for DRAW_LOCAL_TEXT, although QUERY_STR_METRICS returns height five. */
static int test_selected_hp_text_pixels(DM2_V1_BootProfile *profile,
                                        const uint8_t *frame)
{
    const uint8_t *font = NULL;
    uint32_t hash = 0;
    DM2_V1_InterfacePalette palette;
    DM2_V1_InterfaceActionTable actions;
    DM2_V1_InterfaceRect rect;
    uint8_t colors[16], mask[7][43] = {{0}};
    const char *text = "100/321";
    int checked = 0;
    if (!profile || !frame ||
        !dm2_v1_boot_interface_font_table(profile, &font, &hash) || !hash ||
        !dm2_v1_boot_interface_palette(profile, &palette) ||
        !dm2_v1_boot_interface_action_table(profile, &actions) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile, 0x226u,
                                                     41, 5, &rect)) return 0;
    memcpy(colors, palette.palette16, sizeof(colors));
    if (!dm2_v1_interface_action_table_remap_palette(
            &actions, colors, 16, 0, -1, -1)) return 0;
    for (int pass = 0; pass < 3; ++pass)
        for (int glyph = 0; glyph < 7; ++glyph)
            for (int row = 0; row < 6; ++row)
                for (int col = 0; col < 5; ++col)
                    if (font[row * 128 + (unsigned char)text[glyph]] &
                        (0x10u >> col))
                        mask[row + (pass < 2)][glyph * 6 + col + (pass == 1)] =
                            pass == 2 ? 2 : 1;
    for (int y = 0; y < 7; ++y)
        for (int x = 0; x < 43; ++x) {
            int fx = rect.x + x, fy = 40 + rect.y + y;
            if (!mask[y][x]) continue;
            if (fx < 0 || fx >= 320 || fy < 0 || fy >= 200 ||
                frame[fy * 320 + fx] != colors[mask[y][x] == 2 ? 13 : 0]) {
                fprintf(stderr, "Selected HP text pixel xy=%d,%d\n", fx, fy);
                return 0;
            }
            ++checked;
        }
    return checked > 0;
}

static int test_status_indicator_pixels(const char *archive, const char *path,
                                        int depleted)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_BootRuntimeRenderReceipt render = {0};
    static uint8_t framebuffer[320 * 200];
    static uint8_t screen[320 * 200];
    static M11_GameViewState view;
    M11_GameLaunchSpec spec = {0};
    int started = 0;
    static const uint16_t rect_ids[2] = {0x221u, 0x222u};
    int ok = 0;
    spec.gameId = "dm2"; spec.sourceId = "dm2";
    spec.title = "DUNGEON MASTER II"; spec.dataDir = archive;
    spec.launcherOptionsBound = 1;
    spec.presentationWidth = 320; spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec) || !view.dm2BootProfile) goto done;
    started = 1;
    launch.profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    if (!dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 1) goto done;
    DM2_V1_Hero *hero = &candidate->party.hero[0];
    hero->curHP = 100;
    hero->maxHP = 321;
    hero->food = depleted ? -1 : 0;
    hero->water = 0;
    hero->poisoned = 0;
    for (int a = 1; a < DM2_NUM_ABILITIES; ++a) {
        hero->ability[a][0] = 100;
        hero->ability[a][1] = 100;
    }
    if (depleted) hero->ability[6][0] = 99;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_select_status_champion(0)) goto done;
    memset(framebuffer, 0, sizeof(framebuffer));
    (void)dm2_v1_boot_runtime_render_frame(
        launch.profile, framebuffer, 320, 320, 200, NULL, NULL, &render);
    DM2_V1_HudPartyState hud;
    if (!render.v1_succeeded ||
        !dm2_v1_runtime_last_hud_party_state(&hud) ||
        hud.status_hero_index != 0 ||
        !test_hud_portrait_pixels(launch.profile, &hud, framebuffer) ||
        !test_hud_name_pixels(launch.profile, &hud, framebuffer))
        goto done;
    /* The sheet, its numbers and the two warnings are drawn by the host view,
     * on the 224x136 page over the dungeon (screen row 40). */
    view.dm2State.startup_menu_active = 0;
    view.dm2State.level_loaded = 1;
    view.inventoryPanelActive = 1;
    M11_GameView_Draw(&view, screen, 320, 200);
    if (!test_selected_hp_text_pixels(launch.profile, screen)) goto done;
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(launch.profile);
    for (int i = 0; i < 2; ++i) {
        DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
        DM2_V1_InterfaceRect rect;
        uint8_t palette[16], *pixels;
        uint32_t hash = 0u;
        int width = 0, height = 0, checked = 0, mismatches = 0;
        if (!dm2_v1_asset_load_image_local_palette(loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, depleted ? 5 : 4,
                palette, &hash) || !hash) goto done;
        pixels = dm2_v1_asset_load_image_field(loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, depleted ? 5 : 4,
            &width, &height, &format);
        if (!pixels) goto done;
        /* Source DM2_guidraw_2405_011f uses 16x16 and inflates by 1. */
        if (!dm2_v1_boot_query_blit_rect_details(launch.profile, rect_ids[i],
                16, 16, &rect, NULL, NULL)) {
            dm2_v1_asset_free_pixels(pixels);
            goto done;
        }
        --rect.x;
        --rect.y;
        rect.w += 2;
        rect.h += 2;
        if (rect.w > width || rect.h > height || rect.x < 0 || rect.y < 0 ||
            rect.x + rect.w > 320 || rect.y + rect.h > 136) {
            dm2_v1_asset_free_pixels(pixels);
            goto done;
        }
        for (int y = 0; y < rect.h; ++y) {
            for (int x = 0; x < rect.w; ++x) {
                uint8_t pixel = pixels[y * width + x];
                if (pixel == 12u) continue;
                ++checked;
                if (pixel >= 16u ||
                    screen[(40 + rect.y + y) * 320 + rect.x + x] != palette[pixel])
                    ++mismatches;
            }
        }
        dm2_v1_asset_free_pixels(pixels);
        if (!checked || mismatches) goto done;
    }
    ok = 1;
done:
    /* The view owns the profile. */
    if (started) M11_GameView_Shutdown(&view);
    return ok;
}

static int test_event_hero_hud_owner(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_BootRuntimeRenderReceipt render = {0};
    DM2_V1_HudPartyState hud;
    static uint8_t framebuffer[320 * 200];
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 2) goto done;
    /* curactevhero is the last drawn hero, distinct from the event owner
     * consumed by DRAW_SQUAD_SPELL_AND_LEADER_ICON. */
    candidate->party.curactevhero = 0;
    candidate->source_event_hero_index = 1;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    (void)dm2_v1_boot_runtime_render_frame(
        launch.profile, framebuffer, 320, 320, 200, NULL, NULL, &render);
    if (!render.v1_succeeded || !dm2_v1_runtime_last_hud_party_state(&hud))
        goto done;
    ok = hud.leader_index == 1 && !hud.champions[0].leader &&
        hud.champions[1].leader;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

static int test_pending_leader_flags(const char *archive, const char *path, int pending)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    int ok = 0, pos;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    candidate->source_next_champion_number = pending ? 1 : 0;
    candidate->source_event_hero_index = 1;
    candidate->party.hero[0].curHP = 100;
    candidate->party.hero[0].heroflag = 0;
    pos = candidate->party.hero[0].partypos;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_select_leader_at_position((pos - dm2_v1_runtime_get_party_dir() + 4) & 3) ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero)) goto done;
    ok = (hero.heroflag & 0x1400u) == (pending ? 0u : 0x1400u);
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

static int test_spell_hand_mode(const char *archive, const char *path)
{
    DM2_V1_BootStartupLaunch launch = {0};
    int ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate) goto done;
    candidate->party.curactmode = 0;
    candidate->party.hero[0].curHP = 100;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_select_spell_champion(0)) goto done;
    ok = dm2_v1_runtime_get_active_champion_index() == 0 &&
         dm2_v1_runtime_get_active_hand() == -1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    const char *save_archive = getenv("FIRESTAFF_DM2_DOS_SAVE_ARCHIVE");
    DM2_V1_BootStartupLaunch launch;
    char path[1024];
    uint16_t box, values[10], ids[10], moneybox = 0;
    uint8_t cls2;
    int16_t order[10], before[10], after[10];
    int passed = 0, stage = 0;

    if (!archive || !*archive) return 77;
    if (!save_archive || !*save_archive) save_archive = archive;
    {
        FILE *media = fopen(archive, "rb");
        if (!media) return 77;
        fclose(media);
        media = fopen(save_archive, "rb");
        if (!media) return 77;
        fclose(media);
    }
    if (snprintf(path, sizeof(path), "%s::data/sksave2.bak", save_archive) >=
        (int)sizeof(path)) return 1;
    memset(&launch, 0, sizeof(launch));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) || !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    stage = 1;
    /* The saved hand is empty.  Take champion 1's slot 8 item on the cursor
     * and move the moneybox from slot 22 to champion 3's second hand. */
    {
        const uint32_t item =
            dm2_v1_runtime_get_champion_inventory_object(1, 8);
        moneybox = (uint16_t)dm2_v1_runtime_get_champion_inventory_object(1, 22);
        if (dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
            (item & 0x3c00u) != 0x1400u || (moneybox & 0x3c00u) != 0x2400u ||
            dm2_v1_runtime_set_champion_inventory_object(1, 8, 0xffffu) != 0 ||
            dm2_v1_runtime_set_champion_inventory_object(1, 22, 0xffffu) != 0 ||
            dm2_v1_runtime_set_champion_inventory_object(3, 1, moneybox) != 0 ||
            dm2_v1_runtime_set_leader_hand_object(item) != 0) goto done;
    }
    {
        DM2_V1_BootRuntimeRenderReceipt render;
        DM2_V1_HudPartyState hud;
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        uint8_t framebuffer[320 * 200] = {0};
        uint32_t held = dm2_v1_runtime_get_leader_hand_object();
        int old_leader, selected = -1;
        DM2_V1_HudPartyState before;
        memset(&render, 0, sizeof(render));
        (void)dm2_v1_boot_runtime_render_frame(
            launch.profile, framebuffer, 320, 320, 200, NULL, NULL, &render);
        if (held == 0u || held == 0xffffu || !render.v1_succeeded ||
            !dm2_v1_runtime_last_hud_party_state(&hud) ||
            !test_hud_stat_pixels(launch.profile, &hud, framebuffer) ||
            !test_hud_portrait_pixels(launch.profile, &hud, framebuffer) ||
            !test_hud_name_pixels(launch.profile, &hud, framebuffer)) goto done;
        before = hud;
        old_leader = hud.leader_index;
        if (old_leader < 0 || old_leader >= dm2_v1_runtime_get_champion_count())
            goto done;
        for (int i = 0; i < dm2_v1_runtime_get_champion_count(); ++i) {
            if (i == old_leader ||
                !dm2_v1_runtime_get_source_hero_state((uint8_t)i, &hero) ||
                hero.cur_hp <= 0) continue;
            if (dm2_v1_runtime_select_leader_at_position(
                    (hero.party_position - dm2_v1_runtime_get_party_dir()) & 3)) {
                selected = i;
                break;
            }
        }
        memset(&render, 0, sizeof(render));
        (void)dm2_v1_boot_runtime_render_frame(
            launch.profile, framebuffer, 320, 320, 200, NULL, NULL, &render);
        if (selected < 0 || !render.v1_succeeded ||
            !dm2_v1_runtime_last_hud_party_state(&hud) ||
            !test_hud_stat_pixels(launch.profile, &hud, framebuffer) ||
            !test_hud_portrait_pixels(launch.profile, &hud, framebuffer) ||
            !test_hud_name_pixels(launch.profile, &hud, framebuffer) ||
            hud.leader_index != selected || !hud.champions[selected].leader ||
            hud.champions[old_leader].leader ||
            hud.champions[selected].stat_bar_color != before.champions[selected].stat_bar_color ||
            hud.champions[old_leader].stat_bar_color != before.champions[old_leader].stat_bar_color ||
            dm2_v1_runtime_get_leader_hand_object() != held)
            goto done;
        puts("PASS: retail DOS leader switch preserves the held object and updates HUD ownership");
    }

    if (!test_spell_hand_overlay(launch.profile)) goto done;

    if (!dm2_v1_runtime_activate_action_hand(3, 1)) goto done;
    stage = 2;
    if (!dm2_v1_runtime_get_active_moneybox(&box, &cls2) || box != moneybox)
        goto done;
    /* The HUD must use the source action selector, including its spell
     * sentinel, while preserving the physical hand for command ownership. */
    if (!dm2_v1_runtime_is_squad_hand_selected(3, 1) ||
        dm2_v1_runtime_is_squad_hand_selected(3, 0) ||
        dm2_v1_runtime_is_squad_hand_selected(2, 1) ||
        !dm2_v1_runtime_select_spell_champion(3) ||
        dm2_v1_runtime_is_squad_hand_selected(3, 0) ||
        dm2_v1_runtime_is_squad_hand_selected(3, 1))
        goto done;
    /* The spell sentinel takes precedence over a previously selected
     * moneybox hand, even when the physical hand still points at it. */
    if (!dm2_v1_runtime_select_spell_champion(3) ||
        dm2_v1_runtime_get_active_moneybox(&box, &cls2) ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_enter_spell_mode(3, 0) ||
        dm2_v1_runtime_get_active_moneybox(&box, &cls2) ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_active_moneybox(&box, &cls2) || box != moneybox)
        goto done;
    stage = 3;
    if (!dm2_v1_runtime_get_active_moneybox_coins(order, before, values, ids))
        goto done;
    stage = 4;
    /* Each count is the sum of the matching stacks in the box.  The cursor
     * holds a non-currency object, so a deposit is rejected without changing
     * either owner. */
    {
        static const int16_t expected[10] = {5, 4, 3, 2, 1, 0, -1, -1, -1, -1};
        const DM2_V1_SksaveGameLoadOwner *source =
            launch.profile->sksave_game_load_source;
        uint32_t held = dm2_v1_runtime_get_leader_hand_object();
        const uint8_t *record = source ? dm2_v1_record_pool_address(
            &source->record_pools, (int16_t)moneybox) : NULL;
        int stored[10] = {0};
        int total = 0;
        uint16_t link;
        if (!record) goto done;
        link = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
        for (int n = 0; link != 0xfffeu; ++n) {
            uint16_t word;
            record = n < 64 ? dm2_v1_record_pool_address(
                &source->record_pools, (int16_t)link) : NULL;
            if (!record || (link & 0x3c00u) != 0x2800u) goto done;
            word = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
            for (int i = 0; i < 10; ++i)
                if (order[i] >= 0 && ids[i] == (0x100u | (word & 0x7fu)))
                    stored[i] += ((word >> 8) & 0x3f) + 1;
            link = (uint16_t)(record[0] | ((uint16_t)record[1] << 8));
        }
        for (int i = 0; i < 10; ++i) {
            if (order[i] != expected[i] || before[i] != stored[i]) goto done;
            total += before[i];
        }
        if (total > 0 && held != 0xffffu && held != 0u) {
            if (!dm2_v1_runtime_click_moneybox_slot(0) ||
                dm2_v1_runtime_get_leader_hand_object() != held ||
                !dm2_v1_runtime_get_active_moneybox_coins(order, after, values, ids))
                goto done;
            for (int i = 0; i < 10; ++i) if (after[i] != before[i]) goto done;
            passed = 1;
            goto done;
        }
    }
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!passed) {
        fprintf(stderr, "FAIL: retail DOS moneybox interaction stage=%d\n", stage);
        if (stage >= 4) {
            for (int i = 0; i < 10; ++i)
                fprintf(stderr, "slot=%d order=%d count=%d\n", i, order[i], before[i]);
        }
        return 1;
    }
    if (!test_hand_skill_high_xp(archive, path)) {
        fprintf(stderr, "FAIL: DM2 hand action with high skill XP\n");
        return 1;
    }
    if (!test_sleep_selection_guard(archive, path, 1) ||
        !test_sleep_selection_guard(archive, path, 0)) {
        fprintf(stderr, "FAIL: DM2 sleep during champion selection\n");
        return 1;
    }
    if (!test_add_rune_panel(archive, path)) {
        fprintf(stderr, "FAIL: DM2 rune addition panel redraw\n");
        return 1;
    }
    if (!test_remove_rune_panel(archive, path)) {
        fprintf(stderr, "FAIL: DM2 rune removal panel redraw\n");
        return 1;
    }
    if (!test_turn_panel(archive, path)) {
        fprintf(stderr, "FAIL: DM2 turn panel redraw\n");
        return 1;
    }
    if (!test_spell_hand_mode(archive, path)) {
        fprintf(stderr, "FAIL: DM2 spell selection leaves physical hand mode active\n");
        return 1;
    }
    {
        /* SKSAVE3 is indoors. SKSAVE2's outdoor presentation does not
         * execute the indoor character-sheet status pass. */
        char status_path[1024];
        if (snprintf(status_path, sizeof(status_path), "%s::data/sksave3.bak",
                     save_archive) >= (int)sizeof(status_path) ||
            !test_status_indicator_pixels(archive, status_path, 0) ||
            !test_status_indicator_pixels(archive, status_path, 1)) {
            fprintf(stderr, "FAIL: DM2 source status indicator pixels\n");
            return 1;
        }
    }
    if (!test_event_hero_hud_owner(archive, path) ||
        !test_pending_leader_flags(archive, path, 1) ||
        !test_pending_leader_flags(archive, path, 0)) {
        fprintf(stderr, "FAIL: DM2 pending leader flags\n");
        return 1;
    }
    if (!test_health_ability_ticks(archive, path)) {
        fprintf(stderr, "FAIL: DM2 scheduled health and ability recovery\n");
        return 1;
    }
    if (!test_stamina_recovery_cap(archive, path, 100, 98, 99) ||
        !test_stamina_recovery_cap(archive, path, 98, 98, 99) ||
        !test_stamina_recovery_cap(archive, path, 95, 94, 97)) {
        fprintf(stderr, "FAIL: DM2 stamina recovery cap\n");
        return 1;
    }
    if (!test_stamina_recovery_ticks(archive, path)) {
        fprintf(stderr, "FAIL: DM2 scheduled stamina recovery\n");
        return 1;
    }
    if (!test_mana_recovery_ticks(archive, path)) {
        fprintf(stderr, "FAIL: DM2 scheduled mana recovery\n");
        return 1;
    }
    if (!test_coin_round_trip(archive, path, 2) ||
        !test_coin_round_trip(archive, path, 1)) {
        fprintf(stderr, "FAIL: synthetic DOS moneybox coin round trip\n");
        return 1;
    }
    if (!test_magic_map_panel(archive, path, 0) || !test_magic_map_panel(archive, path, 1) ||
        !test_magic_map_panel(archive, path, 2) || !test_magic_map_panel(archive, path, 3) ||
        !test_magic_map_panel(archive, path, 4) || !test_magic_map_panel(archive, path, 5) ||
        !test_magic_map_panel(archive, path, 6) ||
        !test_magic_map_overlay(archive, path, 0) ||
        !test_magic_map_overlay(archive, path, 1) ||
        !test_magic_map_overlay(archive, path, 2) ||
        !test_magic_map_overlay(archive, path, 3) ||
        !test_magic_map_overlay(archive, path, 4) ||
        !test_magic_map_overlay(archive, path, 5)) {
        fprintf(stderr, "FAIL: retail DOS magic map panel fixture\n");
        return 1;
    }
    if (!test_spell_skill_experience(archive, path)) {
        fprintf(stderr, "FAIL: retail spell skill experience bridge\n");
        return 1;
    }
    puts("PASS: retail DOS moneybox ordering, coin round trip and magic map panel");
    return 0;
}
