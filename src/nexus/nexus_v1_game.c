
#include "nexus_v1_game.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_world.h"
#include "asset_find_by_hash.h"
#include <string.h>
#include <stdio.h>

static const char *const g_nexus_level_md5[NEXUS_MAX_LEVELS] = {
    "603ec9c531a92539babdda84ab09e78e",
    "751e1442bf7dccbd41bf146b5be144ab",
    "e2cb85d9fedc27f894a84e0f465fcde1",
    "19637d6b59849565f64565aed786d7ea",
    "85abc1b822e5c66ec4e99f1f676c140e",
    "ed5d54ab0ac1c927c1346dd966c8a5cc",
    "58c336ff6146e7216f0081e726823ea1",
    "c19e6038a017a320515ecbb66f6da197",
    "9bfc31bea631345a3660c2645be0e95b",
    "32a6450f29eb7babd73fcbe7a0310f22",
    "2928440e9c21457929f1323a28a42f70",
    "d7be5cd0d6e5c10afe99ec9950614fad",
    "db1cf70d6730615f73f191fad5e11e32",
    "f8876d0181d79727013236a6b597b99b",
    "a634dd5e95567ecbbbc332350c8cf12b",
    "5e6e237074f1e6b0decc629868a51f3c"
};

static uint16_t nexus_v1_game_read_be16(const uint8_t *bytes) {
    return (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
}

void nexus_v1_game_init(Nexus_V1_GameState *state, const char *data_dir) {
    nexus_v1_game_init_with_debug(state, data_dir, 0);
}

void nexus_v1_game_init_with_debug(Nexus_V1_GameState *state,
                                   const char *data_dir,
                                   int debug_enabled) {
    if (!state) return;
    memset(state, 0, sizeof(*state));
    state->debug_enabled = debug_enabled != 0;
    state->data_dir = data_dir;
    state->party_x = -1;
    state->party_y = -1;
    state->party_dir = -1;
    state->dungeon_start.status = NEXUS_V1_DUNGEON_START_MISSING;
    state->dungeon_start.level = -1;
    state->dungeon_start.requested_x = -1;
    state->dungeon_start.requested_y = -1;
    state->dungeon_start.requested_dir = -1;
    state->dungeon_start.party_x = -1;
    state->dungeon_start.party_y = -1;
    state->dungeon_start.party_dir = -1;
    state->dungeon_start.blocks_runtime = 1;
}

int nexus_v1_game_parse_retail_start_entry(
    const uint8_t *dm_bin,
    size_t dm_bin_size,
    int level,
    Nexus_V1_RetailStartEntry *out_entry)
{
    Nexus_V1_RetailStartEntry entry;
    size_t offset;
    const uint8_t *record;

    if (!out_entry) return 0;
    memset(out_entry, 0, sizeof(*out_entry));
    out_entry->level = level;
    out_entry->x = -1;
    out_entry->y = -1;
    out_entry->party_dir = -1;
    if (!dm_bin || level < NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
        level >= NEXUS_V1_RETAIL_START_TABLE_ENTRY_COUNT) {
        return 0;
    }
    offset = (size_t)NEXUS_V1_RETAIL_START_TABLE_OFFSET +
        (size_t)level * NEXUS_V1_RETAIL_START_TABLE_ENTRY_SIZE;
    if (offset > dm_bin_size ||
        dm_bin_size - offset < NEXUS_V1_RETAIL_START_TABLE_ENTRY_SIZE) {
        return 0;
    }
    record = dm_bin + offset;
    memset(&entry, 0, sizeof(entry));
    entry.level = (int)nexus_v1_game_read_be16(record);
    entry.enabled = (int)nexus_v1_game_read_be16(record + 2);
    entry.x = (int)record[4];
    entry.y = (int)record[5];
    entry.retail_heading = nexus_v1_game_read_be16(record + 6);
    entry.party_dir = -1;

    /* The retail vector producer at 0x0601ac26 adds sin(angle) to X
     * and cos(angle) to Y. Paired movement captures establish +X East
     * and -Y North. See docs/nexus/nexus_bkr_continue_projection.md. */
    if (entry.level != level || entry.enabled != 1 ||
        entry.x >= NEXUS_MAX_MAP_SIZE || entry.y >= NEXUS_MAX_MAP_SIZE) {
        *out_entry = entry;
        return 0;
    }
    (void)nexus_v1_saturn_heading_direction(entry.retail_heading, &entry.party_dir);
    *out_entry = entry;
    return 1;
}

int nexus_v1_game_retail_new_game_placement(const uint8_t *dm_bin,
    size_t dm_bin_size, uint8_t placement[16])
{
    Nexus_V1_RetailStartEntry start;
    uint8_t result[16] = {0};
    if (!placement || !nexus_v1_game_parse_retail_start_entry(dm_bin, dm_bin_size,
            NEXUS_V1_FIRST_PLAYABLE_LEVEL, &start) ||
        start.retail_heading != 0x8000U) return 0;
    /* Retail New Game copies the start grid, clears both offsets and sets
     * the placement control words at 0601896a..06018990. */
    result[1] = (uint8_t)start.x;
    result[3] = (uint8_t)start.y;
    result[5] = 0xc0;
    result[6] = result[7] = 0xff;
    memcpy(placement, result, sizeof(result));
    return 1;
}

int nexus_v1_game_resolve_dungeon_start(
    const Nexus_V1_Level *level,
    int requested_level,
    int requested_x,
    int requested_y,
    int requested_dir,
    Nexus_V1_DungeonStartReceipt *out_receipt)
{
    Nexus_V1_DungeonStartReceipt receipt;
    Nexus_V1_DgnCellGeometry cell;
    int normalized_dir = requested_dir >= 0 && requested_dir <= 3
        ? requested_dir : -1;

    if (!out_receipt) return 0;
    memset(&receipt, 0, sizeof(receipt));
    receipt.status = NEXUS_V1_DUNGEON_START_MISSING;
    receipt.level = requested_level;
    receipt.requested_x = requested_x;
    receipt.requested_y = requested_y;
    /* Preserve an unknown direction until the source supplies one. */
    receipt.requested_dir = normalized_dir;
    receipt.party_x = requested_x;
    receipt.party_y = requested_y;
    receipt.party_dir = normalized_dir;
    receipt.fallback_visuals_permitted = 0;
    receipt.blocks_runtime = 1;

    if (!level || level->width <= 0 || level->height <= 0) {
        *out_receipt = receipt;
        return 0;
    }
    /* LEV00 is the title-sequence entrance image. The retail New Game
     * start belongs to the Hall of Champions in LEV01. */
    if (requested_level != NEXUS_V1_FIRST_PLAYABLE_LEVEL) {
        receipt.status = NEXUS_V1_DUNGEON_START_BLOCKED_LEVEL;
        *out_receipt = receipt;
        return 0;
    }
    if (requested_x < 0 || requested_y < 0 ||
        requested_x >= level->width || requested_y >= level->height ||
        nexus_v1_level_get_cell_geometry(level, requested_x, requested_y,
                                         &cell) != 0) {
        receipt.status = NEXUS_V1_DUNGEON_START_BLOCKED_COORDINATE;
        *out_receipt = receipt;
        return 0;
    }
    if (normalized_dir < 0 || normalized_dir > 3) {
        receipt.status = NEXUS_V1_DUNGEON_START_BLOCKED_DIRECTION;
        *out_receipt = receipt;
        return 0;
    }

    receipt.square_type = cell.square_type;
    receipt.collision_ref = cell.collision_ref;
    receipt.post_grid_0x30_ref = cell.post_grid_0x30_ref;
    receipt.dmweb_container = level->geometry_info.dmweb_container;
    receipt.dgn_cell_consumed = 1;
    if (cell.square_type == 0 || cell.collision_ref == 0x0fffU) {
        receipt.status = NEXUS_V1_DUNGEON_START_BLOCKED_CELL;
        *out_receipt = receipt;
        return 0;
    }

    receipt.status = NEXUS_V1_DUNGEON_START_READY;
    receipt.blocks_runtime = 0;
    *out_receipt = receipt;
    return 1;
}

int nexus_v1_game_apply_dungeon_start(
    Nexus_V1_GameState *state,
    const Nexus_V1_DungeonStartReceipt *receipt)
{
    if (!state || !receipt || receipt->status != NEXUS_V1_DUNGEON_START_READY ||
        receipt->party_dir < 0 || receipt->party_dir > 3 ||
        receipt->blocks_runtime || receipt->fallback_visuals_permitted) {
        return 0;
    }
    if (receipt->saturn_initial_placement_bound &&
        (receipt->level != NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
         receipt->party_dir != NEXUS_DIR_NORTH ||
         ((unsigned)receipt->saturn_initial_placement[0] << 8 |
           receipt->saturn_initial_placement[1]) != (unsigned)receipt->party_x ||
         ((unsigned)receipt->saturn_initial_placement[2] << 8 |
           receipt->saturn_initial_placement[3]) != (unsigned)receipt->party_y))
        return 0;
    state->current_level = receipt->level;
    state->party_x = receipt->party_x;
    state->party_y = receipt->party_y;
    state->party_dir = receipt->party_dir & 3;
    state->dungeon_start = *receipt;
    state->saturn_start_cell_departed = 0;
    state->saturn_live_pose_bound = 0;
    state->saturn_live_pose_required = 0;
    return 1;
}

void nexus_v1_game_sync_pose(Nexus_V1_GameState *state, int level,
                            int x, int y, int direction)
{
    if (!state) return;
    if (level != state->current_level || x != state->party_x ||
        y != state->party_y || direction != state->party_dir)
        state->saturn_live_pose_bound = 0;
    if (state->dungeon_start.saturn_initial_placement_bound &&
        (level != state->dungeon_start.level ||
         x != state->dungeon_start.party_x || y != state->dungeon_start.party_y))
        state->saturn_start_cell_departed = 1;
    state->current_level = level;
    state->party_x = x;
    state->party_y = y;
    state->party_dir = direction;
}

int nexus_v1_game_bind_saturn_pose(Nexus_V1_GameState *state,
    const uint8_t *placement, size_t size, int32_t height, uint16_t heading)
{
    uint8_t normalized[16];
    if (!state || !placement || size < sizeof(normalized) ||
        state->current_level < NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
        state->current_level >= NEXUS_MAX_LEVELS ||
        state->party_x < 0 || state->party_x >= NEXUS_MAX_MAP_SIZE ||
        state->party_y < 0 || state->party_y >= NEXUS_MAX_MAP_SIZE ||
        state->party_dir < NEXUS_DIR_NORTH || state->party_dir > NEXUS_DIR_WEST ||
        state->party_dir != (int)(((uint16_t)(0x8000U - heading + 0x2000U)) >> 14) ||
        (((unsigned)placement[0] << 8) | placement[1]) != (unsigned)state->party_x ||
        (((unsigned)placement[2] << 8) | placement[3]) != (unsigned)state->party_y ||
        nexus_v1_saturn_normalize_placement(placement, size, NEXUS_MAX_MAP_SIZE,
            NEXUS_MAX_MAP_SIZE, normalized, sizeof(normalized)) != 0)
        return 0;
    memcpy(state->saturn_live_placement, normalized, sizeof(normalized));
    state->saturn_live_height = height;
    state->saturn_live_heading = heading;
    state->saturn_live_level = state->current_level;
    state->saturn_live_direction = state->party_dir;
    state->saturn_live_pose_bound = 1;
    state->saturn_live_pose_required = 1;
    return 1;
}

int nexus_v1_game_bind_saturn_pose_from_level(Nexus_V1_GameState *state,
    const uint8_t *dgn, size_t dgn_size, const uint8_t *placement,
    size_t placement_size, int32_t vertical_offset, uint16_t heading)
{
    int32_t terrain;
    uint32_t bits;
    int32_t height;
    if (!nexus_v1_grid_placement_height(dgn, dgn_size, placement,
                                         placement_size, &terrain)) return 0;
    bits = (uint32_t)terrain + (uint32_t)vertical_offset;
    height = bits <= INT32_MAX ? (int32_t)bits :
        (int32_t)((int64_t)bits - INT64_C(4294967296));
    return nexus_v1_game_bind_saturn_pose(state, placement, placement_size,
                                         height, heading);
}

int nexus_v1_game_advance_saturn_pose(Nexus_V1_GameState *state,
    const Nexus_V1_Level *level, const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, uint16_t travel_angle,
    int32_t remaining, int32_t rate, int32_t ticks, int32_t probe_scale,
    int32_t vertical_offset, const uint16_t retained_secondary[5],
    uint16_t scratch, uint32_t *response)
{
    Nexus_V1_GameState next;
    Nexus_V1_SaturnTravelStep travel;
    Nexus_V1_SaturnLevelProbes probes;
    uint8_t placement[16];
    uint16_t secondary[5];
    uint32_t result;
    unsigned i;
    int x, y;
    if (!state || !level || !dgn || !dm || !retained_secondary || !response ||
        !state->saturn_live_pose_bound ||
        state->saturn_live_level != state->current_level ||
        state->saturn_live_direction != state->party_dir ||
        (((unsigned)state->saturn_live_placement[0] << 8) | state->saturn_live_placement[1]) != (unsigned)state->party_x ||
        (((unsigned)state->saturn_live_placement[2] << 8) | state->saturn_live_placement[3]) != (unsigned)state->party_y ||
        !nexus_v1_saturn_travel_step(remaining, rate, ticks, &travel) ||
        travel.scale < 0 || !nexus_v1_level_saturn_collision_probes(level,
            state->saturn_live_placement, 16, dm, dm_size, travel_angle,
            travel.scale, probe_scale, &probes)) return -1;
    for (i = 0; i < 5; ++i)
        secondary[i] = probes.hits[i] == -1 ? retained_secondary[i] : probes.secondary[i];
    if (!nexus_v1_saturn_collision_response(probes.hits, 5, secondary,
            travel_angle, scratch, probes.initial_status, &result)) return -1;
    if (nexus_v1_saturn_collision_probe_mask(probes.hits, 5) != 0) {
        *response = result;
        return 0;
    }
    if (nexus_v1_saturn_move_scaled_placement(state->saturn_live_placement, 16,
            (uint8_t)level->width, (uint8_t)level->height, dm, dm_size,
            travel_angle, travel.scale, placement, sizeof(placement)) < 0) return -1;
    x = ((int)placement[0] << 8) | placement[1];
    y = ((int)placement[2] << 8) | placement[3];
    next = *state;
    nexus_v1_game_sync_pose(&next, next.current_level, x, y, next.party_dir);
    if (!nexus_v1_game_bind_saturn_pose_from_level(&next, dgn, dgn_size,
            placement, sizeof(placement), vertical_offset, state->saturn_live_heading)) return -1;
    *state = next;
    *response = result;
    return 1;
}

int nexus_v1_game_retry_saturn_pose(Nexus_V1_GameState *state,
    const Nexus_V1_Level *level, const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, uint32_t collision_response,
    const uint8_t *actor, size_t actor_size, int32_t travel_scale,
    int32_t vertical_offset, const uint16_t retained_secondary[5],
    uint16_t scratch, uint32_t *response)
{
    Nexus_V1_SaturnCollisionRetryCall call;
    if (!state || !actor || actor_size < 56 || !response || travel_scale < 0 ||
        !state->saturn_live_pose_bound ||
        memcmp(actor + 40, state->saturn_live_placement, 16)) return -1;
    if (!nexus_v1_saturn_collision_retry_call(collision_response, actor,
            actor_size, travel_scale, &call)) return 0;
    return nexus_v1_game_advance_saturn_pose(state, level, dgn, dgn_size, dm,
        dm_size, call.angle, call.scale, call.scale, 1, call.probe_scale,
        vertical_offset, retained_secondary, scratch, response);
}

const char *nexus_v1_dungeon_start_status_name(
    Nexus_V1_DungeonStartStatus status)
{
    switch (status) {
    case NEXUS_V1_DUNGEON_START_MISSING: return "missing";
    case NEXUS_V1_DUNGEON_START_READY: return "ready";
    case NEXUS_V1_DUNGEON_START_BLOCKED_LEVEL: return "blocked-level";
    case NEXUS_V1_DUNGEON_START_BLOCKED_COORDINATE: return "blocked-coordinate";
    case NEXUS_V1_DUNGEON_START_BLOCKED_CELL: return "blocked-cell";
    case NEXUS_V1_DUNGEON_START_BLOCKED_DIRECTION: return "blocked-direction";
    case NEXUS_V1_DUNGEON_START_BLOCKED_SCENE: return "blocked-scene";
    default: return "unknown";
    }
}

int nexus_v1_game_load_level(Nexus_V1_GameState *state, int level) {
    char path[512];
    if (!state || !state->data_dir || level < 0 ||
        level >= NEXUS_MAX_LEVELS) return -1;

    if (asset_find_by_md5(state->data_dir,
                          g_nexus_level_md5[level],
                          path,
                          (int)sizeof(path),
                          8)) {
        snprintf(state->level_path, sizeof(state->level_path), "%s", path);
        state->current_level = level;
        if (state->debug_enabled) printf("Nexus: loading level %d from %s\n", level, state->level_path);
        return 0;
    }

    /* A filename-shaped DGN is not evidence of Saturn provenance. */
    return -1;
}

/* The retail CUE/ISO receipt proves the CD-DA track layout, but the supplied
 * DM.BIN/disassembly does not prove a dungeon-level-to-track selector. Keep
 * this API fail-closed rather than promoting the old 2-level host guess. */
int nexus_v1_cd_track_for_level(int level) {
    (void)level;
    return -1;
}

/* Event name table — matches DM.BIN string table at 0x036D04-0x037024.
 * Source: yam\event.c */
static const char *const g_event_names[NEXUS_EV_COUNT] = {
    "EV_NO_EVENT", "EV_SOFT_RESET", "EV_DEBUG",
    "EV_GO_FORWARD", "EV_GO_BACKWARD", "EV_GO_RIGHT", "EV_GO_LEFT",
    "EV_TURN_LEFT", "EV_TURN_RIGHT", "EV_CHG_VIEW",
    "EV_GET_ITEM", "EV_CANCEL", "EV_INVENTORY", "EV_EXIT_INV",
    "EV_CHG_EXTINFO", "EV_LEV_BOX", "EV_SET_LEAD",
    "EV_GO_3DVIEW", "EV_SELECT_3DVIEW", "EV_EXIT_3DVIEW",
    "EV_FINDNEXT_3DVIEW",
    "EV_GO_SPELL", "EV_EXIT_SPELL", "EV_MODE_CHG", "EV_GO_MAP",
    "EV_REST_PARTY", "EV_WAKE_UP", "EV_PAUSE_GAME", "EV_RESUME_GAME",
    "EV_DYNAMIC", "EV_GETITEM", "EV_SPELL", "EV_DO_SPELL",
    "EV_SPELL_CMD", "EV_INV_SLOT", "EV_CHG_PLAYER", "EV_LOCKON",
    "EV_INV_SEL", "EV_OK", "EV_RING_SELECT", "EV_LIST_BOX",
    "EV_SUBSQ", "EV_MOUSE_EXIT", "EV_MOTION_CHG", "EV_INV_EQUIP",
    "EV_PBOX", "EV_MOUSE_CLICK", "EV_EXIT", "EV_CHG_SPD",
    "EV_WIN_OK",
    "EV_ANL_MOV", "EV_ANL_MOV2", "EV_ANL_RING", "EV_ANL_LOOK",
    "EV_PLRSET", "EV_SAVE", "EV_SAVELOAD", "EV_WAIT",
    "EV_SEMI_AUTO", "EV_TITLE", "EV_CONFIG"
};

const char *nexus_v1_event_name(Nexus_EventType ev) {
    if (ev < 0 || ev >= NEXUS_EV_COUNT) return "EV_UNKNOWN";
    return g_event_names[ev];
}

int nexus_v1_event_table_receipt(const uint8_t *dm_bin, int dm_bin_size,
                                 int *out_event_count) {
    const int begin = 0x036D04;
    /* EV_CONFIG starts at 0x037024; include its NUL and alignment padding. */
    const int end = 0x037030;
    int pos = begin;
    int count = 0;

    if (out_event_count) *out_event_count = 0;
    if (!dm_bin || dm_bin_size < end) return 0;

    while (pos < end) {
        const char *expected;
        int start;
        int length;

        /* The Saturn string pool pads each entry to its alignment with FF. */
        while (pos < end && (dm_bin[pos] == 0xffU || dm_bin[pos] == 0U))
            ++pos;
        if (pos >= end) break;
        if (count >= NEXUS_EV_COUNT || dm_bin[pos] != 'E' ||
            pos + 3 >= end || dm_bin[pos + 1] != 'V' ||
            dm_bin[pos + 2] != '_') return 0;

        start = pos;
        while (pos < end && dm_bin[pos] != 0U) {
            if (dm_bin[pos] < 0x20U || dm_bin[pos] > 0x7eU) return 0;
            ++pos;
        }
        if (pos >= end) return 0;
        length = pos - start;
        expected = g_event_names[count];
        if ((int)strlen(expected) != length ||
            memcmp(dm_bin + start, expected, (size_t)length) != 0)
            return 0;
        ++count;
        ++pos;
    }

    if (count != NEXUS_EV_COUNT) return 0;
    if (out_event_count) *out_event_count = count;
    return 1;
}

int nexus_v1_event_to_command(Nexus_EventType ev) {
    (void)ev;
    /* The event string table is source evidence, not a command queue
     * capture.  The former DM1-shaped mapping was synthetic for Nexus. */
    return NEXUS_CMD_NONE;
}

int nexus_v1_event_dispatch(Nexus_V1_GameState *state, const Nexus_Event *ev) {
    if (!state || !ev) return -1;
    (void)ev;
    /* Do not mutate tick/state from an unowned Saturn event. */
    return NEXUS_V1_EVENT_DISPATCH_UNBOUND;
}
