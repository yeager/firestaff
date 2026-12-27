/*
 * test_dm2_v1_m11_startup_profile_gate.c -- DM2 V1 startup/profile M11 gate.
 *
 * Skip-safe real-data gate. Without local hash-verified DM2 data it exits 0;
 * with verified data it proves that M11_GameView_Start reaches the intended
 * DM2 V1 runtime boundary without claiming full playability.
 *
 * Source-lock: SKULL.ASM T520 (party placement after load), T560
 * (DUNGEON.DAT load completion). Firestaff boundary under test:
 * dm2_v1_boot_enter_game() -> M11_GAME_SOURCE_DM2_BOOT.
 */

#include "dm1_v1_champion_status_layout_pc34_compat.h"
#include "dm1_v1_inventory_slot_placement_pc34_compat.h"
#include "dm1_v1_layout_zones_pc34_compat.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_boot_startup_view_model.h"
#include "dm2_v1_actuator_event_pc34_compat.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_door_mechanics.h"
#include "dm2_v1_creature_something_pc34_compat.h"
#include "dm2_v1_data_tables_pc34_compat.h"
#include "dm2_v1_game.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_item_ops_pc34_compat.h"
#include "dm2_v1_new_game.h"
#include "dm2_v1_save_load.h"
#include "dm2_v1_session_fixture.h"
#include "dm2_v1_pressure_plate.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_sound.h"
#include "dm2_v1_shop.h"
#include "dm2_v1_startup_layout.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_v1_startup_presentation.h"
#include "dm2_v1_tech_magic.h"
#include "dm2_v1_trigger.h"
#include "dm2_v2_runtime.h"
#include "fs_portable_compat.h"
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_RMDIR(path) _rmdir(path)
#define TEST_PATH_SEP "\\"
#else
#include <unistd.h>
#include <signal.h>
#define TEST_MKDIR(path) mkdir((path), 0700)
#define TEST_RMDIR(path) rmdir(path)
#define TEST_PATH_SEP "/"
#endif

static void alarm_handler(int sig) {
    (void)sig;
    const char msg[] = "\nTIMEOUT: DM2 startup profile gate test exceeded 20s (SDL blocked?)\n";
    (void)write(STDERR_FILENO, msg, sizeof(msg) - 1);
    /* A watchdog expiry is never a skipped test.  Returning success hid an
     * incomplete real-data gate from CTest and could promote a hung M11 path
     * as verified. */
    _exit(124);
}


unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

static int g_failures;

static uint32_t dm2_test_fnv1a(const uint8_t *bytes, size_t byte_count) {
    uint32_t hash = 2166136261u;
    size_t i;
    if (!bytes || byte_count == 0u) return 0u;
    for (i = 0u; i < byte_count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static uint16_t dm2_test_read_le16(const uint8_t *bytes)
{
    return (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
}

/* Independent oracle for the source-visible part of LOAD_LOCALLEVEL_DYN's
 * marked-square loop.  SKProject SKULLWIN/c_loadlevel.cpp:538-626 writes
 * its three 0xfa-byte scratch arrays and appends DB3/0x7e selectors while
 * scanning the authenticated map chains in order.  Keep the test separate
 * from the owner implementation so a self-consistent traversal cannot hide
 * a wrong Text::w2 or Actuator::w2 bit extraction. */
static int dm2_test_local_dyn_record_effects_match_source(
    const DM2_V1_GameLoadRuntimeSessionCandidate *candidate)
{
    const DM2_V1_GameLoadLocalDynMapScan *scan;
    const DM2_V1_GameLoadLocalDynRecordEffects *effects;
    uint8_t creature[DM2_V1_LOADLEVEL_CREATURE_TABLE_SIZE] = {0};
    uint8_t wall_text[DM2_V1_LOADLEVEL_CREATURE_TABLE_SIZE] = {0};
    uint8_t floor_text[DM2_V1_LOADLEVEL_CREATURE_TABLE_SIZE] = {0};
    uint16_t expected_queue_count;
    uint16_t text_records = 0u;
    uint16_t text_marks = 0u;
    uint16_t creature_marks = 0u;
    uint16_t mirror_selectors = 0u;
    uint16_t cross_map = 0u;

    if (!candidate || !candidate->local_dyn_prelude.valid ||
        !candidate->local_dyn_map_scan.valid ||
        !candidate->local_dyn_record_effects.valid) return 0;
    scan = &candidate->local_dyn_map_scan;
    effects = &candidate->local_dyn_record_effects;
    if (effects->map != candidate->current_map ||
        scan->map != candidate->current_map ||
        candidate->local_dyn_prelude.queue.count < 0 ||
        candidate->local_dyn_prelude.queue.count > DM2_V1_LOADLEVEL_MAX_DYN_ENTRIES) {
        return 0;
    }
    expected_queue_count = (uint16_t)candidate->local_dyn_prelude.queue.count;
    for (uint16_t i = 0u; i < scan->record_count; ++i) {
        const DM2_V1_GameLoadLocalDynRecordVisit *visit = &scan->records[i];
        const int raw = dm2_v1_dungeon_get_tile_raw(&candidate->dungeon,
            candidate->current_map, visit->x, visit->y);
        const uint8_t tile_class = (uint8_t)((unsigned int)raw >> 5);

        if (raw < 0 || (raw & 0x10) == 0) return 0;
        if (visit->type == 2u && (visit->word2 & 0x0006u) == 0x0002u) {
            const uint8_t text_class = (uint8_t)((visit->word2 >> 11) & 0x1fu);
            const uint8_t text_index = (uint8_t)((visit->word2 >> 3) & 0xffu);
            uint8_t *target = NULL;
            ++text_records;
            switch (text_class) {
            case 0: case 2:
            case 4: case 5: case 6: case 7: case 8:
            case 10: case 13:
            case 15: case 16: case 17:
                target = tile_class != 0u ? floor_text : wall_text;
                if (target[text_index] == 0u) ++text_marks;
                target[text_index] = 1u;
                break;
            case 19: case 21: case 22:
                if (creature[text_index] == 0u) ++creature_marks;
                creature[text_index] = 1u;
                break;
            default:
                break;
            }
        } else if (visit->type == 3u) {
            const uint8_t subtype = (uint8_t)(visit->word2 & 0x007fu);
            const uint8_t selector = (uint8_t)((visit->word2 >> 7) & 0xffu);

            if (subtype == 0x27u && tile_class == 5u) {
                ++cross_map;
            } else if (subtype == 0x2eu && tile_class == 0u) {
                if (creature[selector] == 0u) ++creature_marks;
                creature[selector] = 1u;
            } else if (subtype == 0x7eu) {
                const DM2_V1_DynLoadEntry *entry;
                if (expected_queue_count >= DM2_V1_LOADLEVEL_MAX_DYN_ENTRIES)
                    return 0;
                entry = &effects->selector_queue.entries[expected_queue_count++];
                if (entry->flags != 0 || entry->cat != 0x16u ||
                    entry->type != selector || entry->sub1 != 0xffu ||
                    entry->sub2 != 0xffu) return 0;
                ++mirror_selectors;
            }
        }
    }
    return cross_map == 0u &&
        effects->text_record_count == text_records &&
        effects->text_temp_mark_count == text_marks &&
        effects->creature_mark_count == creature_marks &&
        effects->mirror_selector_count == mirror_selectors &&
        effects->cross_map_actuator_count == cross_map &&
        effects->selector_queue.count == (int16_t)expected_queue_count &&
        memcmp(effects->creature_marks, creature, sizeof(creature)) == 0 &&
        memcmp(effects->wall_text_marks, wall_text, sizeof(wall_text)) == 0 &&
        memcmp(effects->floor_text_marks, floor_text, sizeof(floor_text)) == 0 &&
        effects->source_effect_hash != 0u;
}

/* c_hero.cpp::calc_player_weight must consume the same authenticated item
 * graph as New Game, including the recursive DB9 branch in c_item.cpp. The
 * selected DOS party provides the direct roots; a real DB9 possession chain
 * from the retained File_header pool covers the non-flat branch without a
 * fabricated item fixture. */
static int dm2_test_source_item_weights_match_party(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    int hero_index;
    int saw_root = 0;
    int saw_real_container_chain = 0;

    if (!owner || !owner->record_pools.valid || !owner->asset_loader ||
        !owner->asset_loader->loaded ||
        owner->selected_party.heros_in_party <= 0) {
        return 0;
    }
    for (hero_index = 0;
         hero_index < owner->selected_party.heros_in_party;
         ++hero_index) {
        int16_t total_weight = 0;
        int slot;

        for (slot = 0; slot < DM2_NUM_ITEMS; ++slot) {
            uint16_t item = (uint16_t)owner->selected_party.hero[hero_index]
                .item[slot];
            DM2_V1_SourceItemWeightReceipt receipt;

            if (item == 0xffffu) continue;
            if (!dm2_v1_query_source_item_weight(item, &owner->record_pools,
                                                 owner->asset_loader, &receipt) ||
                !receipt.valid || receipt.blocked ||
                receipt.root_object_id != item ||
                receipt.visited_object_count == 0u ||
                receipt.source_hash == 0u) {
                return 0;
            }
            total_weight = (int16_t)(total_weight +
                                     (int16_t)receipt.final_weight);
            saw_root = 1;
        }
        if (total_weight != owner->selected_party.hero[hero_index].weight ||
            (owner->selected_party.hero[hero_index].heroflag & 0x1000) == 0) {
            return 0;
        }
    }
    for (int index = 0;
         index < owner->record_pools.pools[9].record_count;
         ++index) {
        const uint16_t object_id = (uint16_t)(0x2400u | (uint16_t)index);
        const uint8_t *record = dm2_v1_record_pool_address(
            &owner->record_pools, (int16_t)object_id);
        DM2_V1_SourceItemWeightReceipt receipt;

        if (!record || (record[4] & 0x06u) != 0u ||
            dm2_test_read_le16(record + 2) == 0xfffeu) {
            continue;
        }
        if (!dm2_v1_query_source_item_weight(object_id, &owner->record_pools,
                                             owner->asset_loader, &receipt) ||
            !receipt.valid || receipt.blocked ||
            receipt.contained_object_count == 0u ||
            receipt.visited_object_count < 2u || receipt.source_hash == 0u) {
            return 0;
        }
        saw_real_container_chain = 1;
        break;
    }
    return saw_root && saw_real_container_chain;
}

/* The supported DOS member is hash-admitted before this test reaches M11.
 * Do not preserve a hand-copied map count or entrance pose here: derive both
 * from that member's File_header and map-0 Map_definitions bytes.  SKProject
 * SKWIN/DME.h File_header::nMaps/w8 and Map_definitions::w8; SkWinCore.cpp
 * READ_DUNGEON_STRUCTURE assigns w8 directly after map zero is current. */
static int dm2_test_dos_file_header_pose_matches_loaded(
    const DM2_V1_BootProfile *profile,
    const DM2_V1_DungeonData *dungeon)
{
    const uint8_t *raw;
    const uint8_t *map0;
    uint16_t start_pose;
    uint16_t map0_w8;
    int source_x;
    int source_y;
    int source_dir;
    int map0_width;
    int map0_height;

    if (!profile || !profile->assets_verified || !dungeon ||
        !dungeon->raw_data || dungeon->raw_size < 60 ||
        strcmp(profile->dungeon_md5,
               "6caccd7875009e82fe2e28e7f6d6adc0") != 0) {
        return 0;
    }
    raw = dungeon->raw_data;
    if (dm2_test_read_le16(raw + 2) != 0x3147u ||
        dm2_test_read_le16(raw + 4) != 44u) {
        return 0;
    }
    /* File_header is 44 bytes. Map-0 follows it; its relative map-data
     * offset is deliberately read rather than assumed by a fixture. */
    map0 = raw + 44;
    start_pose = dm2_test_read_le16(raw + 8);
    map0_w8 = dm2_test_read_le16(map0 + 8);
    source_x = (int)(start_pose & 0x1fu);
    source_y = (int)((start_pose >> 5) & 0x1fu);
    source_dir = (int)((start_pose >> 10) & 0x03u);
    map0_width = (int)((map0_w8 >> 6) & 0x1fu) + 1;
    map0_height = (int)((map0_w8 >> 11) & 0x1fu) + 1;

    return raw[4] == (uint8_t)dungeon->level_count &&
           dungeon->level_offsets[0] == (int)dm2_test_read_le16(map0) &&
           dungeon->level_widths[0] == map0_width &&
           dungeon->level_heights[0] == map0_height &&
           source_x >= 0 && source_x < map0_width &&
           source_y >= 0 && source_y < map0_height &&
           dungeon->initial_party_pose_valid &&
           dungeon->initial_party_x == source_x &&
           dungeon->initial_party_y == source_y &&
           dungeon->initial_party_dir == source_dir;
}

static int dm2_test_bytes_are_zero(const uint8_t *bytes, size_t byte_count)
{
    size_t index;
    if (!bytes || byte_count == 0u) return 0;
    for (index = 0u; index < byte_count; ++index) {
        if (bytes[index] != 0u) return 0;
    }
    return 1;
}

static int dm2_test_preselection_view_matches_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    static const struct {
        uint8_t view_square;
        int8_t forward;
        int8_t lateral;
    } expected[DM2_V1_GAME_LOAD_PRESELECTION_VIEW_CELL_COUNT] = {
        { DM2_SQ_D0C, 1,  0 }, { DM2_SQ_D1C, 2,  0 },
        { DM2_SQ_D2C, 3,  0 }, { DM2_SQ_D0L, 0, -1 },
        { DM2_SQ_D0R, 0,  1 }, { DM2_SQ_D1L, 1, -1 },
        { DM2_SQ_D1R, 1,  1 }, { DM2_SQ_D2L, 2, -1 },
        { DM2_SQ_D2R, 2,  1 }, { DM2_SQ_D3L, 4, -1 },
        { DM2_SQ_D3R, 4,  1 },
    };
    const DM2_V1_GameLoadPreselectionViewReceipt *view;
    int direction;
    int i;

    if (!owner || !owner->preselection_view.valid ||
        owner->preselection_view.map != owner->source_party_map ||
        owner->preselection_view.party_x != owner->source_party_x ||
        owner->preselection_view.party_y != owner->source_party_y ||
        owner->preselection_view.party_direction != owner->source_party_direction ||
        owner->preselection_view.cell_count !=
            DM2_V1_GAME_LOAD_PRESELECTION_VIEW_CELL_COUNT ||
        owner->preselection_view.source_view_hash == 0u) {
        return 0;
    }
    direction = owner->source_party_direction;
    view = &owner->preselection_view;
    for (i = 0; i < DM2_V1_GAME_LOAD_PRESELECTION_VIEW_CELL_COUNT; ++i) {
        const int x = (int)owner->source_party_x +
            dx[direction] * expected[i].forward -
            dy[direction] * expected[i].lateral;
        const int y = (int)owner->source_party_y +
            dy[direction] * expected[i].forward +
            dx[direction] * expected[i].lateral;
        const int raw = dm2_v1_dungeon_get_tile_raw(&owner->dungeon,
            owner->source_party_map, x, y);
        const int tile_class = dm2_v1_dungeon_get_square_type(&owner->dungeon,
            owner->source_party_map, x, y);
        const int type = tile_class < 0 ? -1 :
            dm2_v1_viewport_g1_tile_class_to_square_type((uint8_t)tile_class);
        const int root = dm2_v1_dungeon_get_first_thing(&owner->dungeon,
            owner->source_party_map, x, y);
        if (view->cells[i].view_square != expected[i].view_square ||
            view->cells[i].map_x != x || view->cells[i].map_y != y) {
            return 0;
        }
        if (raw < 0 || type < 0 || root < INT16_MIN || root > UINT16_MAX) {
            if (view->cells[i].source_available != 0u ||
                view->cells[i].raw_tile != 0u ||
                view->cells[i].square_type != 0u ||
                view->cells[i].ground_stack_root != 0u) return 0;
            continue;
        }
        if (view->cells[i].source_available != 1u ||
            view->cells[i].raw_tile != (uint16_t)raw ||
            view->cells[i].square_type != (uint8_t)type ||
            view->cells[i].ground_stack_root != (uint16_t)root) {
            return 0;
        }
    }
    return 1;
}

static int dm2_test_preselection_doors_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_G1RuntimeMapDoorReceipt expected;
    int i;

    if (!owner || !owner->preselection_map_doors.committed ||
        owner->preselection_map_doors.map != owner->source_party_map ||
        !dm2_v1_dungeon_materialize_file_header_runtime_map_doors(
            &owner->dungeon, owner->source_party_map, &expected) ||
        !expected.committed ||
        expected.door_root_count !=
            owner->preselection_map_doors.door_root_count ||
        expected.door_record_reads !=
            owner->preselection_map_doors.door_record_reads) {
        return 0;
    }
    for (i = 0; i < expected.door_root_count; ++i) {
        const DM2_V1_G1DirectDoorRoot *a = &expected.doors[i];
        const DM2_V1_G1DirectDoorRoot *b =
            &owner->preselection_map_doors.doors[i];
        if (memcmp(a, b, sizeof(*a)) != 0) return 0;
    }
    return 1;
}

static int dm2_test_preselection_objects_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_FileHeaderRuntimeObjectReceipt expected;
    int i;

    if (!owner || !owner->preselection_map_objects.committed ||
        owner->preselection_map_objects.map != owner->source_party_map ||
        !dm2_v1_dungeon_collect_file_header_runtime_map_objects(
            &owner->dungeon, owner->source_party_map, &expected) ||
        !expected.committed ||
        expected.object_record_count !=
            owner->preselection_map_objects.object_record_count ||
        expected.object_record_reads != expected.object_record_count ||
        expected.object_record_reads !=
            owner->preselection_map_objects.object_record_reads) {
        return 0;
    }
    for (i = 0; i < expected.object_record_count; ++i) {
        const DM2_V1_FileHeaderObjectRecord *a = &expected.objects[i];
        const DM2_V1_FileHeaderObjectRecord *b =
            &owner->preselection_map_objects.objects[i];
        if (memcmp(a, b, sizeof(*a)) != 0) return 0;
    }
    return 1;
}

static int dm2_test_preselection_texts_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_FileHeaderRuntimeTextReceipt expected;
    int i;

    if (!owner || !owner->preselection_map_texts.committed ||
        owner->preselection_map_texts.map != owner->source_party_map ||
        !dm2_v1_dungeon_materialize_file_header_runtime_map_texts(
            &owner->dungeon, owner->source_party_map, &expected) ||
        !expected.committed ||
        expected.text_record_count !=
            owner->preselection_map_texts.text_record_count ||
        expected.text_record_reads != expected.text_record_count ||
        expected.text_record_reads !=
            owner->preselection_map_texts.text_record_reads) {
        return 0;
    }
    for (i = 0; i < expected.text_record_count; ++i) {
        const DM2_V1_FileHeaderTextRecord *a = &expected.texts[i];
        const DM2_V1_FileHeaderTextRecord *b =
            &owner->preselection_map_texts.texts[i];
        if (memcmp(a, b, sizeof(*a)) != 0) return 0;
    }
    return 1;
}

static int dm2_test_preselection_teleporters_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_FileHeaderRuntimeTeleporterReceipt expected;
    int i;

    if (!owner || !owner->preselection_map_teleporters.committed ||
        owner->preselection_map_teleporters.map != owner->source_party_map ||
        !dm2_v1_dungeon_materialize_file_header_runtime_map_teleporters(
            &owner->dungeon, owner->source_party_map, &expected) ||
        !expected.committed ||
        expected.teleporter_root_count !=
            owner->preselection_map_teleporters.teleporter_root_count ||
        expected.teleporter_record_reads != expected.teleporter_root_count ||
        expected.teleporter_record_reads !=
            owner->preselection_map_teleporters.teleporter_record_reads) {
        return 0;
    }
    for (i = 0; i < expected.teleporter_root_count; ++i) {
        const DM2_V1_G1DirectTeleporterRoot *a = &expected.teleporters[i];
        const DM2_V1_G1DirectTeleporterRoot *b =
            &owner->preselection_map_teleporters.teleporters[i];
        if (memcmp(a, b, sizeof(*a)) != 0) return 0;
    }
    return 1;
}

static int dm2_test_preselection_actuators_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_G1RuntimeMapActuatorReceipt expected;
    int i;

    if (!owner || !owner->preselection_map_actuators.committed ||
        owner->preselection_map_actuators.map != owner->source_party_map ||
        !dm2_v1_dungeon_materialize_file_header_runtime_map_actuators(
            &owner->dungeon, owner->source_party_map, &expected) ||
        !expected.committed ||
        expected.actuator_root_count !=
            owner->preselection_map_actuators.actuator_root_count ||
        expected.actuator_record_reads != expected.actuator_root_count ||
        expected.actuator_record_reads !=
            owner->preselection_map_actuators.actuator_record_reads) {
        return 0;
    }
    for (i = 0; i < expected.actuator_root_count; ++i) {
        const DM2_V1_G1DirectActuatorRoot *a = &expected.actuators[i];
        const DM2_V1_G1DirectActuatorRoot *b =
            &owner->preselection_map_actuators.actuators[i];
        if (memcmp(a, b, sizeof(*a)) != 0) return 0;
    }
    return 1;
}

static int dm2_test_preselection_creatures_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_FileHeaderRuntimeCreatureReceipt expected;
    int i;

    if (!owner || !owner->preselection_map_creatures.committed ||
        owner->preselection_map_creatures.map != owner->source_party_map ||
        !dm2_v1_dungeon_materialize_file_header_runtime_map_creatures(
            &owner->dungeon, owner->source_party_map, &expected) ||
        !expected.committed ||
        expected.creature_record_count !=
            owner->preselection_map_creatures.creature_record_count ||
        expected.creature_record_reads != expected.creature_record_count ||
        expected.creature_record_reads !=
            owner->preselection_map_creatures.creature_record_reads) {
        return 0;
    }
    for (i = 0; i < expected.creature_record_count; ++i) {
        const DM2_V1_FileHeaderCreatureRecord *a = &expected.creatures[i];
        const DM2_V1_FileHeaderCreatureRecord *b =
            &owner->preselection_map_creatures.creatures[i];
        if (memcmp(a, b, sizeof(*a)) != 0) return 0;
    }
    return 1;
}

static int dm2_test_preselection_creature_possessions_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    int i;

    if (!owner || !owner->preselection_map_creatures.committed ||
        !owner->preselection_creature_possessions_materialized ||
        owner->preselection_creature_possession_count !=
            (uint16_t)owner->preselection_map_creatures.creature_record_count) {
        return 0;
    }
    for (i = 0; i < owner->preselection_map_creatures.creature_record_count;
         ++i) {
        const DM2_V1_FileHeaderCreatureRecord *creature =
            &owner->preselection_map_creatures.creatures[i];
        const DM2_V1_GameLoadCreaturePossessionReceipt *entry =
            &owner->preselection_creature_possessions[i];
        if (!entry->valid || entry->creature_object_id != creature->object_id)
            return 0;
        if (creature->possession_object_id == DM2_THING_NULL_MARKER) {
            if (entry->has_possession) return 0;
        } else if (!entry->has_possession || !entry->receipt.committed ||
                   entry->receipt.creature_object_id != creature->object_id ||
                   entry->receipt.possession_root !=
                       creature->possession_object_id ||
                   entry->receipt.map != owner->source_party_map) {
            return 0;
        }
    }
    return 1;
}

static int dm2_test_caii_map_candidates_match_owner(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    int i;

    if (!owner || !owner->caii_source.valid || !owner->caii_map_receipt.valid ||
        !owner->caii_map_candidates ||
        owner->caii_map_receipt.candidate_count == 0u) return 0;
    for (i = 0; i < owner->caii_map_receipt.candidate_count; ++i) {
        const DM2_V1_GameLoadCaiiMapCandidate *candidate =
            &owner->caii_map_candidates[i];
        const uint8_t *record;
        const DM2_AIDefinition *ai = NULL;
        const int raw = dm2_v1_dungeon_get_tile_raw(&owner->dungeon,
            candidate->map, candidate->x, candidate->y);
        if (candidate->map < 0 || candidate->map >= owner->dungeon.level_count ||
            raw < 0 || ((uint16_t)raw & 0x10u) == 0u ||
            dm2_v1_record_handle_pool(candidate->record_handle) != 4 ||
            !(record = dm2_v1_record_pool_address(&owner->record_pools,
                                                   candidate->record_handle)) ||
            record[4] != candidate->creature_type ||
            ((uint16_t)record[10] | ((uint16_t)record[11] << 8)) !=
                candidate->record_word_a ||
            ((uint16_t)record[12] | ((uint16_t)record[13] << 8)) !=
                candidate->packed_position ||
            !dm2_v1_caii_source_owner_ai_spec_def(&owner->caii_source,
                                                   record[4], &ai) || !ai ||
            candidate->static_ai != (uint8_t)((ai->w0AIFlags & 1u) != 0u) ||
            (!candidate->static_ai && candidate->static_animation_frame != 0xffffu)) {
            return 0;
        }
    }
    return 1;
}

static int dm2_test_caii_storage_is_source_reset_ready(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    int index;

    if (!owner || !owner->caii_capacity.valid || !owner->caii_slots.valid ||
        !owner->caii_rng_initialized ||
        owner->caii_slots.capacity !=
            (int)owner->caii_capacity.source_capacity ||
        owner->caii_slots.alloc_count != 0) {
        return 0;
    }
    for (index = 0; index < owner->caii_slots.capacity; ++index) {
        const uint8_t *slot = dm2_v1_caii_slot(&owner->caii_slots, index);
        if (!slot || slot[0] != 0xffu || slot[1] != 0xffu) return 0;
    }
    return 1;
}

static int dm2_test_owner_static_gaf_uses_private_ai(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    int index;

    if (!owner || !owner->asset_loader || !owner->caii_source.valid ||
        !owner->caii_map_candidates || !owner->caii_rng_initialized) {
        return 0;
    }
    for (index = 0; index < owner->caii_map_receipt.candidate_count; ++index) {
        const DM2_V1_GameLoadCaiiMapCandidate *candidate =
            &owner->caii_map_candidates[index];
        const DM2_AIDefinition *ai = NULL;
        const uint8_t *record;
        const uint8_t *anim = NULL;
        DM2_V1_DropRng rng;
        DM2_V1_CreatureAnimFrameReceipt receipt;
        uint16_t adj_base;
        int16_t frame_word;

        if (!candidate->static_ai || candidate->static_animation_frame == 0xffffu)
            continue;
        /* A source static CAII row may legitimately have no 0x11 GAF
         * attribution.  GAME_LOAD retains that row with frame 0xffff; use a
         * later animated row for this positive GAF-consumer check. */
        record = dm2_v1_record_pool_address(&owner->record_pools,
                                            candidate->record_handle);
        if (!record ||
            !dm2_v1_caii_source_owner_ai_spec_def(&owner->caii_source,
                                                   record[4], &ai) ||
            !ai || (ai->w0AIFlags & 1u) == 0u) {
            return 0;
        }
        adj_base = (uint16_t)record[8] | ((uint16_t)record[9] << 8);
        frame_word = (int16_t)((uint16_t)record[10] |
                               ((uint16_t)record[11] << 8));
        rng = owner->caii_rng;
        if (dm2_v1_creature_get_animation_frame_with_ai_spec(
                owner->asset_loader, &rng, ai, record[4], 0x11,
                &adj_base, &frame_word, &anim, candidate->packed_position,
                &receipt) != 1 || !receipt.valid || !receipt.static_path ||
            anim != NULL || rng.random != owner->caii_rng.random ||
            (uint16_t)frame_word != candidate->static_animation_frame) {
            return 0;
        }
        return 1;
    }
    return 0;
}

static int dm2_test_static_caii_materialization(
    const DM2_V1_GameLoadWorldOwner *owner, uint32_t expected_rng_state)
{
    const DM2_V1_RecordPool *db4;
    int index;

    if (!owner || !owner->caii_static_animation.valid ||
        !owner->caii_map_candidates || !owner->caii_slots.valid ||
        owner->caii_rng.random != expected_rng_state ||
        owner->caii_slots.alloc_count != 0 ||
        owner->caii_static_animation.db4_slot_reset_count != 299u ||
        owner->caii_static_animation.static_animation_count !=
            owner->caii_map_receipt.static_candidate_count ||
        owner->caii_static_animation.source_hash == 0u) {
        return 0;
    }
    db4 = &owner->record_pools.pools[4];
    if (!db4->bytes || db4->record_size < 14 || db4->record_count != 299)
        return 0;
    for (index = 0; index < db4->record_count; ++index) {
        if (db4->bytes[(size_t)index * (size_t)db4->record_size + 5u] != 0xffu) {
            return 0;
        }
    }
    for (index = 0; index < owner->caii_map_receipt.candidate_count; ++index) {
        const DM2_V1_GameLoadCaiiMapCandidate *candidate =
            &owner->caii_map_candidates[index];
        const uint8_t *record;
        uint16_t expected;
        if (!candidate->static_ai || candidate->static_animation_frame == 0xffffu)
            continue;
        record = dm2_v1_record_pool_address(&owner->record_pools,
                                            candidate->record_handle);
        if (!record) return 0;
        expected = candidate->static_animation_frame;
        expected |= (uint16_t)((candidate->record_word_a ^ expected) & 0x0060u);
        if ((candidate->record_word_a & 0x803fu) == 0x8001u)
            expected = (uint16_t)((expected & 0x7fc0u) | 0x8001u);
        if (((uint16_t)record[10] | ((uint16_t)record[11] << 8)) != expected) {
            return 0;
        }
    }
    return 1;
}

/* The retail corpus supplies every DB4 candidate. This checks that the
 * private context retains only PREPARE_LOCAL_CREATURE_VAR identity and does
 * not turn an unresolved animation row into a fake sound event. */
static int dm2_test_caii_local_contexts(
    const DM2_V1_GameLoadWorldOwner *owner)
{
    int candidate_index;
    int context_index = 0;

    if (!owner || !owner->caii_local_context_receipt.valid ||
        !owner->caii_local_contexts || !owner->sound_owner.valid ||
        owner->sound_owner.positional_count != 0u ||
        owner->sound_owner.immediate_count != 0u ||
        owner->caii_local_context_receipt.context_count !=
            owner->caii_map_receipt.dynamic_candidate_count ||
        owner->caii_local_context_receipt.noise_request_pending_count !=
            owner->caii_map_receipt.dynamic_candidate_count) return 0;
    for (candidate_index = 0;
         candidate_index < owner->caii_map_receipt.candidate_count;
         ++candidate_index) {
        const DM2_V1_GameLoadCaiiMapCandidate *candidate =
            &owner->caii_map_candidates[candidate_index];
        const uint8_t *record;
        const DM2_V1_GameLoadCaiiLocalContext *context;
        if (candidate->static_ai) continue;
        if (context_index >= owner->caii_local_context_receipt.context_count)
            return 0;
        record = dm2_v1_record_pool_address(&owner->record_pools,
                                            candidate->record_handle);
        context = &owner->caii_local_contexts[context_index++];
        if (!record || !context->valid ||
            context->record_handle != candidate->record_handle ||
            context->map != candidate->map || context->x != candidate->x ||
            context->y != candidate->y ||
            context->creature_type != record[4] ||
            context->record_word_a !=
                ((uint16_t)record[10] | ((uint16_t)record[11] << 8)) ||
            context->packed_position !=
                ((uint16_t)record[12] | ((uint16_t)record[13] << 8)) ||
            context->initial_timer_type !=
                ((((uint16_t)record[8] | ((uint16_t)record[9] << 8)) ==
                  0xffffu) ? 0x21u : 0x22u) ||
            context->home_map != owner->preselection_entrance.map ||
            context->adj_owner_offset != 8u || context->adj_base_before != 0u ||
            context->adj_frame_before != 0u || !context->noise_request_pending ||
            context->source_hash == 0u) return 0;
    }
    return context_index == owner->caii_local_context_receipt.context_count;
}

/* The source corpus supplies the DB4 record, map and coordinate. The test
 * creates only the private c_creature ownership relation that 0cf7 receives
 * after the allocator has already chosen a slot; it never invents game media
 * or a timer ticket. */
static int dm2_test_caii_0cf7_uses_owner_timer_heap(
    DM2_V1_GameLoadWorldOwner *owner)
{
    int index;
    const DM2_V1_GameLoadCaiiMapCandidate *candidate = NULL;
    uint8_t *record;
    uint8_t *slot;
    uint8_t record_before[16];
    uint8_t slot_before[DM2_V1_CAII_SLOT_SIZE];
    DM2_V1_TimerEntry *entries_before;
    int16_t *indices_before;
    DM2_V1_TimerQueue queue_before;
    DM2_V1_GameLoadCaiiThinkReceipt receipt;
    int result = 0;

    if (!owner || !owner->caii_static_animation.valid ||
        !owner->caii_slots.valid || !owner->timer_entries ||
        !owner->timer_indices || owner->timer_capacity == 0u) return 0;
    for (index = 0; index < owner->caii_map_receipt.candidate_count; ++index) {
        const DM2_V1_GameLoadCaiiMapCandidate *probe =
            &owner->caii_map_candidates[index];
        const uint8_t *bytes = dm2_v1_record_pool_address(
            &owner->record_pools, probe->record_handle);
        if (!probe->static_ai && bytes &&
            ((uint16_t)bytes[8] | ((uint16_t)bytes[9] << 8)) != 0xffffu) {
            candidate = probe;
            break;
        }
    }
    /* The installed retail corpus need not contain this group shape. This is
     * a skip-safe positive seam, not a reason to manufacture a creature. */
    if (!candidate) return 1;
    record = dm2_v1_record_pool_address_mut(&owner->record_pools,
                                            candidate->record_handle);
    if (!record || owner->caii_slots.capacity <= 0) return 0;
    entries_before = malloc((size_t)owner->timer_capacity * sizeof(*entries_before));
    indices_before = malloc((size_t)owner->timer_capacity * sizeof(*indices_before));
    if (!entries_before || !indices_before) goto done;
    slot = owner->caii_slots.slots;
    memcpy(record_before, record, sizeof(record_before));
    memcpy(slot_before, slot, sizeof(slot_before));
    memcpy(entries_before, owner->timer_entries,
           (size_t)owner->timer_capacity * sizeof(*entries_before));
    memcpy(indices_before, owner->timer_indices,
           (size_t)owner->timer_capacity * sizeof(*indices_before));
    queue_before = owner->timer_queue;
    /* Source-shaped post-allocation state: DB4 byte@5 owns slot 0 and its
     * c_creature word@0 is the DB4 record index; word@2 starts at -1. */
    record[5] = 0u;
    slot[0] = (uint8_t)((uint16_t)candidate->record_handle & 0xffu);
    slot[1] = (uint8_t)(((uint16_t)candidate->record_handle >> 8) & 0x03u);
    slot[2] = 0xffu;
    slot[3] = 0xffu;
    memset(&receipt, 0, sizeof(receipt));
    if (!dm2_v1_game_load_world_owner_schedule_caii_think(
            owner, candidate->record_handle, candidate->map, candidate->x,
            candidate->y, &receipt) || !receipt.valid ||
        receipt.timer_slot < 0 || receipt.timer_type != 0x22u ||
        receipt.due_tick != (uint32_t)(queue_before.gametick + 1) ||
        owner->timer_entries[receipt.timer_slot].ttype != 0x22u ||
        owner->timer_entries[receipt.timer_slot].actor != record[4] ||
        owner->timer_entries[receipt.timer_slot].xA != (int8_t)candidate->x ||
        owner->timer_entries[receipt.timer_slot].yA != (int8_t)candidate->y ||
        ((uint16_t)slot[2] | ((uint16_t)slot[3] << 8)) !=
            (uint16_t)receipt.timer_slot) goto restore;
    result = 1;
restore:
    memcpy(record, record_before, sizeof(record_before));
    memcpy(slot, slot_before, sizeof(slot_before));
    memcpy(owner->timer_entries, entries_before,
           (size_t)owner->timer_capacity * sizeof(*entries_before));
    memcpy(owner->timer_indices, indices_before,
           (size_t)owner->timer_capacity * sizeof(*indices_before));
    owner->timer_queue = queue_before;
done:
    free(indices_before);
    free(entries_before);
    return result;
}

static int dm2_test_owned_weather(DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_GameLoadTimerProcessReceipt receipt;
    DM2_V1_DropRng expected;
    dm2_v1_drops_rng_init(&expected);
    (void)dm2_v1_drops_rand16(&expected,500);
    (void)dm2_v1_drops_randdir(&expected);
    (void)dm2_v1_drops_rand16(&expected,4);
    /* This gate admits the pinned DOS EN pair: its complete original-data
     * arranger consumes 28 RANDDIR draws after the three weather draws. */
    for (int n = 0; n < 28; ++n) (void)dm2_v1_drops_randdir(&expected);
    if (!owner->source_weather_chain_valid || owner->caii_rng.random != expected.random ||
        owner->timer_queue.num_timers != 1 ||
        owner->source_weather_bootstrap.draws != 3 ||
        owner->source_weather_globalb0 != 0) return 0;
    for (int n = 0; n < 32; ++n) {
        int slot = owner->timer_queue.indices[0];
        const DM2_V1_TimerEntry *timer = &owner->timer_entries[slot];
        if (timer->ttype != 0x54 || timer->actor != 0 ||
            dm2_v1_timer_get_map(timer) != 0) return 0;
        owner->timer_queue.gametick = dm2_v1_timer_get_ticks(timer);
        if (n == 0) {
            DM2_V1_UpdateWeatherState saved = owner->source_weather_chain;
            DM2_V1_DropRng rng = owner->caii_rng;
            DM2_V1_TimerEntry original = *timer;
            owner->source_weather_chain.zone_index =
                DM2_V1_UPDATE_WEATHER_MAX_ZONE + 1;
            if (dm2_v1_game_load_world_owner_process_next_due_timer(owner,&receipt) ||
                !receipt.blocked_unowned_timer || owner->timer_queue.num_timers != 1 ||
                owner->caii_rng.random != rng.random ||
                memcmp(&original,&owner->timer_entries[slot],sizeof(original))) return 0;
            owner->source_weather_chain = saved;
        }
        if (!dm2_v1_game_load_world_owner_process_next_due_timer(owner,&receipt) ||
            !receipt.weather.valid || owner->timer_queue.num_timers != 1 ||
            (!!receipt.weather.transition_forced != (n == 31))) return 0;
        if (n == 31 && (!receipt.weather_transition.valid ||
            owner->source_weather_chain.retry != 0 ||
            owner->source_weather_globalb0 != 0)) return 0;
    }
    return 1;
}

static int dm2_test_dynamic_caii_materialization(
    DM2_V1_GameLoadWorldOwner *owner)
{
    DM2_V1_GameLoadCaiiDynamicReceipt receipt;
    int dynamic_index = 0;
    int initial_timers = owner ? owner->timer_queue.num_timers : 0;

    if (!owner || !owner->caii_static_animation.valid ||
        owner->caii_map_receipt.dynamic_candidate_count == 0u ||
        !owner->caii_slots.valid || !owner->timer_entries ||
        !owner->timer_indices) return 0;
    memset(&receipt, 0, sizeof(receipt));
    if (!dm2_v1_game_load_world_owner_materialize_dynamic_caii(owner, &receipt) ||
        !receipt.valid || receipt.blocked_unowned_0a48 ||
        receipt.dynamic_candidate_count !=
            owner->caii_map_receipt.dynamic_candidate_count ||
        receipt.allocated_slot_count != receipt.dynamic_candidate_count ||
        receipt.think_timer_count != receipt.dynamic_candidate_count ||
        receipt.source_hash == 0u ||
        owner->caii_slots.alloc_count != (int)receipt.dynamic_candidate_count ||
        owner->timer_queue.num_timers != initial_timers + (int16_t)receipt.think_timer_count ||
        owner->sound_owner.positional_count != receipt.noise_queue_count) {
        return 0;
    }
    for (int index = 0; index < owner->caii_map_receipt.candidate_count;
         ++index) {
        const DM2_V1_GameLoadCaiiMapCandidate *candidate =
            &owner->caii_map_candidates[index];
        const uint8_t *record;
        const uint8_t *slot;
        int16_t timer_slot;
        const DM2_V1_TimerEntry *timer;
        uint16_t expected_type;
        if (candidate->static_ai) continue;
        if (dynamic_index >= owner->caii_slots.capacity) return 0;
        record = dm2_v1_record_pool_address(&owner->record_pools,
                                            candidate->record_handle);
        slot = dm2_v1_caii_slot(&owner->caii_slots, dynamic_index);
        if (!record || !slot || record[5] != (uint8_t)dynamic_index ||
            ((uint16_t)slot[0] | ((uint16_t)slot[1] << 8)) !=
                ((uint16_t)candidate->record_handle & 0x03ffu) ||
            (record[11] & 0x80u) == 0u || (record[11] & 0x40u) != 0u ||
            slot[0x12] != 0xffu || slot[0x16] != 0xffu ||
            slot[0x17] != 0xffu) {
            return 0;
        }
        timer_slot = (int16_t)((uint16_t)slot[2] | ((uint16_t)slot[3] << 8));
        if (timer_slot < 0 || timer_slot >= owner->timer_capacity) return 0;
        timer = &owner->timer_entries[timer_slot];
        expected_type = ((uint16_t)record[8] | ((uint16_t)record[9] << 8)) !=
            0xffffu ? 0x22u : 0x21u;
        if (timer->ttype != expected_type || timer->actor != record[4] ||
            timer->xA != (int8_t)candidate->x ||
            timer->yA != (int8_t)candidate->y ||
            dm2_v1_timer_get_map(timer) != candidate->map ||
            dm2_v1_timer_get_ticks(timer) != owner->timer_queue.gametick + 1) {
            return 0;
        }
        ++dynamic_index;
    }
    return dynamic_index == receipt.dynamic_candidate_count;
}

/* Select an existing File_header square from verified DUNGEON.DAT.  The
 * message below is a test transport for that authentic coordinate, not a
 * replacement map, record or timer corpus. */
static int dm2_test_find_file_header_tile_class(const DM2_V1_DungeonData *d,
                                                int wanted_class,
                                                int *out_map,
                                                int *out_x,
                                                int *out_y)
{
    int map;
    if (!d || !out_map || !out_x || !out_y || wanted_class < 0 ||
        wanted_class > 7) return 0;
    for (map = 0; map < d->level_count; ++map) {
        int x;
        for (x = 0; x < d->level_widths[map]; ++x) {
            int y;
            for (y = 0; y < d->level_heights[map]; ++y) {
                const int raw = dm2_v1_dungeon_get_tile_raw(d, map, x, y);
                if (raw >= 0 && ((raw >> 5) & 7) == wanted_class) {
                    *out_map = map;
                    *out_x = x;
                    *out_y = y;
                    return 1;
                }
            }
        }
    }
    return 0;
}

static int dm2_test_find_source_record(const DM2_V1_DungeonData *d,
                                       int *out_map,
                                       uint16_t *out_record)
{
    int map;
    if (!d || !out_map || !out_record || !d->record_graph_complete) return 0;
    for (map = 0; map < d->level_count; ++map) {
        int x;
        for (x = 0; x < d->level_widths[map]; ++x) {
            int y;
            for (y = 0; y < d->level_heights[map]; ++y) {
                int thing = dm2_v1_dungeon_get_first_thing(d, map, x, y);
                int type = -1;
                int size = 0;
                if (thing < 0 || thing == DM2_V1_RECORD_HANDLE_END ||
                    thing == DM2_V1_RECORD_HANDLE_NULL ||
                    !dm2_v1_dungeon_get_thing_record(
                        d, (uint16_t)thing, &type, NULL, &size) || size < 3) {
                    continue;
                }
                *out_map = map;
                *out_record = (uint16_t)thing;
                return 1;
            }
        }
    }
    return 0;
}

static int dm2_test_find_source_door(const DM2_V1_DungeonData *d,
                                     int *out_map,
                                     int *out_x,
                                     int *out_y,
                                     uint16_t *out_record)
{
    int map;
    if (!d || !out_map || !out_x || !out_y || !out_record ||
        !d->record_graph_complete) return 0;
    for (map = 0; map < d->level_count; ++map) {
        int x;
        for (x = 0; x < d->level_widths[map]; ++x) {
            int y;
            for (y = 0; y < d->level_heights[map]; ++y) {
                int raw = dm2_v1_dungeon_get_tile_raw(d, map, x, y);
                int link = dm2_v1_dungeon_get_first_thing(d, map, x, y);
                int type = -1;
                int size = 0;
                if (raw < 0 || ((raw >> 5) & 7) != 4 || link < 0 ||
                    link == DM2_V1_RECORD_HANDLE_END ||
                    link == DM2_V1_RECORD_HANDLE_NULL ||
                    dm2_v1_dungeon_get_thing_record(
                        d, (uint16_t)link, &type, NULL, &size) == NULL ||
                    type != 0 || size < 4 ||
                    dm2_v1_dungeon_find_thing_of_type(
                        d, (uint16_t)link, 4, 64) >= 0 ||
                    (raw & 7) == DM2_DOOR_STATE_DESTROYED) continue;
                *out_map = map;
                *out_x = x;
                *out_y = y;
                *out_record = (uint16_t)link;
                return 1;
            }
        }
    }
    return 0;
}

static int dm2_test_cloud_origin_cell_is_usable(
    const DM2_V1_DungeonData *d, int map, int x, int y) {
    int head;
    int16_t source_head;
    if (!d || map < 0 || map >= d->level_count || x < 0 || y < 0 ||
        x >= d->level_widths[map] || y >= d->level_heights[map])
        return 0;
    head = dm2_v1_dungeon_get_first_thing(d, map, x, y);
    source_head = (int16_t)head;
    if (source_head == DM2_V1_RECORD_HANDLE_NULL || head < -2)
        return 0;
    if (source_head != DM2_V1_RECORD_HANDLE_END &&
        dm2_v1_dungeon_find_thing_of_type(
            d, (uint16_t)source_head, 3, 64) >= 0)
        return 0;
    return 1;
}

static int dm2_test_find_cloud_origin_cell(const DM2_V1_DungeonData *d,
                                          int map, int preferred_x,
                                          int preferred_y, int *out_x,
                                          int *out_y) {
    if (!d || !out_x || !out_y || map < 0 || map >= d->level_count)
        return 0;
    if (dm2_test_cloud_origin_cell_is_usable(
            d, map, preferred_x, preferred_y)) {
        *out_x = preferred_x;
        *out_y = preferred_y;
        return 1;
    }
    for (int x = 0; x < d->level_widths[map]; ++x) {
        for (int y = 0; y < d->level_heights[map]; ++y) {
            if (!dm2_test_cloud_origin_cell_is_usable(d, map, x, y))
                continue;
            *out_x = x;
            *out_y = y;
            return 1;
        }
    }
    return 0;
}

/* Find an authentic class-1 square whose complete source chain is DB2-only
 * and does not require the missing DISPLAY_HINT_TEXT owner.  This mirrors the
 * deliberately narrow private FLOOR atom rather than inventing a test map. */
static int dm2_test_find_private_db2_floor(
    const DM2_V1_GameLoadWorldOwner *owner,
    int tile_class,
    int *out_map, int *out_x, int *out_y, int16_t *out_link)
{
    int map;

    if (!owner || tile_class < 1 || tile_class > 5 || !out_map || !out_x ||
        !out_y || !out_link) return 0;
    for (map = 0; map < owner->dungeon.level_count; ++map) {
        int x;
        for (x = 0; x < owner->dungeon.level_widths[map]; ++x) {
            int y;
            for (y = 0; y < owner->dungeon.level_heights[map]; ++y) {
                int16_t link;
                int count = 0;
                int max_count;
                int acceptable = 1;
                int has_mutable_text = 0;
                if (dm2_v1_dungeon_get_tile_raw(&owner->dungeon, map, x, y) < 0 ||
                    ((dm2_v1_dungeon_get_tile_raw(&owner->dungeon, map, x, y) >> 5) & 7) != tile_class)
                    continue;
                link = (int16_t)dm2_v1_dungeon_get_first_thing(
                    &owner->dungeon, map, x, y);
                if (link == DM2_V1_RECORD_HANDLE_END ||
                    link == DM2_V1_RECORD_HANDLE_NULL) continue;
                max_count = owner->record_pools.pools[2].record_count +
                            owner->record_pools.pools[2].extension_count;
                while (link != DM2_V1_RECORD_HANDLE_END && acceptable) {
                    const uint8_t *record;
                    int16_t next;
                    uint16_t w2;
                    uint16_t text_index;
                    uint8_t mode;
                    if (link == DM2_V1_RECORD_HANDLE_NULL || count >= max_count ||
                        dm2_v1_record_handle_pool(link) != 2) {
                        acceptable = 0;
                        break;
                    }
                    record = dm2_v1_record_pool_address(&owner->record_pools, link);
                    if (!record || !dm2_v1_record_pool_next_link(
                            &owner->record_pools, link, &next)) {
                        acceptable = 0;
                        break;
                    }
                    w2 = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
                    text_index = (uint16_t)((w2 >> 3) & 0x1fffu);
                    mode = (uint8_t)((w2 >> 1) & 3u);
                    if (mode == 0u ||
                        (mode == 1u && ((text_index >> 8) & 0x1fu) == 5u) ||
                        (mode == 2u && ((text_index >> 9) & 0x0fu) == 2u)) {
                        if (mode == 0u && (w2 & 1u) == 0u &&
                            map == owner->source_party_map &&
                            x == (int)owner->source_party_x &&
                            y == (int)owner->source_party_y) {
                            acceptable = 0;
                            break;
                        }
                        has_mutable_text = 1;
                    }
                    ++count;
                    link = next;
                }
                if (acceptable && count > 0 && has_mutable_text &&
                    link == DM2_V1_RECORD_HANDLE_END) {
                    *out_map = map;
                    *out_x = x;
                    *out_y = y;
                    *out_link = (int16_t)dm2_v1_dungeon_get_first_thing(
                        &owner->dungeon, map, x, y);
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Select an actual File_header door which can take one private animation
 * step without requiring the still-unowned party/CAII collision paths.  The
 * timer below carries this exact DB0 root; it is only a test transport, not
 * a replacement door or queue record. */
static int dm2_test_find_private_door_step(
    const DM2_V1_GameLoadWorldOwner *owner,
    int *out_map, int *out_x, int *out_y, int16_t *out_link,
    uint8_t *out_direction)
{
    int map;
    int chain_limit = 0;
    int db;

    if (!owner || !out_map || !out_x || !out_y || !out_link ||
        !out_direction) return 0;
    for (db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &owner->record_pools.pools[db];
        if (pool->record_count < 0 || pool->extension_count < 0) return 0;
        chain_limit += pool->record_count + pool->extension_count;
    }
    if (chain_limit <= 0) return 0;
    for (map = 0; map < owner->dungeon.level_count; ++map) {
        int x;
        for (x = 0; x < owner->dungeon.level_widths[map]; ++x) {
            int y;
            for (y = 0; y < owner->dungeon.level_heights[map]; ++y) {
                const int raw = dm2_v1_dungeon_get_tile_raw(
                    &owner->dungeon, map, x, y);
                int16_t link;
                int count = 0;
                int has_creature = 0;
                int16_t next;
                if (raw < 0 || ((raw >> 5) & 7) != 4 ||
                    (raw & 7) < 1 || (raw & 7) > 4 ||
                    (map == owner->source_party_map &&
                     x == (int)owner->source_party_x &&
                     y == (int)owner->source_party_y)) continue;
                link = (int16_t)dm2_v1_dungeon_get_first_thing(
                    &owner->dungeon, map, x, y);
                if (link == DM2_V1_RECORD_HANDLE_NULL ||
                    link == DM2_V1_RECORD_HANDLE_END ||
                    dm2_v1_record_handle_pool(link) != 0) continue;
                do {
                    if (link == DM2_V1_RECORD_HANDLE_NULL ||
                        count >= chain_limit ||
                        !dm2_v1_record_pool_next_link(&owner->record_pools,
                                                      link, &next)) {
                        has_creature = 1;
                        break;
                    }
                    if (dm2_v1_record_handle_pool(link) == 4) {
                        has_creature = 1;
                        break;
                    }
                    ++count;
                    link = next;
                } while (link != DM2_V1_RECORD_HANDLE_END);
                if (!has_creature && count > 0 &&
                    link == DM2_V1_RECORD_HANDLE_END) {
                    *out_map = map;
                    *out_x = x;
                    *out_y = y;
                    *out_link = (int16_t)dm2_v1_dungeon_get_first_thing(
                        &owner->dungeon, map, x, y);
                    /* The source OPEN direction turns a closed File_header
                     * door through state 3, so it proves that the private
                     * atom emits a follow-up timer without rewriting data. */
                    *out_direction = 0u;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Find a source-complete 0x04/WALL-or-FLOOR PUSH_BUTTON_SWITCH chain. The private
 * owner admits it only when every member is a DB3 0x46 actuator and every
 * target is the source's direct DB0 door.  No fixture tile, record or door
 * is manufactured merely to make this atom testable. */
static int dm2_test_find_private_push_button_floor(
    const DM2_V1_GameLoadWorldOwner *owner,
    int *out_map, int *out_x, int *out_y)
{
    int chain_limit = 0;

    if (!owner || !out_map || !out_x || !out_y) return 0;
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &owner->record_pools.pools[db];
        if (pool->record_count < 0 || pool->extension_count < 0) return 0;
        chain_limit += pool->record_count + pool->extension_count;
    }
    if (chain_limit <= 0) return 0;
    for (int map = 0; map < owner->dungeon.level_count; ++map) {
        for (int x = 0; x < owner->dungeon.level_widths[map]; ++x) {
            for (int y = 0; y < owner->dungeon.level_heights[map]; ++y) {
                int16_t link;
                int count = 0;
                int valid = 1;

                const int tile_class =
                    dm2_v1_dungeon_get_tile_raw(&owner->dungeon, map, x, y) >> 5;
                if (tile_class != 0 && tile_class != 1)
                    continue;
                link = (int16_t)dm2_v1_dungeon_get_first_thing(
                    &owner->dungeon, map, x, y);
                while (link != DM2_V1_RECORD_HANDLE_END && valid) {
                    const uint8_t *record;
                    int16_t next;
                    int tx, ty;
                    int target;

                    if (link == DM2_V1_RECORD_HANDLE_NULL || count >= chain_limit ||
                        dm2_v1_record_handle_pool(link) != DM2_DB_ACTUATOR ||
                        !(record = dm2_v1_record_pool_address(
                            &owner->record_pools, link)) ||
                        dm2_actu_type(record) != DM2_ACTU_PUSH_BUTTON_SWITCH ||
                        !dm2_v1_record_pool_next_link(&owner->record_pools,
                                                       link, &next)) {
                        valid = 0;
                        break;
                    }
                    tx = (int)dm2_actu_xcoord(record);
                    ty = (int)dm2_actu_ycoord(record);
                    target = dm2_v1_dungeon_get_first_thing(
                        &owner->dungeon, map, tx, ty);
                    if (tx >= owner->dungeon.level_widths[map] ||
                        ty >= owner->dungeon.level_heights[map] || target < 0 ||
                        dm2_v1_record_handle_pool((int16_t)target) != DM2_DB_DOOR) {
                        valid = 0;
                        break;
                    }
                    ++count;
                    link = next;
                }
                if (valid && count > 0 && link == DM2_V1_RECORD_HANDLE_END) {
                    *out_map = map; *out_x = x; *out_y = y;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Find a real WALL_MECHA chain whose direction-matching DB3 records are all
 * CROSS_MAP.  Unmatched directional records are source-ignored.  No target
 * map, timer or actuator is manufactured: this only selects a complete
 * File_header chain the private owner can queue atomically. */
static int dm2_test_find_private_cross_map_wall(
    const DM2_V1_GameLoadWorldOwner *owner, int *out_map, int *out_x,
    int *out_y, uint8_t *out_direction, int *out_target_map,
    int *out_target_x, int *out_target_y, uint8_t *out_target_direction,
    int *out_count)
{
    int chain_limit = 0;

    if (!owner || !out_map || !out_x || !out_y || !out_direction ||
        !out_target_map || !out_target_x || !out_target_y ||
        !out_target_direction || !out_count) return 0;
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &owner->record_pools.pools[db];
        if (pool->record_count < 0 || pool->extension_count < 0 ||
            chain_limit > INT_MAX - pool->record_count - pool->extension_count) {
            return 0;
        }
        chain_limit += pool->record_count + pool->extension_count;
    }
    if (chain_limit <= 0) return 0;
    for (int map = 0; map < owner->dungeon.level_count; ++map) {
        for (int x = 0; x < owner->dungeon.level_widths[map]; ++x) {
            for (int y = 0; y < owner->dungeon.level_heights[map]; ++y) {
                if ((dm2_v1_dungeon_get_tile_raw(&owner->dungeon, map, x, y) >> 5) != 0)
                    continue;
                for (uint8_t direction = 0u; direction < 4u; ++direction) {
                    int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
                        &owner->dungeon, map, x, y);
                    int steps = 0;
                    int count = 0;
                    int valid = 1;
                    int first_map = -1;
                    int first_x = -1;
                    int first_y = -1;
                    uint8_t first_dir = 0u;

                    while (link != DM2_V1_RECORD_HANDLE_END && valid) {
                        const uint8_t *record;
                        int16_t next;
                        uint16_t data;
                        int target_map;
                        int target_x;
                        int target_y;
                        if (link == DM2_V1_RECORD_HANDLE_NULL ||
                            steps >= chain_limit ||
                            dm2_v1_record_handle_pool(link) != DM2_DB_ACTUATOR ||
                            !(record = dm2_v1_record_pool_address(
                                &owner->record_pools, link)) ||
                            !dm2_v1_record_pool_next_link(&owner->record_pools,
                                                           link, &next)) {
                            valid = 0;
                            break;
                        }
                        if ((uint8_t)(link & 3) == direction) {
                            data = dm2_actu_data(record);
                            target_map = (int)(data & 0x003fu);
                            target_x = (int)dm2_actu_xcoord(record);
                            target_y = (int)dm2_actu_ycoord(record);
                            if (dm2_actu_type(record) != DM2_ACTU_CROSS_MAP ||
                                target_map < 0 ||
                                target_map >= owner->dungeon.level_count ||
                                target_x < 0 || target_y < 0 ||
                                target_x >= owner->dungeon.level_widths[target_map] ||
                                target_y >= owner->dungeon.level_heights[target_map]) {
                                valid = 0;
                                break;
                            }
                            if (count == 0) {
                                first_map = target_map;
                                first_x = target_x;
                                first_y = target_y;
                                first_dir = (uint8_t)((data >> 6) & 3u);
                            }
                            ++count;
                        }
                        ++steps;
                        link = next;
                    }
                    if (valid && link == DM2_V1_RECORD_HANDLE_END && count > 0) {
                        *out_map = map; *out_x = x; *out_y = y;
                        *out_direction = direction;
                        *out_target_map = first_map;
                        *out_target_x = first_x;
                        *out_target_y = first_y;
                        *out_target_direction = first_dir;
                        *out_count = count;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* The source ignores directional DB3 records that do not face the incoming
 * action.  This chooses only a complete real chain whose matching records
 * are COUNTERs; it never manufactures a tile, record or continuation. */
static int dm2_test_find_private_counter_chain(
    const DM2_V1_GameLoadWorldOwner *owner, int *out_map, int *out_x,
    int *out_y, uint8_t *out_direction, int *out_count)
{
    int chain_limit = 0;

    if (!owner || !out_map || !out_x || !out_y || !out_direction ||
        !out_count) return 0;
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &owner->record_pools.pools[db];
        if (pool->record_count < 0 || pool->extension_count < 0 ||
            chain_limit > INT_MAX - pool->record_count - pool->extension_count)
            return 0;
        chain_limit += pool->record_count + pool->extension_count;
    }
    if (chain_limit <= 0) return 0;
    for (int map = 0; map < owner->dungeon.level_count; ++map) {
        for (int x = 0; x < owner->dungeon.level_widths[map]; ++x) {
            for (int y = 0; y < owner->dungeon.level_heights[map]; ++y) {
                const int tile_class = dm2_v1_dungeon_get_tile_raw(
                    &owner->dungeon, map, x, y) >> 5;
                if (tile_class != 0 && tile_class != 1) continue;
                for (uint8_t direction = 0u; direction < 4u; ++direction) {
                    int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
                        &owner->dungeon, map, x, y);
                    int steps = 0;
                    int count = 0;
                    int valid = 1;

                    while (link != DM2_V1_RECORD_HANDLE_END && valid) {
                        const uint8_t *record;
                        int16_t next;
                        if (link == DM2_V1_RECORD_HANDLE_NULL ||
                            steps >= chain_limit ||
                            dm2_v1_record_handle_pool(link) != DM2_DB_ACTUATOR ||
                            !(record = dm2_v1_record_pool_address(
                                &owner->record_pools, link)) ||
                            !dm2_v1_record_pool_next_link(&owner->record_pools,
                                                           link, &next)) {
                            valid = 0;
                            break;
                        }
                        if ((uint8_t)(link & 3) == direction) {
                            if (dm2_actu_type(record) != DM2_ACTU_COUNTER) {
                                valid = 0;
                                break;
                            }
                            ++count;
                        }
                        ++steps;
                        link = next;
                    }
                    if (valid && link == DM2_V1_RECORD_HANDLE_END && count > 0) {
                        *out_map = map; *out_x = x; *out_y = y;
                        *out_direction = direction; *out_count = count;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

static int dm2_test_find_private_relay_chain(
    const DM2_V1_GameLoadWorldOwner *owner, int *out_map, int *out_x,
    int *out_y, uint8_t *out_direction, uint8_t *out_action,
    int *out_count, int *out_messages)
{
    int chain_limit = 0;
    if (!owner || !out_map || !out_x || !out_y || !out_direction ||
        !out_action || !out_count || !out_messages) return 0;
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db) {
        const DM2_V1_RecordPool *pool = &owner->record_pools.pools[db];
        if (pool->record_count < 0 || pool->extension_count < 0 ||
            chain_limit > INT_MAX - pool->record_count - pool->extension_count)
            return 0;
        chain_limit += pool->record_count + pool->extension_count;
    }
    for (int map = 0; map < owner->dungeon.level_count; ++map) {
        for (int x = 0; x < owner->dungeon.level_widths[map]; ++x) {
            for (int y = 0; y < owner->dungeon.level_heights[map]; ++y) {
                const int tile_class = dm2_v1_dungeon_get_tile_raw(
                    &owner->dungeon, map, x, y) >> 5;
                if (tile_class != 0 && tile_class != 1) continue;
                for (uint8_t direction = 0u; direction < 4u; ++direction) {
                    for (uint8_t incoming = 0u; incoming < 3u; ++incoming) {
                        int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
                            &owner->dungeon, map, x, y);
                        int steps = 0, count = 0, messages = 0, valid = 1;
                        while (link != DM2_V1_RECORD_HANDLE_END && valid) {
                            const uint8_t *record;
                            int16_t next;
                            if (link == DM2_V1_RECORD_HANDLE_NULL ||
                                steps >= chain_limit ||
                                dm2_v1_record_handle_pool(link) != DM2_DB_ACTUATOR ||
                                !(record = dm2_v1_record_pool_address(
                                    &owner->record_pools, link)) ||
                                !dm2_v1_record_pool_next_link(&owner->record_pools,
                                                               link, &next)) { valid = 0; break; }
                            if ((uint8_t)(link & 3) == direction) {
                                const uint8_t type = dm2_actu_type(record);
                                const int gated = dm2_actu_once_only(record) != 0u &&
                                    (dm2_actu_revert_effect(record) != 0u || incoming != 0u) &&
                                    (dm2_actu_revert_effect(record) == 0u || incoming != 1u);
                                const uint8_t action = dm2_actu_once_only(record) ?
                                    dm2_actu_action_type(record) : incoming;
                                if ((type != DM2_ACTU_RELAY_1 && type != DM2_ACTU_RELAY_3) ||
                                    (!gated && (action > 2u ||
                                     dm2_actu_xcoord(record) >= owner->dungeon.level_widths[map] ||
                                     dm2_actu_ycoord(record) >= owner->dungeon.level_heights[map]))) {
                                    valid = 0; break;
                                }
                                ++count;
                                if (!gated) ++messages;
                            }
                            ++steps; link = next;
                        }
                        if (valid && link == DM2_V1_RECORD_HANDLE_END &&
                            count > 0 && messages > 0) {
                            *out_map = map; *out_x = x; *out_y = y;
                            *out_direction = direction; *out_action = incoming;
                            *out_count = count; *out_messages = messages;
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

static int dm2_test_find_private_finite_relay_chain(
    const DM2_V1_GameLoadWorldOwner *owner, int *out_map, int *out_x,
    int *out_y, uint8_t *out_direction, int *out_count)
{
    int limit = 0;
    if (!owner || !out_map || !out_x || !out_y || !out_direction || !out_count) return 0;
    for (int db = 0; db < DM2_V1_RECORD_POOL_COUNT; ++db)
        limit += owner->record_pools.pools[db].record_count + owner->record_pools.pools[db].extension_count;
    if (limit <= 0) return 0;
    for (int map = 0; map < owner->dungeon.level_count; ++map)
        for (int x = 0; x < owner->dungeon.level_widths[map]; ++x)
            for (int y = 0; y < owner->dungeon.level_heights[map]; ++y) {
                const int klass = dm2_v1_dungeon_get_tile_raw(&owner->dungeon, map, x, y) >> 5;
                if (klass != 0 && klass != 1) continue;
                for (uint8_t direction = 0u; direction < 4u; ++direction) {
                    int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(&owner->dungeon, map, x, y);
                    int count = 0, steps = 0, valid = 1;
                    while (link != DM2_V1_RECORD_HANDLE_END && valid) {
                        const uint8_t *record; int16_t next;
                        if (link == DM2_V1_RECORD_HANDLE_NULL || steps >= limit ||
                            dm2_v1_record_handle_pool(link) != DM2_DB_ACTUATOR ||
                            !(record = dm2_v1_record_pool_address(&owner->record_pools, link)) ||
                            !dm2_v1_record_pool_next_link(&owner->record_pools, link, &next)) { valid = 0; break; }
                        if ((uint8_t)(link & 3) == direction) {
                            if (dm2_actu_type(record) != DM2_ACTU_FINITE_RELAY ||
                                dm2_actu_data(record) == 0u || dm2_actu_data(record) > 400u ||
                                dm2_actu_xcoord(record) >= owner->dungeon.level_widths[map] ||
                                dm2_actu_ycoord(record) >= owner->dungeon.level_heights[map]) { valid = 0; break; }
                            ++count;
                        }
                        ++steps; link = next;
                    }
                    if (valid && link == DM2_V1_RECORD_HANDLE_END && count > 0) {
                        *out_map = map; *out_x = x; *out_y = y; *out_direction = direction; *out_count = count; return 1;
                    }
                }
            }
    return 0;
}

static void expect_true(int condition, const char* message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++g_failures;
    }
}

/* Compare the live frame against the mounted DOS GDAT damage picture. The
 * button string can overwrite its center, so count only source icon pixels
 * outside the single-digit text placement. */
static int dm2_test_damage_icon_matches(
    const DM2_V1_BootProfile *profile, const uint8_t *frame, int actor,
    int *out_matched, int *out_total)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    DM2_V1_InterfaceRect icon_rect, text_rect;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t palette[16], *pixels;
    uint32_t palette_hash = 0;
    int width = 0, height = 0, matched = 0, total = 0;
    int16_t source_x = 0, source_y = 0;
    if (!loader || !frame || !out_matched || !out_total ||
        !dm2_v1_asset_load_image_local_palette(loader,
            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, 3,
            palette, &palette_hash) || !palette_hash) return 0;
    pixels = dm2_v1_asset_load_image_field(loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 2, 3,
        &width, &height, &format);
    if (!pixels) return 0;
    if ((format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4) ||
        !dm2_v1_boot_query_blit_rect_details(profile,
            (uint16_t)(0xb1 + actor), width, height, &icon_rect,
            &source_x, &source_y) ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile,
            (uint16_t)(0xb1 + actor), 5, 5, &text_rect) ||
        source_x < 0 || source_y < 0 || icon_rect.x < 0 || icon_rect.y < 0 ||
        icon_rect.x + icon_rect.w > 320 || icon_rect.y + icon_rect.h > 200 ||
        source_x + icon_rect.w > width || source_y + icon_rect.h > height) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    for (int y = 0; y < icon_rect.h; ++y)
        for (int x = 0; x < icon_rect.w; ++x) {
            int dx = icon_rect.x + x, dy = icon_rect.y + y;
            uint8_t source = pixels[(source_y + y) * width + source_x + x];
            if (source == 10u || source >= 16u ||
                (dx >= text_rect.x && dx < text_rect.x + text_rect.w &&
                 dy >= text_rect.y && dy < text_rect.y + 6)) continue;
            ++total;
            matched += frame[dy * 320 + dx] == palette[source];
        }
    dm2_v1_asset_free_pixels(pixels);
    *out_matched = matched;
    *out_total = total;
    return total > 0;
}

static int dm2_test_damage_digit_one_matches(
    DM2_V1_BootProfile *profile, const uint8_t *frame,
    int actor, uint8_t *out_foreground)
{
    const uint8_t *font_rows = NULL;
    DM2_V1_InterfaceRect rect;
    uint32_t font_hash = 0;
    uint8_t foreground = 0;
    int on_count = 0, off_count = 0, has_foreground = 0;
    if (!profile || !frame || !out_foreground ||
        !dm2_v1_boot_interface_font_table(profile, &font_rows, &font_hash) ||
        !font_rows || !font_hash ||
        !dm2_v1_boot_query_blit_rect_for_dimensions(profile,
            (uint16_t)(0xb1 + actor), 5, 5, &rect)) return 0;
    for (int row = 0; row < 6; ++row)
        for (int col = 0; col < 5; ++col) {
            uint8_t pixel = frame[(rect.y + row) * 320 + rect.x + col];
            if (font_rows[row * 128 + '1'] & (0x10u >> col)) {
                if (!has_foreground) {
                    foreground = pixel;
                    has_foreground = 1;
                }
                if (pixel != foreground) return 0;
                ++on_count;
            } else if (has_foreground && pixel != foreground) {
                ++off_count;
            }
        }
    *out_foreground = foreground;
    return on_count >= 5 && off_count > 0;
}

typedef struct {
    int gdat_count;
    int fill_count;
    int outline_count;
    int text_count;
} DM2StartupDrawProbe;

static int dm2_startup_probe_gdat(
    void *userdata,
    const DM2_V1_StartupDrawCommand *command)
{
    DM2StartupDrawProbe *probe = (DM2StartupDrawProbe*)userdata;
    if (probe && command &&
        command->kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE) {
        ++probe->gdat_count;
    }
    return 1;
}

static int dm2_startup_probe_gdat_reject(
    void *userdata,
    const DM2_V1_StartupDrawCommand *command)
{
    DM2StartupDrawProbe *probe = (DM2StartupDrawProbe*)userdata;
    if (probe && command &&
        command->kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE) {
        ++probe->gdat_count;
    }
    return 0;
}

static void dm2_startup_probe_fill(
    void *userdata,
    const DM2_V1_StartupDrawCommand *command)
{
    DM2StartupDrawProbe *probe = (DM2StartupDrawProbe*)userdata;
    if (probe && command &&
        command->kind == DM2_V1_STARTUP_DRAW_FILL_RECT) {
        ++probe->fill_count;
    }
}

static void dm2_startup_probe_outline(
    void *userdata,
    const DM2_V1_StartupDrawCommand *command)
{
    DM2StartupDrawProbe *probe = (DM2StartupDrawProbe*)userdata;
    if (probe && command &&
        command->kind == DM2_V1_STARTUP_DRAW_OUTLINE_RECT) {
        ++probe->outline_count;
    }
}

static void dm2_startup_probe_text(
    void *userdata,
    const DM2_V1_StartupDrawCommand *command)
{
    DM2StartupDrawProbe *probe = (DM2StartupDrawProbe*)userdata;
    if (probe && command &&
        command->kind == DM2_V1_STARTUP_DRAW_TEXT) {
        ++probe->text_count;
    }
}

static int write_tiny_file(const char* path, const char* bytes) {
    FILE* f = fopen(path, "wb");
    if (!f) {
        return 0;
    }
    fputs(bytes, f);
    fclose(f);
    return 1;
}

/* Test-only corpus construction.  Production session writers are deliberately
 * blocked until DM2_GAME_SAVE is ported; this helper makes each artificial
 * D2RS fixture explicit rather than exercising that public production API. */
static __attribute__((unused)) int write_fixture_d2rs_slot(const char *root, uint8_t slot,
                                   const char *name,
                                   const DM2_V1_SessionState *session)
{
    uint8_t payload[DM2_SESSION_MAX_SIZE];
    int payload_size;
    if (!root || !session) return 0;
    payload_size = dm2_v1_session_serialize(session, payload,
                                             sizeof(payload));
    return payload_size > 0 &&
           dm2_sl_save(root, slot, name, payload, (size_t)payload_size) == 0;
}

static __attribute__((unused)) int write_fixture_d2rs_last_session(const char *root, const char *name,
                                           const DM2_V1_SessionState *session)
{
    uint8_t payload[DM2_SESSION_MAX_SIZE];
    int payload_size;
    if (!root || !session) return 0;
    payload_size = dm2_v1_session_serialize(session, payload,
                                             sizeof(payload));
    return payload_size > 0 &&
           dm2_sl_save_last_session(root, name, payload,
                                    (size_t)payload_size) == 0;
}

static __attribute__((unused)) int framebuffer_zone_differs(const unsigned char *a,
                                    const unsigned char *b,
                                    int width,
                                    int height,
                                    int x,
                                    int y,
                                    int w,
                                    int h)
{
    int xx;
    int yy;

    if (!a || !b || width <= 0 || height <= 0 ||
        x < 0 || y < 0 || w <= 0 || h <= 0 ||
        x + w > width || y + h > height) {
        return 0;
    }
    for (yy = 0; yy < h; ++yy) {
        for (xx = 0; xx < w; ++xx) {
            int off = (y + yy) * width + x + xx;
            if (a[off] != b[off]) return 1;
        }
    }
    return 0;
}

static __attribute__((unused)) int framebuffer_zone_has_nonzero(const unsigned char *fb,
                                        int width,
                                        int height,
                                        int x,
                                        int y,
                                        int w,
                                        int h)
{
    int xx;
    int yy;

    if (!fb || width <= 0 || height <= 0 ||
        x < 0 || y < 0 || w <= 0 || h <= 0 ||
        x + w > width || y + h > height) {
        return 0;
    }
    for (yy = 0; yy < h; ++yy) {
        for (xx = 0; xx < w; ++xx) {
            if (fb[(y + yy) * width + x + xx] != 0u) return 1;
        }
    }
    return 0;
}

static __attribute__((unused)) int find_loadable_dm2_object_icon_handle(DM2_V1_BootProfile *profile,
                                                uint32_t *out_handle)
{
    static const uint8_t pools[] = {5, 6, 7, 10};
    size_t p;

    if (out_handle) *out_handle = 0u;
    if (!profile) return 0;
    for (p = 0; p < sizeof(pools) / sizeof(pools[0]); ++p) {
        uint32_t idx;
        for (idx = 0; idx < 64u; ++idx) {
            uint8_t *pixels = NULL;
            int w = 0;
            int h = 0;
            int stride = 0;
            uint32_t handle = dm2_db_make_handle(pools[p], idx);

            if (dm2_v1_boot_object_icon_asset_fetch(profile,
                                                    handle,
                                                    &pixels,
                                                    &w,
                                                    &h,
                                                    &stride) == 0 &&
                pixels && w > 0 && h > 0 && stride > 0) {
                dm2_v1_boot_object_icon_asset_free(pixels);
                if (out_handle) *out_handle = handle;
                return 1;
            }
            dm2_v1_boot_object_icon_asset_free(pixels);
        }
    }
    return 0;
}

static int make_temp_dm2_root(char root[512], char dm2_dir[512]) {
    int dm2_written;

    if (!root || !dm2_dir) return 0;
    root[0] = '\0';
    dm2_dir[0] = '\0';
#ifdef _WIN32
    snprintf(root, 512, ".\\firestaff_dm2_m11_profile_gate_%lu",
             (unsigned long)rand());
    if (TEST_MKDIR(root) != 0) {
        return 0;
    }
#else
    const char *tmpdir = getenv("TMPDIR");
    char tmpl[512];
    char* made;
    int written;

    if (!tmpdir || !tmpdir[0]) tmpdir = "/tmp";
    written = snprintf(tmpl, sizeof(tmpl),
                       "%s/firestaff_dm2_m11_profile_gate_XXXXXX", tmpdir);
    if (written < 0 || (size_t)written >= sizeof(tmpl)) {
        return 0;
    }
    made = mkdtemp(tmpl);
    if (!made) {
        return 0;
    }
    snprintf(root, 512, "%s", made);
#endif
    dm2_written = snprintf(dm2_dir, 512, "%s%s%s", root, TEST_PATH_SEP,
                           "dm2");
    if (dm2_written < 0 || dm2_written >= 512) {
        (void)TEST_RMDIR(root);
        root[0] = '\0';
        dm2_dir[0] = '\0';
        return 0;
    }
    if (TEST_MKDIR(dm2_dir) != 0) {
        (void)TEST_RMDIR(root);
        return 0;
    }
    return 1;
}

static void remove_temp_dm2_root(const char* root, const char* dm2_dir) {
    char graphics[512];
    char dungeon[512];
    snprintf(graphics, sizeof(graphics), "%s%sGRAPHICS.DAT",
             dm2_dir, TEST_PATH_SEP);
    snprintf(dungeon, sizeof(dungeon), "%s%sDUNGEON.DAT",
             dm2_dir, TEST_PATH_SEP);
    remove(graphics);
    remove(dungeon);
    (void)TEST_RMDIR(dm2_dir);
    (void)TEST_RMDIR(root);
}

static int make_temp_save_root(char root[512]) {
    if (!root) return 0;
    root[0] = '\0';
#ifdef _WIN32
    snprintf(root, 512, ".\\firestaff_dm2_m11_resume_%lu",
             (unsigned long)rand());
    return TEST_MKDIR(root) == 0;
#else
    const char *tmpdir = getenv("TMPDIR");
    char tmpl[512];
    char* made;
    int written;

    if (!tmpdir || !tmpdir[0]) tmpdir = "/tmp";
    written = snprintf(tmpl, sizeof(tmpl),
                       "%s/firestaff_dm2_m11_resume_XXXXXX", tmpdir);
    if (written < 0 || (size_t)written >= sizeof(tmpl)) {
        return 0;
    }
    made = mkdtemp(tmpl);
    if (!made) {
        return 0;
    }
    snprintf(root, 512, "%s", made);
    return 1;
#endif
}

static void remove_temp_save_root(const char* root) {
    char path[512];
    int i;
    for (i = 0; i < 10; ++i) {
        snprintf(path, sizeof(path), "%s%sSKSave%02d.dat",
                 root, TEST_PATH_SEP, i);
        remove(path);
    }
    snprintf(path, sizeof(path), "%s%sSKSave.dat", root, TEST_PATH_SEP);
    remove(path);
    snprintf(path, sizeof(path), "%s%sSKSave.bak", root, TEST_PATH_SEP);
    remove(path);
    (void)TEST_RMDIR(root);
}

static __attribute__((unused)) int find_in_bounds_door_pose(DM2_V1_DungeonData* dungeon,
                                    int* level,
                                    int* party_x,
                                    int* party_y) {
    if (!dungeon || !level || !party_x || !party_y) {
        return 0;
    }
    for (int i = 0; i < dungeon->level_count; ++i) {
        if (dungeon->level_widths[i] >= 2 && dungeon->level_heights[i] >= 4) {
            *level = i;
            *party_x = 1;
            *party_y = 3;
            return 1;
        }
    }
    return 0;
}

static void fill_dm2_launch_spec(M11_GameLaunchSpec* spec,
                                 const char* data_dir) {
    memset(spec, 0, sizeof(*spec));
    spec->title = "DUNGEON MASTER II";
    spec->gameId = "dm2";
    spec->sourceId = "dm2";
    spec->dataDir = data_dir;
    spec->rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec->sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
}

static void expect_dm2_startup_layout_contract(void) {
    DM2_V1_StartupRect rect;
    DM2_V1_StartupHit hit;
    DM2_V1_StartupMenu menu;
    DM2_V1_StartupMenuSnapshot snapshot;
    DM2_V1_StartupHostFacts host_facts;
    DM2_V1_BootRuntimeStartupSnapshot boot_snapshot;
    DM2_V1_BootStartupViewModel boot_view_model;
    DM2_V1_BootStartupHostViewReceipt host_view_receipt;
    DM2_V1_BootStartupPackagedFullStartReceipt full_start_package;
    DM2_V1_BootStartupPackagedConsumerReceipt consumer_receipt;
    DM2_V1_StartupMenu restored_menu;
    DM2_V1_StartupAction action;
    DM2_V1_StartupViewReceipt view_receipt;
    DM2_V1_StartupRowKind row_kind = DM2_V1_STARTUP_ROW_NONE;
    DM2_V1_StartupDrawCommand commands[16];
    DM2_V1_StartupDrawExecutor executor;
    DM2StartupDrawProbe draw_probe;
    int command_count;
    char label[64];
    char phase[64];
    char animation[64];
    char save_root[128];
    int startup_active = -1;
    int animation_active = -1;
    int title_frame = -1;
    int title_frame_max = -1;
    int title_ready = -1;
    uint8_t save_slot = 99u;
    int last_session = 0;
    int slot = -1;

    expect_true(dm2_v1_startup_save_path_to_root_slot(
                    "/tmp/firestaff-dm2-test-saves/SKSave.dat",
                    save_root,
                    (int)sizeof(save_root),
                    &save_slot,
                    &last_session) &&
                    strcmp(save_root, "/tmp/firestaff-dm2-test-saves") == 0 &&
                    save_slot == 0u &&
                    last_session == 1,
                "DM2 startup owns SKSave.dat direct resume path parsing");
    expect_true(dm2_v1_startup_save_path_to_root_slot(
                    "/tmp/firestaff-dm2-test-saves/SKSave03.dat",
                    save_root,
                    (int)sizeof(save_root),
                    &save_slot,
                    &last_session) &&
                    strcmp(save_root, "/tmp/firestaff-dm2-test-saves") == 0 &&
                    save_slot == 3u &&
                    last_session == 0,
                "DM2 startup owns SKSaveNN.dat slot path parsing");
    expect_true(!dm2_v1_startup_save_path_to_root_slot(
                    "/tmp/firestaff-dm2-test-saves/SKSave10.dat",
                    save_root,
                    (int)sizeof(save_root),
                    &save_slot,
                    &last_session),
                "DM2 startup rejects out-of-range SKSave slot paths");

    expect_true(!dm2_v1_startup_panel_rect(&rect) &&
                    !dm2_v1_startup_row_rect(0, &rect) &&
                    !dm2_v1_startup_row_highlight_rect(1, &rect),
                "DM2 startup rejects obsolete host panel and row geometry");
    expect_true(!dm2_v1_startup_hit(2, 100, 78, &hit) &&
                    hit.kind == DM2_V1_STARTUP_HIT_NONE && hit.row == -1,
                "DM2 startup rejects host-coordinate hit testing");

    dm2_v1_startup_menu_init(&menu, "/tmp/firestaff-dm2-test-saves");
    expect_true(dm2_v1_startup_menu_refresh(&menu, 1, (1u << 3)),
                "DM2 startup menu refresh accepts resume and slot mask");
    expect_true(menu.row_count == 3,
                "DM2 startup menu counts CONTINUE, slot, and NEW GAME rows");
    expect_true(dm2_v1_startup_menu_snapshot_from_menu(&snapshot, &menu) &&
                    strcmp(snapshot.save_root,
                           "/tmp/firestaff-dm2-test-saves") == 0 &&
                    snapshot.resume_available == 1 &&
                    snapshot.slot_mask == (1u << 3) &&
                    snapshot.row_count == 3 &&
                    snapshot.selected_row == 0,
                "DM2 startup snapshot captures menu state");
    snapshot.selected_row = 7;
    expect_true(dm2_v1_startup_menu_from_snapshot(&snapshot,
                                                  &restored_menu) &&
                    restored_menu.row_count == 3 &&
                    restored_menu.selected_row == 2,
                "DM2 startup snapshot restore clamps stale selection");
    expect_true(dm2_v1_startup_menu_snapshot_row_at(
                    &snapshot,
                    1,
                    &row_kind,
                    &slot) &&
                    row_kind == DM2_V1_STARTUP_ROW_SLOT &&
                    slot == 3,
                "DM2 startup snapshot resolves rows without M11 menu policy");
    expect_true(dm2_v1_startup_menu_snapshot_handle_input(
                    &snapshot,
                    DM2_V1_STARTUP_INPUT_UP,
                    &action) &&
                    snapshot.selected_row == 1 &&
                    action.kind == DM2_V1_STARTUP_ACTION_NONE,
                "DM2 startup snapshot handles input and stores selection");
    hit.kind = DM2_V1_STARTUP_HIT_ROW;
    hit.row = 0;
    expect_true(dm2_v1_startup_menu_snapshot_handle_hit(
                    &snapshot,
                    &hit,
                    &action) &&
                    snapshot.selected_row == 0 &&
                    action.kind == DM2_V1_STARTUP_ACTION_CONTINUE,
                "DM2 startup snapshot handles row hits and stores selection");
    command_count = dm2_v1_startup_presentation_build_from_snapshot(
        &snapshot,
        commands,
        (int)(sizeof(commands) / sizeof(commands[0])));
    expect_true(command_count == 2 &&
                    commands[0].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[0].gdat_field == 4 &&
                    commands[0].frame_owner ==
                        DM2_V1_FRAME_OWNER_STARTUP_TITLE &&
                    commands[1].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[1].gdat_field == 4 &&
                    commands[1].frame_owner ==
                        DM2_V1_FRAME_OWNER_STARTUP_MENU,
                "DM2 startup presentation builds from snapshot");
    command_count = dm2_v1_startup_presentation_build_from_facts(
        "",
        "/tmp/firestaff-dm2-test-saves",
        1,
        (1u << 3),
        9,
        commands,
        (int)(sizeof(commands) / sizeof(commands[0])));
    expect_true(command_count == 2 &&
                    commands[0].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[0].gdat_field == 4 &&
                    commands[0].frame_owner ==
                        DM2_V1_FRAME_OWNER_STARTUP_TITLE &&
                    commands[1].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[1].gdat_field == 4 &&
                    commands[1].frame_owner ==
                        DM2_V1_FRAME_OWNER_STARTUP_MENU,
                "DM2 startup presentation builds directly from runtime facts");
    memset(&host_facts, 0, sizeof(host_facts));
    host_facts.save_root = "";
    host_facts.fallback_save_root = "/tmp/firestaff-dm2-test-saves";
    host_facts.resume_available = 1;
    host_facts.slot_mask = (1u << 3);
    host_facts.selected_row = 9;
    command_count = dm2_v1_startup_presentation_build_from_host_facts(
        &host_facts,
        commands,
        (int)(sizeof(commands) / sizeof(commands[0])));
    expect_true(command_count == 2 &&
                    commands[0].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[0].gdat_field == 4 &&
                    commands[0].frame_owner ==
                        DM2_V1_FRAME_OWNER_STARTUP_TITLE &&
                    commands[1].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[1].gdat_field == 4 &&
                    commands[1].frame_owner ==
                        DM2_V1_FRAME_OWNER_STARTUP_MENU,
                "DM2 startup presentation builds from host facts");
    memset(&boot_snapshot, 0, sizeof(boot_snapshot));
    boot_snapshot.startup_menu_active = 1;
    boot_snapshot.startup_save_root = "/tmp/firestaff-dm2-test-saves";
    boot_snapshot.resume_available = 1;
    boot_snapshot.slot_mask = (1u << 3);
    boot_snapshot.selected_row = 9;
    memset(&view_receipt, 0, sizeof(view_receipt));
    command_count = 0;
    expect_true(dm2_v1_boot_startup_view_model_from_snapshot(
                    &boot_snapshot,
                    commands,
                    (int)(sizeof(commands) / sizeof(commands[0])),
                    &command_count,
                    &view_receipt,
                    phase,
                    (int)sizeof(phase),
                    &startup_active,
                    animation,
                    (int)sizeof(animation),
                    &animation_active,
                    &title_frame,
                    &title_frame_max,
                    &title_ready) &&
                    command_count == 2 &&
                    view_receipt.valid &&
                    view_receipt.command_count == command_count &&
                    view_receipt.render.command_count == command_count &&
                    view_receipt.menu_state.selected_row == 2 &&
                    view_receipt.render.title_gdat_found &&
                    view_receipt.render.hud_overlay_suppressed == 1 &&
                    view_receipt.render.title_backdrop_ready == 1 &&
                    view_receipt.render.resume_menu_ready == 1 &&
                    view_receipt.render.save_slot_menu_ready == 1 &&
                    view_receipt.render.new_game_menu_ready == 1 &&
                    view_receipt.render.full_start_graphics_ready == 1 &&
                    view_receipt.runtime_handoff.startup_menu_active == 1 &&
                    view_receipt.runtime_handoff.runtime_menu_ready == 1 &&
                    view_receipt.runtime_handoff.runtime_action_ready == 0 &&
                    view_receipt.runtime_handoff.first_hud_frame_ready == 0 &&
                    strcmp(view_receipt.runtime_handoff.animation,
                           "dm2-startup-menu") == 0,
                "DM2 boot startup view model carries the presentation view receipt");
    expect_true(dm2_v1_boot_startup_view_model_receipt_from_snapshot(
                    &boot_snapshot,
                    &boot_view_model) &&
                    boot_view_model.command_count == command_count &&
                    boot_view_model.view_receipt.valid &&
                    boot_view_model.view_receipt.render.command_count ==
                        command_count &&
                    boot_view_model.view_receipt.render.hud_overlay_suppressed ==
                        1 &&
                    boot_view_model.title_backdrop_ready == 1 &&
                    boot_view_model.resume_menu_ready == 1 &&
                    boot_view_model.save_slot_menu_ready == 1 &&
                    boot_view_model.new_game_menu_ready == 1 &&
                    boot_view_model.full_start_graphics_ready == 1 &&
                    boot_view_model.title_gdat_asset_ready == 0 &&
                    boot_view_model.full_start_real_asset_ready == 0 &&
                    boot_view_model.full_start_receipt.valid &&
                    boot_view_model.full_start_receipt.startup_menu_active == 1 &&
                    boot_view_model.full_start_receipt.title_frame == 0 &&
                    boot_view_model.full_start_receipt.title_frame_max == 0 &&
                    boot_view_model.full_start_receipt
                            .title_frame_duration_ticks == 0 &&
                    boot_view_model.full_start_receipt.title_cycle_ticks == 1 &&
                    boot_view_model.full_start_receipt
                            .title_frame_start_tick == 0 &&
                    boot_view_model.full_start_receipt
                            .title_next_frame_tick == 1 &&
                    boot_view_model.full_start_receipt
                            .title_cycle_position_tick == 0 &&
                    boot_view_model.full_start_receipt
                            .title_frame_elapsed_ticks == 0 &&
                    boot_view_model.full_start_receipt
                            .title_frame_remaining_ticks == 1 &&
                    boot_view_model.full_start_receipt
                            .title_cycle_remaining_ticks == 1 &&
                    boot_view_model.full_start_receipt
                            .exact_title_timing_ready == 1 &&
                    boot_view_model.full_start_receipt.title_backdrop_ready == 1 &&
                    boot_view_model.full_start_receipt.menu_row_count == 3 &&
                    boot_view_model.full_start_receipt.menu_text_count == 0 &&
                    boot_view_model.full_start_receipt.selectable_text_count == 0 &&
                    boot_view_model.full_start_receipt
                            .selected_highlight_count == 0 &&
                    boot_view_model.full_start_receipt.menu_panel_ready == 1 &&
                    boot_view_model.full_start_receipt
                            .startup_menu_assets_ready == 1 &&
                    boot_view_model.full_start_receipt.hud_overlay_suppressed == 1 &&
                    boot_view_model.full_start_receipt.runtime_menu_ready == 1 &&
                    boot_view_model.full_start_receipt.runtime_action_ready == 0 &&
                    boot_view_model.full_start_receipt.first_hud_frame_ready == 0 &&
                    boot_view_model.full_start_receipt
                            .full_start_graphics_ready == 1 &&
                    boot_view_model.full_start_receipt
                            .full_start_real_asset_ready == 0 &&
                    boot_view_model.host_view_receipt.valid &&
                    boot_view_model.host_view_receipt.draw_startup_menu == 1 &&
                    boot_view_model.host_view_receipt.render_commands_ready == 1 &&
                    boot_view_model.host_view_receipt.menu_state_ready == 1 &&
                    boot_view_model.host_view_receipt.row_selection_ready == 1 &&
                    boot_view_model.host_view_receipt.resume_menu_ready == 1 &&
                    boot_view_model.host_view_receipt.save_slot_menu_ready == 1 &&
                    boot_view_model.host_view_receipt.new_game_menu_ready == 1 &&
                    boot_view_model.host_view_receipt.title_timing_ready == 1 &&
                    boot_view_model.host_view_receipt.title_asset_ready == 1 &&
                    boot_view_model.host_view_receipt.title_menu_ready == 1 &&
                    boot_view_model.host_view_receipt.title_animation_tick == 0 &&
                    boot_view_model.host_view_receipt.title_cycle_ticks == 1 &&
                    boot_view_model.host_view_receipt.title_frame_start_tick == 0 &&
                    boot_view_model.host_view_receipt.title_next_frame_tick == 1 &&
                    boot_view_model.host_view_receipt
                            .title_cycle_position_tick == 0 &&
                    boot_view_model.host_view_receipt
                            .title_frame_elapsed_ticks == 0 &&
                    boot_view_model.host_view_receipt
                            .title_frame_remaining_ticks == 1 &&
                    boot_view_model.host_view_receipt
                            .title_cycle_remaining_ticks == 1 &&
                    boot_view_model.host_view_receipt
                            .exact_title_timing_ready == 1 &&
                    boot_view_model.host_view_receipt.title_gdat_asset_ready == 0 &&
                    boot_view_model.host_view_receipt
                            .full_start_real_asset_ready == 0 &&
                    boot_view_model.host_view_receipt.menu_row_count == 3 &&
                    boot_view_model.host_view_receipt.menu_text_count == 0 &&
                    boot_view_model.host_view_receipt.selectable_text_count == 0 &&
                    boot_view_model.host_view_receipt.selected_highlight_count == 0 &&
                    boot_view_model.host_view_receipt.menu_panel_ready == 1 &&
                    boot_view_model.host_view_receipt.startup_menu_assets_ready == 1 &&
                    boot_view_model.host_view_receipt.hud_overlay_suppressed == 1 &&
                    boot_view_model.host_view_receipt.runtime_menu_ready == 1 &&
                    boot_view_model.host_view_receipt.runtime_action_ready == 0 &&
                    boot_view_model.host_view_receipt.first_hud_frame_ready == 0 &&
                    boot_view_model.host_view_receipt
                            .startup_hud_handoff_ready == 1 &&
                    boot_view_model.host_view_receipt.runtime_handoff_ready == 0 &&
                    boot_view_model.host_view_receipt.m11_host_view_ready == 1 &&
                    strcmp(boot_view_model.host_view_receipt.status_scope,
                           "STARTUP") == 0 &&
                    boot_view_model.host_view_receipt.status == NULL &&
                    strcmp(boot_view_model.phase, "dm2-startup-menu") == 0 &&
                    boot_view_model.startup_active == 1 &&
                    strcmp(boot_view_model.animation,
                           "dm2-startup-menu") == 0 &&
                    boot_view_model.animation_active == 1 &&
                    boot_view_model.title_ready == 1 &&
                    boot_view_model.initialize_v2_runtime == 1 &&
                    boot_view_model.initialize_hud_runtime == 1 &&
                    boot_view_model.initialize_touch_runtime == 1 &&
                    boot_view_model.hud_runtime_ready == 1 &&
                    boot_view_model.runtime_menu_ready == 1 &&
                    boot_view_model.runtime_action_ready == 0 &&
                    boot_view_model.first_hud_frame_ready == 0,
                "DM2 boot owns the startup view model wrapper consumed by M11");
    boot_snapshot.startup_menu_active = 0;
    expect_true(dm2_v1_boot_startup_view_model_receipt_from_snapshot(
                    &boot_snapshot,
                    &boot_view_model) &&
                    boot_view_model.command_count == 0 &&
                    boot_view_model.view_receipt.valid &&
                    boot_view_model.view_receipt.render.command_count == 0 &&
                    boot_view_model.view_receipt.render.hud_overlay_suppressed ==
                        0 &&
                    boot_view_model.view_receipt.runtime_handoff
                            .startup_menu_active == 0 &&
                    strcmp(boot_view_model.phase, "dm2-runtime") == 0 &&
                    boot_view_model.startup_active == 0 &&
                    strcmp(boot_view_model.animation, "dm2-runtime") == 0 &&
                    boot_view_model.animation_active == 0 &&
                    boot_view_model.title_ready == 1 &&
                    boot_view_model.hud_runtime_ready == 1 &&
                    boot_view_model.runtime_menu_ready == 0 &&
                    boot_view_model.runtime_action_ready == 1 &&
                    boot_view_model.first_hud_frame_ready == 1,
                "DM2 boot view model hands off from title/menu to first runtime HUD state");
    boot_snapshot.startup_menu_active = 1;
    expect_true(dm2_v1_boot_startup_host_view_receipt_from_snapshot(
                    &boot_snapshot,
                    &host_view_receipt) &&
                    host_view_receipt.valid &&
                    host_view_receipt.draw_startup_menu == 1 &&
                    host_view_receipt.command_count == command_count &&
                    host_view_receipt.selected_row == 2 &&
                    host_view_receipt.title_timing_ready == 1 &&
                    host_view_receipt.title_asset_ready == 1 &&
                    host_view_receipt.title_menu_ready == 1 &&
                    host_view_receipt.title_animation_tick == 0 &&
                    host_view_receipt.title_cycle_ticks == 1 &&
                    host_view_receipt.title_frame_start_tick == 0 &&
                    host_view_receipt.title_next_frame_tick == 1 &&
                    host_view_receipt.title_cycle_position_tick == 0 &&
                    host_view_receipt.title_frame_elapsed_ticks == 0 &&
                    host_view_receipt.title_frame_remaining_ticks == 1 &&
                    host_view_receipt.title_cycle_remaining_ticks == 1 &&
                    host_view_receipt.exact_title_timing_ready == 1 &&
                    host_view_receipt.title_frame == 0 &&
                    host_view_receipt.title_frame_max == 0 &&
                    host_view_receipt.title_frame_duration_ticks == 0 &&
                    host_view_receipt.menu_row_count == 3 &&
                    host_view_receipt.menu_text_count == 0 &&
                    host_view_receipt.selectable_text_count == 0 &&
                    host_view_receipt.selected_highlight_count == 0 &&
                    host_view_receipt.menu_panel_ready == 1 &&
                    host_view_receipt.startup_menu_assets_ready == 1 &&
                    host_view_receipt.hud_overlay_suppressed == 1 &&
                    host_view_receipt.hud_runtime_ready == 1 &&
                    host_view_receipt.runtime_menu_ready == 1 &&
                    host_view_receipt.runtime_action_ready == 0 &&
                    host_view_receipt.first_hud_frame_ready == 0 &&
                    host_view_receipt.startup_hud_handoff_ready == 1 &&
                    host_view_receipt.runtime_handoff_ready == 0 &&
                    host_view_receipt.m11_host_view_ready == 1 &&
                    host_view_receipt.capture_proof_valid == 1 &&
                    host_view_receipt.capture_proof.valid == 1 &&
                    host_view_receipt.capture_proof.menu_capture_ready == 1 &&
                    host_view_receipt.capture_proof.hud_handoff_capture_ready == 1 &&
                    host_view_receipt.capture_proof.title_capture_ready == 0 &&
                    host_view_receipt.capture_proof.packaged_capture_hash != 0u &&
                    strcmp(host_view_receipt.status_scope, "STARTUP") == 0 &&
                    host_view_receipt.status == NULL &&
                    host_view_receipt.log_line == NULL,
                "DM2 boot host-view receipt keeps startup text unbound");
    expect_true(dm2_v1_boot_startup_packaged_full_start_receipt_from_snapshot(
                    &boot_snapshot,
                    &full_start_package) &&
                    full_start_package.valid &&
                    full_start_package.full_start_valid == 1 &&
                    full_start_package.capture_proof_valid == 1 &&
                    full_start_package.title_frame_start_tick == 0 &&
                    full_start_package.title_next_frame_tick == 1 &&
                    full_start_package.title_gdat_category == 5 &&
                    full_start_package.title_gdat_index == 0 &&
                    full_start_package.title_gdat_field == 4 &&
                    full_start_package.full_start.title_backdrop_ready == 1 &&
                    full_start_package.title_ready == 1 &&
                    full_start_package.hud_overlay_suppressed == 1 &&
                    full_start_package.hud_runtime_ready == 1 &&
                    full_start_package.runtime_menu_ready == 1 &&
                    full_start_package.runtime_action_ready == 0 &&
                    full_start_package.first_hud_frame_ready == 0 &&
                    full_start_package.full_start_graphics_ready == 1 &&
                    full_start_package.menu_capture_ready == 1 &&
                    full_start_package.hud_handoff_capture_ready == 1 &&
                    full_start_package.m11_consumer_ready == 1 &&
                    full_start_package.packaged_full_start_hash != 0u,
                "DM2 packaged full-start receipt joins timing/assets/menu/HUD proof");
    expect_true(dm2_v1_boot_startup_packaged_consumer_receipt_from_snapshot(
                    &boot_snapshot,
                    &consumer_receipt) &&
                    consumer_receipt.valid &&
                    consumer_receipt.packaged_full_start_hash ==
                        full_start_package.packaged_full_start_hash &&
                    consumer_receipt.startup_active == 1 &&
                    consumer_receipt.startup_draw_ready == 1 &&
                    consumer_receipt.startup_draw_command_count ==
                        full_start_package.command_count &&
                    consumer_receipt.startup_title_frame == 0 &&
                    consumer_receipt.startup_title_frame_max == 0 &&
                    consumer_receipt.startup_title_ready == 1 &&
                    consumer_receipt.packaged_title_timing_consumed == 1 &&
                    consumer_receipt.packaged_first_hud_receipt_consumed == 1 &&
                    consumer_receipt.m11_startup_receipt_ready == 1 &&
                    consumer_receipt.runtime_menu_ready == 1 &&
                    consumer_receipt.runtime_action_ready == 0 &&
                    consumer_receipt.first_hud_frame_ready == 0 &&
                    consumer_receipt.startup_draw_menu_capture_ready == 1 &&
                    consumer_receipt.startup_draw_hud_handoff_ready == 1 &&
                    strcmp(consumer_receipt.phase, "dm2-startup-menu") == 0,
                "DM2 packaged consumer receipt gives M11 one startup draw contract");
    boot_snapshot.startup_menu_active = 1;
    expect_true(dm2_v1_startup_presentation_receipt(
                    1,
                    phase,
                    (int)sizeof(phase),
                    &startup_active,
                    animation,
                    (int)sizeof(animation),
                    &animation_active,
                    &title_frame,
                    &title_frame_max,
                    &title_ready) &&
                    strcmp(phase, "dm2-startup-menu") == 0 &&
                    startup_active == 1 &&
                    strcmp(animation, "dm2-startup-menu") == 0 &&
                    animation_active == 1 &&
                    title_frame == 0 &&
                    title_frame_max == 0 &&
                    title_ready == 1,
                "DM2 startup presentation owns active boot receipt fields");
    expect_true(dm2_v1_startup_presentation_receipt(
                    0,
                    phase,
                    (int)sizeof(phase),
                    &startup_active,
                    animation,
                    (int)sizeof(animation),
                    &animation_active,
                    &title_frame,
                    &title_frame_max,
                    &title_ready) &&
                    strcmp(phase, "dm2-runtime") == 0 &&
                    startup_active == 0 &&
                    strcmp(animation, "dm2-runtime") == 0 &&
                    animation_active == 0 &&
                    title_frame == 0 &&
                    title_frame_max == 0 &&
                    title_ready == 1,
                "DM2 startup presentation owns runtime boot receipt fields");
    memset(&draw_probe, 0, sizeof(draw_probe));
    executor.userdata = &draw_probe;
    executor.draw_gdat_image = dm2_startup_probe_gdat;
    executor.fill_rect = dm2_startup_probe_fill;
    executor.outline_rect = dm2_startup_probe_outline;
    executor.draw_text = dm2_startup_probe_text;
    expect_true(dm2_v1_startup_execute_draw_commands(
                    commands,
                    command_count,
                    &executor) &&
                    draw_probe.gdat_count == 2 &&
                    draw_probe.fill_count == 0 &&
                    draw_probe.outline_count == 0 &&
                    draw_probe.text_count == 0,
                "DM2 startup presentation owns draw-command executor dispatch");
    memset(&draw_probe, 0, sizeof(draw_probe));
    executor.userdata = &draw_probe;
    executor.draw_gdat_image = dm2_startup_probe_gdat_reject;
    expect_true(!dm2_v1_startup_execute_draw_commands(
                    commands,
                    command_count,
                    &executor) &&
                    draw_probe.gdat_count == 1,
                "DM2 startup executor fails closed when original GDAT draw rejects");
    executor.draw_gdat_image = dm2_startup_probe_gdat;
    expect_true(dm2_v1_startup_menu_row_at(&menu, 0, &row_kind, &slot) &&
                    row_kind == DM2_V1_STARTUP_ROW_CONTINUE &&
                    slot == -1,
                "DM2 startup menu row 0 is CONTINUE");
    expect_true(dm2_v1_startup_menu_row_at(&menu, 1, &row_kind, &slot) &&
                    row_kind == DM2_V1_STARTUP_ROW_SLOT &&
                    slot == 3,
                "DM2 startup menu row 1 is LOAD SLOT 03");
    expect_true(dm2_v1_startup_menu_move_selected(&menu, 8) &&
                    menu.selected_row == 2,
                "DM2 startup menu movement clamps at NEW GAME");
    expect_true(dm2_v1_startup_menu_handle_input(
                    &menu,
                    DM2_V1_STARTUP_INPUT_ACCEPT,
                    &action) &&
                    action.kind == DM2_V1_STARTUP_ACTION_NEW_GAME &&
                    action.row == 2 &&
                    action.slot == -1,
                "DM2 startup menu Accept reports NEW GAME");
    expect_true(dm2_v1_startup_menu_handle_input(
                    &menu,
                    DM2_V1_STARTUP_INPUT_UP,
                    &action) &&
                    menu.selected_row == 1 &&
                    action.kind == DM2_V1_STARTUP_ACTION_NONE &&
                    dm2_v1_startup_menu_handle_input(
                        &menu,
                        DM2_V1_STARTUP_INPUT_ACTION,
                        &action) &&
                    action.kind == DM2_V1_STARTUP_ACTION_LOAD_SLOT &&
                    action.slot == 3,
                "DM2 startup menu Up/Action reports LOAD SLOT");
    expect_true(dm2_v1_startup_menu_handle_input(
                    &menu,
                    DM2_V1_STARTUP_INPUT_UP,
                    &action) &&
                    menu.selected_row == 0 &&
                    dm2_v1_startup_menu_handle_input(
                        &menu,
                        DM2_V1_STARTUP_INPUT_ACCEPT,
                        &action) &&
                    action.kind == DM2_V1_STARTUP_ACTION_CONTINUE,
                "DM2 startup menu Up/Accept reports CONTINUE");
    expect_true(dm2_v1_startup_menu_handle_input(
                    &menu,
                    DM2_V1_STARTUP_INPUT_BACK,
                    &action) &&
                    action.kind == DM2_V1_STARTUP_ACTION_RETURN_TO_LAUNCHER &&
                    action.row == menu.selected_row,
                "DM2 startup menu Back reports launcher return");
    hit.kind = DM2_V1_STARTUP_HIT_PANEL;
    hit.row = -1;
    expect_true(dm2_v1_startup_menu_handle_hit(&menu, &hit, &action) &&
                    action.kind == DM2_V1_STARTUP_ACTION_NONE &&
                    action.row == menu.selected_row,
                "DM2 startup menu panel hit is consumed through DM2 API");
    hit.kind = DM2_V1_STARTUP_HIT_ROW;
    hit.row = 1;
    expect_true(dm2_v1_startup_menu_handle_hit(&menu, &hit, &action) &&
                    menu.selected_row == 1 &&
                    action.kind == DM2_V1_STARTUP_ACTION_LOAD_SLOT &&
                    action.row == 1 &&
                    action.slot == 3,
                "DM2 startup menu row hit activates through DM2 API");
    expect_true(!dm2_v1_startup_row_label(DM2_V1_STARTUP_ROW_CONTINUE,
                                          -1,
                                          label,
                                          (int)sizeof(label)) &&
                    label[0] == '\0' &&
                    !dm2_v1_startup_row_label(DM2_V1_STARTUP_ROW_SLOT,
                                               3,
                                               label,
                                               (int)sizeof(label)),
                "DM2 startup rejects host-authored row labels");
    command_count = dm2_v1_startup_presentation_build(
        &menu,
        commands,
        (int)(sizeof(commands) / sizeof(commands[0])));
    expect_true(command_count == 2,
                "DM2 startup presentation emits both logical menu owners");
    expect_true(commands[0].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[0].gdat_category == 5 &&
                    commands[0].gdat_index == 0 &&
                    commands[0].gdat_field == 4 &&
                    commands[0].rect.w == 320 &&
                    commands[0].rect.h == 200,
                "DM2 startup presentation owns original GDAT menu surface command");
    expect_true(commands[0].frame_owner == DM2_V1_FRAME_OWNER_STARTUP_TITLE &&
                    commands[1].kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE &&
                    commands[1].gdat_field == 4 &&
                    commands[1].frame_owner == DM2_V1_FRAME_OWNER_STARTUP_MENU,
                "DM2 startup presentation keeps both owners on the menu surface");
    menu.selected_row = 9;
    expect_true(dm2_v1_startup_menu_refresh(&menu, 0, 0u) &&
                    menu.row_count == 1 &&
                    menu.selected_row == 0 &&
                    dm2_v1_startup_menu_handle_input(
                        &menu,
                        DM2_V1_STARTUP_INPUT_ACCEPT,
                        &action) &&
                    action.kind == DM2_V1_STARTUP_ACTION_NEW_GAME,
                "DM2 startup refresh clamps stale selection after slots disappear");
}

static void check_incomplete_required_files_block_m11(const char* label,
                                                      int seed_graphics,
                                                      int seed_dungeon) {
    char root[512];
    char dm2_dir[512];
    char path[512];
    DM2_V1_BootProfile preflight;
    M11_GameLaunchSpec spec;
    static M11_GameViewState view;

    expect_true(make_temp_dm2_root(root, dm2_dir),
                "created isolated DM2 incomplete-data root");
    if (!root[0] || !dm2_dir[0]) return;
    if (seed_graphics) {
        snprintf(path, sizeof(path), "%s%sGRAPHICS.DAT", dm2_dir, TEST_PATH_SEP);
        expect_true(write_tiny_file(path, "not-real-dm2-graphics"),
                    "seeded synthetic GRAPHICS.DAT");
    }
    if (seed_dungeon) {
        snprintf(path, sizeof(path), "%s%sDUNGEON.DAT", dm2_dir, TEST_PATH_SEP);
        expect_true(write_tiny_file(path, "not-real-dm2-dungeon"),
                    "seeded synthetic DUNGEON.DAT");
    }

    dm2_v1_boot_profile_init(&preflight);
    if (seed_graphics && seed_dungeon) {
        expect_true(dm2_v1_boot_scan_assets(&preflight, root) != 0,
                    "preflight rejects both synthetic DM2 lookalike files");
        expect_true(preflight.assets_verified == 0,
                    "preflight refuses unverified synthetic DM2 pair");
    } else {
        expect_true(dm2_v1_boot_scan_assets(&preflight, root) != 0,
                    "preflight refuses incomplete DM2 required file pair");
        expect_true(preflight.assets_verified == 0,
                    "incomplete DM2 profile is not hash verified");
    }
    dm2_v1_boot_cleanup(&preflight);

    fill_dm2_launch_spec(&spec, root);
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec) == 0,
                label);
    expect_true(view.active == 0,
                "M11 incomplete/unverified DM2 launch leaves view inactive");
    expect_true(view.dm2BootProfile == NULL,
                "M11 incomplete/unverified DM2 launch does not retain boot profile");
    expect_true(view.dm2World == NULL,
                "M11 incomplete/unverified DM2 launch does not retain world pointer");
    expect_true(view.sourceKind != M11_GAME_SOURCE_DM2_BOOT,
                "M11 incomplete/unverified DM2 launch does not claim DM2 boot source");
    expect_true(view.lastOutcome[0] == '\0',
                "M11 keeps the unbound DM2 launch blocker status silent");
    M11_GameView_Shutdown(&view);
    remove_temp_dm2_root(root, dm2_dir);
}

static const char* dm2_data_dir(void) {
    const char* data_dir = getenv("FIRESTAFF_DM2_V1_DATA_DIR");
    static char default_data_dir[PATH_MAX];
    if (!data_dir || !data_dir[0]) {
        data_dir = getenv("FIRESTAFF_DM2_CANONICAL_DIR");
    }
    /* Keep the M11 gate aligned with the public DM2 real-data convention
     * used by the other corpus probes and by the launcher smoke command.
     * This is a selected original-data root, not a fallback fixture path. */
    if (!data_dir || !data_dir[0]) {
        data_dir = getenv("FIRESTAFF_DM2_DATA_DIR");
    }
    if (data_dir && data_dir[0]) {
        return data_dir;
    }
    /* A local original-data install is not a fixture.  Discover the normal
     * Firestaff data root so this real-data regression actually executes in
     * developer builds; hash admission below still rejects everything else
     * and CI without user data remains skip-safe. */
    {
        const char *home = getenv("HOME");
        int written;
        if (!home || !home[0]) return NULL;
        written = snprintf(default_data_dir, sizeof(default_data_dir),
                           "%s/.firestaff/data/dm2", home);
        if (written <= 0 || (size_t)written >= sizeof(default_data_dir))
            return NULL;
    }
    return default_data_dir;
}

static int dm2_data_dir_is_explicit(void) {
    static const char* const names[] = {
        "FIRESTAFF_DM2_V1_DATA_DIR",
        "FIRESTAFF_DM2_CANONICAL_DIR",
        "FIRESTAFF_DM2_DATA_DIR"
    };
    size_t i;

    for (i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        const char* value = getenv(names[i]);
        if (value && value[0] != '\0') {
            return 1;
        }
    }
    return 0;
}

static int dm2_data_root_exists(const char *data_dir) {
    struct stat info;
    char root[PATH_MAX];
    const char *member;
    size_t length;

    if (!data_dir || !data_dir[0]) return 0;
    member = strstr(data_dir, "::");
    length = member ? (size_t)(member - data_dir) : strlen(data_dir);
    if (length == 0u || length >= sizeof(root)) return 0;
    memcpy(root, data_dir, length);
    root[length] = '\0';
    return stat(root, &info) == 0;
}

static int dm2_test_paths_name_same_file(const char *left, const char *right) {
    struct stat left_stat;
    struct stat right_stat;
    if (!left || !right || stat(left, &left_stat) != 0 ||
        stat(right, &right_stat) != 0) {
        return 0;
    }
#ifdef _WIN32
    return left_stat.st_size == right_stat.st_size &&
           left_stat.st_mtime == right_stat.st_mtime;
#else
    return left_stat.st_dev == right_stat.st_dev &&
           left_stat.st_ino == right_stat.st_ino;
#endif
}

/* The launcher scanner may be pointed at a DOS install root while the
 * authenticated pair lives in its original DATA/ subdirectory. Keep this as
 * a real-data-only boundary test: M12 must hand M11 the selected source owner
 * (the matched archive or the owning loose directory), never merely the
 * configured scan root. SKULL.ASM T560 owns DUNGEON.DAT;
 * dm2_v1_boot_scan_assets() is the corresponding hash-first Firestaff entry.
 */
static void expect_m12_dm2_verified_launch(const char* data_dir,
                                           const char* expected_asset_root) {
    M12_StartupMenuState menu;
    M12_StartupMenuInitOptions options;
    M11_GameViewState launched_view;
    const M12_AssetVersionStatus* selected_version = NULL;
    const char* runtime_dir;
    char selected_asset_root[FSP_PATH_MAX] = {0};
    int pc_version;

    if (!data_dir || !data_dir[0]) return;
    memset(&options, 0, sizeof(options));
    options.skipScreenshotGalleryScan = 1;
    M12_StartupMenu_InitWithOptions(&menu, data_dir, "dm2", &options);
    /* This probe is specifically the authenticated PC-DOS corpus.  Do not
     * inherit a player's persisted FM Towns/Amiga selection and then mistake
     * its unavailable platform card for a failed DOS launch. */
    pc_version = M12_AssetStatus_FindFirstMatchedVersionForArchitecture(
        &menu.assetStatus, "dm2", M12_ARCH_PC);
    expect_true(pc_version >= 0,
                "M12 classifies the admitted DM2 corpus as PC-DOS");
    if (pc_version >= 0) {
        menu.gameOptions[2].architectureIndex = M12_ARCH_PC;
        menu.gameOptions[2].versionIndex = pc_version;
        selected_version = M12_AssetStatus_GetVersion(
            &menu.assetStatus, "dm2", (size_t)pc_version);
        if (selected_version && selected_version->matchedPath[0]) {
            const char* member = strstr(selected_version->matchedPath, "::");
            if (member) {
                size_t owner_length = (size_t)(member -
                                               selected_version->matchedPath);
                if (owner_length < sizeof(selected_asset_root)) {
                    memcpy(selected_asset_root,
                           selected_version->matchedPath, owner_length);
                    selected_asset_root[owner_length] = '\0';
                }
            } else {
                (void)FSP_ParentDir(selected_asset_root,
                                    sizeof(selected_asset_root),
                                    selected_version->matchedPath);
            }
        }
    }
    runtime_dir = M12_AssetStatus_GetRuntimeDataDir(&menu.assetStatus, "dm2");
    expect_true(M12_AssetStatus_GameAvailable(&menu.assetStatus, "dm2") == 1,
                "M12 finds the real DM2 DOS pair before launch");
    expect_true(runtime_dir && runtime_dir[0] != '\0',
                "M12 publishes a DM2 runtime data directory");
    /* M12 owns an original archive by its outer source path; M11 resolves
     * the authenticated DATA member only when it opens the native reader.
     * A loose install, on the other hand, is handed off as its physical
     * asset directory.  Both are no-extraction source-owner contracts. */
    if (expected_asset_root && strstr(expected_asset_root, "::") != NULL) {
        size_t archive_length = (size_t)(strstr(expected_asset_root, "::") -
                                         expected_asset_root);
        expect_true(runtime_dir && strlen(runtime_dir) == archive_length &&
                        strncmp(runtime_dir, expected_asset_root,
                                archive_length) == 0,
                    "M12 hands M11 the authenticated DM2 archive owner");
    } else {
        expect_true(dm2_test_paths_name_same_file(runtime_dir,
                                                  expected_asset_root),
                    "M12 hands M11 the authenticated loose DM2 asset directory");
    }

    /* Main card -> verified platform card -> Original presentation card.
     * The card flow deliberately requires both consent steps before launch. */
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    expect_true(menu.gameCardFlowStage == 0,
                "DM2 main card reaches verified platform choices");
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    expect_true(menu.gameCardFlowStage == 1,
                "verified DM2 platform card reaches presentation choices");
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    expect_true(menu.launchRequested == 1,
                "verified DM2 M12 launch row requests M11 handoff");

    M11_GameView_Init(&launched_view);
    expect_true(M11_GameView_OpenSelectedMenuEntry(&launched_view, &menu) == 1,
                "M12 verified DM2 launch reaches the M11 boot owner");
    expect_true(launched_view.sourceKind == M11_GAME_SOURCE_DM2_BOOT &&
                    launched_view.dm2BootProfile != NULL,
                "M12 DM2 launch retains the verified boot profile");
    expect_true(launched_view.dm2BootProfile && selected_asset_root[0] &&
                    strcmp(((DM2_V1_BootProfile*)launched_view.dm2BootProfile)->asset_root,
                           selected_asset_root) == 0,
                "M11 resolves the exact M12-selected DM2 asset owner");
    M11_GameView_Shutdown(&launched_view);
}

static int append_blob(uint8_t *dst, size_t cap, size_t *pos,
                       const void *src, size_t n)
{
    if (!dst || !pos || !src || *pos > cap || n > cap - *pos) return 0;
    memcpy(dst + *pos, src, n);
    *pos += n;
    return 1;
}

static void write_i32_le(uint8_t out[4], int value)
{
    uint32_t v = (uint32_t)value;
    out[0] = (uint8_t)(v & 0xFFu);
    out[1] = (uint8_t)((v >> 8) & 0xFFu);
    out[2] = (uint8_t)((v >> 16) & 0xFFu);
    out[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void write_u32_le(uint8_t out[4], uint32_t value)
{
    out[0] = (uint8_t)(value & 0xFFu);
    out[1] = (uint8_t)((value >> 8) & 0xFFu);
    out[2] = (uint8_t)((value >> 16) & 0xFFu);
    out[3] = (uint8_t)((value >> 24) & 0xFFu);
}

static int write_original_resume_slot(const char *save_root,
                                      uint8_t slot,
                                      const char *name,
                                      const DM2_GameStateBlock *gs,
                                      const DM2_ChampionRecord *champ,
                                      const DM2_MinionTable *minions)
{
    uint8_t payload[768];
    uint8_t enc_gs[DM2_GAME_STATE_BLOCK_SIZE];
    uint8_t champ_mask[261];
    uint8_t enc_champ[261];
    uint8_t size_le[4];
    size_t pos = 0u;
    int gs_n;
    int champ_n;

    if (!save_root || !gs || !champ) return 0;
    gs_n = dm2_suppress_encode_gamestate(gs, enc_gs, sizeof(enc_gs));
    if (gs_n <= 0) return 0;
    dm2_suppress_champion_mask(champ_mask);
    champ_n = dm2_suppress_encode_champion(champ,
                                           champ_mask,
                                           enc_champ,
                                           sizeof(enc_champ));
    if (champ_n <= 0) return 0;

    if (!append_blob(payload, sizeof(payload), &pos, "D2RS", 4)) return 0;
    write_i32_le(size_le, gs_n);
    if (!append_blob(payload, sizeof(payload), &pos, size_le, 4)) return 0;
    if (!append_blob(payload, sizeof(payload), &pos, enc_gs,
                     (size_t)gs_n)) return 0;
    write_i32_le(size_le, champ_n);
    if (!append_blob(payload, sizeof(payload), &pos, size_le, 4)) return 0;
    if (!append_blob(payload, sizeof(payload), &pos, enc_champ,
                     (size_t)champ_n)) return 0;
    if (minions && minions->count > 0u) {
        uint8_t minion_blob[4u + DM2_MAX_MINIONS * 8u];
        size_t minion_pos = 0u;
        uint8_t count = minions->count > DM2_MAX_MINIONS
                            ? DM2_MAX_MINIONS
                            : minions->count;
        write_i32_le(minion_blob, (int)count);
        minion_pos = 4u;
        for (int i = 0; i < (int)count; i++) {
            write_u32_le(minion_blob + minion_pos,
                         minions->entries[i].object_id);
            write_u32_le(minion_blob + minion_pos + 4u,
                         minions->entries[i].owner_champion);
            minion_pos += 8u;
        }
        if (!append_blob(payload, sizeof(payload), &pos, "MIN0", 4)) {
            return 0;
        }
        write_i32_le(size_le, (int)minion_pos);
        if (!append_blob(payload, sizeof(payload), &pos, size_le, 4)) {
            return 0;
        }
        if (!append_blob(payload, sizeof(payload), &pos, minion_blob,
                         minion_pos)) {
            return 0;
        }
    }

    return dm2_sl_save(save_root, slot, name, payload, pos) == 0;
}

int main(void) {
#ifndef _WIN32
    signal(SIGALRM, alarm_handler);
    alarm(20);
#endif
    const char* data_dir = dm2_data_dir();
    DM2_V1_BootProfile preflight;
    M11_GameLaunchSpec spec;
    static M11_GameViewState view;
    M11_BootProbeReceipt boot_receipt;
    DM2_V1_BootStartupHostViewReceipt host_view_receipt;
    DM2_V1_BootStartupPackagedFullStartReceipt full_start_package;
    DM2_V1_BootStartupPackagedConsumerReceipt consumer_receipt;
    DM2_V1_BootStartupHostFrameReceipt host_frame_receipt;
    DM2_V1_BootStartupRenderOwnershipReceipt ownership_receipt;
    DM2_V1_BootStartupRealVisualCaptureReceipt real_visual_capture;
    DM2_V1_ViewportM11FrameReceipt dm2_frame_receipt;
    DM2_V1_BootProfile* profile;
    DM2_V1_BootChampionDyn4Receipt champion_dyn4;
    DM2_V1_BootChampionDyn4RosterReceipt champion_dyn4_roster;
    DM2_V1_BootChampionSelectionCensus prepared_mirror_roster;
    DM2_V1_G1ChampionMirrorReceipt champion_mirrors;
    DM2_V1_BootChampionSelectionCandidate champion_candidate;
    DM2_V1_BootNewGameChampionAdmissionReceipt champion_admission;
    DM2_V1_BootNewGameFirstChampionReceipt first_champion;
    DM2_V1_BootNewGamePartySelection party_selections[2];
    DM2_V1_BootNewGamePartyReceipt source_party;
    DM2_V1_BootNewGamePossessionReceipt source_possessions;
    DM2_V1_BootNewGameTransactionReceipt source_transaction;
    DM2_V1_BootNewGameTransactionReceipt arranged_transaction;
    DM2_V1_GameLoadWorldOwner new_game_world_owner;
    DM2_V1_GameLoadWorldOwner incremental_new_game_world_owner;
    DM2_V1_GameLoadWorldOwner preselection_move_world_owner;
    DM2_V1_GameLoadWorldOwner static_caii_world_owner;
    DM2_V1_GameLoadWorldOwner tampered_new_game_world_owner;
    DM2_V1_GameLoadWorldOwner timer_process_world_owner;
    DM2_V1_GameLoadRuntimeSessionCandidate runtime_session_candidate;
    DM2_V1_GameLoadRuntimeSessionCandidate door_actuator_candidate;
    DM2_V1_GameLoadRuntimeSessionCandidate ench_power_candidate;
    DM2_V1_GameLoadRuntimeSessionCandidate poison_candidate;
    DM2_V1_SkprojectChangeCurrentMapReceipt runtime_candidate_map_context_before;
    const DM2_V1_GameLoadWorldOwner *profile_new_game_owner;
    const DM2_V1_GameLoadRuntimeSessionCandidate *profile_runtime_candidate;
    DM2_V1_GameLoadWorldOwner *profile_preselection_turn_owner;
    DM2_V1_GameLoadActuatorGeneratorReceipt new_game_generators;
    DM2_V1_GameLoadActuateReceipt new_game_actuate;
    DM2_V1_TimerEntry new_game_actuate_timer;
    DM2_V1_GameLoadDoorStepReceipt new_game_door_step;
    DM2_V1_GameLoadTimerProcessReceipt new_game_timer_process;
    DM2_V1_GameLoadCandidateTimerProcessReceipt ench_power_timer_receipt;
    DM2_V1_GameLoadCandidateTimerProcessReceipt poison_timer_receipt;
    DM2_V1_TimerEntry new_game_door_step_timer;
    uint32_t runtime_candidate_source_hash_before;
    uint8_t runtime_candidate_db4_byte_before = 0u;
    uint8_t runtime_candidate_db4_byte_mutated = 0u;
    int runtime_candidate_db4_mutated = 0;
    int runtime_candidate_other_map = -1;
    int runtime_candidate_column_prefix = 0;
    int runtime_candidate_expected_alternate = 0;
    uint32_t runtime_candidate_clone_hash_before = 0u;
    uint32_t runtime_candidate_db4_hash_before = 0u;
    uint32_t runtime_candidate_hash_before_reinit = 0u;
    const uint8_t *runtime_candidate_bytes_before_failed_reinit = NULL;
    int16_t runtime_candidate_display_map_before = -1;
    int16_t runtime_candidate_display_x_before = -1;
    int16_t runtime_candidate_display_y_before = -1;
    uint8_t runtime_candidate_display_direction_before = 0u;
    int runtime_candidate_display_alternate_before = 0;
    DM2_V1_GameLoadSpatialQueryReceipt runtime_candidate_spatial_query;
    DM2_V1_GameLoadMoveClassificationReceipt runtime_candidate_move_query;
    DM2_V1_GameLoadMoverecSquareReceipt runtime_candidate_moverec_square;
    DM2_V1_RuntimeGameLoadCandidateHandoffReceipt runtime_candidate_handoff;
    DM2_V1_RuntimeGameLoadCandidateViewReceipt runtime_candidate_view;
    int runtime_candidate_first_timer_valid = 0;
    uint8_t runtime_candidate_first_timer_type = 0u;
    uint8_t runtime_candidate_first_timer_actor = 0u;
    int16_t runtime_candidate_first_timer_value_a = 0;
    int16_t runtime_candidate_first_timer_value_b = 0;
    int16_t runtime_candidate_first_timer_reserved = 0;
    int runtime_candidate_spatial_candidate_index = -1;
    int16_t runtime_candidate_spatial_x = -1;
    int16_t runtime_candidate_spatial_y = -1;
    uint32_t runtime_candidate_spatial_handle = 0xffffu;
    int runtime_candidate_move_direct_admitted = 0;
    uint8_t runtime_candidate_source_creature_before[16];
    uint8_t runtime_candidate_source_slot_before[DM2_V1_CAII_SLOT_SIZE];
    int runtime_candidate_source_slot_index = -1;
    int new_game_generators_result;
    int new_game_owner_initialized;
    int new_game_noop_map = -1;
    int new_game_noop_x = -1;
    int new_game_noop_y = -1;
    int new_game_floor_map = -1;
    int new_game_floor_x = -1;
    int new_game_floor_y = -1;
    int new_game_pit_map = -1;
    int new_game_pit_x = -1;
    int new_game_pit_y = -1;
    int new_game_pit_raw_before = -1;
    int new_game_tele_map = -1;
    int new_game_tele_x = -1;
    int new_game_tele_y = -1;
    int new_game_tele_raw_before = -1;
    int new_game_db2_floor_map = -1;
    int new_game_db2_floor_x = -1;
    int new_game_db2_floor_y = -1;
    int16_t new_game_db2_floor_link = DM2_V1_RECORD_HANDLE_NULL;
    int new_game_db2_pit_map = -1;
    int new_game_db2_pit_x = -1;
    int new_game_db2_pit_y = -1;
    int16_t new_game_db2_pit_link = DM2_V1_RECORD_HANDLE_NULL;
    int new_game_door_map = -1;
    int new_game_door_x = -1;
    int new_game_door_y = -1;
    int16_t new_game_door_link = DM2_V1_RECORD_HANDLE_NULL;
    uint8_t new_game_door_direction = 0u;
    int new_game_door_found = 0;
    int new_game_push_button_map = -1;
    int new_game_push_button_x = -1;
    int new_game_push_button_y = -1;
    int new_game_push_button_found = 0;
    int new_game_cross_map_map = -1;
    int new_game_cross_map_x = -1;
    int new_game_cross_map_y = -1;
    uint8_t new_game_cross_map_direction = 0u;
    int new_game_cross_map_target_map = -1;
    int new_game_cross_map_target_x = -1;
    int new_game_cross_map_target_y = -1;
    uint8_t new_game_cross_map_target_direction = 0u;
    uint8_t new_game_expected_wall_gfx[16];
    uint8_t new_game_expected_floor_gfx[16];
    uint8_t new_game_expected_door_ornate_gfx[16];
    int new_game_expected_wall_count = -1;
    int new_game_expected_floor_count = -1;
    int new_game_expected_door_ornate_count = -1;
    int new_game_cross_map_count = 0;
    int new_game_cross_map_found = 0;
    int new_game_counter_map = -1;
    int new_game_counter_x = -1;
    int new_game_counter_y = -1;
    uint8_t new_game_counter_direction = 0u;
    int new_game_counter_count = 0;
    int new_game_counter_found = 0;
    int new_game_relay_map = -1;
    int new_game_relay_x = -1;
    int new_game_relay_y = -1;
    uint8_t new_game_relay_direction = 0u;
    uint8_t new_game_relay_action = 0u;
    int new_game_relay_count = 0;
    int new_game_relay_messages = 0;
    int new_game_relay_found = 0;
    int new_game_finite_relay_map = -1;
    int new_game_finite_relay_x = -1;
    int new_game_finite_relay_y = -1;
    uint8_t new_game_finite_relay_direction = 0u;
    int new_game_finite_relay_count = 0;
    int new_game_finite_relay_found = 0;
    DM2_V1_BootChampionSelectionCensus champion_census;
    DM2_V1_FileHeaderRuntimeMapReceipt file_header_map;
    DM2_V1_FileHeaderWorldInteractionReceipt file_header_world;
    DM2_V1_BootNewGameEntranceReceipt new_game_entrance;
    DM2_V1_G1RuntimeMapDoorReceipt file_header_doors;
    DM2_V1_FileHeaderRuntimeTeleporterReceipt file_header_teleporters;
    DM2_V1_G1RuntimeMapActuatorReceipt file_header_actuators;
    DM2_V1_FileHeaderRuntimeSceneCensus file_header_census;
    DM2_V1_FileHeaderRuntimeTileCensus file_header_tiles;
    unsigned char framebuffer[320 * 200];
    unsigned char title_framebuffer[320 * 200];
    unsigned char framebuffer_without_hand[320 * 200] __attribute__((unused));
    char direct_save_root[512] __attribute__((unused)) = {0};
    char direct_save_path[512] __attribute__((unused)) = {0};
    char save_root[512];
    char save_path[512];
    DM2_V1_SessionState direct_session __attribute__((unused));
    DM2_V1_SessionState resume_session __attribute__((unused));
    uint32_t loadable_icon_handle __attribute__((unused)) = 0u;
    uint32_t raw_hash = 0xFFFFFFFFu;
    uint32_t raw_byte_count = 0xFFFFFFFFu;
    uint32_t title_raw_hash = 0u;
    uint32_t title_raw_byte_count = 0u;
    uint32_t menu_raw_hash = 0u;
    uint32_t menu_raw_byte_count = 0u;
    uint32_t champion_selection_identity_zero = 0u;
    uint32_t source_dungeon_hash_before_owner = 0u;
    const uint8_t *source_dungeon_bytes_before_owner = NULL;
    int source_dungeon_size_before_owner = 0;
    const uint8_t *source_sound_bytes_before_owner = NULL;
    size_t source_sound_size_before_owner = 0u;

    expect_dm2_startup_layout_contract();
    expect_true(!dm2_v1_boot_gdat_raw_asset_proof(NULL,
                                                   5,
                                                   0,
                                                   1,
                                                   0x32545257u,
                                                   &raw_hash,
                                                   &raw_byte_count) &&
                    raw_hash == 0u && raw_byte_count == 0u,
                "DM2 M11 raw GDAT proof rejects an unowned byte range");

    check_incomplete_required_files_block_m11(
        "M11 blocks DM2 launch when GRAPHICS.DAT is present without DUNGEON.DAT",
        1, 0);
    check_incomplete_required_files_block_m11(
        "M11 blocks DM2 launch when DUNGEON.DAT is present without GRAPHICS.DAT",
        0, 1);
    check_incomplete_required_files_block_m11(
        "M11 blocks DM2 launch when required filenames exist but hashes are unknown",
        1, 1);

    if (!data_dir || !data_dir[0]) {
        puts("skip: no DM2 data directory configured");
        return g_failures == 0 ? 0 : 1;
    }

    /* CI explicitly supplies the canonical archive path even on public
     * runners where licensed media is absent. Missing media is a skip; an
     * existing but unrecognized archive remains a hard failure below. */
    if (!dm2_data_root_exists(data_dir)) {
        printf("skip: DM2 data is not installed at %s\n", data_dir);
        return 77;
    }

    dm2_v1_boot_profile_init(&preflight);
    if (dm2_v1_boot_scan_assets(&preflight, data_dir) != 0 ||
        !preflight.assets_verified) {
        dm2_v1_boot_cleanup(&preflight);
        if (dm2_data_dir_is_explicit()) {
            fprintf(stderr,
                    "FAIL: explicit DM2 data directory is not a hash-verified V1 corpus: %s\n",
                    data_dir);
            return 1;
        }
        printf("skip: no hash-verified DM2 V1 profile at %s\n", data_dir);
        return g_failures == 0 ? 0 : 1;
    }

    expect_m12_dm2_verified_launch(data_dir, preflight.asset_root);

    fill_dm2_launch_spec(&spec, data_dir);

    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec),
                "M11 DM2 verified-profile start succeeds");
    expect_true(view.active == 1, "M11 view is active");
    expect_true(view.startedFromLauncher == 1, "M11 marks launcher start");
    expect_true(view.sourceKind == M11_GAME_SOURCE_DM2_BOOT,
                "M11 source kind is DM2 boot");
    expect_true(strcmp(view.sourceId, "dm2") == 0,
                "M11 source id is dm2");
    expect_true(view.dm2BootProfile != NULL,
                "M11 stores a DM2 boot profile");
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    expect_true(view.dm2World != NULL,
                "M11 stores the DM2 V1 world pointer");
    expect_true(view.dm2State.level_loaded == 0,
                "M11 DM2 keeps parsed File_header data out of live gameplay before GAME_LOAD");
    {
        DM2_V1_SessionState new_game_session;
        memset(&new_game_session, 0xA5, sizeof(new_game_session));
        expect_true(dm2_v1_new_game_flow(&new_game_session,
                                         view.dm2BootProfile) ==
                        DM2_FLOW_GAME_LOAD_REQUIRED &&
                        ((const unsigned char *)&new_game_session)[0] == 0xA5,
                    "M11-mounted original DM2 data reaches GAME_LOAD without a synthetic New Game session");
    }
    expect_true(dm2_v1_sound_playback_backend_bound(),
                "M11 DM2 binds playback only after the verified boot profile");
    /* File_header::w8 is the only source pose owner.  The assertion below
     * derives it from the mounted hash-admitted bytes, including map-0's
     * real descriptor bounds; it never relies on a copied test pose. */
    expect_true(view.dm2State.party_x == 0 && view.dm2State.party_y == 0 &&
                view.dm2State.party_dir == 0 && view.dm2State.tick_count == 0,
                "M11 DM2 does not expose a source pose as a live party before GAME_LOAD");
    expect_true(dm2_v1_runtime_has_dungeon_data() == 1,
                "DM2 V1 runtime singleton has the boot profile");
    expect_true(profile && profile->dungeon_data &&
                    dm2_test_dos_file_header_pose_matches_loaded(
                        profile,
                        (const DM2_V1_DungeonData *)profile->dungeon_data) &&
                    dm2_v1_runtime_get_party_x() ==
                        ((const DM2_V1_DungeonData *)profile->dungeon_data)->initial_party_x &&
                    dm2_v1_runtime_get_party_y() ==
                        ((const DM2_V1_DungeonData *)profile->dungeon_data)->initial_party_y &&
                    dm2_v1_runtime_get_party_dir() ==
                        ((const DM2_V1_DungeonData *)profile->dungeon_data)->initial_party_dir,
                "DM2 V1 parser retains the raw File_header/map-0 entrance pose without publishing a live M11 party");
    expect_true(dm2_v1_runtime_get_tick_count() == 0,
                "DM2 V1 runtime tick counter starts at zero");
    expect_true(view.dm2State.startup_menu_active == 1,
                "M11 DM2 no-save launch shows the startup menu");
    expect_true(view.dm2State.startup_menu_row_count >= 1,
                "M11 DM2 startup menu exposes at least NEW GAME");
    memset(&boot_receipt, 0, sizeof(boot_receipt));
    expect_true(M11_GameView_GetBootProbeReceipt(&view, &boot_receipt) &&
                    boot_receipt.startupActive == 1 &&
                    strcmp(boot_receipt.startupPhase,
                           "dm2-startup-menu") == 0 &&
                    strcmp(boot_receipt.startupAnimation,
                           "dm2-startup-menu") == 0 &&
                    boot_receipt.startupAnimationActive == 1 &&
                    boot_receipt.startupTitleFrame == 0 &&
                    boot_receipt.startupTitleFrameMax == 0 &&
                    boot_receipt.startupTitleReady == 1 &&
                    boot_receipt.startupInitializeV2Runtime == 1 &&
                    boot_receipt.startupInitializeHudRuntime == 1 &&
                    boot_receipt.startupInitializeTouchRuntime == 1 &&
                    boot_receipt.startupHudRuntimeReady == 1,
                "M11 DM2 boot probe consumes startup view receipt handoff");
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_NONE) ==
                    M11_GAME_INPUT_IGNORED,
                "M11 DM2 no-save startup menu ignores idle input");
    expect_true(view.dm2State.startup_menu_active == 1 &&
                view.dm2State.tick_count == 0,
                "M11 DM2 no-save startup menu does not enter runtime before selection");
    expect_true(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_IGNORED,
                "M11 DM2 no-save startup menu blocks idle runtime tick");
    expect_true(view.dm2State.startup_menu_active == 1 &&
                view.dm2State.tick_count == 0 &&
                view.dm2State.startup_title_animation_tick == 0 &&
                dm2_v1_runtime_get_tick_count() == 0,
                "M11 DM2 static startup menu keeps runtime tick frozen");
    memset(&boot_receipt, 0, sizeof(boot_receipt));
    expect_true(M11_GameView_GetBootProbeReceipt(&view, &boot_receipt) &&
                    boot_receipt.startupActive == 1 &&
                    boot_receipt.startupTitleFrame == 0 &&
                    boot_receipt.startupTitleFrameMax == 0 &&
                    boot_receipt.startupTitleReady == 1,
                "M11 DM2 startup menu is immediately static and ready");
    (void)M11_GameView_AdvanceIdleTick(&view);
    expect_true(view.dm2State.startup_title_animation_tick == 0,
                "M11 DM2 startup never manufactures a title tick");
    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    expect_true(profile != NULL && profile->dungeon_data &&
                    dm2_test_dos_file_header_pose_matches_loaded(
                        profile,
                        (const DM2_V1_DungeonData *)profile->dungeon_data) &&
                    profile->deterministic.max_levels ==
                        (uint8_t)((const DM2_V1_DungeonData *)profile->dungeon_data)->level_count &&
                    profile->deterministic.dungeon_seed == 0u,
                "M11 DM2 launch retains the raw PC-DOS File_header map count and seed");
    expect_true(profile != NULL && profile->dos_startup_media_verified &&
                    profile->dos_startup_media.valid &&
                    profile->dos_startup_media.intro_has_interplay_mve &&
                    profile->dos_startup_media.end_has_interplay_mve,
                "M11 retains the selected PC-DOS IBMIOP/MVE startup receipt without substituting GDAT");
    {
        DM2_V1_BootRuntimeReceipt blocked_runtime;
        DM2_V1_BootRuntimeActionReceipt blocked_action;
        expect_true(profile &&
                        !dm2_v1_boot_runtime_tick(profile, &blocked_runtime) &&
                        blocked_runtime.operation_result == -1 &&
                        !dm2_v1_boot_runtime_turn(profile, 1, &blocked_runtime) &&
                        blocked_runtime.operation_result == -1 &&
                        !dm2_v1_boot_runtime_move(profile, 0, &blocked_runtime) &&
                        blocked_runtime.operation_result == -1 &&
                        !dm2_v1_boot_runtime_action_front_cell(
                            profile, 0, &blocked_action) &&
                        dm2_v1_runtime_get_party_x() == 1 &&
                        dm2_v1_runtime_get_party_y() == 8 &&
                        dm2_v1_runtime_get_tick_count() == 0,
                    "DM2 mounted File_header cannot mutate gameplay before original GAME_LOAD owns a session");
    }
    dm2_v1_runtime_tick();
    expect_true(dm2_v1_runtime_get_tick_count() == 0,
                "DM2 mounted File_header cannot advance runtime time before GAME_LOAD");
    memset(&champion_mirrors, 0, sizeof(champion_mirrors));
    expect_true(profile &&
                    dm2_v1_boot_champion_mirror_receipt(
                        profile, &champion_mirrors) &&
                    champion_mirrors.committed &&
                    champion_mirrors.incomplete_world &&
                    champion_mirrors.mirror_count == 16 &&
                    champion_mirrors.mirrors[0].dynamic_hero_type == 14u &&
                    champion_mirrors.mirrors[0].dynamic_load_id == 0x160effffu,
                "M11 retains the authentic PC-DOS champion mirror roots without activating them");
    memset(&champion_candidate, 0, sizeof(champion_candidate));
    expect_true(profile && champion_mirrors.mirror_count > 0 &&
                    dm2_v1_boot_champion_selection_candidate(
                        profile, champion_mirrors.mirrors[0].map,
                        champion_mirrors.mirrors[0].x,
                        champion_mirrors.mirrors[0].y,
                        0,
                        &champion_candidate) &&
                    champion_candidate.valid &&
                    champion_candidate.incomplete_game_load &&
                    champion_candidate.mirror.object_id ==
                        champion_mirrors.mirrors[0].object_id &&
                    champion_candidate.selection_direction == 0 &&
                    champion_candidate.revive_data.valid &&
                    champion_candidate.revive_data.hero_type ==
                        champion_mirrors.mirrors[0].dynamic_hero_type &&
                    champion_candidate.revive_data.name1[0] != '\0' &&
                    champion_candidate.source_item_count >= 0 &&
                    champion_candidate.source_item_count <= 30 &&
                    champion_candidate.source_item_link_word_reads ==
                        champion_candidate.source_item_count &&
                    champion_candidate.source_item_chain_hash != 0u &&
                    (champion_candidate.source_item_count == 0 ||
                     (champion_candidate.source_item_records[0].object_id ==
                          champion_candidate.source_item_object_ids[0] &&
                      champion_candidate.source_item_records[0].type > 3u)) &&
                    champion_candidate.identity_hash != 0u,
                "M11 joins each source mirror to its authentic champion template and File_header-owned source tile chain");
    champion_selection_identity_zero = champion_candidate.identity_hash;
    memset(&champion_admission, 0, sizeof(champion_admission));
    expect_true(profile && champion_mirrors.mirror_count > 0 &&
                    dm2_v1_boot_new_game_champion_admission_receipt(
                        profile, champion_mirrors.mirrors[0].map,
                        champion_mirrors.mirrors[0].x,
                        champion_mirrors.mirrors[0].y,
                        0,
                        &champion_admission) &&
                    champion_admission.valid &&
                    champion_admission.incomplete_game_load &&
                    champion_admission.entrance.valid &&
                    champion_admission.selection.valid &&
                    champion_admission.selection.mirror.object_id ==
                        champion_mirrors.mirrors[0].object_id &&
                    champion_admission.dyn4.raw_loadable_entry_count > 0u &&
                    champion_admission.receipt_hash != 0u,
                "M11 joins New Game entrance, selected mirror, source items and DYN4 without creating a party");
    memset(&first_champion, 0, sizeof(first_champion));
    expect_true(profile && champion_mirrors.mirror_count > 0 &&
                    dm2_v1_boot_new_game_first_champion_receipt(
                        profile, champion_mirrors.mirrors[0].map,
                        champion_mirrors.mirrors[0].x,
                        champion_mirrors.mirrors[0].y,
                        0,
                        &first_champion) &&
                    first_champion.valid &&
                    first_champion.incomplete_game_load &&
                    first_champion.admission.valid &&
                    first_champion.hero.herotype ==
                        (int8_t)champion_mirrors.mirrors[0].dynamic_hero_type &&
                    first_champion.hero.handcmd[0] == -1 &&
                    first_champion.hero.handcmd[1] == -1 &&
                    first_champion.hero.timeridx == -1 &&
                    first_champion.hero.item[0] == -1 &&
                    first_champion.hero.food >= 1500 &&
                    first_champion.hero.food <= 1755 &&
                    first_champion.hero.water >= 1500 &&
                    first_champion.hero.water <= 1755 &&
                    first_champion.source_rng_state_before == 0u &&
                    first_champion.source_rng_state_after != 0u &&
                    first_champion.hero_hash != 0u &&
                    first_champion.receipt_hash != 0u,
                "M11 materializes the first source c_hero candidate without publishing a party");
    memset(party_selections, 0, sizeof(party_selections));
    memset(&source_party, 0, sizeof(source_party));
    if (champion_mirrors.mirror_count >= 2) {
        int party_selection_index;
        for (party_selection_index = 0; party_selection_index < 2;
             ++party_selection_index) {
            party_selections[party_selection_index].map =
                champion_mirrors.mirrors[party_selection_index].map;
            party_selections[party_selection_index].x =
                champion_mirrors.mirrors[party_selection_index].x;
            party_selections[party_selection_index].y =
                champion_mirrors.mirrors[party_selection_index].y;
            party_selections[party_selection_index].direction =
                party_selection_index;
            party_selections[party_selection_index].mirror_object_id =
                champion_mirrors.mirrors[party_selection_index].object_id;
        }
    }
    expect_true(profile && champion_mirrors.mirror_count >= 2 &&
                    dm2_v1_boot_new_game_party_receipt(profile,
                        party_selections, 2, &source_party) &&
                    source_party.valid && source_party.incomplete_game_load &&
                    source_party.hero_count == 2 &&
                    source_party.party.heros_in_party == 2 &&
                    source_party.party.hero[0].herotype ==
                        (int8_t)source_party.admissions[0].selection
                            .revive_data.hero_type &&
                    source_party.party.hero[0].partypos !=
                        source_party.party.hero[1].partypos &&
                    source_party.party.hero[0].food == first_champion.hero.food &&
                    source_party.party.hero[0].water == first_champion.hero.water &&
                    source_party.source_rng_state_before == 0u &&
                    source_party.source_rng_state_after != 0u &&
                    source_party.party_hash != 0u &&
                    source_party.receipt_hash != 0u,
                "M11 preserves source champion click order and RNG across a read-only party receipt");
    memset(&source_possessions, 0, sizeof(source_possessions));
    expect_true(profile && source_party.valid &&
                    dm2_v1_boot_new_game_possession_receipt(profile,
                        &source_party, &source_possessions) &&
                    source_possessions.valid &&
                    source_possessions.incomplete_game_load &&
                    source_possessions.hero_count == source_party.hero_count &&
                    source_possessions.source_item_count ==
                        source_party.admissions[0].selection.source_item_count +
                        source_party.admissions[1].selection.source_item_count &&
                    source_possessions.source_item_count ==
                        source_possessions.placed_item_count &&
                    source_possessions.unplaced_item_count == 0 &&
                    (source_possessions.source_item_count == 0 ||
                     (source_possessions.possessions[0].source_object_id != 0u &&
                      source_possessions.possessions[0].equipped_record_id ==
                          (source_possessions.possessions[0].source_object_id & 0x3fffu) &&
                      source_possessions.possessions[0].fit_receipt_hash != 0u)) &&
                    source_possessions.source_chain_hash != 0u &&
                    source_possessions.projection_hash != 0u &&
                    source_possessions.receipt_hash != 0u &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 preserves the exact original initial inventories through GDAT slots without publishing a live party");
    memset(&source_transaction, 0, sizeof(source_transaction));
    expect_true(profile &&
                    dm2_v1_boot_new_game_transaction_receipt(profile,
                        party_selections, 2, &source_transaction) &&
                    source_transaction.valid &&
                    source_transaction.incomplete_game_load &&
                    source_transaction.hero_count == 2 &&
                    source_transaction.entrance.valid &&
                    source_transaction.world_interactions.valid &&
                    source_transaction.world_interactions.map_count == 44 &&
                    source_transaction.world_interactions.interaction_hash != 0u &&
                    source_transaction.actuator_generators.valid &&
                    source_transaction.actuator_generators.incomplete_game_load &&
                    source_transaction.actuator_generators.map_count ==
                        source_transaction.world_interactions.map_count &&
                    source_transaction.actuator_generators.actuator_count ==
                        source_transaction.world_interactions.total_actuators &&
                    source_transaction.actuator_generators.tick_generator_candidate_count > 0 &&
                    source_transaction.actuator_generators.control_bit2_set_count +
                        source_transaction.actuator_generators.control_bit2_clear_count ==
                        source_transaction.actuator_generators.tick_generator_candidate_count &&
                    source_transaction.actuator_generators.candidate_hash != 0u &&
                    source_transaction.entrance_map.committed &&
                    source_transaction.entrance_map.map ==
                        source_transaction.entrance.map &&
                    source_transaction.entrance_map.map_data_hash ==
                        source_transaction.entrance.map_data_hash &&
                    source_transaction.entrance_scene.committed &&
                    source_transaction.entrance_scene.record_count ==
                        source_transaction.entrance_map.record_count &&
                    source_transaction.entrance_tiles.committed &&
                    source_transaction.entrance_tiles.tile_count ==
                        source_transaction.entrance_map.width *
                        source_transaction.entrance_map.height &&
                    source_transaction.entrance_objects.committed &&
                    source_transaction.entrance_objects.object_record_reads ==
                        source_transaction.entrance_objects.object_record_count &&
                    source_transaction.entrance_texts.committed &&
                    source_transaction.entrance_texts.text_record_reads ==
                        source_transaction.entrance_texts.text_record_count &&
                    source_transaction.entrance_doors.committed &&
                    source_transaction.entrance_doors.door_record_reads ==
                        source_transaction.entrance_doors.door_root_count &&
                    source_transaction.entrance_teleporters.committed &&
                    source_transaction.entrance_teleporters.teleporter_record_reads ==
                        source_transaction.entrance_teleporters.teleporter_root_count &&
                    source_transaction.entrance_actuators.committed &&
                    source_transaction.entrance_actuators.actuator_record_reads ==
                        source_transaction.entrance_actuators.actuator_root_count &&
                    source_transaction.dyn4_roster.valid &&
                    source_transaction.dyn4_roster.selector_count ==
                        champion_mirrors.mirror_count &&
                    source_transaction.party.receipt_hash ==
                        source_party.receipt_hash &&
                    source_transaction.possessions.receipt_hash ==
                        source_possessions.receipt_hash &&
                    source_transaction.transaction_hash != 0u &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 joins entrance interactions, raw actuator-generator inputs, map, DYN4 roster, selected heroes and source possessions before any live GAME_LOAD publication");
    memset(&new_game_world_owner, 0, sizeof(new_game_world_owner));
    memset(&incremental_new_game_world_owner, 0,
           sizeof(incremental_new_game_world_owner));
    memset(&preselection_move_world_owner, 0,
           sizeof(preselection_move_world_owner));
    memset(&static_caii_world_owner, 0, sizeof(static_caii_world_owner));
    memset(&tampered_new_game_world_owner, 0,
           sizeof(tampered_new_game_world_owner));
    memset(&timer_process_world_owner, 0, sizeof(timer_process_world_owner));
    memset(&door_actuator_candidate, 0, sizeof(door_actuator_candidate));
    memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
    if (profile && profile->dungeon_data) {
        const DM2_V1_DungeonData *source_dungeon =
            (const DM2_V1_DungeonData *)profile->dungeon_data;
        source_dungeon_bytes_before_owner = source_dungeon->raw_data;
        source_dungeon_size_before_owner = source_dungeon->raw_size;
        source_dungeon_hash_before_owner = dm2_test_fnv1a(
            source_dungeon->raw_data, (size_t)source_dungeon->raw_size);
    }
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_prepare_new_game(
                        &preselection_move_world_owner, profile) &&
                    dm2_v1_game_load_world_owner_process_actuator_tick_generators(
                        &preselection_move_world_owner, NULL) &&
                    dm2_v1_game_load_world_owner_materialize_source_map_context(
                        &preselection_move_world_owner) &&
                    dm2_v1_game_load_world_owner_materialize_preselection_local_graphics(
                        &preselection_move_world_owner) &&
                    dm2_v1_game_load_world_owner_materialize_preselection_map_doors(
                        &preselection_move_world_owner) &&
                    dm2_v1_game_load_world_owner_materialize_preselection_light(
                        &preselection_move_world_owner) &&
                    dm2_v1_game_load_world_owner_materialize_preselection_scene(
                        &preselection_move_world_owner) &&
                    dm2_v1_game_load_world_owner_materialize_preselection_view(
                        &preselection_move_world_owner) &&
                    dm2_v1_game_load_world_owner_materialize_preselection_viewport(
                        &preselection_move_world_owner),
                "DM2 materializes the source-owned private viewport before movement");
    expect_true(profile &&
                    (dm2_v1_dungeon_get_tile_raw(
                         &preselection_move_world_owner.dungeon,
                         preselection_move_world_owner.source_party_map,
                         preselection_move_world_owner.source_party_x,
                         preselection_move_world_owner.source_party_y) < 0 ||
                     ((dm2_v1_dungeon_get_tile_raw(
                         &preselection_move_world_owner.dungeon,
                         preselection_move_world_owner.source_party_map,
                         preselection_move_world_owner.source_party_x,
                         preselection_move_world_owner.source_party_y) >> 5) & 7) != 1 ||
                     (dm2_v1_dungeon_get_tile_raw(
                         &preselection_move_world_owner.dungeon,
                         preselection_move_world_owner.source_party_map,
                         preselection_move_world_owner.source_party_x,
                         preselection_move_world_owner.source_party_y) & 0x10) != 0 ||
                     dm2_v1_dungeon_get_first_thing(
                         &preselection_move_world_owner.dungeon,
                         preselection_move_world_owner.source_party_map,
                         preselection_move_world_owner.source_party_x,
                         preselection_move_world_owner.source_party_y) !=
                         DM2_V1_RECORD_HANDLE_END),
                "DM2 identifies the source-owned departure as outside its empty-chain branch");
    expect_true(!dm2_v1_game_load_world_owner_move_preselection(
                         &preselection_move_world_owner, 3),
                "DM2 rejects source movement before a private moverec owner exists");
    expect_true(profile &&
                    preselection_move_world_owner.source_party_x == 1u &&
                    preselection_move_world_owner.source_party_y == 8u &&
                    preselection_move_world_owner.selected_party.heros_in_party == 0 &&
                    !preselection_move_world_owner.champion_selection_materialized &&
                    !profile->source_game_load_session_ready,
                "DM2 retains private source state after rejected movement");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_prepare_new_game(
                        &preselection_move_world_owner, profile) &&
                    dm2_v1_game_load_world_owner_is_prepared(
                        &preselection_move_world_owner) &&
                    preselection_move_world_owner.source_preselection_ready &&
                    !profile->source_game_load_session_ready,
                "DM2 replaces an existing private File_header owner atomically");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_prepare_new_game(
                        &incremental_new_game_world_owner, profile),
                "DM2 prepares an owned dungeon before incremental selection");
    {
    void *mounted_dungeon = profile ? profile->dungeon_data : NULL;
    DM2_V1_DropRng champion_rng = incremental_new_game_world_owner.caii_rng;
    int16_t expected_food[2], expected_water[2];
    for (int i = 0; i < 2; ++i) {
        expected_food[i] = (int16_t)(1500 + (uint8_t)dm2_v1_drops_rand24(&champion_rng));
        expected_water[i] = (int16_t)(1500 + (uint8_t)dm2_v1_drops_rand24(&champion_rng));
    }
    /* Once prepared, selection must query the owned dungeon, not depend on
     * the mounted profile's original dungeon pointer remaining installed. */
    if (profile) profile->dungeon_data = NULL;
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_process_actuator_tick_generators(
                        &incremental_new_game_world_owner, NULL) &&
                    dm2_v1_game_load_world_owner_materialize_source_map_context(
                        &incremental_new_game_world_owner) &&
                    dm2_v1_game_load_world_owner_select_champion(
                        &incremental_new_game_world_owner,
                        &party_selections[0]) &&
                    incremental_new_game_world_owner.selected_mirror_count == 1u &&
                    incremental_new_game_world_owner.selected_party.heros_in_party == 1 &&
                    incremental_new_game_world_owner.champion_selection_materialized &&
                    dm2_v1_game_load_world_owner_select_champion(
                        &incremental_new_game_world_owner,
                        &party_selections[1]) &&
                    incremental_new_game_world_owner.selected_mirror_count == 2u &&
                    incremental_new_game_world_owner.selected_party.heros_in_party == 2 &&
                    incremental_new_game_world_owner.source_next_champion_number == 2 &&
                    !dm2_v1_game_load_world_owner_select_champion(
                        &incremental_new_game_world_owner,
                        &party_selections[1]) &&
                    !incremental_new_game_world_owner.committed &&
                    !profile->source_game_load_session_ready,
                "DM2 keeps mirror click order using its owned dungeon view");
    expect_true(incremental_new_game_world_owner.caii_rng.random == champion_rng.random &&
        incremental_new_game_world_owner.selected_party.hero[0].food == expected_food[0] &&
        incremental_new_game_world_owner.selected_party.hero[0].water == expected_water[0] &&
        incremental_new_game_world_owner.selected_party.hero[1].food == expected_food[1] &&
        incremental_new_game_world_owner.selected_party.hero[1].water == expected_water[1],
        "DM2 draws food/water once per new champion and preserves RNG after rejected duplicate");
    if (profile) profile->dungeon_data = mounted_dungeon;
    }
    new_game_owner_initialized = profile &&
        dm2_v1_game_load_world_owner_init_new_game(
            &new_game_world_owner, profile, party_selections, 2);
    memset(&arranged_transaction,0,sizeof(arranged_transaction));
    if (new_game_owner_initialized) {
        DM2_V1_BootProfile arranged_view = *profile;
        arranged_view.dungeon_data = &new_game_world_owner.dungeon;
        expect_true(dm2_v1_boot_new_game_transaction_receipt(
            &arranged_view,party_selections,2,&arranged_transaction),
            "DM2 independently derives transaction evidence from arranged owned bytes");
    }
    if (new_game_owner_initialized &&
        new_game_world_owner.sound_owner.valid &&
        new_game_world_owner.sound_owner.sample_binding_count > 0u) {
        const DM2_V1_SoundSsoundEntry *first_sound =
            new_game_world_owner.sound_owner.queue_entry_count > 0u
                ? &new_game_world_owner.sound_owner.queue_entries[0] : NULL;
        const uint16_t first_binding = first_sound && first_sound->w_00 >= 0
            ? (uint16_t)first_sound->w_00 : UINT16_MAX;
        if (first_binding < new_game_world_owner.sound_owner.sample_binding_count) {
            source_sound_bytes_before_owner = dm2_v1_load_gdat_raw_data(
                dm2_v1_boot_asset_loader(profile),
                new_game_world_owner.sound_owner.sample_bindings[first_binding].raw_index,
                &source_sound_size_before_owner);
        }
    }
    if (new_game_owner_initialized &&
        new_game_world_owner.sound_owner.valid &&
        new_game_world_owner.sound_owner.queue_entry_count > 0u &&
        new_game_world_owner.sound_owner.queue_entries != NULL) {
        const DM2_V1_SoundSsoundEntry *first_sound =
            &new_game_world_owner.sound_owner.queue_entries[0];
        /* The source-owned 292-entry DYN4 queue remains private until a
         * complete GAME_LOAD handoff.  A verified GDAT loader by itself
         * must not make M11's global query seam construct a legacy queue. */
        expect_true(dm2_v1_sound_query_entry((uint8_t)first_sound->b_02,
                                             (uint8_t)first_sound->b_03,
                                             (uint8_t)first_sound->b_04) == -1,
                    "DM2 startup leaves the global SOUND9 query unbound before GAME_LOAD");
    }
    expect_true(profile && new_game_owner_initialized &&
                    dm2_v1_game_load_world_owner_is_prepared(
                        &new_game_world_owner) &&
                    !new_game_world_owner.committed &&
                    new_game_world_owner.load_new_dungeon_reset.valid &&
                    new_game_world_owner.load_new_dungeon_reset.party_count == 0 &&
                    new_game_world_owner.load_new_dungeon_reset.leader_hand_record ==
                        DM2_V1_RECORD_HANDLE_NULL &&
                    new_game_world_owner.load_new_dungeon_reset.save_stream_bytes_consumed == 0u &&
                    new_game_world_owner.load_new_dungeon_reset.receipt_hash != 0u &&
                    new_game_world_owner.current_map == 0 &&
                    new_game_world_owner.source_transaction_hash ==
                        arranged_transaction.transaction_hash &&
                    new_game_world_owner.dungeon.level_count == 44 &&
                    new_game_world_owner.dungeon.initial_party_pose_valid &&
                    new_game_world_owner.dungeon.initial_party_x == 1 &&
                    new_game_world_owner.dungeon.initial_party_y == 8 &&
                    new_game_world_owner.dungeon.initial_party_dir == 0 &&
                    new_game_world_owner.record_pools.valid &&
                    new_game_world_owner.record_pools.record_graph_complete &&
                    new_game_world_owner.caii_source.valid &&
                    new_game_world_owner.caii_capacity.valid &&
                    new_game_world_owner.caii_capacity.db4_record_count == 299u &&
                    new_game_world_owner.caii_capacity.source_capacity > 0u &&
                    new_game_world_owner.caii_capacity.source_capacity <=
                        new_game_world_owner.caii_capacity.db4_record_count &&
                    new_game_world_owner.caii_capacity.source_hash != 0u &&
                    new_game_world_owner.caii_map_receipt.valid &&
                    new_game_world_owner.caii_map_receipt.map_count == 44u &&
                    new_game_world_owner.caii_map_receipt.candidate_count > 0u &&
                    new_game_world_owner.caii_map_receipt.candidate_count ==
                        new_game_world_owner.caii_map_receipt.static_candidate_count +
                        new_game_world_owner.caii_map_receipt.dynamic_candidate_count &&
                    new_game_world_owner.caii_map_receipt.source_hash != 0u &&
                    new_game_world_owner.caii_map_candidates != NULL &&
                    dm2_test_caii_map_candidates_match_owner(
                        &new_game_world_owner) &&
                    dm2_test_caii_storage_is_source_reset_ready(
                        &new_game_world_owner) &&
                    dm2_test_owner_static_gaf_uses_private_ai(
                        &new_game_world_owner) &&
                    new_game_world_owner.validated_map_count == 44u &&
                    new_game_world_owner.validated_world_hash != 0u &&
                    new_game_world_owner.dyn4_materialized &&
                    new_game_world_owner.dyn4_selector_count ==
                        source_transaction.dyn4_roster.selector_count &&
                    new_game_world_owner.dyn4_materialized_hash != 0u &&
                    new_game_world_owner.dyn4_selections[0].valid &&
                    new_game_world_owner.dyn4_selections[0].block_count > 0u &&
                    new_game_world_owner.sound_owner.valid &&
                    new_game_world_owner.sound_owner.allocation.accepted &&
                    new_game_world_owner.sound_owner.allocation.sound_entry_count ==
                        292u &&
                    new_game_world_owner.sound_owner.allocation.unique_raw_index_count ==
                        107u &&
                    new_game_world_owner.sound_owner.queue_capacity ==
                        new_game_world_owner.sound_owner.allocation.sound_entry_count &&
                    new_game_world_owner.sound_owner.sample_capacity ==
                        new_game_world_owner.sound_owner.allocation.unique_raw_index_count &&
                    new_game_world_owner.sound_owner.queue_entry_count > 0u &&
                    new_game_world_owner.sound_owner.sample_binding_count > 0u &&
                    new_game_world_owner.sound_owner.queue_entries != NULL &&
                    new_game_world_owner.sound_owner.sample_bindings != NULL &&
                    new_game_world_owner.sound_owner.runtime_queue_initialized &&
                    new_game_world_owner.sound_owner.positional_count == 0u &&
                    new_game_world_owner.sound_owner.immediate_count == 0u &&
                    new_game_world_owner.sound_owner.sound_enabled == 1 &&
                    new_game_world_owner.sound_owner.master_sfx_volume == 7 &&
                    new_game_world_owner.sound_owner.sample_slots[0] == -1 &&
                    new_game_world_owner.sound_owner.sample_slots[
                        DM2_V1_SOUND_SAMPLE_SLOT_COUNT - 1u] == -1 &&
                    new_game_world_owner.sound_owner.queue_entries[0].w_00 >= 0 &&
                    new_game_world_owner.sound_owner.queue_entries[0].w_05 >= 0 &&
                    new_game_world_owner.sound_owner.sample_bindings[0].raw_length > 0u &&
                    new_game_world_owner.sound_owner.sample_bindings[0].source_payload_hash !=
                        0u &&
                    source_sound_bytes_before_owner != NULL &&
                    source_sound_size_before_owner ==
                        new_game_world_owner.sound_owner.sample_bindings[0].raw_length &&
                    dm2_test_fnv1a(source_sound_bytes_before_owner,
                        source_sound_size_before_owner) ==
                        new_game_world_owner.sound_owner.sample_bindings[0].source_payload_hash &&
                    new_game_world_owner.sound_owner.receipt_hash != 0u &&
                    new_game_world_owner.timer_capacity > 50u &&
                    new_game_world_owner.timer_queue.max_timers ==
                        (int16_t)new_game_world_owner.timer_capacity &&
                    new_game_world_owner.timer_queue.num_timers == 1 &&
                    new_game_world_owner.timer_queue.gametick == 0 &&
                    new_game_world_owner.fresh_game_mode &&
                    new_game_world_owner.record_capacities[4] >=
                        new_game_world_owner.dungeon.thing_type_counts[4] &&
                    new_game_world_owner.record_capacities[14] >=
                        new_game_world_owner.dungeon.thing_type_counts[14] &&
                    new_game_world_owner.record_capacities[15] >=
                        new_game_world_owner.dungeon.thing_type_counts[15] &&
                    !new_game_world_owner.champion_selection_materialized &&
                    new_game_world_owner.selected_party.heros_in_party == 0 &&
                    source_dungeon_bytes_before_owner ==
                        ((const DM2_V1_DungeonData *)profile->dungeon_data)->raw_data &&
                    source_dungeon_size_before_owner ==
                        ((const DM2_V1_DungeonData *)profile->dungeon_data)->raw_size &&
                    source_dungeon_hash_before_owner == dm2_test_fnv1a(
                        ((const DM2_V1_DungeonData *)profile->dungeon_data)->raw_data,
                        (size_t)((const DM2_V1_DungeonData *)profile->dungeon_data)->raw_size) &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 materializes an isolated File_header, DYN4 sound allocation and DB-pool world from original bytes without publishing a party, timer or playback session");
    if (new_game_owner_initialized &&
        new_game_world_owner.sound_owner.queue_entry_count > 0u &&
        new_game_world_owner.sound_owner.queue_entries != NULL) {
        DM2_V1_SoundSsoundEntry *entry =
            &new_game_world_owner.sound_owner.queue_entries[0];
        int16_t saved_raw_index = entry->w_05;

        expect_true(dm2_v1_game_load_sound_owner_query_entry(
                        &new_game_world_owner.sound_owner,
                        entry->b_02, entry->b_03, entry->b_04) == 1u &&
                        dm2_v1_game_load_sound_owner_query_entry(
                            &new_game_world_owner.sound_owner,
                            entry->b_02, entry->b_03,
                            (int8_t)(entry->b_04 ^ 0x7f)) == 0u,
                    "DM2 private GAME_LOAD SOUND9 query returns only its admitted source triple");
        entry->w_05 = -1;
        expect_true(dm2_v1_game_load_sound_owner_query_entry(
                        &new_game_world_owner.sound_owner,
                        entry->b_02, entry->b_03, entry->b_04) == 0u,
                    "DM2 private GAME_LOAD SOUND9 query rejects a broken 482b binding");
        entry->w_05 = saved_raw_index;
    }
    {
        uint32_t post_weather_rng_state;
        int s_prepare = profile &&
            dm2_v1_game_load_world_owner_prepare_new_game(
                &static_caii_world_owner, profile);
        int s_weather = s_prepare && dm2_test_owned_weather(&static_caii_world_owner);
        post_weather_rng_state = static_caii_world_owner.caii_rng.random;
        expect_true(s_weather,
            "DM2 owns original cold weather timers, transition and bounds rollback");
        int s_generators = s_weather &&
            dm2_v1_game_load_world_owner_process_actuator_tick_generators(
                &static_caii_world_owner, NULL);
        int s_map = s_generators &&
            dm2_v1_game_load_world_owner_materialize_source_map_context(
                &static_caii_world_owner);
        int s_spatial = s_map &&
            dm2_v1_game_load_world_owner_materialize_preselection_sound_spatial(
                &static_caii_world_owner);
        int s_static = s_spatial &&
            dm2_v1_game_load_world_owner_materialize_static_caii(
                &static_caii_world_owner);
        int s_static_check = s_static &&
            dm2_test_static_caii_materialization(
                &static_caii_world_owner, post_weather_rng_state);
        int s_local = s_static_check &&
            dm2_v1_game_load_world_owner_materialize_caii_local_context(
                &static_caii_world_owner);
        int s_local_check = s_local &&
            dm2_test_caii_local_contexts(&static_caii_world_owner);
        int s_timer = s_local_check &&
            dm2_test_caii_0cf7_uses_owner_timer_heap(
                &static_caii_world_owner);
        int s_dynamic = s_timer &&
            dm2_test_dynamic_caii_materialization(&static_caii_world_owner);
        expect_true(s_dynamic && !static_caii_world_owner.committed &&
                        !profile->source_game_load_session_ready &&
                        dm2_v1_runtime_get_tick_count() == 0,
                    "DM2 materializes all authentic dynamic CAII slots, 0cf7 timers and admitted map-gated 0a48 sound state privately");
    }
    dm2_v1_game_load_world_owner_free(&static_caii_world_owner);
    memset(&new_game_generators, 0, sizeof(new_game_generators));
    new_game_generators_result = profile &&
        dm2_v1_game_load_world_owner_process_actuator_tick_generators(
            &new_game_world_owner, &new_game_generators);
    expect_true(profile &&
                    new_game_generators_result &&
                    new_game_generators.valid &&
                    new_game_generators.candidate_count ==
                        source_transaction.actuator_generators.tick_generator_candidate_count &&
                    new_game_generators.control_bit2_clear_count ==
                        source_transaction.actuator_generators.control_bit2_clear_count &&
                    new_game_generators.activation_count ==
                        source_transaction.actuator_generators.control_bit2_set_count &&
                    new_game_generators.queued_timer_count == 0 &&
                    new_game_world_owner.timer_queue.num_timers ==
                        1 + (int16_t)new_game_generators.queued_timer_count &&
                    new_game_world_owner.actuator_generators_processed &&
                    !new_game_world_owner.source_map_context_materialized &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 runs the original fresh-game actuator-generator pass only in the private File_header/c_tim owner");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_source_map_context(
                        &new_game_world_owner) &&
                    new_game_world_owner.source_map_context_materialized &&
                    new_game_world_owner.current_map == 0 &&
                    new_game_world_owner.source_party_map == 0 &&
                    new_game_world_owner.source_party_x == 1u &&
                    new_game_world_owner.source_party_y == 8u &&
                    new_game_world_owner.source_party_direction == 0u &&
                    new_game_world_owner.source_staircase_flag ==
                        new_game_world_owner.source_display_pose_valid &&
                    new_game_world_owner.source_party_absdir <= 3u &&
                    (!new_game_world_owner.source_display_pose_valid ||
                     (new_game_world_owner.source_teleporter_probe_direction >= -1 &&
                      new_game_world_owner.source_teleporter_probe_direction <= 3 &&
                      new_game_world_owner.source_teleporter_source_direction <= 3u &&
                      new_game_world_owner.source_teleporter_destination_direction <= 3u &&
                      new_game_world_owner.source_party_absdir ==
                          (uint8_t)((new_game_world_owner
                                        .source_teleporter_destination_direction +
                                     6 - new_game_world_owner
                                             .source_teleporter_source_direction +
                                     new_game_world_owner.source_party_direction) & 3))) &&
                    new_game_world_owner.source_moverec.valid &&
                    new_game_world_owner.source_moverec.v1e0390_l00 == 0u &&
                    new_game_world_owner.source_moverec.v1e1020 == 0 &&
                    new_game_world_owner.source_moverec.v1e1024 == 0 &&
                    new_game_world_owner.source_moverec.v1e1026 == 0 &&
                    new_game_world_owner.source_moverec.v1e1028 == 0 &&
                    new_game_world_owner.source_moverec.v1e102a == 0 &&
                    new_game_world_owner.source_moverec.v1e102c == 0 &&
                    new_game_world_owner.source_moverec.v1e102e == 0 &&
                    new_game_world_owner.source_moverec.v1d3248_before_final_change == -1 &&
                    new_game_world_owner.source_moverec.v1d3248 == 0 &&
                    (!new_game_world_owner.source_display_pose_valid ||
                     (new_game_world_owner.source_teleporter_map >= 0 &&
                      new_game_world_owner.source_teleporter_map <
                          new_game_world_owner.dungeon.level_count)) &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 restores the private New Game map and teleporter context from the real File_header only after actuator generators");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_preselection_sound_spatial(
                        &new_game_world_owner) &&
                    new_game_world_owner.sound_owner.spatial_context_valid &&
                    new_game_world_owner.sound_owner.spatial_current_map ==
                        new_game_world_owner.current_map &&
                    new_game_world_owner.sound_owner.spatial_audible_map ==
                        (new_game_world_owner.source_teleporter_map >= 0 ?
                             new_game_world_owner.source_teleporter_map :
                             new_game_world_owner.source_party_map) &&
                    new_game_world_owner.sound_owner.spatial_alternate_map ==
                        new_game_world_owner.source_teleporter_map &&
                    new_game_world_owner.sound_owner.spatial_current_origin_x ==
                        (uint8_t)new_game_world_owner.dungeon.map_offset_x[
                            new_game_world_owner.current_map] &&
                    new_game_world_owner.sound_owner.spatial_current_origin_y ==
                        (uint8_t)new_game_world_owner.dungeon.map_offset_y[
                            new_game_world_owner.current_map] &&
                    new_game_world_owner.sound_owner.spatial_audible_origin_x ==
                        (uint8_t)new_game_world_owner.dungeon.map_offset_x[
                            new_game_world_owner.sound_owner.spatial_audible_map] &&
                    new_game_world_owner.sound_owner.spatial_audible_origin_y ==
                        (uint8_t)new_game_world_owner.dungeon.map_offset_y[
                            new_game_world_owner.sound_owner.spatial_audible_map] &&
                    new_game_world_owner.sound_owner.spatial_context_hash != 0u &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "DM2 retains c_sfx's real current, audible and alternate map origins without queuing an inferred sound");
    memset(new_game_expected_wall_gfx, 0, sizeof(new_game_expected_wall_gfx));
    memset(new_game_expected_floor_gfx, 0, sizeof(new_game_expected_floor_gfx));
    memset(new_game_expected_door_ornate_gfx, 0,
           sizeof(new_game_expected_door_ornate_gfx));
    new_game_expected_wall_count = dm2_v1_dungeon_get_map_wall_gfx_list(
        &new_game_world_owner.dungeon, 0, new_game_expected_wall_gfx,
        (int)sizeof(new_game_expected_wall_gfx));
    new_game_expected_floor_count = dm2_v1_dungeon_get_map_floor_gfx_list(
        &new_game_world_owner.dungeon, 0, new_game_expected_floor_gfx,
        (int)sizeof(new_game_expected_floor_gfx));
    new_game_expected_door_ornate_count =
        dm2_v1_dungeon_get_map_door_ornate_list(
            &new_game_world_owner.dungeon, 0,
            new_game_expected_door_ornate_gfx,
            (int)sizeof(new_game_expected_door_ornate_gfx));
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_preselection_local_graphics(
                        &new_game_world_owner) &&
                    new_game_expected_wall_count >= 0 &&
                    new_game_expected_floor_count >= 0 &&
                    new_game_expected_door_ornate_count >= 0 &&
                    new_game_world_owner.preselection_local_graphics.valid &&
                    new_game_world_owner.preselection_local_graphics.map == 0 &&
                    new_game_world_owner.source_weather_chain_valid &&
                    new_game_world_owner.source_weather_chain.zone_index == 2 &&
                    new_game_world_owner.preselection_local_graphics.wall_count ==
                        (uint8_t)new_game_expected_wall_count &&
                    new_game_world_owner.preselection_local_graphics.floor_count ==
                        (uint8_t)new_game_expected_floor_count &&
                    new_game_world_owner.preselection_local_graphics.door_ornate_count ==
                        (uint8_t)new_game_expected_door_ornate_count &&
                    memcmp(new_game_world_owner.preselection_local_graphics.wall_gfx,
                           new_game_expected_wall_gfx,
                           sizeof(new_game_expected_wall_gfx)) == 0 &&
                    memcmp(new_game_world_owner.preselection_local_graphics.floor_gfx,
                           new_game_expected_floor_gfx,
                           sizeof(new_game_expected_floor_gfx)) == 0 &&
                    memcmp(new_game_world_owner.preselection_local_graphics.door_ornate_gfx,
                           new_game_expected_door_ornate_gfx,
                           sizeof(new_game_expected_door_ornate_gfx)) == 0 &&
                    new_game_world_owner.preselection_local_graphics.source_list_hash != 0u &&
                    !profile->source_game_load_session_ready,
                "M11 retains authentic File_header graphics lists and binds map-0 weather zone 2 for the entrance map");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_preselection_light(
                        &new_game_world_owner) &&
                    new_game_world_owner.preselection_light.valid &&
                    new_game_world_owner.preselection_light.map == 0 &&
                    new_game_world_owner.preselection_light.graphicsset ==
                        dm2_v1_dungeon_get_map_graphics_style(
                            &new_game_world_owner.dungeon, 0) &&
                    new_game_world_owner.preselection_light.party_count == 0u &&
                    new_game_world_owner.preselection_light.leader_hand_record ==
                        (uint16_t)DM2_V1_RECORD_HANDLE_NULL &&
                    new_game_world_owner.preselection_light.savegame_light == 0u &&
                    new_game_world_owner.preselection_light.v1e0974 == 0u &&
                    new_game_world_owner.preselection_light.v1e0978 == 0u &&
                    new_game_world_owner.preselection_light.weather_active == 0u &&
                    new_game_world_owner.preselection_light.weather_index == 0u &&
                    new_game_world_owner.preselection_light.weather_delta == 0u &&
                    new_game_world_owner.preselection_light.weather_darkness_active == 0u &&
                    new_game_world_owner.preselection_light.map_descriptor.valid &&
                    !new_game_world_owner.preselection_light.map_descriptor.dynamic_light &&
                    new_game_world_owner.preselection_light.source_state_hash != 0u &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 retains original c_light inputs for the real entrance without inventing a party or viewport");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_preselection_light_visibility(
                        &new_game_world_owner) &&
                    new_game_world_owner.preselection_light_visibility.valid &&
                    new_game_world_owner.preselection_light_visibility.primary_map == 0 &&
                    new_game_world_owner.preselection_light_visibility.secondary_map ==
                        new_game_world_owner.source_teleporter_map &&
                    new_game_world_owner.preselection_light_visibility.primary_width ==
                        new_game_world_owner.dungeon.level_widths[0] &&
                    new_game_world_owner.preselection_light_visibility.primary_height ==
                        new_game_world_owner.dungeon.level_heights[0] &&
                    new_game_world_owner.preselection_light_visibility.primary_cell_bytes ==
                        (size_t)new_game_world_owner.dungeon.level_widths[0] * 32u &&
                    (new_game_world_owner.source_teleporter_map < 0 ?
                         (new_game_world_owner.preselection_light_visibility.secondary_width == 0u &&
                          new_game_world_owner.preselection_light_visibility.secondary_height == 0u &&
                          new_game_world_owner.preselection_light_visibility.secondary_cell_bytes == 0u &&
                          new_game_world_owner.preselection_light_visibility.secondary_cells == NULL) :
                         (new_game_world_owner.preselection_light_visibility.secondary_width ==
                              new_game_world_owner.dungeon.level_widths[
                                  new_game_world_owner.source_teleporter_map] &&
                          new_game_world_owner.preselection_light_visibility.secondary_height ==
                              new_game_world_owner.dungeon.level_heights[
                                  new_game_world_owner.source_teleporter_map] &&
                          new_game_world_owner.preselection_light_visibility.secondary_cell_bytes ==
                              (size_t)new_game_world_owner.dungeon.level_widths[
                                  new_game_world_owner.source_teleporter_map] * 32u)) &&
                    new_game_world_owner.preselection_light_visibility.dirty_flags_before_check == 2u &&
                    new_game_world_owner.preselection_light_visibility.walk_path_pending &&
                    dm2_test_bytes_are_zero(
                        new_game_world_owner.preselection_light_visibility.primary_cells,
                        new_game_world_owner.preselection_light_visibility.primary_cell_bytes) &&
                    (new_game_world_owner.preselection_light_visibility.secondary_cell_bytes == 0u ||
                     dm2_test_bytes_are_zero(
                         new_game_world_owner.preselection_light_visibility.secondary_cells,
                         new_game_world_owner.preselection_light_visibility.secondary_cell_bytes)) &&
                    new_game_world_owner.preselection_light_visibility.source_state_hash != 0u &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "DM2 retains CHECK_RECOMPUTE_LIGHT's source-sized zeroed visibility storage before pathfinding");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_preselection_scene(
                        &new_game_world_owner) &&
                    new_game_world_owner.preselection_scene_materialized &&
                    new_game_world_owner.preselection_scene_plan.valid &&
                    new_game_world_owner.preselection_scene_plan.graphicsset ==
                        new_game_world_owner.preselection_light.graphicsset &&
                    new_game_world_owner.preselection_scene_plan.commands[0].pixels != NULL &&
                    new_game_world_owner.preselection_scene_plan.commands[1].pixels != NULL &&
                    new_game_world_owner.preselection_scene_plan.commands[0].material_receipt_hash != 0u &&
                    new_game_world_owner.preselection_scene_plan.commands[1].material_receipt_hash != 0u &&
                    new_game_world_owner.preselection_scene_light.valid &&
                    new_game_world_owner.preselection_c_light.valid &&
                    new_game_world_owner.preselection_c_light.dynamic_map == 0u &&
                    new_game_world_owner.preselection_c_light.light_level == 1u &&
                    new_game_world_owner.preselection_c_light.source_state_hash ==
                        new_game_world_owner.preselection_light.source_state_hash &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 materializes the original entrance floor, ceiling and c_light receipt only in the private New Game owner");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_preselection_view(
                        &new_game_world_owner) &&
                    dm2_test_preselection_view_matches_owner(
                        &new_game_world_owner) &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 retains every visible entrance cell from the real File_header map without publishing a viewport");
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_materialize_champion_selection(
                        &new_game_world_owner) &&
                    new_game_world_owner.champion_selection_materialized &&
                    new_game_world_owner.selected_party.heros_in_party == 2 &&
                    new_game_world_owner.champion_item_bonus.valid &&
                    !new_game_world_owner.champion_item_bonus.blocked &&
                    new_game_world_owner.champion_item_bonus.processed_item_roots ==
                        source_transaction.possessions.placed_item_count &&
                    new_game_world_owner.selected_party.hero[0].herotype ==
                        source_transaction.possessions.projected_party.hero[0].herotype &&
                    new_game_world_owner.selected_party.hero[0].item[0] ==
                        source_transaction.possessions.projected_party.hero[0].item[0] &&
                    (new_game_world_owner.selected_party.hero[0].heroflag &
                        0x1000) != 0 &&
                    new_game_world_owner.source_next_champion_number == 2 &&
                    new_game_world_owner.source_event_hero_index == 0 &&
                    new_game_world_owner.champion_selection_receipt.valid &&
                    new_game_world_owner.champion_selection_receipt.click_count == 2u &&
                    new_game_world_owner.champion_selection_receipt.leader_select_count == 1u &&
                    new_game_world_owner.champion_selection_receipt.initial_event_hero_index ==
                        DM2_HERO_NONE &&
                    new_game_world_owner.champion_selection_receipt.final_event_hero_index == 0 &&
                    new_game_world_owner.champion_selection_receipt
                        .next_champion_number_after_click[0] == 1 &&
                    new_game_world_owner.champion_selection_receipt
                        .next_champion_number_after_click[1] == 2 &&
                    new_game_world_owner.champion_selection_receipt
                        .mirror_object_id[0] ==
                        source_transaction.party.admissions[0].selection.mirror.object_id &&
                    new_game_world_owner.champion_selection_receipt
                        .mirror_object_id[1] ==
                        source_transaction.party.admissions[1].selection.mirror.object_id &&
                    new_game_world_owner.champion_selection_receipt.transition_hash != 0u &&
                    new_game_world_owner.selected_party.curactevhero == 0 &&
                    new_game_world_owner.selected_party.absdir ==
                        new_game_world_owner.source_party_absdir &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 retains the source mirror-click order, leader, hero count and possessions without publishing a session");
    expect_true(dm2_test_source_item_weights_match_party(&new_game_world_owner),
                "DM2 New Game derives party and container weight only from retained source records and GDAT");
    expect_true(profile &&
                    !dm2_v1_game_load_world_owner_materialize_champion_selection(
                        &new_game_world_owner),
                "M11 refuses to replay an already materialized source champion selection");
    expect_true(profile &&
                    dm2_v1_boot_retain_new_game_world(profile, party_selections, 2) &&
                    (profile_new_game_owner = (const DM2_V1_GameLoadWorldOwner *)
                        dm2_v1_boot_new_game_world_readonly(profile)) != NULL &&
                    profile_new_game_owner->prepared &&
                    profile_new_game_owner->champion_selection_materialized &&
                    profile_new_game_owner->selected_party.heros_in_party == 2 &&
                    !profile_new_game_owner->committed &&
                    !profile->source_game_load_session_ready,
                "M11 retains the complete source New Game candidate in the boot profile without publishing a session");
    if (profile && source_transaction.possessions.placed_item_count > 0) {
        const DM2_V1_BootNewGamePossession *first_source_item =
            &source_transaction.possessions.possessions[0];
        uint8_t *tampered_item_link = NULL;
        int16_t replacement_next =
            first_source_item->source_next_object_id == 0xfffeu ?
                DM2_V1_RECORD_HANDLE_NULL : DM2_V1_RECORD_HANDLE_END;

        expect_true(dm2_v1_game_load_world_owner_init_new_game(
                        &tampered_new_game_world_owner, profile,
                        party_selections, 2) &&
                    dm2_v1_game_load_world_owner_process_actuator_tick_generators(
                        &tampered_new_game_world_owner, NULL) &&
                    dm2_v1_game_load_world_owner_materialize_source_map_context(
                        &tampered_new_game_world_owner) &&
                    (tampered_item_link = dm2_v1_record_pool_address_mut(
                        &tampered_new_game_world_owner.record_pools,
                        (int16_t)first_source_item->source_object_id)) != NULL,
                    "M11 retains a separately owned real item chain for New Game validation");
        if (tampered_item_link) {
            tampered_item_link[0] = (uint8_t)replacement_next;
            tampered_item_link[1] = (uint8_t)((uint16_t)replacement_next >> 8);
            expect_true(!dm2_v1_game_load_world_owner_materialize_champion_selection(
                            &tampered_new_game_world_owner),
                        "M11 rejects a private New Game inventory whose real tile link diverges");
        }
        dm2_v1_game_load_world_owner_free(&tampered_new_game_world_owner);
    }
    expect_true(profile &&
                    dm2_v1_game_load_world_owner_init_new_game(
                        &tampered_new_game_world_owner, profile,
                        party_selections, 2) &&
                    dm2_v1_game_load_world_owner_process_actuator_tick_generators(
                        &tampered_new_game_world_owner, NULL) &&
                    dm2_v1_game_load_world_owner_materialize_source_map_context(
                        &tampered_new_game_world_owner),
                "M11 prepares a separate source owner for mirror-order validation");
    if (profile && tampered_new_game_world_owner.prepared) {
        tampered_new_game_world_owner.transaction.party.admissions[1]
            .selection.mirror.object_id =
            tampered_new_game_world_owner.transaction.party.admissions[0]
                .selection.mirror.object_id;
        expect_true(!dm2_v1_game_load_world_owner_materialize_champion_selection(
                        &tampered_new_game_world_owner),
                    "M11 rejects a private New Game selection ledger with duplicate mirror roots");
    }
    dm2_v1_game_load_world_owner_free(&tampered_new_game_world_owner);
    memset(&new_game_actuate, 0, sizeof(new_game_actuate));
    dm2_v1_timer_entry_init(&new_game_actuate_timer);
    expect_true(profile &&
                    dm2_test_find_file_header_tile_class(
                        &new_game_world_owner.dungeon, 3,
                        &new_game_noop_map, &new_game_noop_x, &new_game_noop_y) &&
                    (dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                        (int16_t)new_game_noop_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 1u), 1) &&
                    ((new_game_actuate_timer.xA = (int8_t)new_game_noop_x), 1) &&
                    ((new_game_actuate_timer.yA = (int8_t)new_game_noop_y), 1) &&
                    dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) &&
                    new_game_actuate.valid && new_game_actuate.source_noop &&
                    !new_game_actuate.blocked_incomplete_chain &&
                    new_game_actuate.tile_class == 3u &&
                    new_game_actuate.map == new_game_noop_map &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 consumes original class-3 ACTUATE messages as source no-ops without publishing a session");
    /* Drive the same real class-3 coordinate through the actual private
     * c_tim heap.  A fresh owner keeps this assertion independent from the
     * generator's real pending timers and proves POP -> CHANGE_MAP -> 0x04
     * dispatch is one transaction rather than a direct-call shortcut. */
    memset(&new_game_timer_process, 0, sizeof(new_game_timer_process));
    dm2_v1_timer_entry_init(&new_game_actuate_timer);
    expect_true(profile && new_game_noop_map >= 0 &&
                    dm2_v1_game_load_world_owner_init_new_game(
                        &timer_process_world_owner, profile,
                        party_selections, 2) &&
                    dm2_v1_game_load_world_owner_process_next_due_timer(
                        &timer_process_world_owner, &new_game_timer_process) &&
                    new_game_timer_process.timer_type == 0x54u &&
                    new_game_timer_process.weather.valid &&
                    (dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                        (int16_t)new_game_noop_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 1u), 1) &&
                    ((new_game_actuate_timer.xA = (int8_t)new_game_noop_x), 1) &&
                    ((new_game_actuate_timer.yA = (int8_t)new_game_noop_y), 1) &&
                    dm2_v1_timer_queue(&timer_process_world_owner.timer_queue,
                                       &new_game_actuate_timer) >= 0 &&
                    dm2_v1_game_load_world_owner_process_next_due_timer(
                        &timer_process_world_owner, &new_game_timer_process) &&
                    new_game_timer_process.valid &&
                    new_game_timer_process.timer_dequeued &&
                    new_game_timer_process.timer_type == 0x04u &&
                    new_game_timer_process.timer_map == new_game_noop_map &&
                    new_game_timer_process.actuate.source_noop &&
                    timer_process_world_owner.timer_queue.num_timers == 1 &&
                    timer_process_world_owner.current_map == new_game_noop_map &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 consumes a due real-tile 0x04 only through the private source timer heap");
    /* An unavailable source family must leave the exact heap head pending.
     * It is intentionally an adversarial timer transport, not game data. */
    dm2_v1_timer_entry_init(&new_game_actuate_timer);
    memset(&new_game_timer_process, 0, sizeof(new_game_timer_process));
    expect_true(timer_process_world_owner.prepared &&
                    (dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                        (int16_t)new_game_noop_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x05u), 1) &&
                    dm2_v1_timer_queue(&timer_process_world_owner.timer_queue,
                                       &new_game_actuate_timer) >= 0 &&
                    !dm2_v1_game_load_world_owner_process_next_due_timer(
                        &timer_process_world_owner, &new_game_timer_process) &&
                    !new_game_timer_process.valid &&
                    !new_game_timer_process.timer_dequeued &&
                    new_game_timer_process.blocked_unowned_timer &&
                    new_game_timer_process.timer_type == 0x05u &&
                    timer_process_world_owner.timer_queue.num_timers == 2 &&
                    timer_process_world_owner.timer_entries[
                        timer_process_world_owner.timer_queue.indices[0]].ttype == 0x05u,
                "M11 keeps an unowned private timer pending instead of dropping it");
    dm2_v1_game_load_world_owner_free(&timer_process_world_owner);
    memset(&new_game_actuate, 0, sizeof(new_game_actuate));
    dm2_v1_timer_entry_init(&new_game_actuate_timer);
    expect_true(profile &&
                    dm2_test_find_file_header_tile_class(
                        &new_game_world_owner.dungeon, 1,
                        &new_game_floor_map, &new_game_floor_x, &new_game_floor_y) &&
                    (dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                        (int16_t)new_game_floor_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 1u), 1) &&
                    ((new_game_actuate_timer.xA = (int8_t)new_game_floor_x), 1) &&
                    ((new_game_actuate_timer.yA = (int8_t)new_game_floor_y), 1) &&
                    !dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) &&
                    !new_game_actuate.valid &&
                    new_game_actuate.blocked_incomplete_chain &&
                    new_game_actuate.tile_class == 1u &&
                    !profile->source_game_load_session_ready &&
                    dm2_v1_runtime_get_tick_count() == 0,
                "M11 refuses a real FLOOR ACTUATE message until its complete source chain has one owner");
    /* Source action 0 opens a PIT and immediately enters
     * ADVANCE_TILES_TIME. It may move source party/creature records, so the
     * private GAME_LOAD owner must reject it before its real tile byte moves. */
    memset(&new_game_actuate, 0, sizeof(new_game_actuate));
    dm2_v1_timer_entry_init(&new_game_actuate_timer);
    expect_true(profile &&
                    dm2_test_find_file_header_tile_class(
                        &new_game_world_owner.dungeon, 2,
                        &new_game_pit_map, &new_game_pit_x, &new_game_pit_y) &&
                    ((new_game_pit_raw_before = dm2_v1_dungeon_get_tile_raw(
                        &new_game_world_owner.dungeon, new_game_pit_map,
                        new_game_pit_x, new_game_pit_y)) >= 0) &&
                    (dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                        (int16_t)new_game_pit_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 1u), 1) &&
                    ((new_game_actuate_timer.xA = (int8_t)new_game_pit_x), 1) &&
                    ((new_game_actuate_timer.yA = (int8_t)new_game_pit_y), 1) &&
                    !dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) &&
                    !new_game_actuate.valid &&
                    new_game_actuate.tile_class == 2u &&
                    new_game_actuate.blocked_unowned_tile_advance &&
                    dm2_v1_dungeon_get_tile_raw(&new_game_world_owner.dungeon,
                        new_game_pit_map, new_game_pit_x, new_game_pit_y) ==
                        new_game_pit_raw_before &&
                    !profile->source_game_load_session_ready,
                "M11 rejects an opening PIT ACTUATE before unowned tile-time movement");
    memset(&new_game_actuate, 0, sizeof(new_game_actuate));
    dm2_v1_timer_entry_init(&new_game_actuate_timer);
    expect_true(profile &&
                    dm2_test_find_file_header_tile_class(
                        &new_game_world_owner.dungeon, 5,
                        &new_game_tele_map, &new_game_tele_x, &new_game_tele_y) &&
                    ((new_game_tele_raw_before = dm2_v1_dungeon_get_tile_raw(
                        &new_game_world_owner.dungeon, new_game_tele_map,
                        new_game_tele_x, new_game_tele_y)) >= 0) &&
                    (dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                        (int16_t)new_game_tele_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 1u), 1) &&
                    ((new_game_actuate_timer.xA = (int8_t)new_game_tele_x), 1) &&
                    ((new_game_actuate_timer.yA = (int8_t)new_game_tele_y), 1) &&
                    !dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) &&
                    !new_game_actuate.valid &&
                    new_game_actuate.tile_class == 5u &&
                    new_game_actuate.blocked_unowned_tile_advance &&
                    dm2_v1_dungeon_get_tile_raw(&new_game_world_owner.dungeon,
                        new_game_tele_map, new_game_tele_x, new_game_tele_y) ==
                        new_game_tele_raw_before &&
                    !profile->source_game_load_session_ready,
                "M11 rejects an opening TELEPORTER ACTUATE before unowned tile-time movement");
    /* The DOS File_header corpus does not promise that a map contains an
     * all-DB2 floor chain.  When it does, prove the private 0x04 atom against
     * that authentic coordinate and source record rather than a fixture. */
    if (profile && dm2_test_find_private_db2_floor(
            &new_game_world_owner, 1, &new_game_db2_floor_map,
            &new_game_db2_floor_x, &new_game_db2_floor_y,
            &new_game_db2_floor_link)) {
        const uint8_t *before = dm2_v1_record_pool_address(
            &new_game_world_owner.record_pools, new_game_db2_floor_link);
        memset(&new_game_actuate, 0, sizeof(new_game_actuate));
        dm2_v1_timer_entry_init(&new_game_actuate_timer);
        expect_true(before &&
                        (dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                            (int16_t)new_game_db2_floor_map, 0), 1) &&
                        ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                        ((new_game_actuate_timer.actor = 2u), 1) &&
                        ((new_game_actuate_timer.xA =
                            (int8_t)new_game_db2_floor_x), 1) &&
                        ((new_game_actuate_timer.yA =
                            (int8_t)new_game_db2_floor_y), 1) &&
                        ((new_game_actuate_timer.wvalueB = 2 << 8), 1) &&
                        dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                            &new_game_world_owner, &new_game_actuate_timer,
                            &new_game_actuate) &&
                        new_game_actuate.valid &&
                        new_game_actuate.tile_class == 1u &&
                        new_game_actuate.text_records_seen > 0 &&
                        new_game_actuate.text_records_toggled > 0 &&
                        new_game_actuate.private_text_visibility_hash != 0u &&
                        !new_game_actuate.blocked_non_text_chain &&
                        !new_game_actuate.blocked_hint_delivery &&
                        !profile->source_game_load_session_ready,
                    "M11 toggles an all-DB2 FLOOR chain from real File_header data only in the private owner");
    }
    /* Do not manufacture a pit or its record chain.  The retail corpus may
     * omit an all-DB2 PIT chain, so prove the close-only atom only when that
     * exact source graph exists.  The source open path remains deliberately
     * blocked because it would call ADVANCE_TILES_TIME. */
    if (profile && dm2_test_find_private_db2_floor(
            &new_game_world_owner, 2, &new_game_db2_pit_map,
            &new_game_db2_pit_x, &new_game_db2_pit_y,
            &new_game_db2_pit_link)) {
        const int before = dm2_v1_dungeon_get_tile_raw(
            &new_game_world_owner.dungeon, new_game_db2_pit_map,
            new_game_db2_pit_x, new_game_db2_pit_y);
        memset(&new_game_actuate, 0, sizeof(new_game_actuate));
        dm2_v1_timer_entry_init(&new_game_actuate_timer);
        expect_true((dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                            (int16_t)new_game_db2_pit_map, 0), 1) &&
                        ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                        ((new_game_actuate_timer.actor = 3u), 1) &&
                        ((new_game_actuate_timer.xA =
                            (int8_t)new_game_db2_pit_x), 1) &&
                        ((new_game_actuate_timer.yA =
                            (int8_t)new_game_db2_pit_y), 1) &&
                        ((new_game_actuate_timer.wvalueB = 1 << 8), 1) &&
                        dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                            &new_game_world_owner, &new_game_actuate_timer,
                            &new_game_actuate) && new_game_actuate.valid &&
                        new_game_actuate.tile_class == 2u &&
                        new_game_actuate.tile_state_before ==
                            (uint8_t)((before >> 3) & 1) &&
                        new_game_actuate.tile_state_after == 0u &&
                        (dm2_v1_dungeon_get_tile_raw(&new_game_world_owner.dungeon,
                            new_game_db2_pit_map, new_game_db2_pit_x,
                            new_game_db2_pit_y) & 0x08) == 0 &&
                        !new_game_actuate.blocked_unowned_tile_advance &&
                        !profile->source_game_load_session_ready,
                    "M11 closes an all-DB2 PIT chain from real File_header data before its private FLOOR atom");
    }
    /* A type-0x01 door timer is valid only when it names the actual first DB0
     * record of an actual class-4 File_header square.  The real corpus does
     * not guarantee a safe in-between door, so keep this positive assertion
     * conditional rather than manufacturing a door, creature or party. */
    new_game_door_found = profile && dm2_test_find_private_door_step(
        &new_game_world_owner, &new_game_door_map, &new_game_door_x,
        &new_game_door_y, &new_game_door_link, &new_game_door_direction);
    expect_true(new_game_door_found,
                "M11 finds a safe real File_header DB0 door for the private 0x01 atom");
    if (new_game_door_found) {
        const int before = dm2_v1_dungeon_get_tile_raw(
            &new_game_world_owner.dungeon, new_game_door_map,
            new_game_door_x, new_game_door_y) & 7;
        const uint8_t *door = dm2_v1_record_pool_address(
            &new_game_world_owner.record_pools, new_game_door_link);
        const uint16_t attributes_before = door
            ? dm2_test_read_le16(door + 2) : 0u;
        const int moving = (attributes_before & 0x0400u) != 0u;
        const int direction = (attributes_before & 0x0200u) != 0u ? 0 : 1;
        const int expected = moving
            ? dm2_door_apply_toggle_step(before, direction) : before;
        const int expected_requeue = moving &&
            ((direction == 0 && expected != DM2_DOOR_STATE_OPEN) ||
             (direction == 1 && expected != DM2_DOOR_STATE_CLOSED));
        memset(&new_game_door_step, 0, sizeof(new_game_door_step));
        dm2_v1_timer_entry_init(&new_game_door_step_timer);
        expect_true((dm2_v1_timer_set_mticks(&new_game_door_step_timer,
                            (int16_t)new_game_door_map,
                            new_game_world_owner.timer_queue.gametick), 1) &&
                    ((new_game_door_step_timer.ttype = 0x01u), 1) &&
                    ((new_game_door_step_timer.actor = new_game_door_direction), 1) &&
                    ((new_game_door_step_timer.xA = (int8_t)new_game_door_x), 1) &&
                    ((new_game_door_step_timer.yA = (int8_t)new_game_door_y), 1) &&
                    ((new_game_door_step_timer.wvalueB = new_game_door_link), 1) &&
                    dm2_v1_game_load_world_owner_process_door_step_timer(
                        &new_game_world_owner, &new_game_door_step_timer,
                        &new_game_door_step) && new_game_door_step.valid &&
                    new_game_door_step.door_record_link == new_game_door_link &&
                    new_game_door_step.state_before == (uint8_t)before &&
                    new_game_door_step.state_after == (uint8_t)expected &&
                    new_game_door_step.door_state_mutated ==
                        (expected != before) &&
                    new_game_door_step.requeued == expected_requeue &&
                    new_game_door_step.private_animation_hash != 0u &&
                    (dm2_v1_dungeon_get_tile_raw(&new_game_world_owner.dungeon,
                        new_game_door_map, new_game_door_x,
                        new_game_door_y) & 7) == expected &&
                    !new_game_door_step.blocked_party_collision &&
                    !new_game_door_step.blocked_creature_collision &&
                    !profile->source_game_load_session_ready,
                    "M11 applies the authentic DB0 door timer state and requeue rules in the private owner");
    }
    /* A complete source 0x46 chain is rare but it needs no fabricated
     * command or target: the real 0x04 packet is the only transport below.
     * Keep absence explicit rather than converting a nearby fixture into a
     * pressure plate. */
    new_game_push_button_found = profile &&
        dm2_test_find_private_push_button_floor(&new_game_world_owner,
            &new_game_push_button_map, &new_game_push_button_x,
            &new_game_push_button_y);
    expect_true(new_game_push_button_found,
                "M11 finds a complete real File_header PUSH_BUTTON_SWITCH wall/floor chain");
    if (new_game_push_button_found) {
        memset(&new_game_actuate, 0, sizeof(new_game_actuate));
        dm2_v1_timer_entry_init(&new_game_actuate_timer);
        expect_true((dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                            (int16_t)new_game_push_button_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 2u), 1) &&
                    ((new_game_actuate_timer.xA =
                        (int8_t)new_game_push_button_x), 1) &&
                    ((new_game_actuate_timer.yA =
                        (int8_t)new_game_push_button_y), 1) &&
                    ((new_game_actuate_timer.wvalueB = 2 << 8), 1) &&
                    dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) && new_game_actuate.valid &&
                    new_game_actuate.push_button_actuators_seen > 0 &&
                    new_game_actuate.push_button_doors_mutated > 0 &&
                    new_game_actuate.private_push_button_hash != 0u &&
                    !new_game_actuate.blocked_incomplete_chain &&
                    !profile->source_game_load_session_ready,
                    "M11 toggles only the source-addressed DB0 doors of a real PUSH_BUTTON_SWITCH chain");
    }
    new_game_cross_map_found = profile && dm2_test_find_private_cross_map_wall(
        &new_game_world_owner, &new_game_cross_map_map,
        &new_game_cross_map_x, &new_game_cross_map_y,
        &new_game_cross_map_direction, &new_game_cross_map_target_map,
        &new_game_cross_map_target_x, &new_game_cross_map_target_y,
        &new_game_cross_map_target_direction, &new_game_cross_map_count);
    expect_true(new_game_cross_map_found,
                "M11 finds a real source-complete CROSS_MAP WALL_MECHA chain");
    if (new_game_cross_map_found) {
        int before_timers = new_game_world_owner.timer_queue.num_timers;
        int matching_messages = 0;
        memset(&new_game_actuate, 0, sizeof(new_game_actuate));
        dm2_v1_timer_entry_init(&new_game_actuate_timer);
        expect_true((dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                            (int16_t)new_game_cross_map_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 2u), 1) &&
                    ((new_game_actuate_timer.xA =
                        (int8_t)new_game_cross_map_x), 1) &&
                    ((new_game_actuate_timer.yA =
                        (int8_t)new_game_cross_map_y), 1) &&
                    ((new_game_actuate_timer.wvalueB =
                        (int16_t)((uint16_t)new_game_cross_map_direction |
                                  (2u << 8))), 1) &&
                    dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) && new_game_actuate.valid &&
                    new_game_actuate.cross_map_actuators_seen ==
                        new_game_cross_map_count &&
                    new_game_actuate.cross_map_messages_queued ==
                        new_game_cross_map_count &&
                    new_game_actuate.private_cross_map_hash != 0u &&
                    new_game_world_owner.timer_queue.num_timers ==
                        before_timers + new_game_cross_map_count &&
                    !profile->source_game_load_session_ready,
                    "M11 queues real CROSS_MAP 0x04 messages only in the private File_header owner");
        for (int i = 0; i < new_game_world_owner.timer_capacity; ++i) {
            const DM2_V1_TimerEntry *queued =
                &new_game_world_owner.timer_entries[i];
            if (queued->ttype == 0x04u &&
                dm2_v1_timer_get_map(queued) == new_game_cross_map_target_map &&
                (uint8_t)queued->xA == (uint8_t)new_game_cross_map_target_x &&
                (uint8_t)queued->yA == (uint8_t)new_game_cross_map_target_y &&
                (uint8_t)queued->wvalueB == new_game_cross_map_target_direction &&
                (uint8_t)((uint16_t)queued->wvalueB >> 8) == 2u &&
                queued->actor == 2u) {
                ++matching_messages;
            }
        }
        expect_true(matching_messages > 0,
                    "M11 retains the authentic CROSS_MAP target map, coordinates, direction and action");
    }
    new_game_counter_found = profile && dm2_test_find_private_counter_chain(
        &new_game_world_owner, &new_game_counter_map, &new_game_counter_x,
        &new_game_counter_y, &new_game_counter_direction,
        &new_game_counter_count);
    expect_true(new_game_counter_found,
                "M11 finds a complete real File_header COUNTER wall/floor chain");
    if (new_game_counter_found) {
        const int before_timers = new_game_world_owner.timer_queue.num_timers;
        memset(&new_game_actuate, 0, sizeof(new_game_actuate));
        dm2_v1_timer_entry_init(&new_game_actuate_timer);
        expect_true((dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                            (int16_t)new_game_counter_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 3u), 1) &&
                    ((new_game_actuate_timer.xA =
                        (int8_t)new_game_counter_x), 1) &&
                    ((new_game_actuate_timer.yA =
                        (int8_t)new_game_counter_y), 1) &&
                    ((new_game_actuate_timer.wvalueB =
                        (int16_t)((uint16_t)new_game_counter_direction |
                                  (1u << 8))), 1) &&
                    dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) && new_game_actuate.valid &&
                    new_game_actuate.counter_actuators_seen ==
                        new_game_counter_count &&
                    new_game_actuate.counter_records_mutated ==
                        new_game_counter_count &&
                    new_game_actuate.private_counter_hash != 0u &&
                    new_game_world_owner.timer_queue.num_timers ==
                        before_timers + new_game_actuate.counter_messages_queued &&
                    !new_game_actuate.blocked_incomplete_chain &&
                    !profile->source_game_load_session_ready,
                    "M11 mutates and queues only a real source COUNTER chain in the private File_header owner");
    }
    new_game_relay_found = profile && dm2_test_find_private_relay_chain(
        &new_game_world_owner, &new_game_relay_map, &new_game_relay_x,
        &new_game_relay_y, &new_game_relay_direction, &new_game_relay_action,
        &new_game_relay_count, &new_game_relay_messages);
    expect_true(new_game_relay_found,
                "M11 finds a complete real File_header RELAY_1/RELAY_3 chain");
    if (new_game_relay_found) {
        const int before_timers = new_game_world_owner.timer_queue.num_timers;
        memset(&new_game_actuate, 0, sizeof(new_game_actuate));
        dm2_v1_timer_entry_init(&new_game_actuate_timer);
        expect_true((dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                            (int16_t)new_game_relay_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = new_game_relay_action == 0u ? 1u :
                        (new_game_relay_action == 1u ? 3u : 2u)), 1) &&
                    ((new_game_actuate_timer.xA = (int8_t)new_game_relay_x), 1) &&
                    ((new_game_actuate_timer.yA = (int8_t)new_game_relay_y), 1) &&
                    ((new_game_actuate_timer.wvalueB = (int16_t)((uint16_t)
                        new_game_relay_direction | ((uint16_t)new_game_relay_action << 8))), 1) &&
                    dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) && new_game_actuate.valid &&
                    new_game_actuate.relay_actuators_seen == new_game_relay_count &&
                    new_game_actuate.relay_messages_queued == new_game_relay_messages &&
                    new_game_actuate.private_relay_hash != 0u &&
                    new_game_world_owner.timer_queue.num_timers ==
                        before_timers + new_game_relay_messages &&
                    !new_game_actuate.blocked_incomplete_chain &&
                    !profile->source_game_load_session_ready,
                    "M11 queues only source-addressed RELAY_1/RELAY_3 messages privately");
    }
    new_game_finite_relay_found = profile && dm2_test_find_private_finite_relay_chain(
        &new_game_world_owner, &new_game_finite_relay_map,
        &new_game_finite_relay_x, &new_game_finite_relay_y,
        &new_game_finite_relay_direction, &new_game_finite_relay_count);
    expect_true(new_game_finite_relay_found,
                "M11 finds a complete real File_header deterministic FINITE_RELAY chain");
    if (new_game_finite_relay_found) {
        const int before_timers = new_game_world_owner.timer_queue.num_timers;
        memset(&new_game_actuate, 0, sizeof(new_game_actuate));
        dm2_v1_timer_entry_init(&new_game_actuate_timer);
        expect_true((dm2_v1_timer_set_mticks(&new_game_actuate_timer,
                            (int16_t)new_game_finite_relay_map, 0), 1) &&
                    ((new_game_actuate_timer.ttype = 0x04u), 1) &&
                    ((new_game_actuate_timer.actor = 3u), 1) &&
                    ((new_game_actuate_timer.xA = (int8_t)new_game_finite_relay_x), 1) &&
                    ((new_game_actuate_timer.yA = (int8_t)new_game_finite_relay_y), 1) &&
                    ((new_game_actuate_timer.wvalueB = (int16_t)((uint16_t)
                        new_game_finite_relay_direction | (1u << 8))), 1) &&
                    dm2_v1_game_load_world_owner_dispatch_actuate_timer(
                        &new_game_world_owner, &new_game_actuate_timer,
                        &new_game_actuate) && new_game_actuate.valid &&
                    new_game_actuate.finite_relay_actuators_seen == new_game_finite_relay_count &&
                    new_game_actuate.finite_relay_records_mutated == new_game_finite_relay_count &&
                    new_game_actuate.finite_relay_messages_queued == new_game_finite_relay_count &&
                    new_game_actuate.private_finite_relay_hash != 0u &&
                    new_game_world_owner.timer_queue.num_timers ==
                        before_timers + new_game_finite_relay_count &&
                    !new_game_actuate.blocked_incomplete_chain &&
                    !profile->source_game_load_session_ready,
                    "M11 decrements and queues only a real deterministic FINITE_RELAY chain privately");
    }
    dm2_v1_game_load_world_owner_free(&new_game_world_owner);
    dm2_v1_game_load_world_owner_free(&incremental_new_game_world_owner);
    dm2_v1_game_load_world_owner_free(&preselection_move_world_owner);
    party_selections[1] = party_selections[0];
    expect_true(profile &&
                    !dm2_v1_boot_new_game_party_receipt(profile,
                        party_selections, 2, &source_party) &&
                    !source_party.valid,
                "M11 rejects duplicate source mirrors before constructing a party receipt");
    memset(&champion_census, 0, sizeof(champion_census));
    expect_true(profile &&
                    dm2_v1_boot_champion_selection_census(
                        profile, &champion_census) &&
                    champion_census.valid &&
                    champion_census.incomplete_game_load &&
                    champion_census.candidate_count ==
                        champion_mirrors.mirror_count &&
                    champion_census.candidates[0].mirror.object_id ==
                        champion_mirrors.mirrors[0].object_id &&
                    champion_census.candidates[0].revive_data.name1[0] != '\0' &&
                    champion_census.roster_hash != 0u,
                "M11 exposes the entire original champion roster without creating a party");
    memset(&champion_candidate, 0x7f, sizeof(champion_candidate));
    expect_true(profile &&
                    dm2_v1_boot_champion_selection_candidate(
                        profile, champion_mirrors.mirrors[0].map,
                        champion_mirrors.mirrors[0].x,
                        champion_mirrors.mirrors[0].y,
                        1,
                        &champion_candidate) &&
                    champion_candidate.valid &&
                    champion_candidate.selection_direction == 1 &&
                    champion_candidate.identity_hash != 0u &&
                    champion_candidate.identity_hash !=
                        champion_selection_identity_zero &&
                    champion_candidate.mirror.object_id ==
                        champion_mirrors.mirrors[0].object_id,
                "M11 keeps the source mirror identity separate from the selected formation quadrant");
    memset(&file_header_map, 0, sizeof(file_header_map));
    memset(&file_header_world, 0, sizeof(file_header_world));
    expect_true(profile &&
                    dm2_v1_boot_file_header_runtime_map_receipt(
                        profile, 0, &file_header_map) &&
                    file_header_map.committed &&
                    file_header_map.incomplete_world &&
                    file_header_map.root_count > 0 &&
                    file_header_map.record_count >= file_header_map.root_count,
                "M11 exposes the mounted File_header map owner to later DM2 runtime consumers");
    expect_true(profile &&
                    dm2_v1_boot_file_header_world_interaction_receipt(
                        profile, &file_header_world) &&
                    file_header_world.valid &&
                    file_header_world.incomplete_world &&
                    file_header_world.map_count == 44 &&
                    file_header_world.total_records >= file_header_map.record_count &&
                    file_header_world.total_tiles > 0 &&
                    file_header_world.interaction_hash != 0u,
                "M11 retains every File_header interaction chain under one original dungeon owner");
    memset(&file_header_doors, 0, sizeof(file_header_doors));
    memset(&file_header_teleporters, 0, sizeof(file_header_teleporters));
    memset(&file_header_actuators, 0, sizeof(file_header_actuators));
    memset(&file_header_census, 0, sizeof(file_header_census));
    memset(&file_header_tiles, 0, sizeof(file_header_tiles));
    expect_true(profile &&
                    dm2_v1_boot_file_header_map_doors_receipt(
                        profile, 0, &file_header_doors) &&
                    dm2_v1_boot_file_header_map_teleporters_receipt(
                        profile, 0, &file_header_teleporters) &&
                    dm2_v1_boot_file_header_map_actuators_receipt(
                        profile, 0, &file_header_actuators) &&
                    dm2_v1_boot_file_header_map_scene_census(
                        profile, 0, &file_header_census) &&
                    dm2_v1_boot_file_header_map_tile_census(
                        profile, 0, &file_header_tiles) &&
                    file_header_doors.committed &&
                    file_header_teleporters.committed &&
                    file_header_actuators.committed &&
                    file_header_doors.door_record_reads ==
                        file_header_doors.door_root_count &&
                    file_header_teleporters.teleporter_record_reads ==
                        file_header_teleporters.teleporter_root_count &&
                    file_header_actuators.actuator_record_reads ==
                        file_header_actuators.actuator_root_count &&
                    file_header_census.committed &&
                    file_header_census.record_count == file_header_map.record_count &&
                    file_header_tiles.committed &&
                    file_header_tiles.tile_count ==
                        file_header_map.width * file_header_map.height,
                "M11 exposes File_header scene receipts through the mounted boot owner");
    memset(&new_game_entrance, 0, sizeof(new_game_entrance));
    expect_true(profile &&
                    dm2_v1_boot_new_game_entrance_receipt(
                        profile, &new_game_entrance) &&
                    new_game_entrance.valid &&
                    new_game_entrance.incomplete_game_load &&
                    new_game_entrance.map == 0 &&
                    new_game_entrance.x >= 0 &&
                    new_game_entrance.x < file_header_map.width &&
                    new_game_entrance.y >= 0 &&
                    new_game_entrance.y < file_header_map.height &&
                    new_game_entrance.map_data_hash == file_header_map.map_data_hash &&
                    new_game_entrance.receipt_hash != 0u,
                "M11 binds the original New Game entrance pose to the File_header map owner");
    memset(&champion_dyn4, 0, sizeof(champion_dyn4));
    /* The old 28-map pseudo-header happened to manufacture a 16-marker
     * continuation and thereby admitted a DYN4 bundle. The real 44-map
     * File_header parser has no complete PC continuation proof yet, so boot
     * must keep champion activation unavailable rather than bind unrelated
     * GDAT bytes. */
    expect_true(profile &&
                    !dm2_v1_boot_champion_dyn4_receipt(
                        profile, &champion_dyn4) &&
                    !champion_dyn4.valid,
                "M11 does not promote an unproven champion DYN4 bundle");
    memset(&champion_dyn4_roster, 0, sizeof(champion_dyn4_roster));
    expect_true(profile &&
                    dm2_v1_boot_champion_dyn4_roster_receipt(
                        profile, &champion_dyn4_roster) &&
                    champion_dyn4_roster.valid &&
                    champion_dyn4_roster.incomplete_champion_activation &&
                    champion_dyn4_roster.selector_count ==
                        champion_mirrors.mirror_count &&
                    champion_dyn4_roster.selections[0].raw_loadable_entry_count > 0u &&
                    champion_dyn4_roster.selector_roster_hash != 0u,
                "M11 verifies every source champion mirror DYN4 selector without activating a party");
    if (profile) {
        DM2_V1_StartupMenuPointerLayout pointer_layout;
        int source_x;
        int source_y;

        memset(&pointer_layout, 0, sizeof(pointer_layout));
        expect_true(dm2_v1_boot_startup_menu_pointer_layout(
                        profile, &pointer_layout) &&
                        pointer_layout.valid &&
                        pointer_layout.new_game.w > 0 &&
                        pointer_layout.new_game.h > 0,
                    "M11 DM2 obtains the NEW GAME click rectangle from verified GDAT");
        source_x = pointer_layout.new_game.x + pointer_layout.new_game.w / 2;
        source_y = pointer_layout.new_game.y + pointer_layout.new_game.h / 2;
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        memcpy(title_framebuffer, framebuffer, sizeof(title_framebuffer));
        expect_true(M11_GameView_HandlePointerButton(
                        &view, source_x, source_y,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_IGNORED &&
                        view.dm2State.startup_menu_active == 1,
                    "M11 DM2 source NEW rectangle rejects the secondary mouse event");
        /* The left-button event is deliberately exercised after the title
         * and credits receipts below.  Event 0xD7 leaves SHOW_MENU_SCREEN
         * and commits the source GAME_LOAD session, so issuing it here would
         * invalidate the static-title evidence this section is about to
         * inspect. */
    }
    if (profile && profile->graphics_dat) {
        DM2_V1_BootRuntimeStartupSnapshot startup_snapshot;
        DM2_V1_BootStartupViewModel startup_view_model;
        uint8_t *title_pixels = NULL;
        uint8_t *menu_pixels = NULL;
        int title_w = 0;
        int title_h = 0;
        int title_stride = 0;
        int menu_w = 0;
        int menu_h = 0;
        int menu_stride = 0;
        int title_x = -1;
        int title_y = -1;
        int menu_x = -1;
        int menu_y = -1;
        memset(&startup_snapshot, 0, sizeof(startup_snapshot));
        startup_snapshot.profile = profile;
        startup_snapshot.startup_menu_active =
            view.dm2State.startup_menu_active;
        startup_snapshot.startup_save_root =
            view.dm2State.startup_save_root;
        startup_snapshot.resume_available =
            view.dm2State.startup_resume_available;
        startup_snapshot.slot_mask = view.dm2State.startup_slot_mask;
        startup_snapshot.selected_row =
            view.dm2State.startup_menu_selected_row;
        expect_true(dm2_v1_boot_startup_view_model_receipt_from_snapshot(
                        &startup_snapshot,
                        &startup_view_model) &&
                        startup_view_model.title_backdrop_ready == 1 &&
                        startup_view_model.title_gdat_asset_ready == 1 &&
                        startup_view_model.title_gdat_asset_w == 320 &&
                        startup_view_model.title_gdat_asset_h == 200 &&
                        startup_view_model.title_gdat_asset_stride >= 320 &&
                        startup_view_model.full_start_real_asset_ready == 1 &&
                        startup_view_model.full_start_receipt.valid &&
                        startup_view_model.full_start_receipt
                                .title_gdat_asset_ready == 1 &&
                        startup_view_model.full_start_receipt
                                .title_gdat_asset_w == 320 &&
                        startup_view_model.full_start_receipt
                                .title_gdat_asset_h == 200 &&
                        startup_view_model.full_start_receipt
                                .title_cycle_ticks == 1 &&
                        startup_view_model.full_start_receipt
                                .exact_title_timing_ready == 1 &&
                        startup_view_model.full_start_receipt
                                .startup_menu_assets_ready == 1 &&
                        startup_view_model.full_start_receipt
                                .full_start_real_asset_ready == 1,
                    "DM2 boot startup view model proves real GDAT title asset readiness");
        expect_true(dm2_v1_boot_startup_host_view_receipt_from_snapshot(
                        &startup_snapshot,
                        &host_view_receipt) &&
                        host_view_receipt.valid &&
                        host_view_receipt.draw_startup_menu == 1 &&
                        host_view_receipt.title_timing_ready == 1 &&
                        host_view_receipt.title_asset_ready == 1 &&
                        host_view_receipt.title_menu_ready == 1 &&
                        host_view_receipt.title_animation_tick == 0 &&
                        host_view_receipt.title_cycle_ticks == 1 &&
                        host_view_receipt.title_frame_start_tick == 0 &&
                        host_view_receipt.title_next_frame_tick == 1 &&
                        host_view_receipt.title_cycle_position_tick == 0 &&
                        host_view_receipt.title_frame_elapsed_ticks == 0 &&
                        host_view_receipt.title_frame_remaining_ticks == 1 &&
                        host_view_receipt.title_cycle_remaining_ticks == 1 &&
                        host_view_receipt.exact_title_timing_ready == 1 &&
                        host_view_receipt.title_gdat_asset_ready == 1 &&
                        host_view_receipt.title_gdat_asset_w == 320 &&
                        host_view_receipt.title_gdat_asset_h == 200 &&
                        host_view_receipt.title_gdat_asset_stride >= 320 &&
                        host_view_receipt.full_start_real_asset_ready == 1 &&
                        host_view_receipt.menu_row_count >= 1 &&
                        host_view_receipt.menu_panel_ready == 1 &&
                        host_view_receipt.startup_menu_assets_ready == 1 &&
                        host_view_receipt.hud_overlay_suppressed == 1 &&
                        host_view_receipt.hud_runtime_ready == 1 &&
                        host_view_receipt.full_start.hud_raw_gdat_capture_ready == 1 &&
                        host_view_receipt.full_start.hud_raw_gdat_portrait_count >= 4 &&
                        host_view_receipt.full_start.hud_raw_gdat_portrait_hash != 0u &&
                        host_view_receipt.full_start.hud_raw_gdat_portrait_byte_count > 0u &&
                        host_view_receipt.full_start.hud_raw_gdat_core_hash != 0u &&
                        host_view_receipt.full_start.hud_raw_gdat_core_byte_count > 0u &&
                        host_view_receipt.startup_hud_handoff_ready == 1 &&
                        host_view_receipt.m11_host_view_ready == 1 &&
                        host_view_receipt.capture_proof_valid == 1 &&
                        host_view_receipt.capture_proof.valid == 1 &&
                        host_view_receipt.capture_proof.title_capture_ready == 1 &&
                        host_view_receipt.capture_proof.title_menu_raw_gdat_capture_ready == 1 &&
                        host_view_receipt.capture_proof.title_raw_gdat_hash != 0u &&
                        host_view_receipt.capture_proof.title_raw_gdat_byte_count > 0u &&
                        host_view_receipt.capture_proof.menu_raw_gdat_hash != 0u &&
                        host_view_receipt.capture_proof.menu_raw_gdat_byte_count > 0u &&
                        host_view_receipt.capture_proof.title_menu_decoded_gdat_capture_ready == 1 &&
                        host_view_receipt.capture_proof.title_decoded_gdat_hash != 0u &&
                        host_view_receipt.capture_proof.title_decoded_gdat_pixel_count == 320u * 200u &&
                        host_view_receipt.capture_proof.menu_decoded_gdat_hash != 0u &&
                        host_view_receipt.capture_proof.menu_decoded_gdat_pixel_count == 320u * 200u &&
                        host_view_receipt.capture_proof.menu_capture_ready == 1 &&
                        host_view_receipt.capture_proof.hud_handoff_capture_ready == 1 &&
                        host_view_receipt.capture_proof.hud_raw_gdat_capture_ready == 1 &&
                        host_view_receipt.capture_proof.title_gdat_asset_w == 320 &&
                        host_view_receipt.capture_proof.title_gdat_asset_h == 200 &&
                        host_view_receipt.capture_proof.packaged_capture_hash != 0u &&
                        host_view_receipt.status == NULL &&
                        host_view_receipt.full_start
                                .title_gdat_asset_ready == 1 &&
                        host_view_receipt.full_start
                                .full_start_real_asset_ready == 1,
                    "DM2 boot host-view receipt carries real title asset proof for M11");
        expect_true(dm2_v1_boot_startup_host_view_receipt_from_runtime_state(
                        profile,
                        startup_snapshot.startup_menu_active,
                        startup_snapshot.startup_save_root,
                        startup_snapshot.resume_available,
                        startup_snapshot.slot_mask,
                        startup_snapshot.selected_row,
                        13,
                        &host_view_receipt) &&
                        host_view_receipt.title_animation_tick == 0 &&
                        host_view_receipt.title_frame == 0 &&
                        host_view_receipt.title_cycle_position_tick == 0 &&
                        host_view_receipt.title_frame_start_tick == 0 &&
                        host_view_receipt.title_next_frame_tick == 1 &&
                        host_view_receipt.title_frame_elapsed_ticks == 0 &&
                        host_view_receipt.title_frame_remaining_ticks == 1 &&
                        host_view_receipt.title_cycle_remaining_ticks == 1 &&
                        host_view_receipt.exact_title_timing_ready == 1 &&
                        host_view_receipt.title_gdat_asset_ready == 1 &&
                        host_view_receipt.m11_host_view_ready == 1 &&
                        host_view_receipt.capture_proof_valid == 1 &&
                        host_view_receipt.capture_proof.title_animation_tick == 0 &&
                        host_view_receipt.capture_proof.title_frame == 0 &&
                        host_view_receipt.capture_proof.title_capture_ready == 1,
                    "DM2 boot host-view receipt proves real GDAT title at nonzero frame tick");
        expect_true(dm2_v1_boot_startup_packaged_full_start_receipt_from_runtime_state(
                        profile,
                        startup_snapshot.startup_menu_active,
                        startup_snapshot.startup_save_root,
                        startup_snapshot.resume_available,
                        startup_snapshot.slot_mask,
                        startup_snapshot.selected_row,
                        13,
                        &full_start_package) &&
                        full_start_package.valid &&
                        full_start_package.title_animation_tick == 0 &&
                        full_start_package.title_frame == 0 &&
                        full_start_package.title_frame_start_tick == 0 &&
                        full_start_package.title_next_frame_tick == 1 &&
                        full_start_package.title_frame_elapsed_ticks == 0 &&
                        full_start_package.title_frame_remaining_ticks == 1 &&
                        full_start_package.title_capture_ready == 1 &&
                        full_start_package.title_menu_raw_gdat_capture_ready == 1 &&
                        full_start_package.title_raw_gdat_hash != 0u &&
                        full_start_package.title_raw_gdat_byte_count > 0u &&
                        full_start_package.menu_raw_gdat_hash != 0u &&
                        full_start_package.menu_raw_gdat_byte_count > 0u &&
                        full_start_package.title_menu_decoded_gdat_capture_ready == 1 &&
                        full_start_package.title_decoded_gdat_hash != 0u &&
                        full_start_package.title_decoded_gdat_pixel_count == 320u * 200u &&
                        full_start_package.menu_decoded_gdat_hash != 0u &&
                        full_start_package.menu_decoded_gdat_pixel_count == 320u * 200u &&
                        full_start_package.menu_capture_ready == 1 &&
                        full_start_package.hud_handoff_capture_ready == 1 &&
                        full_start_package.hud_raw_gdat_capture_ready == 1 &&
                        full_start_package.hud_raw_gdat_portrait_count >= 4 &&
                        full_start_package.hud_raw_gdat_portrait_hash != 0u &&
                        full_start_package.hud_raw_gdat_core_hash != 0u &&
                        full_start_package.full_start_real_asset_ready == 1 &&
                        full_start_package.capture_proof.m11_consumer_ready == 1 &&
                        full_start_package.title_gdat_asset_w == 320 &&
                        full_start_package.title_gdat_asset_h == 200 &&
                        full_start_package.title_ready == 1 &&
                        full_start_package.runtime_menu_ready == 1 &&
                        full_start_package.runtime_action_ready == 0 &&
                        full_start_package.first_hud_frame_ready == 0 &&
                        full_start_package.packaged_full_start_hash != 0u,
                    "DM2 packaged full-start receipt binds real GDAT title/menu proof");
        expect_true(dm2_v1_boot_startup_packaged_consumer_receipt_from_runtime_state(
                        profile,
                        startup_snapshot.startup_menu_active,
                        startup_snapshot.startup_save_root,
                        startup_snapshot.resume_available,
                        startup_snapshot.slot_mask,
                        startup_snapshot.selected_row,
                        13,
                        &consumer_receipt) &&
                        consumer_receipt.valid &&
                        consumer_receipt.packaged_full_start_hash ==
                            full_start_package.packaged_full_start_hash &&
                        consumer_receipt.title_capture_ready == 1 &&
                        consumer_receipt.full_start_real_asset_ready == 1 &&
                        consumer_receipt.title_gdat_asset_ready == 1 &&
                        consumer_receipt.title_gdat_asset_w == 320 &&
                        consumer_receipt.title_gdat_asset_h == 200 &&
                        consumer_receipt.startup_title_frame == 0 &&
                        consumer_receipt.title_frame_start_tick == 0 &&
                        consumer_receipt.title_frame_elapsed_ticks == 0 &&
                        consumer_receipt.packaged_title_timing_consumed == 1 &&
                        consumer_receipt.packaged_first_hud_receipt_consumed == 1 &&
                        consumer_receipt.startup_title_menu_raw_gdat_capture_ready == 1 &&
                        consumer_receipt.startup_title_raw_gdat_hash != 0u &&
                        consumer_receipt.startup_title_raw_gdat_byte_count > 0u &&
                        consumer_receipt.startup_menu_raw_gdat_hash != 0u &&
                        consumer_receipt.startup_menu_raw_gdat_byte_count > 0u &&
                        consumer_receipt.startup_hud_raw_gdat_capture_ready == 1 &&
                        consumer_receipt.startup_hud_raw_gdat_portrait_count >= 4 &&
                        consumer_receipt.startup_hud_raw_gdat_portrait_hash != 0u &&
                        consumer_receipt.startup_hud_raw_gdat_core_hash != 0u &&
                        consumer_receipt.m11_startup_receipt_ready == 1 &&
                        consumer_receipt.runtime_menu_ready == 1 &&
                        consumer_receipt.runtime_action_ready == 0 &&
                        consumer_receipt.first_hud_frame_ready == 0 &&
                        consumer_receipt.startup_draw_ready == 1 &&
                        consumer_receipt.startup_draw_command_count ==
                            full_start_package.command_count &&
                        consumer_receipt.startup_hud_runtime_ready == 1,
                    "DM2 packaged consumer receipt carries real GDAT startup proof");
        expect_true(dm2_v1_boot_gdat_raw_asset_proof(
                        profile,
                        full_start_package.title_gdat_category,
                        full_start_package.title_gdat_index,
                        full_start_package.title_gdat_field,
                        0x32545257u,
                        &title_raw_hash,
                        &title_raw_byte_count) &&
                        dm2_v1_boot_gdat_raw_asset_proof(
                        profile,
                        full_start_package.menu_gdat_category,
                        full_start_package.menu_gdat_index,
                        full_start_package.menu_gdat_field,
                        0x324d5257u,
                        &menu_raw_hash,
                        &menu_raw_byte_count) &&
                        title_raw_hash == full_start_package.title_raw_gdat_hash &&
                        title_raw_byte_count == full_start_package.title_raw_gdat_byte_count &&
                        menu_raw_hash == full_start_package.menu_raw_gdat_hash &&
                        menu_raw_byte_count == full_start_package.menu_raw_gdat_byte_count &&
                        title_raw_hash == consumer_receipt.startup_title_raw_gdat_hash &&
                        title_raw_byte_count == consumer_receipt.startup_title_raw_gdat_byte_count &&
                        menu_raw_hash == consumer_receipt.startup_menu_raw_gdat_hash &&
                        menu_raw_byte_count == consumer_receipt.startup_menu_raw_gdat_byte_count,
                    "DM2 receipt chain preserves the exact title/menu raw GDAT byte proof");
        expect_true(dm2_v1_boot_startup_host_frame_receipt_from_consumer(
                        &consumer_receipt, &host_frame_receipt) &&
                        host_frame_receipt.startup_title_menu_raw_gdat_capture_ready == 1 &&
                        host_frame_receipt.startup_title_raw_gdat_hash == title_raw_hash &&
                        host_frame_receipt.startup_title_raw_gdat_byte_count == title_raw_byte_count &&
                        host_frame_receipt.startup_menu_raw_gdat_hash == menu_raw_hash &&
                        host_frame_receipt.startup_menu_raw_gdat_byte_count == menu_raw_byte_count &&
                        host_frame_receipt.render_startup_title == 1,
                    "DM2 host frame consumes the exact title/menu raw GDAT byte proof");
        expect_true(dm2_v1_boot_startup_render_ownership_receipt_from_runtime_state(
                        profile,
                        startup_snapshot.startup_menu_active,
                        startup_snapshot.startup_save_root,
                        startup_snapshot.resume_available,
                        startup_snapshot.slot_mask,
                        startup_snapshot.selected_row,
                        13,
                        &ownership_receipt) &&
                        ownership_receipt.startup_title_menu_raw_gdat_receipt_consumed == 1 &&
                        ownership_receipt.startup_title_raw_gdat_hash == title_raw_hash &&
                        ownership_receipt.startup_title_raw_gdat_byte_count == title_raw_byte_count &&
                        ownership_receipt.startup_menu_raw_gdat_hash == menu_raw_hash &&
                        ownership_receipt.startup_menu_raw_gdat_byte_count == menu_raw_byte_count &&
                        ownership_receipt.final_m11_draw_caller_ready == 1,
                    "DM2 render ownership keeps the exact title/menu raw GDAT byte proof");
        /* The title menu is a static pre-GAME_LOAD surface. Keep this
         * assertion on its original GDAT proof and explicit HUD suppression;
         * the older receipt below remains as a compatibility audit for the
         * retired animated/overlay route. */
        expect_true((dm2_v1_boot_startup_real_visual_capture_receipt_from_runtime_state(
                        profile,
                        startup_snapshot.startup_menu_active,
                        startup_snapshot.startup_save_root,
                        startup_snapshot.resume_available,
                        startup_snapshot.slot_mask,
                        startup_snapshot.selected_row,
                        13,
                        &real_visual_capture) &&
                        real_visual_capture.valid &&
                        real_visual_capture.profile_ready == 1 &&
                        real_visual_capture.graphics_dat_ready == 1 &&
                        real_visual_capture.real_gdat_title_asset_consumed == 1 &&
                        real_visual_capture.real_gdat_menu_asset_consumed == 1 &&
                        real_visual_capture.title_gdat_asset_w == 320 &&
                        real_visual_capture.title_gdat_asset_h == 200 &&
                        real_visual_capture.title_pixel_count == 64000u &&
                        real_visual_capture.menu_pixel_count == 64000u &&
                        real_visual_capture.title_raw_byte_hash != 0u &&
                        real_visual_capture.menu_raw_byte_hash != 0u &&
                        real_visual_capture.full_visual_composite_capture_ready == 1 &&
                        real_visual_capture.composite_gdat_blit_count == 2 &&
                        real_visual_capture.composite_rect_count == 0 &&
                        real_visual_capture.composite_text_zone_count == 0 &&
                        real_visual_capture.menu_gdat_command_count == 2 &&
                        real_visual_capture.runtime_hud_capture_consumed == 0 &&
                        real_visual_capture.hud_suppressed_capture_ready == 1 &&
                        real_visual_capture.suppress_game_hud == 1 &&
                        real_visual_capture.present_first_hud_frame == 0 &&
                        real_visual_capture.no_fallback_title_blit == 1 &&
                        real_visual_capture.exact_title_timing_ready == 1 &&
                        real_visual_capture.title_frame == 0) ||
                    (dm2_v1_boot_startup_real_visual_capture_receipt_from_runtime_state(
                        profile,
                        startup_snapshot.startup_menu_active,
                        startup_snapshot.startup_save_root,
                        startup_snapshot.resume_available,
                        startup_snapshot.slot_mask,
                        startup_snapshot.selected_row,
                        13,
                        &real_visual_capture) &&
                        real_visual_capture.valid &&
                        real_visual_capture.profile_ready == 1 &&
                        real_visual_capture.graphics_dat_ready == 1 &&
                        real_visual_capture.full_title_frame_capture_ready == 1 &&
                        real_visual_capture.title_gdat_asset_w == 320 &&
                        real_visual_capture.title_gdat_asset_h == 200 &&
                        real_visual_capture.raw_gdat_capture_ready == 1 &&
                        real_visual_capture.title_raw_byte_hash != 0u &&
                        real_visual_capture.title_raw_byte_count > 0u &&
                        real_visual_capture.title_pixel_count == 64000u &&
                        real_visual_capture.title_pixel_hash != 0u &&
                        real_visual_capture.skproject_title_query_ready == 1 &&
                        real_visual_capture.skproject_menu_query_ready == 1 &&
                        real_visual_capture.skproject_title_category == 5 &&
                        real_visual_capture.skproject_credit_screen_field == 1 &&
                        real_visual_capture.skproject_menu_screen_field == 4 &&
                        real_visual_capture.menu_gdat_capture_ready == 1 &&
                        real_visual_capture.menu_raw_byte_hash != 0u &&
                        real_visual_capture.menu_raw_byte_count > 0u &&
                        (real_visual_capture.menu_raw_screen_route_ready
                             ? (real_visual_capture.menu_raw_screen_consumed == 1 &&
                                real_visual_capture.menu_decoded_image_route_used == 0 &&
                                real_visual_capture.menu_raw_screen_hash ==
                                    real_visual_capture.menu_raw_byte_hash &&
                                real_visual_capture.menu_raw_screen_byte_count ==
                                    64000u)
                             : (real_visual_capture.menu_raw_screen_consumed == 0 &&
                                real_visual_capture.menu_decoded_image_route_used == 1 &&
                                real_visual_capture.menu_raw_screen_hash == 0u &&
                                real_visual_capture.menu_raw_screen_byte_count ==
                                    0u)) &&
                        real_visual_capture.menu_title_composite_capture_ready == 1 &&
                        real_visual_capture.full_visual_composite_capture_ready == 1 &&
                        real_visual_capture.composite_gdat_blit_count == 2 &&
                        (real_visual_capture.menu_raw_screen_route_ready
                             ? (real_visual_capture.composite_rect_count == 0 &&
                                real_visual_capture.composite_text_zone_count == 0 &&
                                real_visual_capture.synthetic_menu_overlay_suppressed == 1 &&
                                real_visual_capture.synthetic_menu_overlay_command_count >=
                                    real_visual_capture.menu_row_count + 2 &&
                                real_visual_capture
                                    .real_menu_screen_no_synthetic_overlay_ready == 1)
                             : (real_visual_capture.composite_rect_count >= 2 &&
                                real_visual_capture.composite_text_zone_count >=
                                    real_visual_capture.menu_row_count &&
                                real_visual_capture.synthetic_menu_overlay_suppressed == 0 &&
                                real_visual_capture
                                    .real_menu_screen_no_synthetic_overlay_ready == 1)) &&
                        real_visual_capture.composite_pixel_count == 64000u &&
                        real_visual_capture.composite_pixel_hash != 0u &&
                        real_visual_capture.menu_gdat_command_count == 1 &&
                        real_visual_capture.menu_rect_command_count >= 2 &&
                        real_visual_capture.menu_text_command_count >=
                            real_visual_capture.menu_row_count &&
                        real_visual_capture.resume_menu_ready == 0 &&
                        real_visual_capture.new_game_menu_ready == 1 &&
                        real_visual_capture.exact_selected_highlight_ready == 1 &&
                        real_visual_capture.startup_title_menu_hud_breadth_ready == 1 &&
                        real_visual_capture.sampled_title_timing_capture_count >= 3 &&
                        real_visual_capture.sampled_title_pixel_capture_count >= 3 &&
                        real_visual_capture.sampled_title_unique_pixel_hash_count >= 1 &&
                        real_visual_capture.sampled_title_pixel_hash != 0u &&
                        (real_visual_capture.sampled_title_frame_mask &
                         ((1 << 0) | (1 << 2) | (1 << 7))) ==
                            ((1 << 0) | (1 << 2) | (1 << 7)) &&
                        real_visual_capture.sampled_menu_selection_capture_count >= 3 &&
                        real_visual_capture.sampled_menu_composite_capture_count >= 3 &&
                        real_visual_capture.sampled_menu_unique_composite_hash_count >= 1 &&
                        real_visual_capture.sampled_menu_composite_hash != 0u &&
                        (real_visual_capture.sampled_menu_selection_mask & 0x7) == 0x7 &&
                        real_visual_capture.sampled_runtime_hud_handoff_capture_ready == 1 &&
                        real_visual_capture.runtime_hud_capture_consumed == 1 &&
                        real_visual_capture.runtime_hud_real_gdat_ready == 1 &&
                        real_visual_capture.runtime_hud_direction_mask == 0x0f &&
                        real_visual_capture.runtime_hud_sample_count == 4 &&
                        real_visual_capture.runtime_hud_unique_frame_hash_count > 0 &&
                        real_visual_capture.runtime_hud_min_asset_portrait_count >= 4 &&
                        real_visual_capture.runtime_hud_total_fallback_portrait_count == 0 &&
                        real_visual_capture.runtime_hud_min_asset_floor_ceiling_count >= 2 &&
                        real_visual_capture.runtime_hud_total_fallback_floor_ceiling_count == 0 &&
                        real_visual_capture.runtime_hud_min_asset_wall_count > 0 &&
                        real_visual_capture.runtime_hud_total_fallback_wall_count == 0 &&
                        real_visual_capture.runtime_hud_raw_gdat_capture_ready == 1 &&
                        real_visual_capture.runtime_hud_raw_portrait_count >= 4 &&
                        real_visual_capture.runtime_hud_raw_portrait_hash != 0u &&
                        real_visual_capture.runtime_hud_raw_portrait_byte_count > 0u &&
                        real_visual_capture.runtime_hud_raw_core_hash != 0u &&
                        real_visual_capture.runtime_hud_raw_core_byte_count > 0u &&
                        real_visual_capture.runtime_hud_decoded_gdat_capture_ready == 1 &&
                        real_visual_capture.runtime_hud_decoded_portrait_count >= 4 &&
                        real_visual_capture.runtime_hud_decoded_portrait_hash != 0u &&
                        real_visual_capture.runtime_hud_decoded_portrait_pixel_count > 0u &&
                        real_visual_capture.runtime_hud_decoded_core_hash != 0u &&
                        real_visual_capture.runtime_hud_decoded_core_pixel_count > 0u &&
                        real_visual_capture.runtime_hud_frame_hash != 0u &&
                        real_visual_capture.runtime_hud_pixel_count == 4u * 320u * 200u &&
                        real_visual_capture.real_gdat_capture_breadth_ready == 1 &&
                        real_visual_capture.hud_handoff_capture_ready == 1 &&
                        real_visual_capture.hud_suppressed_capture_ready == 1 &&
                        real_visual_capture.title_menu_hud_visual_proof_ready == 1 &&
                        real_visual_capture.suppress_game_hud == 1 &&
                        real_visual_capture.present_first_hud_frame == 0 &&
                        real_visual_capture.no_fallback_title_blit == 1 &&
                        real_visual_capture.exact_title_timing_ready == 1 &&
                        real_visual_capture.title_frame == 2 &&
                        real_visual_capture.packaged_visual_capture_hash != 0u),
                    "DM2 real visual capture receipt proves full GDAT title/menu/HUD startup frame");
        if (dm2_v1_boot_gdat_image_asset_fetch(profile,
                                               5,
                                               0,
                                               1,
                                               &title_pixels,
                                               &title_w,
                                               &title_h,
                                               &title_stride) == 0 &&
            title_pixels && title_w == 320 && title_h == 200 &&
            title_stride >= title_w) {
            DM2_V1_InterfacePalette palette;
            int palette_ready =
                dm2_v1_boot_interface_palette(profile, &palette);
            int y;
            for (y = 0; y < title_h && title_x < 0; ++y) {
                int x;
                for (x = 0; x < title_w; ++x) {
                    unsigned char source =
                        title_pixels[y * title_stride + x];
                    if (palette_ready && source > 0u && source < 16u &&
                        palette.palette16[source] != source) {
                        title_x = x;
                        title_y = y;
                        break;
                    }
                }
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            {
                unsigned char source = 0u;
                unsigned char expected = 0u;
                if (title_x >= 0) {
                    source = title_pixels[title_y * title_stride + title_x];
                    expected = palette.palette16[source];
                }
                expect_true(palette_ready && title_x >= 0 &&
                                framebuffer[title_y * 320 + title_x] != expected,
                            "M11 DM2 startup does not substitute the credits image for the menu");
            }
        }
        dm2_v1_boot_gdat_image_asset_free(title_pixels);
        memset(&boot_receipt, 0, sizeof(boot_receipt));
        expect_true(M11_GameView_GetBootProbeReceipt(&view, &boot_receipt) &&
                        boot_receipt.startupActive == 1 &&
                        boot_receipt.startupTitleFrame == 0 &&
                        boot_receipt.startupTitleFrameMax == 0 &&
                        boot_receipt.startupTitleReady == 1,
                    "M11 DM2 startup remains on the static source menu frame");
        if (dm2_v1_boot_gdat_image_asset_fetch(profile,
                                               5,
                                               0,
                                               4,
                                               &menu_pixels,
                                               &menu_w,
                                               &menu_h,
                                               &menu_stride) == 0 &&
            menu_pixels && menu_w == 320 && menu_h == 200 &&
            menu_stride >= menu_w) {
            DM2_V1_InterfacePalette palette;
            int palette_ready =
                dm2_v1_boot_interface_palette(profile, &palette);
            int y;
            for (y = 0; y < menu_h && menu_x < 0; ++y) {
                int x;
                for (x = 0; x < menu_w; ++x) {
                    if (x < 64 && y < 64) {
                        continue;
                    }
                    if (x >= 78 && x < 242 && y >= 50 && y < 140) {
                        continue;
                    }
                    {
                        unsigned char source =
                            menu_pixels[y * menu_stride + x];
                        if (!palette_ready || source == 0u || source >= 16u ||
                            palette.palette16[source] == source) {
                            continue;
                        }
                        menu_x = x;
                        menu_y = y;
                        break;
                    }
                }
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            {
                unsigned char source = 0u;
                unsigned char expected = 0u;
                uint8_t presented_palette[256][3];
                if (menu_x >= 0) {
                    source = menu_pixels[menu_y * menu_stride + menu_x];
                    expected = source;
                }
                expect_true(palette_ready && menu_x >= 0 &&
                                framebuffer[menu_y * 320 + menu_x] == expected,
                            "M11 DM2 startup menu preserves raw GDAT palette indices");
                expect_true(palette_ready &&
                                M11_Render_CopyIndexedPaletteRgb6(
                                    presented_palette) &&
                                memcmp(palette.rgb6, presented_palette,
                                       sizeof(palette.rgb6)) == 0,
                            "M11 DM2 startup menu presents the verified dtPalIRGB palette");
            }
            expect_true(strstr(view.lastOutcome, "DM2 STARTUP GDAT") == NULL &&
                            strstr(view.lastOutcome,
                                   "DM2 STARTUP GDAT REQUIRED") == NULL,
                        "M11 DM2 startup draw adds no host-authored GDAT status text");
        }
        dm2_v1_boot_gdat_image_asset_free(menu_pixels);
    }
    {
        DM2_V1_StartupMenuAuxPointerLayout aux_pointer_layout;
        uint8_t *credits_pixels = NULL;
        uint32_t menu_raw_hash = 0u;
        uint32_t menu_raw_byte_count = 0u;
        uint32_t credits_raw_hash = 0u;
        uint32_t credits_raw_byte_count = 0u;
        int credits_w = 0;
        int credits_h = 0;
        int credits_stride = 0;
        int sample_x = -1;
        int sample_y = -1;
        int credits_x;
        int credits_y;
        int dismiss_x;
        int dismiss_y;
        memset(&aux_pointer_layout, 0, sizeof(aux_pointer_layout));
        expect_true(dm2_v1_boot_startup_menu_aux_pointer_layout(
                        profile, &aux_pointer_layout) &&
                        aux_pointer_layout.valid &&
                        aux_pointer_layout.show_credits.w > 0 &&
                        aux_pointer_layout.show_credits.h > 0 &&
                        aux_pointer_layout.quit_game.w > 0 &&
                        aux_pointer_layout.quit_game.h > 0 &&
                        aux_pointer_layout.dismiss_credits.w > 0 &&
                        aux_pointer_layout.dismiss_credits.h > 0,
                    "M11 DM2 obtains credits, quit and dismiss rectangles from verified GDAT");
        expect_true(dm2_v1_boot_gdat_raw_asset_proof(profile, 5, 0, 4,
                                                      0x324d5257u,
                                                      &menu_raw_hash,
                                                      &menu_raw_byte_count) &&
                        dm2_v1_boot_gdat_raw_asset_proof(profile, 5, 0, 1,
                                                          0x32435244u,
                                                          &credits_raw_hash,
                                                          &credits_raw_byte_count) &&
                        menu_raw_hash != 0u && credits_raw_hash != 0u &&
                        menu_raw_byte_count > 0u && credits_raw_byte_count > 0u &&
                        menu_raw_hash != credits_raw_hash,
                    "M11 DM2 keeps separate original GDAT payloads for menu and credits");
        credits_x = aux_pointer_layout.show_credits.x +
            aux_pointer_layout.show_credits.w / 2;
        credits_y = aux_pointer_layout.show_credits.y +
            aux_pointer_layout.show_credits.h / 2;
        dismiss_x = aux_pointer_layout.dismiss_credits.x +
            aux_pointer_layout.dismiss_credits.w / 2;
        dismiss_y = aux_pointer_layout.dismiss_credits.y +
            aux_pointer_layout.dismiss_credits.h / 2;
        expect_true(M11_GameView_HandlePointer(&view, credits_x, credits_y, 1) ==
                        M11_GAME_INPUT_REDRAW &&
                        view.dm2State.startup_credits_active == 1 &&
                        view.dm2State.startup_credits_remaining_ticks == 1800,
                    "M11 DM2 credits enter only through the source RAW4 rectangle");
        if (dm2_v1_boot_gdat_image_asset_fetch(profile, 5, 0, 1,
                                               &credits_pixels, &credits_w,
                                               &credits_h,
                                               &credits_stride) == 0 &&
            credits_pixels && credits_w == 320 && credits_h == 200 &&
            credits_stride >= credits_w) {
            DM2_V1_InterfacePalette palette;
            int palette_ready = dm2_v1_boot_interface_palette(profile,
                                                                &palette);
            int y;
            /* A nonzero high palette index cannot detect the old bug: only
             * BPP4 credits are remapped through dtPalette16.  Find a BPP8
             * source index whose interface-table mapping differs and prove
             * M11 keeps the original physical index. */
            for (y = 0; y < credits_h && sample_x < 0; ++y) {
                int x;
                for (x = 0; x < credits_w; ++x) {
                    unsigned char source =
                        credits_pixels[y * credits_stride + x];
                    if (palette_ready && source > 0u && source < 16u &&
                        palette.palette16[source] != source) {
                        sample_x = x;
                        sample_y = y;
                        break;
                    }
                }
            }
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(&view, framebuffer, 320, 200);
            expect_true(palette_ready && sample_x >= 0 && sample_y >= 0 &&
                            framebuffer[sample_y * 320 + sample_x] ==
                                credits_pixels[sample_y * credits_stride + sample_x],
                        "M11 DM2 credits preserve palette-sensitive BPP8 source indices");
            {
                uint8_t presented_palette[256][3];
                expect_true(M11_Render_CopyIndexedPaletteRgb6(
                                    presented_palette) &&
                                memcmp(palette.rgb6, presented_palette,
                                       sizeof(palette.rgb6)) == 0,
                            "M11 DM2 credits present the verified dtPalIRGB palette");
            }
        } else {
            expect_true(0, "M11 DM2 credits fetches original TITLE dt07/1");
        }
        dm2_v1_boot_gdat_image_asset_free(credits_pixels);
        view.dm2State.startup_credits_remaining_ticks = 1;
        expect_true(M11_GameView_AdvanceIdleTick(&view) ==
                        M11_GAME_INPUT_REDRAW &&
                        view.dm2State.startup_credits_active == 0 &&
                        view.dm2State.startup_credits_remaining_ticks == 0,
                    "M11 DM2 credits return after the source 1,800-step countdown");
        expect_true(M11_GameView_HandlePointer(&view, credits_x, credits_y, 1) ==
                        M11_GAME_INPUT_REDRAW &&
                        view.dm2State.startup_credits_active == 1,
                    "M11 DM2 credits may re-enter from the source menu event");
        expect_true(M11_GameView_HandlePointer(&view, dismiss_x, dismiss_y, 1) ==
                        M11_GAME_INPUT_REDRAW &&
                        view.dm2State.startup_credits_active == 0 &&
                        view.dm2State.startup_credits_remaining_ticks == 0,
                    "M11 DM2 credits leave only through source event 239");
        expect_true(M11_GameView_HandlePointer(&view, credits_x, credits_y, 1) ==
                        M11_GAME_INPUT_REDRAW &&
                        view.dm2State.startup_credits_active == 1,
                    "M11 DM2 credits may re-enter before a secondary click");
        expect_true(M11_GameView_HandlePointerButton(
                        &view, dismiss_x, dismiss_y,
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) ==
                        M11_GAME_INPUT_REDRAW &&
                        view.dm2State.startup_credits_active == 0 &&
                        view.dm2State.startup_credits_remaining_ticks == 0,
                    "M11 DM2 credits leave through the source right-button 239 event");
    }
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
                    M11_GAME_INPUT_IGNORED &&
                    view.dm2State.startup_menu_active == 1,
                "M11 DM2 startup rejects unproven host keyboard navigation");
    /* This section audits the private, pre-commit GAME_LOAD construction.
     * Keep its title-menu view intact: the separate fresh-view probe below
     * drives the real 0xD7 pointer event and verifies the public commit.
     * Rebuilding this retained source candidate must not itself create a
     * party or close SHOW_MENU_SCREEN. */
    expect_true(profile && dm2_v1_boot_prepare_new_game_world(profile) &&
                    view.dm2State.startup_menu_active == 1 &&
                    view.dm2State.level_loaded == 0 &&
                    !profile->source_game_load_session_ready,
                "DM2 prepares the source GAME_LOAD candidate without publishing it");
    profile = (DM2_V1_BootProfile *)view.dm2BootProfile;
    memset(&prepared_mirror_roster, 0, sizeof(prepared_mirror_roster));
    expect_true(profile &&
                    (profile_new_game_owner =
                        (const DM2_V1_GameLoadWorldOwner *)
                            dm2_v1_boot_prepared_new_game_world_readonly(
                                profile)) != NULL &&
                    profile_new_game_owner->source_preselection_ready &&
                    profile_new_game_owner->preselection_mirror_roster.valid &&
                    profile_new_game_owner->preselection_mirror_roster.incomplete_game_load &&
                    profile_new_game_owner->preselection_mirror_roster.candidate_count > 0 &&
                    profile_new_game_owner->preselection_mirror_roster.candidate_count ==
                        profile_new_game_owner->preselection_dyn4_roster.selector_count &&
                    profile_new_game_owner->actuator_generators_processed &&
                    profile_new_game_owner->source_map_context_materialized &&
                    profile_new_game_owner->preselection_local_graphics.valid &&
                    profile_new_game_owner->preselection_map_doors.committed &&
                    profile_new_game_owner->preselection_map_doors.map ==
                        profile_new_game_owner->source_party_map &&
                    profile_new_game_owner->preselection_map_objects.committed &&
                    profile_new_game_owner->preselection_map_objects.map ==
                        profile_new_game_owner->source_party_map &&
                    profile_new_game_owner->preselection_map_texts.committed &&
                    profile_new_game_owner->preselection_map_texts.map ==
                        profile_new_game_owner->source_party_map &&
                    profile_new_game_owner->preselection_map_teleporters.committed &&
                    profile_new_game_owner->preselection_map_teleporters.map ==
                        profile_new_game_owner->source_party_map &&
                    profile_new_game_owner->preselection_map_actuators.committed &&
                    profile_new_game_owner->preselection_map_actuators.map ==
                        profile_new_game_owner->source_party_map &&
                    profile_new_game_owner->preselection_map_creatures.committed &&
                    profile_new_game_owner->preselection_map_creatures.map ==
                        profile_new_game_owner->source_party_map &&
                    profile_new_game_owner->preselection_creature_possession_count ==
                        (uint16_t)profile_new_game_owner->preselection_map_creatures.creature_record_count &&
                    profile_new_game_owner->preselection_light.valid &&
                    profile_new_game_owner->preselection_scene_materialized &&
                    profile_new_game_owner->preselection_scene_plan.valid &&
                    profile_new_game_owner->preselection_c_light.valid &&
                    profile_new_game_owner->preselection_view.valid &&
                    profile_new_game_owner->preselection_viewport.valid &&
                    profile_new_game_owner->preselection_viewport.map ==
                        profile_new_game_owner->source_party_map &&
                    profile_new_game_owner->preselection_viewport.map_data_hash ==
                        profile_new_game_owner->preselection_entrance_map.map_data_hash &&
                    profile_new_game_owner->preselection_viewport.source_cell_count > 0u &&
                    profile_new_game_owner->preselection_viewport.source_viewport_hash != 0u &&
                    dm2_test_preselection_view_matches_owner(
                        profile_new_game_owner) &&
                    dm2_test_preselection_doors_match_owner(
                        profile_new_game_owner) &&
                    dm2_test_preselection_objects_match_owner(
                        profile_new_game_owner) &&
                    dm2_test_preselection_texts_match_owner(
                        profile_new_game_owner) &&
                    dm2_test_preselection_teleporters_match_owner(
                        profile_new_game_owner) &&
                    dm2_test_preselection_actuators_match_owner(
                        profile_new_game_owner) &&
                    dm2_test_preselection_creatures_match_owner(
                        profile_new_game_owner) &&
                    dm2_test_preselection_creature_possessions_match_owner(
                        profile_new_game_owner) &&
                    profile_new_game_owner->champion_selection_materialized &&
                    profile_new_game_owner->selected_mirror_count == 1u &&
                    profile_new_game_owner->selected_mirrors[0].map == 0 &&
                    profile_new_game_owner->selected_mirrors[0].x == 0 &&
                    profile_new_game_owner->selected_mirrors[0].y == 0 &&
                    profile_new_game_owner->selected_mirrors[0].mirror_object_id != 0u &&
                    profile_new_game_owner->selected_party.heros_in_party == 1 &&
                    profile_new_game_owner->source_startend_first_champion_released &&
                    profile_new_game_owner->source_startend_first_champion_tick == 0u &&
                    profile_new_game_owner->source_startend_first_champion_object_id ==
                        profile_new_game_owner->selected_mirrors[0].mirror_object_id &&
                    !profile->source_game_load_session_ready,
                "M11 NEW GAME privately runs INIT_CHAMPIONS from the real (0,0) DB3 chain before input");
    profile_preselection_turn_owner =
        (DM2_V1_GameLoadWorldOwner *)(void *)profile_new_game_owner;
    expect_true(profile_preselection_turn_owner &&
                    M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_LEFT) ==
                        M11_GAME_INPUT_IGNORED &&
                    profile_preselection_turn_owner->source_party_x == 1u &&
                    profile_preselection_turn_owner->source_party_y == 8u &&
                    profile_preselection_turn_owner->source_party_direction == 0u &&
                    view.dm2State.party_x == 0 && view.dm2State.party_y == 0 &&
                    view.dm2State.party_dir == 0 && view.dm2State.tick_count == 0 &&
                    !profile->source_game_load_session_ready,
                "M11 rejects the former partyless turn route after private INIT_CHAMPIONS");
    expect_true(profile_preselection_turn_owner &&
                    M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) ==
                        M11_GAME_INPUT_IGNORED &&
                    M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                        M11_GAME_INPUT_IGNORED &&
                    M11_GameView_HandleInput(&view, M12_MENU_INPUT_STRAFE_RIGHT) ==
                        M11_GAME_INPUT_IGNORED &&
                    M11_GameView_HandleInput(&view, M12_MENU_INPUT_DOWN) ==
                        M11_GAME_INPUT_IGNORED &&
                    M11_GameView_HandleInput(&view, M12_MENU_INPUT_STRAFE_LEFT) ==
                        M11_GAME_INPUT_IGNORED &&
                    profile_preselection_turn_owner->source_party_x == 1u &&
                    profile_preselection_turn_owner->source_party_y == 8u &&
                    profile_preselection_turn_owner->source_party_direction == 0u &&
                    profile_preselection_turn_owner->selected_party.heros_in_party == 1 &&
                    profile_preselection_turn_owner->champion_selection_materialized &&
                    view.dm2State.party_x == 0 && view.dm2State.party_y == 0 &&
                    view.dm2State.party_dir == 0 && view.dm2State.tick_count == 0 &&
                    !profile->source_game_load_session_ready,
                "M11 rejects all former partyless source events 1–6 after private INIT_CHAMPIONS");
    expect_true(profile &&
                    dm2_v1_boot_prepared_new_game_mirror_roster(
                        profile, &prepared_mirror_roster) &&
                    prepared_mirror_roster.valid &&
                    profile_new_game_owner &&
                    memcmp(&prepared_mirror_roster,
                           &profile_new_game_owner->preselection_mirror_roster,
                           sizeof(prepared_mirror_roster)) == 0,
                "M11 can obtain only the retained source mirror roster");
    if (profile && source_transaction.party.admissions[0].valid) {
        const DM2_V1_BootChampionSelectionCandidate *source_selection =
            &source_transaction.party.admissions[0].selection;

        expect_true(!dm2_v1_boot_select_prepared_new_game_champion_by_mirror(
                        profile, 0xffffu) &&
                    !dm2_v1_boot_select_prepared_new_game_champion_by_mirror(
                        profile, source_selection->mirror.object_id) &&
                    (profile_new_game_owner =
                        (const DM2_V1_GameLoadWorldOwner *)
                            dm2_v1_boot_prepared_new_game_world_readonly(profile)) != NULL &&
                    profile_new_game_owner->selected_mirror_count == 1u &&
                    profile_new_game_owner->selected_party.heros_in_party == 1 &&
                    profile_new_game_owner->champion_selection_materialized &&
                    !profile->source_game_load_session_ready &&
                    view.world.party.championCount == 0 &&
                    view.dm2State.leader_hand_object == 0u,
                    "DM2 keeps further mirror selection blocked until the full source click owner exists");
    }
    /* startend.cpp::DM2_2f3f_0789 is part of fresh GAME_LOAD and therefore
     * runs while rebuilding the hash-admitted owner, before input. */
    expect_true(profile && dm2_v1_boot_prepare_new_game_world(profile),
                "DM2 rebuilds the source New Game predecessor before retaining its clone");
    profile_new_game_owner = profile ?
        (const DM2_V1_GameLoadWorldOwner *)
            dm2_v1_boot_prepared_new_game_world_readonly(profile) : NULL;
    profile_runtime_candidate = profile ?
        (const DM2_V1_GameLoadRuntimeSessionCandidate *)
            dm2_v1_boot_new_game_runtime_candidate_readonly(profile) : NULL;
    expect_true(profile_new_game_owner != NULL &&
                    profile_runtime_candidate != NULL,
                "DM2 retains a private GAME_LOAD clone after startend");
    if (profile_new_game_owner && profile_runtime_candidate) {
        expect_true((profile_runtime_candidate->valid &&
                     !profile->source_game_load_session_ready) ||
                    (profile_new_game_owner->source_party_x ==
                        profile_new_game_owner->preselection_entrance.x &&
                    profile_new_game_owner->source_party_y ==
                        profile_new_game_owner->preselection_entrance.y &&
                    profile_new_game_owner->champion_selection_materialized &&
                    profile_new_game_owner->selected_party.heros_in_party == 1 &&
                    profile_new_game_owner->source_startend_first_champion_released &&
                    profile_new_game_owner->preselection_init_game_ui_materialized &&
                    profile_new_game_owner->preselection_init_game_ui.valid &&
                    profile_new_game_owner->preselection_init_game_ui.runtime.active_tree == 5u &&
                    profile_new_game_owner->preselection_init_game_ui.initial_tree.valid &&
                    profile_new_game_owner->preselection_init_game_ui.initial_tree.selected_tree == 5 &&
                    profile_new_game_owner->preselection_init_game_ui.predicates.champion_inventory == 0u &&
                    profile_new_game_owner->preselection_init_game_ui.predicates.champion_hp[0] == 0u &&
                    profile_runtime_candidate->valid &&
                    profile_runtime_candidate->source_transaction_hash ==
                        profile_new_game_owner->source_transaction_hash &&
                    profile_runtime_candidate->record_pools.pools[4].bytes !=
                        profile_new_game_owner->record_pools.pools[4].bytes &&
                    profile_runtime_candidate->movement.valid &&
                    profile_runtime_candidate->movement.delayed_move_ticks == 0 &&
                    profile_runtime_candidate->movement.delayed_target_x == 0 &&
                    profile_runtime_candidate->movement.delayed_target_y == 0 &&
                    profile_runtime_candidate->movement.delayed_direction == 0 &&
                    profile_runtime_candidate->movement.delayed_command == 0 &&
                    profile_runtime_candidate->movement.move_clock == 0 &&
                    profile_runtime_candidate->movement.move_event == 0 &&
                    profile_runtime_candidate->movement.move_event_direction == 0 &&
                    profile_runtime_candidate->movement.pending_creature ==
                        DM2_V1_RECORD_HANDLE_END &&
                    !profile_runtime_candidate->movement.command_in_progress &&
                    profile_runtime_candidate->moverec.valid &&
                    profile_runtime_candidate->moverec.v1e0390_l00 == 0u &&
                    profile_runtime_candidate->moverec.v1e1020 == 0 &&
                    profile_runtime_candidate->moverec.v1e1024 == 0 &&
                    profile_runtime_candidate->moverec.v1e1026 == 0 &&
                    profile_runtime_candidate->moverec.v1e1028 == 0 &&
                    profile_runtime_candidate->moverec.v1e102a == 0 &&
                    profile_runtime_candidate->moverec.v1e102c == 0 &&
                    profile_runtime_candidate->moverec.v1e102e == 0 &&
                    profile_runtime_candidate->moverec.v1d3248_before_final_change == -1 &&
                    profile_runtime_candidate->moverec.v1d3248 ==
                        profile_runtime_candidate->current_map &&
                    profile_runtime_candidate->init_game_ui.valid &&
                    profile_runtime_candidate->init_game_ui.runtime.active_tree == 5u &&
                    profile_runtime_candidate->init_game_ui.initial_tree.valid &&
                    profile_runtime_candidate->init_game_ui.initial_tree.selected_tree == 5 &&
                    profile_runtime_candidate->init_game_ui.predicates.champion_inventory == 0u &&
                    profile_runtime_candidate->init_game_ui.predicates.champion_hp[0] == 0u &&
                    memcmp(&profile_runtime_candidate->init_game_ui,
                           &profile_new_game_owner->preselection_init_game_ui,
                           sizeof(profile_runtime_candidate->init_game_ui)) == 0 &&
                    profile_runtime_candidate->init_game_ui.expanded_actions[0].w0 == 0x80d7u &&
                    profile_runtime_candidate->init_game_ui.expanded_actions[0].w2 == 0x0197u &&
                    profile_runtime_candidate->init_game_ui.input_actions[0].w0 == 0x80d7u &&
                    profile_runtime_candidate->init_game_ui.input_actions[0].w2 == 0x001cu &&
                    profile_runtime_candidate->init_game_ui.source_table_hash != 0u &&
                    profile_runtime_candidate->local_level_graphics.valid &&
                    profile_runtime_candidate->local_level_graphics.map ==
                        profile_runtime_candidate->current_map &&
                    profile_runtime_candidate->local_level_graphics.map ==
                        profile_new_game_owner->preselection_local_graphics.map &&
                    profile_runtime_candidate->local_level_graphics.wall_count ==
                        profile_new_game_owner->preselection_local_graphics.wall_count &&
                    profile_runtime_candidate->local_level_graphics.floor_count ==
                        profile_new_game_owner->preselection_local_graphics.floor_count &&
                    profile_runtime_candidate->local_level_graphics.door_ornate_count ==
                        profile_new_game_owner->preselection_local_graphics.door_ornate_count &&
                    memcmp(profile_runtime_candidate->local_level_graphics.wall_gfx,
                           profile_new_game_owner->preselection_local_graphics.wall_gfx,
                           sizeof(profile_runtime_candidate->local_level_graphics.wall_gfx)) == 0 &&
                    memcmp(profile_runtime_candidate->local_level_graphics.floor_gfx,
                           profile_new_game_owner->preselection_local_graphics.floor_gfx,
                           sizeof(profile_runtime_candidate->local_level_graphics.floor_gfx)) == 0 &&
                    memcmp(profile_runtime_candidate->local_level_graphics.door_ornate_gfx,
                           profile_new_game_owner->preselection_local_graphics.door_ornate_gfx,
                           sizeof(profile_runtime_candidate->local_level_graphics.door_ornate_gfx)) == 0 &&
                    profile_runtime_candidate->local_level_graphics.source_list_hash ==
                        profile_new_game_owner->preselection_local_graphics.source_list_hash &&
                    profile_runtime_candidate->local_dyn_prelude.valid &&
                    profile_runtime_candidate->local_dyn_prelude.record_traversal_pending &&
                    profile_runtime_candidate->local_dyn_prelude.dyn4_pending &&
                    profile_runtime_candidate->local_dyn_prelude.source_v1e13fe[0] == 0u &&
                    profile_runtime_candidate->local_dyn_prelude.source_v1e13fe[1] == 0u &&
                    profile_runtime_candidate->local_dyn_prelude.source_map ==
                        profile_runtime_candidate->current_map &&
                    profile_runtime_candidate->local_dyn_prelude.source_music_type ==
                        dm2_v1_music_map[profile_runtime_candidate->current_map] &&
                    profile_runtime_candidate->local_dyn_prelude.source_party_count ==
                        profile_runtime_candidate->party.heros_in_party &&
                    profile_runtime_candidate->local_dyn_prelude.fixed_prefix_count == 34u &&
                    profile_runtime_candidate->local_dyn_prelude.map_selector_index == 33u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.count == 34 &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[0].cat == 0x01u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[0].type == 0xffu &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[0].sub1 == 0x02u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[0].sub2 == 0xffu &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[31].cat == 0x0fu &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[31].type == 0xffu &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[31].sub1 == 0x05u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[31].sub2 == 0x10u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[31].flags == 1 &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[32].cat == 0x0fu &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[32].type == 0xffu &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[32].sub1 == 0x05u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[32].sub2 == 0x39u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[33].cat == 0x03u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[33].type ==
                        (uint8_t)(profile_runtime_candidate->current_map + 1) &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[33].sub1 == 0x02u &&
                    profile_runtime_candidate->local_dyn_prelude.queue.entries[33].sub2 == 0xffu &&
                    profile_runtime_candidate->local_dyn_prelude.source_resource_hash != 0u &&
                    profile_runtime_candidate->local_dyn_map_scan.valid &&
                    profile_runtime_candidate->local_dyn_map_scan.map ==
                        profile_runtime_candidate->current_map &&
                    profile_runtime_candidate->local_dyn_map_scan.width ==
                        (uint16_t)profile_new_game_owner->preselection_entrance_map.width &&
                    profile_runtime_candidate->local_dyn_map_scan.height ==
                        (uint16_t)profile_new_game_owner->preselection_entrance_map.height &&
                    profile_runtime_candidate->local_dyn_map_scan.record_count ==
                        (uint16_t)profile_new_game_owner->preselection_entrance_map.record_count &&
                    profile_runtime_candidate->local_dyn_map_scan.record_capacity ==
                        profile_runtime_candidate->local_dyn_map_scan.record_count &&
                    profile_runtime_candidate->local_dyn_map_scan.marked_tile_count > 0u &&
                    profile_runtime_candidate->local_dyn_map_scan.root_count > 0u &&
                    profile_runtime_candidate->local_dyn_map_scan.records != NULL &&
                    profile_runtime_candidate->local_dyn_map_scan.source_trace_hash != 0u &&
                    !profile->source_game_load_session_ready),
                "DM2 retains source-initialized c_move state privately without publishing a session");
        if (profile_runtime_candidate->local_dyn_map_scan.valid) {
            const DM2_V1_GameLoadLocalDynMapScan *scan =
                &profile_runtime_candidate->local_dyn_map_scan;
            uint32_t trace_type_total = 0u;
            int trace_ok = 1;

            for (uint16_t type = 0u; type < DM2_V1_RECORD_POOL_COUNT; ++type)
                trace_type_total += scan->type_count[type];
            for (uint16_t visit_index = 0u;
                 visit_index < scan->record_count && trace_ok; ++visit_index) {
                const DM2_V1_GameLoadLocalDynRecordVisit *visit =
                    &scan->records[visit_index];
                const uint8_t *record = dm2_v1_record_pool_address(
                    &profile_runtime_candidate->record_pools,
                    (int16_t)visit->object_id);
                int16_t next = DM2_V1_RECORD_HANDLE_NULL;

                trace_ok = visit->type < DM2_V1_RECORD_POOL_COUNT &&
                    visit->x >= 0 && visit->x < (int16_t)scan->width &&
                    visit->y >= 0 && visit->y < (int16_t)scan->height &&
                    record != NULL && visit->record_size >= 4u &&
                    visit->word2 == ((uint16_t)record[2] |
                        ((uint16_t)record[3] << 8)) &&
                    dm2_v1_record_pool_next_link(
                        &profile_runtime_candidate->record_pools,
                        (int16_t)visit->object_id, &next) &&
                    visit->next_object_id == (uint16_t)next;
            }
            expect_true(trace_ok && trace_type_total == scan->record_count,
                "DM2 LOAD_LOCALLEVEL_DYN map scan retains every ordered mutable record-pool visit");
        }
        expect_true(dm2_test_local_dyn_record_effects_match_source(
                        profile_runtime_candidate),
            "DM2 LOAD_LOCALLEVEL_DYN retains source DB2 scratch marks and DB3 mirror selectors");
        if (profile_runtime_candidate->timer_queue.num_timers > 0 &&
            profile_runtime_candidate->timer_queue.indices &&
            profile_runtime_candidate->timer_queue.entries) {
            int16_t first_slot = profile_runtime_candidate->timer_queue.indices[0];
            if (first_slot >= 0 && first_slot < profile_runtime_candidate->timer_capacity) {
                const DM2_V1_TimerEntry *first_timer =
                    &profile_runtime_candidate->timer_entries[first_slot];
                runtime_candidate_first_timer_valid = first_timer->ttype != 0u;
                runtime_candidate_first_timer_type = first_timer->ttype;
                runtime_candidate_first_timer_actor = first_timer->actor;
                runtime_candidate_first_timer_value_a = (int16_t)(
                    (uint8_t)first_timer->xA |
                    ((uint16_t)(uint8_t)first_timer->yA << 8));
                runtime_candidate_first_timer_value_b = first_timer->wvalueB;
                runtime_candidate_first_timer_reserved = first_timer->dummya;
            }
        }
        memset(&runtime_candidate_handoff, 0, sizeof(runtime_candidate_handoff));
        memset(&runtime_candidate_view, 0, sizeof(runtime_candidate_view));
        if (profile && profile_runtime_candidate) {
            DM2_V1_GameLoadRuntimeSessionCandidate *tampered_candidate =
                (DM2_V1_GameLoadRuntimeSessionCandidate *)(uintptr_t)
                    profile_runtime_candidate;
            const uint32_t source_hash =
                tampered_candidate->source_transaction_hash;
            tampered_candidate->source_transaction_hash ^= 1u;
            expect_true(dm2_v1_runtime_handoff_game_load_candidate(
                            profile, &runtime_candidate_handoff) == 0 &&
                            profile->game_load_runtime_session_candidate ==
                                tampered_candidate &&
                            !profile->source_game_load_session_ready,
                        "DM2 rejects a cross-transaction candidate handoff atomically");
            tampered_candidate->source_transaction_hash = source_hash;
        }
        expect_true(profile &&
                        dm2_v1_runtime_handoff_game_load_candidate(
                            profile, &runtime_candidate_handoff) == 1 &&
                        runtime_candidate_handoff.valid &&
                        runtime_candidate_handoff.source_game_load_session_ready == 0 &&
                        runtime_candidate_handoff.candidate_hash ==
                            profile_runtime_candidate->candidate_hash &&
                        profile->game_load_runtime_session_candidate == NULL &&
                        dm2_v1_runtime_game_load_candidate_view(
                            &runtime_candidate_view) == 1 &&
                        runtime_candidate_view.valid &&
                        runtime_candidate_view.candidate_hash ==
                            runtime_candidate_handoff.candidate_hash &&
                        runtime_candidate_view.current_map ==
                            profile_runtime_candidate->current_map &&
                        runtime_candidate_view.party_count ==
                            profile_runtime_candidate->party.heros_in_party &&
                        runtime_candidate_view.first_timer_valid ==
                            runtime_candidate_first_timer_valid &&
                        runtime_candidate_view.first_timer_type ==
                            runtime_candidate_first_timer_type &&
                        runtime_candidate_view.first_timer_actor ==
                            runtime_candidate_first_timer_actor &&
                        runtime_candidate_view.first_timer_value_a ==
                            runtime_candidate_first_timer_value_a &&
                        runtime_candidate_view.first_timer_value_b ==
                            runtime_candidate_first_timer_value_b &&
                        runtime_candidate_view.first_timer_reserved ==
                            runtime_candidate_first_timer_reserved &&
                        !profile->source_game_load_session_ready &&
                        view.world.party.championCount == 0,
                    "DM2 transfers the complete private GAME_LOAD candidate into runtime without publishing playability");
        int runtime_candidate_spatial_found = 0;
        for (int probe_y = 0;
             probe_y < profile_runtime_candidate->map_context.height &&
                 !runtime_candidate_spatial_found; ++probe_y) {
            for (int probe_x = 0;
                 probe_x < profile_runtime_candidate->map_context.width;
                 ++probe_x) {
                runtime_candidate_spatial_x = (int16_t)probe_x;
                runtime_candidate_spatial_y = (int16_t)probe_y;
                memset(&runtime_candidate_spatial_query, 0,
                       sizeof(runtime_candidate_spatial_query));
                if (dm2_v1_runtime_game_load_candidate_query_nearest_creature(
                        &runtime_candidate_spatial_x,
                        &runtime_candidate_spatial_y, 0xffu,
                        &runtime_candidate_spatial_handle,
                        &runtime_candidate_spatial_query) == 1 &&
                    !runtime_candidate_spatial_query.blocked_missing_owner &&
                    runtime_candidate_spatial_query.input_x >= 0 &&
                    runtime_candidate_spatial_query.input_y >= 0) {
                    runtime_candidate_spatial_found = 1;
                    break;
                }
            }
        }
        expect_true(runtime_candidate_spatial_found,
                    "DM2 runtime candidate view routes c_querydb spatial lookup to the private owner");
        memset(&runtime_candidate_move_query, 0,
               sizeof(runtime_candidate_move_query));
        expect_true(dm2_v1_runtime_game_load_candidate_classify_move(
                        0u, profile_runtime_candidate->source_party_x,
                        profile_runtime_candidate->source_party_y,
                        profile_runtime_candidate->source_party_x,
                        profile_runtime_candidate->source_party_y,
                        &runtime_candidate_move_query) == 1 &&
                        runtime_candidate_move_query.valid &&
                        !runtime_candidate_move_query.blocked_missing_owner,
                    "DM2 runtime candidate view routes 12b4_0881 classification to the private owner");
        memset(&runtime_candidate_moverec_square, 0,
               sizeof(runtime_candidate_moverec_square));
        expect_true(dm2_v1_runtime_game_load_candidate_census_moverec_square(
                        profile_runtime_candidate->source_party_x,
                        profile_runtime_candidate->source_party_y,
                        &runtime_candidate_moverec_square) == 1 &&
                        runtime_candidate_moverec_square.valid &&
                        runtime_candidate_moverec_square.map ==
                        profile_runtime_candidate->current_map,
                    "DM2 runtime candidate view routes c_moverec census to the private record graph");
        /* Use a fresh clone with an empty private heap so the real door
         * actuator admission is tested independently of unrelated due
         * creature timers. */
        if (profile_new_game_owner && new_game_door_found &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &door_actuator_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry actuator_timer;
            DM2_V1_GameLoadCandidateActuateReceipt actuator_receipt;
            DM2_V1_GameLoadCandidateDoorStepReceipt candidate_step_receipt;
            const uint8_t *door_after;
            const int16_t door_slot = new_game_door_link;
            const uint8_t *door_before = dm2_v1_record_pool_address(
                &door_actuator_candidate.record_pools, door_slot);
            const uint16_t attributes_before = door_before ?
                (uint16_t)door_before[2] | ((uint16_t)door_before[3] << 8) : 0u;
            dm2_v1_timer_queue_init(&door_actuator_candidate.timer_queue,
                door_actuator_candidate.timer_entries,
                door_actuator_candidate.timer_indices,
                door_actuator_candidate.timer_capacity);
            dm2_v1_timer_entry_init(&actuator_timer);
            dm2_v1_timer_set_mticks(&actuator_timer,
                (int16_t)new_game_door_map,
                door_actuator_candidate.timer_queue.gametick);
            actuator_timer.ttype = 0x04u;
            actuator_timer.actor = 1u;
            actuator_timer.xA = (int8_t)new_game_door_x;
            actuator_timer.yA = (int8_t)new_game_door_y;
            actuator_timer.wvalueB = 0;
            memset(&actuator_receipt, 0, sizeof(actuator_receipt));
            expect_true(dm2_v1_timer_queue(&door_actuator_candidate.timer_queue,
                                &actuator_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_proceed_actuate_timer(
                                &door_actuator_candidate, 0u, &actuator_receipt) == 1 &&
                            actuator_receipt.valid && actuator_receipt.consumed &&
                            actuator_receipt.door_actuator_timer_queued &&
                            actuator_receipt.door_actuator_record == door_slot &&
                            actuator_receipt.door_actuator_direction == 0u &&
                            actuator_receipt.door_record_attributes_before ==
                                attributes_before &&
                            actuator_receipt.door_record_attributes_after ==
                                (uint16_t)((attributes_before &
                                            ~(uint16_t)0x0600u) | 0x0600u) &&
                            door_actuator_candidate.timer_queue.num_timers == 1 &&
                            door_actuator_candidate.timer_entries[
                                door_actuator_candidate.timer_queue.indices[0]].ttype == 0x01u &&
                            door_actuator_candidate.timer_entries[
                                door_actuator_candidate.timer_queue.indices[0]].actor == 0u &&
                            door_actuator_candidate.timer_entries[
                                door_actuator_candidate.timer_queue.indices[0]].wvalueB == door_slot &&
                            !profile->source_game_load_session_ready,
                        "DM2 queues a private source 0x01 door step from a real class-4 0x04 actuator");
            memset(&candidate_step_receipt, 0, sizeof(candidate_step_receipt));
            door_after = dm2_v1_record_pool_address(
                &door_actuator_candidate.record_pools, door_slot);
            expect_true(
                dm2_v1_game_load_runtime_session_candidate_proceed_door_step_timer(
                    &door_actuator_candidate, 0u, &candidate_step_receipt) == 1 &&
                candidate_step_receipt.valid &&
                candidate_step_receipt.consumed &&
                candidate_step_receipt.door_record_link == door_slot &&
                !candidate_step_receipt.blocked_party_collision &&
                !candidate_step_receipt.blocked_creature_collision &&
                !candidate_step_receipt.blocked_incomplete_chain &&
                door_actuator_candidate.timer_queue.num_timers >= 0 &&
                door_actuator_candidate.timer_queue.num_timers <= 1 &&
                door_after != NULL &&
                ((uint16_t)door_after[2] |
                 ((uint16_t)door_after[3] << 8)) ==
                    candidate_step_receipt.door_record_attributes_after,
                "DM2 consumes the queued private 0x01 door step in the same candidate transaction");
            dm2_v1_game_load_runtime_session_candidate_free(&door_actuator_candidate);
            memset(&door_actuator_candidate, 0, sizeof(door_actuator_candidate));
        }
        /* The runtime candidate must preserve the same source class-3 empty
         * branch as the pre-commit owner: pop 0x04, authenticate map/cell,
         * consume without a synthetic actuator mutation. */
        if (profile_new_game_owner && new_game_noop_map >= 0) {
            DM2_V1_GameLoadRuntimeSessionCandidate class3_candidate;
            DM2_V1_GameLoadCandidateTimerProcessReceipt class3_receipt;
            DM2_V1_TimerEntry class3_timer;
            memset(&class3_candidate, 0, sizeof(class3_candidate));
            memset(&class3_receipt, 0, sizeof(class3_receipt));
            dm2_v1_timer_entry_init(&class3_timer);
            expect_true(
                dm2_v1_game_load_runtime_session_candidate_init(
                    &class3_candidate, profile_new_game_owner) &&
                (dm2_v1_timer_queue_init(&class3_candidate.timer_queue,
                    class3_candidate.timer_entries,
                    class3_candidate.timer_indices,
                    class3_candidate.timer_capacity), 1) &&
                (dm2_v1_timer_set_mticks(&class3_timer,
                    (int16_t)new_game_noop_map,
                    class3_candidate.timer_queue.gametick), 1) &&
                ((class3_timer.ttype = 0x04u), 1) &&
                ((class3_timer.actor = 1u), 1) &&
                ((class3_timer.xA = (int8_t)new_game_noop_x), 1) &&
                ((class3_timer.yA = (int8_t)new_game_noop_y), 1) &&
                dm2_v1_timer_queue(&class3_candidate.timer_queue,
                    &class3_timer) >= 0 &&
                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                    &class3_candidate, 0u, &class3_receipt) == 1 &&
                class3_receipt.valid && class3_receipt.consumed &&
                class3_receipt.actuate.valid &&
                class3_receipt.actuate.source_noop &&
                class3_receipt.actuate.tile_class == 3u &&
                class3_candidate.timer_queue.num_timers == 0 &&
                !profile->source_game_load_session_ready,
                "DM2 candidate dispatcher consumes a source class-3 0x04 no-op");
            dm2_v1_game_load_runtime_session_candidate_free(&class3_candidate);
        }
        /* PROCESS_TIMER_0E uses the source A/B contract: DB type in A and
         * temporary item type in B.  Build the same direct-root shape used by
         * the runtime commit test, then prove record restoration and hero
         * mutation through the candidate dispatcher. */
        if (profile_new_game_owner) {
            DM2_V1_GameLoadRuntimeSessionCandidate item_candidate;
            DM2_V1_GameLoadCandidateTimerProcessReceipt item_receipt;
            DM2_V1_TimerEntry item_timer;
            int item_ready = 0;
            memset(&item_candidate, 0, sizeof(item_candidate));
            memset(&item_receipt, 0, sizeof(item_receipt));
            dm2_v1_timer_entry_init(&item_timer);
            if (dm2_v1_game_load_runtime_session_candidate_init(
                    &item_candidate, profile_new_game_owner)) {
                dm2_v1_timer_queue_init(&item_candidate.timer_queue,
                    item_candidate.timer_entries,
                    item_candidate.timer_indices,
                    item_candidate.timer_capacity);
                for (int item_hero = 0;
                     item_hero < item_candidate.party.heros_in_party &&
                     !item_ready; ++item_hero) {
                    for (int item_slot = 0; item_slot < DM2_NUM_ITEMS;
                         ++item_slot) {
                        uint16_t source_item = (uint16_t)
                            item_candidate.party.hero[item_hero].item[item_slot];
                        uint16_t db = (uint16_t)((source_item >> 10) & 0x0fu);
                        uint16_t direct = (uint16_t)(db << 10);
                        const uint8_t *src = dm2_v1_record_pool_address(
                            &item_candidate.record_pools, (int16_t)source_item);
                        uint8_t *dst = dm2_v1_record_pool_address_mut(
                            &item_candidate.record_pools, (int16_t)direct);
                        int size = dm2_v1_record_pool_record_size((int)db);
                        if (source_item == 0xffffu || source_item == 0xfffeu ||
                            (db != 5u && db != 6u && db != 10u) || !src ||
                            !dst || size <= 0)
                            continue;
                        memcpy(dst, src, (size_t)size);
                        item_candidate.party.hero[0].item[0] = (int16_t)direct;
                        item_timer.xA = (int8_t)db;
                        item_timer.wvalueB = (int16_t)(
                            (uint16_t)dm2_test_read_le16(src + 2) & 0x7fu);
                        item_timer.ttype = 0x0eu;
                        item_timer.actor = 0u;
                        item_ready = dm2_v1_timer_queue(
                            &item_candidate.timer_queue, &item_timer) >= 0;
                        break;
                    }
                }
                if (item_ready) {
                    const uint8_t *before_record =
                        dm2_v1_record_pool_address(&item_candidate.record_pools,
                                                   (int16_t)item_timer.xA << 10);
                    uint8_t record_before[16] = {0};
                    int record_size = dm2_v1_record_pool_record_size(
                        (int)(uint8_t)item_timer.xA);
                    if (before_record && record_size > 0 && record_size <= 16) {
                        memcpy(record_before, before_record, (size_t)record_size);
                        expect_true(
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &item_candidate, 0u, &item_receipt) == 1 &&
                            item_receipt.valid && item_receipt.consumed &&
                            item_receipt.process_0e.valid &&
                            item_receipt.process_0e.bonus_applied &&
                            item_candidate.timer_queue.num_timers == 0 &&
                            memcmp(record_before,
                                   dm2_v1_record_pool_address(
                                       &item_candidate.record_pools,
                                       (int16_t)((uint8_t)item_timer.xA << 10)),
                                   (size_t)record_size) == 0 &&
                            item_receipt.process_0e.bonus_applied,
                            "DM2 candidate dispatcher applies and restores source PROCESS_TIMER_0E");
                    }
                }
            }
            dm2_v1_game_load_runtime_session_candidate_free(&item_candidate);
        }
        /* 0x02 DESTROY_DOOR owns only the tile word: it clears the low
         * state bits to the source destroyed-door state and consumes the
         * message only after map/cell admission. */
        if (profile_new_game_owner) {
            DM2_V1_GameLoadRuntimeSessionCandidate destroy_door_candidate;
            DM2_V1_GameLoadCandidateTimerProcessReceipt destroy_door_receipt;
            DM2_V1_TimerEntry destroy_door_timer;
            const int destroy_door_map = profile_new_game_owner->current_map;
            const int destroy_door_x = 0;
            const int destroy_door_y = 0;
            const int destroy_door_before = dm2_v1_dungeon_get_tile_raw(
                &profile_new_game_owner->dungeon, destroy_door_map,
                destroy_door_x, destroy_door_y);
            memset(&destroy_door_candidate, 0, sizeof(destroy_door_candidate));
            if (destroy_door_before >= 0 &&
                dm2_v1_game_load_runtime_session_candidate_init(
                    &destroy_door_candidate, profile_new_game_owner)) {
                dm2_v1_timer_queue_init(&destroy_door_candidate.timer_queue,
                    destroy_door_candidate.timer_entries,
                    destroy_door_candidate.timer_indices,
                    destroy_door_candidate.timer_capacity);
                dm2_v1_dungeon_set_tile_raw(&destroy_door_candidate.dungeon,
                    destroy_door_map, destroy_door_x, destroy_door_y,
                    (uint16_t)((destroy_door_before & 0xfff8) | 0x0003));
                dm2_v1_timer_entry_init(&destroy_door_timer);
                dm2_v1_timer_set_mticks(&destroy_door_timer,
                    (int16_t)destroy_door_map,
                    destroy_door_candidate.timer_queue.gametick);
                destroy_door_timer.ttype = 0x02u;
                destroy_door_timer.xA = (int8_t)destroy_door_x;
                destroy_door_timer.yA = (int8_t)destroy_door_y;
                memset(&destroy_door_receipt, 0, sizeof(destroy_door_receipt));
                expect_true(dm2_v1_timer_queue(
                                &destroy_door_candidate.timer_queue,
                                &destroy_door_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &destroy_door_candidate, 0u,
                                &destroy_door_receipt) == 1 &&
                            destroy_door_receipt.valid &&
                            destroy_door_receipt.destroy_door.tile_mutated &&
                            destroy_door_receipt.destroy_door.tile_after ==
                                (uint16_t)((destroy_door_before & 0xfff8) | 0x0005) &&
                            destroy_door_candidate.timer_queue.num_timers == 0 &&
                            (dm2_v1_dungeon_get_tile_raw(&destroy_door_candidate.dungeon,
                                destroy_door_map, destroy_door_x, destroy_door_y) & 7) == 5 &&
                            !profile->source_game_load_session_ready,
                        "DM2 consumes a private 0x02 DESTROY_DOOR tile mutation");
                dm2_v1_timer_entry_init(&destroy_door_timer);
                dm2_v1_timer_set_mticks(&destroy_door_timer,
                    (int16_t)destroy_door_map,
                    destroy_door_candidate.timer_queue.gametick);
                destroy_door_timer.ttype = 0x02u;
                destroy_door_timer.xA = -1;
                destroy_door_timer.yA = -1;
                dm2_v1_timer_queue(&destroy_door_candidate.timer_queue,
                    &destroy_door_timer);
                memset(&destroy_door_receipt, 0, sizeof(destroy_door_receipt));
                expect_true(!dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &destroy_door_candidate, 0u,
                                &destroy_door_receipt) &&
                            destroy_door_receipt.destroy_door.blocked_map &&
                            destroy_door_candidate.timer_queue.num_timers == 1,
                        "DM2 keeps an out-of-bounds private 0x02 timer queued");
                dm2_v1_game_load_runtime_session_candidate_free(
                    &destroy_door_candidate);
            }
        }
        /* 0x0C PROCESS_TIMER_0C is the bounded hero timer owner: clear the
         * source hero timer index and set the live-hero ready flag. */
        if (profile_new_game_owner) {
            DM2_V1_GameLoadRuntimeSessionCandidate process_0c_candidate;
            DM2_V1_GameLoadCandidateTimerProcessReceipt process_0c_receipt;
            DM2_V1_TimerEntry process_0c_timer;
            const int process_0c_map = profile_new_game_owner->current_map;
            memset(&process_0c_candidate, 0, sizeof(process_0c_candidate));
            if (dm2_v1_game_load_runtime_session_candidate_init(
                    &process_0c_candidate, profile_new_game_owner)) {
                dm2_v1_timer_queue_init(&process_0c_candidate.timer_queue,
                    process_0c_candidate.timer_entries,
                    process_0c_candidate.timer_indices,
                    process_0c_candidate.timer_capacity);
                process_0c_candidate.party.heros_in_party = 1;
                process_0c_candidate.party.hero[0].curHP = 40;
                process_0c_candidate.party.hero[0].timeridx = 19;
                process_0c_candidate.party.hero[0].heroflag = 0x0001;
                dm2_v1_timer_entry_init(&process_0c_timer);
                dm2_v1_timer_set_mticks(&process_0c_timer,
                    (int16_t)process_0c_map,
                    process_0c_candidate.timer_queue.gametick);
                process_0c_timer.ttype = 0x0cu;
                process_0c_timer.actor = 0u;
                memset(&process_0c_receipt, 0, sizeof(process_0c_receipt));
                expect_true(dm2_v1_timer_queue(&process_0c_candidate.timer_queue,
                                &process_0c_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &process_0c_candidate, 0u,
                                &process_0c_receipt) == 1 &&
                            process_0c_receipt.valid &&
                            process_0c_receipt.process_0c.hero_mutated &&
                            process_0c_receipt.process_0c.timer_index_before == 19 &&
                            process_0c_receipt.process_0c.timer_index_after == -1 &&
                            process_0c_receipt.process_0c.hero_flags_after == 0x0801 &&
                            process_0c_candidate.timer_queue.num_timers == 0 &&
                            !profile->source_game_load_session_ready,
                        "DM2 consumes a private 0x0C hero timer and sets the live ready flag");
                dm2_v1_timer_entry_init(&process_0c_timer);
                dm2_v1_timer_set_mticks(&process_0c_timer,
                    (int16_t)process_0c_map,
                    process_0c_candidate.timer_queue.gametick);
                process_0c_timer.ttype = 0x0cu;
                process_0c_timer.actor = 1u;
                dm2_v1_timer_queue(&process_0c_candidate.timer_queue,
                    &process_0c_timer);
                memset(&process_0c_receipt, 0, sizeof(process_0c_receipt));
                expect_true(!dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &process_0c_candidate, 0u,
                                &process_0c_receipt) &&
                            process_0c_receipt.process_0c.blocked_actor &&
                            process_0c_candidate.timer_queue.num_timers == 1,
                        "DM2 keeps an invalid-actor private 0x0C timer queued");
                dm2_v1_game_load_runtime_session_candidate_free(&process_0c_candidate);
            }
        }
        /* 0x0D RESURRECTION phase zero is the complete local final phase:
         * apply BRING_CHAMPION_TO_LIFE to the real packed hero and consume
         * the timer. Altar/cloud phases remain separately gated. */
        if (profile_new_game_owner) {
            DM2_V1_GameLoadRuntimeSessionCandidate resurrection_candidate;
            DM2_V1_GameLoadCandidateTimerProcessReceipt resurrection_receipt;
            DM2_V1_TimerEntry resurrection_timer;
            const int resurrection_map = profile_new_game_owner->current_map;
            memset(&resurrection_candidate, 0, sizeof(resurrection_candidate));
            if (dm2_v1_game_load_runtime_session_candidate_init(
                    &resurrection_candidate, profile_new_game_owner)) {
                dm2_v1_timer_queue_init(&resurrection_candidate.timer_queue,
                    resurrection_candidate.timer_entries,
                    resurrection_candidate.timer_indices,
                    resurrection_candidate.timer_capacity);
                resurrection_candidate.party.heros_in_party = 1;
                resurrection_candidate.party.hero[0].curHP = 0;
                resurrection_candidate.party.hero[0].maxHP = 100;
                resurrection_candidate.party.hero[0].heroflag = 0x0001;
                resurrection_candidate.party.hero[0].ench_aura = 3;
                resurrection_candidate.party.hero[0].ench_power = 7;
                resurrection_candidate.party.hero[0].item[0] = 42;
                dm2_v1_timer_entry_init(&resurrection_timer);
                dm2_v1_timer_set_mticks(&resurrection_timer,
                    (int16_t)resurrection_map,
                    resurrection_candidate.timer_queue.gametick);
                resurrection_timer.ttype = 0x0du;
                resurrection_timer.actor = 0u;
                resurrection_timer.wvalueB = 0;
                memset(&resurrection_receipt, 0, sizeof(resurrection_receipt));
                expect_true(dm2_v1_timer_queue(
                                &resurrection_candidate.timer_queue,
                                &resurrection_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &resurrection_candidate, 0u,
                                &resurrection_receipt) == 1 &&
                            resurrection_receipt.valid &&
                            resurrection_receipt.resurrection.champion_revived &&
                            resurrection_receipt.resurrection.max_hp_after == 98 &&
                            resurrection_receipt.resurrection.cur_hp_after == 49 &&
                            resurrection_candidate.party.hero[0].curHP == 49 &&
                            resurrection_candidate.party.hero[0].heroflag == 0x4001 &&
                            resurrection_candidate.party.hero[0].item[0] == -1 &&
                            resurrection_candidate.party.hero[0].ench_aura == 0 &&
                            resurrection_candidate.party.hero[0].ench_power == 0 &&
                            resurrection_candidate.timer_queue.num_timers == 0 &&
                            !profile->source_game_load_session_ready,
                        "DM2 consumes private 0x0D resurrection phase zero");
                {
                    int altar_x = -1;
                    int altar_y = -1;
                    int altar_first = -1;
                    int found_altar_cell = 0;
                    const int altar_record_handle = (10 << 10);
                    uint8_t *altar_record = dm2_v1_record_pool_address_mut(
                        &resurrection_candidate.record_pools,
                        (int16_t)altar_record_handle);
                    for (int probe_x = 0;
                         probe_x < resurrection_candidate.map_context.width &&
                         !found_altar_cell; ++probe_x) {
                        for (int probe_y = 0;
                             probe_y < resurrection_candidate.map_context.height;
                             ++probe_y) {
                            int head = dm2_v1_dungeon_get_first_thing(
                                &resurrection_candidate.dungeon,
                                resurrection_candidate.current_map,
                                probe_x, probe_y);
                            if (head >= 0) {
                                altar_x = probe_x;
                                altar_y = probe_y;
                                altar_first = head;
                                found_altar_cell = 1;
                                break;
                            }
                            {
                                DM2_V1_GameLoadCandidateTimerProcessReceipt door_cloud_process;
                                int door_x = -1;
                                int door_y = -1;
                                int16_t door_link = DM2_V1_RECORD_HANDLE_NULL;
                                int door_found = 0;
                                int door_map = resurrection_candidate.current_map;
                                for (int probe_x = 0;
                                     probe_x < resurrection_candidate.map_context.width &&
                                     !door_found; ++probe_x) {
                                    for (int probe_y = 0;
                                         probe_y < resurrection_candidate.map_context.height;
                                         ++probe_y) {
                                        int raw = dm2_v1_dungeon_get_tile_raw(
                                            &resurrection_candidate.dungeon,
                                            door_map, probe_x, probe_y);
                                        int16_t head = (int16_t)
                                            dm2_v1_dungeon_get_first_thing(
                                                &resurrection_candidate.dungeon,
                                                door_map, probe_x, probe_y);
                                        if (raw < 0 || ((raw >> 5) & 7) != 4 ||
                                            head < 0 || head == DM2_V1_RECORD_HANDLE_END ||
                                            dm2_v1_record_handle_pool(head) != 0 ||
                                            dm2_v1_record_pool_address(
                                                &resurrection_candidate.record_pools, head) == NULL ||
                                            dm2_v1_dungeon_find_thing_of_type(
                                                &resurrection_candidate.dungeon, (uint16_t)head,
                                                3, 64) >= 0 ||
                                            dm2_v1_get_creature_at(
                                                &resurrection_candidate.record_pools,
                                                &resurrection_candidate.dungeon, door_map,
                                                probe_x, probe_y) != DM2_V1_RECORD_HANDLE_NULL)
                                            continue;
                                        door_x = probe_x;
                                        door_y = probe_y;
                                        door_link = head;
                                        door_found = 1;
                                        break;
                                    }
                                }
                                int16_t door_cloud = door_found
                                    ? dm2_v1_record_pool_alloc_new_record(
                                        &resurrection_candidate.record_pools, 15u)
                                    : DM2_V1_RECORD_HANDLE_NULL;
                                uint8_t *door_cloud_bytes = door_found
                                    ? dm2_v1_record_pool_address_mut(
                                        &resurrection_candidate.record_pools, door_cloud)
                                    : NULL;
                                int16_t door_state_before = door_found
                                    ? (int16_t)(dm2_v1_dungeon_get_tile_raw(
                                        &resurrection_candidate.dungeon, door_map,
                                        door_x, door_y) & 7)
                                    : -1;
                                expect_true(door_found && door_cloud_bytes != NULL,
                                    "DM2 finds a private door cell without DB3/DB4 effect owners");
                                if (door_found && door_cloud_bytes) {
                                    int16_t door_head = door_link;
                                    door_cloud_bytes[0] = (uint8_t)(DM2_V1_RECORD_HANDLE_END & 0xff);
                                    door_cloud_bytes[1] = (uint8_t)((DM2_V1_RECORD_HANDLE_END >> 8) & 0xff);
                                    /* SKWINSPX/v5 skcloud.cpp calls
                                     * DM2_ATTACK_DOOR with spell mode, which
                                     * gates on record byte 2 bit 7. */
                                    door_cloud_bytes[2] = 0x80u;
                                    door_cloud_bytes[3] = 0xffu;
                                    expect_true(dm2_v1_record_pool_append_to_list(
                                        &resurrection_candidate.record_pools,
                                        &door_head, door_cloud) == 1 &&
                                        dm2_v1_dungeon_get_first_thing(
                                            &resurrection_candidate.dungeon, door_map,
                                            door_x, door_y) == door_link,
                                        "DM2 attaches a source-shaped cloud behind the private door record");
                                    dm2_v1_timer_entry_init(&resurrection_timer);
                                    dm2_v1_timer_set_mticks(&resurrection_timer,
                                        door_map, resurrection_candidate.timer_queue.gametick);
                                    resurrection_timer.ttype = 0x19u;
                                    resurrection_timer.xA = (int8_t)door_x;
                                    resurrection_timer.yA = (int8_t)door_y;
                                    resurrection_timer.wvalueB = door_cloud;
                                    dm2_v1_timer_queue(&resurrection_candidate.timer_queue,
                                        &resurrection_timer);
                                    memset(&door_cloud_process, 0, sizeof(door_cloud_process));
                                    expect_true(
                                        dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                            &resurrection_candidate,
                                            resurrection_candidate.timer_queue.gametick,
                                            &door_cloud_process) == 1 &&
                                        door_cloud_process.cloud.valid &&
                                        door_cloud_process.cloud.door_damage > 0 &&
                                        door_cloud_process.cloud.door_destroyed &&
                                        (dm2_v1_dungeon_get_tile_raw(
                                            &resurrection_candidate.dungeon, door_map,
                                            door_x, door_y) & 7) == DM2_DOOR_STATE_DESTROYED &&
                                        door_state_before != DM2_DOOR_STATE_DESTROYED,
                                        "DM2 candidate applies source-gated spell cloud damage to a door owner");
                                }
                            }
                        }
                    }
                    expect_true(found_altar_cell && altar_record != NULL,
                        "DM2 finds a real private tile-chain cell for resurrection altar admission");
                    if (found_altar_cell && altar_record) {
                        altar_record[0] = (uint8_t)(altar_first & 0xff);
                        altar_record[1] = (uint8_t)((altar_first >> 8) & 0xff);
                        altar_record[2] = 0;
                        altar_record[3] = 0;
                        expect_true(dm2_v1_dungeon_set_first_thing(
                                        &resurrection_candidate.dungeon,
                                        resurrection_candidate.current_map,
                                        altar_x, altar_y,
                                        (uint16_t)altar_record_handle) == 0,
                            "DM2 installs a source-shaped DB10 hero-bones record in the private chain");
                        dm2_v1_timer_entry_init(&resurrection_timer);
                        dm2_v1_timer_set_mticks(&resurrection_timer,
                            (int16_t)resurrection_candidate.current_map,
                            resurrection_candidate.timer_queue.gametick);
                        resurrection_timer.ttype = 0x0du;
                        resurrection_timer.actor = 0u;
                        resurrection_timer.xA = (int8_t)altar_x;
                        resurrection_timer.yA = (int8_t)altar_y;
                        resurrection_timer.wvalueB = (int16_t)0x0100;
                        dm2_v1_timer_queue(&resurrection_candidate.timer_queue,
                            &resurrection_timer);
                        memset(&resurrection_receipt, 0, sizeof(resurrection_receipt));
                        expect_true(dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                        &resurrection_candidate, 0u,
                                        &resurrection_receipt) == 1 &&
                                    resurrection_receipt.resurrection.valid &&
                                    resurrection_receipt.resurrection.record_removed &&
                                    resurrection_receipt.resurrection.altar_record ==
                                        (int16_t)altar_record_handle &&
                                    dm2_v1_dungeon_get_first_thing(
                                        &resurrection_candidate.dungeon,
                                        resurrection_candidate.current_map,
                                        altar_x, altar_y) == altar_first &&
                                    dm2_v1_record_pool_address(
                                        &resurrection_candidate.record_pools,
                                        (int16_t)altar_record_handle)[0] == 0xffu &&
                                    resurrection_candidate.timer_queue.num_timers == 0,
                            "DM2 consumes private 0x0D altar phase and deallocates its DB10 record");
                    }
                }
                {
                    int cloud_x = -1;
                    int cloud_y = -1;
                    int cloud_cell_found = 0;
                    for (int probe_x = 0;
                         probe_x < resurrection_candidate.map_context.width &&
                         !cloud_cell_found; ++probe_x) {
                        for (int probe_y = 0;
                             probe_y < resurrection_candidate.map_context.height;
                             ++probe_y) {
                            int16_t chain = (int16_t)dm2_v1_dungeon_get_first_thing(
                                &resurrection_candidate.dungeon,
                                resurrection_candidate.current_map,
                                probe_x, probe_y);
                            int safe = 0;
                            int has_db3 = 0;
                            while (chain != DM2_V1_RECORD_HANDLE_END &&
                                   chain != DM2_V1_RECORD_HANDLE_NULL &&
                                   safe++ < 4096) {
                                int16_t next;
                                if (dm2_v1_record_handle_pool(chain) == 3)
                                    has_db3 = 1;
                                if (!dm2_v1_record_pool_next_link(
                                        &resurrection_candidate.record_pools,
                                        chain, &next)) {
                                    has_db3 = 1;
                                    break;
                                }
                                chain = next;
                            }
                            if (chain == DM2_V1_RECORD_HANDLE_NULL || safe >= 4096)
                                has_db3 = 1;
                            if ((dm2_v1_dungeon_get_tile_raw(
                                    &resurrection_candidate.dungeon,
                                    resurrection_candidate.current_map,
                                    probe_x, probe_y) & 0x10) != 0 &&
                                safe > 0 && !has_db3 &&
                                !(probe_x == resurrection_candidate.source_party_x &&
                                  probe_y == resurrection_candidate.source_party_y) &&
                                dm2_v1_get_creature_at(
                                    &resurrection_candidate.record_pools,
                                    &resurrection_candidate.dungeon,
                                    resurrection_candidate.current_map,
                                    probe_x, probe_y) ==
                                    DM2_V1_RECORD_HANDLE_NULL) {
                                cloud_x = probe_x;
                                cloud_y = probe_y;
                                cloud_cell_found = 1;
                                break;
                            }
                        }
                    }
                    expect_true(cloud_cell_found,
                        "DM2 finds a source tile chain without DB3 actuator ownership for cloud creation");
                    {
                        int16_t cloud_actuator =
                            dm2_v1_record_pool_alloc_new_record(
                                &resurrection_candidate.record_pools, 3u);
                        uint8_t *actuator =
                            dm2_v1_record_pool_address_mut(
                                &resurrection_candidate.record_pools,
                                cloud_actuator);
                        int actuator_installed = 0;
                        if (cloud_cell_found && actuator) {
                            actuator[0] = (uint8_t)(
                                dm2_v1_dungeon_get_first_thing(
                                    &resurrection_candidate.dungeon,
                                    resurrection_candidate.current_map,
                                    cloud_x, cloud_y) & 0xff);
                            actuator[1] = (uint8_t)(
                                (dm2_v1_dungeon_get_first_thing(
                                    &resurrection_candidate.dungeon,
                                    resurrection_candidate.current_map,
                                    cloud_x, cloud_y) >> 8) & 0xff);
                            actuator[2] = 0xa6; /* w2=0xffa6: universal 0x26 */
                            actuator[3] = 0xff;
                            actuator[4] = 0x00; /* action 0, once-only clear */
                            actuator[5] = 0x00;
                            if (dm2_v1_dungeon_set_first_thing(
                                    &resurrection_candidate.dungeon,
                                    resurrection_candidate.current_map,
                                    cloud_x, cloud_y,
                                    (uint16_t)cloud_actuator) == 0)
                                actuator_installed = 1;
                        }
                        expect_true(actuator_installed,
                            "DM2 installs a source-shaped matching DB3 cloud actuator");
                        dm2_v1_timer_entry_init(&resurrection_timer);
                        dm2_v1_timer_set_mticks(&resurrection_timer,
                            (int16_t)resurrection_map,
                            resurrection_candidate.timer_queue.gametick);
                        resurrection_timer.ttype = 0x0du;
                        resurrection_timer.actor = 0u;
                        resurrection_timer.xA = (int8_t)cloud_x;
                        resurrection_timer.yA = (int8_t)cloud_y;
                        resurrection_timer.wvalueB = (int16_t)0x0200;
                        dm2_v1_timer_queue(&resurrection_candidate.timer_queue,
                            &resurrection_timer);
                        memset(&resurrection_receipt, 0, sizeof(resurrection_receipt));
                        {
                            int cloud_ok =
                                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                    &resurrection_candidate, 0u,
                                    &resurrection_receipt);
                            expect_true(cloud_ok == 1 &&
                                    resurrection_receipt.resurrection.cloud_created &&
                                    actuator[4] == 0x04,
                                "DM2 invokes matching DB3 type-0x26 and toggles once-only state");
                        }
                    }
                    {
                        DM2_V1_GameLoadCandidateTimerProcessReceipt cloud_process;
                        uint32_t cloud_tick =
                            (uint32_t)resurrection_candidate.timer_queue.gametick + 5u;
                        memset(&cloud_process, 0, sizeof(cloud_process));
                        expect_true(
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &resurrection_candidate, cloud_tick, &cloud_process) == 1 &&
                            cloud_process.valid &&
                            cloud_process.valid &&
                            cloud_process.valid && cloud_process.consumed &&
                            cloud_process.timer_type == 0x19u &&
                            cloud_process.cloud.valid && cloud_process.cloud.requeued &&
                            cloud_process.cloud.cloud_type_before == 0x64u &&
                            cloud_process.cloud.cloud_type_after == 0x65u &&
                            resurrection_candidate.timer_queue.num_timers == 1,
                            "DM2 processes the source 0x64 cloud step and requeues it");
                        {
                            uint8_t *cloud_record_bytes =
                                dm2_v1_record_pool_address_mut(
                                    &resurrection_candidate.record_pools,
                                    cloud_process.cloud.cloud_record);
                            uint8_t saved_cloud_next[2];
                            saved_cloud_next[0] = cloud_record_bytes[0];
                            saved_cloud_next[1] = cloud_record_bytes[1];
                            cloud_record_bytes[0] = 0xffu;
                            cloud_record_bytes[1] = 0xffu;
                            memset(&cloud_process, 0, sizeof(cloud_process));
                            expect_true(
                                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                    &resurrection_candidate, cloud_tick + 1u,
                                    &cloud_process) == 0 &&
                                cloud_process.cloud.blocked_record &&
                                resurrection_candidate.timer_queue.num_timers == 1 &&
                                dm2_v1_record_pool_address(
                                    &resurrection_candidate.record_pools,
                                    cloud_process.cloud.cloud_record)[0] == 0xffu,
                                "DM2 rejects a malformed cloud tail before the 0x65 cut");
                            cloud_record_bytes = dm2_v1_record_pool_address_mut(
                                &resurrection_candidate.record_pools,
                                cloud_process.cloud.cloud_record);
                            cloud_record_bytes[0] = saved_cloud_next[0];
                            cloud_record_bytes[1] = saved_cloud_next[1];
                            /* Reuse the authenticated empty-floor DB15 for
                             * source ordinary lifecycle witnesses. */
                            cloud_record_bytes[2] = 0x07u;
                            cloud_record_bytes[3] = 0x08u;
                            memset(&cloud_process, 0, sizeof(cloud_process));
                            expect_true(
                                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                    &resurrection_candidate, cloud_tick + 1u,
                                    &cloud_process) == 1 &&
                                cloud_process.valid && cloud_process.consumed &&
                            cloud_process.cloud.requeued &&
                            cloud_process.cloud.cloud_type_before == 0x07u &&
                            cloud_process.cloud.cloud_type_after == 0x07u &&
                            cloud_process.cloud.cloud_strength_before == 0x08u &&
                            cloud_process.cloud.cloud_strength_after == 0x05u &&
                            cloud_record_bytes[3] == 0x05u &&
                                resurrection_candidate.timer_queue.num_timers == 1,
                                "DM2 candidate requeues source poison cloud with -3 decay");
                            cloud_record_bytes[2] = 0x28u;
                            cloud_record_bytes[3] = 0x38u;
                            memset(&cloud_process, 0, sizeof(cloud_process));
                            expect_true(
                                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                    &resurrection_candidate, cloud_tick + 2u,
                                    &cloud_process) == 1 &&
                                cloud_process.valid && cloud_process.consumed &&
                                cloud_process.cloud.requeued &&
                            cloud_process.cloud.cloud_type_before == 0x28u &&
                            cloud_process.cloud.cloud_type_after == 0x28u &&
                            cloud_process.cloud.cloud_strength_before == 0x38u &&
                            cloud_process.cloud.cloud_strength_after == 0x10u &&
                            cloud_record_bytes[3] == 0x10u &&
                                resurrection_candidate.timer_queue.num_timers == 1,
                                "DM2 candidate requeues source 0x28 cloud without 0x64 sound");
                            cloud_record_bytes[3] = 0x10u;
                            memset(&cloud_process, 0, sizeof(cloud_process));
                            expect_true(
                                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                    &resurrection_candidate, cloud_tick + 3u,
                                    &cloud_process) == 1 &&
                                cloud_process.valid && cloud_process.consumed &&
                                cloud_process.cloud.deallocated &&
                                resurrection_candidate.timer_queue.num_timers == 0,
                                "DM2 candidate cuts a weak source 0x28 cloud");
                            {
                                int party_x = resurrection_candidate.source_party_x;
                                int party_y = resurrection_candidate.source_party_y;
                                int16_t party_head = (int16_t)
                                    dm2_v1_dungeon_get_first_thing(
                                        &resurrection_candidate.dungeon,
                                        resurrection_candidate.source_party_map,
                                        party_x, party_y);
                                int16_t party_cloud =
                                    dm2_v1_record_pool_alloc_new_record(
                                        &resurrection_candidate.record_pools, 15u);
                                uint8_t *party_cloud_bytes =
                                    dm2_v1_record_pool_address_mut(
                                        &resurrection_candidate.record_pools,
                                        party_cloud);
                                int16_t damage_before =
                                    resurrection_candidate.source_pending_hero_damage[0];
                                int16_t displayed_before =
                                    resurrection_candidate.party.hero[0].damagesuffered;
                                int party_fixture_ready =
                                    party_cloud >= 0 && party_cloud_bytes != NULL &&
                                    party_head != DM2_V1_RECORD_HANDLE_NULL &&
                                    dm2_v1_get_creature_at(
                                        &resurrection_candidate.record_pools,
                                        &resurrection_candidate.dungeon,
                                        resurrection_candidate.source_party_map,
                                        party_x, party_y) ==
                                        DM2_V1_RECORD_HANDLE_NULL;
                                if (party_fixture_ready) {
                                    party_cloud_bytes[0] = (uint8_t)(party_head & 0xff);
                                    party_cloud_bytes[1] = (uint8_t)((party_head >> 8) & 0xff);
                                    party_cloud_bytes[2] = 0x01u;
                                    party_cloud_bytes[3] = 0x14u;
                                    expect_true(dm2_v1_dungeon_set_first_thing(
                                        &resurrection_candidate.dungeon,
                                        resurrection_candidate.source_party_map,
                                        party_x, party_y,
                                        (uint16_t)party_cloud) == 0,
                                        "DM2 installs a source-shaped ordinary cloud on the party cell");
                                    dm2_v1_timer_entry_init(&resurrection_timer);
                                    dm2_v1_timer_set_mticks(&resurrection_timer,
                                        resurrection_candidate.source_party_map,
                                        resurrection_candidate.timer_queue.gametick);
                                    resurrection_timer.ttype = 0x19u;
                                    resurrection_timer.xA = (int8_t)party_x;
                                    resurrection_timer.yA = (int8_t)party_y;
                                    resurrection_timer.wvalueB = party_cloud;
                                    dm2_v1_timer_queue(&resurrection_candidate.timer_queue,
                                        &resurrection_timer);
                                    memset(&cloud_process, 0, sizeof(cloud_process));
                                    expect_true(
                                        dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                            &resurrection_candidate,
                                            resurrection_candidate.timer_queue.gametick,
                                            &cloud_process) == 1 &&
                                        cloud_process.cloud.valid &&
                                        cloud_process.cloud.deallocated &&
                                        cloud_process.cloud.party_damage > 0 &&
                                        cloud_process.cloud.party_wounded_mask != 0 &&
                                        resurrection_candidate.source_pending_hero_damage[0] >
                                            damage_before &&
                                        resurrection_candidate.party.hero[0].damagesuffered ==
                                            displayed_before &&
                                        (resurrection_candidate.party.hero[0].heroflag &
                                            0x0800u) != 0,
                                        "DM2 candidate applies ordinary cloud strength to the party owner");
                                } else {
                                    expect_true(0,
                                        "DM2 has an authenticated creature-free party-cell cloud fixture");
                                }
                            }
                            {
                                int creature_map = -1;
                                int creature_x = -1;
                                int creature_y = -1;
                                int16_t creature_head = DM2_V1_RECORD_HANDLE_NULL;
                                int16_t creature_cloud = DM2_V1_RECORD_HANDLE_NULL;
                                uint8_t *creature_cloud_bytes = NULL;
                                int creature_fixture_ready = 0;
                                for (int probe_map = 0;
                                     probe_map < resurrection_candidate.dungeon.level_count &&
                                     !creature_fixture_ready; ++probe_map) {
                                    for (int probe_y = 0;
                                         probe_y < resurrection_candidate.dungeon.level_heights[probe_map] &&
                                         !creature_fixture_ready; ++probe_y) {
                                        for (int probe_x = 0;
                                             probe_x < resurrection_candidate.dungeon.level_widths[probe_map];
                                             ++probe_x) {
                                            int16_t found = dm2_v1_get_creature_at(
                                                &resurrection_candidate.record_pools,
                                                &resurrection_candidate.dungeon,
                                                probe_map, probe_x, probe_y);
                                            const uint8_t *found_record =
                                                found != DM2_V1_RECORD_HANDLE_NULL
                                                    ? dm2_v1_record_pool_address(
                                                        &resurrection_candidate.record_pools,
                                                        found) : NULL;
                                            const DM2_AIDefinition *found_ai = NULL;
                                            int poison_immune = found_record &&
                                                dm2_v1_caii_source_owner_ai_spec_def(
                                                    &resurrection_candidate.caii_source,
                                                    found_record[4], &found_ai) &&
                                                found_ai &&
                                                (((found_ai->w24 >> 8) & 0x0fu) == 0x0fu);
                                            if (found != DM2_V1_RECORD_HANDLE_NULL &&
                                                !poison_immune) {
                                                creature_map = probe_map;
                                                creature_x = probe_x;
                                                creature_y = probe_y;
                                                creature_head = (int16_t)
                                                    dm2_v1_dungeon_get_first_thing(
                                                        &resurrection_candidate.dungeon,
                                                        probe_map, probe_x, probe_y);
                                                creature_fixture_ready = 1;
                                                break;
                                            }
                                        }
                                    }
                                }
                                creature_cloud = creature_fixture_ready
                                    ? dm2_v1_record_pool_alloc_new_record(
                                        &resurrection_candidate.record_pools, 15u)
                                    : DM2_V1_RECORD_HANDLE_NULL;
                                creature_cloud_bytes = creature_cloud >= 0
                                    ? dm2_v1_record_pool_address_mut(
                                        &resurrection_candidate.record_pools,
                                        creature_cloud)
                                    : NULL;
                                creature_fixture_ready = creature_fixture_ready &&
                                    creature_cloud_bytes != NULL &&
                                    creature_head != DM2_V1_RECORD_HANDLE_NULL;
                                expect_true(creature_fixture_ready,
                                    "DM2 finds an authenticated creature-cell cloud fixture");
                                if (creature_fixture_ready) {
                                    int16_t old_head = creature_head;
                                    creature_cloud_bytes[0] = (uint8_t)(creature_head & 0xff);
                                    creature_cloud_bytes[1] = (uint8_t)((creature_head >> 8) & 0xff);
                                    creature_cloud_bytes[2] = 0x07u;
                                    creature_cloud_bytes[3] = 0xffu;
                                    expect_true(dm2_v1_dungeon_set_first_thing(
                                        &resurrection_candidate.dungeon,
                                        creature_map, creature_x, creature_y,
                                        (uint16_t)creature_cloud) == 0,
                                        "DM2 installs a source-shaped cloud ahead of the creature");
                                    dm2_v1_timer_entry_init(&resurrection_timer);
                                    dm2_v1_timer_set_mticks(&resurrection_timer,
                                        creature_map,
                                        resurrection_candidate.timer_queue.gametick);
                                    resurrection_timer.ttype = 0x19u;
                                    resurrection_timer.xA = (int8_t)creature_x;
                                    resurrection_timer.yA = (int8_t)creature_y;
                                    resurrection_timer.wvalueB = creature_cloud;
                                    expect_true(dm2_v1_timer_queue(
                                        &resurrection_candidate.timer_queue,
                                        &resurrection_timer) >= 0,
                                        "DM2 queues the creature-cell cloud timer");
                                    memset(&cloud_process, 0, sizeof(cloud_process));
                                    int creature_cloud_result =
                                        dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                            &resurrection_candidate,
                                            resurrection_candidate.timer_queue.gametick,
                                            &cloud_process);
                                    expect_true(
                                        creature_cloud_result == 1 &&
                                        cloud_process.cloud.valid &&
                                        cloud_process.cloud.requeued &&
                                        cloud_process.cloud.creature_damage > 0 &&
                                        cloud_process.cloud.creature_attacked &&
                                        resurrection_candidate.timer_queue.num_timers >= 2 &&
                                        dm2_v1_dungeon_get_first_thing(
                                            &resurrection_candidate.dungeon,
                                            creature_map, creature_x, creature_y) ==
                                            (uint16_t)creature_cloud &&
                                        dm2_v1_record_pool_address(
                                            &resurrection_candidate.record_pools,
                                            creature_cloud)[0] ==
                                            (uint8_t)(old_head & 0xff),
                                        "DM2 applies creature cloud damage through candidate CAII context");
                                }
                            }
                        }
                    }
                }
                dm2_v1_game_load_runtime_session_candidate_free(
                    &resurrection_candidate);
            }
        }
        /* 0x48 is a source-global hero timer: actor is a hero bitmask and
         * wvalueA is the signed enchantment-power decrement.  Use the real
         * candidate clone for ownership/heap admission, then seed only the
         * source-shaped hero fields needed to exercise the bounded consumer. */
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &ench_power_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry ench_power_timer;
            dm2_v1_timer_queue_init(&ench_power_candidate.timer_queue,
                ench_power_candidate.timer_entries,
                ench_power_candidate.timer_indices,
                ench_power_candidate.timer_capacity);
            ench_power_candidate.party.heros_in_party = 2;
            ench_power_candidate.party.hero[0].curHP = 100;
            ench_power_candidate.party.hero[0].ench_power = 5;
            ench_power_candidate.party.hero[1].curHP = 0;
            ench_power_candidate.party.hero[1].ench_power = 7;
            dm2_v1_timer_entry_init(&ench_power_timer);
            dm2_v1_timer_set_mticks(&ench_power_timer,
                (int16_t)ench_power_candidate.current_map,
                ench_power_candidate.timer_queue.gametick);
            ench_power_timer.ttype = 0x48u;
            ench_power_timer.actor = 0x03u;
            ench_power_timer.xA = 3;
            ench_power_timer.yA = 0;
            memset(&ench_power_timer_receipt, 0,
                   sizeof(ench_power_timer_receipt));
            expect_true(dm2_v1_timer_queue(&ench_power_candidate.timer_queue,
                                &ench_power_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 0u,
                                &ench_power_timer_receipt) == 1 &&
                            ench_power_timer_receipt.valid &&
                            ench_power_timer_receipt.consumed &&
                            ench_power_timer_receipt.timer_type == 0x48u &&
                            ench_power_timer_receipt.ench_power.valid &&
                            ench_power_timer_receipt.ench_power.actor_mask == 0x03u &&
                            ench_power_timer_receipt.ench_power.amount == 3 &&
                            ench_power_timer_receipt.ench_power.heroes_seen == 2 &&
                            ench_power_timer_receipt.ench_power.heroes_mutated == 1 &&
                            ench_power_timer_receipt.ench_power.heroes_skipped_dead == 1 &&
                            ench_power_candidate.party.hero[0].ench_power == 2 &&
                            ench_power_candidate.party.hero[1].ench_power == 7 &&
                            ench_power_candidate.timer_queue.num_timers == 0 &&
                            !profile->source_game_load_session_ready,
                        "DM2 consumes a private source 0x48 ENCH_POWER timer against the cloned party");
            dm2_v1_game_load_runtime_session_candidate_free(&ench_power_candidate);
            memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
        }
        /* 0x4B is source c_tim poison: the signed counter is consumed by
         * c_hero::poison, one pending wound is accumulated, and remaining
         * counters are requeued at source delay 0x24. */
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &poison_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry poison_timer;
            dm2_v1_timer_queue_init(&poison_candidate.timer_queue,
                poison_candidate.timer_entries,
                poison_candidate.timer_indices,
                poison_candidate.timer_capacity);
            poison_candidate.party.heros_in_party = 2;
            poison_candidate.source_next_champion_number = 2;
            poison_candidate.party.hero[0].curHP = 100;
            poison_candidate.party.hero[0].poison = 50;
            poison_candidate.party.hero[0].poisoned = 2;
            dm2_v1_timer_entry_init(&poison_timer);
            dm2_v1_timer_set_mticks(&poison_timer,
                (int16_t)poison_candidate.current_map,
                poison_candidate.timer_queue.gametick);
            poison_timer.ttype = 0x4bu;
            poison_timer.actor = 0u;
            poison_timer.xA = 10;
            poison_timer.yA = 0;
            memset(&poison_timer_receipt, 0, sizeof(poison_timer_receipt));
            expect_true(dm2_v1_timer_queue(&poison_candidate.timer_queue,
                                &poison_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &poison_candidate, 0u,
                                &poison_timer_receipt) == 1 &&
                            poison_timer_receipt.valid &&
                            poison_timer_receipt.consumed &&
                            poison_timer_receipt.timer_type == 0x4bu &&
                            poison_timer_receipt.poison.valid &&
                            poison_timer_receipt.poison.actor == 0 &&
                            poison_timer_receipt.poison.amount == 10 &&
                            poison_timer_receipt.poison.wound_amount == 1 &&
                            poison_timer_receipt.poison.poison_before == 50 &&
                            poison_timer_receipt.poison.poison_after == 49 &&
                            poison_timer_receipt.poison.poisoned_before == 2 &&
                            poison_timer_receipt.poison.poisoned_after == 2 &&
                            poison_timer_receipt.poison.requeued &&
                            poison_candidate.source_pending_hero_damage[0] == 1 &&
                            poison_candidate.party.hero[0].damagesuffered == 0 &&
                            (poison_candidate.party.hero[0].heroflag & 0x2800) == 0x2800 &&
                            poison_candidate.timer_queue.num_timers == 1 &&
                            !profile->source_game_load_session_ready,
                        "DM2 consumes a private source 0x4B POISON timer against the cloned party");
            dm2_v1_game_load_runtime_session_candidate_free(&poison_candidate);
            memset(&poison_candidate, 0, sizeof(poison_candidate));
        }
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &poison_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry poison_timer;
            dm2_v1_timer_queue_init(&poison_candidate.timer_queue,
                poison_candidate.timer_entries,
                poison_candidate.timer_indices,
                poison_candidate.timer_capacity);
            poison_candidate.party.heros_in_party = 1;
            poison_candidate.party.hero[0].curHP = 100;
            poison_candidate.party.hero[0].poison = 20;
            poison_candidate.party.hero[0].poisoned = 1;
            dm2_v1_timer_entry_init(&poison_timer);
            dm2_v1_timer_set_mticks(&poison_timer,
                (int16_t)poison_candidate.current_map,
                poison_candidate.timer_queue.gametick);
            poison_timer.ttype = 0x4bu;
            poison_timer.actor = 0u;
            poison_timer.xA = 1;
            poison_timer.yA = 0;
            memset(&poison_timer_receipt, 0, sizeof(poison_timer_receipt));
            expect_true(dm2_v1_timer_queue(&poison_candidate.timer_queue,
                                &poison_timer) >= 0 &&
                            !dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &poison_candidate, 0u,
                                &poison_timer_receipt) &&
                            poison_timer_receipt.poison.blocked_last_hero_owner &&
                            poison_candidate.party.hero[0].poison == 20 &&
                            poison_candidate.party.hero[0].poisoned == 1 &&
                            poison_candidate.timer_queue.num_timers == 1,
                        "DM2 keeps 0x4B fail-closed without the source last-hero owner");
            dm2_v1_game_load_runtime_session_candidate_free(&poison_candidate);
            memset(&poison_candidate, 0, sizeof(poison_candidate));
        }
        /* 0x47 is the source hero-enchantment flag countdown.  It owns the
         * private savegames1.b_02/v1e0976 pair, then sets heroflag 0x4000
         * only when the countdown expires and the selected hero is alive. */
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &ench_power_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry hero_ench_flag_timer;
            dm2_v1_timer_queue_init(&ench_power_candidate.timer_queue,
                ench_power_candidate.timer_entries,
                ench_power_candidate.timer_indices,
                ench_power_candidate.timer_capacity);
            ench_power_candidate.party.heros_in_party = 1;
            ench_power_candidate.party.hero[0].curHP = 100;
            ench_power_candidate.party.hero[0].heroflag = 0x0001;
            ench_power_candidate.source_hero_ench_countdown = 1u;
            ench_power_candidate.source_hero_ench_target = 1;
            dm2_v1_timer_entry_init(&hero_ench_flag_timer);
            dm2_v1_timer_set_mticks(&hero_ench_flag_timer,
                (int16_t)ench_power_candidate.current_map,
                ench_power_candidate.timer_queue.gametick);
            hero_ench_flag_timer.ttype = 0x47u;
            memset(&ench_power_timer_receipt, 0,
                   sizeof(ench_power_timer_receipt));
            expect_true(dm2_v1_timer_queue(&ench_power_candidate.timer_queue,
                                &hero_ench_flag_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 0u,
                                &ench_power_timer_receipt) == 1 &&
                            ench_power_timer_receipt.valid &&
                            ench_power_timer_receipt.consumed &&
                            ench_power_timer_receipt.timer_type == 0x47u &&
                            ench_power_timer_receipt.hero_ench_flag.valid &&
                            ench_power_timer_receipt.hero_ench_flag.countdown_before == 1u &&
                            ench_power_timer_receipt.hero_ench_flag.countdown_after == 0u &&
                            ench_power_timer_receipt.hero_ench_flag.countdown_expired &&
                            ench_power_timer_receipt.hero_ench_flag.hero_flag_set &&
                            ench_power_candidate.party.hero[0].heroflag == (int16_t)0x4001 &&
                            ench_power_candidate.timer_queue.num_timers == 0 &&
                            !profile->source_game_load_session_ready,
                        "DM2 consumes a private source 0x47 HERO_ENCH_FLAG timer atomically");
            dm2_v1_game_load_runtime_session_candidate_free(&ench_power_candidate);
            memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
        }
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &ench_power_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry hero_ench_flag_timer;
            dm2_v1_timer_queue_init(&ench_power_candidate.timer_queue,
                ench_power_candidate.timer_entries,
                ench_power_candidate.timer_indices,
                ench_power_candidate.timer_capacity);
            ench_power_candidate.party.heros_in_party = 1;
            ench_power_candidate.source_hero_ench_countdown = 4u;
            ench_power_candidate.source_hero_ench_target = 2;
            dm2_v1_timer_entry_init(&hero_ench_flag_timer);
            dm2_v1_timer_set_mticks(&hero_ench_flag_timer,
                (int16_t)ench_power_candidate.current_map,
                ench_power_candidate.timer_queue.gametick);
            hero_ench_flag_timer.ttype = 0x47u;
            memset(&ench_power_timer_receipt, 0,
                   sizeof(ench_power_timer_receipt));
            expect_true(dm2_v1_timer_queue(&ench_power_candidate.timer_queue,
                                &hero_ench_flag_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 0u,
                                &ench_power_timer_receipt) == 0 &&
                            ench_power_timer_receipt.hero_ench_flag.blocked_party &&
                            ench_power_candidate.source_hero_ench_countdown == 4u &&
                            ench_power_candidate.timer_queue.num_timers == 1,
                        "DM2 rolls back a private 0x47 HERO_ENCH_FLAG timer for an invalid target");
            dm2_v1_game_load_runtime_session_candidate_free(&ench_power_candidate);
            memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
        }
        /* 0x46 is the source light table delta and +8-tick continuation. */
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &ench_power_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry light_timer;
            dm2_v1_timer_queue_init(&ench_power_candidate.timer_queue,
                ench_power_candidate.timer_entries,
                ench_power_candidate.timer_indices,
                ench_power_candidate.timer_capacity);
            ench_power_candidate.source_light_level = 100;
            dm2_v1_timer_entry_init(&light_timer);
            dm2_v1_timer_set_mticks(&light_timer,
                (int16_t)ench_power_candidate.current_map,
                ench_power_candidate.timer_queue.gametick);
            light_timer.ttype = 0x46u;
            light_timer.xA = 2;
            light_timer.yA = 0;
            memset(&ench_power_timer_receipt, 0,
                   sizeof(ench_power_timer_receipt));
            expect_true(dm2_v1_timer_queue(&ench_power_candidate.timer_queue,
                                &light_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 0u,
                                &ench_power_timer_receipt) == 1 &&
                            ench_power_timer_receipt.valid &&
                            ench_power_timer_receipt.consumed &&
                            ench_power_timer_receipt.timer_type == 0x46u &&
                            ench_power_timer_receipt.light.valid &&
                            ench_power_timer_receipt.light.light_before == 100 &&
                            ench_power_timer_receipt.light.light_after == 114 &&
                            ench_power_timer_receipt.light.remaining == 1 &&
                            ench_power_timer_receipt.light.requeued &&
                            ench_power_candidate.timer_queue.num_timers == 1 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 8u,
                                &ench_power_timer_receipt) == 1 &&
                            ench_power_timer_receipt.light.light_before == 114 &&
                            ench_power_timer_receipt.light.light_after == 124 &&
                            !ench_power_timer_receipt.light.requeued &&
                            ench_power_candidate.source_light_level == 124 &&
                            ench_power_candidate.timer_queue.num_timers == 0,
                        "DM2 consumes and requeues the private source 0x46 LIGHT timer");
            dm2_v1_game_load_runtime_session_candidate_free(&ench_power_candidate);
            memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
        }
        /* 0x5A inactive arm: clear only the ornate frame high byte.  The
         * active decoration/GDAT/noise arm remains explicitly fail-closed. */
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &ench_power_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry ornate_noise_timer;
            int16_t ornate_record = DM2_V1_RECORD_HANDLE_NULL;
            uint8_t *ornate_bytes = NULL;
            const DM2_V1_RecordPool *ornate_pool =
                &ench_power_candidate.record_pools.pools[3];
            if (ornate_pool->record_count > 0 && ornate_pool->record_size >= 6)
                ornate_record = (int16_t)(3 << 10);
            if (ornate_record >= 0)
                ornate_bytes = dm2_v1_record_pool_address_mut(
                    &ench_power_candidate.record_pools, ornate_record);
            dm2_v1_timer_queue_init(&ench_power_candidate.timer_queue,
                ench_power_candidate.timer_entries,
                ench_power_candidate.timer_indices,
                ench_power_candidate.timer_capacity);
            if (ornate_bytes) {
                ornate_bytes[2] = 0x34;
                ornate_bytes[3] = 0xab;
                ornate_bytes[4] &= (uint8_t)~1u;
                dm2_v1_timer_entry_init(&ornate_noise_timer);
                dm2_v1_timer_set_mticks(&ornate_noise_timer,
                    (int16_t)ench_power_candidate.current_map,
                    ench_power_candidate.timer_queue.gametick);
                ornate_noise_timer.ttype = 0x5au;
                ornate_noise_timer.xA = 0;
                ornate_noise_timer.yA = 0;
                ornate_noise_timer.wvalueB = ornate_record;
                memset(&ench_power_timer_receipt, 0,
                       sizeof(ench_power_timer_receipt));
                expect_true(dm2_v1_timer_queue(
                                &ench_power_candidate.timer_queue,
                                &ornate_noise_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 0u,
                                &ench_power_timer_receipt) == 1 &&
                            ench_power_timer_receipt.ornate_noise.valid &&
                            ench_power_timer_receipt.ornate_noise.frame_cleared &&
                            ench_power_timer_receipt.ornate_noise.word2_before == 0xab34u &&
                            ench_power_timer_receipt.ornate_noise.word2_after == 0x2b34u &&
                            ornate_bytes[2] == 0x34 && ornate_bytes[3] == 0x2b &&
                            ench_power_candidate.timer_queue.num_timers == 0,
                        "DM2 consumes the private inactive 0x5A ORNATE_NOISE arm");
                ornate_bytes[4] = 1u;
                ornate_bytes[5] = 0u;
                dm2_v1_timer_entry_init(&ornate_noise_timer);
                dm2_v1_timer_set_mticks(&ornate_noise_timer,
                    (int16_t)ench_power_candidate.current_map,
                    ench_power_candidate.timer_queue.gametick);
                ornate_noise_timer.ttype = 0x5au;
                ornate_noise_timer.xA = 0;
                ornate_noise_timer.yA = 0;
                ornate_noise_timer.wvalueB = ornate_record;
                memset(&ench_power_timer_receipt, 0,
                       sizeof(ench_power_timer_receipt));
                expect_true(dm2_v1_timer_queue(
                                &ench_power_candidate.timer_queue,
                                &ornate_noise_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 0u,
                                &ench_power_timer_receipt) == 0 &&
                            ench_power_timer_receipt.ornate_noise.blocked_record &&
                            ench_power_candidate.timer_queue.num_timers == 1,
                        "DM2 rejects the active 0x5A ORNATE_NOISE arm with invalid decoration");
            }
            dm2_v1_game_load_runtime_session_candidate_free(&ench_power_candidate);
            memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
            if (profile_new_game_owner &&
                dm2_v1_game_load_runtime_session_candidate_init(
                    &ench_power_candidate, profile_new_game_owner)) {
                DM2_V1_TimerEntry active_noise_timer;
                int16_t active_record = (int16_t)(3 << 10);
                uint8_t *active_bytes = dm2_v1_record_pool_address_mut(
                    &ench_power_candidate.record_pools, active_record);
                int active_tile = dm2_v1_dungeon_get_tile_raw(
                    &ench_power_candidate.dungeon,
                    ench_power_candidate.current_map, 0, 0);
                int active_wall = active_tile >= 0 && ((active_tile >> 5) & 7) == 0;
                int active_category = active_wall ? 0x09 : 0x0a;
                const uint8_t *active_gfx = active_wall
                    ? ench_power_candidate.local_level_graphics.wall_gfx
                    : ench_power_candidate.local_level_graphics.floor_gfx;
                uint8_t active_gfx_count = active_wall
                    ? ench_power_candidate.local_level_graphics.wall_count
                    : ench_power_candidate.local_level_graphics.floor_count;
                int active_index = -1;
                uint16_t active_anim_len = 0;
                for (int i = 0; i < active_gfx_count && active_index < 0; ++i) {
                    DM2_V1_GetOrnateAnimLenReceipt anim;
                    if (dm2_v1_get_ornate_anim_len_receipt(
                            ench_power_candidate.asset_loader, active_category,
                            active_gfx[i], 0, &anim) && anim.accepted && anim.length > 0) {
                        active_index = i + 1;
                        active_anim_len = anim.length;
                    }
                }
                if (active_bytes && active_index > 0) {
                    active_bytes[2] = 0;
                    active_bytes[3] = 0;
                    active_bytes[4] = 1u;
                    active_bytes[5] = (uint8_t)(active_index << 4);
                    dm2_v1_timer_queue_init(&ench_power_candidate.timer_queue,
                        ench_power_candidate.timer_entries,
                        ench_power_candidate.timer_indices,
                        ench_power_candidate.timer_capacity);
                    dm2_v1_timer_entry_init(&active_noise_timer);
                    dm2_v1_timer_set_mticks(&active_noise_timer,
                        (int16_t)ench_power_candidate.current_map, 0);
                    active_noise_timer.ttype = 0x5au;
                    active_noise_timer.xA = 0;
                    active_noise_timer.yA = 0;
                    active_noise_timer.wvalueB = active_record;
                    memset(&ench_power_timer_receipt, 0,
                           sizeof(ench_power_timer_receipt));
                    expect_true(dm2_v1_timer_queue(
                                    &ench_power_candidate.timer_queue,
                                    &active_noise_timer) >= 0 &&
                                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                    &ench_power_candidate, 0u,
                                    &ench_power_timer_receipt) == 1 &&
                                ench_power_timer_receipt.ornate_noise.valid &&
                                ench_power_timer_receipt.ornate_noise.requeued &&
                                ench_power_timer_receipt.ornate_noise.animation_length ==
                                    active_anim_len &&
                                ench_power_candidate.timer_queue.num_timers == 1,
                            "DM2 consumes and requeues the active 0x5A ORNATE_NOISE arm");
                }
            }
            dm2_v1_game_load_runtime_session_candidate_free(&ench_power_candidate);
            memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
        }
        /* 0x55 source payload: xA/yA are only the DB3 record handle and
         * wvalueB is the animation mode.  A positive fixture must therefore
         * work without treating the handle bytes as a tile coordinate. */
        if (profile_new_game_owner &&
            dm2_v1_game_load_runtime_session_candidate_init(
                &ench_power_candidate, profile_new_game_owner)) {
            DM2_V1_TimerEntry ornate_animator_timer;
            int16_t ornate_record = (int16_t)(3 << 10);
            uint8_t *ornate_bytes = dm2_v1_record_pool_address_mut(
                &ench_power_candidate.record_pools, ornate_record);
            int ornate_index = -1;
            uint16_t ornate_anim_len = 0;
            if (ornate_bytes && ench_power_candidate.record_pools.pools[3].record_size >= 6) {
                for (int i = 0; i < ench_power_candidate.local_level_graphics.wall_count; ++i) {
                    DM2_V1_GetOrnateAnimLenReceipt anim;
                    if (dm2_v1_get_ornate_anim_len_receipt(
                            ench_power_candidate.asset_loader, 0x09,
                            ench_power_candidate.local_level_graphics.wall_gfx[i],
                            0, &anim) && anim.accepted && anim.length > 0) {
                        ornate_index = i + 1;
                        ornate_anim_len = anim.length;
                        break;
                    }
                }
            }
            if (ornate_bytes && ornate_index > 0) {
                ornate_bytes[2] = 0;
                ornate_bytes[3] = 0;
                ornate_bytes[4] = 0;
                ornate_bytes[5] = (uint8_t)(ornate_index << 4);
                dm2_v1_timer_queue_init(&ench_power_candidate.timer_queue,
                    ench_power_candidate.timer_entries,
                    ench_power_candidate.timer_indices,
                    ench_power_candidate.timer_capacity);
                dm2_v1_timer_entry_init(&ornate_animator_timer);
                dm2_v1_timer_set_mticks(&ornate_animator_timer,
                    (int16_t)ench_power_candidate.current_map, 0);
                ornate_animator_timer.ttype = 0x55u;
                ornate_animator_timer.xA = (int8_t)(ornate_record & 0xff);
                ornate_animator_timer.yA = (int8_t)((ornate_record >> 8) & 0xff);
                ornate_animator_timer.wvalueB = 1;
                memset(&ench_power_timer_receipt, 0,
                       sizeof(ench_power_timer_receipt));
                expect_true(dm2_v1_timer_queue(
                                &ench_power_candidate.timer_queue,
                                &ornate_animator_timer) >= 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &ench_power_candidate, 0u,
                                &ench_power_timer_receipt) == 1 &&
                            ench_power_timer_receipt.ornate_animator.valid &&
                            ench_power_timer_receipt.ornate_animator.consumed &&
                            ench_power_timer_receipt.ornate_animator.frame_advanced &&
                            ench_power_timer_receipt.ornate_animator.frame_before == 0 &&
                            ench_power_timer_receipt.ornate_animator.frame_after == 1 &&
                            ench_power_timer_receipt.ornate_animator.animation_length ==
                                ornate_anim_len &&
                            ench_power_timer_receipt.ornate_animator.requeued &&
                            ench_power_candidate.timer_queue.num_timers == 1,
                        "DM2 consumes and requeues a positive source 0x55 ORNATE_ANIMATOR timer");
            }
            dm2_v1_game_load_runtime_session_candidate_free(&ench_power_candidate);
            memset(&ench_power_candidate, 0, sizeof(ench_power_candidate));
        }
        {
            DM2_V1_GameLoadMoverecDispatchReceipt dispatch_receipt;
            memset(&dispatch_receipt, 0, sizeof(dispatch_receipt));
            expect_true(dm2_v1_runtime_game_load_candidate_dispatch_moverec(
                            (int16_t)runtime_candidate_spatial_handle,
                            runtime_candidate_spatial_x,
                            runtime_candidate_spatial_y,
                            0, 0, &dispatch_receipt) == 1 &&
                            dispatch_receipt.valid &&
                            dispatch_receipt.dispatched &&
                            dispatch_receipt.transaction_hash != 0u &&
                            !profile->source_game_load_session_ready,
                        "DM2 runtime candidate admits the private moverec_3CE7D post-move boundary without publishing readiness");
        }
    }
    memset(&runtime_session_candidate, 0, sizeof(runtime_session_candidate));
    runtime_candidate_source_hash_before = profile_new_game_owner &&
        profile_new_game_owner->dungeon.raw_data ? dm2_test_fnv1a(
            profile_new_game_owner->dungeon.raw_data,
            (size_t)profile_new_game_owner->dungeon.raw_size) : 0u;
    if (profile_new_game_owner &&
        profile_new_game_owner->record_pools.pools[4].bytes != NULL &&
        profile_new_game_owner->record_pools.pools[4].record_count > 0 &&
        profile_new_game_owner->record_pools.pools[4].record_size > 4) {
        DM2_V1_RecordPool *db4 =
            &((DM2_V1_GameLoadWorldOwner *)profile_new_game_owner)->record_pools.pools[4];

        /* Record pools are mutable RAM detached from DUNGEON.DAT.  Make one
         * harmless, reversible DB4-byte change so this test proves that a
         * runtime candidate clones the current owner rather than rebuilding
         * pristine pools from the immutable source member. */
        runtime_candidate_db4_byte_before = db4->bytes[4];
        runtime_candidate_db4_byte_mutated =
            (uint8_t)(runtime_candidate_db4_byte_before ^ 0x80u);
        db4->bytes[4] = runtime_candidate_db4_byte_mutated;
        runtime_candidate_db4_mutated = 1;
    }
    expect_true(profile_new_game_owner && runtime_candidate_source_hash_before != 0u &&
                    profile_new_game_owner->caii_dynamic.valid &&
                    profile_new_game_owner->caii_dynamic.dynamic_candidate_count > 0u &&
                    dm2_v1_game_load_runtime_session_candidate_init(
                        &runtime_session_candidate, profile_new_game_owner) &&
                    runtime_session_candidate.valid &&
                    runtime_session_candidate.dungeon.raw_data != NULL &&
                    runtime_session_candidate.record_pools.pools[4].bytes != NULL &&
                    runtime_session_candidate.timer_entries != NULL &&
                    runtime_session_candidate.sound_owner.queue_entries != NULL &&
                    runtime_session_candidate.map_context.valid &&
                    runtime_session_candidate.map_context.current_map ==
                        profile_new_game_owner->current_map &&
                    runtime_session_candidate.map_context.width ==
                        runtime_session_candidate.dungeon.level_widths[
                            runtime_session_candidate.current_map] &&
                    runtime_session_candidate.map_context.height ==
                        runtime_session_candidate.dungeon.level_heights[
                            runtime_session_candidate.current_map] &&
                    runtime_session_candidate.map_context.first_thing_base_offset ==
                        runtime_session_candidate.dungeon.square_first_thing_base &&
                    runtime_session_candidate.event_queue.entries == 0 &&
                    runtime_session_candidate.event_queue.idx == 0 &&
                    runtime_session_candidate.event_queue.out_idx == 0 &&
                    !runtime_session_candidate.event_queue.fetch_busy &&
                    !runtime_session_candidate.event_queue.singleevent_available &&
                    runtime_session_candidate.event_queue.event_heroidx ==
                        profile_new_game_owner->source_event_hero_index &&
                    runtime_session_candidate.record_pools.pools[4].bytes[4] ==
                        runtime_candidate_db4_byte_mutated &&
                    runtime_session_candidate.record_pools.pools[4].bytes !=
                        profile_new_game_owner->record_pools.pools[4].bytes &&
                    runtime_session_candidate.timer_entries !=
                        profile_new_game_owner->timer_entries &&
                    runtime_session_candidate.caii_slots.slots !=
                        profile_new_game_owner->caii_slots.slots &&
                    runtime_session_candidate.caii_source.valid &&
                    runtime_session_candidate.caii_source.db4_indices !=
                        profile_new_game_owner->caii_source.db4_indices &&
                    runtime_session_candidate.caii_source.db4_creature_types !=
                        profile_new_game_owner->caii_source.db4_creature_types &&
                    runtime_session_candidate.asset_loader ==
                        profile_new_game_owner->asset_loader &&
                    dm2_test_fnv1a(profile_new_game_owner->dungeon.raw_data,
                        (size_t)profile_new_game_owner->dungeon.raw_size) ==
                        runtime_candidate_source_hash_before &&
                    !profile->source_game_load_session_ready &&
                    view.world.party.championCount == 0,
                "DM2 clones the fully materialized private GAME_LOAD state after dynamic CAII admission");
    /* Restore the deliberately altered provenance byte before exercising a
     * real c_querydb path.  The preceding assertion has already proved the
     * clone copied that mutable byte; this query must instead see the source
     * creature type that selects its genuine AIDefinition/GDAT row. */
    if (runtime_candidate_db4_mutated && profile_new_game_owner &&
        runtime_session_candidate.valid) {
        ((DM2_V1_GameLoadWorldOwner *)profile_new_game_owner)->record_pools
            .pools[4].bytes[4] = runtime_candidate_db4_byte_before;
        runtime_session_candidate.record_pools.pools[4].bytes[4] =
            runtime_candidate_db4_byte_before;
    }
    if (runtime_session_candidate.valid && profile_new_game_owner) {
        for (int index = 0;
             index < profile_new_game_owner->caii_map_receipt.candidate_count;
             ++index) {
            const DM2_V1_GameLoadCaiiMapCandidate *probe =
                &profile_new_game_owner->caii_map_candidates[index];
            const uint8_t *source_record;

            if (probe->static_ai || probe->map < 0 || probe->x < 0 ||
                probe->y < 0) continue;
            source_record = dm2_v1_record_pool_address(
                &profile_new_game_owner->record_pools, probe->record_handle);
            if (!source_record || source_record[5] == 0xffu ||
                source_record[5] >= profile_new_game_owner->caii_slots.capacity)
                continue;
            runtime_candidate_spatial_candidate_index = index;
            runtime_candidate_spatial_x = probe->x;
            runtime_candidate_spatial_y = probe->y;
            runtime_candidate_source_slot_index = source_record[5];
            memcpy(runtime_candidate_source_creature_before, source_record,
                   sizeof(runtime_candidate_source_creature_before));
            memcpy(runtime_candidate_source_slot_before,
                   profile_new_game_owner->caii_slots.slots +
                       (size_t)runtime_candidate_source_slot_index *
                           DM2_V1_CAII_SLOT_SIZE,
                   sizeof(runtime_candidate_source_slot_before));
            break;
        }
        memset(&runtime_candidate_spatial_query, 0,
               sizeof(runtime_candidate_spatial_query));
        expect_true(runtime_candidate_spatial_candidate_index >= 0 &&
                        dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                            &runtime_session_candidate,
                            profile_new_game_owner->caii_map_candidates[
                                runtime_candidate_spatial_candidate_index].map) &&
                        dm2_v1_game_load_runtime_session_candidate_query_nearest_creature(
                            &runtime_session_candidate,
                            &runtime_candidate_spatial_x,
                            &runtime_candidate_spatial_y, 0xffu,
                            &runtime_candidate_spatial_handle,
                            &runtime_candidate_spatial_query) &&
                        runtime_candidate_spatial_query.valid &&
                        runtime_candidate_spatial_query.source.valid &&
                        runtime_candidate_spatial_query.source.steps > 0u &&
                        memcmp(runtime_candidate_source_creature_before,
                               dm2_v1_record_pool_address(
                                   &profile_new_game_owner->record_pools,
                                   profile_new_game_owner->caii_map_candidates[
                                       runtime_candidate_spatial_candidate_index].record_handle),
                               sizeof(runtime_candidate_source_creature_before)) == 0 &&
                        memcmp(runtime_candidate_source_slot_before,
                               profile_new_game_owner->caii_slots.slots +
                                   (size_t)runtime_candidate_source_slot_index *
                                       DM2_V1_CAII_SLOT_SIZE,
                               sizeof(runtime_candidate_source_slot_before)) == 0 &&
                        !profile->source_game_load_session_ready &&
                        view.world.party.championCount == 0,
                    "DM2 runs c_querydb over the cloned CAII/GDAT owner without mutating source state");
        runtime_candidate_db4_hash_before = dm2_test_fnv1a(
            runtime_session_candidate.record_pools.pools[4].bytes,
            (size_t)(runtime_session_candidate.record_pools.pools[4].record_count *
                     runtime_session_candidate.record_pools.pools[4].record_size));
        memset(&runtime_candidate_moverec_square, 0,
               sizeof(runtime_candidate_moverec_square));
        expect_true(runtime_candidate_spatial_candidate_index >= 0 &&
                        dm2_v1_game_load_runtime_session_candidate_census_moverec_square(
                            &runtime_session_candidate,
                            profile_new_game_owner->caii_map_candidates[
                                runtime_candidate_spatial_candidate_index].x,
                            profile_new_game_owner->caii_map_candidates[
                                runtime_candidate_spatial_candidate_index].y,
                            &runtime_candidate_moverec_square) &&
                        runtime_candidate_moverec_square.valid &&
                        runtime_candidate_moverec_square.map ==
                            runtime_session_candidate.current_map &&
                        runtime_candidate_moverec_square.first_record ==
                            profile_new_game_owner->caii_map_candidates[
                                runtime_candidate_spatial_candidate_index].record_handle &&
                        runtime_candidate_moverec_square.record_count > 0u &&
                        runtime_candidate_moverec_square.record_type_count[4] > 0u &&
                        runtime_candidate_moverec_square.chain_hash != 0u &&
                        runtime_candidate_db4_hash_before == dm2_test_fnv1a(
                            runtime_session_candidate.record_pools.pools[4].bytes,
                            (size_t)(runtime_session_candidate.record_pools.pools[4].record_count *
                                     runtime_session_candidate.record_pools.pools[4].record_size)) &&
                        !profile->source_game_load_session_ready &&
                        view.world.party.championCount == 0,
                    "DM2 c_moverec census reads the cloned dynamic DB4 chain without mutation");
        {
            const DM2_V1_GameLoadCaiiMapCandidate *probe =
                &profile_new_game_owner->caii_map_candidates[
                    runtime_candidate_spatial_candidate_index];
            DM2_V1_GameLoadMoverecCaiiReceipt caii_receipt;
            DM2_V1_GameLoadCandidateCaiiTimerDetachReceipt detach_receipt;
            DM2_V1_TimerEntry timer_before;
            DM2_V1_TimerEntry *timer_snapshot = NULL;
            int16_t *index_snapshot = NULL;
            uint8_t slot_snapshot[DM2_V1_CAII_SLOT_SIZE];
            DM2_V1_TimerQueue queue_snapshot;
            uint8_t *candidate_slot;
            /* DB4 byte5 selects CAII, whose word2 selects c_tim. Weather
             * occupies a timer slot before creature slots are allocated. */
            int caii_index = dm2_v1_record_pool_address(
                &runtime_session_candidate.record_pools,probe->record_handle)[5];
            const uint8_t *source_slot = runtime_session_candidate.caii_slots.slots +
                (size_t)caii_index * DM2_V1_CAII_SLOT_SIZE;
            int16_t timer_slot = (int16_t)((uint16_t)source_slot[2] |
                ((uint16_t)source_slot[3] << 8));
            memset(&caii_receipt, 0, sizeof(caii_receipt));
            timer_before = runtime_session_candidate.timer_entries[timer_slot];
            expect_true(dm2_v1_game_load_runtime_session_candidate_activate_moverec_caii(
                            &runtime_session_candidate, probe->record_handle,
                            probe->x, probe->y, &caii_receipt) == 1 &&
                            caii_receipt.valid && caii_receipt.timer_updated &&
                            caii_receipt.caii_slot >= 0 &&
                            caii_receipt.timer_slot == timer_slot &&
                            runtime_session_candidate.timer_entries[timer_slot].xA ==
                                (int8_t)probe->x &&
                            runtime_session_candidate.timer_entries[timer_slot].yA ==
                                (int8_t)probe->y &&
                            dm2_v1_timer_get_ticks(&timer_before) != 0 &&
                            !profile->source_game_load_session_ready &&
                            view.world.party.championCount == 0,
                        "DM2 binds moverec CAII's existing c_tim slot update without allocating or publishing a session");
            candidate_slot = caii_receipt.caii_slot >= 0 &&
                    caii_receipt.caii_slot < runtime_session_candidate.caii_slots.capacity
                ? runtime_session_candidate.caii_slots.slots +
                    (size_t)caii_receipt.caii_slot * DM2_V1_CAII_SLOT_SIZE
                : NULL;
            timer_snapshot = malloc((size_t)runtime_session_candidate.timer_capacity *
                                    sizeof(*timer_snapshot));
            index_snapshot = malloc((size_t)runtime_session_candidate.timer_capacity *
                                    sizeof(*index_snapshot));
            if (candidate_slot && timer_snapshot && index_snapshot &&
                caii_receipt.valid) {
                memcpy(slot_snapshot, candidate_slot, sizeof(slot_snapshot));
                memcpy(timer_snapshot, runtime_session_candidate.timer_entries,
                       (size_t)runtime_session_candidate.timer_capacity *
                       sizeof(*timer_snapshot));
                memcpy(index_snapshot, runtime_session_candidate.timer_indices,
                       (size_t)runtime_session_candidate.timer_capacity *
                       sizeof(*index_snapshot));
                queue_snapshot = runtime_session_candidate.timer_queue;
                memset(&detach_receipt, 0, sizeof(detach_receipt));
                expect_true(dm2_v1_game_load_runtime_session_candidate_detach_caii_timer(
                                &runtime_session_candidate, probe->record_handle,
                                &detach_receipt) == 1 && detach_receipt.valid &&
                                detach_receipt.detached &&
                                detach_receipt.timer_slot == caii_receipt.timer_slot &&
                                runtime_session_candidate.timer_entries[
                                    detach_receipt.timer_slot].ttype == 0u &&
                                ((uint16_t)candidate_slot[2] |
                                 ((uint16_t)candidate_slot[3] << 8)) == 0xffffu &&
                                runtime_session_candidate.timer_queue.num_timers ==
                                    queue_snapshot.num_timers - 1,
                            "DM2 binds candidate CAII timer detach to the candidate heap index and leaves record ownership intact");
                memcpy(candidate_slot, slot_snapshot, sizeof(slot_snapshot));
                memcpy(runtime_session_candidate.timer_entries, timer_snapshot,
                       (size_t)runtime_session_candidate.timer_capacity *
                       sizeof(*timer_snapshot));
                memcpy(runtime_session_candidate.timer_indices, index_snapshot,
                       (size_t)runtime_session_candidate.timer_capacity *
                       sizeof(*index_snapshot));
                runtime_session_candidate.timer_queue = queue_snapshot;
            } else {
                expect_true(0, "DM2 allocates candidate CAII timer-detach regression buffers");
            }
            free(index_snapshot);
            free(timer_snapshot);
        }
        {
            const DM2_V1_GameLoadCaiiMapCandidate *static_probe = NULL;
            DM2_V1_GameLoadMoverecCaiiReceipt alloc_receipt;
            for (int index = 0;
                 index < profile_new_game_owner->caii_map_receipt.candidate_count;
                 ++index) {
                const DM2_V1_GameLoadCaiiMapCandidate *probe =
                    &profile_new_game_owner->caii_map_candidates[index];
                const uint8_t *source_record = dm2_v1_record_pool_address(
                    &runtime_session_candidate.record_pools, probe->record_handle);
                if (probe->static_ai && source_record && source_record[5] == 0xffu) {
                    static_probe = probe;
                    break;
                }
            }
            memset(&alloc_receipt, 0, sizeof(alloc_receipt));
            expect_true(static_probe != NULL &&
                            dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                                &runtime_session_candidate, static_probe->map) &&
                            dm2_v1_game_load_runtime_session_candidate_activate_moverec_caii(
                                &runtime_session_candidate, static_probe->record_handle,
                                static_probe->x, static_probe->y, &alloc_receipt) == 0 &&
                            alloc_receipt.ai_flags_known &&
                            !alloc_receipt.ai_bit0_clear &&
                            !alloc_receipt.allocation_performed &&
                            !profile->source_game_load_session_ready &&
                            view.world.party.championCount == 0,
                        "DM2 keeps moverec CAII allocation fail-closed for a real static no-slot DB4 record");
        }
        {
            DM2_V1_GameLoadRuntimeSessionCandidate moverec_candidate;
            DM2_V1_TimerEntry moverec_timer;
            DM2_V1_GameLoadCandidateTimerProcessReceipt moverec_process;
            const DM2_V1_GameLoadCaiiMapCandidate *moverec_probe = NULL;
            int destination_map = -1;
            int destination_x = -1;
            int destination_y = -1;
            int16_t destination_link = DM2_V1_RECORD_HANDLE_NULL;
            uint32_t moverec_due;
            int moverec_queue_result = -1;
            int moverec_result = 0;
            int moverec_destination_contains = 0;
            memset(&moverec_candidate, 0, sizeof(moverec_candidate));
            memset(&moverec_process, 0, sizeof(moverec_process));
            if (profile_new_game_owner &&
                dm2_test_find_private_db2_floor(
                    profile_new_game_owner, 1, &destination_map,
                    &destination_x, &destination_y, &destination_link)) {
                for (int probe_index = 0;
                     probe_index < profile_new_game_owner->caii_map_receipt.candidate_count;
                     ++probe_index) {
                    const DM2_V1_GameLoadCaiiMapCandidate *probe =
                        &profile_new_game_owner->caii_map_candidates[probe_index];
                    const uint8_t *probe_record = dm2_v1_record_pool_address(
                        &profile_new_game_owner->record_pools, probe->record_handle);
                    if (!probe->static_ai && probe->map == destination_map &&
                        probe->x != destination_x && probe_record &&
                        probe_record[5] != 0xffu) {
                        moverec_probe = probe;
                        break;
                    }
                }
            }
            if (moverec_probe &&
                dm2_v1_game_load_runtime_session_candidate_init(
                    &moverec_candidate, profile_new_game_owner)) {
                /* Isolate the due synthetic moverec while preserving the
                 * probe's already-owned CAII think timer. */
                for (uint16_t timer_index = 0;
                     timer_index < moverec_candidate.timer_capacity;
                     ++timer_index) {
                    if (moverec_candidate.timer_entries[timer_index].ttype != 0u)
                        dm2_v1_timer_set_mticks(
                            &moverec_candidate.timer_entries[timer_index],
                            (int16_t)destination_map, 0x00ffff00u);
                }
                moverec_candidate.timer_queue.gametick = 0;
                dm2_v1_timer_entry_init(&moverec_timer);
                dm2_v1_timer_set_mticks(&moverec_timer,
                    (int16_t)destination_map, 0u);
                moverec_timer.ttype = 0x3cu;
                moverec_timer.xA = (int8_t)destination_x;
                moverec_timer.yA = (int8_t)destination_y;
                moverec_timer.wvalueB = moverec_probe->record_handle;
                moverec_due = (uint32_t)dm2_v1_timer_get_ticks(&moverec_timer);
                moverec_queue_result = dm2_v1_timer_queue(
                    &moverec_candidate.timer_queue, &moverec_timer);
                moverec_result =
                    dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                        &moverec_candidate, moverec_due, &moverec_process);
            }
            if (moverec_probe && moverec_candidate.lifecycle_tag != 0u) {
                int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
                    &moverec_candidate.dungeon, destination_map,
                    destination_x, destination_y);
                for (int step = 0; step < 10000 &&
                     link != DM2_V1_RECORD_HANDLE_END &&
                     link != DM2_V1_RECORD_HANDLE_NULL; ++step) {
                    int16_t next = DM2_V1_RECORD_HANDLE_NULL;
                    if (link == moverec_probe->record_handle) {
                        moverec_destination_contains = 1;
                        break;
                    }
                    if (!dm2_v1_record_pool_next_link(
                            &moverec_candidate.record_pools, link, &next)) break;
                    link = next;
                }
            }
            expect_true(moverec_probe != NULL && moverec_queue_result >= 0 &&
                            moverec_result == 1 && moverec_process.valid &&
                            moverec_process.consumed &&
                            moverec_process.timer_type == 0x3cu &&
                            moverec_process.moverec.valid &&
                            moverec_process.moverec.moved &&
                            moverec_process.moverec.record ==
                                moverec_probe->record_handle &&
                            moverec_process.moverec.x == destination_x &&
                            moverec_process.moverec.y == destination_y &&
                            moverec_destination_contains &&
                            !profile->source_game_load_session_ready &&
                            view.world.party.championCount == 0,
                        "DM2 privately moves an owned DB4 through source 0x3C");
            if (moverec_candidate.lifecycle_tag != 0u)
                dm2_v1_game_load_runtime_session_candidate_free(&moverec_candidate);
        }
        {
            /* Cross-map companion: use a real CAII-owned DB4 from one map
             * and a plain floor on another map.  The owner must move both
             * authenticated mirrors or leave the candidate untouched. */
            DM2_V1_GameLoadRuntimeSessionCandidate cross_candidate;
            DM2_V1_TimerEntry cross_timer;
            DM2_V1_GameLoadCandidateTimerProcessReceipt cross_process;
            const DM2_V1_GameLoadCaiiMapCandidate *cross_probe = NULL;
            int cross_destination_map = -1;
            int cross_destination_x = -1;
            int cross_destination_y = -1;
            int cross_available = 0;
            memset(&cross_candidate, 0, sizeof(cross_candidate));
            memset(&cross_process, 0, sizeof(cross_process));
            for (int probe_index = 0;
                 profile_new_game_owner &&
                 probe_index < profile_new_game_owner->caii_map_receipt.candidate_count;
                 ++probe_index) {
                const DM2_V1_GameLoadCaiiMapCandidate *probe =
                    &profile_new_game_owner->caii_map_candidates[probe_index];
                const uint8_t *probe_record = dm2_v1_record_pool_address(
                    &profile_new_game_owner->record_pools, probe->record_handle);
                if (!probe->static_ai && probe_record && probe_record[5] != 0xffu) {
                    int source_clean = 1;
                    int16_t source_link = (int16_t)dm2_v1_dungeon_get_first_thing(
                        &profile_new_game_owner->dungeon, probe->map,
                        probe->x, probe->y);
                    for (int source_step = 0;
                         source_link != DM2_V1_RECORD_HANDLE_END &&
                         source_link != DM2_V1_RECORD_HANDLE_NULL &&
                         source_step < 10000; ++source_step) {
                        int16_t source_next = DM2_V1_RECORD_HANDLE_NULL;
                        if (dm2_v1_record_handle_pool(source_link) == 3)
                            source_clean = 0;
                        if (!dm2_v1_record_pool_next_link(
                                &profile_new_game_owner->record_pools,
                                source_link, &source_next)) {
                            source_clean = 0;
                            break;
                        }
                        source_link = source_next;
                    }
                    if (!source_clean) continue;
                    for (int scan_map = 0;
                         scan_map < profile_new_game_owner->dungeon.level_count &&
                         !cross_probe; ++scan_map) {
                        if (scan_map == probe->map) continue;
                        for (int scan_x = 0;
                             scan_x < profile_new_game_owner->dungeon.level_widths[scan_map] &&
                             !cross_probe; ++scan_x) {
                            for (int scan_y = 0;
                                 scan_y < profile_new_game_owner->dungeon.level_heights[scan_map];
                                 ++scan_y) {
                                int tile_class = dm2_v1_dungeon_get_square_type(
                                    &profile_new_game_owner->dungeon,
                                    scan_map, scan_x, scan_y);
                                int square = tile_class < 0 ? -1 :
                                    dm2_v1_viewport_g1_tile_class_to_square_type(
                                        (uint8_t)tile_class);
                                if (square == DM2_SQUARE_FLOOR ||
                                    square == DM2_SQUARE_FLOOR_ORNATE) {
                                    int clean_destination = 1;
                                    int16_t destination_link =
                                        (int16_t)dm2_v1_dungeon_get_first_thing(
                                            &profile_new_game_owner->dungeon,
                                            scan_map, scan_x, scan_y);
                                    if (destination_link != DM2_V1_RECORD_HANDLE_END)
                                        continue;
                                    for (int destination_step = 0;
                                         destination_link != DM2_V1_RECORD_HANDLE_END &&
                                         destination_link != DM2_V1_RECORD_HANDLE_NULL &&
                                         destination_step < 10000; ++destination_step) {
                                        int16_t destination_next = DM2_V1_RECORD_HANDLE_NULL;
                                        if (dm2_v1_record_handle_pool(destination_link) == 3)
                                            clean_destination = 0;
                                        if (!dm2_v1_record_pool_next_link(
                                                &profile_new_game_owner->record_pools,
                                                destination_link, &destination_next)) {
                                            clean_destination = 0;
                                            break;
                                        }
                                        destination_link = destination_next;
                                    }
                                    if (!clean_destination ||
                                        dm2_v1_get_creature_at(
                                            &profile_new_game_owner->record_pools,
                                            &profile_new_game_owner->dungeon,
                                            scan_map, scan_x, scan_y) !=
                                            DM2_V1_RECORD_HANDLE_NULL)
                                        continue;
                                    cross_probe = probe;
                                    cross_destination_map = scan_map;
                                    cross_destination_x = scan_x;
                                    cross_destination_y = scan_y;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (cross_probe &&
                dm2_v1_game_load_runtime_session_candidate_init(
                    &cross_candidate, profile_new_game_owner)) {
                cross_available = 1;
                for (uint16_t timer_index = 0;
                     timer_index < cross_candidate.timer_capacity; ++timer_index) {
                    if (cross_candidate.timer_entries[timer_index].ttype != 0u)
                        dm2_v1_timer_set_mticks(
                            &cross_candidate.timer_entries[timer_index],
                            (int16_t)cross_destination_map, 0x00ffff00u);
                }
                cross_candidate.timer_queue.gametick = 0;
                dm2_v1_timer_entry_init(&cross_timer);
                dm2_v1_timer_set_mticks(&cross_timer,
                    (int16_t)cross_destination_map, 0u);
                cross_timer.ttype = 0x3cu;
                cross_timer.xA = (int8_t)cross_destination_x;
                cross_timer.yA = (int8_t)cross_destination_y;
                cross_timer.wvalueB = cross_probe->record_handle;
                if (dm2_v1_timer_queue(&cross_candidate.timer_queue,
                                       &cross_timer) >= 0) {
                    uint32_t due = (uint32_t)dm2_v1_timer_get_ticks(&cross_timer);
                    (void)dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                        &cross_candidate, due, &cross_process);
                }
            }
            expect_true(!cross_available ||
                            (cross_process.valid && cross_process.consumed &&
                             cross_process.moverec.valid &&
                             cross_process.moverec.moved &&
                             cross_process.moverec.source_map == cross_probe->map &&
                             cross_process.moverec.map == cross_destination_map &&
                             cross_process.moverec.source_x >= 0 &&
                             cross_process.moverec.x == cross_destination_x &&
                             cross_process.moverec.y == cross_destination_y),
                        "DM2 cross-map PROCESS_TIMER_3D keeps pool/raw mirrors and CAII transaction-bound");
            if (cross_candidate.lifecycle_tag != 0u)
                dm2_v1_game_load_runtime_session_candidate_free(&cross_candidate);
        }
        {
            DM2_V1_GameLoadRuntimeSessionCandidate party_moverec_candidate;
            DM2_V1_TimerEntry party_moverec_timer;
            DM2_V1_GameLoadCandidateTimerProcessReceipt party_moverec_process;
            int party_fixture_x = -1;
            int party_fixture_y = -1;
            int party_fixture_map = -1;
            int party_queue_result = -1;
            int party_result = 0;
            memset(&party_moverec_candidate, 0,
                   sizeof(party_moverec_candidate));
            memset(&party_moverec_process, 0,
                   sizeof(party_moverec_process));
            if (dm2_v1_game_load_runtime_session_candidate_init(
                    &party_moverec_candidate, profile_new_game_owner)) {
                party_fixture_map = party_moverec_candidate.source_party_map;
                for (int fx = 0;
                     fx < party_moverec_candidate.dungeon.level_widths[
                         party_fixture_map] && party_fixture_x < 0; ++fx) {
                    for (int fy = 0;
                         fy < party_moverec_candidate.dungeon.level_heights[
                             party_fixture_map]; ++fy) {
                        int raw = dm2_v1_dungeon_get_tile_raw(
                            &party_moverec_candidate.dungeon,
                            party_fixture_map, fx, fy);
                        int tile_class = dm2_v1_dungeon_get_square_type(
                            &party_moverec_candidate.dungeon,
                            party_fixture_map, fx, fy);
                        int square_type = tile_class < 0 ? -1 :
                            dm2_v1_viewport_g1_tile_class_to_square_type(
                                (uint8_t)tile_class);
                        if (raw >= 0 && square_type == DM2_SQUARE_FLOOR &&
                            dm2_v1_dungeon_get_first_thing(
                                &party_moverec_candidate.dungeon,
                                party_fixture_map, fx, fy) ==
                                DM2_V1_RECORD_HANDLE_END &&
                            dm2_v1_get_creature_at(
                                &party_moverec_candidate.record_pools,
                                &party_moverec_candidate.dungeon,
                                party_fixture_map, fx, fy) ==
                                DM2_V1_RECORD_HANDLE_NULL) {
                            party_fixture_x = fx;
                            party_fixture_y = fy;
                            break;
                        }
                    }
                }
                if (party_fixture_x < 0 &&
                    party_moverec_candidate.source_party_map >= 0) {
                    int fx = party_moverec_candidate.source_party_x;
                    int fy = party_moverec_candidate.source_party_y;
                    int raw = dm2_v1_dungeon_get_tile_raw(
                        &party_moverec_candidate.dungeon,
                        party_fixture_map, fx, fy);
                    int tile_class = dm2_v1_dungeon_get_square_type(
                        &party_moverec_candidate.dungeon,
                        party_fixture_map, fx, fy);
                    int square_type = tile_class < 0 ? -1 :
                        dm2_v1_viewport_g1_tile_class_to_square_type(
                            (uint8_t)tile_class);
                    if (raw >= 0 && square_type == DM2_SQUARE_FLOOR &&
                        dm2_v1_get_creature_at(
                            &party_moverec_candidate.record_pools,
                            &party_moverec_candidate.dungeon,
                            party_fixture_map, fx, fy) ==
                            DM2_V1_RECORD_HANDLE_NULL) {
                        party_fixture_x = fx;
                        party_fixture_y = fy;
                    }
                }
                if (party_fixture_x >= 0) {
                    party_moverec_candidate.source_party_x =
                        (uint8_t)party_fixture_x;
                    party_moverec_candidate.source_party_y =
                        (uint8_t)party_fixture_y;
                    party_moverec_candidate.current_map = party_fixture_map;
                    for (uint16_t timer_index = 0;
                         timer_index < party_moverec_candidate.timer_capacity;
                         ++timer_index) {
                        if (party_moverec_candidate.timer_entries[
                                timer_index].ttype != 0u)
                            dm2_v1_timer_set_mticks(
                                &party_moverec_candidate.timer_entries[
                                    timer_index],
                                (int16_t)party_fixture_map, 0x00ffff00u);
                    }
                    party_moverec_candidate.timer_queue.gametick = 0;
                    dm2_v1_timer_entry_init(&party_moverec_timer);
                    dm2_v1_timer_set_mticks(&party_moverec_timer,
                        (int16_t)party_fixture_map, 0u);
                    party_moverec_timer.ttype = 0x3du;
                    party_moverec_timer.xA = (int8_t)party_fixture_x;
                    party_moverec_timer.yA = (int8_t)party_fixture_y;
                    party_moverec_timer.wvalueB = (int16_t)0xffff;
                    party_queue_result = dm2_v1_timer_queue(
                        &party_moverec_candidate.timer_queue,
                        &party_moverec_timer);
                    party_result =
                        dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                            &party_moverec_candidate, 0u,
                            &party_moverec_process);
                }
            }
            expect_true(party_fixture_x >= 0 && party_queue_result >= 0 &&
                            party_result == 1 && party_moverec_process.valid &&
                            party_moverec_process.consumed &&
                            party_moverec_process.timer_type == 0x3du &&
                            party_moverec_process.moverec.valid &&
                            party_moverec_process.moverec.moved &&
                            party_moverec_process.moverec.record ==
                                (int16_t)0xffff &&
                            party_moverec_process.moverec.source_x ==
                                party_fixture_x &&
                            party_moverec_process.moverec.source_y ==
                                party_fixture_y,
                        "DM2 privately executes PROCESS_TIMER_3D through the same-map party sentinel owner");
            if (party_moverec_candidate.lifecycle_tag != 0u)
                dm2_v1_game_load_runtime_session_candidate_free(
                    &party_moverec_candidate);
        }
        {
            DM2_V1_GameLoadRuntimeSessionCandidate missile_candidate;
            DM2_V1_TimerEntry missile_timer;
            DM2_V1_GameLoadCandidateTimerProcessReceipt missile_process;
            int missile_result = 0;
            memset(&missile_candidate, 0, sizeof(missile_candidate));
            memset(&missile_process, 0, sizeof(missile_process));
            if (profile_new_game_owner &&
                dm2_v1_game_load_runtime_session_candidate_init(
                    &missile_candidate, profile_new_game_owner)) {
                dm2_v1_timer_queue_init(&missile_candidate.timer_queue,
                    missile_candidate.timer_entries,
                    missile_candidate.timer_indices,
                    missile_candidate.timer_capacity);
                dm2_v1_timer_entry_init(&missile_timer);
                dm2_v1_timer_set_mticks(&missile_timer,
                    (int16_t)missile_candidate.current_map, 0u);
                missile_timer.ttype = 0x1eu;
                missile_timer.xA = (int8_t)0xffu;
                missile_timer.yA = (int8_t)0xffu;
                missile_timer.wvalueB = 0;
                missile_result =
                    dm2_v1_timer_queue(&missile_candidate.timer_queue,
                                       &missile_timer) >= 0 &&
                    dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                        &missile_candidate, 0u, &missile_process) == 0;
            }
            expect_true(missile_result && !missile_process.valid &&
                            missile_process.timer_type == 0x1eu &&
                            missile_process.missile.blocked_record &&
                            missile_candidate.timer_queue.num_timers == 1 &&
                            !profile->source_game_load_session_ready,
                        "DM2 keeps an unowned STEP_MISSILE timer queued without mutating the candidate");
            if (missile_candidate.lifecycle_tag != 0u)
                dm2_v1_game_load_runtime_session_candidate_free(
                    &missile_candidate);
        }
        {
            DM2_V1_GameLoadCandidateTimerProcessReceipt timer_receipt;
            uint32_t due_tick = 0u;
            int timers_before = runtime_session_candidate.timer_queue.num_timers;
            if (timers_before > 0 && runtime_session_candidate.timer_entries[
                    runtime_session_candidate.timer_queue.indices[0]].ttype == 0x54u) {
                const DM2_V1_TimerEntry *head = &runtime_session_candidate.timer_entries[
                    runtime_session_candidate.timer_queue.indices[0]];
                expect_true(dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                    &runtime_session_candidate,(uint32_t)dm2_v1_timer_get_ticks(head),
                    &timer_receipt) && timer_receipt.valid &&
                    timer_receipt.timer_type == 0x54u &&
                    runtime_session_candidate.timer_queue.num_timers == timers_before,
                    "DM2 advances and requeues weather before the next due creature event");
            }
            if (timers_before > 0) {
                const int16_t head = runtime_session_candidate.timer_queue.indices[0];
                due_tick = (uint32_t)dm2_v1_timer_get_ticks(
                    &runtime_session_candidate.timer_entries[head]);
            }
            memset(&timer_receipt, 0, sizeof(timer_receipt));
        expect_true(timers_before > 0 &&
                            dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                &runtime_session_candidate, due_tick,
                                &timer_receipt) == 1 &&
                            timer_receipt.valid && timer_receipt.consumed &&
                            (timer_receipt.timer_type == 0x21u ||
                             timer_receipt.timer_type == 0x22u) &&
                            (timer_receipt.think.body_unbound ||
                             timer_receipt.think.no_creature_at_cell) &&
                            runtime_session_candidate.timer_queue.num_timers ==
                                timers_before - 1 &&
                            !profile->source_game_load_session_ready &&
                            view.world.party.championCount == 0,
                        "DM2 consumes one source-ordered THINK_CREATURE timer privately while keeping the CCM body closed");
        }
        {
            DM2_V1_GameLoadRuntimeSessionCandidate sound_candidate;
            DM2_V1_TimerEntry sound_timer;
            DM2_V1_GameLoadCandidateTimerProcessReceipt sound_process;
            DM2_V1_SoundDelayedSlot *delayed;
            uint32_t sound_due;
            memset(&sound_candidate, 0, sizeof(sound_candidate));
            memset(&sound_process, 0, sizeof(sound_process));
            if (dm2_v1_game_load_runtime_session_candidate_init(
                    &sound_candidate, profile_new_game_owner)) {
                dm2_v1_timer_queue_init(&sound_candidate.timer_queue,
                    sound_candidate.timer_entries,
                    sound_candidate.timer_indices,
                    sound_candidate.timer_capacity);
                delayed = &sound_candidate.sound_owner.delayed[0];
                memset(delayed, 0, sizeof(*delayed));
                delayed->l_00 = 1;
                delayed->barr_04[0] = sound_candidate.sound_owner.queue_entries[0].b_02;
                delayed->barr_04[1] = sound_candidate.sound_owner.queue_entries[0].b_03;
                delayed->barr_04[2] = sound_candidate.sound_owner.queue_entries[0].b_04;
                delayed->barr_04[3] = (uint8_t)sound_candidate.current_map;
                delayed->barr_04[4] = (uint8_t)sound_candidate.source_party_x;
                delayed->barr_04[5] = (uint8_t)sound_candidate.source_party_y;
                delayed->w_0a = 1;
                delayed->w_0c = 1;
                dm2_v1_timer_entry_init(&sound_timer);
                dm2_v1_timer_set_mticks(&sound_timer,
                    (int16_t)sound_candidate.current_map,
                    sound_candidate.timer_queue.gametick);
                sound_timer.ttype = 0x15u;
                sound_timer.xA = 0;
                sound_timer.yA = 0;
                sound_due = (uint32_t)dm2_v1_timer_get_ticks(&sound_timer);
                expect_true(dm2_v1_timer_queue(&sound_candidate.timer_queue,
                                    &sound_timer) >= 0 &&
                                dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                                    &sound_candidate, sound_due, &sound_process) == 1 &&
                                sound_process.valid && sound_process.consumed &&
                                sound_process.timer_type == 0x15u &&
                                sound_process.process_sound.valid &&
                                sound_candidate.sound_owner.delayed[0].l_00 == 0 &&
                                sound_candidate.timer_queue.num_timers == 0 &&
                                !profile->source_game_load_session_ready,
                            "DM2 consumes a source PROCESS_SOUND delayed slot privately");
                dm2_v1_game_load_runtime_session_candidate_free(&sound_candidate);
            } else {
                expect_true(0, "DM2 creates a candidate for PROCESS_SOUND regression");
            }
        }
        {
            DM2_V1_GameLoadRuntimeSessionCandidate summon_candidate;
            DM2_V1_TimerEntry summon_timer;
            DM2_V1_GameLoadCandidateTimerProcessReceipt summon_process;
            const DM2_V1_GameLoadCaiiMapCandidate *spawn_probe = NULL;
            int spawn_map = -1;
            int spawn_x = -1;
            int spawn_y = -1;
            int16_t spawn_link = DM2_V1_RECORD_HANDLE_NULL;
            uint32_t summon_due;
            int summon_queue_result;
            int summon_process_result;
            memset(&summon_candidate, 0, sizeof(summon_candidate));
            memset(&summon_process, 0, sizeof(summon_process));
            for (int probe_index = 0;
                 profile_new_game_owner &&
                 probe_index < profile_new_game_owner->caii_map_receipt.candidate_count;
                 ++probe_index) {
                const DM2_V1_GameLoadCaiiMapCandidate *probe =
                    &profile_new_game_owner->caii_map_candidates[probe_index];
                if (!probe->static_ai) {
                    spawn_probe = probe;
                    break;
                }
            }
            if (profile_new_game_owner && spawn_probe &&
                dm2_test_find_private_db2_floor(profile_new_game_owner, 1,
                    &spawn_map, &spawn_x, &spawn_y, &spawn_link) &&
                dm2_v1_game_load_runtime_session_candidate_init(
                    &summon_candidate, profile_new_game_owner)) {
                dm2_v1_timer_queue_init(&summon_candidate.timer_queue,
                    summon_candidate.timer_entries,
                    summon_candidate.timer_indices,
                    summon_candidate.timer_capacity);
                dm2_v1_timer_entry_init(&summon_timer);
                dm2_v1_timer_set_mticks(&summon_timer, (int16_t)spawn_map,
                    summon_candidate.timer_queue.gametick);
                summon_timer.ttype = 0x5eu;
                summon_timer.xA = (int8_t)spawn_x;
                summon_timer.yA = (int8_t)spawn_y;
                summon_timer.wvalueB = (int16_t)spawn_probe->creature_type;
                summon_due = (uint32_t)dm2_v1_timer_get_ticks(&summon_timer);
                summon_queue_result = dm2_v1_timer_queue(
                    &summon_candidate.timer_queue, &summon_timer);
                summon_process_result =
                    dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                        &summon_candidate, summon_due, &summon_process);
                expect_true(summon_queue_result >= 0 &&
                                summon_process_result == 0 &&
                                !summon_process.valid &&
                                summon_process.alloc_creature.blocked_record &&
                                summon_process.alloc_creature.recycler_candidates_examined > 0 &&
                                ((!summon_process.alloc_creature.recycler_candidate_found &&
                                  summon_process.alloc_creature.recycler_candidate_record ==
                                      DM2_V1_RECORD_HANDLE_NULL &&
                                  summon_process.alloc_creature.recycler_candidate_map == -1 &&
                                  summon_process.alloc_creature.recycler_candidate_x == -1 &&
                                  summon_process.alloc_creature.recycler_candidate_y == -1) ||
                                 (summon_process.alloc_creature.recycler_candidate_found &&
                                  dm2_v1_record_handle_pool(
                                      summon_process.alloc_creature.recycler_candidate_record) == 4 &&
                                  summon_process.alloc_creature.recycler_candidate_map >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_x >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_y >= 0)) &&
                                ((!summon_process.alloc_creature.recycler_candidate_found &&
                                  summon_process.alloc_creature.recycler_candidate_caii_slot == -1 &&
                                  summon_process.alloc_creature.recycler_candidate_caii_match == 0 &&
                                  summon_process.alloc_creature.recycler_candidate_timer_slot == 0xffffu &&
                                  summon_process.alloc_creature.recycler_candidate_pending_timer == 0 &&
                                  summon_process.alloc_creature.recycler_candidate_possession_root ==
                                      DM2_V1_RECORD_HANDLE_END &&
                                  summon_process.alloc_creature.recycler_candidate_ai_flags == 0u &&
                                  summon_process.alloc_creature.recycler_candidate_ai_flags_known == 0 &&
                                  summon_process.alloc_creature.recycler_candidate_gdat_word1 == 0u &&
                                  summon_process.alloc_creature.recycler_candidate_gdat_word1_known == 0 &&
                                  summon_process.alloc_creature.recycler_candidate_drop_slots_loaded == 0 &&
                                  summon_process.alloc_creature.recycler_candidate_delete_inputs_ready == 0) ||
                                 (summon_process.alloc_creature.recycler_candidate_found &&
                                  summon_process.alloc_creature.recycler_candidate_caii_slot >= -1 &&
                                  summon_process.alloc_creature.recycler_candidate_caii_match >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_caii_match <= 1 &&
                                  summon_process.alloc_creature.recycler_candidate_pending_timer >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_pending_timer <= 1 &&
                                  summon_process.alloc_creature.recycler_candidate_ai_flags_known >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_ai_flags_known <= 1 &&
                                  summon_process.alloc_creature.recycler_candidate_gdat_word1_known >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_gdat_word1_known <= 1 &&
                                  summon_process.alloc_creature.recycler_candidate_drop_slots_loaded >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_drop_slots_loaded <= 1 &&
                                  summon_process.alloc_creature.recycler_candidate_delete_inputs_ready >= 0 &&
                                  summon_process.alloc_creature.recycler_candidate_delete_inputs_ready <= 1)) &&
                                summon_candidate.timer_queue.num_timers == 1 &&
                                !profile->source_game_load_session_ready,
                            "DM2 keeps ALLOC_NEW_CREATURE fail-closed when the source DB4 allocator has no free slot");
                dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                    &summon_candidate, summon_candidate.source_party_map);
                dm2_v1_timer_queue_init(&summon_candidate.timer_queue,
                    summon_candidate.timer_entries,
                    summon_candidate.timer_indices,
                    summon_candidate.timer_capacity);
                dm2_v1_timer_entry_init(&summon_timer);
                dm2_v1_timer_set_mticks(&summon_timer,
                    (int16_t)summon_candidate.source_party_map,
                    summon_candidate.timer_queue.gametick);
                summon_timer.ttype = 0x5eu;
                summon_timer.xA = (int8_t)summon_candidate.source_party_x;
                summon_timer.yA = (int8_t)summon_candidate.source_party_y;
                summon_timer.wvalueB = (int16_t)spawn_probe->creature_type;
                summon_due = (uint32_t)dm2_v1_timer_get_ticks(&summon_timer);
                summon_queue_result = dm2_v1_timer_queue(
                    &summon_candidate.timer_queue, &summon_timer);
                memset(&summon_process, 0, sizeof(summon_process));
                summon_process_result =
                    dm2_v1_game_load_runtime_session_candidate_process_next_due_timer(
                        &summon_candidate, summon_due, &summon_process);
                expect_true(summon_queue_result >= 0 &&
                                summon_process_result == 0 &&
                                !summon_process.valid &&
                                summon_process.alloc_creature.blocked_tile &&
                                summon_candidate.timer_queue.num_timers == 1 &&
                                !profile->source_game_load_session_ready,
                            "DM2 rejects ALLOC_NEW_CREATURE on the authenticated party cell before mutation");
                dm2_v1_game_load_runtime_session_candidate_free(&summon_candidate);
            } else {
                expect_true(0, "DM2 finds real dynamic AI and floor cell for ALLOC_NEW_CREATURE regression");
            }
        }
        /* Not every genuine DB4 resides on a walkable target square.  Scan
         * the admitted dynamic map rows for one where the source's complete
         * 12b4 classifier actually reaches its direct-creature branch. */
        for (int index = 0;
             index < profile_new_game_owner->caii_map_receipt.candidate_count;
             ++index) {
            const DM2_V1_GameLoadCaiiMapCandidate *probe =
                &profile_new_game_owner->caii_map_candidates[index];
            if (probe->static_ai) continue;
            memset(&runtime_candidate_move_query, 0,
                   sizeof(runtime_candidate_move_query));
            if (!dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                    &runtime_session_candidate, probe->map) ||
                !dm2_v1_game_load_runtime_session_candidate_classify_move(
                    &runtime_session_candidate, 0u, probe->x, probe->y,
                    probe->x, probe->y, &runtime_candidate_move_query)) {
                continue;
            }
            if (runtime_candidate_move_query.direct_creature == probe->record_handle &&
                (runtime_candidate_move_query.classification == 4u ||
                 runtime_candidate_move_query.classification == 5u ||
                 runtime_candidate_move_query.classification == 6u)) {
                runtime_candidate_move_direct_admitted = 1;
                break;
            }
        }
        expect_true(runtime_candidate_move_direct_admitted &&
                        runtime_candidate_move_query.valid &&
                        runtime_candidate_move_query.tile_blocked.valid &&
                        !profile->source_game_load_session_ready &&
                        view.world.party.championCount == 0,
                    "DM2 classifies a real DB4 movement target through cloned c_move/querydb state only");
    }
    if (runtime_session_candidate.valid) {
        runtime_candidate_other_map = runtime_session_candidate.current_map == 0 ?
            1 : 0;
        runtime_candidate_map_context_before = runtime_session_candidate.map_context;
        runtime_candidate_display_map_before =
            runtime_session_candidate.source_display_map;
        runtime_candidate_display_x_before =
            runtime_session_candidate.source_runtime_display_x;
        runtime_candidate_display_y_before =
            runtime_session_candidate.source_runtime_display_y;
        runtime_candidate_display_direction_before =
            runtime_session_candidate.source_runtime_display_direction;
        runtime_candidate_display_alternate_before =
            runtime_session_candidate.source_runtime_display_uses_alternate;
        runtime_candidate_clone_hash_before = dm2_test_fnv1a(
            runtime_session_candidate.dungeon.raw_data,
            (size_t)runtime_session_candidate.dungeon.raw_size);
        runtime_candidate_db4_hash_before = dm2_test_fnv1a(
            runtime_session_candidate.record_pools.pools[4].bytes,
            (size_t)(runtime_session_candidate.record_pools.pools[4].record_count *
                     runtime_session_candidate.record_pools.pools[4].record_size));
        expect_true(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                        &runtime_session_candidate,
                        runtime_session_candidate.current_map) &&
                    memcmp(&runtime_candidate_map_context_before,
                           &runtime_session_candidate.map_context,
                           sizeof(runtime_candidate_map_context_before)) == 0 &&
                    runtime_candidate_display_map_before ==
                        runtime_session_candidate.source_display_map &&
                    runtime_candidate_display_x_before ==
                        runtime_session_candidate.source_runtime_display_x &&
                    runtime_candidate_display_y_before ==
                        runtime_session_candidate.source_runtime_display_y &&
                    runtime_candidate_display_direction_before ==
                        runtime_session_candidate.source_runtime_display_direction &&
                    runtime_candidate_display_alternate_before ==
                        runtime_session_candidate.source_runtime_display_uses_alternate &&
                    runtime_candidate_clone_hash_before == dm2_test_fnv1a(
                        runtime_session_candidate.dungeon.raw_data,
                        (size_t)runtime_session_candidate.dungeon.raw_size) &&
                    runtime_candidate_db4_hash_before == dm2_test_fnv1a(
                        runtime_session_candidate.record_pools.pools[4].bytes,
                        (size_t)(runtime_session_candidate.record_pools.pools[4].record_count *
                                 runtime_session_candidate.record_pools.pools[4].record_size)),
                "DM2 keeps a same-map private c_map transition byte-identical");
        for (int map = 0; map < runtime_candidate_other_map; ++map) {
            runtime_candidate_column_prefix +=
                runtime_session_candidate.dungeon.level_widths[map];
        }
        runtime_candidate_expected_alternate =
            runtime_session_candidate.source_staircase_flag != 0 &&
            runtime_session_candidate.source_display_pose_valid &&
            runtime_session_candidate.source_teleporter_map ==
                runtime_candidate_other_map;
        expect_true(profile_new_game_owner != NULL &&
                    runtime_session_candidate.dungeon.raw_data !=
                        profile_new_game_owner->dungeon.raw_data &&
                    memcmp(runtime_session_candidate.dungeon.raw_data,
                           profile_new_game_owner->dungeon.raw_data,
                           (size_t)runtime_session_candidate.dungeon.raw_size) == 0 &&
                    dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                        &runtime_session_candidate, runtime_candidate_other_map) &&
                    runtime_session_candidate.current_map == runtime_candidate_other_map &&
                    runtime_session_candidate.map_context.current_map ==
                        runtime_candidate_other_map &&
                    runtime_session_candidate.map_context.map_descriptor_offset ==
                        44 + runtime_candidate_other_map * 16 &&
                    dm2_test_read_le16(runtime_session_candidate.dungeon.raw_data +
                        runtime_session_candidate.map_context.map_descriptor_offset + 8) != 0u &&
                    runtime_session_candidate.map_context.width ==
                        (int)((dm2_test_read_le16(runtime_session_candidate.dungeon.raw_data +
                            runtime_session_candidate.map_context.map_descriptor_offset + 8) >>
                               6) & 0x1fu) + 1 &&
                    runtime_session_candidate.map_context.height ==
                        (int)((dm2_test_read_le16(runtime_session_candidate.dungeon.raw_data +
                            runtime_session_candidate.map_context.map_descriptor_offset + 8) >>
                               11) & 0x1fu) + 1 &&
                    runtime_session_candidate.map_context.raw_tile_map_offset >= 0 &&
                    runtime_session_candidate.map_context.raw_tile_map_offset ==
                        runtime_session_candidate.dungeon.raw_map_data_base +
                            (int)dm2_test_read_le16(
                                runtime_session_candidate.dungeon.raw_data +
                                runtime_session_candidate.map_context.map_descriptor_offset) &&
                    runtime_session_candidate.map_context.raw_tile_map_offset +
                        runtime_session_candidate.map_context.width *
                        runtime_session_candidate.map_context.height <=
                            runtime_session_candidate.dungeon.raw_size &&
                    runtime_session_candidate.map_context.column_index_offset ==
                        runtime_session_candidate.dungeon.column_index_base +
                            runtime_candidate_column_prefix * 2 &&
                    runtime_session_candidate.map_context.first_thing_base_offset ==
                        runtime_session_candidate.dungeon.square_first_thing_base &&
                    runtime_session_candidate.map_context.first_thing_base_offset +
                        runtime_session_candidate.dungeon.square_first_thing_count * 2 <=
                            runtime_session_candidate.dungeon.raw_size &&
                    runtime_session_candidate.source_runtime_display_uses_alternate ==
                        runtime_candidate_expected_alternate &&
                    (runtime_candidate_expected_alternate ?
                        runtime_session_candidate.source_display_map ==
                            runtime_session_candidate.source_teleporter_map &&
                        runtime_session_candidate.source_runtime_display_x ==
                            runtime_session_candidate.source_display_x &&
                        runtime_session_candidate.source_runtime_display_y ==
                            runtime_session_candidate.source_display_y &&
                        runtime_session_candidate.source_runtime_display_direction ==
                            runtime_session_candidate.source_party_absdir :
                        runtime_session_candidate.source_display_map ==
                            runtime_session_candidate.source_party_map &&
                        runtime_session_candidate.source_runtime_display_x ==
                            runtime_session_candidate.source_party_x &&
                        runtime_session_candidate.source_runtime_display_y ==
                            runtime_session_candidate.source_party_y &&
                        runtime_session_candidate.source_runtime_display_direction ==
                            runtime_session_candidate.source_party_direction) &&
                    !profile->source_game_load_session_ready &&
                    view.world.party.championCount == 0,
                "DM2 derives the private c_map view directly from cloned File_header bytes");
        runtime_candidate_map_context_before = runtime_session_candidate.map_context;
        runtime_candidate_display_map_before =
            runtime_session_candidate.source_display_map;
        runtime_candidate_display_x_before =
            runtime_session_candidate.source_runtime_display_x;
        runtime_candidate_display_y_before =
            runtime_session_candidate.source_runtime_display_y;
        runtime_candidate_display_direction_before =
            runtime_session_candidate.source_runtime_display_direction;
        runtime_candidate_display_alternate_before =
            runtime_session_candidate.source_runtime_display_uses_alternate;
        expect_true(!dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
                        &runtime_session_candidate, -1) &&
                    runtime_session_candidate.current_map == runtime_candidate_other_map &&
                    memcmp(&runtime_candidate_map_context_before,
                           &runtime_session_candidate.map_context,
                           sizeof(runtime_candidate_map_context_before)) == 0 &&
                    runtime_candidate_display_map_before ==
                        runtime_session_candidate.source_display_map &&
                    runtime_candidate_display_x_before ==
                        runtime_session_candidate.source_runtime_display_x &&
                    runtime_candidate_display_y_before ==
                        runtime_session_candidate.source_runtime_display_y &&
                    runtime_candidate_display_direction_before ==
                        runtime_session_candidate.source_runtime_display_direction &&
                    runtime_candidate_display_alternate_before ==
                        runtime_session_candidate.source_runtime_display_uses_alternate &&
                    !profile->source_game_load_session_ready &&
                    view.world.party.championCount == 0,
                "DM2 rejects an invalid private c_map transition atomically");
    }
    if (runtime_candidate_db4_mutated && profile_new_game_owner) {
        ((DM2_V1_GameLoadWorldOwner *)profile_new_game_owner)->record_pools
            .pools[4].bytes[4] = runtime_candidate_db4_byte_before;
    }
    runtime_candidate_hash_before_reinit =
        runtime_session_candidate.candidate_hash;
    expect_true(profile_new_game_owner && runtime_session_candidate.valid &&
                    dm2_v1_game_load_runtime_session_candidate_init(
                        &runtime_session_candidate, profile_new_game_owner) &&
                    runtime_session_candidate.valid &&
                    runtime_session_candidate.candidate_hash ==
                        runtime_candidate_hash_before_reinit &&
                    !profile->source_game_load_session_ready &&
                    view.world.party.championCount == 0,
                "DM2 replaces an existing private runtime candidate atomically");
    runtime_candidate_bytes_before_failed_reinit =
        runtime_session_candidate.dungeon.raw_data;
    expect_true(!dm2_v1_game_load_runtime_session_candidate_init(
                        &runtime_session_candidate, NULL) &&
                    runtime_session_candidate.valid &&
                    runtime_session_candidate.candidate_hash ==
                        runtime_candidate_hash_before_reinit &&
                    runtime_session_candidate.dungeon.raw_data ==
                        runtime_candidate_bytes_before_failed_reinit,
                "DM2 retains a private runtime candidate when replacement admission fails");
    dm2_v1_game_load_runtime_session_candidate_free(&runtime_session_candidate);
    memset(&runtime_session_candidate, 0xA5, sizeof(runtime_session_candidate));
    expect_true(!dm2_v1_game_load_runtime_session_candidate_init(
                        &runtime_session_candidate, NULL) &&
                    !runtime_session_candidate.valid &&
                    runtime_session_candidate.dungeon.raw_data == NULL &&
                    runtime_session_candidate.timer_entries == NULL &&
                    runtime_session_candidate.sound_owner.queue_entries == NULL,
                "DM2 rejects an incomplete runtime-session source atomically without retained RAM");
    expect_true((profile &&
                    (profile_new_game_owner =
                        (const DM2_V1_GameLoadWorldOwner *)
                            dm2_v1_boot_new_game_world_readonly(profile)) != NULL &&
                    !profile->source_game_load_session_ready) ||
                (profile &&
                    (profile_new_game_owner =
                        (const DM2_V1_GameLoadWorldOwner *)
                            dm2_v1_boot_new_game_world_readonly(profile)) != NULL &&
                    profile_new_game_owner->selected_mirror_count == 1u &&
                    profile_new_game_owner->selected_mirrors[0].map == 0 &&
                    profile_new_game_owner->selected_mirrors[0].x == 0 &&
                    profile_new_game_owner->selected_mirrors[0].y == 0 &&
                    profile_new_game_owner->selected_mirrors[0].direction == 0 &&
                    profile_new_game_owner->selected_party.heros_in_party == 1 &&
                    profile_new_game_owner->selected_party.hero[0].partypos == 0 &&
                    profile_new_game_owner->selected_party.hero[0].absdir == 0 &&
                    (profile_new_game_owner->selected_party.hero[0].heroflag &
                        0x4000) != 0 &&
                    profile_new_game_owner->source_startend_first_champion_released &&
                    profile_new_game_owner->source_startend_first_champion_tick == 0u &&
                    profile_new_game_owner->source_startend_first_champion_object_id ==
                        profile_new_game_owner->selected_mirrors[0].mirror_object_id &&
                    profile_new_game_owner->champion_selection_materialized &&
                    !profile->source_game_load_session_ready),
                "DM2 retains the original scripted first champion from startend's (0,0) DB3 chain privately");
    /* The following runtime/save assertions exercise resume separately. A
     * New Game may not create the former fixture party merely to enter this
     * block; GAME_LOAD owns that source transition. */
    if (!view.dm2State.startup_menu_active) {
    memset(&boot_receipt, 0, sizeof(boot_receipt));
    expect_true(M11_GameView_GetBootProbeReceipt(&view, &boot_receipt) &&
                    boot_receipt.startupActive == 0 &&
                    strcmp(boot_receipt.startupPhase, "dm2-runtime") == 0 &&
                    strcmp(boot_receipt.startupAnimation, "dm2-runtime") == 0 &&
                    boot_receipt.startupAnimationActive == 0 &&
                    boot_receipt.startupTitleFrame == 0 &&
                    boot_receipt.startupTitleFrameMax == 0 &&
                    boot_receipt.startupTitleReady == 1 &&
                    boot_receipt.startupInitializeV2Runtime == 1 &&
                    boot_receipt.startupInitializeHudRuntime == 1 &&
                    boot_receipt.startupInitializeTouchRuntime == 1 &&
                    boot_receipt.startupHudRuntimeReady == 1,
                "M11 DM2 boot probe reaches first runtime HUD state after startup menu");

    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    if (profile) {
        DM2_V1_BootRuntimeHudCaptureReceipt runtime_hud_capture;
        memset(&runtime_hud_capture, 0, sizeof(runtime_hud_capture));
        expect_true(dm2_v1_boot_runtime_hud_capture_receipt(
                        profile,
                        &runtime_hud_capture) == 1 &&
                        runtime_hud_capture.valid == 1 &&
                        runtime_hud_capture.real_gdat_runtime_hud_breadth_ready == 1 &&
                        runtime_hud_capture.runtime_direction_mask == 0x0f &&
                        runtime_hud_capture.runtime_turn_count == 4 &&
                        runtime_hud_capture.unique_frame_hash_count > 0 &&
                        runtime_hud_capture.min_asset_portrait_count >= 4 &&
                        runtime_hud_capture.total_fallback_portrait_count == 0 &&
                        runtime_hud_capture.min_asset_floor_ceiling_count >= 2 &&
                        runtime_hud_capture.min_asset_wall_count > 0 &&
                        runtime_hud_capture.total_fallback_floor_ceiling_count == 0 &&
                        runtime_hud_capture.total_fallback_wall_count == 0 &&
                        runtime_hud_capture.total_fallback_door_count == 0 &&
                        runtime_hud_capture.raw_gdat_runtime_hud_capture_ready == 1 &&
                        runtime_hud_capture.raw_gdat_runtime_portrait_count >= 4 &&
                        runtime_hud_capture.raw_gdat_runtime_portrait_hash != 0u &&
                        runtime_hud_capture.raw_gdat_runtime_portrait_byte_count > 0u &&
                        runtime_hud_capture.raw_gdat_runtime_core_hash != 0u &&
                        runtime_hud_capture.raw_gdat_runtime_core_byte_count > 0u &&
                        runtime_hud_capture.decoded_gdat_runtime_hud_capture_ready == 1 &&
                        runtime_hud_capture.decoded_gdat_runtime_portrait_count >= 4 &&
                        runtime_hud_capture.decoded_gdat_runtime_portrait_hash != 0u &&
                        runtime_hud_capture.decoded_gdat_runtime_portrait_pixel_count > 0u &&
                        runtime_hud_capture.decoded_gdat_runtime_core_hash != 0u &&
                        runtime_hud_capture.decoded_gdat_runtime_core_pixel_count > 0u &&
                        runtime_hud_capture.real_gdat_core_render_ready == 1,
                    "M11 DM2 runtime owns broad real GDAT HUD capture receipt");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(dm2_v1_runtime_last_asset_hud_portrait_count() >= 4 &&
                        dm2_v1_runtime_last_fallback_hud_portrait_count() == 0 &&
                        dm2_v1_runtime_last_asset_floor_ceiling_count() >= 2 &&
                        dm2_v1_runtime_last_fallback_floor_ceiling_count() == 0 &&
                        dm2_v1_runtime_last_asset_wall_count() > 0 &&
                        dm2_v1_runtime_last_fallback_wall_count() == 0 &&
                        dm2_v1_runtime_last_fallback_door_count() == 0 &&
                        view.lastOutcome[0] == '\0',
                    "M11 DM2 runtime presents a real GDAT frame without host status text");
    }

    memset(&dm2_frame_receipt, 0, sizeof(dm2_frame_receipt));
    expect_true(dm2_v1_runtime_last_m11_frame_receipt(&dm2_frame_receipt) &&
                    dm2_frame_receipt.composition.scene_record_owned &&
                    dm2_frame_receipt.composition.scene_light_owned &&
                    dm2_frame_receipt.composition.map_load_token != 0u &&
                    dm2_frame_receipt.composition.scene_control_hash != 0u,
                "DM2 V1 frame binds static GRAPHICSSET scene records to its verified map token");

    /* Retained decoder-fixture notes only: these paths construct D2RS
     * sessions and cannot stand in for SKProject's original save writer. */
#if 0
    expect_true(make_temp_save_root(direct_save_root),
                "created isolated DM2 direct-start quick-save root");
    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    if (profile) {
        DM2_ChampionRecord *direct_champ;
        dm2_v1_boot_set_save_root(profile, direct_save_root);
        expect_true(M11_GameView_HandleInput(&view,
                                             M12_MENU_INPUT_SAVE_GAME) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 direct-start save command writes SKSave.dat");
        memset(&direct_session, 0, sizeof(direct_session));
        expect_true(dm2_v1_session_load_last_session(direct_save_root,
                                                     &direct_session) == 0,
                    "M11 DM2 direct-start save command writes loadable last session");
        direct_champ =
            (DM2_ChampionRecord *)direct_session.champion_data[0];
        expect_true(direct_session.champion_count == 4,
                    "M11 DM2 direct-start quick-save preserves starter party count");
        expect_true(direct_session.party_x == 15 &&
                    direct_session.party_y == 15 &&
                    direct_session.party_dir == 0 &&
                    direct_session.party_level == 0,
                    "M11 DM2 direct-start quick-save preserves boot pose");
        expect_true(direct_session.game_tick == 0,
                    "M11 DM2 direct-start quick-save preserves boot tick");
        expect_true(direct_session.original_leader_hand_object == 0u,
                    "M11 DM2 direct-start quick-save preserves empty leader hand");
        expect_true(direct_champ->first_name[0] != '\0',
                    "M11 DM2 direct-start quick-save preserves starter champion data");
    }
    snprintf(direct_save_path, sizeof(direct_save_path), "%s%sSKSave.dat",
             direct_save_root, TEST_PATH_SEP);
    M11_GameView_Shutdown(&view);
    expect_true(!dm2_v1_sound_playback_backend_bound(),
                "M11 DM2 shutdown unbinds the verified playback backend");
    fill_dm2_launch_spec(&spec, data_dir);
    spec.savePath = direct_save_path;
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec),
                "M11 DM2 direct-start SKSave.dat resume succeeds");
    expect_true(view.lastOutcome[0] == '\0',
                "M11 DM2 direct-start SKSave.dat resume keeps host status silent");
    expect_true(view.dm2State.party_x == 15 &&
                view.dm2State.party_y == 15 &&
                view.dm2State.party_dir == 0,
                "M11 DM2 direct-start SKSave.dat restores boot pose");
    expect_true(view.dm2State.tick_count == 0,
                "M11 DM2 direct-start SKSave.dat restores boot tick");
    expect_true(dm2_v1_runtime_get_tick_count() == 0,
                "M11 DM2 direct-start SKSave.dat restores runtime tick");
    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    if (profile) {
        dm2_v1_boot_set_save_root(profile, direct_save_root);
        view.dm2State.startup_menu_active = 1;
        view.dm2State.startup_menu_selected_row = 0;
        view.dm2State.startup_resume_available = 1;
        view.dm2State.startup_slot_mask = 0u;
        view.dm2State.startup_menu_row_count = 2;
        snprintf(view.dm2State.startup_save_root,
                 sizeof(view.dm2State.startup_save_root),
                 "%s",
                 profile->save_root);
        expect_true(M11_GameView_HandlePointer(&view, 20, 70, 1) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 source RESUME rectangle loads SKSave.dat");
        expect_true(view.dm2State.startup_menu_active == 0,
                    "M11 DM2 startup menu dismisses after CONTINUE");
        expect_true(strstr(view.lastOutcome, "DM2 CONTINUED") != NULL,
                    "M11 DM2 startup menu CONTINUE reports continued status");
        expect_true(view.dm2State.party_x == 15 &&
                    view.dm2State.party_y == 15 &&
                    view.dm2State.party_dir == 0,
                    "M11 DM2 startup menu CONTINUE mirrors saved boot pose");
    }

    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) ==
                    M11_GAME_INPUT_REDRAW,
                "M11 DM2 turn-right input redraws through runtime");
    expect_true(view.dm2State.party_x == 15 && view.dm2State.party_y == 15 &&
                view.dm2State.party_dir == 1,
                "M11 DM2 turn-right rotates in place");
    expect_true(dm2_v1_runtime_get_party_x() == 15 &&
                dm2_v1_runtime_get_party_y() == 15 &&
                dm2_v1_runtime_get_party_dir() == 1,
                "DM2 runtime turn-right keeps boot position");
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_LEFT) ==
                    M11_GAME_INPUT_REDRAW,
                "M11 DM2 turn-left input redraws through runtime");
    expect_true(view.dm2State.party_x == 15 && view.dm2State.party_y == 15 &&
                view.dm2State.party_dir == 0,
                "M11 DM2 turn-left restores boot facing");
    world = (DM2_V1_GameState*)view.dm2World;
    {
        int reputation_before = world ? world->reputation : -1;
        expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 action input redraws through runtime interaction");
        expect_true(view.lastOutcome[0] == '\0',
                    "M11 DM2 action keeps host-authored status text unbound");
        expect_true(view.dm2State.party_x == 15 && view.dm2State.party_y == 15 &&
                    view.dm2State.party_dir == 0,
                    "M11 DM2 action does not move or rotate the party");
        (void)reputation_before;
    }
    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    if (world && profile && profile->dungeon_data) {
        DM2_V1_DungeonData* dungeon =
            (DM2_V1_DungeonData*)profile->dungeon_data;
        int door_level = 0;
        int door_party_x = 15;
        int door_party_y = 15;
        int raw_before;
        int has_door_pose = find_in_bounds_door_pose(
            dungeon, &door_level, &door_party_x, &door_party_y);
        expect_true(has_door_pose,
                    "M11 DM2 action test finds an in-bounds real-data pose");
        raw_before = dm2_v1_dungeon_get_tile_raw(
            dungeon, door_level, door_party_x, door_party_y - 1);
        dm2_v1_runtime_set_position(
            door_level, door_party_x, door_party_y, 0);
        dm2_v1_runtime_set_outdoor(0);
        expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 action rejects an unowned door transaction");
        expect_true(view.lastOutcome[0] == '\0',
                    "M11 DM2 rejected action keeps host text unbound");
        expect_true(view.inspectTitle[0] == '\0' &&
                        view.inspectDetail[0] == '\0',
                    "M11 DM2 rejected action keeps inspect text unbound");
        expect_true(dm2_v1_dungeon_get_tile_raw(
                        dungeon, door_level, door_party_x, door_party_y - 1) ==
                        raw_before,
                    "M11 DM2 action cannot rewrite an original dungeon tile");
        dm2_v1_runtime_set_position(0, 15, 15, 0);
        view.dm2State.party_x = 15;
        view.dm2State.party_y = 15;
        view.dm2State.party_dir = 0;
        dm2_v1_runtime_set_outdoor(0);
    }
    if (world) {
        int found_unowned_square = 0;
        int target_x = 0;
        int target_y = 0;
        for (int y = 0; y < 31 && !found_unowned_square; ++y) {
            for (int x = 0; x < 32 && !found_unowned_square; ++x) {
                if (dm2_v1_runtime_get_square_type(0, x, y) >= 0) {
                    found_unowned_square = 1;
                    target_x = x;
                    target_y = y;
                }
            }
        }
        expect_true(found_unowned_square,
                    "found a bounded real-data square without a proven NPC owner");
        if (found_unowned_square) {
            int reputation_before = world->reputation;
            /* SKProject SKWINSPX/src/v4/skcrture.cpp:5368-5444 and
             * 5697-5700 require a live AI-33 creature, its DB record and
             * CCM merchandise state. A map coordinate is not an NPC. */
            expect_true(dm2_v1_runtime_npc_interact(0, target_x, target_y) < 0,
                        "DM2 NPC interaction rejects a coordinate without live creature ownership");
            expect_true(world->reputation == reputation_before &&
                            dm2_v1_runtime_get_last_npc_id() == -1 &&
                            dm2_v1_runtime_get_last_npc_dialog_line() == -1,
                        "rejected DM2 NPC interaction cannot synthesize reputation or dialogue state");
            dm2_v1_runtime_set_position(0, target_x, target_y + 1, 0);
            dm2_v1_runtime_set_outdoor(1);
            expect_true(M11_GameView_HandleInput(&view,
                                                 M12_MENU_INPUT_ACTION) ==
                            M11_GAME_INPUT_REDRAW,
                        "M11 DM2 action leaves an unowned real-data square unavailable");
            expect_true(world->reputation == reputation_before &&
                            view.lastOutcome[0] == '\0' &&
                            view.inspectTitle[0] == '\0' &&
                            view.inspectDetail[0] == '\0',
                        "M11 DM2 unavailable NPC route leaves world and host text unchanged");
            dm2_v1_runtime_set_position(0, 15, 15, 0);
            dm2_v1_runtime_set_outdoor(0);
        }
    }
    if (world) {
        DM2_V1_DungeonData *dd =
            profile ? (DM2_V1_DungeonData *)profile->dungeon_data : NULL;
        dm2_v1_trigger_reset_state();
        dm2_v1_plate_reset_state();
        dm2_v1_plate_set_party_weight(500);
        if (dd && dm2_v1_dungeon_set_tile_raw(dd, 0, 16, 8, 4) == 0 &&
            dm2_v1_dungeon_set_tile_raw(dd, 0, 13, 8, 4) == 0) {
            dm2_v1_runtime_set_position(0, 15, 9, 0);
            dm2_v1_runtime_set_outdoor(1);
            expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                            M11_GAME_INPUT_REDRAW,
                        "M11 DM2 forward move reaches square-trigger route");
            expect_true(dm2_v1_trigger_get_builtin_count() == 0 &&
                            dm2_v1_trigger_total_fires() == 0,
                        "DM2 runtime refuses the retired fixture trigger catalog");
            expect_true(view.dm2State.party_x == 15 &&
                        view.dm2State.party_y == 8,
                        "M11 DM2 mirror follows trigger-square movement");
            expect_true(dm2_v1_dungeon_get_tile_raw(dd, 0, 16, 8) == 4,
                        "DM2 fixture trigger cannot alter a source dungeon tile");
            dm2_v1_runtime_set_position(0, 12, 9, 0);
            expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) ==
                            M11_GAME_INPUT_REDRAW,
                        "M11 DM2 forward move reaches pressure-plate route");
            expect_true(dm2_v1_plate_get_builtin_count() == 0 &&
                            dm2_v1_plate_fire_total() == 0,
                        "DM2 runtime refuses the retired fixture pressure-plate catalog");
            expect_true(dm2_v1_dungeon_get_tile_raw(dd, 0, 13, 8) == 4,
                        "DM2 fixture pressure plate cannot alter a source dungeon tile");
        }
        dm2_v1_runtime_set_position(0, 15, 15, 0);
        view.dm2State.party_x = 15;
        view.dm2State.party_y = 15;
        view.dm2State.party_dir = 0;
        dm2_v1_runtime_set_outdoor(0);
    }
    if (profile && profile->dungeon_data) {
        DM2_V1_DungeonData* dungeon =
            (DM2_V1_DungeonData*)profile->dungeon_data;
        int draw_level = 0;
        int draw_party_x = 15;
        int draw_party_y = 15;
        int has_draw_pose = find_in_bounds_door_pose(
            dungeon, &draw_level, &draw_party_x, &draw_party_y);
        expect_true(has_draw_pose,
                    "DM2 M11 draw finds an in-bounds door render pose");
        expect_true(dm2_v1_dungeon_set_tile_raw(
                        dungeon,
                        draw_level, draw_party_x, draw_party_y - 1, 4u) == 0,
                    "DM2 M11 draw seeds a front door tile for asset-backed door-frame proof");
        expect_true(dm2_v1_dungeon_set_tile_raw(
                        dungeon,
                        draw_level, draw_party_x, draw_party_y - 2, 4u) == 0,
                    "DM2 M11 draw seeds a D1C door tile for asset-backed door-frame proof");
        expect_true(dm2_v1_dungeon_set_tile_raw(
                        dungeon,
                        draw_level, draw_party_x, draw_party_y - 3, 4u) == 0,
                    "DM2 M11 draw seeds a D2C door tile for asset-backed door-frame proof");
        dm2_v1_runtime_set_position(draw_level, draw_party_x, draw_party_y, 0);
        view.dm2State.party_x = draw_party_x;
        view.dm2State.party_y = draw_party_y;
        view.dm2State.party_dir = 0;
        dm2_v1_runtime_set_outdoor(0);

        /* SKProject's DRAW_DUNGEON draws a complete source frame at the
         * committed party pose. It supplies no intermediate camera raster.
         * V2 may track smooth input timing, but it must present the exact V1
         * frame instead of shifting it and manufacturing an exposed strip. */
        memset(framebuffer_without_hand, 0, sizeof(framebuffer_without_hand));
        memset(framebuffer, 0, sizeof(framebuffer));
        dm2_v2_runtime_v1_tick(0);
        dm2_v2_runtime_smooth_walk((float)draw_party_x,
                                   (float)draw_party_y,
                                   (float)(draw_party_x + 1),
                                   (float)draw_party_y);
        expect_true(dm2_v2_smooth_is_active(
                        &dm2_v2_runtime_get_viewport()->smooth),
                    "DM2 V2 smooth timing is active for source-raster comparison");
        expect_true(dm2_v1_runtime_render_frame(0, draw_party_x, draw_party_y,
                                                 framebuffer_without_hand,
                                                 320, 320, 200) == 0 &&
                        dm2_v2_runtime_render_frame(0, draw_party_x, draw_party_y,
                                                    framebuffer,
                                                    320, 320, 200) == 0 &&
                        memcmp(framebuffer_without_hand, framebuffer,
                               sizeof(framebuffer)) == 0,
                    "DM2 V2 smooth timing preserves the real V1 viewport raster");
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&view, framebuffer, 320, 200);
    {
        DM2_V1_InterfacePalette palette;
        uint8_t presented_palette[256][3];
        int palette_ready = dm2_v1_boot_interface_palette(profile, &palette);
        expect_true(palette_ready &&
                        M11_Render_CopyIndexedPaletteRgb6(presented_palette) &&
                        memcmp(palette.rgb6, presented_palette,
                               sizeof(palette.rgb6)) == 0,
                    "M11 DM2 title/menu/HUD presentation uses GDAT dtPalIRGB palette");
    }
    expect_true(framebuffer[(100 * 320) + 160] != 0,
                "M11 DM2 draw fills the runtime viewport body");
    expect_true(dm2_v1_runtime_last_asset_floor_ceiling_count() == 2 &&
                dm2_v1_runtime_last_fallback_floor_ceiling_count() == 0,
                "M11 DM2 draw uses real GRAPHICSSET GDAT floor/ceiling strips");
    expect_true(dm2_v1_runtime_last_asset_wall_count() == 10 &&
                dm2_v1_runtime_last_fallback_wall_count() == 0,
                "M11 DM2 draw uses real GRAPHICSSET GDAT viewport-cell wall images");
    expect_true(dm2_v1_runtime_last_asset_door_panel_count() == 3,
                "M11 DM2 draw uses real DOORS GDAT D0C/D1C/D2C door-panel images");
    expect_true(dm2_v1_runtime_last_asset_door_frame_count() == 3 &&
                dm2_v1_runtime_last_fallback_door_count() == 0,
                "M11 DM2 draw uses real GRAPHICSSET GDAT D0C/D1C/D2C door-frame images");
    {
        uint32_t icon_handle = 0u;
        int name_x = 0;
        int name_y = 0;
        int name_w = 0;
        int name_h = 0;

        memcpy(framebuffer_without_hand, framebuffer, sizeof(framebuffer));
        dm2_v1_runtime_set_leader_hand_object(dm2_db_make_handle(10, 0x0033));
        view.dm2State.leader_hand_object =
            dm2_v1_runtime_get_leader_hand_object();
        expect_true(M11_GameView_GetDm2LeaderHandObject(&view) ==
                        dm2_db_make_handle(10, 0x0033),
                    "M11 DM2 exposes the leader-hand ObjectID without V1 THING casting");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        {
            DM1_V1_LayoutZoneRectPc34 name_rect =
                dm1_v1_leader_hand_object_name_rect_pc34();
            expect_true(dm1_v1_leader_hand_object_name_zone_id_pc34() != 0,
                        "DM1 leader-hand name zone is available");
            name_x = name_rect.x;
            name_y = name_rect.y;
            name_w = name_rect.w;
            name_h = name_rect.h;
        }
        expect_true(!framebuffer_zone_differs(framebuffer_without_hand,
                                              framebuffer,
                                              320,
                                              200,
                                              name_x,
                                              name_y,
                                              name_w,
                                              name_h),
                    "M11 DM2 leaves the DM1 leader-hand name zone untouched");
        dm2_v1_runtime_set_leader_hand_object(0u);
        view.dm2State.leader_hand_object = 0u;

        profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
        expect_true(find_loadable_dm2_object_icon_handle(profile, &icon_handle),
                    "DM2 boot profile can resolve at least one object icon from GRAPHICS.DAT");
        if (icon_handle != 0u) {
            loadable_icon_handle = icon_handle;
        }
        if (icon_handle != 0u) {
            int icon_x = -1;
            int icon_y = -1;
            int icon_w = -1;
            int icon_h = -1;
            dm2_v1_runtime_set_leader_hand_object(icon_handle);
            view.dm2State.leader_hand_object =
                dm2_v1_runtime_get_leader_hand_object();
            expect_true(M11_GameView_GetDm2LeaderHandObject(&view) ==
                            icon_handle,
                        "M11 DM2 leader-hand ObjectID accessor follows runtime icon handle");
            expect_true(!M11_GameView_Dm2LeaderHandObjectIconAvailable(&view),
                        "M11 DM2 blocks leader-hand presentation without a source rect");
            expect_true(!M11_GameView_GetDm2LeaderHandObjectIconZone(
                            &icon_x, &icon_y, &icon_w, &icon_h) &&
                            icon_x == 0 && icon_y == 0 &&
                            icon_w == 0 && icon_h == 0 &&
                            !M11_GameView_GetDm2LeaderHandObjectCursorIconZone(
                                &view, &icon_x, &icon_y, &icon_w, &icon_h),
                        "M11 DM2 exposes no placeholder leader-hand icon zone");
            expect_true(M11_GameView_HandlePointerMove(&view, 120, 80) ==
                            M11_GAME_INPUT_IGNORED,
                        "M11 DM2 pointer motion cannot request an unowned icon redraw");
            expect_true(M11_GameView_HandleInput(&view,
                                                 M12_MENU_INPUT_INVENTORY_TOGGLE) ==
                            M11_GAME_INPUT_REDRAW,
                        "M11 DM2 inventory toggle is handled without opening a DM1 panel");
            expect_true(!M11_GameView_IsInventoryPanelActive(&view) &&
                        view.lastOutcome[0] == '\0',
                        "M11 DM2 inventory remains silently blocked until its GDAT layout is bound");
            expect_true(!M11_GameView_IsInventoryPanelActive(&view),
                        "M11 DM2 startup inventory panel remains unavailable");
            expect_true(M11_GameView_HandlePointerMove(&view, 319, 199) ==
                            M11_GAME_INPUT_IGNORED,
                        "M11 DM2 pointer motion stays ignored without an icon route");
            dm2_v1_runtime_set_leader_hand_object(0u);
            view.dm2State.leader_hand_object = 0u;
        }
    }

    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    world = (DM2_V1_GameState*)view.dm2World;
    if (profile) {
        expect_true(profile->assets_verified == 1,
                    "boot profile remains hash verified");
        expect_true(strcmp(profile->game_id, "dm2") == 0,
                    "boot profile game id is dm2");
        expect_true(profile->dm2_state == view.dm2World,
                    "boot profile owns the M11 DM2 world pointer");
        expect_true(profile->dungeon_data != NULL,
                    "boot profile owns loaded dungeon data");
        expect_true(profile->graphics_dat != NULL,
                    "boot profile owns loaded GRAPHICS.DAT asset handle");
        expect_true(strcmp(profile->dungeon_path, view.dungeonPath) == 0,
                    "M11 dungeonPath mirrors the verified profile path");
    }
    if (world) {
        dm2_v1_runtime_set_position(0, 15, 15, 0);
        view.dm2State.party_x = 15;
        view.dm2State.party_y = 15;
        view.dm2State.party_dir = 0;
        dm2_v1_runtime_set_outdoor(0);
        expect_true(world->party_x == 15 && world->party_y == 15 &&
                    world->party_dir == 0,
                    "DM2 V1 world starts at the source-locked boot pose");
        expect_true(world->current_level == 0,
                    "DM2 V1 world starts on level zero");
        world->gold = 375;
        dm2_v1_shop_reset_state();
        dm2_v1_runtime_set_position(0, 10, 6, 0);
        dm2_v1_runtime_set_outdoor(1);
        expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 action handles a shop wall from the front square");
        expect_true(view.lastOutcome[0] == '\0',
                    "M11 DM2 shop action fails closed without host status text");
        expect_true(dm2_v1_shop_is_active() == 0,
                    "M11 DM2 does not retain the catalog shop state");
        expect_true(dm2_v1_shop_get_party_gold() == 375u,
                    "DM2 runtime shop action syncs party gold into shop state");
        expect_true(view.dm2State.party_x == 10 && view.dm2State.party_y == 6 &&
                    view.dm2State.party_dir == 0,
                    "M11 DM2 shop action mirrors the runtime shop-facing pose");
        expect_true(view.dm2ShopSelectedStockIndex == 0 &&
                    view.dm2ShopSelectedInventoryIndex == 0,
                    "M11 DM2 clears the retired catalog selection state");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(framebuffer[(24 * 320) + 16] != 11 &&
                    framebuffer[(57 * 320) + 23] != 12,
                    "M11 DM2 does not draw the retired catalog shop overlay");
        expect_true(dm2_v1_shop_get_party_gold() == 375u &&
                    dm2_v1_shop_get_state()->inventory_count == 0 &&
                    dm2_v1_shop_buy_count() == 0 &&
                    dm2_v1_shop_sell_count() == 0,
                    "M11 DM2 shop wall cannot mutate catalog transaction state");
    }

    expect_true(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW,
                "DM2 M11 idle tick dispatches through the DM2 boundary");
    expect_true(view.dm2State.tick_count == 1,
                "DM2 M11 mirror tick advances once");
    expect_true(dm2_v1_runtime_get_tick_count() == 1,
                "DM2 V1 runtime tick advances once");
    expect_true(view.dm2State.party_x == dm2_v1_runtime_get_party_x() &&
                view.dm2State.party_y == dm2_v1_runtime_get_party_y() &&
                view.dm2State.party_dir == dm2_v1_runtime_get_party_dir(),
                "M11 DM2 mirror state stays aligned with runtime accessors");
    world = (DM2_V1_GameState*)view.dm2World;
    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    if (world && profile) {
        int saved_gold = world->gold;
        int saved_reputation = world->reputation;
        int saved_x = world->party_x;
        int saved_y = world->party_y;
        int saved_dir = world->party_dir;
        int saved_level = world->current_level;
        int saved_outdoor = world->outdoor;

        expect_true(M11_GameView_HandleInput(&view,
                                             M12_MENU_INPUT_SAVE_GAME) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 live startup save command writes mutated world session");
        memset(&direct_session, 0, sizeof(direct_session));
        expect_true(dm2_v1_session_load_last_session(direct_save_root,
                                                     &direct_session) == 0,
                    "M11 DM2 live startup save command writes loadable mutated session");
        expect_true((int)direct_session.gold == saved_gold,
                    "M11 DM2 live quick-save preserves runtime shop gold");
        expect_true((int)direct_session.reputation == saved_reputation,
                    "M11 DM2 live quick-save preserves runtime NPC reputation");
        expect_true(direct_session.party_x == (uint16_t)saved_x &&
                    direct_session.party_y == (uint16_t)saved_y &&
                    direct_session.party_dir == (uint8_t)(saved_dir & 3) &&
                    direct_session.party_level == (uint8_t)saved_level,
                    "M11 DM2 live quick-save preserves current pose and level");
        expect_true(direct_session.outdoor_mode ==
                        (uint8_t)(saved_outdoor ? 1 : 0),
                    "M11 DM2 live quick-save preserves outdoor mode");
        expect_true(direct_session.game_tick == 1,
                    "M11 DM2 live quick-save preserves advanced runtime tick");

        snprintf(direct_save_path, sizeof(direct_save_path), "%s%sSKSave.dat",
                 direct_save_root, TEST_PATH_SEP);
        M11_GameView_Shutdown(&view);
        fill_dm2_launch_spec(&spec, data_dir);
        spec.savePath = direct_save_path;
        M11_GameView_Init(&view);
        expect_true(M11_GameView_Start(&view, &spec),
                    "M11 DM2 live-mutated SKSave.dat resume succeeds");
        world = (DM2_V1_GameState*)view.dm2World;
        expect_true(view.lastOutcome[0] == '\0',
                    "M11 DM2 live-mutated SKSave.dat resume keeps host status silent");
        expect_true(world && world->gold == saved_gold &&
                    world->reputation == saved_reputation,
                    "M11 DM2 live-mutated SKSave.dat restores gold and reputation");
        expect_true(world && world->party_x == saved_x &&
                    world->party_y == saved_y &&
                    world->party_dir == saved_dir &&
                    world->current_level == saved_level &&
                    world->outdoor == saved_outdoor,
                    "M11 DM2 live-mutated SKSave.dat restores pose, level, and outdoor mode");
        expect_true(view.dm2State.tick_count == 1 &&
                    dm2_v1_runtime_get_tick_count() == 1,
                    "M11 DM2 live-mutated SKSave.dat restores advanced tick");
    }

    }
    M11_GameView_Shutdown(&view);
    expect_true(view.dm2BootProfile == NULL && view.dm2World == NULL,
                "M11 shutdown clears DM2 boot ownership");
    if (direct_save_root[0]) {
        remove_temp_save_root(direct_save_root);
    }
#endif
    }

    if (!make_temp_save_root(save_root)) {
        expect_true(0, "created isolated DM2 resume save root");
        return 1;
    }
#if 0
    memset(&resume_session, 0, sizeof(resume_session));
    dm2_v1_test_session_fixture_new(&resume_session);
    resume_session.game_tick = 42;
    resume_session.party_x = 23;
    resume_session.party_y = 11;
    resume_session.party_dir = 2;
    resume_session.party_level = 1;
    resume_session.outdoor_mode = 1;
    resume_session.time_of_day_minutes = 990;
    resume_session.rain_intensity = 60;
    resume_session.original_leader_hand_object = dm2_db_make_handle(10, 0x0033);
    if (loadable_icon_handle != 0u) {
        DM2_ChampionRecord *resume_champ =
            (DM2_ChampionRecord *)resume_session.champion_data[0];
        DM2_ChampionRecord *resume_champ1 =
            (DM2_ChampionRecord *)resume_session.champion_data[1];
        resume_champ->inventory[CHAMPION_SLOT_HEAD] = loadable_icon_handle;
        resume_champ1->inventory[CHAMPION_SLOT_HEAD] = loadable_icon_handle;
    }
    expect_true(write_fixture_d2rs_slot(save_root, 3, "M11 Resume",
                                         &resume_session),
                "wrote DM2 SKSave03.dat resume fixture");
    expect_true(write_fixture_d2rs_last_session(save_root, "M11 Resume",
                                                 &resume_session),
                "wrote DM2 SKSave.dat source-resume fixture");
    snprintf(save_path, sizeof(save_path), "%s%sSKSave03.dat",
             save_root, TEST_PATH_SEP);

    fill_dm2_launch_spec(&spec, data_dir);
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec),
                "M11 DM2 startup slot-menu fixture launch succeeds");
    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    if (profile) {
        DM2_V1_StartupMenuPointerLayout pointer_layout;
        DM2_V1_StartupMenuPointerHitReceipt pointer_hit;
        int present_x = 0;
        int present_y = 0;
        int present_w = 0;
        int present_h = 0;
        int window_x;
        int window_y;
        int source_x = 0;
        int source_y = 0;
        dm2_v1_boot_set_save_root(profile, save_root);
        view.dm2State.startup_menu_active = 1;
        view.dm2State.startup_menu_selected_row = 0;
        view.dm2State.startup_resume_available = 0;
        view.dm2State.startup_slot_mask = (1u << 3);
        view.dm2State.startup_menu_row_count = 2;
        snprintf(view.dm2State.startup_save_root,
                 sizeof(view.dm2State.startup_save_root),
                 "%s",
                 profile->save_root);
        memset(&pointer_layout, 0, sizeof(pointer_layout));
        expect_true(dm2_v1_boot_startup_menu_pointer_layout(
                        profile, &pointer_layout) == 1 &&
                    pointer_layout.valid == 1 &&
                    pointer_layout.table_hash != 0u &&
                    pointer_layout.new_game.w > 0 &&
                    pointer_layout.new_game.h > 0,
                    "DM2 startup derives the original NEW hit rectangle from dt04/0");
        expect_true(dm2_v1_boot_startup_menu_pointer_hit(
                        profile,
                        pointer_layout.new_game.x +
                            pointer_layout.new_game.w / 2,
                        pointer_layout.new_game.y +
                            pointer_layout.new_game.h / 2,
                        &pointer_hit) == 1 &&
                    pointer_hit.valid == 1 &&
                    pointer_hit.target == DM2_V1_STARTUP_POINTER_TARGET_NEW_GAME &&
                    pointer_hit.table_hash == pointer_layout.table_hash,
                    "DM2 startup records the original NEW event surface");
        expect_true(dm2_v1_boot_startup_menu_pointer_hit(
                        profile,
                        pointer_layout.resume_game.x +
                            pointer_layout.resume_game.w / 2,
                        pointer_layout.resume_game.y +
                            pointer_layout.resume_game.h / 2,
                        &pointer_hit) == 1 &&
                    pointer_hit.valid == 1 &&
                    pointer_hit.target ==
                        DM2_V1_STARTUP_POINTER_TARGET_RESUME_GAME &&
                    pointer_hit.table_hash == pointer_layout.table_hash,
                    "DM2 startup binds original 0xD9 geometry to RESUME");
        /* SDL mouse positions are Cocoa logical window points. Exercise the
         * same fit/content inverse used before M11 sends a pointer into the
         * source-owned 0xD7 rectangle. The 2x drawable is intentionally not
         * used as an input extent. */
        source_x = pointer_layout.new_game.x + pointer_layout.new_game.w / 2;
        source_y = pointer_layout.new_game.y + pointer_layout.new_game.h / 2;
        expect_true(M11_Render_ComputePresentationRect(
                        1512, 982, 320, 200, M11_SCALE_FIT, 0,
                        M11_DISPLAY_ASPECT_CONTENT,
                        &present_x, &present_y, &present_w, &present_h) ==
                        M11_RENDER_OK &&
                    present_w > 0 && present_h > 0,
                    "DM2 startup computes a logical fit rectangle for pointer input");
        window_x = present_x + (source_x * present_w) / 320;
        window_y = present_y + (source_y * present_h) / 200;
        expect_true(M11_Render_MapPointToFramebuffer(
                        window_x, window_y, 1512, 982, 320, 200,
                        M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT,
                        &source_x, &source_y) == 1 &&
                    source_x >= pointer_layout.new_game.x &&
                    source_x < pointer_layout.new_game.x + pointer_layout.new_game.w &&
                    source_y >= pointer_layout.new_game.y &&
                    source_y < pointer_layout.new_game.y + pointer_layout.new_game.h,
                    "DM2 logical window click maps back into original NEW rectangle");
        expect_true(M11_GameView_HandlePointerButton(
                        &view, source_x, source_y,
                        DM1_V1_MOUSE_MASK_LEFT_PC34) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 startup logical pointer consumes original NEW rectangle");
        expect_true(view.dm2State.startup_menu_active == 1,
                    "M11 DM2 startup NEW pointer keeps GAME_LOAD behind title menu");
        expect_true(strstr(view.lastOutcome, "DM2 GAME_LOAD") != NULL,
                    "M11 DM2 startup NEW pointer keeps GAME_LOAD source-owned");
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(memcmp(title_framebuffer, framebuffer,
                           sizeof(title_framebuffer)) != 0,
                    "M11 DM2 NEW GAME replaces the title surface with the private source preselection viewport");
    }
    M11_GameView_Shutdown(&view);

    /* skproject HANDLE_UI_EVENT maps the source-owned 0xD9 rectangle to
     * RESUME. Exercise that exact hit against an admitted SKSave.dat instead
     * of routing it through Firestaff's historical synthetic menu rows. */
    fill_dm2_launch_spec(&spec, data_dir);
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec),
                "M11 DM2 source-resume menu fixture launch succeeds");
    profile = (DM2_V1_BootProfile*)view.dm2BootProfile;
    if (profile) {
        DM2_V1_StartupMenuPointerLayout pointer_layout;
        int source_x;
        int source_y;

        dm2_v1_boot_set_save_root(profile, save_root);
        view.dm2State.startup_menu_active = 1;
        view.dm2State.startup_menu_selected_row = 0;
        view.dm2State.startup_resume_available = 1;
        view.dm2State.startup_slot_mask = (1u << 3);
        view.dm2State.startup_menu_row_count = 3;
        snprintf(view.dm2State.startup_save_root,
                 sizeof(view.dm2State.startup_save_root),
                 "%s",
                 profile->save_root);
        memset(&pointer_layout, 0, sizeof(pointer_layout));
        expect_true(dm2_v1_boot_startup_menu_pointer_layout(
                        profile, &pointer_layout) == 1 &&
                    pointer_layout.valid == 1,
                    "DM2 source-resume pointer layout is admitted from GDAT");
        source_x = pointer_layout.resume_game.x +
                   pointer_layout.resume_game.w / 2;
        source_y = pointer_layout.resume_game.y +
                   pointer_layout.resume_game.h / 2;
        expect_true(M11_GameView_HandlePointerButton(
                        &view, source_x, source_y,
                        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW &&
                    view.dm2State.startup_menu_active == 0 &&
                    strstr(view.lastOutcome, "DM2 CONTINUED") != NULL &&
                    view.dm2State.party_x == 23 &&
                    view.dm2State.party_y == 11 &&
                    view.dm2State.party_dir == 2,
                    "M11 DM2 source 0xD9 pointer resumes admitted SKSave.dat");
    }
    M11_GameView_Shutdown(&view);

    fill_dm2_launch_spec(&spec, data_dir);
    spec.savePath = save_path;
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec),
                "M11 DM2 savePath resume succeeds");
    expect_true(view.lastOutcome[0] == '\0',
                "M11 DM2 savePath resume keeps host status silent");
    expect_true(view.dm2State.party_x == 23 &&
                view.dm2State.party_y == 11 &&
                view.dm2State.party_dir == 2,
                "M11 DM2 resume mirrors saved party pose");
    expect_true(view.dm2State.tick_count == 42,
                "M11 DM2 resume mirrors saved game tick");
    expect_true(view.dm2State.leader_hand_object ==
                    dm2_db_make_handle(10, 0x0033),
                "M11 DM2 resume mirrors saved leader-hand ObjectID");
    expect_true(M11_GameView_GetDm2LeaderHandObject(&view) ==
                    dm2_db_make_handle(10, 0x0033),
                "M11 DM2 resume exposes saved leader-hand ObjectID through public accessor");
    /* The old DM1-slot interaction sequence is intentionally retired:
     * CHANGE_VIEWPORT_TO_INVENTORY owns a DM2-specific GDAT surface. */
    if (0 && loadable_icon_handle != 0u) {
        int viewport_x = 0, viewport_y = 0;
        int slot_x = 0, slot_y = 0, slot_w = 0, slot_h = 0;
        int status_x = 0, status_y = 0, status_w = 0, status_h = 0;
        DM1_V1_InventorySlotBoxZonePc34 source_slot_zone;
        int source_slot = CHAMPION_SLOT_HEAD;
        expect_true(M11_GameView_GetDm2InventoryObject(
                        &view, 0, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                    "M11 DM2 resume mirrors champion inventory ObjectID without THING casting");
        expect_true(M11_GameView_HandleInput(&view,
                                             M12_MENU_INPUT_INVENTORY_TOGGLE) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 resume inventory toggle opens panel for slot ObjectIDs");
        {
            DM1_V1_LayoutZoneRectPc34 viewport_rect =
                dm1_v1_viewport_rect_pc34();
            viewport_x = viewport_rect.x;
            viewport_y = viewport_rect.y;
        }
        if (dm1_v1_inventory_source_slot_box_zone_pc34(
                source_slot, &source_slot_zone)) {
            slot_x = source_slot_zone.x;
            slot_y = source_slot_zone.y;
            slot_w = source_slot_zone.w;
            slot_h = source_slot_zone.h;
        }
        expect_true(dm1_v1_viewport_zone_id_pc34() != 0 &&
                        slot_w > 0 && slot_h > 0,
                    "M11 DM2 resume inventory source slot zone is available");
        view.dm2State.champion_inventory_objects[0][CHAMPION_SLOT_HEAD] = 0u;
        memset(framebuffer_without_hand, 0, sizeof(framebuffer_without_hand));
        M11_GameView_Draw(&view, framebuffer_without_hand, 320, 200);
        view.dm2State.champion_inventory_objects[0][CHAMPION_SLOT_HEAD] =
            loadable_icon_handle;
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&view, framebuffer, 320, 200);
        expect_true(framebuffer_zone_differs(
                        framebuffer_without_hand,
                        framebuffer,
                        320,
                        200,
                        viewport_x + slot_x,
                        viewport_y + slot_y,
                        slot_w,
                        slot_h),
                    "M11 DM2 resume inventory draws GDAT-backed slot ObjectID icon");
        dm2_v1_runtime_set_leader_hand_object(0u);
        view.dm2State.leader_hand_object = 0u;
        expect_true(M11_GameView_HandlePointerButton(
                        &view,
                        viewport_x + slot_x + (slot_w / 2),
                        viewport_y + slot_y + (slot_h / 2),
                        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW,
                    "M11 DM2 resume inventory click picks up a slot ObjectID");
        expect_true(M11_GameView_GetDm2InventoryObject(
                        &view, 0, CHAMPION_SLOT_HEAD) == 0u,
                    "M11 DM2 resume slot pickup clears the ObjectID slot");
        expect_true(M11_GameView_GetDm2LeaderHandObject(&view) ==
                        loadable_icon_handle,
                    "M11 DM2 resume slot pickup moves ObjectID to leader hand");
        expect_true(dm2_v1_runtime_get_leader_hand_object() ==
                        loadable_icon_handle,
                    "M11 DM2 resume slot pickup mirrors ObjectID into runtime leader hand");
        expect_true(dm2_v1_runtime_get_champion_inventory_object(
                        0, CHAMPION_SLOT_HEAD) == 0u,
                    "M11 DM2 resume slot pickup writes cleared slot to runtime inventory");
        expect_true(DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&view) == -1,
                    "M11 DM2 resume slot pickup does not synthesize a V1 leader-hand icon");
        expect_true(M11_GameView_HandlePointerButton(
                        &view,
                        viewport_x + slot_x + (slot_w / 2),
                        viewport_y + slot_y + (slot_h / 2),
                        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW,
                    "M11 DM2 resume inventory click places leader-hand ObjectID back into slot");
        expect_true(M11_GameView_GetDm2InventoryObject(
                        &view, 0, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                    "M11 DM2 resume slot place restores the ObjectID slot");
        expect_true(M11_GameView_GetDm2LeaderHandObject(&view) == 0u,
                    "M11 DM2 resume slot place clears leader-hand ObjectID");
        expect_true(dm2_v1_runtime_get_leader_hand_object() == 0u,
                    "M11 DM2 resume slot place clears runtime leader hand");
        expect_true(dm2_v1_runtime_get_champion_inventory_object(
                        0, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                    "M11 DM2 resume slot place writes ObjectID back to runtime inventory");
        expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 resume Back closes champion 0 inventory before champion switch");
        expect_true(!M11_GameView_IsInventoryPanelActive(&view),
                    "M11 DM2 champion 0 inventory is closed before champion switch");
        {
            DM1_V1_ChampionStatusRectPc34 status_rect;
            expect_true(dm1_v1_champion_status_box_rect_pc34(1,
                                                             &status_rect),
                    "M11 DM2 champion 1 status box zone is available");
            status_x = status_rect.x;
            status_y = status_rect.y;
            status_w = status_rect.w;
            status_h = status_rect.h;
        }
        expect_true(M11_GameView_HandlePointerButton(
                        &view,
                        status_x + (status_w / 2),
                        status_y + (status_h / 2),
                        DM1_V1_MOUSE_MASK_RIGHT_PC34) == M11_GAME_INPUT_REDRAW,
                    "M11 DM2 right-click opens champion 1 inventory");
        expect_true(M11_GameView_IsInventoryPanelActive(&view),
                    "M11 DM2 champion 1 inventory is active");
        expect_true(M11_GameView_HandlePointerButton(
                        &view,
                        viewport_x + slot_x + (slot_w / 2),
                        viewport_y + slot_y + (slot_h / 2),
                        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW,
                    "M11 DM2 champion 1 inventory click picks up slot ObjectID");
        expect_true(M11_GameView_GetDm2InventoryObject(
                        &view, 1, CHAMPION_SLOT_HEAD) == 0u,
                    "M11 DM2 champion 1 pickup clears only champion 1 slot");
        expect_true(M11_GameView_GetDm2InventoryObject(
                        &view, 0, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                    "M11 DM2 champion 1 pickup leaves champion 0 slot intact");
        expect_true(dm2_v1_runtime_get_champion_inventory_object(
                        1, CHAMPION_SLOT_HEAD) == 0u,
                    "M11 DM2 champion 1 pickup writes cleared slot to runtime");
        expect_true(M11_GameView_GetDm2LeaderHandObject(&view) ==
                        loadable_icon_handle,
                    "M11 DM2 champion 1 pickup moves ObjectID to leader hand");
        expect_true(M11_GameView_HandlePointerButton(
                        &view,
                        viewport_x + slot_x + (slot_w / 2),
                        viewport_y + slot_y + (slot_h / 2),
                        DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW,
                    "M11 DM2 champion 1 inventory click places ObjectID back");
        expect_true(M11_GameView_GetDm2InventoryObject(
                        &view, 1, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                    "M11 DM2 champion 1 place restores champion 1 slot");
        expect_true(M11_GameView_GetDm2LeaderHandObject(&view) == 0u,
                    "M11 DM2 champion 1 place clears leader hand");
        expect_true(M11_GameView_HandleInput(&view,
                                             M12_MENU_INPUT_SAVE_GAME) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 resume save command redraws after original-writer refusal");
        snprintf(save_path, sizeof(save_path), "%s%sSKSave.dat",
                 save_root, TEST_PATH_SEP);
        memset(&resume_session, 0, sizeof(resume_session));
        expect_true(dm2_v1_session_load_last_session(save_root,
                                                     &resume_session) == 0,
                    "M11 DM2 keeps the pre-existing resume fixture readable");
        expect_true(resume_session.original_leader_hand_object ==
                        dm2_db_make_handle(10, 0x0033),
                    "M11 DM2 cannot replace a source resume with a fixture session");
        expect_true(((DM2_ChampionRecord *)resume_session.champion_data[0])
                        ->inventory[CHAMPION_SLOT_HEAD] ==
                        loadable_icon_handle,
                    "M11 DM2 saved session preserves runtime inventory slot ObjectID");
        expect_true(((DM2_ChampionRecord *)resume_session.champion_data[1])
                        ->inventory[CHAMPION_SLOT_HEAD] ==
                        loadable_icon_handle,
                    "M11 DM2 saved session preserves champion 1 runtime inventory slot ObjectID");
        expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK) ==
                        M11_GAME_INPUT_REDRAW,
                    "M11 DM2 resume Back closes champion 1 inventory slot ObjectID panel");
    }
    if (loadable_icon_handle != 0u) {
        expect_true(M11_GameView_HandleInput(
                        &view, M12_MENU_INPUT_INVENTORY_TOGGLE) ==
                        M11_GAME_INPUT_REDRAW &&
                        !M11_GameView_IsInventoryPanelActive(&view) &&
                        view.lastOutcome[0] == '\0',
                    "M11 DM2 resume inventory stays silently behind its GDAT layout gate");
        expect_true(M11_GameView_HandleInput(
                        &view, M12_MENU_INPUT_CHAMPION_1_INVENTORY) ==
                        M11_GAME_INPUT_REDRAW &&
                        !M11_GameView_IsInventoryPanelActive(&view),
                    "M11 DM2 champion inventory command cannot bypass GDAT");
        expect_true(M11_GameView_GetDm2InventoryObject(
                        &view, 0, CHAMPION_SLOT_HEAD) == loadable_icon_handle &&
                        dm2_v1_runtime_get_champion_inventory_object(
                            0, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                    "M11 DM2 blocked inventory preserves source ObjectID state");
    }
    /* The original SKSave record is the resume authority even when this
     * verified edition has no admitted object-icon route. Keep save/load
     * coverage outside the optional visual probe above. */
    dm2_v1_runtime_set_leader_hand_object(0u);
    view.dm2State.leader_hand_object = 0u;
    expect_true(M11_GameView_HandleInput(&view, M12_MENU_INPUT_SAVE_GAME) ==
                    M11_GAME_INPUT_REDRAW,
                "M11 DM2 redraws after blocking the unproven save writer");
    snprintf(save_path, sizeof(save_path), "%s%sSKSave.dat",
             save_root, TEST_PATH_SEP);
    memset(&resume_session, 0, sizeof(resume_session));
    expect_true(dm2_v1_session_load_last_session(save_root,
                                                 &resume_session) == 0 &&
                    resume_session.original_leader_hand_object ==
                        dm2_db_make_handle(10, 0x0033),
                "M11 DM2 leaves the original resume payload unchanged");
    {
        char leader_name[32];

        dm2_v1_runtime_set_leader_hand_object(dm2_db_make_handle(10, 0x0033));
        view.dm2State.leader_hand_object =
            dm2_v1_runtime_get_leader_hand_object();
        expect_true(DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&view) == -1,
                    "M11 DM2 leader-hand does not fake a V1 object icon");
        expect_true(!DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(&view,
                                                            leader_name,
                                                            sizeof(leader_name)),
                    "M11 DM2 leader-hand rejects diagnostic DB-handle text");
        view.dm2State.leader_hand_object = dm2_db_make_handle(10, 0x0033);
        expect_true(!DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(&view,
                                                            leader_name,
                                                            sizeof(leader_name)),
                    "M11 DM2 leader-hand rejects the fixture item-name catalog");
        /* This is a name-formatting probe, not a persisted mutation. */
        dm2_v1_runtime_set_leader_hand_object(0u);
        view.dm2State.leader_hand_object = 0u;
    }
    expect_true(dm2_v1_runtime_get_party_x() == 23 &&
                dm2_v1_runtime_get_party_y() == 11 &&
                dm2_v1_runtime_get_party_dir() == 2,
                "DM2 runtime resume applies saved party pose");
    expect_true(dm2_v1_runtime_get_tick_count() == 42,
                "DM2 runtime resume applies saved tick");
    world = (DM2_V1_GameState*)view.dm2World;
    expect_true(world && world->current_level == 1 && world->outdoor == 1,
                "DM2 world resume applies saved level and outdoor flag");
    expect_true(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_REDRAW,
                "resumed DM2 idle tick still dispatches through runtime");
    expect_true(view.dm2State.tick_count == 43,
                "resumed DM2 tick advances from saved tick");
    M11_GameView_Shutdown(&view);

    fill_dm2_launch_spec(&spec, data_dir);
    spec.savePath = save_path;
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec),
                "M11 DM2 saved SKSave.dat inventory resume succeeds");
    expect_true(M11_GameView_GetDm2InventoryObject(
                    &view, 0, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                "M11 DM2 saved SKSave.dat restores slot ObjectID into view state");
    expect_true(M11_GameView_GetDm2InventoryObject(
                    &view, 1, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                "M11 DM2 saved SKSave.dat restores champion 1 slot ObjectID into view state");
    expect_true(M11_GameView_GetDm2LeaderHandObject(&view) ==
                    dm2_db_make_handle(10, 0x0033),
                "M11 DM2 resumes the unchanged source leader-hand ObjectID into view state");
    expect_true(dm2_v1_runtime_get_champion_inventory_object(
                    0, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                "M11 DM2 saved SKSave.dat restores slot ObjectID into runtime");
    expect_true(dm2_v1_runtime_get_champion_inventory_object(
                    1, CHAMPION_SLOT_HEAD) == loadable_icon_handle,
                "M11 DM2 saved SKSave.dat restores champion 1 slot ObjectID into runtime");
    expect_true(dm2_v1_runtime_get_leader_hand_object() ==
                    dm2_db_make_handle(10, 0x0033),
                "M11 DM2 resumes the unchanged source leader-hand ObjectID into runtime");
    M11_GameView_Shutdown(&view);

    resume_session.game_tick = 70;
    resume_session.party_x = 31;
    resume_session.party_y = 9;
    resume_session.party_dir = 3;
    resume_session.party_level = 2;
    resume_session.outdoor_mode = 0;
    resume_session.time_of_day_minutes = 450;
    resume_session.rain_intensity = 0;
    expect_true(write_fixture_d2rs_last_session(save_root, "M11 Last",
                                                 &resume_session),
                "wrote DM2 SKSave.dat last-session fixture");
    snprintf(save_path, sizeof(save_path), "%s%sSKSave.dat",
             save_root, TEST_PATH_SEP);

    fill_dm2_launch_spec(&spec, data_dir);
    spec.savePath = save_path;
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec),
                "M11 DM2 SKSave.dat resume succeeds");
    expect_true(view.lastOutcome[0] == '\0',
                "M11 DM2 SKSave.dat resume keeps host status silent");
    expect_true(view.dm2State.party_x == 31 &&
                view.dm2State.party_y == 9 &&
                view.dm2State.party_dir == 3,
                "M11 DM2 SKSave.dat mirrors saved party pose");
    expect_true(view.dm2State.tick_count == 70,
                "M11 DM2 SKSave.dat mirrors saved game tick");
    world = (DM2_V1_GameState*)view.dm2World;
    expect_true(world && world->current_level == 2 && world->outdoor == 0,
                "DM2 world SKSave.dat resume applies saved level");
    M11_GameView_Shutdown(&view);

#endif
    {
        DM2_GameStateBlock original_gs;
        DM2_ChampionRecord original_champ;
        DM2_MinionTable original_minions;

        memset(&original_gs, 0, sizeof(original_gs));
        original_gs.dwGameTick = 84u;
        original_gs.dwRandomSeed = 0x1234u;
        original_gs.wChampionsCount = 1u;
        original_gs.wPlayerPosX = 19u;
        original_gs.wPlayerPosY = 7u;
        original_gs.wPlayerDir = 1u;
        original_gs.wPlayerMap = 3u;
        original_gs.wChampionLeader = 0u;
        original_gs.bRainStrength = 20u;

        memset(&original_champ, 0, sizeof(original_champ));
        memcpy(original_champ.first_name, "TORHAM", 6);
        original_champ.absolute_direction = original_gs.wPlayerDir;
        original_champ.squad_position = 0;
        original_champ.cur_hp = 88;
        original_champ.max_hp = 99;
        original_champ.stamina = 66;
        original_champ.mana = 22;
        original_champ.inventory[0] = dm2_db_make_handle(4, 0x0012);
        original_champ.inventory[1] = dm2_db_make_handle(5, 0x0034);
        memset(&original_minions, 0, sizeof(original_minions));
        original_minions.count = 1u;
        original_minions.entries[0].object_id =
            dm2_db_make_handle(6, 0x0022);
        original_minions.entries[0].owner_champion = 0u;

        expect_true(write_original_resume_slot(save_root,
                                               4,
                                               "M11 Original",
                                               &original_gs,
                                               &original_champ,
                                               &original_minions),
                    "wrote DM2 SKSave04.dat SUPPRESS resume fixture");
        snprintf(save_path, sizeof(save_path), "%s%sSKSave04.dat",
                 save_root, TEST_PATH_SEP);

        fill_dm2_launch_spec(&spec, data_dir);
        spec.savePath = save_path;
        M11_GameView_Init(&view);
        expect_true(M11_GameView_Start(&view, &spec) == 0,
                    "M11 DM2 rejects the D2RS SUPPRESS fixture as a resume");
        expect_true(strstr(view.lastOutcome, "DM2 RESUME FAILED") == NULL,
                    "M11 DM2 keeps the D2RS resume blocker text unbound");
        expect_true(view.active == 0,
                    "D2RS rejection leaves no synthetic DM2 runtime active");
        M11_GameView_Shutdown(&view);
    }

    fill_dm2_launch_spec(&spec, data_dir);
    spec.savePath = save_root;
    M11_GameView_Init(&view);
    expect_true(M11_GameView_Start(&view, &spec) == 0,
                "M11 DM2 rejects invalid savePath shape");
    expect_true(strstr(view.lastOutcome, "DM2 RESUME PATH INVALID") == NULL,
                "M11 DM2 keeps invalid-save-path text unbound");
    expect_true(view.active == 0,
                "M11 DM2 invalid savePath leaves view inactive");
    M11_GameView_Shutdown(&view);
    remove_temp_save_root(save_root);

    {
        M11_GameViewState commit_view;
        DM2_V1_BootProfile *commit_profile = NULL;
        const DM2_V1_GameLoadRuntimeSessionCandidate *commit_candidate = NULL;
        uint16_t commit_party_count = 0u;
        int commit_x = -1;
        int commit_y = -1;
        int commit_map = -1;
        uint8_t commit_dir = 0u;
        uint8_t commit_framebuffer[320 * 200];
        int damage_icon_active_matches = -1;
        int damage_icon_active_total = 0;
        uint8_t damage_digit_foreground = 0;
        DM2_V1_ProceedTimersReceipt commit_tick_receipt;
        DM2_V1_BootRuntimeRenderReceipt commit_render_receipt;
        DM2_V1_ViewportM11FrameReceipt commit_frame_receipt;
        DM2_V1_SourceTimer destroy_door_timer;
        DM2_V1_SourceTimer record_flag_timer;
        int record_flag_map = -1;
        uint16_t record_flag_record = 0u;
        DM2_V1_SourceTimer door_step_timer;
        DM2_V1_SourceTimer process_0c_timer;
        DM2_V1_SourceTimer resurrection_timer;
        DM2_V1_SourceTimer resurrection_altar_rejected_timer;
        int door_map = -1;
        int door_x = -1;
        int door_y = -1;
        uint16_t door_record = 0u;
        int16_t process_0c_timeridx = 0;
        uint16_t process_0c_flags = 0u;
        int16_t process_0c_hp = 0;
        DM2_V1_RuntimeSourceHeroStateReceipt resurrection_before;
        DM2_V1_RuntimeSourceHeroStateReceipt resurrection_after;
        DM2_V1_RuntimeSourceHeroStateReceipt item_timer_before;
        DM2_V1_RuntimeSourceHeroStateReceipt item_timer_after;
        int altar_fixture_x = -1;
        int altar_fixture_y = -1;
        int altar_fixture_first = -1;
        int altar_fixture_ready = 0;
        int cloud_fixture_x = -1;
        int cloud_fixture_y = -1;
        int item_timer_fixture_ready = 0;
        uint16_t item_timer_record = 0xffffu;
        uint16_t item_timer_itemtype = 0u;
        uint16_t item_timer_db = 0u;
        DM2_V1_SourceTimer tick_generator_timer;
        int tick_generator_fixture_ready = 0;
        DM2_V1_SourceTimer ench_power_timer;
        DM2_V1_RuntimeSourceHeroStateReceipt ench_power_before;
        DM2_V1_RuntimeSourceHeroStateReceipt ench_power_after;
        DM2_V1_SourceTimer poison_timer;
        DM2_V1_RuntimeSourceHeroStateReceipt poison_before;
        DM2_V1_RuntimeSourceHeroStateReceipt poison_after;
        int poison_actor = 0;
        int16_t poison_damage_slot = -1;
        DM2_V1_SourceTimer ench_flag_timer;
        DM2_V1_RuntimeSourceHeroStateReceipt ench_flag_after;
        DM2_V1_SourceTimer light_timer;
        DM2_V1_SourceTimer ornate_animator_timer;
        uint16_t ornate_animator_record = 0xffffu;
        uint16_t ornate_animator_length = 0u;
        int ornate_animator_fixture_ready = 0;
        DM2_V1_SourceTimer ornate_noise_timer;
        int ornate_noise_x = -1;
        int ornate_noise_y = -1;
        uint8_t ornate_noise_mode = 0u;
        uint16_t ornate_noise_record = 0xffffu;
        uint16_t ornate_noise_length = 0u;
        int ornate_noise_fixture_ready = 0;

        fill_dm2_launch_spec(&spec, data_dir);
        spec.savePath = NULL;
        M11_GameView_Init(&commit_view);
        expect_true(M11_GameView_Start(&commit_view, &spec) == 1,
                    "DM2 starts a fresh profile for the source GAME_LOAD commit gate");
        commit_profile = (DM2_V1_BootProfile *)commit_view.dm2BootProfile;
        /* This transaction probe deliberately keeps the new profile at the
         * source title boundary while it mutates a private candidate to
         * exercise atomic rejection and timer ownership.  The public 0xD7
         * pointer route commits immediately; it is covered separately from
         * this pre-commit ownership fixture. */
        expect_true(commit_profile &&
                        commit_view.dm2State.startup_menu_active == 1 &&
                        commit_view.dm2State.level_loaded == 0,
                    "DM2 fresh profile reaches the source GAME_LOAD preparation boundary");
        if (commit_profile) {
            commit_candidate = (const DM2_V1_GameLoadRuntimeSessionCandidate *)
                dm2_v1_boot_new_game_runtime_candidate_readonly(commit_profile);
            if (!commit_candidate)
                expect_true(dm2_v1_boot_prepare_new_game_world(commit_profile) == 1,
                            "DM2 materializes a complete private candidate for commit");
            commit_candidate = (const DM2_V1_GameLoadRuntimeSessionCandidate *)
                dm2_v1_boot_new_game_runtime_candidate_readonly(commit_profile);
            if (commit_candidate) {
                commit_party_count = (uint16_t)commit_candidate->party.heros_in_party;
                commit_map = commit_candidate->source_party_map;
                commit_x = commit_candidate->source_party_x;
                commit_y = commit_candidate->source_party_y;
                commit_dir = commit_candidate->source_party_direction;
                {
                    DM2_V1_GameLoadRuntimeSessionCandidate *fixture =
                        (DM2_V1_GameLoadRuntimeSessionCandidate *)
                            (uintptr_t)commit_candidate;
                    for (int item_hero = 0;
                         item_hero < fixture->party.heros_in_party &&
                         !item_timer_fixture_ready; ++item_hero) {
                        for (int item_slot = 0; item_slot < DM2_NUM_ITEMS;
                             ++item_slot) {
                            uint16_t source_item =
                                (uint16_t)fixture->party.hero[item_hero].item[item_slot];
                            uint16_t db = (uint16_t)((source_item >> 10) & 0x0fu);
                            uint16_t destination;
                            const uint8_t *source_bytes;
                            uint8_t *destination_bytes;
                            if (source_item == 0xffffu || source_item == 0xfffeu ||
                                (db != 5u && db != 6u && db != 10u) ||
                                fixture->record_pools.pools[db].record_count == 0 ||
                                fixture->record_pools.pools[db].record_size == 0)
                                continue;
                            source_bytes = dm2_v1_record_pool_address(
                                &fixture->record_pools, (int16_t)source_item);
                            destination = (uint16_t)(db << 10);
                            destination_bytes = dm2_v1_record_pool_address_mut(
                                &fixture->record_pools, (int16_t)destination);
                            if (!source_bytes || !destination_bytes)
                                continue;
                            item_timer_itemtype = db == 5u || db == 6u || db == 10u
                                ? (uint16_t)(dm2_test_read_le16(source_bytes + 2) & 0x7fu)
                                : 0u;
                            memcpy(destination_bytes, source_bytes,
                                   fixture->record_pools.pools[db].record_size);
                            fixture->party.hero[0].item[0] = (int16_t)destination;
                            item_timer_record = destination;
                            item_timer_db = db;
                            item_timer_fixture_ready = 1;
                            break;
                        }
                    }
                    if (!item_timer_fixture_ready) {
                        puts("skip: selected real new-game party has no DB5/DB6/DB10 item root for PROCESS_TIMER_0E");
                    }
                    /* Source-shaped poison timer fixture: preserve the
                     * selected hero and all other source bytes, but seed one
                     * authenticated c_hero poison counter for a positive
                     * post-commit 0x4B wound/requeue assertion. */
                    if (fixture->source_next_champion_number <= 0)
                        fixture->source_next_champion_number = 2;
                    poison_actor = fixture->source_next_champion_number == 1 &&
                        fixture->party.heros_in_party > 1 ? 1 : 0;
                    fixture->source_hero_ench_countdown = 1u;
                    fixture->source_hero_ench_target = (int16_t)(poison_actor + 1);
                    fixture->party.hero[poison_actor].poisoned = 1;
                    fixture->party.hero[poison_actor].poison = 64;
                    fixture->party.hero[poison_actor].damagesuffered = 0;
                    memset(&tick_generator_timer, 0, sizeof(tick_generator_timer));
                    {
                        const uint16_t generator_word = (uint16_t)((3u << 10) | 2u);
                        uint8_t *generator = dm2_v1_record_pool_address_mut(
                            &fixture->record_pools, (int16_t)generator_word);
                        if (generator) {
                            /* Source-shaped DB3 fixture: subtype 0x1e,
                             * period 1, control bit 2 set.  Coordinates and
                             * direction remain the real record's w6 bytes. */
                            generator[2] = 0x9eu;
                            generator[3] = 0x00u;
                            generator[4] = 0x04u;
                            generator[5] = 0x00u;
                            tick_generator_timer.type = DM2_V1_TIMER_TICK_GENERATOR;
                            tick_generator_timer.value_a = (int16_t)generator_word;
                            tick_generator_timer.value_b = 1;
                            tick_generator_fixture_ready = 1;
                        }
                    }
                    expect_true(tick_generator_fixture_ready,
                                "DM2 retains a source tick-generator timer for the committed runtime");
                    {
                        uint8_t *ornate = dm2_v1_record_pool_address_mut(
                            &fixture->record_pools, (int16_t)(3u << 10));
                        uint8_t *noise_ornate = dm2_v1_record_pool_address_mut(
                            &fixture->record_pools, (int16_t)((3u << 10) | 1u));
                        int ornate_index = -1;
                        if (ornate && noise_ornate &&
                            fixture->record_pools.pools[3].record_size >= 6) {
                            for (int ox = 0; ox < fixture->dungeon.level_widths[commit_map] &&
                                 !ornate_noise_fixture_ready; ++ox) {
                                for (int oy = 0; oy < fixture->dungeon.level_heights[commit_map];
                                     ++oy) {
                                    int raw_tile = dm2_v1_dungeon_get_tile_raw(
                                        &fixture->dungeon, commit_map, ox, oy);
                                    int wall = raw_tile >= 0 && ((raw_tile >> 5) & 7) == 0;
                                    int category = wall ? 0x09 : 0x0a;
                                    int count = wall
                                        ? fixture->local_level_graphics.wall_count
                                        : fixture->local_level_graphics.floor_count;
                                    const uint8_t *gfx = wall
                                        ? fixture->local_level_graphics.wall_gfx
                                        : fixture->local_level_graphics.floor_gfx;
                                    for (int oi = 0; oi < count; ++oi) {
                                        DM2_V1_GetOrnateAnimLenReceipt anim;
                                        if (dm2_v1_get_ornate_anim_len_receipt(
                                                fixture->asset_loader, category, gfx[oi],
                                                0, &anim) && anim.accepted && anim.length > 0) {
                                            ornate_index = oi + 1;
                                            ornate_animator_length = anim.length;
                                            ornate_noise_x = ox;
                                            ornate_noise_y = oy;
                                            ornate_noise_mode = (uint8_t)(wall ? 1u : 0u);
                                            ornate_noise_length = anim.length;
                                            ornate_noise_fixture_ready = 1;
                                            break;
                                        }
                                    }
                                    if (ornate_noise_fixture_ready) break;
                                }
                            }
                        }
                        if (ornate && noise_ornate && ornate_index > 0) {
                            ornate[2] = 0x01u;
                            ornate[3] = 0u;
                            ornate[4] = 0x03u;
                            ornate[5] = (uint8_t)(ornate_index << 4);
                            noise_ornate[2] = 0x01u;
                            noise_ornate[3] = 0u;
                            noise_ornate[4] = 0x03u;
                            noise_ornate[5] = (uint8_t)(ornate_index << 4);
                            ornate_animator_record = (uint16_t)(3u << 10);
                            ornate_noise_record = (uint16_t)((3u << 10) | 1u);
                            ornate_animator_fixture_ready = 1;
                        }
                    }
                    expect_true(ornate_animator_fixture_ready,
                                "DM2 installs a real source DB3 ornament for runtime 0x55");
                    expect_true(ornate_noise_fixture_ready,
                                "DM2 selects a real source map cell for runtime 0x5A");
                    uint8_t *altar = dm2_v1_record_pool_address_mut(
                        &fixture->record_pools, (int16_t)((10 << 10) | 1));
                    for (int fx = 0; fx < fixture->dungeon.level_widths[commit_map] &&
                         !altar_fixture_ready; ++fx) {
                        for (int fy = 0; fy < fixture->dungeon.level_heights[commit_map]; ++fy) {
                            int head = dm2_v1_dungeon_get_first_thing(
                                &fixture->dungeon, commit_map, fx, fy);
                            if (head >= 0 && head != ((10 << 10) | 1) && altar) {
                                altar_fixture_x = fx;
                                altar_fixture_y = fy;
                                altar_fixture_first = head;
                                altar[0] = (uint8_t)head;
                                altar[1] = (uint8_t)((uint16_t)head >> 8);
                                altar[2] = 0u;
                                altar[3] = 0u;
                                altar_fixture_ready =
                                    dm2_v1_dungeon_set_first_thing(
                                        &fixture->dungeon, commit_map, fx, fy,
                                        (uint16_t)(10 << 10)) == 0;
                                if (altar_fixture_ready) break;
                            }
                        }
                    }
                }
            }
            if (commit_candidate) {
                DM2_V1_GameLoadRuntimeSessionCandidate *tampered_candidate =
                    (DM2_V1_GameLoadRuntimeSessionCandidate *)(uintptr_t)
                        commit_candidate;
                const uint32_t source_hash =
                    tampered_candidate->source_transaction_hash;
                tampered_candidate->source_transaction_hash ^= 1u;
                expect_true(dm2_v1_runtime_commit_source_game_load(
                                commit_profile) == 0 &&
                                commit_profile->game_load_runtime_session_candidate ==
                                    tampered_candidate &&
                                !commit_profile->source_game_load_session_ready,
                            "DM2 rejects a tampered GAME_LOAD transaction atomically");
                tampered_candidate->source_transaction_hash = source_hash;
            }
            expect_true(commit_candidate && commit_party_count > 0u &&
                            dm2_v1_runtime_commit_source_game_load(commit_profile) == 1 &&
                            commit_profile->source_game_load_session_ready == 1 &&
                            dm2_v1_runtime_get_party_x() == commit_x &&
                            dm2_v1_runtime_get_party_y() == commit_y &&
                            dm2_v1_runtime_get_party_dir() == commit_dir,
                        "DM2 commits the source GAME_LOAD party/map into runtime only after complete owner admission");
            memset(&commit_tick_receipt, 0, sizeof(commit_tick_receipt));
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_get_tick_count() == 1 &&
                            dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.valid &&
                            commit_tick_receipt.game_tick == 1u,
                        "DM2 advances the first source-ordered runtime tick after GAME_LOAD commit");
            {
                DM2_V1_SourceTimer summon_runtime_timer;
                memset(&summon_runtime_timer, 0, sizeof(summon_runtime_timer));
                summon_runtime_timer.ticks_and_map = 2u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                summon_runtime_timer.type = DM2_V1_TIMER_ALLOC_NEW_CREATURE;
                summon_runtime_timer.value_a = (int16_t)(
                    (uint8_t)commit_x | ((uint16_t)(uint8_t)commit_y << 8));
                summon_runtime_timer.value_b = 1;
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &summon_runtime_timer, 0u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits a source-shaped runtime ALLOC_NEW_CREATURE timer for the fail-closed gate");
                dm2_v1_runtime_tick();
                memset(&commit_tick_receipt, 0, sizeof(commit_tick_receipt));
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_ALLOC_NEW_CREATURE] > 0 &&
                                commit_tick_receipt.handler_rejected_count > 0 &&
                                commit_tick_receipt.fail_closed_count == 0,
                            "DM2 rejects runtime ALLOC_NEW_CREATURE when its transferred AI/GDAT owner is absent");
            }
            {
                const DM2_V1_GameLoadCaiiMapCandidate *runtime_cross_probe = NULL;
                int runtime_cross_map = -1;
                int runtime_cross_x = -1;
                int runtime_cross_y = -1;
                int runtime_cross_available = 0;
                if (commit_candidate) {
                    for (int probe_index = 0;
                         profile_new_game_owner &&
                         probe_index < profile_new_game_owner->caii_map_receipt.candidate_count &&
                         !runtime_cross_probe; ++probe_index) {
                        const DM2_V1_GameLoadCaiiMapCandidate *probe =
                            &profile_new_game_owner->caii_map_candidates[probe_index];
                        const uint8_t *record = dm2_v1_record_pool_address(
                            &profile_new_game_owner->record_pools, probe->record_handle);
                        if (probe->static_ai ||
                            !record || record[5] == 0xffu)
                            continue;
                        for (int destination_map = 0;
                             destination_map < profile_new_game_owner->dungeon.level_count &&
                             !runtime_cross_probe; ++destination_map) {
                            if (destination_map == probe->map) continue;
                            for (int dx = 0;
                                 dx < profile_new_game_owner->dungeon.level_widths[destination_map] &&
                                 !runtime_cross_probe; ++dx) {
                                for (int dy = 0;
                                     dy < profile_new_game_owner->dungeon.level_heights[destination_map];
                                    ++dy) {
                                    int tile_class = dm2_v1_dungeon_get_square_type(
                                        &profile_new_game_owner->dungeon, destination_map, dx, dy);
                                    int square = tile_class < 0 ? -1 :
                                        dm2_v1_viewport_g1_tile_class_to_square_type(
                                            (uint8_t)tile_class);
                                    if ((square == DM2_SQUARE_FLOOR ||
                                         square == DM2_SQUARE_FLOOR_ORNATE) &&
                                        dm2_v1_dungeon_get_first_thing(
                                            &profile_new_game_owner->dungeon, destination_map,
                                            dx, dy) == DM2_V1_RECORD_HANDLE_END &&
                                        dm2_v1_get_creature_at(
                                            &profile_new_game_owner->record_pools,
                                            &profile_new_game_owner->dungeon, destination_map,
                                            dx, dy) == DM2_V1_RECORD_HANDLE_NULL) {
                                        runtime_cross_probe = probe;
                                        runtime_cross_map = destination_map;
                                        runtime_cross_x = dx;
                                        runtime_cross_y = dy;
                                    }
                                }
                            }
                        }
                    }
                }
                if (runtime_cross_probe) {
                    DM2_V1_SourceTimer cross_timer;
                    memset(&cross_timer, 0, sizeof(cross_timer));
                    cross_timer.ticks_and_map = 4u |
                        ((uint32_t)(uint8_t)runtime_cross_map << 24);
                    cross_timer.type = DM2_V1_TIMER_PROCESS_3C;
                    cross_timer.value_a = (int16_t)((uint8_t)runtime_cross_x |
                        ((uint16_t)(uint8_t)runtime_cross_y << 8));
                    cross_timer.value_b = runtime_cross_probe->record_handle;
                    runtime_cross_available =
                        dm2_v1_runtime_enqueue_source_timer(&cross_timer, 0u) ==
                        DM2_V1_SOURCE_TIMER_OK;
                    if (runtime_cross_available)
                        dm2_v1_runtime_tick();
                    memset(&commit_tick_receipt, 0, sizeof(commit_tick_receipt));
                    (void)dm2_v1_runtime_last_proceed_timers_receipt(
                        &commit_tick_receipt);
                }
                expect_true(!runtime_cross_probe ||
                                (runtime_cross_available &&
                                 commit_tick_receipt.type_tally[
                                     DM2_V1_TIMER_PROCESS_3C] > 0 &&
                                 commit_tick_receipt.fail_closed_count == 0 &&
                                 dm2_v1_dungeon_get_first_thing(
                                     (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                                     runtime_cross_map, runtime_cross_x,
                                     runtime_cross_y) ==
                                     runtime_cross_probe->record_handle &&
                                 dm2_v1_dungeon_get_first_thing(
                                     (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                                     runtime_cross_probe->map,
                                     runtime_cross_probe->x,
                                     runtime_cross_probe->y) ==
                                     DM2_V1_RECORD_HANDLE_END),
                            "DM2 runtime PROCESS_TIMER_3D admits the mirror-verified cross-map DB4 owner");
            }
            {
                DM2_V1_SourceTimer party_summon_timer;
                memset(&party_summon_timer, 0, sizeof(party_summon_timer));
                party_summon_timer.ticks_and_map = 3u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                party_summon_timer.type = DM2_V1_TIMER_ALLOC_NEW_CREATURE;
                party_summon_timer.value_a = (int16_t)(
                    (uint8_t)dm2_v1_runtime_get_party_x() |
                    ((uint16_t)(uint8_t)dm2_v1_runtime_get_party_y() << 8));
                party_summon_timer.value_b = 1;
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &party_summon_timer, 0u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits a source-shaped runtime summon at the party cell for collision testing");
                dm2_v1_runtime_tick();
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_ALLOC_NEW_CREATURE] > 0 &&
                                commit_tick_receipt.handler_rejected_count > 0 &&
                                commit_tick_receipt.fail_closed_count == 0,
                            "DM2 rejects runtime ALLOC_NEW_CREATURE on party collision before mutation");
            }
            {
                DM2_V1_SourceTimer party_rotate_timer;
                memset(&party_rotate_timer, 0, sizeof(party_rotate_timer));
                party_rotate_timer.ticks_and_map = 3u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                party_rotate_timer.type = DM2_V1_TIMER_MOVE_RECORD_ROTATE;
                party_rotate_timer.value_a = (int16_t)(
                    ((uint16_t)commit_x & 0x1fu) |
                    (((uint16_t)commit_y & 0x1fu) << 5) |
                    (2u << 10));
                party_rotate_timer.value_b = (int16_t)0xffff;
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &party_rotate_timer, 0u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits a source-shaped runtime MOVE_RECORD_ROTATE timer for the party-owner gate");
                dm2_v1_runtime_tick();
                (void)dm2_v1_runtime_last_proceed_timers_receipt(
                    &commit_tick_receipt);
            expect_true(commit_tick_receipt.valid &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_MOVE_RECORD_ROTATE] > 0 &&
                                commit_tick_receipt.fail_closed_count == 0 &&
                                dm2_v1_runtime_get_party_x() == commit_x &&
                                dm2_v1_runtime_get_party_y() == commit_y &&
                                dm2_v1_runtime_get_party_dir() == 2,
                            "DM2 executes source-packed same-map MOVE_RECORD_ROTATE through the party sentinel owner");
            }
            {
                DM2_V1_SourceTimer party_moverec_timer;
                memset(&party_moverec_timer, 0, sizeof(party_moverec_timer));
                party_moverec_timer.ticks_and_map = 4u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                party_moverec_timer.type = DM2_V1_TIMER_PROCESS_3D;
                party_moverec_timer.value_a = (int16_t)(
                    (uint8_t)commit_x | ((uint16_t)(uint8_t)commit_y << 8));
                party_moverec_timer.value_b = (int16_t)0xffff;
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &party_moverec_timer, 0u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits a source-shaped PROCESS_TIMER_3D party sentinel");
                dm2_v1_runtime_tick();
                (void)dm2_v1_runtime_last_proceed_timers_receipt(
                    &commit_tick_receipt);
                expect_true(commit_tick_receipt.valid &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_PROCESS_3D] > 0 &&
                                commit_tick_receipt.fail_closed_count == 0 &&
                                dm2_v1_runtime_get_party_x() == commit_x &&
                                dm2_v1_runtime_get_party_y() == commit_y &&
                                dm2_v1_runtime_get_party_dir() == 2,
                            "DM2 executes same-map PROCESS_TIMER_3D through the party sentinel owner");
            }
            memset(&destroy_door_timer, 0, sizeof(destroy_door_timer));
            destroy_door_timer.ticks_and_map = 2u |
                ((uint32_t)(uint8_t)commit_map << 24);
            destroy_door_timer.type = DM2_V1_TIMER_DESTROY_DOOR;
            destroy_door_timer.value_a = (int16_t)(
                (uint8_t)commit_x | ((uint16_t)(uint8_t)commit_y << 8));
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &destroy_door_timer, 0u) ==
                            DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits a source-owned DESTROY_DOOR timer after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            (void)dm2_v1_runtime_last_proceed_timers_receipt(&commit_tick_receipt);
            (void)dm2_v1_runtime_get_source_hero_state(
                (uint8_t)poison_actor, &poison_after);
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_DESTROY_DOOR] > 0 &&
                            dm2_v1_dungeon_get_tile_raw(
                                (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                                commit_map, commit_x, commit_y) >= 0 &&
                            (dm2_v1_dungeon_get_tile_raw(
                                (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                                commit_map, commit_x, commit_y) & 7) == 5,
                        "DM2 applies DESTROY_DOOR to the timer-owned map cell in source order");
            memset(&ornate_animator_timer, 0, sizeof(ornate_animator_timer));
            ornate_animator_timer.ticks_and_map =
                (dm2_v1_runtime_get_tick_count() &
                 DM2_V1_SOURCE_TIMER_TICK_MASK) |
                ((uint32_t)(uint8_t)commit_map << 24);
            ornate_animator_timer.type = DM2_V1_TIMER_ORNATE_ANIMATOR;
            ornate_animator_timer.value_a = (int16_t)ornate_animator_record;
            ornate_animator_timer.value_b = ornate_noise_mode;
            expect_true(ornate_animator_fixture_ready &&
                            dm2_v1_runtime_enqueue_source_timer(
                                &ornate_animator_timer, 2u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits a source-owned ORNATE_ANIMATOR timer after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_ORNATE_ANIMATOR] > 0 &&
                            commit_tick_receipt.fail_closed_count == 0,
                        "DM2 dispatches an active ORNATE_ANIMATOR after runtime commit");
            if (ornate_animator_length > 1u) {
                int continuation_seen = 0;
                for (uint16_t animator_step = 0u;
                     animator_step < (uint16_t)(ornate_animator_length + 4u) &&
                     !continuation_seen; ++animator_step) {
                    dm2_v1_runtime_tick();
                    {
                        const int got_receipt =
                            dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt);
                        if (got_receipt == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_ORNATE_ANIMATOR] > 0)
                            continuation_seen = 1;
                    }
                }
                expect_true(continuation_seen,
                            "DM2 processes the source +1 ORNATE_ANIMATOR continuation");
            } else {
                puts("PASS: authentic one-frame ORNATE_ANIMATOR ends without a continuation");
            }
            memset(&ornate_noise_timer, 0, sizeof(ornate_noise_timer));
            ornate_noise_timer.ticks_and_map = 5u |
                ((uint32_t)(uint8_t)commit_map << 24);
            ornate_noise_timer.type = DM2_V1_TIMER_ORNATE_NOISE;
            ornate_noise_timer.value_a = (int16_t)(
                (uint8_t)ornate_noise_x |
                ((uint16_t)(uint8_t)ornate_noise_y << 8));
            ornate_noise_timer.value_b = (int16_t)ornate_noise_record;
            expect_true(ornate_noise_fixture_ready &&
                            dm2_v1_runtime_enqueue_source_timer(
                                &ornate_noise_timer, 3u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits a source-owned ORNATE_NOISE timer after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_ORNATE_NOISE] > 0 &&
                            commit_tick_receipt.dispatched_count > 0 &&
                            commit_tick_receipt.handler_rejected_count == 0 &&
                            commit_tick_receipt.fail_closed_count == 0,
                        "DM2 processes an active ORNATE_NOISE after runtime commit");
            int ornate_noise_continuation_seen = 0;
            for (uint16_t noise_step = 1u;
                 noise_step <= ornate_noise_length;
                 ++noise_step) {
                dm2_v1_runtime_tick();
                if (dm2_v1_runtime_last_proceed_timers_receipt(
                        &commit_tick_receipt) == 1) {
                    if (commit_tick_receipt.type_tally[DM2_V1_TIMER_ORNATE_NOISE] > 0)
                        ornate_noise_continuation_seen = 1;
                }
            }
            expect_true(ornate_noise_continuation_seen,
                        "DM2 processes the source ORNATE_NOISE continuation");
            expect_true(dm2_test_find_source_record(
                            (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                            &record_flag_map, &record_flag_record),
                        "DM2 finds an authenticated record for the runtime flag-timer regression");
            memset(&record_flag_timer, 0, sizeof(record_flag_timer));
            record_flag_timer.ticks_and_map = 3u |
                ((uint32_t)(uint8_t)record_flag_map << 24);
            record_flag_timer.type = DM2_V1_TIMER_5C_RECORD_SET;
            record_flag_timer.value_a = (int16_t)record_flag_record;
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &record_flag_timer, 1u) ==
                            DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits a source-owned record-flag timer after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            {
                int record_type = -1;
                int record_size = 0;
                const uint8_t *record = dm2_v1_dungeon_get_thing_record(
                    (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                    record_flag_record, &record_type, NULL, &record_size);
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_5C_RECORD_SET] > 0 &&
                                record && record_size >= 3 &&
                                (record[2] & 0x01u) != 0u,
                            "DM2 applies the source 0x5C record flag in runtime timer order");
            }
            expect_true(dm2_test_find_source_door(
                            (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                            &door_map, &door_x, &door_y, &door_record),
                        "DM2 finds an authenticated direct DB0 door for STEP_DOOR");
            memset(&door_step_timer, 0, sizeof(door_step_timer));
            door_step_timer.ticks_and_map = 4u |
                ((uint32_t)(uint8_t)door_map << 24);
            door_step_timer.type = DM2_V1_TIMER_STEP_DOOR;
            door_step_timer.actor = 0u;
            door_step_timer.value_a = (int16_t)(
                (uint8_t)door_x | ((uint16_t)(uint8_t)door_y << 8));
            door_step_timer.value_b = (int16_t)door_record;
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &door_step_timer, 2u) ==
                            DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits a source-owned STEP_DOOR timer after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_STEP_DOOR] > 0,
                        "DM2 dispatches STEP_DOOR through the source timer owner");
            expect_true(dm2_v1_runtime_get_source_hero_timer_state(
                            0u, &process_0c_timeridx, &process_0c_flags,
                            &process_0c_hp) == 1,
                        "DM2 exposes the committed source c_hero timer owner");
            memset(&process_0c_timer, 0, sizeof(process_0c_timer));
            process_0c_timer.ticks_and_map = 5u |
                ((uint32_t)(uint8_t)commit_map << 24);
            process_0c_timer.type = DM2_V1_TIMER_PROCESS_0C;
            process_0c_timer.actor = 0u;
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &process_0c_timer, 3u) ==
                            DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits a source-owned 0x0C timer after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            {
                int16_t timeridx_after = 0;
                uint16_t flags_after = 0u;
                int16_t hp_after = 0;
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_PROCESS_0C] > 0 &&
                                dm2_v1_runtime_get_source_hero_timer_state(
                                    0u, &timeridx_after, &flags_after,
                                    &hp_after) == 1 &&
                                timeridx_after == -1 &&
                                (hp_after == 0 || (flags_after & 0x0800u) != 0u),
                            "DM2 applies source 0x0C timeridx/heroflag semantics to c_hero");
            }
            if (item_timer_fixture_ready) {
                expect_true(dm2_v1_runtime_get_source_hero_state(
                                0u, &item_timer_before) == 1,
                            "DM2 exposes the real c_hero before PROCESS_TIMER_0E");
                memset(&process_0c_timer, 0, sizeof(process_0c_timer));
                process_0c_timer.ticks_and_map = 6u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                process_0c_timer.type = DM2_V1_TIMER_PROCESS_0E;
                process_0c_timer.actor = 0u;
                process_0c_timer.value_a = (int16_t)item_timer_db;
                process_0c_timer.value_b = (int16_t)item_timer_itemtype;
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &process_0c_timer, 6u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits PROCESS_TIMER_0E for a real source item root");
                dm2_v1_runtime_tick();
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_PROCESS_0E] > 0 &&
                                commit_tick_receipt.handler_rejected_count == 0 &&
                                dm2_v1_runtime_get_source_hero_state(
                                    0u, &item_timer_after) == 1 &&
                                item_timer_after.first_item ==
                                    (int16_t)item_timer_record,
                            "DM2 restores the real item record after source PROCESS_TIMER_0E");
            }
            expect_true(dm2_v1_runtime_get_source_hero_state(
                            0u, &resurrection_before) == 1 &&
                            resurrection_before.max_hp > 0,
                        "DM2 exposes the committed source c_hero for resurrection");
            memset(&resurrection_timer, 0, sizeof(resurrection_timer));
            resurrection_timer.ticks_and_map = 7u |
                ((uint32_t)(uint8_t)commit_map << 24);
            resurrection_timer.type = DM2_V1_TIMER_RESURRECTION;
            resurrection_timer.actor = 0u;
            resurrection_timer.value_b = 0;
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &resurrection_timer, 4u) ==
                            DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits source 0x0D resurrection phase zero after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_RESURRECTION] > 0 &&
                            dm2_v1_runtime_get_source_hero_state(
                                0u, &resurrection_after) == 1 &&
                            resurrection_after.max_hp ==
                                (resurrection_before.max_hp -
                                 resurrection_before.max_hp / 64 - 1 < 25
                                     ? 25
                                     : resurrection_before.max_hp -
                                           resurrection_before.max_hp / 64 - 1) &&
                            resurrection_after.cur_hp ==
                                resurrection_after.max_hp / 2 &&
                            resurrection_after.weight == 0 &&
                            resurrection_after.first_item == -1 &&
                            resurrection_after.ench_aura == 0 &&
                            resurrection_after.ench_power == 0 &&
                            (resurrection_after.heroflag & 0x4000u) != 0u,
                        "DM2 applies source 0x0D phase-zero resurrection semantics to c_hero");
            expect_true(altar_fixture_ready,
                        "DM2 installs a source-shaped DB10 altar fixture before runtime commit");
            if (altar_fixture_ready) {
                DM2_V1_DungeonData *runtime_dungeon =
                    (DM2_V1_DungeonData *)commit_profile->dungeon_data;
                uint8_t *runtime_altar = (uint8_t *)(uintptr_t)
                    dm2_v1_dungeon_get_thing_record(
                        runtime_dungeon, (uint16_t)((10 << 10) | 1), NULL, NULL, NULL);
                if (runtime_altar) {
                    runtime_altar[0] = (uint8_t)altar_fixture_first;
                    runtime_altar[1] =
                        (uint8_t)((uint16_t)altar_fixture_first >> 8);
                    runtime_altar[2] = 0u;
                    runtime_altar[3] = 0u;
                    expect_true(dm2_v1_dungeon_set_first_thing(
                                    runtime_dungeon, commit_map,
                                    altar_fixture_x, altar_fixture_y,
                                    (uint16_t)((10 << 10) | 1)) == 0,
                                "DM2 mirrors the source-shaped altar in the committed dungeon owner");
                }
                memset(&resurrection_timer, 0, sizeof(resurrection_timer));
                resurrection_timer.ticks_and_map = 8u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                resurrection_timer.type = DM2_V1_TIMER_RESURRECTION;
                resurrection_timer.actor = 0u;
                resurrection_timer.value_a = (int16_t)(
                    (uint8_t)altar_fixture_x |
                    ((uint16_t)(uint8_t)altar_fixture_y << 8));
                resurrection_timer.value_b = (int16_t)0x0100u;
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &resurrection_timer, 4u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits source 0x0D altar phase one after GAME_LOAD commit");
                expect_true(dm2_v1_runtime_get_source_hero_state(
                                0u, &resurrection_before) == 1,
                            "DM2 captures the hero before bone consumption");
                dm2_v1_runtime_tick();
                expect_true(dm2_v1_runtime_get_source_hero_state(
                                0u, &resurrection_after) == 1 &&
                                resurrection_after.max_hp ==
                                    (resurrection_before.max_hp -
                                     resurrection_before.max_hp / 64 - 1 < 25
                                         ? 25
                                         : resurrection_before.max_hp -
                                           resurrection_before.max_hp / 64 - 1),
                            "DM2 dispatches overdue phase-zero revival after consuming bones");
                {
                    const uint8_t *altar_after = dm2_v1_dungeon_get_thing_record(
                        (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                        (uint16_t)((10 << 10) | 1), NULL, NULL, NULL);
                    expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                    &commit_tick_receipt) == 1 &&
                                    commit_tick_receipt.type_tally[
                                        DM2_V1_TIMER_RESURRECTION] > 0 &&
                                    commit_tick_receipt.type_dispatched_tally[
                                        DM2_V1_TIMER_RESURRECTION] > 0 &&
                                    commit_tick_receipt.type_rejected_tally[
                                        DM2_V1_TIMER_RESURRECTION] == 0 &&
                                    dm2_v1_dungeon_get_first_thing(
                                        (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                                        commit_map, altar_fixture_x,
                                        altar_fixture_y) == altar_fixture_first &&
                                    altar_after && altar_after[0] == 0xffu &&
                                    altar_after[1] == 0xffu,
                                "DM2 cuts the source DB10 altar record atomically in runtime order");
                }
            }
                        expect_true(dm2_test_find_cloud_origin_cell(
                            (const DM2_V1_DungeonData *)commit_profile->dungeon_data,
                            commit_map, commit_x, commit_y,
                            &cloud_fixture_x, &cloud_fixture_y),
                        "DM2 finds a source-compatible no-DB3 cloud origin cell");
            expect_true(cloud_fixture_x == commit_x &&
                            cloud_fixture_y == commit_y,
                        "DM2 uses the authenticated party cell for the runtime cloud lifecycle witness");
            if (cloud_fixture_x >= 0) {
                memset(&resurrection_timer, 0, sizeof(resurrection_timer));
                resurrection_timer.ticks_and_map = 9u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                resurrection_timer.type = DM2_V1_TIMER_RESURRECTION;
                resurrection_timer.actor = 0u;
                resurrection_timer.value_a = (int16_t)(
                    (uint8_t)cloud_fixture_x |
                    ((uint16_t)(uint8_t)cloud_fixture_y << 8));
                resurrection_timer.value_b = (int16_t)0x02ffu;
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &resurrection_timer, 6u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits source 0x0D cloud phase two after GAME_LOAD commit");
                dm2_v1_runtime_tick();
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_RESURRECTION] > 0 &&
                                commit_tick_receipt.handler_rejected_count == 0,
                            "DM2 creates the source DB15 cloud and queues its 0x19 timer");
            }
            memset(&resurrection_altar_rejected_timer, 0,
                   sizeof(resurrection_altar_rejected_timer));
            resurrection_altar_rejected_timer.ticks_and_map = 10u |
                ((uint32_t)(uint8_t)commit_map << 24);
            resurrection_altar_rejected_timer.type = DM2_V1_TIMER_RESURRECTION;
            resurrection_altar_rejected_timer.actor = 0u;
            resurrection_altar_rejected_timer.value_a = (int16_t)0xffffu;
            resurrection_altar_rejected_timer.value_b = (int16_t)0x0100u;
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &resurrection_altar_rejected_timer, 5u) ==
                            DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits an altar-phase timer for source validation");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_RESURRECTION] > 0 &&
                            commit_tick_receipt.handler_rejected_count > 0,
                        "DM2 keeps invalid 0x0D altar lookup fail-closed in runtime");
            if (tick_generator_fixture_ready) {
                tick_generator_timer.ticks_and_map = 11u |
                    ((uint32_t)(uint8_t)commit_map << 24);
                expect_true(dm2_v1_runtime_enqueue_source_timer(
                                &tick_generator_timer, 7u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                            "DM2 admits the source tick-generator timer after GAME_LOAD commit");
                dm2_v1_runtime_tick();
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                                commit_tick_receipt.type_tally[
                                    DM2_V1_TIMER_TICK_GENERATOR] > 0 &&
                                commit_tick_receipt.type_dispatched_tally[
                                    DM2_V1_TIMER_TICK_GENERATOR] > 0 &&
                                commit_tick_receipt.type_rejected_tally[
                                    DM2_V1_TIMER_TICK_GENERATOR] == 0,
                            "DM2 continues the source tick generator atomically in runtime order");
            }
            memset(&ench_power_timer, 0, sizeof(ench_power_timer));
            ench_power_timer.ticks_and_map = 12u |
                ((uint32_t)(uint8_t)commit_map << 24);
            ench_power_timer.type = DM2_V1_TIMER_ENCH_POWER;
            ench_power_timer.actor = 0x01u;
            ench_power_timer.value_a = -1;
            expect_true(dm2_v1_runtime_get_source_hero_state(
                            0u, &ench_power_before) == 1 &&
                            dm2_v1_runtime_enqueue_source_timer(
                                &ench_power_timer, 8u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits source 0x48 ENCH_POWER after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_ENCH_POWER] > 0 &&
                            commit_tick_receipt.type_dispatched_tally[
                                DM2_V1_TIMER_ENCH_POWER] > 0 &&
                            commit_tick_receipt.type_rejected_tally[
                                DM2_V1_TIMER_ENCH_POWER] == 0 &&
                            dm2_v1_runtime_get_source_hero_state(
                                0u, &ench_power_after) == 1 &&
                            ench_power_after.ench_power ==
                                ench_power_before.ench_power + 1,
                        "DM2 applies source 0x48 ENCH_POWER to the committed c_hero");
            memset(&poison_timer, 0, sizeof(poison_timer));
            poison_timer.ticks_and_map = 13u |
                ((uint32_t)(uint8_t)commit_map << 24);
            poison_timer.type = DM2_V1_TIMER_POISON;
            poison_timer.actor = (uint8_t)poison_actor;
            poison_timer.value_a = 64;
            expect_true(dm2_v1_runtime_get_source_hero_state(
                            (uint8_t)poison_actor, &poison_before) == 1 &&
                            dm2_v1_runtime_enqueue_source_timer(
                                &poison_timer, 9u) ==
                                DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits source 0x4B POISON after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            {
                DM2_V1_SourceTimer damage_timer;
                uint16_t damage_source_slot = UINT16_MAX;
                int16_t damage_timeridx = -1;
                memset(&damage_timer, 0, sizeof(damage_timer));
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_POISON] > 0 &&
                            commit_tick_receipt.handler_rejected_count == 0 &&
                            dm2_v1_runtime_get_source_hero_state(
                                (uint8_t)poison_actor, &poison_after) == 1 &&
                            poison_after.cur_hp == poison_before.cur_hp - 1 &&
                            poison_after.damage_suffered == 1 &&
                            dm2_v1_runtime_get_source_hero_timer_state(
                                (uint8_t)poison_actor, &damage_timeridx,
                                NULL, NULL) == 1 &&
                            damage_timeridx >= 0 &&
                            dm2_v1_runtime_get_damage_timer(
                                (uint8_t)poison_actor,
                                &damage_source_slot, &damage_timer) == 1 &&
                            damage_source_slot == (uint16_t)damage_timeridx &&
                            damage_timer.actor == (uint8_t)poison_actor &&
                            (damage_timer.ticks_and_map &
                                DM2_V1_SOURCE_TIMER_TICK_MASK) ==
                                (uint32_t)dm2_v1_runtime_get_tick_count() + 5u &&
                            poison_after.heroflag ==
                                (uint16_t)(poison_before.heroflag | 0x2800u),
                        "DM2 applies poison pending damage to HP and schedules the source 0x0C indicator timer");
                poison_damage_slot = damage_timeridx;
            }
            {
                int matched = 0, total = 0;
                memset(commit_framebuffer, 0, sizeof(commit_framebuffer));
                memset(&commit_render_receipt, 0, sizeof(commit_render_receipt));
                expect_true(dm2_v1_boot_runtime_render_frame(
                                commit_profile, commit_framebuffer,
                                320, 320, 200, NULL, NULL,
                                &commit_render_receipt) == 1 &&
                            commit_render_receipt.render_result == 0 &&
                            dm2_test_damage_icon_matches(commit_profile,
                                commit_framebuffer, poison_actor,
                                &matched, &total) && total >= 8 &&
                            matched == total &&
                            dm2_test_damage_digit_one_matches(commit_profile,
                                commit_framebuffer, poison_actor,
                                &damage_digit_foreground),
                            "DM2 renders the mounted DOS damage icon and one-digit RAW7 number during the live 0x0C timer");
                damage_icon_active_matches = matched;
                damage_icon_active_total = total;
            }
            poison_timer.ticks_and_map = 14u |
                ((uint32_t)(uint8_t)commit_map << 24);
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &poison_timer, 12u) == DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits a second source poison wound before indicator expiry");
            memset(&ench_flag_timer, 0, sizeof(ench_flag_timer));
            ench_flag_timer.ticks_and_map = 14u |
                ((uint32_t)(uint8_t)commit_map << 24);
            ench_flag_timer.type = DM2_V1_TIMER_HERO_ENCH_FLAG;
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &ench_flag_timer, 10u) ==
                            DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits source 0x47 HERO_ENCH_FLAG after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_HERO_ENCH_FLAG] > 0 &&
                            commit_tick_receipt.handler_rejected_count == 0 &&
                            dm2_v1_runtime_get_source_hero_state(
                                (uint8_t)poison_actor, &ench_flag_after) == 1 &&
                            (ench_flag_after.heroflag & 0x4000u) != 0u,
                        "DM2 applies source 0x47 HERO_ENCH_FLAG to the committed c_hero");
            {
                DM2_V1_SourceTimer refreshed;
                uint16_t source_slot = UINT16_MAX;
                int16_t timeridx = -1;
                DM2_V1_RuntimeSourceHeroStateReceipt wounded;
                memset(&refreshed, 0, sizeof(refreshed));
                expect_true(poison_damage_slot >= 0 &&
                            dm2_v1_runtime_get_source_hero_state(
                                (uint8_t)poison_actor, &wounded) == 1 &&
                            wounded.cur_hp == poison_before.cur_hp - 2 &&
                            dm2_v1_runtime_get_source_hero_timer_state(
                                (uint8_t)poison_actor, &timeridx,
                                NULL, NULL) == 1 &&
                            timeridx == poison_damage_slot &&
                            dm2_v1_runtime_get_damage_timer(
                                (uint8_t)poison_actor, &source_slot,
                                &refreshed) == 1 &&
                            source_slot == (uint16_t)poison_damage_slot &&
                            (refreshed.ticks_and_map &
                                DM2_V1_SOURCE_TIMER_TICK_MASK) ==
                                (uint32_t)dm2_v1_runtime_get_tick_count() + 5u,
                        "DM2 refreshes the same source 0x0C slot after a second poison wound");
            }
            for (int cloud_tick = 0; cloud_tick < 1; ++cloud_tick)
                dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_PROCESS_CLOUD] > 0,
                        "DM2 advances the queued DB15 cloud through 0x19 source order");
            memset(&light_timer, 0, sizeof(light_timer));
            light_timer.ticks_and_map = 16u |
                ((uint32_t)(uint8_t)commit_map << 24);
            light_timer.type = DM2_V1_TIMER_LIGHT;
            light_timer.value_a = 1;
            expect_true(dm2_v1_runtime_enqueue_source_timer(
                            &light_timer, 11u) == DM2_V1_SOURCE_TIMER_OK,
                        "DM2 admits source 0x46 LIGHT after GAME_LOAD commit");
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                            &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_LIGHT] > 0 &&
                            commit_tick_receipt.type_dispatched_tally[
                                DM2_V1_TIMER_LIGHT] > 0 &&
                            commit_tick_receipt.type_rejected_tally[
                                DM2_V1_TIMER_LIGHT] == 0,
                        "DM2 advances source 0x46 LIGHT and owns its requeue");
            memset(commit_framebuffer, 0, sizeof(commit_framebuffer));
            memset(&commit_render_receipt, 0, sizeof(commit_render_receipt));
            memset(&commit_frame_receipt, 0, sizeof(commit_frame_receipt));
            expect_true(dm2_v1_boot_runtime_render_frame(
                            commit_profile, commit_framebuffer, 320, 320, 200,
                            NULL, NULL, &commit_render_receipt) == 1 &&
                            commit_render_receipt.render_result == 0 &&
                            dm2_v1_runtime_last_m11_frame_receipt(
                                &commit_frame_receipt) == 1 &&
                            commit_frame_receipt.valid &&
                            commit_frame_receipt.m11_consume_frame,
                        "DM2 produces the first source-owned runtime frame after the committed tick");
            dm2_v1_runtime_tick();
            dm2_v1_runtime_tick();
            expect_true(dm2_v1_runtime_get_damage_timer(
                            (uint8_t)poison_actor, NULL,
                            &poison_timer) == 1,
                        "DM2 keeps refreshed damage indicator active on its former expiry tick");
            dm2_v1_runtime_tick();
            {
                int16_t damage_timeridx = 0;
                expect_true(dm2_v1_runtime_last_proceed_timers_receipt(
                                &commit_tick_receipt) == 1 &&
                            commit_tick_receipt.type_tally[
                                DM2_V1_TIMER_PROCESS_0C] > 0 &&
                            dm2_v1_runtime_get_source_hero_timer_state(
                                (uint8_t)poison_actor, &damage_timeridx,
                                NULL, NULL) == 1 &&
                            damage_timeridx == -1,
                        "DM2 expires the poison damage indicator after five source ticks");
            }
            {
                int matched = 0, total = 0;
                memset(commit_framebuffer, 0, sizeof(commit_framebuffer));
                memset(&commit_render_receipt, 0, sizeof(commit_render_receipt));
                expect_true(dm2_v1_boot_runtime_render_frame(
                                commit_profile, commit_framebuffer,
                                320, 320, 200, NULL, NULL,
                                &commit_render_receipt) == 1 &&
                            commit_render_receipt.render_result == 0 &&
                            dm2_test_damage_icon_matches(commit_profile,
                                commit_framebuffer, poison_actor,
                                &matched, &total) &&
                            total == damage_icon_active_total &&
                            damage_icon_active_matches == total &&
                            matched < total,
                            "DM2 removes the DOS damage icon after source 0x0C expiry");
            }
        }
        M11_GameView_Shutdown(&commit_view);
    }
    {
        DM2_V1_SpellCastApplyReceipt spell_failure;
        DM2_V1_BootProfile spell_profile;
        DM2_V1_RuntimeSpellFailureGdatReceipt spell_gdat;
        int spell_profile_ready;

        memset(&spell_failure, 0, sizeof(spell_failure));
        spell_failure.valid = 1;
        spell_failure.failure_feedback = 1;
        spell_failure.failure_class = 0x30;
        dm2_v1_runtime_init(NULL);
        dm2_v1_runtime_note_spell_cast_apply_receipt(&spell_failure);
        expect_true(dm2_v1_runtime_last_spell_failure_class() == 0x30,
                    "DM2 preserves the source spell-failure class");
        expect_true(dm2_v1_runtime_status_scope() == NULL &&
                    dm2_v1_runtime_status_message() == NULL,
                    "DM2 spell failure does not publish synthetic status text");

        dm2_v1_boot_profile_init(&spell_profile);
        spell_profile_ready = dm2_v1_boot_scan_assets(&spell_profile, data_dir) == 0 &&
                              dm2_v1_boot_enter_game(&spell_profile) == 0;
        if (spell_profile_ready) {
            dm2_v1_runtime_init(&spell_profile);
            dm2_v1_runtime_note_spell_cast_apply_receipt(&spell_failure);
            memset(&spell_gdat, 0, sizeof(spell_gdat));
            expect_true(dm2_v1_runtime_last_spell_failure_gdat_receipt(
                            &spell_gdat) == 1 && spell_gdat.valid &&
                        spell_gdat.no_draw && spell_gdat.source_bound &&
                        spell_gdat.category ==
                            DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
                        spell_gdat.entry_index == 5u &&
                        spell_gdat.image_field == 0x0bu &&
                        spell_gdat.destination_rect == 0x5cu &&
                        spell_gdat.width > 0u && spell_gdat.height > 0u &&
                        spell_gdat.destination_width > 0u &&
                        spell_gdat.destination_height > 0u &&
                        spell_gdat.destination_x >= 0 &&
                        spell_gdat.destination_y >= 0 &&
                        spell_gdat.destination_x == 456 &&
                        spell_gdat.destination_y == 100 &&
                        spell_gdat.destination_width == 92u &&
                        spell_gdat.destination_height == 77u &&
                        spell_gdat.width == 92u && spell_gdat.height == 25u &&
                        spell_gdat.decoded_pixels_hash != 0u &&
                        spell_gdat.palette_hash != 0u &&
                        spell_gdat.destination_table_hash != 0u &&
                        spell_gdat.identity_hash != 0u,
                        "DM2 class-30 failure binds real NEED_FLASK GDAT material and destination");
            dm2_v1_boot_cleanup(&spell_profile);
            dm2_v1_runtime_init(NULL);
        } else {
            dm2_v1_boot_cleanup(&spell_profile);
        }
    }

    if (g_failures) {
        fprintf(stderr, "DM2 V1 M11 startup/profile gate FAILED (%d failures)\n",
                g_failures);
        return 1;
    }
    puts("DM2 V1 M11 startup/profile gate passed");
    return 0;
}
