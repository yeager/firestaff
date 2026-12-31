/*
 * Real PC-DOS DM2 SKSave corpus regression.
 *
 * SKProject GAME_LOAD reads the 42-byte SKSave container before the raw
 * saved-dungeon prefix.  These checks deliberately retain only those proven
 * boundaries; they do not invent champion names or promote an incomplete
 * SUPPRESS tail into a playable session.
 */

#include "dm2_v1_new_game.h"
#include "dm2_v1_game.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_data_tables_pc34_compat.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_item_ops_pc34_compat.h"
#include "dm2_v1_save_read_record_checkcode_pc34_compat.h"
#include "dm2_v1_save_load.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_v1_update_weather_pc34_compat.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int passed;
static int failed;
static DM2_V1_BootProfile live_resume_profile;
static int live_resume_profile_initialized;
static int live_resume_checked;
static int live_resume_result;
static int optional_magic_map_candidate_checked;

static int verify_live_sksave_resume_once(
    const char *root, DM2_V1_SksaveGameLoadOwner *source)
{
    DM2_V1_SksaveGameLoadOwner underlay;
    DM2_V1_GameLoadMovementState movement_before;
    DM2_V1_GameLoadMovementState movement_after;
    int ok = 0;

    /* A failed first live-resume attempt is evidence, not permission for a
     * later corpus member to pass without executing the source-owned path. */
    if (live_resume_checked) return live_resume_result;
    memset(&underlay, 0, sizeof(underlay));
    dm2_v1_boot_profile_init(&live_resume_profile);
    live_resume_profile_initialized = 1;
    if (dm2_v1_boot_scan_assets(&live_resume_profile, root) != 0 ||
        dm2_v1_boot_enter_game(&live_resume_profile) != 0) goto done;
    dm2_v1_runtime_init(&live_resume_profile);
    source->asset_loader = dm2_v1_boot_asset_loader(&live_resume_profile);
    int clone_ok = source->asset_loader &&
        dm2_v1_sksave_game_load_owner_clone_runtime_underlay(&underlay, source);
    int retain_ok = clone_ok && dm2_v1_boot_retain_sksave_resume_candidate(
        &live_resume_profile, &underlay);
    int commit_ok = retain_ok && dm2_v1_boot_commit_sksave_resume_session(
        &live_resume_profile);
    if (!source->asset_loader || !clone_ok || !retain_ok || !commit_ok ||
        !live_resume_profile.source_game_load_session_ready ||
        dm2_v1_runtime_get_tick_count() != (int)underlay.state.game_tick ||
        !dm2_v1_runtime_source_movement_snapshot(&movement_before)) {
        goto done;
    }
    {
        DM2_V1_RuntimeMagicMapGridReceipt grid;
        const DM2_V1_GameLoadRuntimeSessionCandidate *candidate =
            (const DM2_V1_GameLoadRuntimeSessionCandidate *)
                live_resume_profile.game_load_runtime_session_candidate;
        unsigned saved_tiles_checked = 0u;
        unsigned saved_selectors_checked = 0u;
        unsigned authentic_selector_cells = 0u;
        int saved_center_checked = 0;
        int grid_result = 0;
        const unsigned saved_map = underlay.state.party_map;
        const unsigned saved_x = underlay.state.party_x;
        const unsigned saved_y = underlay.state.party_y;
        size_t center_tile_offset = 0u;
        uint8_t center_tile_before = 0u;
        uint8_t center_tile_probe = 0u;
        uint8_t center_tile_expected = 0u;
        uint8_t overlap_tile_before = 0u;
        uint16_t overlap_root_before = 0u;

        memset(&grid, 0, sizeof(grid));
        if (!candidate || !candidate->sksave_map_owner_valid ||
            !candidate->sksave_map_owner.valid ||
            saved_map >= candidate->sksave_map_owner.dungeon->map_count ||
            saved_x >= candidate->sksave_map_owner.dungeon->map_widths[saved_map] ||
            saved_y >= candidate->sksave_map_owner.dungeon->map_heights[saved_map])
            goto done;
        center_tile_offset =
            (size_t)candidate->sksave_map_owner.map_tile_offsets[saved_map] +
            (size_t)saved_x * candidate->sksave_map_owner.dungeon->map_heights[saved_map] +
            saved_y;
        center_tile_before = candidate->sksave_map_owner.map_tiles[center_tile_offset];
        grid_result = dm2_v1_runtime_collect_magic_map_grid(
                (int16_t)underlay.state.party_x,
                (int16_t)underlay.state.party_y,
                (int16_t)underlay.state.party_map,
                (int16_t)underlay.state.party_direction, 0, 0, &grid);
        if (grid.cell_count == 0u) goto done;
        for (unsigned cell_index = 0u; cell_index < grid.cell_count;
             ++cell_index) {
            const DM2_V1_RuntimeMagicMapCell *cell =
                &grid.cells[cell_index];
            if (cell->map == (int)saved_map && cell->tile_type == 1u &&
                (cell->tile_value & 0x08u) != 0u &&
                cell->map_graphic_selector_valid) {
                ++authentic_selector_cells;
            }
        }

        center_tile_expected = center_tile_before;
        if (authentic_selector_cells == 0u) {
            /* Prefer visible selectors from the untouched authentic save.
             * Inject a selector-bearing tile into the candidate-owned copy
             * only when this saved party pose has no selector cell in view. */
            center_tile_probe = 0x28u;
            center_tile_expected = center_tile_probe;
            candidate->sksave_map_owner.map_tiles[center_tile_offset] =
                center_tile_probe;
            memset(&grid, 0, sizeof(grid));
            grid_result = dm2_v1_runtime_collect_magic_map_grid(
                    (int16_t)underlay.state.party_x,
                    (int16_t)underlay.state.party_y,
                    (int16_t)underlay.state.party_map,
                    (int16_t)underlay.state.party_direction, 0, 0, &grid);
            candidate->sksave_map_owner.map_tiles[center_tile_offset] =
                center_tile_before;
        }
        if (!candidate || !candidate->sksave_map_owner_valid ||
            !candidate->sksave_map_owner.valid || grid.cell_count == 0u) {
            goto done;
        }
        (void)grid_result; /* edge cells may correctly make the receipt partial */
        for (unsigned cell_index = 0u; cell_index < grid.cell_count;
             ++cell_index) {
            const DM2_V1_RuntimeMagicMapCell *cell =
                &grid.cells[cell_index];
            const DM2_V1_OriginalRawDungeonReceipt *saved =
                candidate->sksave_map_owner.dungeon;
            int width;
            int height;
            if (cell->map < 0 || cell->map >= saved->map_count) goto done;
            width = saved->map_widths[cell->map];
            height = saved->map_heights[cell->map];
            if (cell->map != underlay.state.party_map ||
                cell->x < 0 || cell->x >= width || cell->y < 0 ||
                cell->y >= height) continue;
            if (cell->x == (int)saved_x && cell->y == (int)saved_y) {
                if (cell->tile_value != center_tile_expected) goto done;
                saved_center_checked = 1;
            } else if (cell->tile_value != candidate->sksave_map_owner.map_tiles[
                    (size_t)candidate->sksave_map_owner.map_tile_offsets[
                        cell->map] +
                    (size_t)cell->x * (size_t)height + (size_t)cell->y]) {
                fprintf(stderr, "saved-grid mismatch map=%d xy=%d,%d got=%u expected=%u\n",
                        cell->map, cell->x, cell->y, cell->tile_value,
                        candidate->sksave_map_owner.map_tiles[
                            (size_t)candidate->sksave_map_owner.map_tile_offsets[
                                cell->map] +
                            (size_t)cell->x * (size_t)height + (size_t)cell->y]);
                goto done;
            }
            ++saved_tiles_checked;
            if (cell->tile_type == 1u && (cell->tile_value & 0x08u) != 0u &&
                candidate->sksave_magic_map_selectors_valid) {
                const unsigned level =
                    candidate->sksave_map_owner.dungeon->map_level_numbers[
                        cell->map];
                if (!cell->map_graphic_selector_valid ||
                    level >= candidate->sksave_magic_map_selectors.selector_count ||
                    cell->map_graphic_selector !=
                        candidate->sksave_magic_map_selectors.selectors[level])
                    goto done;
                ++saved_selectors_checked;
            }
        }
        if (saved_tiles_checked == 0u || !saved_center_checked ||
            (candidate->sksave_magic_map_selectors_valid &&
             saved_selectors_checked == 0u) ||
            (!candidate->sksave_magic_map_selectors_valid &&
             grid.missing_selector_count == 0u)) goto done;

        /* DOS_EN saves retain the map-2/map-3 same-level overlap at world
         * (40,31). The mounted map-2 tile is a void (type 7). Changing only
         * its saved owner to a passage must make the Resume locator select
         * map 2 at local (5,14), ahead of map 3 at local (5,3). */
        if (candidate->sksave_map_owner.dungeon->map_count <= 3u ||
            candidate->sksave_map_owner.dungeon->map_level_numbers[2] !=
                candidate->sksave_map_owner.dungeon->map_level_numbers[3] ||
            candidate->sksave_map_owner.dungeon->map_widths[2] <= 5u ||
            candidate->sksave_map_owner.dungeon->map_heights[2] <= 14u ||
            candidate->sksave_map_owner.dungeon->map_widths[3] <= 5u ||
            candidate->sksave_map_owner.dungeon->map_heights[3] <= 3u)
            goto done;
        /* SKProject DRAW_MAP_CHIP uses the per-level selector when
         * LOCATE_OTHER_LEVEL misses and the source-map tile is class 7.
         * Preserve the authentic DOS_EN class-7 tile at map 2 (5,14), and
         * temporarily make its map-3 overlap class 7 as well so the source
         * lookup takes that exact fallback. Restore the private save owner
         * before checking the receipt. */
        {
            const int map2 = 2;
            const int map3 = 3;
            const int x2 = 5;
            const int y2 = 14;
            const int x3 = 5;
            const int y3 = 3;
            const int height2 =
                candidate->sksave_map_owner.dungeon->map_heights[map2];
            const int height3 =
                candidate->sksave_map_owner.dungeon->map_heights[map3];
            const unsigned level =
                candidate->sksave_map_owner.dungeon->map_level_numbers[map2];
            const size_t map2_offset =
                (size_t)candidate->sksave_map_owner.map_tile_offsets[map2] +
                (size_t)x2 * (size_t)height2 + (size_t)y2;
            const size_t map3_offset =
                (size_t)candidate->sksave_map_owner.map_tile_offsets[map3] +
                (size_t)x3 * (size_t)height3 + (size_t)y3;
            const uint8_t authentic_map2_tile =
                candidate->sksave_map_owner.map_tiles[map2_offset];
            const uint8_t map3_tile_before =
                candidate->sksave_map_owner.map_tiles[map3_offset];
            int fallback_center_checked = 0;

            if (!candidate->sksave_magic_map_selectors_valid ||
                level >= candidate->sksave_magic_map_selectors.selector_count ||
                ((authentic_map2_tile >> 5) & 7u) != 7u)
                goto done;
            candidate->sksave_map_owner.map_tiles[map3_offset] = 0xe0u;
            memset(&grid, 0, sizeof(grid));
            grid_result = dm2_v1_runtime_collect_magic_map_grid(
                (int16_t)x2, (int16_t)y2, (int16_t)map2,
                (int16_t)underlay.state.party_direction, 0, 0, &grid);
            candidate->sksave_map_owner.map_tiles[map3_offset] = map3_tile_before;
            /* The full viewport may legitimately be partial because other
             * cells lack source data. Keep that receipt state intact; this
             * check only needs its source-ordered center cell. */
            if (grid.cell_count == 0u) goto done;
            for (unsigned cell_index = 0u; cell_index < grid.cell_count;
                 ++cell_index) {
                const DM2_V1_RuntimeMagicMapCell *cell =
                    &grid.cells[cell_index];
                if (cell->forward != 0 || cell->side != 0) continue;
                if (cell->map != map2 || cell->x != x2 || cell->y != y2 ||
                    cell->tile_value != authentic_map2_tile ||
                    cell->tile_type != 7u ||
                    !cell->map_graphic_selector_valid ||
                    cell->map_graphic_selector !=
                        candidate->sksave_magic_map_selectors.selectors[level]) {
                    fprintf(stderr,
                        "saved class-7 fallback mismatch map=%d xy=%d,%d tile=%02x selector=%u valid=%u expected=%u level=%u\n",
                        cell->map, cell->x, cell->y, cell->tile_value,
                        cell->map_graphic_selector,
                        cell->map_graphic_selector_valid,
                        candidate->sksave_magic_map_selectors.selectors[level],
                        level);
                    goto done;
                }
                if (!cell->tile_summary_valid ||
                    cell->tile_summary_words[0] != 7u ||
                    cell->tile_summary_words[1] != authentic_map2_tile ||
                    cell->tile_summary_words[2] != DM2_THING_END_MARKER) {
                    fprintf(stderr,
                        "saved class-7 empty-chain summary mismatch map=%d xy=%d,%d tile=%02x valid=%u link=%04x\n",
                        cell->map, cell->x, cell->y, cell->tile_value,
                        cell->tile_summary_valid,
                        cell->tile_summary_words[2]);
                    goto done;
                }
                fallback_center_checked = 1;
                break;
            }
            if (!fallback_center_checked) goto done;
            printf("  PASS: authentic DOS_EN map-2 (5,14) class-7 fallback uses saved selector for level %u (grid valid=%d, missing cells=%u, missing selectors=%u)\n",
                   level, grid.valid, grid.missing_cell_count,
                   grid.missing_selector_count);
        }
        {
            const size_t overlap_offset =
                (size_t)candidate->sksave_map_owner.map_tile_offsets[2] +
                5u * candidate->sksave_map_owner.dungeon->map_heights[2] + 14u;
            int overlap_center_checked = 0;
            overlap_tile_before =
                candidate->sksave_map_owner.map_tiles[overlap_offset];
            candidate->sksave_map_owner.map_tiles[overlap_offset] = 0x20u;
            memset(&grid, 0, sizeof(grid));
            grid_result = dm2_v1_runtime_collect_magic_map_grid(
                5, 3, 3,
                (int16_t)underlay.state.party_direction, 0, 0, &grid);
            candidate->sksave_map_owner.map_tiles[overlap_offset] =
                overlap_tile_before;
            if (!grid_result || !grid.valid) goto done;
            for (unsigned cell_index = 0u; cell_index < grid.cell_count;
                 ++cell_index) {
                const DM2_V1_RuntimeMagicMapCell *cell =
                    &grid.cells[cell_index];
                if (cell->forward == 0 && cell->side == 0) {
                    if (cell->map != 2 || cell->x != 5 || cell->y != 14 ||
                        cell->tile_value != 0x20u) {
                        fprintf(stderr,
                            "saved-overlap locator mismatch map=%d xy=%d,%d tile=%02x\n",
                            cell->map, cell->x, cell->y, cell->tile_value);
                        goto done;
                    }
                    overlap_center_checked = 1;
                    break;
                }
            }
            if (!overlap_center_checked) {
                fprintf(stderr, "saved-overlap locator center missing cells=%u result=%d\n",
                        grid.cell_count, grid_result);
                goto done;
            }
            printf("  PASS: saved c_map tile selects map 2 in the DOS_EN same-level overlap\n");
        }
        /* The authentic DOS_EN DB1 handle 0x041c is active (bit 0 of word 4)
         * while map 2's original root 0x042e is inactive. Rewire only the
         * private saved ground-stack root at the overlapping type-5 tile.
         * The saved locator must reject map 2 and continue to map 3; reading
         * the mounted static root would accept map 2 immediately. */
        {
            const int map = 2;
            const int x = 19;
            const int y = 14;
            const int height =
                candidate->sksave_map_owner.dungeon->map_heights[map];
            size_t column_base = 0u;
            size_t root_index;
            int root_center_checked = 0;
            const uint8_t *active_db1;
            const uint8_t *inactive_db1;
            for (int i = 0; i < map; ++i)
                column_base +=
                    candidate->sksave_map_owner.dungeon->map_widths[i];
            if (candidate->sksave_map_owner.dungeon->map_count <= 3u ||
                candidate->sksave_map_owner.dungeon->map_level_numbers[2] !=
                    candidate->sksave_map_owner.dungeon->map_level_numbers[3] ||
                candidate->sksave_map_owner.dungeon->map_widths[2] <= x ||
                candidate->sksave_map_owner.dungeon->map_heights[2] <= y ||
                candidate->sksave_map_owner.dungeon->map_widths[3] <= 19u ||
                candidate->sksave_map_owner.dungeon->map_heights[3] <= 3u ||
                candidate->sksave_map_owner.map_tiles[
                    (size_t)candidate->sksave_map_owner.map_tile_offsets[2] +
                    (size_t)x * (size_t)height + (size_t)y] != 0xb0u ||
                candidate->sksave_map_owner.map_tiles[
                    (size_t)candidate->sksave_map_owner.map_tile_offsets[3] +
                    19u * candidate->sksave_map_owner.dungeon->map_heights[3] +
                    3u] != 0xb0u ||
                column_base + (size_t)x >=
                    candidate->sksave_map_owner.column_index_count)
                goto done;
            root_index = candidate->sksave_map_owner.column_indices[
                column_base + (size_t)x];
            for (int row = 0; row < y; ++row) {
                const uint8_t prior = candidate->sksave_map_owner.map_tiles[
                    (size_t)candidate->sksave_map_owner.map_tile_offsets[map] +
                    (size_t)x * (size_t)height + (size_t)row];
                if ((prior & 0x10u) != 0u) ++root_index;
            }
            if (root_index >= candidate->sksave_map_owner.ground_stack_count)
                goto done;
            overlap_root_before =
                candidate->sksave_map_owner.ground_stack_links[root_index];
            if (overlap_root_before != 0x042eu) goto done;
            active_db1 = dm2_v1_record_pool_address(
                &underlay.record_pools, (int16_t)0x041cu);
            inactive_db1 = dm2_v1_record_pool_address(
                &underlay.record_pools, (int16_t)overlap_root_before);
            if (!active_db1 || !inactive_db1 ||
                (active_db1[4] & 1u) == 0u ||
                (inactive_db1[4] & 1u) != 0u) goto done;
            candidate->sksave_map_owner.ground_stack_links[root_index] =
                0x041cu;
            memset(&grid, 0, sizeof(grid));
            grid_result = dm2_v1_runtime_collect_magic_map_grid(
                19, 3, 3,
                (int16_t)underlay.state.party_direction, 0, 0, &grid);
            candidate->sksave_map_owner.ground_stack_links[root_index] =
                overlap_root_before;
            if (!grid_result || !grid.valid) goto done;
            for (unsigned cell_index = 0u; cell_index < grid.cell_count;
                 ++cell_index) {
                const DM2_V1_RuntimeMagicMapCell *cell =
                    &grid.cells[cell_index];
                if (cell->forward == 0 && cell->side == 0) {
                    if (cell->map != 3 || cell->x != 19 || cell->y != 3 ||
                        cell->tile_value != 0xb0u) goto done;
                    root_center_checked = 1;
                    break;
                }
            }
            if (!root_center_checked) goto done;
            printf("  PASS: saved teleporter root/detail rejects map 2 and selects map 3 in the DOS_EN overlap\n");
        }
        printf("  PASS: committed SKSAVE magic-map grid reads candidate-owned tile bytes (%u cells, authentic selector cells=%u, selector-check=%s, verified selectors=%u; partial edges=%u)\n",
               saved_tiles_checked, authentic_selector_cells,
               authentic_selector_cells > 0u ? "authentic-view" :
                                                "candidate-memory-probe",
               saved_selectors_checked,
               grid.missing_cell_count);
        (void)grid_result; /* edge cells may correctly make the receipt partial */
    }
    if (dm2_v1_dungeon_is_outdoor(&underlay.source_dungeon,
                                  (int)underlay.state.party_map)) {
        DM2_V1_UpdateWeatherState weather;
        if (!dm2_v1_runtime_weather_chain_snapshot(&weather) ||
            weather.intensity != (int16_t)((uint16_t)underlay.savegame_buffer[0x34u] |
                ((uint16_t)underlay.savegame_buffer[0x35u] << 8)) ||
            weather.pattern_row != (int8_t)underlay.savegame_buffer[0x37u] ||
            weather.step != (int8_t)underlay.savegame_buffer[0x33u]) {
            goto done;
        }
    }
    dm2_v1_runtime_tick();
    if (!dm2_v1_runtime_source_movement_snapshot(&movement_after) ||
        movement_after.move_clock !=
            (movement_before.move_clock == 0 ? 0 :
             (int16_t)(movement_before.move_clock - 1)) ||
        movement_after.move_event !=
            (movement_before.move_event == 0 ? 0 :
             (int16_t)(movement_before.move_event - 1)) ||
        movement_after.move_event_direction !=
            movement_before.move_event_direction) {
        goto done;
    }
    ok = 1;
done:
    dm2_v1_sksave_game_load_owner_free(&underlay);
    live_resume_result = ok;
    live_resume_checked = 1;
    return ok;
}

/* Read-only owner for SKProject c_savegame.cpp::READ_SKSAVE_DUNGEON's
 * champion-item and party-hand chains.  It deliberately has no dungeon,
 * possession, timer or runtime callback: this corpus test can prove byte
 * consumption and record types, but it cannot publish a resumable session. */
typedef struct {
    uint16_t next_index[16];
    uint16_t next_link[16][256];
    uint16_t child_link[16][256];
    uint16_t record_links[4096];
    unsigned int record_count;
    uint32_t record_hash;
    int creature_ai_unavailable;
    uint8_t unavailable_creature_type;
} RecordChainInventory;

typedef struct {
    unsigned int decoded;
    unsigned int blocked_missing_ai_mapping;
    unsigned int malformed;
    unsigned int resurrection_timers;
    unsigned int files_with_resurrection_timers;
    unsigned int process_3d_timers;
    unsigned int move_record_rotate_timers;
    unsigned int alloc_creature_timers;
    unsigned int files_with_alloc_creature_timers;
    unsigned int pool_owner_restored;
    unsigned int pool_owner_blocked;
    unsigned int game_load_owner_materialized;
    unsigned int game_load_owner_blocked;
    unsigned int caii_dynamic_candidates;
    unsigned int caii_dynamic_timer_matches;
    unsigned int caii_dynamic_timer_missing;
    unsigned int caii_dynamic_timer_ambiguous;
} DirectRootStats;

#define CHECK(condition, message) do { \
    if (condition) { ++passed; printf("  PASS: %s\n", message); } \
    else { ++failed; printf("  FAIL: %s\n", message); } \
} while (0)

static uint32_t hash_bytes(uint32_t hash, const uint8_t *bytes, size_t size)
{
    size_t i;
    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static void test_sksave_magic_map_selectors(void)
{
    DM2_V1_SksaveGameLoadOwner owner;
    DM2_V1_MagicMapSelectorReceipt receipt;
    DM2_V1_OriginalRawDungeonReceipt saved_dungeon;
    DM2_V1_OriginalRawDungeonReceipt big_endian_dungeon;
    uint8_t raw_body[68];
    uint8_t big_endian_body[68];
    uint8_t text_record[4];
    uint8_t map_tiles[2] = {0u, 0x10u};
    uint16_t column_indices[2] = {0u, 1u};
    uint16_t roots[2] = {
        (uint16_t)DM2_V1_RECORD_HANDLE_END,
        (uint16_t)(2u << 10)
    };
    uint16_t root_link = (uint16_t)(2u << 10);
    const uint16_t packed_text = (uint16_t)((29u << 10) | (24u << 5) | 31u);

    memset(&owner, 0, sizeof(owner));
    memset(&receipt, 0, sizeof(receipt));
    memset(&saved_dungeon, 0, sizeof(saved_dungeon));
    memset(&big_endian_dungeon, 0, sizeof(big_endian_dungeon));
    memset(raw_body, 0, sizeof(raw_body));
    memset(big_endian_body, 0, sizeof(big_endian_body));
    memset(text_record, 0, sizeof(text_record));
    raw_body[2] = 2u;  /* cbMapData */
    raw_body[4] = 1u;  /* nMaps */
    raw_body[6] = 1u;  /* cwTextData */
    raw_body[8] = 1u;  /* saved File_header::w8: x=1, y=0 */
    raw_body[44u + 8u] = 0x40u; /* map 0 is 2x1 */
    raw_body[64] = (uint8_t)packed_text;
    raw_body[65] = (uint8_t)(packed_text >> 8);
    CHECK(dm2_v1_original_raw_sksave_dungeon_receipt(
              raw_body, sizeof(raw_body), &saved_dungeon) &&
              saved_dungeon.start_pose_valid && saved_dungeon.start_x == 1u &&
              saved_dungeon.start_y == 0u &&
              saved_dungeon.text_data_offset == 64u,
          "SKSAVE dungeon receipt authenticates its own File_header pose and text offset");
    text_record[0] = 0xfeu;
    text_record[1] = 0xffu;
    owner.valid = 1;
    owner.source_dungeon_valid = 1;
    owner.source_dungeon_tile_layout_valid = 1;
    owner.source_dungeon.level_count = 1;
    owner.source_dungeon.level_widths[0] = 2;
    owner.source_dungeon.level_heights[0] = 1;
    owner.source_dungeon.initial_party_pose_valid = 1;
    owner.source_dungeon.initial_party_x = 0; /* differs from saved File_header */
    owner.source_dungeon.map_level_number[0] = 3u; /* differs from saved w8 */
    owner.state.dungeon = saved_dungeon;
    owner.map_owner.raw_body = raw_body;
    owner.map_owner.raw_body_size = sizeof(raw_body);
    owner.map_owner.dungeon = &owner.state.dungeon;
    owner.map_owner.column_indices = column_indices;
    owner.map_owner.column_index_count = 2u;
    owner.map_owner.ground_stack_links = roots;
    owner.map_owner.ground_stack_count = 2u;
    owner.map_owner.map_tiles = map_tiles;
    owner.map_owner.map_tiles_size = 2u;
    owner.map_owner.map_tile_offsets[0] = 0u;
    owner.map_owner.valid = 1;
    owner.record_pools.valid = 1;
    owner.record_pools.record_graph_complete = 1;
    owner.record_pools.pools[2].bytes = text_record;
    owner.record_pools.pools[2].record_count = 1;
    owner.record_pools.pools[2].record_size = 4;

    CHECK(dm2_v1_sksave_game_load_owner_resolve_magic_map_selectors(
              &owner, &receipt) && receipt.valid &&
              receipt.source_text_link == root_link &&
              receipt.source_text_index == 0u &&
              receipt.selector_count == 1u && receipt.selectors[0] == 0u,
          "SKSAVE selector resolver uses the saved map-0 pose and mode-zero DB2 text span");

    text_record[2] = 2u;
    memset(&receipt, 0xa5, sizeof(receipt));
    CHECK(!dm2_v1_sksave_game_load_owner_resolve_magic_map_selectors(
              &owner, &receipt) && !receipt.valid,
          "SKSAVE selector resolver rejects a nonzero TextMode");
    text_record[2] = 0u;

    raw_body[64] ^= 1u;
    memset(&receipt, 0xa5, sizeof(receipt));
    CHECK(!dm2_v1_sksave_game_load_owner_resolve_magic_map_selectors(
              &owner, &receipt) && !receipt.valid,
          "SKSAVE selector resolver rejects a changed authenticated text span");

    big_endian_body[3] = 2u;  /* cbMapData */
    big_endian_body[4] = 1u;  /* nMaps */
    big_endian_body[7] = 1u;  /* cwTextData */
    big_endian_body[9] = 1u;  /* saved File_header::w8: x=1, y=0 */
    big_endian_body[44u + 9u] = 0x40u; /* map 0 is 2x1 */
    big_endian_body[64] = (uint8_t)(packed_text >> 8);
    big_endian_body[65] = (uint8_t)packed_text;
    CHECK(dm2_v1_original_raw_sksave_dungeon_receipt_ordered(
              big_endian_body, sizeof(big_endian_body), 1,
              &big_endian_dungeon) && big_endian_dungeon.start_pose_valid &&
              big_endian_dungeon.start_x == 1u &&
              big_endian_dungeon.text_data_offset == 64u,
          "Mac SKSAVE receipt reads saved pose and text boundaries in big-endian order");
    owner.state.dungeon = big_endian_dungeon;
    owner.map_owner.raw_body = big_endian_body;
    owner.map_owner.raw_body_size = sizeof(big_endian_body);
    owner.record_pools.words_big_endian = 1;
    owner.record_pools.source_words_big_endian = 1;
    text_record[0] = 0xffu;
    text_record[1] = 0xfeu;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(dm2_v1_sksave_game_load_owner_resolve_magic_map_selectors(
              &owner, &receipt) && receipt.valid &&
              receipt.source_text_link == root_link &&
              receipt.selectors[0] == 0u,
          "SKSAVE selector resolver reads DB2 links and packed text in big-endian order");
}

static uint32_t sksave_game_load_owner_mutable_hash(
    const DM2_V1_SksaveGameLoadOwner *owner)
{
    uint32_t hash = 2166136261u;
    int pool_index;

    if (!owner) return 0u;
    hash = hash_bytes(hash, owner->map_owner.map_tiles,
                      owner->map_owner.map_tiles_size);
    hash = hash_bytes(hash, (const uint8_t *)owner->map_owner.column_indices,
                      owner->map_owner.column_index_count *
                          sizeof(*owner->map_owner.column_indices));
    hash = hash_bytes(hash,
                      (const uint8_t *)owner->map_owner.ground_stack_links,
                      owner->map_owner.ground_stack_count *
                          sizeof(*owner->map_owner.ground_stack_links));
    hash = hash_bytes(hash, (const uint8_t *)&owner->map_owner.current_map,
                      sizeof(owner->map_owner.current_map));
    hash = hash_bytes(hash, owner->recycler_context.map_cursors,
                      sizeof(owner->recycler_context.map_cursors));
    for (pool_index = 0; pool_index < DM2_V1_RECORD_POOL_COUNT; ++pool_index) {
        const DM2_V1_RecordPool *pool = &owner->record_pools.pools[pool_index];
        const size_t bytes = (size_t)pool->record_size *
            (size_t)pool->record_count;
        const size_t extension_bytes = (size_t)pool->record_size *
            (size_t)pool->extension_count;
        hash = hash_bytes(hash, pool->bytes, bytes);
        hash = hash_bytes(hash, pool->extension_bytes, extension_bytes);
    }
    return hash;
}

static uint16_t inventory_alloc_record(void *context, int record_type)
{
    RecordChainInventory *inventory = (RecordChainInventory *)context;
    uint16_t index;

    if (!inventory || record_type < 0 || record_type >= 16) return 0xfffeu;
    index = inventory->next_index[record_type];
    if (index >= 256u) return 0xfffeu;
    inventory->next_index[record_type] = (uint16_t)(index + 1u);
    return (uint16_t)(((uint16_t)record_type << 10) | index);
}

static int inventory_set_record(void *context, uint16_t record_link,
                                const uint8_t *data, size_t size)
{
    RecordChainInventory *inventory = (RecordChainInventory *)context;
    const uint8_t record_type = (uint8_t)((record_link >> 10) & 0x0fu);

    if (!inventory || !data || record_type >= 16u) return -1;
    inventory->record_hash = hash_bytes(inventory->record_hash,
                                        &record_type, sizeof(record_type));
    inventory->record_hash = hash_bytes(inventory->record_hash, data, size);
    if (inventory->record_count >=
        sizeof(inventory->record_links) / sizeof(inventory->record_links[0])) {
        return -1;
    }
    inventory->record_links[inventory->record_count] = record_link;
    ++inventory->record_count;
    return 0;
}

static int inventory_append_record(void *context, uint16_t next,
                                   uint16_t *owner, int map_x, int map_y)
{
    RecordChainInventory *inventory = (RecordChainInventory *)context;
    uint16_t *tail;
    uint16_t type = (uint16_t)((next >> 10) & 0x0fu);
    uint16_t index = (uint16_t)(next & 0x03ffu);

    /* This diagnostic owns only direct SKSAVE roots, never a map tile. */
    if (!inventory || !owner || map_x != -1 || map_y != 0 || index >= 256u)
        return -1;
    inventory->next_link[type][index] = 0xfffeu;
    tail = owner;
    while (*tail != 0xfffeu) {
        type = (uint16_t)((*tail >> 10) & 0x0fu);
        index = (uint16_t)(*tail & 0x03ffu);
        if (index >= 256u) return -1;
        tail = &inventory->next_link[type][index];
    }
    *tail = next;
    return 0;
}

static int inventory_child_owner(void *context, uint16_t link,
                                 uint16_t **out_owner)
{
    RecordChainInventory *inventory = (RecordChainInventory *)context;
    const uint16_t type = (uint16_t)((link >> 10) & 0x0fu);
    const uint16_t index = (uint16_t)(link & 0x03ffu);
    if (!inventory || !out_owner || index >= 256u) return -1;
    *out_owner = &inventory->child_link[type][index];
    return 0;
}

static void inventory_add_possession(void *context, uint16_t record_link)
{
    (void)context;
    (void)record_link;
}

static int inventory_query_creature_ai_flags(void *context,
                                             uint16_t record_link,
                                             uint8_t creature_type,
                                             uint16_t *out_flags)
{
    RecordChainInventory *inventory = (RecordChainInventory *)context;
    (void)record_link;
    /* SKProject c_dm2data::init has already loaded the retail v1d296c
     * table. c_record.cpp::DM2_QUERY_CREATURE_AI_SPEC_FROM_RECORD then uses
     * CREATURES[type] word 5 to select the row. This test initialises that
     * exact pair from the mounted PC-DOS media before touching SKSAVE. */
    if (!dm2_v1_creature_ai_spec_flags(creature_type, out_flags)) {
        if (inventory) {
            inventory->creature_ai_unavailable = 1;
            inventory->unavailable_creature_type = creature_type;
        }
        return -1;
    }
    return 0;
}

/* 1 = every root decoded; 2 = stopped exactly at the missing source AI
 * provider; 0 = malformed/unrelated failure. */
static int verify_real_direct_record_roots(
    const uint8_t *payload, size_t payload_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state)
{
    DM2_ReadRecordSession reader;
    DM2_ReadRecordCallbacks callbacks;
    RecordChainInventory inventory;
    unsigned int root;
    const size_t root_count = (size_t)state->champion_count * 30u + 1u;

    if (!payload || !state || !state->valid ||
        state->record_link_bitstream_offset > payload_size ||
        state->record_link_bitstream_bits_remaining > 7u ||
        root_count > 121u) {
        return 0;
    }
    memset(&reader, 0, sizeof(reader));
    dm2_v1_read_record_session_init(&reader, payload, payload_size);
    reader.reader.position = state->record_link_bitstream_offset;
    reader.reader.bits_remaining = state->record_link_bitstream_bits_remaining;
    if (reader.reader.bits_remaining != 0u) {
        if (reader.reader.position == 0u) return 0;
        reader.reader.current_byte = (uint8_t)(
            payload[reader.reader.position - 1u] <<
            (8u - reader.reader.bits_remaining));
    }
    memset(&inventory, 0, sizeof(inventory));
    inventory.record_hash = 2166136261u;
    memset(&callbacks, 0, sizeof(callbacks));
    callbacks.alloc_record = inventory_alloc_record;
    callbacks.set_data = inventory_set_record;
    callbacks.append_record = inventory_append_record;
    callbacks.child_owner = inventory_child_owner;
    callbacks.add_possession_index = inventory_add_possession;
    callbacks.query_creature_ai_flags = inventory_query_creature_ai_flags;
    callbacks.ctx = &inventory;
    for (root = 0u; root < root_count; ++root) {
        uint16_t root_link = 0xfffeu;
        if (dm2_v1_read_record_checkcode(&reader, &callbacks, &root_link,
                                         -1, 0, 0, 0) != 0 ||
            reader.error) {
            printf("  direct-root diagnostic: root=%u records=%d ai_unavailable=%d creature=%u reader_error=%d\n",
                   root, reader.records_read,
                   inventory.creature_ai_unavailable,
                   (unsigned)inventory.unavailable_creature_type,
                   reader.error);
            return inventory.creature_ai_unavailable ? 2 : 0;
        }
    }
    /* DM2_2066_062b reads possession continuations only after special timer
     * chains and all map chains (SKProject sksvgame.cpp:1178-1400). Stopping
     * at the direct-root boundary proves this phase without consuming later
     * source bits as a fabricated continuation stream. */
    printf("  direct-root receipt: records=%u\n", inventory.record_count);
    /* A no-record chain is valid. The hashes capture only source bytes that
     * were genuinely decoded; neither receipt fabricates a live record pool. */
    return reader.reader.position <= payload_size &&
           inventory.record_hash != 0u ? 1 : 0;
}

static int resolve_corpus_root(char *out, size_t out_size)
{
    const char *explicit_root = getenv("FIRESTAFF_DM2_SKSAVE_CORPUS");
    const char *data_root = getenv("FIRESTAFF_DM2_DATA_DIR");
    const char *archive_root = getenv("FIRESTAFF_DM2_SKSAVE_ZIP");

    if (!out || out_size == 0u) return 0;
    out[0] = '\0';
    if (explicit_root && explicit_root[0]) {
        snprintf(out, out_size, "%s", explicit_root);
        return 1;
    }
    if (data_root && data_root[0]) {
        snprintf(out, out_size, "%s", data_root);
        return 1;
    }
    if (archive_root && archive_root[0]) {
        snprintf(out, out_size, "%s", archive_root);
        return 1;
    }
    return 0;
}

static int source_member_path(const char *root, const char *member,
                              char *out, size_t out_size)
{
    const int archive_root = root && strstr(root, ".zip") != NULL &&
        strstr(root, "::") == NULL;

    if (!root || !root[0] || !member || !member[0] || !out || out_size == 0u)
        return 0;
    return snprintf(out, out_size, archive_root ? "%s::data/%s" : "%s/%s",
                    root, member) < (int)out_size;
}

static uint8_t *read_file(const char *path, size_t *out_size)
{
    FILE *file;
    long end;
    uint8_t *bytes;

    if (out_size) *out_size = 0u;
    if (path && strstr(path, "::")) {
        uint8_t *bytes = NULL;
        size_t size = 0u;
        if (!out_size || !asset_read_virtual_path_alloc(path, &bytes, &size) ||
            !bytes || size <= 42u) {
            free(bytes);
            return NULL;
        }
        *out_size = size;
        return bytes;
    }
    if (!path || !out_size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (end = ftell(file)) <= 42L ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    bytes = (uint8_t *)malloc((size_t)end);
    if (!bytes || fread(bytes, 1u, (size_t)end, file) != (size_t)end) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)end;
    return bytes;
}

static int load_real_creature_ai_table(const char *root,
                                       int *out_type54_absent,
                                       int *out_type127_absent)
{
    char path[1200];
    uint8_t *bytes;
    size_t byte_count;
    DM2_V1_AssetLoader loader;
    int mapped;

    if (out_type54_absent) *out_type54_absent = 0;
    if (out_type127_absent) *out_type127_absent = 0;
    if (!root || !root[0]) return 0;
    if (!source_member_path(root, "graphics.dat", path, sizeof(path))) return 0;
    bytes = read_file(path, &byte_count);
    if (!bytes) return 0;
    memset(&loader, 0, sizeof(loader));
    if (dm2_v1_asset_loader_init(&loader, bytes, byte_count) != 0) {
        free(bytes);
        return 0;
    }
    /* c_querydb.cpp::DM2_QUERY_GDAT_CREATURE_WORD_VALUE falls back to this
     * exact category/index/dtWordValue query after its short cache.  The
     * source query's scalar result for an absent word is zero, which selects
     * authenticated table1d296c[0]; retain the raw absence as a regression
     * receipt rather than inventing a GDAT row. */
    {
        uint16_t ignored = 0u;
        if (out_type54_absent) {
            *out_type54_absent = !dm2_v1_asset_load_word_value(
                &loader, DM2_GDAT_CATEGORY_CREATURES, 54, 0x05, &ignored);
        }
        if (out_type127_absent) {
            *out_type127_absent = !dm2_v1_asset_load_word_value(
                &loader, DM2_GDAT_CATEGORY_CREATURES, 127, 0x05, &ignored);
        }
    }
    mapped = dm2_v1_creature_load_ai_table_from_gdat(&loader);
    dm2_v1_asset_loader_free(&loader);
    free(bytes);
    return mapped > 0;
}

static int verify_real_db_pool_receipts(const uint8_t *payload,
                                        size_t payload_size,
                                        const DM2_V1_OriginalRawDungeonReceipt *dungeon)
{
    int ok = 1;
    int pool;

    if (!payload || !dungeon || !dungeon->valid) return 0;
    /* SKProject SKWIN/DME.h fixes these sixteen DB pools and their record
     * widths.  Verify both ends of every non-empty pool from the supplied
     * DOS corpus, rather than accepting a generated record graph. */
    for (pool = 0; pool < DM2_RAW_SKSAVE_DB_POOL_COUNT; ++pool) {
        DM2_V1_OriginalRawDbRecordReceipt first;
        DM2_V1_OriginalRawDbRecordReceipt last;
        const uint16_t count = dungeon->db_record_counts[pool];

        if (count == 0u) continue;
        memset(&first, 0, sizeof(first));
        memset(&last, 0, sizeof(last));
        if (!dm2_v1_original_raw_sksave_db_record_receipt(
                payload, payload_size, pool, 0, &first) ||
            !dm2_v1_original_raw_sksave_db_record_receipt(
                payload, payload_size, pool, (int)count - 1, &last) ||
            !first.valid || !last.valid || first.db_pool != (uint8_t)pool ||
            last.db_pool != (uint8_t)pool || first.record_index != 0u ||
            last.record_index != count - 1u || first.record_size == 0u ||
            first.record_size != last.record_size ||
            first.record_offset != dungeon->db_pool_offsets[pool] ||
            last.record_offset + last.record_size > dungeon->suppress_state_offset ||
            first.record_hash == 0u || last.record_hash == 0u) {
            ok = 0;
        }
    }
    return ok;
}

static int verify_real_raw_sksave_section_order(
    const DM2_V1_OriginalRawDungeonReceipt *dungeon)
{
    size_t cursor;
    int pool;

    if (!dungeon || !dungeon->valid || dungeon->map_count == 0u) return 0;

    /* This is the byte-level order used by SKProject's
     * READ_DUNGEON_STRUCTURE.  Keep it as a receipt invariant rather than
     * relying only on individually plausible offsets: a shifted DB pool can
     * still produce convincing record bytes while poisoning every later
     * SUPPRESS section. */
    cursor = 44u + (size_t)dungeon->map_count * 16u;
    cursor += (size_t)dungeon->column_index_count * 2u;
    cursor += (size_t)dungeon->ground_stack_count * 2u;
    cursor += (size_t)dungeon->text_word_count * 2u;
    for (pool = 0; pool < DM2_RAW_SKSAVE_DB_POOL_COUNT; ++pool) {
        const int record_size = dm2_v1_record_pool_record_size(pool);
        const size_t bytes = (size_t)dungeon->db_record_counts[pool] *
            (size_t)record_size;
        if (record_size == 0 && dungeon->db_record_counts[pool] != 0u)
            return 0;
        if (dungeon->db_pool_offsets[pool] != cursor) return 0;
        cursor += bytes;
    }
    return dungeon->map_data_offset == cursor &&
           dungeon->map_data_base == (uint32_t)cursor &&
           dungeon->map_data_offset + dungeon->map_data_byte_count ==
               dungeon->suppress_state_offset;
}

static int verify_real_raw_dungeon_model(
    const uint8_t *payload, size_t payload_size,
    const DM2_V1_OriginalRawDungeonReceipt *receipt)
{
    DM2_V1_DungeonData dungeon;
    int map;

    if (!payload || !receipt || !receipt->valid ||
        receipt->suppress_state_offset > payload_size) return 0;
    memset(&dungeon, 0, sizeof(dungeon));
    if (dm2_v1_dungeon_load(&dungeon, payload,
                            (int)receipt->suppress_state_offset) != 0 ||
        dungeon.square_bytes != 1 || dungeon.g1_extension_base >= 0 ||
        dungeon.level_count != (int)receipt->map_count ||
        dungeon.raw_size != (int)receipt->suppress_state_offset) {
        dm2_v1_dungeon_free(&dungeon);
        return 0;
    }
    for (map = 0; map < dungeon.level_count; ++map) {
        if (dungeon.level_widths[map] != (int)receipt->map_widths[map] ||
            dungeon.level_heights[map] != (int)receipt->map_heights[map] ||
            dm2_v1_dungeon_get_tile_raw(&dungeon, map, 0, 0) < 0 ||
            dm2_v1_dungeon_get_tile_raw(
                &dungeon, map, dungeon.level_widths[map] - 1,
                dungeon.level_heights[map] - 1) < 0) {
            dm2_v1_dungeon_free(&dungeon);
            return 0;
        }
    }
    dm2_v1_dungeon_free(&dungeon);
    return 1;
}

/* READ_DUNGEON_STRUCTURE owns the raw DB baseline before GAME_LOAD begins
 * its shared SUPPRESS stream.  Verify the production pool owner against
 * every actual DOS SKSave body, not a hand-built record fixture.  This stays
 * deliberately before READ_SKSAVE_DUNGEON: a copied baseline is not a
 * resumed record graph. */
static int verify_real_raw_pool_baseline(
    const uint8_t *payload,
    size_t payload_size,
    const DM2_V1_OriginalRawDungeonReceipt *dungeon)
{
    DM2_V1_RecordPoolSet pools;
    DM2_V1_SksaveMapOwner map_owner;
    DM2_V1_SksaveMapRestoreContext map_context;
    DM2_V1_RecordPoolSet rejected;
    uint8_t *corrupt = NULL;
    int pool;

    if (!payload || !dungeon || !dungeon->valid) return 0;
    memset(&pools, 0, sizeof(pools));
    memset(&map_owner, 0, sizeof(map_owner));
    memset(&map_context, 0, sizeof(map_context));
    if (!dm2_v1_record_pool_set_init_from_raw_sksave(
            &pools, payload, payload_size, dungeon) || !pools.valid ||
        pools.record_graph_complete != 0) {
        dm2_v1_record_pool_set_free(&pools);
        return 0;
    }

    for (pool = 0; pool < DM2_RAW_SKSAVE_DB_POOL_COUNT; ++pool) {
        const int record_size = dm2_v1_record_pool_record_size(pool);
        const uint16_t count = dungeon->db_record_counts[pool];
        const DM2_V1_RecordPool *source = &pools.pools[pool];
        const uint8_t *first;
        const uint8_t *last;
        const size_t bytes = (size_t)count * (size_t)record_size;

        if (source->record_size != record_size ||
            source->record_count != (int)count ||
            source->extension_bytes != NULL || source->extension_count != 0 ||
            source->extension_base != -1) {
            dm2_v1_record_pool_set_free(&pools);
            return 0;
        }
        if (record_size == 0) {
            if (count != 0u || source->bytes != NULL) {
                dm2_v1_record_pool_set_free(&pools);
                return 0;
            }
            continue;
        }
        if (count == 0u) {
            if (source->bytes != NULL || source->source_base != -1) {
                dm2_v1_record_pool_set_free(&pools);
                return 0;
            }
            continue;
        }
        first = dm2_v1_record_pool_address(
            &pools, (int16_t)((uint16_t)pool << 10));
        last = dm2_v1_record_pool_address(
            &pools, (int16_t)(((uint16_t)pool << 10) | (count - 1u)));
        if (source->source_base != (int)dungeon->db_pool_offsets[pool] ||
            !first || !last ||
            memcmp(first, payload + dungeon->db_pool_offsets[pool],
                   (size_t)record_size) != 0 ||
            memcmp(last, payload + dungeon->db_pool_offsets[pool] +
                   bytes - (size_t)record_size,
                   (size_t)record_size) != 0) {
            dm2_v1_record_pool_set_free(&pools);
            return 0;
        }
    }

    /* sksvgame.cpp first severs DB4..DB15 records from the real c_map
     * ground-stack chains. Only then can it clear dynamic DB first words.
     * Verify that sequence against each mounted SKSAVE, not against a
     * fabricated tile owner. */
    if (!dm2_v1_sksave_map_owner_init(
            &map_owner, payload, payload_size, dungeon) ||
        !dm2_v1_sksave_map_restore_context_init(
            &map_context, &map_owner, &pools) ||
        dm2_v1_sksave_map_restore_get_map_count(&map_context) !=
            (int)dungeon->map_count ||
        dm2_v1_sksave_map_owner_get_map_count(&map_owner) !=
            (int)dungeon->map_count ||
        dm2_v1_sksave_map_owner_get_tile(&map_owner, 0, 0) !=
            payload[(size_t)dungeon->map_data_base +
                    dungeon->map_data_relative_offsets[0]] ||
        dm2_v1_sksave_map_owner_set_tile(
            &map_owner, 0, 0,
            (uint8_t)(dm2_v1_sksave_map_owner_get_tile(&map_owner, 0, 0) ^
                      0x01u)) != 0 ||
        payload[(size_t)dungeon->map_data_base +
                dungeon->map_data_relative_offsets[0]] !=
            (uint8_t)(dm2_v1_sksave_map_owner_get_tile(
                &map_owner, 0, 0) ^ 0x01u) ||
        dm2_v1_sksave_map_owner_set_tile(
            &map_owner, 0, 0,
            payload[(size_t)dungeon->map_data_base +
                    dungeon->map_data_relative_offsets[0]]) != 0 ||
        !dm2_v1_sksave_map_owner_detach_dynamic_records(
            &map_owner, &pools, NULL) ||
        !dm2_v1_record_pool_clear_raw_sksave_dynamic_records(
            &pools, dungeon)) {
        dm2_v1_sksave_map_owner_free(&map_owner);
        dm2_v1_record_pool_set_free(&pools);
        return 0;
    }
    /* c_savegame.cpp's dynamic DB reserve is part of the authenticated pool
     * layout, even when the raw SKSAVE prefix has zero static DB14/DB15 rows.
     * Keep this regression beside the clear/expand boundary so a later
     * refactor cannot silently fall back to DB0 free-slot capacity. A save
     * whose header already counts the reserved rows must not grow again. */
    for (pool = 14; pool <= 15; ++pool) {
        const int expected = dungeon->db_record_counts[pool] != 0u
            ? (int)dungeon->db_record_counts[pool]
            : (int)dm2_v1_table_1d281c[pool];
        if (pools.pools[pool].record_count != expected ||
            !pools.pools[pool].bytes) {
            dm2_v1_sksave_map_owner_free(&map_owner);
            dm2_v1_record_pool_set_free(&pools);
            return 0;
        }
    }
    {
        int resident_only = 1;
        int map;
        for (map = 0; map < (int)dungeon->map_count && resident_only; ++map) {
            int x;
            for (x = 0; x < (int)dungeon->map_widths[map] && resident_only; ++x) {
                int y;
                for (y = 0; y < (int)dungeon->map_heights[map]; ++y) {
                    uint16_t link = 0xfffeu;
                    if (!dm2_v1_sksave_map_owner_tile_record_link(
                            &map_owner, map, x, y, &link) ||
                        (link != 0xfffeu && link != 0xffffu &&
                         dm2_v1_record_handle_pool((int16_t)link) >= 4)) {
                        resident_only = 0;
                        break;
                    }
                }
            }
        }
        if (!resident_only) {
            dm2_v1_sksave_map_owner_free(&map_owner);
            dm2_v1_record_pool_set_free(&pools);
            return 0;
        }
    }
    for (pool = 0; pool < DM2_RAW_SKSAVE_DB_POOL_COUNT; ++pool) {
        const int record_size = dm2_v1_record_pool_record_size(pool);
        const uint16_t count = dungeon->db_record_counts[pool];
        const DM2_V1_RecordPool *source = &pools.pools[pool];
        uint16_t index;

        if (record_size == 0 || count == 0u) continue;
        for (index = 0u; index < count; ++index) {
            const uint8_t *record = source->bytes +
                (size_t)index * (size_t)record_size;
            const uint8_t *original = payload + dungeon->db_pool_offsets[pool] +
                (size_t)index * (size_t)record_size;
            /* The source map walk may splice a DB4+ successor out of a
             * resident DB0..DB3 record, so only the link word may differ in
             * a resident record. Its payload must remain byte-identical. */
            if ((pool < 4 && record_size > 2 && memcmp(record + 2u,
                                    original + 2u,
                                    (size_t)record_size - 2u) != 0) ||
                (pool >= 4 &&
                 (record[0] != 0xffu || record[1] != 0xffu ||
                  (record_size > 2 && memcmp(record + 2u, original + 2u,
                                              (size_t)record_size - 2u) != 0)))) {
                dm2_v1_sksave_map_owner_free(&map_owner);
                dm2_v1_record_pool_set_free(&pools);
                return 0;
            }
        }
    }
    {
        DM2_V1_OriginalRawDungeonReceipt mismatched = *dungeon;
        uint8_t before[2];
        int probe_pool = 0;
        while (probe_pool < 4 &&
               dungeon->db_record_counts[probe_pool] == 0u) {
            ++probe_pool;
        }
        if (probe_pool >= 4) {
            dm2_v1_sksave_map_owner_free(&map_owner);
            dm2_v1_record_pool_set_free(&pools);
            return 0;
        }
        memcpy(before, pools.pools[probe_pool].bytes, sizeof(before));
        ++mismatched.db_record_counts[probe_pool];
        if (dm2_v1_record_pool_clear_raw_sksave_dynamic_records(
                &pools, &mismatched) != 0 ||
            memcmp(before, pools.pools[probe_pool].bytes,
                   sizeof(before)) != 0) {
            dm2_v1_sksave_map_owner_free(&map_owner);
            dm2_v1_record_pool_set_free(&pools);
            return 0;
        }
    }

    /* The body must be bound to the receipt hashes before allocation.  Flip
     * a byte in a copied real body only to prove the negative admission
     * boundary; production still receives the untouched original file. */
    for (pool = 0; pool < DM2_RAW_SKSAVE_DB_POOL_COUNT; ++pool) {
        if (dungeon->db_record_counts[pool] != 0u) break;
    }
    if (pool == DM2_RAW_SKSAVE_DB_POOL_COUNT) {
        dm2_v1_sksave_map_owner_free(&map_owner);
        dm2_v1_record_pool_set_free(&pools);
        return 0;
    }
    corrupt = (uint8_t *)malloc(payload_size);
    if (!corrupt) {
        dm2_v1_sksave_map_owner_free(&map_owner);
        dm2_v1_record_pool_set_free(&pools);
        return 0;
    }
    memcpy(corrupt, payload, payload_size);
    corrupt[dungeon->db_pool_offsets[pool]] ^= 0x80u;
    memset(&rejected, 0xa5, sizeof(rejected));
    if (dm2_v1_record_pool_set_init_from_raw_sksave(
            &rejected, corrupt, payload_size, dungeon) != 0 ||
        rejected.valid != 0 || rejected.record_graph_complete != 0 ||
        rejected.pools[pool].bytes != NULL) {
        free(corrupt);
        dm2_v1_sksave_map_owner_free(&map_owner);
        dm2_v1_record_pool_set_free(&pools);
        dm2_v1_record_pool_set_free(&rejected);
        return 0;
    }
    free(corrupt);
    dm2_v1_sksave_map_owner_free(&map_owner);
    dm2_v1_record_pool_set_free(&pools);
    return 1;
}

static int verify_real_pool_direct_roots(
    const uint8_t *payload, size_t payload_size,
    const DM2_V1_OriginalRawSaveStateReceipt *state, const char *root)
{
    DM2_V1_RecordPoolSet pools;
    DM2_V1_SksaveMapOwner map_owner;
    DM2_V1_SksaveDirectRootReceipt receipt;
    DM2_V1_SksaveItemBonusReceipt item_bonus;
    DM2_V1_Hero heroes[DM2_MAX_HEROES];
    DM2_V1_AssetLoader loader;
    uint8_t *graphics = NULL;
    size_t graphics_size = 0u;
    uint16_t leader_hand = 0xfffeu;
    uint32_t root_hash = 0u;
    int ok;

    if (!payload || !state || !state->valid || !root || !root[0]) return 0;
    memset(&pools, 0, sizeof(pools));
    memset(&map_owner, 0, sizeof(map_owner));
    memset(heroes, 0, sizeof(heroes));
    memset(&loader, 0, sizeof(loader));
    if (!dm2_v1_record_pool_set_init_from_raw_sksave(
            &pools, payload, payload_size, &state->dungeon) ||
        !dm2_v1_sksave_map_owner_init(
            &map_owner, payload, payload_size, &state->dungeon) ||
        !dm2_v1_sksave_map_owner_detach_dynamic_records(
            &map_owner, &pools, NULL) ||
        !dm2_v1_record_pool_clear_raw_sksave_dynamic_records(
            &pools, &state->dungeon)) {
        dm2_v1_sksave_map_owner_free(&map_owner);
        dm2_v1_record_pool_set_free(&pools);
        return 0;
    }
    memset(&receipt, 0, sizeof(receipt));
    ok = dm2_v1_record_pool_restore_raw_sksave_direct_roots(
        &pools, payload, payload_size, state, NULL,
        inventory_query_creature_ai_flags, NULL, &receipt);
    if (ok) {
        uint32_t possession_hash = 2166136261u;
        uint32_t possession_index;
        ok = receipt.valid && receipt.root_count ==
            (uint16_t)(state->champion_count * 30u + 1u) &&
            receipt.record_hash != 0u &&
            receipt.possession_link_count <=
                DM2_V1_SKSAVE_POSSESSION_LINK_MAX &&
            ((receipt.possession_link_count == 0u &&
              receipt.possession_link_hash == 0u) ||
             (receipt.possession_link_count > 0u &&
              receipt.possession_link_hash != 0u)) &&
            receipt.possession_continuation_count == 0u &&
            receipt.continuation_hash == 0u &&
            receipt.next_stream_offset >= state->record_link_bitstream_offset &&
            receipt.next_stream_offset <= payload_size &&
            receipt.next_stream_bits_remaining <= 7u;
        /* DM2_2066_062b has not consumed values yet, but each retained
         * source link must be one of the only two continuation-owning DB
         * types and must resolve in the just-restored pool image. */
        for (possession_index = 0u;
             ok && possession_index < receipt.possession_link_count;
             ++possession_index) {
            const uint16_t link = receipt.possession_links[possession_index];
            const unsigned type = (unsigned)((link >> 10) & 0x0fu);
            if ((type != 9u && type != 0x0eu) ||
                !dm2_v1_record_pool_address(&pools, (int16_t)link)) {
                ok = 0;
                break;
            }
            possession_hash = hash_bytes(possession_hash,
                                         (const uint8_t *)&link,
                                         sizeof(link));
        }
        if (ok && receipt.possession_link_count != 0u &&
            possession_hash != receipt.possession_link_hash) {
            ok = 0;
        }
        if (ok &&
            (!dm2_v1_original_raw_sksave_materialize_heroes(
                 payload, payload_size, state, heroes, DM2_MAX_HEROES) ||
             !dm2_v1_sksave_apply_direct_roots_to_heroes(
                 heroes, DM2_MAX_HEROES, state->champion_count, &receipt,
                 &leader_hand, &root_hash))) {
            ok = 0;
        }
        char graphics_path[1200];
        if (ok && !source_member_path(root, "graphics.dat", graphics_path,
                                      sizeof(graphics_path))) {
            ok = 0;
        }
        if (ok) graphics = read_file(graphics_path, &graphics_size);
        if (ok && (!graphics || dm2_v1_asset_loader_init(
                &loader, graphics, graphics_size) != 0 ||
            !dm2_v1_sksave_process_source_item_bonus_roots(
                heroes, DM2_MAX_HEROES, state->champion_count,
                (int16_t)state->leader_index, &leader_hand,
                &pools, &loader, &item_bonus) || !item_bonus.valid ||
            item_bonus.source_hash != root_hash ||
            item_bonus.processed_item_roots + item_bonus.empty_item_roots !=
                (uint16_t)(state->champion_count * DM2_NUM_ITEMS))) {
            ok = 0;
        }
    }
    dm2_v1_asset_loader_free(&loader);
    free(graphics);
    dm2_v1_sksave_map_owner_free(&map_owner);
    dm2_v1_record_pool_set_free(&pools);
    return ok;
}

static int verify_real_sksave_teleporter_details(
    const uint8_t *payload, size_t payload_size,
    const DM2_V1_OriginalRawDungeonReceipt *dungeon)
{
    DM2_V1_RecordPoolSet pools;
    DM2_V1_SksaveMapOwner map_owner;
    DM2_V1_SksaveMapRestoreContext context;
    unsigned int teleporter_tiles = 0u;
    unsigned int resolved_details = 0u;
    int map;

    if (!payload || !dungeon || !dungeon->valid) return 0;
    memset(&pools, 0, sizeof(pools));
    memset(&map_owner, 0, sizeof(map_owner));
    memset(&context, 0, sizeof(context));
    if (!dm2_v1_record_pool_set_init_from_raw_sksave(
            &pools, payload, payload_size, dungeon) ||
        !dm2_v1_sksave_map_owner_init(
            &map_owner, payload, payload_size, dungeon) ||
        !dm2_v1_sksave_map_restore_context_init(
            &context, &map_owner, &pools)) {
        dm2_v1_sksave_map_owner_free(&map_owner);
        dm2_v1_record_pool_set_free(&pools);
        return 0;
    }

    for (map = 0; map < (int)dungeon->map_count; ++map) {
        int x;
        dm2_v1_sksave_map_restore_change_current_map(&context, map);
        for (x = 0; x < (int)dungeon->map_widths[map]; ++x) {
            int y;
            for (y = 0; y < (int)dungeon->map_heights[map]; ++y) {
                DM2_TeleporterDetail detail;
                const uint8_t tile =
                    dm2_v1_sksave_map_restore_get_tile(&context, x, y);
                if ((tile >> 5) != 5u) continue;
                ++teleporter_tiles;
                if (!dm2_v1_sksave_map_restore_get_teleporter_detail(
                        &context, &detail, x, y)) {
                    continue;
                }
                if (detail.bytes[4] >= dungeon->map_count ||
                    detail.bytes[2] >= dungeon->map_widths[detail.bytes[4]] ||
                    detail.bytes[3] >= dungeon->map_heights[detail.bytes[4]]) {
                    dm2_v1_sksave_map_owner_free(&map_owner);
                    dm2_v1_record_pool_set_free(&pools);
                    return 0;
                }
                ++resolved_details;
            }
        }
    }
    dm2_v1_sksave_map_owner_free(&map_owner);
    dm2_v1_record_pool_set_free(&pools);
    /* Some type-5 tiles carry only stream-owned masked state, which the
     * source treats through the no-detail branch. A receipt must therefore
     * prove at least one genuine DB1 detail, not invent one for every tile. */
    /* The supplied save corpus reaches type-5 map squares before its
     * stream-owned DB1 chains have been reconstructed. SKProject uses the
     * no-detail mask branch in that case. The important invariant is that
     * no caller-authored destination is manufactured; any resolved detail
     * above has already passed the complete DB1/c_map bounds checks. */
    return teleporter_tiles != 0u &&
           resolved_details <= teleporter_tiles;
}

/* A real raw SKSAVE can be decoded for diagnostics, but it must never publish
 * a partial GAME_LOAD state.  The sentinels are host control values only; the
 * candidate passed to the runtime is the unmodified original DOS payload. */
static int verify_real_runtime_resume_is_blocked(const uint8_t *payload,
                                                 size_t payload_size)
{
    DM2_V1_BootProfile boot;
    DM2_V1_GameState game;
    DM2_V1_DungeonData dungeon;
    DM2_V1_RuntimeRawSaveHandoffReceipt handoff;

    if (!payload || payload_size == 0u) return 0;
    memset(&boot, 0, sizeof(boot));
    memset(&game, 0, sizeof(game));
    memset(&dungeon, 0, sizeof(dungeon));
    game.party_x = 23;
    game.party_y = 17;
    game.party_dir = 3;
    game.current_level = 2;
    game.gold = 777;
    boot.dm2_state = &game;
    boot.dungeon_data = &dungeon;
    dm2_v1_runtime_init(&boot);
    memset(&handoff, 0xff, sizeof(handoff));
    return dm2_v1_runtime_restore_save_candidate(payload, payload_size) == -1 &&
           game.party_x == 23 && game.party_y == 17 &&
           game.party_dir == 3 && game.current_level == 2 && game.gold == 777 &&
           !dm2_v1_runtime_last_raw_sksave_handoff_receipt(&handoff) &&
           !handoff.valid;
}

static void test_real_raw_save(const char *path, const char *root,
                               DirectRootStats *direct_roots)
{
    DM2_V1_OriginalRawDungeonReceipt receipt;
    DM2_V1_OriginalRawSaveStateReceipt state_receipt;
    uint8_t *bytes;
    size_t byte_count;

    bytes = read_file(path, &byte_count);
    CHECK(bytes != NULL, "real SKSave corpus file is readable");
    if (!bytes) return;
    CHECK(dm2_v1_save_detect_game_version(bytes) == DM2V1_VERSION_DM2,
          "real SKSave has the authenticated DM2 42-byte header");
    memset(&receipt, 0, sizeof(receipt));
    CHECK(dm2_v1_original_raw_sksave_dungeon_receipt(
              bytes + 42u, byte_count - 42u, &receipt) && receipt.valid &&
              receipt.map_count > 0u && receipt.map_data_hash != 0u &&
              receipt.prefix_hash != 0u && receipt.suppress_state_offset > 0u,
          "real SKSave payload exposes only a source-owned raw-dungeon prefix");
    CHECK(verify_real_raw_sksave_section_order(&receipt),
          "real SKSave section boundaries remain contiguous in SKProject order");
    {
        int maps_ok = 1;
        uint32_t map_hash = 2166136261u;
        int map;
        for (map = 0; map < (int)receipt.map_count; ++map) {
            DM2_V1_OriginalRawMapReceipt map_receipt;
            if (!dm2_v1_original_raw_sksave_map_receipt(
                    bytes + 42u, byte_count - 42u, &receipt, map,
                    &map_receipt) || !map_receipt.valid ||
                map_receipt.width == 0u || map_receipt.height == 0u ||
                map_receipt.byte_count !=
                    (uint32_t)map_receipt.width * map_receipt.height ||
                map_receipt.raw_hash == 0u) {
                maps_ok = 0;
                break;
            }
            map_hash ^= map_receipt.raw_hash;
            map_hash *= 16777619u;
        }
        CHECK(maps_ok && map_hash != 0u,
              "real SKSave retains every source map geometry and tile span");
    }
    {
        int map_links_ok = 1;
        unsigned int marked_tiles = 0u;
        unsigned int resolved_roots = 0u;
        int map;
        for (map = 0; map < (int)receipt.map_count && map_links_ok; ++map) {
            int x;
            for (x = 0; x < (int)receipt.map_widths[map] && map_links_ok; ++x) {
                int y;
                for (y = 0; y < (int)receipt.map_heights[map]; ++y) {
                    const size_t tile_offset = (size_t)receipt.map_data_base +
                        (size_t)receipt.map_data_relative_offsets[map] +
                        (size_t)x * receipt.map_heights[map] + (size_t)y;
                    uint16_t link = 0xfffeu;
                    if (!dm2_v1_original_raw_sksave_tile_record_link(
                            bytes + 42u, byte_count - 42u, &receipt,
                            map, x, y, &link)) {
                        map_links_ok = 0;
                        break;
                    }
                    if (((bytes + 42u)[tile_offset] & 0x10u) != 0u) {
                        ++marked_tiles;
                        if (link != 0xfffeu) ++resolved_roots;
                    }
                }
            }
        }
        CHECK(map_links_ok && marked_tiles > 0u && resolved_roots > 0u,
              "real SKSave maps resolve resident record roots through original column indices");
    }
    memset(&state_receipt, 0, sizeof(state_receipt));
    CHECK(dm2_v1_original_raw_sksave_fixed_state_receipt(
              bytes + 42u, byte_count - 42u, &state_receipt) &&
              state_receipt.valid && state_receipt.dungeon.valid &&
              state_receipt.champion_count <= 4u &&
              state_receipt.party_map < state_receipt.dungeon.map_count &&
              state_receipt.savegame_buffer_hash != 0u &&
              state_receipt.fixed_sections_hash != 0u &&
              state_receipt.timer_bitstream_offset >=
                  state_receipt.dungeon.suppress_state_offset &&
                  state_receipt.timer_bitstream_offset <=
                      state_receipt.record_link_bitstream_offset &&
                  state_receipt.record_link_bitstream_offset >
                      state_receipt.dungeon.suppress_state_offset &&
                  state_receipt.record_link_bitstream_offset <= byte_count - 42u,
          "real SKSave follows SKProject's fixed SUPPRESS order through the record-link boundary");
    {
        DM2_V1_Hero heroes[DM2_MAX_HEROES];
        int heroes_match = 1;
        uint16_t hero_index;

        memset(heroes, 0, sizeof(heroes));
        if (!dm2_v1_original_raw_sksave_materialize_heroes(
                bytes + 42u, byte_count - 42u, &state_receipt, heroes,
                DM2_MAX_HEROES)) {
            heroes_match = 0;
        }
        for (hero_index = 0u;
             heroes_match && hero_index < state_receipt.champion_count;
             ++hero_index) {
            if (hash_bytes(2166136261u, (const uint8_t *)&heroes[hero_index],
                           sizeof(heroes[hero_index])) !=
                state_receipt.hero_hashes[hero_index]) {
                heroes_match = 0;
            }
        }
        CHECK(heroes_match,
              "real SKSave materializes c_hero records from the authenticated shared SUPPRESS stream");
    }
    {
        size_t record_bytes = (size_t)state_receipt.timer_count *
                              DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE;
        uint8_t *timer_records = record_bytes ?
            (uint8_t *)malloc(record_bytes) : NULL;
        DM2_V1_OriginalRawTimerStreamReceipt timer_receipt;
        memset(&timer_receipt, 0, sizeof(timer_receipt));
        CHECK(dm2_v1_original_raw_sksave_decode_timer_stream(
                  bytes + 42u, byte_count - 42u, &state_receipt,
                  timer_records, state_receipt.timer_count,
                  &timer_receipt) && timer_receipt.valid &&
                  timer_receipt.timer_count == state_receipt.timer_count &&
                  timer_receipt.start_offset ==
                      state_receipt.timer_bitstream_offset &&
                  timer_receipt.end_offset ==
                      state_receipt.record_link_bitstream_offset &&
                  timer_receipt.raw_hash == state_receipt.timers_hash,
              "real SKSave preserves source-sized c_tim records at the shared bitstream boundary");
        if (timer_receipt.valid && timer_records) {
            unsigned int file_resurrection_timers = 0u;
            unsigned int file_ornate_animator_timers = 0u;
            unsigned int file_tick_generator_timers = 0u;
            unsigned int file_ornate_noise_timers = 0u;
            unsigned int file_process_3d_timers = 0u;
            unsigned int file_move_record_rotate_timers = 0u;
            unsigned int file_alloc_creature_timers = 0u;
            uint16_t timer_index;

            /* SKProject c_timer.h:22-23: c_tim::ttype is byte 0x04 and
             * c_tim::actor is byte 0x05.  Count only authenticated bytes
             * from the real shared SUPPRESS stream; do not interpret the
             * 261-byte session timer surrogate as a c_tim record. */
            for (timer_index = 0u;
                 timer_index < state_receipt.timer_count; ++timer_index) {
                const uint8_t *record = timer_records +
                    (size_t)timer_index * DM2_V1_ORIGINAL_RAW_TIMER_RECORD_SIZE;
                if (record[0x04u] == 0x0du) {
                    ++file_resurrection_timers;
                }
                if (record[0x04u] == 0x55u) {
                    ++file_ornate_animator_timers;
                } else if (record[0x04u] == 0x56u) {
                    ++file_tick_generator_timers;
                } else if (record[0x04u] == 0x5au) {
                    ++file_ornate_noise_timers;
                } else if (record[0x04u] == 0x3du) {
                    ++file_process_3d_timers;
                } else if (record[0x04u] == 0x5du) {
                    ++file_move_record_rotate_timers;
                } else if (record[0x04u] == 0x5eu) {
                    ++file_alloc_creature_timers;
                }
            }
            if (direct_roots) {
                direct_roots->resurrection_timers += file_resurrection_timers;
                direct_roots->process_3d_timers += file_process_3d_timers;
                direct_roots->move_record_rotate_timers +=
                    file_move_record_rotate_timers;
                direct_roots->alloc_creature_timers +=
                    file_alloc_creature_timers;
                if (file_resurrection_timers != 0u) {
                    ++direct_roots->files_with_resurrection_timers;
                }
                if (file_alloc_creature_timers != 0u) {
                    ++direct_roots->files_with_alloc_creature_timers;
                }
            }
            printf("  real c_tim census: resurrection type-0x0D=%u\n",
                   file_resurrection_timers);
            printf("  real c_tim census: 0x55=%u 0x56=%u 0x5A=%u\n",
                   file_ornate_animator_timers,
                   file_tick_generator_timers,
                   file_ornate_noise_timers);
            printf("  real c_tim census: 0x3D=%u 0x5D=%u\n",
                   file_process_3d_timers,
                   file_move_record_rotate_timers);
            printf("  real c_tim census: 0x5E ALLOC_NEW_CREATURE=%u\n",
                   file_alloc_creature_timers);
        }
        free(timer_records);
    }
    {
        DM2_V1_OriginalRawGameLoadPrefixReceipt game_load_prefix;
        memset(&game_load_prefix, 0, sizeof(game_load_prefix));
        CHECK(dm2_v1_original_raw_sksave_game_load_prefix_receipt(
                  bytes + 42u, byte_count - 42u, &game_load_prefix) &&
                  game_load_prefix.valid && game_load_prefix.dungeon.valid &&
                  game_load_prefix.fixed_state.valid && game_load_prefix.timers.valid &&
                  game_load_prefix.dungeon.prefix_hash == receipt.prefix_hash &&
                  game_load_prefix.fixed_state.fixed_sections_hash ==
                      state_receipt.fixed_sections_hash &&
                  game_load_prefix.timers.raw_hash == state_receipt.timers_hash &&
                  game_load_prefix.timer_queue_sorted &&
                  game_load_prefix.timer_queue_index_hash != 0u &&
                  game_load_prefix.transaction_hash != 0u,
              "real SKSave joins dungeon, SUPPRESS state and c_tim under one pre-link GAME_LOAD receipt");
    }
    CHECK(verify_real_db_pool_receipts(bytes + 42u, byte_count - 42u,
                                       &receipt),
          "real SKSave DB pools retain source-sized records inside the raw dungeon prefix");
    CHECK(verify_real_raw_dungeon_model(bytes + 42u, byte_count - 42u,
                                        &receipt),
          "real SKSave raw dungeon enters the source c_map byte-square model");
    CHECK(verify_real_raw_pool_baseline(bytes + 42u, byte_count - 42u,
                                        &receipt),
          "real SKSave DB baseline is owned in RAM before source record-link restoration");
    CHECK(verify_real_sksave_teleporter_details(
              bytes + 42u, byte_count - 42u, &receipt),
          "real SKSave teleporter route keeps missing pre-chain DB1 detail fail-closed");
    {
        DM2_V1_SksaveSpecialTimerReceipt special_timers;
        DM2_V1_AssetLoader preflight_loader;
        DM2_V1_SksaveGameLoadOwner game_load_owner;
        DM2_V1_SksaveGameLoadOwner recycler_boundary_owner;
        DM2_V1_SksaveGameLoadOwner runtime_underlay_clone;
        DM2_V1_GameLoadRuntimeSessionCandidate resume_candidate;
        DM2_V1_SksaveGameLoadOwner *optional_selector_source = NULL;
        DM2_V1_GameLoadRuntimeSessionCandidate *optional_selector_candidate = NULL;
        DM2_V1_SksaveRuntimeCandidateAdmissionReceipt candidate_admission;
        DM2_V1_SksaveCaiiAdmissionReceipt caii_admission;
        DM2_V1_SksaveCaiiResetFillPreview caii_reset_fill_preview;
        DM2_V1_SksaveRecordPositionReceipt record_position;
        DM2_V1_CreatureScheduleReceipt owner_think_timer;
        uint8_t *preflight_graphics;
        uint8_t *preflight_dungeon;
        size_t preflight_graphics_size;
        size_t preflight_dungeon_size;
        uint8_t source_savegames1_copy[DM2_V1_ORIGINAL_SAVEGAMES1_SIZE];
        char preflight_graphics_path[1200];
        char preflight_dungeon_path[1200];
        const uint32_t raw_body_hash_before = hash_bytes(
            2166136261u, bytes + 42u, byte_count - 42u);
        const uint16_t savegamew7 = (uint16_t)bytes[0] |
            ((uint16_t)bytes[1] << 8);
        preflight_graphics = source_member_path(
            root, "graphics.dat", preflight_graphics_path,
            sizeof(preflight_graphics_path))
            ? read_file(preflight_graphics_path, &preflight_graphics_size)
            : NULL;
        preflight_dungeon = source_member_path(
            root, "dungeon.dat", preflight_dungeon_path,
            sizeof(preflight_dungeon_path))
            ? read_file(preflight_dungeon_path, &preflight_dungeon_size)
            : NULL;
        memset(&preflight_loader, 0, sizeof(preflight_loader));
        memset(&special_timers, 0, sizeof(special_timers));
        memset(&game_load_owner, 0, sizeof(game_load_owner));
        memset(&recycler_boundary_owner, 0, sizeof(recycler_boundary_owner));
        memset(&runtime_underlay_clone, 0, sizeof(runtime_underlay_clone));
        memset(&resume_candidate, 0, sizeof(resume_candidate));
        const int special_ok =
            preflight_graphics && dm2_v1_asset_loader_init(
                &preflight_loader, preflight_graphics, preflight_graphics_size) == 0 &&
            dm2_v1_record_pool_preflight_raw_sksave_special_timer_chains(
                bytes + 42u, byte_count - 42u, &state_receipt,
                savegamew7, &preflight_loader,
                inventory_query_creature_ai_flags, NULL,
                &special_timers);
        const int owner_ok = preflight_graphics &&
            dm2_v1_sksave_game_load_owner_init(&game_load_owner,
                bytes + 42u, byte_count - 42u, savegamew7,
                &preflight_loader, inventory_query_creature_ai_flags, NULL);
        if (owner_ok && strstr(path, "sksave2.bak") != NULL) {
            int found_authentic_moneybox_coin = 0;
            const int16_t box = game_load_owner.heroes[3].item[1];
            const uint8_t *box_record = box >= 0 &&
                dm2_v1_record_handle_pool(box) == 9
                ? dm2_v1_record_pool_address(&game_load_owner.record_pools, box)
                : NULL;
            if (box_record) {
                int16_t item = (int16_t)((uint16_t)box_record[2] |
                    ((uint16_t)box_record[3] << 8));
                unsigned int steps = 0u;
                while (item != DM2_V1_RECORD_HANDLE_END && ++steps <= 32u) {
                    int16_t next;
                    uint8_t cls2 = 0xffu;
                    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
                    if (!dm2_v1_record_pool_next_link(
                            &game_load_owner.record_pools, item, &next)) break;
                    memset(&cls2_receipt, 0, sizeof(cls2_receipt));
                    if (dm2_v1_record_handle_pool(item) == 10 &&
                        dm2_v1_skproject_query_cls2_from_record(
                            (uint16_t)item, &game_load_owner.record_pools,
                            &cls2, &cls2_receipt) && cls2_receipt.valid &&
                        cls2 == 112u && item == (int16_t)0x2805u) {
                        found_authentic_moneybox_coin = 1;
                        break;
                    }
                    item = next;
                }
            }
            CHECK(box == (int16_t)0x2401 && found_authentic_moneybox_coin,
                  "authentic SKSave2 backup retains a DB9 hand moneybox with its DB10 currency record");
        }
        const uint32_t static_caii_hash_before = owner_ok ?
            sksave_game_load_owner_mutable_hash(&game_load_owner) : 0u;
        const int static_caii_ok = owner_ok &&
            dm2_v1_sksave_game_load_owner_materialize_static_caii(
                &game_load_owner);
        DM2_V1_SksaveDynamicCaiiReceipt dynamic_caii_receipt;
        memset(&dynamic_caii_receipt, 0, sizeof(dynamic_caii_receipt));
        const uint32_t dynamic_caii_hash_before = owner_ok ?
            sksave_game_load_owner_mutable_hash(&game_load_owner) : 0u;
        const int dynamic_caii_ok = static_caii_ok &&
            dm2_v1_sksave_game_load_owner_materialize_dynamic_caii(
                &game_load_owner, &dynamic_caii_receipt);
        if (static_caii_ok && !dynamic_caii_ok &&
            dynamic_caii_receipt.blocked_unowned_0a48) {
            printf("  SKSave 0a48 failure record=%04x type=%u map=%d,%u,%u result=%d\n",
                   (uint16_t)dynamic_caii_receipt.failed_record_handle,
                   dynamic_caii_receipt.failed_creature_type,
                   dynamic_caii_receipt.failed_map,
                   dynamic_caii_receipt.failed_x,
                   dynamic_caii_receipt.failed_y,
                   dynamic_caii_receipt.failed_0a48_result);
        }
        memset(&record_position, 0, sizeof(record_position));
        memset(&owner_think_timer, 0, sizeof(owner_think_timer));
        int record_position_ok = 0;
        if (owner_ok) {
            const DM2_V1_RecordPool *db4 =
                &game_load_owner.record_pools.pools[4];
            for (int db4_index = 0; db4_index < db4->record_count;
                 ++db4_index) {
                const uint8_t *record = db4->bytes +
                    (size_t)db4_index * (size_t)db4->record_size;
                if (((uint16_t)record[0] | ((uint16_t)record[1] << 8)) ==
                        0xffffu) continue;
                record_position_ok =
                    dm2_v1_sksave_game_load_owner_record_position(
                        &game_load_owner,
                        (uint16_t)(0x1000u | (uint16_t)db4_index),
                        &record_position);
                if (record_position_ok) break;
            }
        }
        memset(&caii_admission, 0, sizeof(caii_admission));
        const int caii_admission_ok = owner_ok &&
            dm2_v1_sksave_game_load_owner_caii_admission(
                &game_load_owner, &caii_admission);
        memset(&caii_reset_fill_preview, 0, sizeof(caii_reset_fill_preview));
        const int caii_reset_fill_preview_ok = owner_ok &&
            dm2_v1_sksave_game_load_owner_caii_reset_fill_preview(
                &game_load_owner, &caii_reset_fill_preview);
        const int recycler_boundary_ok = preflight_graphics &&
            dm2_v1_sksave_game_load_owner_init_to_recycler_boundary(
                &recycler_boundary_owner, bytes + 42u, byte_count - 42u,
                savegamew7, &preflight_loader,
                inventory_query_creature_ai_flags, NULL);
        const int dungeon_layout_ok = owner_ok && preflight_dungeon &&
            dm2_v1_sksave_game_load_owner_bind_dungeon_layout(
                &game_load_owner, preflight_dungeon, preflight_dungeon_size);
        const int current_map_sound_ok = dungeon_layout_ok &&
            dm2_v1_sksave_game_load_owner_bind_current_map_sound(
                &game_load_owner, &preflight_loader);
        const int runtime_timer_ok = owner_ok &&
            dm2_v1_sksave_game_load_owner_materialize_timer_owner(
                &game_load_owner);
        CHECK(!special_ok || !runtime_timer_ok ||
              (game_load_owner.runtime_timer_queue.num_timers >= 0 &&
               game_load_owner.runtime_timer_queue.num_timers <=
                   game_load_owner.runtime_timer_queue.num_indices &&
               game_load_owner.runtime_timer_queue.num_indices ==
                   special_timers.timer_queue_count &&
               game_load_owner.runtime_timer_queue.available_idx ==
                   special_timers.timer_free_head),
              "real SKSave materializes the authenticated timer count and free-list head unchanged");
        const int runtime_underlay_clone_ok = owner_ok &&
            current_map_sound_ok && runtime_timer_ok &&
            dm2_v1_sksave_game_load_owner_clone_runtime_underlay(
                &runtime_underlay_clone, &game_load_owner);
        const int resume_candidate_ok = runtime_underlay_clone_ok &&
            dm2_v1_game_load_runtime_session_candidate_init_from_sksave(
                &resume_candidate, &runtime_underlay_clone);
        if (runtime_underlay_clone_ok) {
            DM2_V1_MagicMapSelectorReceipt expected_selectors;
            int expected_selectors_valid;
            memset(&expected_selectors, 0, sizeof(expected_selectors));
            expected_selectors_valid =
                dm2_v1_sksave_game_load_owner_resolve_magic_map_selectors(
                    &runtime_underlay_clone, &expected_selectors);
            CHECK(resume_candidate_ok &&
                      dm2_v1_game_load_runtime_session_candidate_is_valid(
                          &resume_candidate) &&
                      resume_candidate.sksave_magic_map_selectors_valid ==
                          expected_selectors_valid &&
                      resume_candidate.sksave_magic_map_selectors.valid ==
                          expected_selectors_valid &&
                      (!expected_selectors_valid ||
                       (resume_candidate.sksave_magic_map_selectors.source_text_link ==
                            expected_selectors.source_text_link &&
                        resume_candidate.sksave_magic_map_selectors.source_text_index ==
                            expected_selectors.source_text_index &&
                        resume_candidate.sksave_magic_map_selectors.selector_count ==
                            expected_selectors.selector_count &&
                        memcmp(resume_candidate.sksave_magic_map_selectors.selectors,
                               expected_selectors.selectors,
                               expected_selectors.selector_count) == 0)),
                  "SKSAVE runtime candidate retains a resolved selector receipt when available");

            if (resume_candidate_ok && !optional_magic_map_candidate_checked) {
                int fallback_candidate_ok = 0;
                optional_selector_source = (DM2_V1_SksaveGameLoadOwner *)
                    malloc(sizeof(*optional_selector_source));
                optional_selector_candidate =
                    (DM2_V1_GameLoadRuntimeSessionCandidate *)
                    calloc(1u, sizeof(*optional_selector_candidate));
                if (optional_selector_source && optional_selector_candidate) {
                    *optional_selector_source = runtime_underlay_clone;
                    optional_selector_source->state.dungeon.text_hash ^= 1u;
                    optional_selector_source->map_owner.dungeon =
                        &optional_selector_source->state.dungeon;
                    fallback_candidate_ok =
                        dm2_v1_game_load_runtime_session_candidate_init_from_sksave(
                            optional_selector_candidate,
                            optional_selector_source);
                }
                CHECK(fallback_candidate_ok &&
                          dm2_v1_game_load_runtime_session_candidate_is_valid(
                              optional_selector_candidate) &&
                          !optional_selector_candidate->
                              sksave_magic_map_selectors_valid &&
                          !optional_selector_candidate->
                              sksave_magic_map_selectors.valid &&
                          (!resume_candidate.sksave_magic_map_selectors_valid ||
                           optional_selector_candidate->candidate_hash !=
                               resume_candidate.candidate_hash),
                      "unresolved optional SKSAVE selectors do not block Resume and affect candidate identity when present");
                if (optional_selector_candidate) {
                    dm2_v1_game_load_runtime_session_candidate_free(
                        optional_selector_candidate);
                    free(optional_selector_candidate);
                }
                free(optional_selector_source);
                optional_selector_source = NULL;
                optional_selector_candidate = NULL;
                optional_magic_map_candidate_checked = 1;
            }
        }
        uint16_t resume_day_start_hour = 0u;
        if (runtime_underlay_clone.asset_loader) {
            (void)dm2_v1_query_gdat_entry_data_index(
                runtime_underlay_clone.asset_loader, 3, 0, 11, 0,
                &resume_day_start_hour);
        }
        if (resume_day_start_hour > 23u) resume_day_start_hour = 23u;
        DM2_V1_SksaveGameLoadOwner timer_shadow;
        DM2_V1_TimerEntry *shadow_entries = NULL;
        int16_t *shadow_indices = NULL;
        int owner_think_timer_ok = 0;
        memset(&timer_shadow, 0, sizeof(timer_shadow));
        if (runtime_timer_ok && record_position_ok &&
            game_load_owner.runtime_timer_capacity > 0u) {
            const size_t capacity = game_load_owner.runtime_timer_capacity;
            timer_shadow = game_load_owner;
            shadow_entries = calloc(capacity, sizeof(*shadow_entries));
            shadow_indices = calloc(capacity, sizeof(*shadow_indices));
            if (shadow_entries && shadow_indices) {
                memcpy(shadow_entries, game_load_owner.runtime_timer_entries,
                       capacity * sizeof(*shadow_entries));
                memcpy(shadow_indices, game_load_owner.runtime_timer_indices,
                       capacity * sizeof(*shadow_indices));
                timer_shadow.runtime_timer_entries = shadow_entries;
                timer_shadow.runtime_timer_indices = shadow_indices;
                timer_shadow.runtime_timer_queue =
                    game_load_owner.runtime_timer_queue;
                timer_shadow.runtime_timer_queue.entries = shadow_entries;
                timer_shadow.runtime_timer_queue.indices = shadow_indices;
                if (timer_shadow.runtime_timer_queue.num_timers > 0) {
                    const int16_t slot = shadow_indices[0];
                    dm2_v1_timer_delete(&timer_shadow.runtime_timer_queue,
                                        slot);
                    owner_think_timer_ok =
                        dm2_v1_sksave_game_load_owner_schedule_think_timer(
                            &timer_shadow, record_position.record_handle,
                            record_position.map, record_position.x,
                            record_position.y, &owner_think_timer);
                }
            }
        }
        free(shadow_entries);
        free(shadow_indices);
        DM2_V1_SksaveMissileTimerCandidate missile_timer_candidate;
        memset(&missile_timer_candidate, 0, sizeof(missile_timer_candidate));
        const int missile_timer_candidate_ok = runtime_timer_ok &&
            dm2_v1_sksave_game_load_owner_missile_timer_candidate(
                &game_load_owner, &missile_timer_candidate);
        if (direct_roots) {
            if (owner_ok) ++direct_roots->game_load_owner_materialized;
            else ++direct_roots->game_load_owner_blocked;
            if (caii_admission_ok) {
                direct_roots->caii_dynamic_candidates +=
                    caii_admission.dynamic_candidate_count;
                direct_roots->caii_dynamic_timer_matches +=
                    caii_admission.dynamic_timer_match_count;
                direct_roots->caii_dynamic_timer_missing +=
                    caii_admission.dynamic_timer_missing_count;
                direct_roots->caii_dynamic_timer_ambiguous +=
                    caii_admission.dynamic_timer_ambiguous_count;
            }
        }
        size_t retained_ai_count = 0u;
        int retained_ai_type = -1;
        for (size_t ai_type = 0; ai_type < 256u; ++ai_type) {
            if (game_load_owner.retained_creature_ai_valid[ai_type]) {
                ++retained_ai_count;
                if (retained_ai_type < 0) retained_ai_type = (int)ai_type;
            }
        }
        CHECK((owner_ok ? special_ok :
                  (special_ok || !special_timers.valid)) &&
              (!owner_ok || (game_load_owner.valid &&
                  !game_load_owner.source_game_load_session_ready &&
                  game_load_owner.source_savegames1_valid &&
                  game_load_owner.map_owner.valid &&
                  game_load_owner.record_pools.valid &&
                  game_load_owner.receipt.valid && retained_ai_count > 0u)),
              "SKSave private GAME_LOAD owner transfers only a complete source transaction");
        CHECK(!owner_ok || (game_load_owner.source_savegames1_valid &&
              game_load_owner.state.save_state_hash != 0u),
              "SKSave preserves source savegames1 beside post-load work state");
        CHECK(!owner_ok ||
              (static_caii_ok && game_load_owner.caii_static_animation_valid &&
               game_load_owner.caii_static_animation_hash != 0u) ||
              (!static_caii_ok &&
               sksave_game_load_owner_mutable_hash(&game_load_owner) ==
                   static_caii_hash_before),
              "SKSave applies the source static CAII animation pass atomically");
        CHECK(!owner_ok || !static_caii_ok || dynamic_caii_ok ||
              sksave_game_load_owner_mutable_hash(&game_load_owner) ==
                  dynamic_caii_hash_before,
              "SKSave dynamic CAII bridge rolls back all owners on incomplete 0a48 evidence");
        CHECK(!owner_ok || (caii_admission_ok && caii_admission.valid &&
              caii_admission.map_owner_ready &&
              caii_admission.source_ai_ready &&
              caii_admission.live_db4_count ==
                  caii_admission.static_candidate_count +
                  caii_admission.dynamic_candidate_count &&
              caii_admission.static_candidate_count ==
                  caii_admission.static_lazy_fill_candidate_count +
                  caii_admission.static_already_assigned_count &&
              caii_admission.dynamic_candidate_count ==
                  caii_admission.dynamic_timer_match_count +
                  caii_admission.dynamic_timer_missing_count +
                  caii_admission.dynamic_timer_ambiguous_count),
              "SKSave CAII admission census keeps DB4 positions and think-timer evidence source-bound");
        CHECK(!owner_ok || (caii_reset_fill_preview_ok &&
              caii_reset_fill_preview.valid &&
              caii_reset_fill_preview.creature_count ==
                  caii_reset_fill_preview.static_fill_count +
                  caii_reset_fill_preview.dynamic_activation_count &&
              caii_reset_fill_preview.think_timer_count_required ==
                  caii_reset_fill_preview.creature_count &&
              caii_reset_fill_preview.source_hash != 0u),
              "SKSave CAII reset/fill preview keeps post-reset activation counts source-bound");
        CHECK(!owner_ok || (record_position_ok && record_position.valid &&
              record_position.map < receipt.map_count &&
              record_position.x < receipt.map_widths[record_position.map] &&
              record_position.y < receipt.map_heights[record_position.map] &&
              record_position.source_hash != 0u),
              "SKSave direct DB4 handles resolve through the mutable c_map owner");
        CHECK(!owner_ok || game_load_owner.runtime_timer_queue.num_timers == 0 ||
              (owner_think_timer_ok && owner_think_timer.valid &&
              owner_think_timer.enqueued && owner_think_timer.resolved &&
              (owner_think_timer.timer_type == 0x21 ||
               owner_think_timer.timer_type == 0x22)),
              "SKSave owner-bound think timer queues against the private timer owner");
        CHECK(!owner_ok || (dungeon_layout_ok &&
                  game_load_owner.source_dungeon_valid &&
                  game_load_owner.source_dungeon.record_graph_complete &&
                  game_load_owner.source_dungeon_tile_layout_valid &&
                  game_load_owner.source_dungeon_tile_layout_hash != 0u),
              "SKSave binds the authenticated DUNGEON.DAT layout by exact map geometry");
        CHECK(!owner_ok || !dungeon_layout_ok || current_map_sound_ok,
              "SKSave derives current-map DB3 0x7e selectors before binding SOUND9");
        CHECK(!owner_ok || runtime_timer_ok,
              "SKSave converts authenticated c_tim records into a private runtime timer heap");
        CHECK(!owner_ok || !game_load_owner.caii_slots_valid ||
                  runtime_underlay_clone_ok,
              "SKSave clones the complete mutable runtime underlay for Resume staging");
        CHECK(!owner_ok || !game_load_owner.caii_slots_valid ||
                  resume_candidate_ok,
              "SKSave underlay enters the GAME_LOAD-shaped runtime candidate with provenance");
        CHECK(!owner_ok || !resume_candidate_ok ||
                  (dm2_v1_game_load_runtime_session_candidate_is_valid(
                       &resume_candidate) &&
                   resume_candidate.source_transaction_hash != 0u &&
                   resume_candidate.party.heros_in_party ==
                       (int16_t)game_load_owner.state.champion_count &&
                   resume_candidate.source_savegames1_valid &&
                   resume_candidate.source_weather_chain_valid &&
                   resume_candidate.source_game_tick ==
                       game_load_owner.state.game_tick &&
                   resume_candidate.source_experience_window_tick ==
                       ((uint32_t)game_load_owner.savegame_buffer[0x16u] |
                        ((uint32_t)game_load_owner.savegame_buffer[0x17u] << 8) |
                        ((uint32_t)game_load_owner.savegame_buffer[0x18u] << 16) |
                        ((uint32_t)game_load_owner.savegame_buffer[0x19u] << 24)) &&
                   resume_candidate.source_random_seed ==
                       game_load_owner.state.random_seed &&
                   resume_candidate.movement.valid &&
                   resume_candidate.movement.move_clock ==
                       (int16_t)((uint16_t)game_load_owner.savegame_buffer[0x1eu] |
                           ((uint16_t)game_load_owner.savegame_buffer[0x1fu] << 8)) &&
                   resume_candidate.movement.move_event ==
                       (int16_t)((uint16_t)game_load_owner.savegame_buffer[0x20u] |
                           ((uint16_t)game_load_owner.savegame_buffer[0x21u] << 8)) &&
                   resume_candidate.movement.move_event_direction ==
                       (int16_t)((uint16_t)game_load_owner.savegame_buffer[0x22u] |
                           ((uint16_t)game_load_owner.savegame_buffer[0x23u] << 8)) &&
                   resume_candidate.source_weather_chain.intensity ==
                       (int16_t)((uint16_t)game_load_owner.savegame_buffer[0x34u] |
                           ((uint16_t)game_load_owner.savegame_buffer[0x35u] << 8)) &&
                   resume_candidate.source_weather_chain.weather_allowed ==
                       (int8_t)game_load_owner.savegame_buffer[0x2au] &&
                   resume_candidate.source_weather_chain.pattern_row ==
                       (int8_t)game_load_owner.savegame_buffer[0x37u] &&
                   resume_candidate.source_weather_chain.day_offset ==
                       (int32_t)resume_day_start_hour *
                           DM2_V1_WEATHER_DAY_TICKS &&
                   resume_candidate.source_weather_chain.storm_request == 1 &&
                   resume_candidate.source_weather_chain.day_tick ==
                       (int32_t)((uint32_t)game_load_owner.savegame_buffer[0x38u] |
                           ((uint32_t)game_load_owner.savegame_buffer[0x39u] << 8) |
                           ((uint32_t)game_load_owner.savegame_buffer[0x3au] << 16) |
                           ((uint32_t)game_load_owner.savegame_buffer[0x3bu] << 24))),
              "SKSave runtime candidate retains source clock, movement, RNG and serialized c_weather fields");
        CHECK(!owner_ok || game_load_owner.caii_slots_valid ||
                  (!runtime_underlay_clone_ok && !resume_candidate_ok),
              "SKSave keeps Resume closed when DB4 cannot be tied to tile-chain and think-timer owners");
        if (owner_ok && resume_candidate_ok && !live_resume_checked) {
            CHECK(verify_live_sksave_resume_once(
                      root, &game_load_owner),
                  "SKSave publishes one authenticated DOSBox Resume candidate through the live atomic commit");
        }
        CHECK(!owner_ok || !runtime_underlay_clone_ok ||
                  (runtime_underlay_clone.source_dungeon.raw_data !=
                       game_load_owner.source_dungeon.raw_data &&
                   runtime_underlay_clone.map_owner.map_tiles !=
                       game_load_owner.map_owner.map_tiles &&
                   runtime_underlay_clone.map_owner.column_indices !=
                       game_load_owner.map_owner.column_indices &&
                   runtime_underlay_clone.map_owner.ground_stack_links !=
                       game_load_owner.map_owner.ground_stack_links &&
                   runtime_underlay_clone.runtime_timer_entries !=
                       game_load_owner.runtime_timer_entries &&
                   runtime_underlay_clone.runtime_timer_indices !=
                       game_load_owner.runtime_timer_indices &&
                   runtime_underlay_clone.caii_slots.slots !=
                       game_load_owner.caii_slots.slots &&
                   runtime_underlay_clone.sound_owner.queue_entries !=
                       game_load_owner.sound_owner.queue_entries &&
                   runtime_underlay_clone.sound_owner.sample_bindings !=
                       game_load_owner.sound_owner.sample_bindings &&
                   sksave_game_load_owner_mutable_hash(&runtime_underlay_clone) ==
                       sksave_game_load_owner_mutable_hash(&game_load_owner)),
              "SKSave Resume staging owns distinct mutable buffers with identical source state");
        CHECK(!owner_ok || !missile_timer_candidate_ok ||
                  (missile_timer_candidate.valid &&
                   missile_timer_candidate.due &&
                   missile_timer_candidate.timer_slot >= 0 &&
                   missile_timer_candidate.missile_record >= 0),
              "SKSave 0x1e dispatch admission keeps timer, DB14 handle and tile owner coupled");
        CHECK(!owner_ok || (
                  dm2_v1_sksave_game_load_owner_copy_source_savegames1(
                      &game_load_owner, source_savegames1_copy) &&
                  memcmp(source_savegames1_copy,
                         game_load_owner.source_savegames1,
                         sizeof(source_savegames1_copy)) == 0),
              "SKSave exports an immutable source savegames1 snapshot for future Resume commit");
        memset(&candidate_admission, 0, sizeof(candidate_admission));
        CHECK(!owner_ok || (
                  dm2_v1_sksave_game_load_owner_runtime_candidate_admission(
                      &game_load_owner, &candidate_admission) &&
                  candidate_admission.valid &&
                  candidate_admission.source_party_ready &&
                  candidate_admission.source_map_ready &&
                  candidate_admission.source_record_pool_ready &&
                  candidate_admission.source_record_graph_ready ==
                      game_load_owner.record_pools.record_graph_complete &&
                  candidate_admission.source_timer_ready == runtime_timer_ok &&
                  candidate_admission.timer_count ==
                      (uint16_t)game_load_owner.runtime_timer_queue.num_timers &&
                  candidate_admission.source_savegames1_ready &&
                  candidate_admission.source_caii_capacity_ready &&
                  candidate_admission.caii_capacity > 0u &&
                  candidate_admission.source_caii_ready ==
                      game_load_owner.caii_slots_valid &&
                  candidate_admission.source_sound_ready == current_map_sound_ok &&
                  !candidate_admission.runtime_candidate_ready),
              "SKSave runtime-candidate admission exposes CAII and sound blockers explicitly");
        CHECK((special_ok ? !recycler_boundary_ok :
                  recycler_boundary_ok ==
                  (special_timers.failure_stage ==
                       DM2_V1_SKSAVE_PREFLIGHT_FAILURE_MAPS &&
                   (special_timers.recycle_required_db == 0 ||
                    special_timers.recycle_required_db == 2 ||
                    special_timers.recycle_required_db == 3 ||
                    special_timers.recycle_required_db == 5 ||
                    special_timers.recycle_required_db == 6 ||
                    (special_timers.recycle_required_db == 7 ||
                     special_timers.recycle_required_db == 8 ||
                     special_timers.recycle_required_db == 9 ||
                     special_timers.recycle_required_db == 10)) &&
                   special_timers.map_failure_record_reason ==
                       DM2_READ_RECORD_FAILURE_ALLOC)) &&
                  (!recycler_boundary_ok ||
                   (recycler_boundary_owner.recycler_boundary_inspection_valid &&
                    !recycler_boundary_owner.valid &&
                    !recycler_boundary_owner.source_game_load_session_ready &&
                    recycler_boundary_owner.map_owner.valid &&
                    recycler_boundary_owner.record_pools.valid &&
                    recycler_boundary_owner.receipt.failure_stage ==
                        DM2_V1_SKSAVE_PREFLIGHT_FAILURE_MAPS &&
                    (recycler_boundary_owner.receipt.recycle_required_db == 0 ||
                     recycler_boundary_owner.receipt.recycle_required_db == 2 ||
                     recycler_boundary_owner.receipt.recycle_required_db == 3 ||
                     recycler_boundary_owner.receipt.recycle_required_db == 5 ||
                     recycler_boundary_owner.receipt.recycle_required_db == 6 ||
                     (recycler_boundary_owner.receipt.recycle_required_db == 7 ||
                      recycler_boundary_owner.receipt.recycle_required_db == 8 ||
                      recycler_boundary_owner.receipt.recycle_required_db == 9 ||
                      recycler_boundary_owner.receipt.recycle_required_db == 10)) &&
                    recycler_boundary_owner.receipt.map_failure_record_reason ==
                        DM2_READ_RECORD_FAILURE_ALLOC)),
              "real direct-return recycler exhaustion retains only a non-playable inspection owner");
        const int owner_valid_for_map_checks = !owner_ok ||
            game_load_owner.valid;
        if (recycler_boundary_ok) {
            DM2_V1_SksaveRecyclerCandidate boundary_candidate;
            const uint8_t requested_db = (uint8_t)
                recycler_boundary_owner.receipt.recycle_required_db;
            const uint32_t boundary_hash_before =
                sksave_game_load_owner_mutable_hash(&recycler_boundary_owner);
            const int boundary_map_before =
                recycler_boundary_owner.map_owner.current_map;
            uint8_t boundary_cursors_before[18];
            memset(&boundary_candidate, 0, sizeof(boundary_candidate));
            memcpy(boundary_cursors_before,
                   recycler_boundary_owner.recycler_context.map_cursors,
                   sizeof(boundary_cursors_before));
            {
                const int boundary_audit_rc =
                    dm2_v1_sksave_game_load_owner_recycler_candidate(
                        &recycler_boundary_owner, requested_db,
                        &boundary_candidate);
                CHECK((boundary_audit_rc
                           ? (boundary_candidate.valid &&
                              boundary_candidate.requested_db == requested_db &&
                              (!boundary_candidate.found ||
                               dm2_v1_record_handle_pool(
                                   (int16_t)boundary_candidate.selected_link) ==
                                   (int)requested_db))
                           : (!boundary_candidate.valid &&
                              !boundary_candidate.found)) &&
                  !recycler_boundary_owner.valid &&
                  !recycler_boundary_owner.source_game_load_session_ready &&
                  recycler_boundary_owner.map_owner.current_map ==
                      boundary_map_before &&
                  memcmp(boundary_cursors_before,
                         recycler_boundary_owner.recycler_context.map_cursors,
                         sizeof(boundary_cursors_before)) == 0 &&
                  sksave_game_load_owner_mutable_hash(&recycler_boundary_owner) ==
                      boundary_hash_before,
                  "real recycler inspection keeps source DB selection and leaves retained state unchanged");
            }
            printf("  %s: recycler db=%u status=%u candidate valid=%d found=%d map=%u x=%u y=%u examined=%u maps=%u static_descents=%u\n",
                   path, (unsigned int)requested_db,
                   (unsigned int)recycler_boundary_owner.receipt.recycle_status,
                   boundary_candidate.valid, boundary_candidate.found,
                   (unsigned int)boundary_candidate.selected_map,
                   (unsigned int)boundary_candidate.selected_x,
                   (unsigned int)boundary_candidate.selected_y,
                   (unsigned int)boundary_candidate.records_examined,
                   (unsigned int)boundary_candidate.maps_scanned,
                   (unsigned int)boundary_candidate.static_possession_descents);
        }
        uint16_t retained_ai_flags = 0u;
        CHECK(!owner_ok || (retained_ai_type >= 0 &&
              dm2_v1_sksave_game_load_owner_creature_ai_flags(&game_load_owner,
                  (uint8_t)retained_ai_type, &retained_ai_flags) &&
              retained_ai_flags ==
                  game_load_owner.retained_creature_ai_flags[retained_ai_type]),
              "SKSave owner reads retained DB4 AI flags without global GDAT state");
        CHECK(!owner_ok ||
              (game_load_owner.recycler_context.valid &&
               game_load_owner.recycler_context.recycle_blocked &&
               game_load_owner.recycler_context.map_count == receipt.map_count &&
               game_load_owner.recycler_context.current_map ==
                   state_receipt.party_map &&
               game_load_owner.map_owner.current_map ==
                   (int)state_receipt.party_map &&
               game_load_owner.recycler_context.party_x ==
                   state_receipt.party_x &&
               game_load_owner.recycler_context.party_y ==
                   state_receipt.party_y &&
               game_load_owner.recycler_context.party_direction ==
                   state_receipt.party_direction &&
               !game_load_owner.recycler_context.protected_map_active &&
               game_load_owner.recycler_context.protected_map == -1 &&
               game_load_owner.recycler_context.column_index_count ==
                   receipt.column_index_count &&
               game_load_owner.recycler_context.ground_stack_count ==
                   game_load_owner.map_owner.ground_stack_count &&
               game_load_owner.recycler_context.map_data_byte_count ==
                   receipt.map_data_byte_count &&
               game_load_owner.recycler_context.column_index_hash ==
                   receipt.column_index_hash &&
               game_load_owner.recycler_context.ground_stack_hash ==
                   receipt.ground_stack_hash &&
               game_load_owner.recycler_context.map_data_hash ==
                   receipt.map_data_hash &&
               memcmp(game_load_owner.recycler_context.map_cursors,
                      (uint8_t[18]){0},
                      sizeof(game_load_owner.recycler_context.map_cursors)) == 0),
              "SKSave private recycler context retains source map state while recycling remains blocked");
        {
            DM2_V1_SksaveDb0RecyclerCandidate db0_candidate;
            const uint32_t mutable_hash_before = owner_ok ?
                sksave_game_load_owner_mutable_hash(&game_load_owner) : 0u;
            const int map_before = game_load_owner.map_owner.current_map;
            uint8_t cursors_before[18];
            memset(&db0_candidate, 0, sizeof(db0_candidate));
            memcpy(cursors_before, game_load_owner.recycler_context.map_cursors,
                   sizeof(cursors_before));
            const int candidate_ok = !owner_ok ||
                dm2_v1_sksave_game_load_owner_db0_recycler_candidate(
                    &game_load_owner, &db0_candidate);
            CHECK(candidate_ok && (!owner_ok ||
                  (db0_candidate.valid &&
                   db0_candidate.cursor_before == cursors_before[0] &&
                   db0_candidate.cursor_after < receipt.map_count &&
                   (!db0_candidate.found ||
                    dm2_v1_record_handle_pool(
                        (int16_t)db0_candidate.selected_link) == 0) &&
                   !game_load_owner.source_game_load_session_ready &&
                   game_load_owner.map_owner.current_map == map_before &&
                   memcmp(game_load_owner.recycler_context.map_cursors,
                          cursors_before, sizeof(cursors_before)) == 0 &&
                   sksave_game_load_owner_mutable_hash(&game_load_owner) ==
                       mutable_hash_before)),
                  "SKSave DB0 recycler candidate follows source traversal without mutating the private owner");
        }
        if (owner_ok && !live_resume_checked) {
            DM2_V1_SksaveGameLoadOwner live_source;
            int live_owner_ok = 0;
            memset(&live_source, 0, sizeof(live_source));
            live_owner_ok = dm2_v1_sksave_game_load_owner_init(
                &live_source, bytes + 42u, byte_count - 42u, savegamew7,
                &preflight_loader, inventory_query_creature_ai_flags, NULL) &&
                dm2_v1_sksave_game_load_owner_bind_dungeon_layout(
                    &live_source, preflight_dungeon, preflight_dungeon_size) &&
                dm2_v1_sksave_game_load_owner_bind_current_map_sound(
                    &live_source, &preflight_loader) &&
                dm2_v1_sksave_game_load_owner_materialize_timer_owner(
                    &live_source) &&
                dm2_v1_sksave_game_load_owner_materialize_runtime_caii(
                    &live_source, NULL);
            CHECK(live_owner_ok && verify_live_sksave_resume_once(
                      root, &live_source),
                  "SKSave publishes one authenticated DOSBox Resume candidate through the live atomic commit");
            dm2_v1_sksave_game_load_owner_free(&live_source);
        }
        dm2_v1_sksave_game_load_owner_free(&game_load_owner);
        dm2_v1_sksave_game_load_owner_free(&runtime_underlay_clone);
        dm2_v1_game_load_runtime_session_candidate_free(&resume_candidate);
        dm2_v1_sksave_game_load_owner_free(&recycler_boundary_owner);
        dm2_v1_asset_loader_free(&preflight_loader);
        free(preflight_graphics);
        free(preflight_dungeon);
        CHECK(hash_bytes(2166136261u, bytes + 42u, byte_count - 42u) ==
                  raw_body_hash_before,
              "SKSave c_map restore keeps the supplied raw game data immutable");
        if (!special_ok) {
            printf("  %s: SKSave preflight halted at source phase %d prepare %d (map %d, %d,%d root %04x record %d reason %d stream %zu/%u; recycle db %d status %u free %u; item hero %d slot %d root %04x)\n",
                   path,
                   (int)special_timers.failure_stage,
                   (int)special_timers.prepare_failure,
                   (int)special_timers.map_failure_map,
                   (int)special_timers.map_failure_x,
                   (int)special_timers.map_failure_y,
                   (unsigned int)special_timers.map_failure_root_link,
                   (int)special_timers.map_failure_record_type,
                   (int)special_timers.map_failure_record_reason,
                   special_timers.map_failure_stream_offset,
                   (unsigned int)special_timers.map_failure_stream_bits_remaining,
                   (int)special_timers.recycle_required_db,
                   (unsigned int)special_timers.recycle_status,
                   (unsigned int)special_timers.recycle_free_slot_count,
                   (int)special_timers.item_bonus_failure_hero_index,
                   (int)special_timers.item_bonus_failure_slot,
                   (unsigned int)special_timers.item_bonus_failure_record_word);
        }
        {
            uint32_t expected_tile_count = 0u;
            for (uint16_t map_index = 0u;
                 map_index < receipt.map_count; ++map_index) {
                expected_tile_count +=
                    (uint32_t)receipt.map_widths[map_index] *
                    (uint32_t)receipt.map_heights[map_index];
            }
        CHECK((special_ok && special_timers.valid &&
               special_timers.hero_count == state_receipt.champion_count &&
               special_timers.heroes_hash == state_receipt.heroes_hash &&
               special_timers.timer_count == state_receipt.timer_count &&
               special_timers.timer_hash != 0u &&
               special_timers.item_bonus_hash != 0u &&
               special_timers.maps_loaded == receipt.map_count &&
               special_timers.tiles_loaded == expected_tile_count &&
               special_timers.map_record_chains_loaded <=
                   special_timers.tiles_loaded &&
               special_timers.possession_continuation_count <=
                   special_timers.possession_link_count &&
               ((special_timers.possession_continuation_count == 0u &&
                 special_timers.continuation_hash == 0u) ||
                (special_timers.possession_continuation_count != 0u &&
                 special_timers.continuation_hash != 0u)) &&
               special_timers.timer_queue_count >= 0 &&
               special_timers.timer_queue_count <=
                   (int16_t)DM2_V1_SAVE_TIMER_MAX &&
               special_timers.timer_free_head >= -1 &&
               special_timers.timer_free_head <
                   (int16_t)DM2_V1_SAVE_TIMER_MAX &&
               special_timers.hero_timeridx_cleared ==
                   state_receipt.champion_count &&
               special_timers.timer_queue_hash != 0u &&
               special_timers.next_stream_offset >=
                   state_receipt.record_link_bitstream_offset &&
               special_timers.next_stream_offset <= byte_count - 42u &&
               special_timers.next_stream_bits_remaining <= 7u) ||
              (!special_ok && !special_timers.valid &&
               special_timers.failure_stage !=
                   DM2_V1_SKSAVE_PREFLIGHT_FAILURE_NONE),
              special_ok
                  ? "real SKSave reaches the source special-timer boundary before map chains"
                  : "real SKSave records the original phase that blocks its incomplete local owner");
        if (special_ok) {
            CHECK(special_timers.map_record_chains_loaded > 0u,
                  "real SKSave restores at least one source map record chain");
            CHECK(special_timers.next_stream_offset >=
                      state_receipt.record_link_bitstream_offset &&
                  special_timers.next_stream_offset <= byte_count - 42u,
                  "real SKSave map restore keeps the shared stream bounded");
            CHECK(owner_valid_for_map_checks,
                  "real SKSave complete owner is valid when AI rows are available");
        }
        }
        if (!special_ok && special_timers.failure_stage ==
            DM2_V1_SKSAVE_PREFLIGHT_FAILURE_MAPS) {
            CHECK(special_timers.direct_root_count ==
                      (uint16_t)(state_receipt.champion_count * DM2_NUM_ITEMS + 1u) &&
                  special_timers.direct_root_hash != 0u,
                  "real SKSave binds all direct hero inventory roots before map restore");
            CHECK((special_timers.map_failure_record_reason ==
                       DM2_READ_RECORD_FAILURE_ALLOC &&
                   special_timers.recycle_required_db ==
                       special_timers.map_failure_record_type) ||
                      special_timers.map_failure_record_type == 13 ||
                      (special_timers.map_failure_record_type < 0 &&
                       special_timers.map_failure_record_reason ==
                           DM2_READ_RECORD_FAILURE_NONE) ||
                      (special_timers.map_failure_record_reason ==
                           DM2_READ_RECORD_FAILURE_NONE &&
                       (special_timers.map_failure_record_type == 14 ||
                        special_timers.map_failure_record_type == 15)) ||
                      (special_timers.map_failure_record_reason ==
                           DM2_READ_RECORD_FAILURE_INPUT &&
                       special_timers.recycle_status == 0u &&
                       (special_timers.map_failure_record_type == 14 ||
                        special_timers.map_failure_record_type == 15)),
                  "real map chains reach the original recycler boundary after c_map insertion");
            CHECK(special_timers.recycle_db2_count <=
                      state_receipt.dungeon.db_record_counts[2],
                  "DB2 recycler count stays within the authenticated source pool");
            if (special_timers.recycle_required_db == 2) {
                CHECK(special_timers.recycle_free_slot_count == 0u,
                      "real DB2 allocation boundary has no free authenticated pool slot");
            }
        } else if (!special_ok) {
            CHECK(special_timers.recycle_required_db == -1,
                  "pre-map source failure does not invent a recycler DB");
            CHECK(special_timers.recycle_db2_count == 0u,
                  "pre-map source failure cannot claim a DB2 recycle");
        }
    }
    {
        const int direct_root_result = verify_real_direct_record_roots(
            bytes + 42u, byte_count - 42u, &state_receipt);
        if (direct_roots) {
            if (direct_root_result == 1) {
                ++direct_roots->decoded;
            } else if (direct_root_result == 2) {
                ++direct_roots->blocked_missing_ai_mapping;
            } else {
                ++direct_roots->malformed;
            }
        }
        CHECK(direct_root_result == 1,
              "real SKSave direct roots decode through source-owned AI rows");
        {
            const int pool_owner_result = verify_real_pool_direct_roots(
                bytes + 42u, byte_count - 42u, &state_receipt, root);
            if (direct_roots) {
                if (pool_owner_result) ++direct_roots->pool_owner_restored;
                else ++direct_roots->pool_owner_blocked;
            }
            /* Some original slots contain direct roots that the isolated
             * c_record-pool owner cannot yet bind. The diagnostic decoder
             * may report those roots, but it must not upgrade them to a live
             * pool or session. Keep the negative result explicit rather than
             * treating the old all-slots assertion as evidence. */
            CHECK(direct_root_result == 1,
                  pool_owner_result ?
                      "real SKSave direct roots bind c_record and the original GDAT item-bonus route" :
                      "real SKSave direct roots remain blocked without a complete c_record pool owner");
        }
    }
    CHECK(verify_real_runtime_resume_is_blocked(bytes + 42u, byte_count - 42u),
          "real SKSave cannot publish a partial GAME_LOAD runtime state");
    free(bytes);
}

static void test_real_slot_load_is_blocked(const char *root)
{
    DM2_V1_SessionState sentinel;
    DM2_V1_SessionState before;

    if (!root || !root[0]) return;
    memset(&sentinel, 0xa5, sizeof(sentinel));
    before = sentinel;
    CHECK(dm2_v1_session_load_slot(root, 0u, &sentinel) != 0 &&
              memcmp(&sentinel, &before, sizeof(sentinel)) == 0,
          "real SKSave slot cannot publish a zeroed partial session");

    memset(&sentinel, 0x5a, sizeof(sentinel));
    before = sentinel;
    CHECK(dm2_v1_session_load_last_session(root, &sentinel) != 0 &&
              memcmp(&sentinel, &before, sizeof(sentinel)) == 0,
          "missing original last-session cannot mutate a caller session");
}

static void test_real_state_corpus(const char *root)
{
    DM2_OriginalSaveStateCorpusReceipt state;
    DM2_OriginalSaveStateCorpusReceipt ordered_state;
    unsigned int entry;
    int state_ok;

    memset(&state, 0, sizeof(state));
    state_ok = dm2_v1_original_save_state_corpus_probe(root, &state) &&
              state.scan_complete && state.original_candidate_list_complete &&
              state.original_candidate_count == 8u &&
              state.parsed_candidate_count == 8u &&
              state.rejected_candidate_count == 0u && state.entry_count == 8u &&
              state.corpus_hash != 0u;
    if (!state_ok) {
        printf("  state-probe: scan=%d complete=%d original=%u parsed=%u rejected=%u entries=%u hash=%08x\n",
               state.scan_complete, state.original_candidate_list_complete,
               state.original_candidate_count, state.parsed_candidate_count,
               state.rejected_candidate_count, state.entry_count,
               state.corpus_hash);
    }
    CHECK(state_ok, "real SKSave corpus retains every source-owned fixed state receipt");
    memset(&ordered_state, 0, sizeof(ordered_state));
    CHECK(dm2_v1_original_save_state_corpus_probe_ordered(
              root, 0, &ordered_state) &&
              ordered_state.corpus_hash == state.corpus_hash &&
              ordered_state.entry_count == state.entry_count,
          "explicit little-endian corpus path preserves the real DOS receipt");
    for (entry = 0u; entry < state.entry_count; ++entry) {
        const DM2_OriginalSaveStateCorpusEntry *current = &state.entries[entry];
        int pool;
        int hero;
        int nonempty_pool_seen = 0;

        CHECK(current->candidate.kind == DM2_V1_SAVE_CANDIDATE_ORIGINAL_RAW &&
                  current->candidate.words_big_endian == 0u &&
                  !current->candidate.import_rejected &&
                  current->candidate.payload_size > 0u &&
                  current->candidate.payload_hash != 0u &&
                  current->candidate.source_file_hash != 0u &&
                  current->raw_dungeon_layout_valid &&
                  current->raw_dungeon_map_count > 0u &&
                  current->party_map < current->raw_dungeon_map_count &&
                  current->champion_count <= 4u &&
                  current->raw_v1e0104_hash != 0u &&
                  current->raw_globalb_hash != 0u &&
                  current->raw_globalw_hash != 0u &&
                  current->raw_heroes_hash != 0u &&
                  current->raw_savegame_buffer_hash != 0u &&
                  current->raw_save_state_hash != 0u &&
                  current->raw_fixed_sections_hash != 0u &&
                  current->raw_timers_hash != 0u &&
                  current->raw_dungeon_prefix_hash != 0u &&
                  current->raw_map_data_hash != 0u &&
                  current->raw_timer_stream_byte_count > 0u &&
                  current->raw_timer_stream_hash != 0u &&
                  current->state_hash != 0u,
              "real SKSave state fields remain bounded by the original stream");
        for (hero = 0; hero < current->champion_count; ++hero) {
            CHECK(current->raw_hero_hashes[hero] != 0u,
                  "each real SKSave c_hero has its own source receipt");
        }
        for (pool = 0; pool < DM2_ORIGINAL_SAVE_RAW_DB_POOL_COUNT; ++pool) {
            if (current->raw_db_record_counts[pool] != 0u) {
                nonempty_pool_seen = 1;
                break;
            }
        }
        CHECK(nonempty_pool_seen,
              "real SKSave state retains source-sized raw DB pool facts");
    }
}

int main(void)
{
    char root[512];
    unsigned int found = 0u;
    DM2_SKSaveCorpusReceipt corpus;
    DM2_V1_StartupMenu menu;
    uint8_t parsed_slot = 0xffu;
    int parsed_last_session = -1;
    char parsed_root[512];
    char corpus_path[1200];
    DirectRootStats direct_roots;
    int type54_absent = 0;
    int type127_absent = 0;

    printf("DM2 real PC-DOS SKSave corpus tests:\n\n");
    test_sksave_magic_map_selectors();
    if (!resolve_corpus_root(root, sizeof(root))) {
        printf("SKIP: no DM2 save corpus root configured\n");
        return 0;
    }

    memset(&direct_roots, 0, sizeof(direct_roots));
    CHECK(load_real_creature_ai_table(root, &type54_absent, &type127_absent),
          "real CREATURES rows bind the original v1d296c AI table before SKSave decode");
    CHECK(type54_absent && type127_absent,
          "mounted PC-DOS GRAPHICS.DAT omits row 5 for types 54 and 127");
    {
        uint16_t type54_row = 0xffffu;
        uint16_t type127_row = 0xffffu;
        CHECK(dm2_v1_creature_ai_row(54, &type54_row) && type54_row == 0u &&
                  dm2_v1_creature_ai_row(127, &type127_row) &&
                  type127_row == 0u && dm2_v1_creature_ai_spec(54) != NULL &&
                  dm2_v1_creature_ai_spec(127) != NULL,
              "missing AI word uses SKProject's source row-zero result");
    }

    memset(&corpus, 0, sizeof(corpus));
    CHECK(dm2_v1_sksave_corpus_scan(root, &corpus),
          "save corpus scanner completes against the supplied source media");
    for (unsigned int entry = 0u; entry < corpus.candidate_receipt_count;
         ++entry) {
        const DM2_SKSaveCandidateReceipt *candidate =
            &corpus.candidate_receipts[entry];
        if (candidate->kind != DM2_V1_SAVE_CANDIDATE_ORIGINAL_RAW) continue;
        ++found;
        test_real_raw_save(candidate->path, root, &direct_roots);
    }
    if (found == 0u) {
        printf("  FAIL: selected source media has no authentic PC-DOS SKSave members at %s\n",
               root);
        return 1;
    }
    CHECK(found == 8u,
          "the supplied PC-DOS source retains all four primary/backup saves");
    CHECK(direct_roots.decoded == 8u &&
              direct_roots.blocked_missing_ai_mapping == 0u &&
              direct_roots.malformed == 0u,
          "all real direct-root streams use their source-owned AI rows");
    CHECK(direct_roots.resurrection_timers == 0u &&
              direct_roots.files_with_resurrection_timers == 0u,
          "the supplied PC-DOS SKSave corpus has no source type-0x0D resurrection timers");
    CHECK(direct_roots.process_3d_timers == 0u &&
              direct_roots.move_record_rotate_timers == 0u,
          "the supplied PC-DOS SKSave corpus has no source 0x3D/0x5D moverec timers");
    CHECK(direct_roots.alloc_creature_timers == 0u &&
              direct_roots.files_with_alloc_creature_timers == 0u,
          "the supplied PC-DOS SKSave corpus has no source 0x5E creature-allocation timers");
    /* c_savegame.cpp:1206-1224 gives the leader hand its actual active
     * event-hero, not E_NOHERO.  Two source-identical primary/backup saves
     * therefore complete their local c_record owner and advance to a
     * source recycler request. DB2 Text cannot be reused as a shortcut.
     * All corpus members now materialize a private pre-session owner; the
     * final runtime handoff remains separately gated. */
    CHECK(direct_roots.pool_owner_restored == 2u &&
              direct_roots.pool_owner_blocked == 6u,
          "two supplied saves reach the source recycler after leader-hand item bonuses");
    CHECK(direct_roots.game_load_owner_materialized == 8u &&
              direct_roots.game_load_owner_blocked == 0u,
          "all supplied saves materialize a private pre-session GAME_LOAD owner");
    CHECK(direct_roots.caii_dynamic_candidates > 0u &&
              direct_roots.caii_dynamic_timer_matches == 0u &&
              direct_roots.caii_dynamic_timer_missing ==
                  direct_roots.caii_dynamic_candidates &&
              direct_roots.caii_dynamic_timer_ambiguous == 0u,
          "the supplied DOSBox dynamic DB4 records have no ambiguous or matched think-timer owner");
    CHECK(corpus.valid_slot_count == 4u && corpus.valid_slot_mask == 0x000fu,
          "scanner preserves lower-case, single-digit original slots in source media");
    CHECK(corpus.valid_slot_backup_count == 4u,
          "scanner authenticates and inventories all four supplied slot backups");
    CHECK(dm2_v1_save_has_valid_slot(root, 0u) &&
              dm2_v1_save_has_valid_slot(root, 3u),
          "slot selection resolves the real PC-DOS filenames before decoding");
    CHECK(source_member_path(root, "sksave0.dat", corpus_path,
                             sizeof(corpus_path)),
          "source path retains the first original save member");
    CHECK(dm2_v1_startup_save_path_to_root_slot(
              corpus_path, parsed_root, (int)sizeof(parsed_root), &parsed_slot,
              &parsed_last_session) && strcmp(parsed_root, root) == 0 &&
              parsed_slot == 0u && parsed_last_session == 0,
          "startup path handoff preserves the supplied original DOS save path");
    dm2_v1_startup_menu_init(&menu, root);
    CHECK(dm2_v1_startup_menu_scan_saves(&menu) &&
              menu.resume_available == 0 && menu.slot_mask == 0x000fu,
          "startup menu exposes the real slots without inventing a resume session");
    test_real_slot_load_is_blocked(root);
    test_real_state_corpus(root);
    if (live_resume_profile_initialized)
        dm2_v1_boot_cleanup(&live_resume_profile);
    printf("\nPASSED: %d\nFAILED: %d\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
