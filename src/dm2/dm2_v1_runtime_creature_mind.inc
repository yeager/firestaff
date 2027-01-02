/*
 * dm2_v1_runtime_creature_mind.inc - how a DM2 creature decides what to do.
 *
 * Included once by dm2_v1_runtime.c.  The rules follow the PC DOS program as
 * preserved in skproject SKULLWIN: c_ai.cpp (goal selection, the state
 * machines, DM2_14cd_*), c_1c9a.cpp (tile rules, FIND_WALK_PATH, DM2_19f0_*)
 * and c_creature.cpp (the command handlers).  Function names in the comments
 * are the readable SKWINSPX v4 names from skcrture.cpp and skcore.cpp; where
 * v4 and the DOS program differ, the DOS program is followed.
 *
 * The strategy tables are the DOS ones and are used for every edition with
 * byte maps but FM Towns, whose program holds older ones of its own.
 */

typedef struct {
    uint8_t kind;    /* goal test in FIND_WALK_PATH (0..27) */
    uint8_t cond;    /* CREATURE_THINK_1316: test, 0x80 negate, 0x40 current */
    int16_t cond_arg;
    int16_t w4;      /* goal argument, usually a GDAT item mask */
    uint16_t w6;     /* attack mask or second goal argument */
    int8_t reach;    /* longest walk that is worth it */
    int8_t rival;    /* how much farther a later goal may be */
    int8_t hands;
    int8_t slots;
    int8_t list;     /* which builder uses the row */
    uint8_t more;
} DM2_MindGoal;

typedef struct {
    uint8_t machine; /* state machine that carries the goal out */
    int8_t chance;
    const DM2_MindGoal *goals;
} DM2_MindEntry;

typedef struct {
    const DM2_MindEntry *entries;
    int count;
} DM2_MindList;

typedef struct {
    uint16_t condition;
    uint8_t list;
} DM2_MindRule;

typedef struct {
    const uint8_t (*steps)[7];
    uint8_t count;
} DM2_MindMachine;

#include "dm2_v1_creature_mind_tables.inc"
#include "dm2_v1_creature_mind_tables_fmtowns.inc"

/* What a creature of an edition goes by. */
typedef struct {
    const DM2_MindRule *const *rules;
    const uint32_t *flags;
    int brains;
    const DM2_MindList *lists;
    int stroll; /* the two lists the program knows by their address */
    int idle;
    const DM2_MindMachine *machines;
    int machine_count;
} DM2_MindTables;

static const DM2_MindTables dm2_mind_tables_pc = {
    dm2_mind_rules, dm2_mind_flags, 0x2f, dm2_mind_lists,
    DM2_MIND_LIST_STROLL, DM2_MIND_LIST_IDLE, dm2_mind_machines, 63
};
/* SKULL.EXP 0x1efa9 picks the brain; 0x1f95e and 0x1f972 compare the list with
 * 0x1c18 (idle) and 0x1c10 (stroll).  A PC-only habit, such as the Dark
 * Vexirk's change of shape (machine 43), is not in these tables. */
static const DM2_MindTables dm2_mind_tables_towns = {
    dm2_towns_rules, dm2_towns_flags, 42, dm2_towns_lists,
    DM2_TOWNS_LIST_STROLL, DM2_TOWNS_LIST_IDLE, dm2_towns_machines, 56
};

#define DM2_MIND_END 0xfffeu
#define DM2_MIND_NULL 0xffffu
#define DM2_MIND_YES (-2)
#define DM2_MIND_NO (-3)
#define DM2_MIND_AGAIN (-4)
#define DM2_MIND_NOWHERE 0xffffu
#define DM2_MIND_MAX_GOALS 16
#define DM2_MIND_MAX_PATH 128

/* v1e07d8 with v1d5f7e: what the creature is walking towards. */
typedef struct {
    int16_t owner;
    uint8_t valid;
    uint8_t length;
    uint8_t left;
    uint8_t list;
    uint8_t kind;    /* 0xff none */
    uint16_t w4;
    uint16_t w6;
    uint16_t position; /* x | y << 5 | map << 10 */
    const DM2_MindGoal *goals;
    uint16_t path[DM2_MIND_MAX_PATH];
} DM2_MindMemory;

typedef struct {
    int8_t reach;
    int8_t rival;
    uint16_t target;
    uint16_t stand;
    int8_t steps;
    uint8_t kind;
    uint16_t w8;
    uint16_t w10;
    uint16_t position;
    uint8_t machine;
    uint8_t stop;
    uint8_t flags;
    uint8_t list;
    const DM2_MindGoal *goals;
} DM2_MindCandidate;

typedef struct {
    const DM2_MindGoal *goals;
    int list;
    struct { int8_t have, missing, room; } sub[6];
    int have, missing, room;
} DM2_MindStock;

typedef struct {
    DM2_RuntimeCcmGoalContext *goal;
    DM2_V1_RuntimeState *rt;
    DM2_V1_DungeonData *dungeon;
    DM2_V1_GameState *game;
    const DM2_V1_AssetLoader *loader;
    const DM2_AIDefinition *ai;
    const DM2_MindTables *tables;
    DM2_MindMemory *memory;
    uint8_t *record;
    uint8_t *slot;
    int16_t handle;
    uint8_t type;
    uint32_t flags;        /* table1d607e */
    int brain;             /* GDAT word 1, index of the strategy tables */
    int x, y, home;        /* where the creature stands */
    int map;               /* map the tests currently look at */
    int start_command;
    uint16_t moves;        /* AI word 10 */
    uint16_t attacks;      /* AI word 14 */
    uint16_t doors;        /* AI word 16 */
    uint16_t items;        /* AI word 12 */
    uint16_t walls;        /* AI word 18 */
    uint16_t avoid;        /* GDAT word 7 */
    int ready;
    int result;
    int mode;              /* v1e07ed */
    int stop_flags;        /* v1e07ec */
    /* DM2_19f0_045a tile cache */
    int cache_x, cache_y, cache_map, cache_tile;
    int blocked_jump;      /* v1e08b6 */
    int detail_valid;      /* v1e08b7 */
    int detail_map, detail_x, detail_y;
    int item_scan;         /* v1e08be: 0xff not scanned */
    int item_alcove;       /* v1e08bf */
    int item_side[4];      /* v1e08c0 */
    uint16_t item_first;   /* v1e08b2 */
    /* goals */
    DM2_MindCandidate goals[DM2_MIND_MAX_GOALS];
    int goal_count;
    DM2_MindStock stock[4];
    int stock_count;
    /* current step */
    int p1, p2;
    int depth;
    int gone; /* deleted while it moved */
    DM2_RuntimePartyPlace behind; /* the party as seen through a gate */
    /* The party as it stood when the thought began (v1e08d4 to v1e08da,
     * c_1c9a.cpp:5162): one that the creature has just rammed away still
     * bars the way to its old square. */
    DM2_RuntimePartyPlace party;
} DM2_Mind;

/* DM2_1c9a_0648 (SKULLWIN/c_1c9a.cpp:5160-5195): on the level behind a gate
 * beside the party, creatures find the party where the gate puts it. */
static int mind_party_map(const DM2_Mind *m)
{
    return m->map == m->behind.map ? m->behind.map : m->party.map;
}

static int mind_party_x(const DM2_Mind *m)
{
    return m->map == m->behind.map ? m->behind.x : m->party.x;
}

static int mind_party_y(const DM2_Mind *m)
{
    return m->map == m->behind.map ? m->behind.y : m->party.y;
}

static int mind_party_dir(const DM2_Mind *m)
{
    return m->map == m->behind.map ? m->behind.dir : m->party.dir;
}

static DM2_MindMemory g_dm2_mind_memory[256]; /* v1e07d8 */
/* What the last thought that had a way or a goal left behind. */
static DM2_MindMemory g_dm2_mind_stored[256];
static uint16_t g_dm2_mind_shift = 1u; /* v1d62ec */
static int g_dm2_mind_start_command; /* v1e056e */
static uint16_t g_dm2_mind_word_mask = 0xffffu;   /* v1e0580 */

static int dm2_runtime_make_room(DM2_V1_RuntimeState *rt,
                                 DM2_V1_DungeonData *dungeon, int map,
                                 int16_t comer, int *x, int *y);
static void dm2_runtime_creature_waits(DM2_V1_RuntimeState *rt, int map,
                                       int x, int y, int16_t creature,
                                       int sound);
static int dm2_runtime_creature_leaves(DM2_V1_RuntimeState *rt,
                                       DM2_V1_DungeonData *dungeon,
                                       int16_t creature, int map, int x, int y,
                                       int give_up_slot);
static void dm2_runtime_creature_gives_up_slot(DM2_V1_RuntimeState *rt,
                                               DM2_V1_DungeonData *dungeon,
                                               int16_t creature);
static int dm2_runtime_record_tile_destination(
    DM2_V1_RuntimeState *rt, DM2_V1_DungeonData *dungeon, int16_t record,
    int direction, int *map, int *x, int *y, int *out_direction,
    int *out_sound);
static int dm2_runtime_build_locate_map_descriptors(
    DM2_V1_RuntimeState *rt, const DM2_V1_DungeonData *dungeon,
    int source_map, int source_x, int source_y,
    DM2_V1_SkprojectMapDescriptor maps[DM2_V1_MAX_LEVELS]);
static int dm2_runtime_missile_impact(
    DM2_V1_RuntimeState *rt, const uint8_t *record,
    DM2_V1_ImpactAttackReceipt *impact);
static void dm2_runtime_copy_tile_chain_to_image(
    DM2_V1_RuntimeState *rt, DM2_V1_DungeonData *dungeon,
    int map, int x, int y);
static int16_t dm2_runtime_missile_creature_at(
    DM2_V1_RuntimeState *rt, DM2_V1_DungeonData *dungeon, int map, int x,
    int y, int quarter, int *out_x, int *out_y);
static int dm2_runtime_mind_cloud_damage(DM2_V1_RuntimeState *rt,
                                         uint16_t cloud, int16_t target);
static int dm2_runtime_creature_can_handle(
    DM2_RuntimeCcmGoalContext *goal, uint8_t creature_type,
    uint16_t mask_variant, uint16_t item, uint8_t capability);
static int dm2_runtime_floor_moneybox(DM2_V1_RuntimeState *rt,
                                      uint16_t object);
static int dm2_runtime_shop_item_distinctive_type(
    DM2_V1_RuntimeState *rt, uint16_t object, uint16_t *out_type);
static int dm2_runtime_money_items(const DM2_V1_AssetLoader *loader,
                                   uint16_t ids[10], uint16_t values[10]);
static int dm2_runtime_wallet_tidy(DM2_V1_RuntimeState *rt, uint16_t box);
static int dm2_runtime_wallet_add(DM2_V1_RuntimeState *rt, uint16_t box,
                                  uint16_t coin);

/* ------------------------------------------------------------------ */
/* Records and tiles                                                    */
/* ------------------------------------------------------------------ */

static uint16_t mind_pack(int x, int y, int map)
{
    return (uint16_t)((x & 0x1f) | ((y & 0x1f) << 5) | ((map & 0x3f) << 10));
}

static uint16_t mind_slot16(const DM2_Mind *m, int offset)
{
    return (uint16_t)(m->slot[offset] | ((uint16_t)m->slot[offset + 1] << 8));
}

static void mind_set_slot16(DM2_Mind *m, int offset, int value)
{
    m->slot[offset] = (uint8_t)(value & 0xff);
    m->slot[offset + 1] = (uint8_t)((value >> 8) & 0xff);
}

static int mind_db(uint16_t handle) { return (handle >> 10) & 0x0f; }
static int mind_side(uint16_t handle) { return (handle >> 14) & 3; }

static const uint8_t *mind_at(DM2_Mind *m, uint16_t handle)
{
    return dm2_v1_record_pool_address(&m->rt->record_pools, (int16_t)handle);
}

static uint16_t mind_word(DM2_Mind *m, uint16_t handle, int offset)
{
    const uint8_t *record = mind_at(m, handle);
    return record && offset + 2 <=
            dm2_v1_record_pool_record_size(mind_db(handle))
        ? dm2_runtime_record_rd16(m->rt, record + offset) : 0u;
}

static uint16_t mind_next(DM2_Mind *m, uint16_t handle)
{
    int16_t next;
    if (handle == DM2_MIND_END || handle == DM2_MIND_NULL ||
        !dm2_v1_record_pool_next_link(&m->rt->record_pools, (int16_t)handle,
                                      &next) ||
        (uint16_t)next == DM2_MIND_NULL)
        return DM2_MIND_END;
    return (uint16_t)next;
}

static int mind_inside(const DM2_Mind *m, int x, int y)
{
    return x >= 0 && y >= 0 && x < m->dungeon->level_widths[m->map] &&
        y < m->dungeon->level_heights[m->map];
}

/* GET_TILE_VALUE; outside the map reads as the map exit class 7. */
static int mind_tile(const DM2_Mind *m, int x, int y)
{
    const int raw = mind_inside(m, x, y)
        ? dm2_v1_dungeon_get_tile_raw(m->dungeon, m->map, x, y) : -1;
    return raw < 0 ? 0xe0 : raw & 0xff;
}

static uint16_t mind_first(const DM2_Mind *m, int x, int y)
{
    int first;
    if ((mind_tile(m, x, y) & 0x10) == 0) return DM2_MIND_END;
    first = dm2_v1_dungeon_get_first_thing(m->dungeon, m->map, x, y);
    return first < 0 || first == 0xffff ? DM2_MIND_END : (uint16_t)first;
}

/* GET_WALL_TILE_ANYITEM_RECORD: past doors, teleporters, texts, actuators. */
static uint16_t mind_first_loose(DM2_Mind *m, int x, int y)
{
    uint16_t at = mind_first(m, x, y);
    for (int hop = 0; at != DM2_MIND_END && mind_db(at) <= 3; ++hop) {
        if (hop > 512) return DM2_MIND_END;
        at = mind_next(m, at);
    }
    return at;
}

static uint16_t mind_creature_at(const DM2_Mind *m, int x, int y)
{
    const int found = mind_inside(m, x, y)
        ? dm2_v1_get_creature_at(&m->rt->record_pools, m->dungeon, m->map,
                                 x, y) : -1;
    return found < 0 && (uint16_t)found == DM2_MIND_NULL
        ? DM2_MIND_NULL : (uint16_t)found;
}

static const DM2_AIDefinition *mind_ai_of(DM2_Mind *m, uint16_t creature)
{
    const uint8_t *record = creature != DM2_MIND_NULL &&
        creature != DM2_MIND_END ? mind_at(m, creature) : NULL;
    const DM2_AIDefinition *ai = NULL;
    return record && dm2_v1_creature_ai_spec_def((int)record[4], &ai)
        ? ai : NULL;
}

static unsigned mind_ai_flags(DM2_Mind *m, uint16_t creature)
{
    const DM2_AIDefinition *ai = mind_ai_of(m, creature);
    return ai ? ai->w0AIFlags : 0u;
}

/* CREATURE_CAN_HANDLE_IT with the thinking creature's GDAT item masks. */
static int mind_can_handle(DM2_Mind *m, uint16_t item, int mask)
{
    int here, answer;
    if (item == DM2_MIND_NULL || item == DM2_MIND_END) return 0;
    here = m->goal->map;
    m->goal->map = m->map; /* wall ornaments belong to the map under test */
    answer = dm2_runtime_creature_can_handle(
        m->goal, m->type, dm2_runtime_record_rd16(m->rt, m->record + 8), item,
        (uint8_t)mask);
    m->goal->map = here;
    return answer;
}

static int mind_facing(const DM2_Mind *m) { return m->record[0x0f] & 3; }

static int mind_party_at(const DM2_Mind *m, int x, int y)
{
    return m->map == mind_party_map(m) && x == mind_party_x(m) &&
        y == mind_party_y(m);
}

static int mind_distance(int x1, int y1, int x2, int y2)
{
    return abs(x1 - x2) + abs(y1 - y2);
}

static int mind_rand(DM2_Mind *m)
{
    return (int)(dm2_v1_drops_rand24(&m->rt->session_rng) & 0xffffu);
}

static int mind_rand_n(DM2_Mind *m, int n)
{
    return n <= 0 ? 0 : (int)dm2_v1_drops_rand16(&m->rt->session_rng,
                                                 (uint16_t)n);
}

static int mind_randdir(DM2_Mind *m)
{
    return (int)dm2_v1_drops_randdir(&m->rt->session_rng);
}

static int mind_randbit(DM2_Mind *m)
{
    return dm2_v1_drops_randbit(&m->rt->session_rng) != 0;
}

/* CALC_VECTOR_DIR (SKULLWIN/util.cpp:30-46): the longer axis wins and one
 * random bit settles a tie. */
static int mind_vector(DM2_Mind *m, int x1, int y1, int x2, int y2)
{
    const int dx = x1 - x2, dy = y1 - y2;
    int along_x = abs(dx), along_y = abs(dy);
    if (along_x == along_y) {
        if (mind_randbit(m)) ++along_x; else ++along_y;
    }
    if (along_x >= along_y) return dx <= 0 ? 1 : 3;
    return dy <= 0 ? 2 : 0;
}

static unsigned mind_map_word(const DM2_Mind *m, int map, int offset)
{
    return dm2_v1_dungeon_read_record_u16(m->dungeon, m->dungeon->raw_data +
        DM2_DUNGEON_HEADER_SIZE + map * DM2_MAP_DESC_SIZE + offset);
}

/* IS_CREATURE_ALLOWED_ON_LEVEL (SKULLWIN/c_querydb.cpp): the creature list
 * that follows the map's tiles, unless AI flag 0x4000 opens every map. */
static int dm2_runtime_kind_allowed_on(const DM2_V1_DungeonData *dungeon,
                                       const DM2_AIDefinition *ai, int type,
                                       int map)
{
    int count, base;
    if (map < 0 || map >= dungeon->level_count) return 0;
    if ((ai->w0AIFlags & 0x4000u) != 0u) return 1;
    count = (int)((dm2_v1_dungeon_read_record_u16(dungeon, dungeon->raw_data +
        DM2_DUNGEON_HEADER_SIZE + map * DM2_MAP_DESC_SIZE + 12) >> 4) & 0x0fu);
    base = dungeon->raw_map_data_base + dungeon->level_offsets[map] +
        dungeon->level_widths[map] * dungeon->level_heights[map];
    if (base < 0 || base + count > dungeon->raw_size) return 0;
    for (int i = 0; i < count; ++i)
        if (dungeon->raw_data[base + i] == type) return 1;
    return 0;
}

static int mind_allowed_on(DM2_Mind *m, int map)
{
    return dm2_runtime_kind_allowed_on(m->dungeon, m->ai, m->type, map);
}

/* DM2_19f0_045a: remember the tile under test and forget what earlier tests
 * found out about another one. */
static void mind_look(DM2_Mind *m, int x, int y)
{
    if (m->cache_x == x && m->cache_y == y && m->cache_map == m->map) return;
    m->cache_x = x;
    m->cache_y = y;
    m->cache_map = m->map;
    m->cache_tile = mind_tile(m, x, y);
    m->blocked_jump = 0;
    m->detail_valid = 0;
    m->item_scan = 0xff;
}

static uint16_t mind_cache_creature(DM2_Mind *m)
{
    const int map = m->map;
    uint16_t found;
    m->map = m->cache_map;
    found = mind_creature_at(m, m->cache_x, m->cache_y);
    m->map = map;
    return found == DM2_MIND_NULL ? DM2_MIND_END : found;
}

/* CROSS_SCENE pair behind a closed teleporter (GET_TELEPORTER_DETAIL,
 * _0cee_0897): a real passage between two levels. */
static int mind_scene_door(DM2_Mind *m, int x, int y, uint16_t *teleporter)
{
    const int raw = mind_tile(m, x, y);
    uint16_t at;
    if ((raw >> 5) != 5 || (raw & 0x10) == 0) return 0;
    *teleporter = at = mind_first(m, x, y);
    if (mind_db(at) != 1) return 0;
    for (int hop = 0; at != DM2_MIND_END && hop < 512; ++hop) {
        if (mind_db(at) == 3 && (mind_word(m, at, 2) & 0x7fu) == 0x27u)
            return 1;
        at = mind_next(m, at);
    }
    return 0;
}

static int mind_teleporter_detail(DM2_Mind *m, int x, int y)
{
    const int map = m->map;
    uint16_t near_side, far_side, w2, w4;
    int ok = 0;
    if (!mind_scene_door(m, x, y, &near_side)) return 0;
    w2 = mind_word(m, near_side, 2);
    w4 = mind_word(m, near_side, 4);
    if ((w4 >> 8) >= m->dungeon->level_count) return 0;
    m->map = w4 >> 8;
    if (mind_scene_door(m, w2 & 0x1f, (w2 >> 5) & 0x1f, &far_side)) {
        m->detail_x = w2 & 0x1f;
        m->detail_y = (w2 >> 5) & 0x1f;
        m->detail_map = w4 >> 8;
        ok = 1;
    }
    m->map = map;
    return ok;
}

/* ------------------------------------------------------------------ */
/* Sight, turning and attack choice                                     */
/* ------------------------------------------------------------------ */

static uint16_t mind_door_at(DM2_Mind *m, int x, int y)
{
    const uint16_t door = mind_first(m, x, y);
    return door != DM2_MIND_END && mind_db(door) == 0 ? door : DM2_MIND_NULL;
}

/* GDAT door word (category 0x0e) of the door's own set. */
static unsigned mind_door_gdat(DM2_Mind *m, uint16_t door, int entry)
{
    uint16_t value = 0u;
    const int type = (mind_word(m, door, 2) & 1u) != 0u
        ? m->dungeon->map_door_set1[m->map] : m->dungeon->map_door_set0[m->map];
    return dm2_v1_query_gdat_entry_data_index(
               m->loader, 0x0e, (uint8_t)type, DM2_GDAT_ENTRY_TYPE_WORD_VALUE,
               (uint8_t)entry, &value) ? value : 0u;
}

typedef int (*DM2_MindBlocks)(DM2_Mind *m, int x, int y);

/* DM2_1BAAD (_19f0_00b8): does the tile stop a missile? */
static int mind_blocks_missile(DM2_Mind *m, int x, int y)
{
    const int raw = mind_tile(m, x, y), kind = raw >> 5;
    if (kind == 0 || kind == 7) return 1;
    if (kind == 4 && ((raw & 7) == 3 || (raw & 7) == 4)) {
        const uint16_t door = mind_door_at(m, x, y);
        if (door == DM2_MIND_NULL || mind_door_gdat(m, door, 0x10) == 0u ||
            !mind_randbit(m))
            return 1;
    }
    if (kind == 6 && (raw & 4) == 0) return 1;
    for (uint16_t at = mind_first_loose(m, x, y); at != DM2_MIND_END;
         at = mind_next(m, at)) {
        if (mind_db(at) == 15 && (mind_word(m, at, 2) & 0x7fu) == 0x0eu)
            return 1;
        if (mind_db(at) == 4) {
            /* DM2_1BAAD asks DM2_query_1c9a_03cf(0xff): a creature stops a
             * missile only while it stands near the tile's centre, and one
             * that leans in from the next tile counts too. */
            int found_x, found_y;
            const uint16_t met = (uint16_t)dm2_runtime_missile_creature_at(
                m->rt, m->dungeon, m->map, x, y, 0xff, &found_x, &found_y);
            unsigned flags;
            if (met == DM2_MIND_NULL || met == DM2_MIND_END) continue;
            flags = mind_ai_flags(m, met);
            if ((flags & 1u) != 0u ? ((flags >> 6) & 3u) < 2u
                                   : (flags & 0x20u) == 0u)
                return 1;
        }
    }
    return 0;
}

/* DM2_1BC29 (_19f0_01d6) */
static int mind_blocks_past_party(DM2_Mind *m, int x, int y)
{
    return mind_party_at(m, x, y) || mind_blocks_missile(m, x, y);
}

/* DM2_1BA1B (IS_TILE_BLOCKING_VISION) */
static int mind_blocks_sight(DM2_Mind *m, int x, int y)
{
    const int raw = mind_tile(m, x, y), kind = raw >> 5;
    if (kind == 0 || kind == 7) return 1;
    if (kind == 6) return (raw & 4) == 0;
    if (kind == 4 && (raw & 7) == 4) {
        const uint16_t door = mind_door_at(m, x, y);
        return door == DM2_MIND_NULL || mind_door_gdat(m, door, 0x0d) == 0u;
    }
    return 0;
}

/* DM2_1c9a_1bae */
static int mind_blocks_shot(DM2_Mind *m, int x, int y)
{
    if (x == m->x && y == m->y) return 0;
    return mind_blocks_missile(m, x, y);
}

static int mind_slope(int across, int along)
{
    return along == 0 ? 0x80 : (across * 64) / along;
}

/* DM2_19f0_0207: a line of tiles from (tx,ty) back to (x,y).  Returns the
 * distance, or 0 when `blocks` stops it. */
static int mind_line(DM2_Mind *m, int x, int y, int tx, int ty,
                     DM2_MindBlocks blocks)
{
    const int adx = abs(tx - x), ady = abs(ty - y);
    const int steep = adx < ady, diagonal = adx == ady;
    const int sx = tx - x > 0 ? -1 : 1, sy = ty - y > 0 ? -1 : 1;
    int cx = tx, cy = ty, slope;
    if (adx + ady <= 1) return 1;
    slope = steep ? mind_slope(cx - x, cy - y) : mind_slope(cy - y, cx - x);
    do {
        if (diagonal) {
            if (blocks(m, cx + sx, cy) && blocks(m, cx, cy + sy)) return 0;
            cx += sx;
            cy += sy;
            if (blocks(m, cx, cy)) return 0;
        } else {
            const int by_x = abs((steep ? mind_slope(cx + sx - x, cy - y)
                                        : mind_slope(cy - y, cx + sx - x)) -
                                 slope);
            const int by_y = abs((steep ? mind_slope(cx - x, cy + sy - y)
                                        : mind_slope(cy + sy - y, cx - x)) -
                                 slope);
            if (by_x < by_y) cx += sx; else cy += sy;
            if (blocks(m, cx, cy)) {
                if (by_x != by_y) return 0;
                cy -= sy;
                cx += sx;
                if (blocks(m, cx, cy)) return 0;
            }
        }
    } while (mind_distance(cx, cy, x, y) > 1);
    return mind_distance(x, y, tx, ty);
}

/* DM2_19f0_0559: turn a quarter towards dir; 0 when already facing it. */
static int mind_turn(DM2_Mind *m, int dir)
{
    const int facing = mind_facing(m);
    int right;
    if (facing == dir) {
        m->slot[0x1a] = 0u;
        m->result = DM2_MIND_YES;
        return 0;
    }
    right = ((dir + 2) & 3) == facing ? mind_randbit(m)
                                      : ((dir - 1) & 3) == facing;
    m->slot[0x1d] = (uint8_t)((facing + (right ? 1 : 3)) & 3);
    m->slot[0x1a] = right ? 0x07u : 0x06u;
    m->result = DM2_MIND_AGAIN;
    return 1;
}

static void mind_target(DM2_Mind *m, int x, int y, int map)
{
    mind_set_slot16(m, 0x18, mind_pack(x, y, map));
}

static int mind_bits(unsigned value)
{
    int count = 0;
    for (; value != 0u; value &= value - 1u) ++count;
    return count;
}

/* COMPUTE_POWER_4_WITHIN(mask, RAND16(bits) + 1) */
static unsigned mind_pick_bit(DM2_Mind *m, unsigned mask)
{
    int skip = mind_rand_n(m, mind_bits(mask));
    while (skip-- > 0) mask &= mask - 1u;
    return mask & (~mask + 1u);
}

/* _2c1d_028c: champion seen from (x,y) in the given rank, or in a random
 * order of near and far pair for 0xff. */
static int mind_hero_at(DM2_Mind *m, int x, int y, int rank)
{
    int dir;
    if (mind_distance(x, y, mind_party_x(m), mind_party_y(m)) > 1)
        return -1;
    if (rank == 0xff)
        return dm2_runtime_ccm_find_hero_at(m->goal, (uint16_t)x,
                                            (uint16_t)y, 0xff);
    dir = mind_vector(m, mind_party_x(m), mind_party_y(m), x, y) & 3;
    {
        /* The first living champion from there on: table1d26d0 as 2c1d_028c
         * and 075f_1bc2 read it (c_move.cpp:2860-2950). */
        static const uint8_t order[8][4] = {
            {0, 1, 3, 2}, {1, 0, 2, 3}, {1, 2, 0, 3}, {2, 1, 3, 0},
            {3, 2, 0, 1}, {2, 3, 1, 0}, {0, 3, 1, 2}, {3, 0, 2, 1}};
        const int row = 2 * dir + (((rank + !(dir & 1)) >> 1) & 1);
        for (int i = 0; i < 4; ++i) {
            const int hero = dm2_runtime_ccm_get_player_at_position(
                m->goal, order[row][i]);
            if (hero >= 0) return hero;
        }
    }
    return -1;
}

static int mind_go(DM2_Mind *m, int mode, int x, int y, int tx, int ty,
                   int dir);

/* The part of DM2_19f0_0891 that looks for something worth stealing. */
static int mind_steal_side(DM2_Mind *m, int x, int y)
{
    int side = -1;
    for (int rank = 0; rank < 4; ++rank) {
        const int hero = mind_hero_at(m, x, y, rank);
        const DM2_V1_Hero *who;
        if (hero < 0) continue;
        who = &m->rt->source_party.hero[hero];
        for (int hand = 1; hand >= 0; --hand) {
            const uint16_t item = (uint16_t)who->item[hand];
            if (item == DM2_MIND_NULL ||
                !mind_can_handle(m, item, 0x0b))
                continue;
            if (side < 0 || mind_randbit(m)) side = who->partypos & 3;
            break;
        }
    }
    return side;
}

/* DM2_19f0_0891: can the creature attack (tx,ty) from (x,y), and if `mode`
 * has 0x80, choose how.  Mode 0/1 the party, 2 a creature, 3 a wall, 4 a
 * door. */
static int mind_attack(DM2_Mind *m, int mode, int x, int y, int tx, int ty,
                       int dir)
{
    const int act = (mode & 0x80) != 0;
    unsigned attacks = m->attacks;
    int distance, side, position, steal = -1;
    mode &= 0x7f;
    if (attacks == 0u) goto no;
    if (tx == -1) {
        tx = x + dm2_v1_dir_dx[dir & 3];
        ty = y + dm2_v1_dir_dy[dir & 3];
    }
    if (!mind_inside(m, tx, ty) || (x != tx && y != ty)) goto no;
    distance = mind_distance(x, y, tx, ty);
    if (distance > 1 && (attacks &= 0x0ff8u) == 0u) goto no;
    if (distance == 0 && (attacks &= 7u) == 0u) goto no;
    if ((int)(m->ai->w20 >> 12) < distance) goto no;
    if (distance == 0) {
        int side_open = 0;
        for (int d = 0; d < 4 && !side_open; ++d)
            side_open = mind_go(m, 0, x, y, x + dm2_v1_dir_dx[d],
                                y + dm2_v1_dir_dy[d], d);
        /* c_1c9a.cpp 19f0_0891, m_1C651: on the target's own square it only
         * fights when there is no way out. */
        if (side_open) goto no;
    }
    if (mode == 2) {
        mind_look(m, tx, ty);
        if (mind_cache_creature(m) == DM2_MIND_END) goto no;
    } else if (mode <= 1 && !mind_party_at(m, tx, ty)) {
        goto no;
    }
    if (distance > 1 &&
        mind_line(m, x, y, tx, ty, mind_blocks_missile) == 0)
        goto no;
    if ((attacks & 4u) != 0u) {
        if (mode <= 1) steal = mind_steal_side(m, x, y);
        if (steal < 0 && (attacks &= ~4u) == 0u) goto no;
    }
    if ((m->flags & 0x200u) != 0u) {
        for (uint16_t at = mind_first_loose(m, tx, ty); at != DM2_MIND_END;
             at = mind_next(m, at))
            if (mind_db(at) == 15 &&
                (mind_word(m, at, 2) & 0x7fu) == 0x0eu) {
                if ((attacks &= 7u) == 0u) goto no;
                break;
            }
    }
    /* c_1c9a.cpp 19f0_0891: do not fight from inside a doorway next to the
     * party. */
    if ((m->flags & 0x4000u) != 0u && m->map == mind_party_map(m) &&
        (m->ai->w0AIFlags & 0x20u) == 0u && (x != m->x || y != m->y) &&
        (mind_tile(m, x, y) >> 5) == 4 &&
        mind_distance(x, y, mind_party_x(m), mind_party_y(m)) < 2 &&
        mind_randdir(m) != 0)
        goto no;
    if (!act) return 1;

    if (dir == -1)
        dir = distance == 0 && mind_party_at(m, tx, ty)
            ? (mind_party_dir(m) + 2) & 3 : mind_vector(m, x, y, tx, ty);
    if (mind_turn(m, dir)) return 1;
    side = mind_randbit(m);
    if (distance <= 1 && (attacks & 7u) != 0u &&
        ((attacks & 0x0ff8u) == 0u || mind_randbit(m))) {
        const int hero = mode <= 1 ? mind_hero_at(m, x, y, 0xff) : -1;
        attacks &= 7u;
        position = hero >= 0
            ? m->rt->source_party.hero[hero].partypos & 3
            : (side + dir + 2) & 3;
    } else {
        attacks &= 0x0ff8u;
        if (mode <= 1 && mind_randdir(m) != 0) {
            int column;
            side = mind_randbit(m);
            column = side ? (dir + 2) & 3 : dir;
            if (dm2_runtime_ccm_get_player_at_position(
                    m->goal, (uint8_t)column) < 0 &&
                dm2_runtime_ccm_get_player_at_position(
                    m->goal, (uint8_t)((column + 3) & 3)) < 0)
                side = 1 - side;
        }
        position = (dir + side) & 3;
    }
    if (attacks == 0u) goto no;
    m->slot[0x1a] = side ? 0x28u : 0x27u;
    switch (mind_pick_bit(m, attacks)) {
    case 0x0001u: m->slot[0x1a] = DM2_CCM_CREATURE_ATTACKS_PARTY; break;
    case 0x0002u: m->slot[0x1a] = 0x26u; break;
    case 0x0004u:
        m->slot[0x1a] = DM2_CCM_STEAL_FROM_CHAMPION;
        m->slot[0x1e] = 0x0bu;
        if (steal >= 0) position = steal;
        break;
    case 0x0008u: m->slot[0x1a] = side ? 0x0fu : 0x0eu; break;
    case 0x0010u: m->slot[0x1e] = 0x80u; break; /* fireball */
    case 0x0020u: m->slot[0x1e] = 0x83u; break; /* dispell */
    case 0x0040u: m->slot[0x1e] = 0x82u; break; /* lightning */
    case 0x0080u: m->slot[0x1e] = 0x87u; break; /* poison cloud */
    case 0x0100u: m->slot[0x1e] = 0x86u; break; /* poison bolt */
    case 0x0200u: m->slot[0x1e] = 0x81u; break; /* poison blob */
    case 0x0400u: m->slot[0x1e] = 0x89u; break; /* push */
    default: m->slot[0x1e] = 0x8au; break;      /* 0x0800 pull */
    }
    mind_target(m, tx, ty, m->map);
    m->slot[0x1b] = (uint8_t)dir;
    m->slot[0x1c] = (uint8_t)position;
    m->slot[0x20] = (uint8_t)mode;
    m->result = DM2_MIND_AGAIN;
    return 1;
no:
    if (act) m->result = DM2_MIND_NO;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Doors                                                                */
/* ------------------------------------------------------------------ */

/* A Zo spell or cloud already on its way to the door. */
static int mind_zo_underway(DM2_Mind *m, int x, int y, int dir, int distance)
{
    for (; distance >= 0; --distance) {
        for (uint16_t at = mind_first_loose(m, x, y); at != DM2_MIND_END;
             at = mind_next(m, at)) {
            const uint16_t w2 = mind_word(m, at, 2);
            if (mind_db(at) == 14 && (w2 == 0xff8du || w2 == 0xff84u)) {
                for (size_t i = 0; i < m->rt->timer_queue.count; ++i) {
                    const DM2_V1_SourceTimer *timer =
                        &m->rt->timer_queue.timers[i];
                    if ((timer->type == 0x1du || timer->type == 0x1eu) &&
                        ((uint16_t)timer->value_a & 0x3fffu) ==
                            (at & 0x3fffu) &&
                        (int)(((uint16_t)timer->value_b >> 10) & 3u) == dir)
                        return 1;
                }
            } else if (mind_db(at) == 15 &&
                       ((w2 & 0x7fu) == 0x0du || (w2 & 0x7fu) == 4u)) {
                return 1;
            }
        }
        x += dm2_v1_dir_dx[dir];
        y += dm2_v1_dir_dy[dir];
    }
    return 0;
}

/* DM2_19f0_0d10: open (mode 0) or close (1, 2) the door on (tx,ty). */
static int mind_door(DM2_Mind *m, int mode, int x, int y, int tx, int ty,
                     int dir)
{
    const int act = (mode & 0x80) != 0;
    unsigned ways;
    uint16_t door, bits;
    int state, distance, outcome = 0, answer;
    mode &= 0x7f;
    ways = m->doors & (mode == 0 ? 0x6fu : 0x73u);
    if (ways == 0u) goto no;
    if (tx == -1) {
        tx = x + dm2_v1_dir_dx[dir & 3];
        ty = y + dm2_v1_dir_dy[dir & 3];
    } else if (x == tx && y == ty) {
        goto no;
    } else if (dir == -1) {
        dir = mind_vector(m, x, y, tx, ty);
    }
    if (!mind_inside(m, tx, ty) || (x != tx && y != ty)) goto no;
    mind_look(m, tx, ty);
    if ((m->cache_tile >> 5) != 4 ||
        (door = mind_door_at(m, tx, ty)) == DM2_MIND_NULL)
        goto no;
    state = m->cache_tile & 7;
    if (mode != 0 && state == 5) goto no;
    distance = mind_distance(x, y, tx, ty);
    if (state == (mode == 0 ? 0 : 4)) {
        outcome = 1;
        goto decide;
    }
    bits = mind_word(m, door, 2);
    if (mode == 2 && (bits & 0x1000u) == 0u) goto no;
    if ((bits & 0x0400u) != 0u) {
        const int opening = (bits & 0x0200u) != 0u;
        if (opening == (mode == 0)) {
            outcome = 2;
            goto decide;
        }
        if (mode == 0 && (ways &= 0xf3u) == 0u) goto no;
    }
    {
        const int pressable = (bits & 0x2040u) != 0u;
        const int burns = mode == 0 && (ways & 4u) != 0u &&
            (bits & 0x80u) != 0u;
        if (distance == 1) {
            if (!((ways & 3u) != 0u && pressable) && !burns &&
                !(mode == 0 && (ways & 8u) != 0u && (bits & 0x100u) != 0u) &&
                (ways & 0x40u) == 0u)
                goto no;
        } else if ((int)(m->ai->w20 >> 12) < distance ||
                   (!((ways & 1u) != 0u && pressable) && !burns) ||
                   mind_line(m, x, y, tx, ty, mind_blocks_missile) == 0) {
            goto no;
        }
    }
    if ((ways & 1u) != 0u && mind_zo_underway(m, x, y, dir, distance))
        outcome = 2;
decide:
    if (outcome != 0 && mode == 2) goto no;
    if (!act) return 1;
    if (outcome == 1) {
        m->result = DM2_MIND_YES;
        return 1;
    }
    if (outcome == 2) {
        m->slot[0x1a] = 0u;
        m->result = DM2_MIND_AGAIN;
        return 1;
    }
    if (mind_turn(m, dir)) return 1;
    if ((ways & 0x20u) != 0u) {
        uint8_t *record = dm2_v1_record_pool_address_mut(
            &m->rt->record_pools, (int16_t)door);
        ways &= ~0x20u;
        if (mode == 0 && record)
            dm2_runtime_record_wr16(
                m->rt, record + 2,
                (uint16_t)(mind_word(m, door, 2) | 0x1000u));
    }
    if (distance > 1) ways &= 5u;
    if ((ways & 0x42u) != 0u &&
        ((ways & 0xbdu) == 0u || mind_randdir(m) != 0)) {
        m->slot[0x1a] = 0x0bu;
    } else if ((ways & 1u) != 0u &&
               ((ways & 0xbcu) == 0u || mind_randdir(m) == 0)) {
        m->slot[0x1a] = mind_randbit(m) ? 0x28u : 0x27u;
        m->slot[0x1e] = mode == 0 ? 0x8du : 0x84u; /* Zo */
    } else {
        const uint16_t attacks = m->attacks;
        if ((ways & 8u) != 0u && (attacks & 1u) != 0u &&
            ((ways & 0xb4u) == 0u || mind_randbit(m)))
            m->attacks &= 1u;
        else if ((ways & 4u) != 0u)
            m->attacks &= 0x50u;
        else
            goto no;
        answer = mind_attack(m, 0x84, x, y, tx, ty, dir);
        m->attacks = attacks;
        return answer;
    }
    mind_target(m, tx, ty, m->map);
    m->slot[0x1b] = m->slot[0x1d] = (uint8_t)dir;
    m->slot[0x1c] = (uint8_t)((mind_randbit(m) + dir) & 3);
    m->slot[0x20] = (uint8_t)mode;
    m->result = DM2_MIND_AGAIN;
    return 1;
no:
    if (act) m->result = DM2_MIND_NO;
    return 0;
}

/* DM2_19f0_13aa: is a missile coming at (x,y)?  The creature does not look
 * behind itself. */
static int mind_missile_coming(DM2_Mind *m, int x, int y)
{
    for (int dir = 0; dir < 4; ++dir) {
        int cx = x, cy = y;
        if ((m->flags & 0x400u) == 0u &&
            (mind_word(m, (uint16_t)m->handle, 10) & 0x80u) != 0u) {
            if ((mind_rand(m) & 7) != 0) continue;
        } else if ((m->flags & 0x400u) == 0u &&
                   (m->ai->w0AIFlags & 4u) == 0u && x == m->x && y == m->y &&
                   dir == ((mind_facing(m) + 2) & 3) &&
                   (mind_rand(m) & 7) != 0) {
            continue;
        }
        for (int step = 0; step < 3; ++step) {
            cx += dm2_v1_dir_dx[dir];
            cy += dm2_v1_dir_dy[dir];
            if (!mind_inside(m, cx, cy)) break;
            for (uint16_t at = mind_first_loose(m, cx, cy);
                 at != DM2_MIND_END; at = mind_next(m, at)) {
                const uint8_t *record;
                DM2_V1_ImpactAttackReceipt impact;
                if (mind_db(at) != 14 || !(record = mind_at(m, at))) continue;
                for (size_t i = 0; i < m->rt->timer_queue.count; ++i) {
                    const DM2_V1_SourceTimer *timer =
                        &m->rt->timer_queue.timers[i];
                    const unsigned word = (uint16_t)timer->value_b;
                    if ((timer->type != 0x1du && timer->type != 0x1eu) ||
                        ((uint16_t)timer->value_a & 0x3fffu) !=
                            (at & 0x3fffu))
                        continue;
                    if ((int)((word >> 10) & 3u) == ((dir + 2) & 3) &&
                        dm2_runtime_missile_impact(m->rt, record, &impact) &&
                        impact.impactAttack != 0)
                        return 1;
                    break;
                }
            }
            if ((cx != m->x || cy != m->y) && mind_blocks_missile(m, cx, cy))
                break;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Walking                                                              */
/* ------------------------------------------------------------------ */

/* CREATURE_CHECK__1c9a_1a48(1, stat): sides that a text record on the tile
 * under test closes for creatures of this kind; -1 without one. */
static int mind_text_sides(DM2_Mind *m, unsigned stat)
{
    if ((m->cache_tile & 0x10) == 0) return -1;
    for (uint16_t at = mind_first(m, m->cache_x, m->cache_y);
         at != DM2_MIND_END && mind_db(at) <= 3; at = mind_next(m, at)) {
        const uint16_t w2 = mind_word(m, at, 2);
        const unsigned index = w2 >> 3, use = (index >> 9) & 0x0fu;
        if (mind_db(at) != 2 || (w2 & 6u) != 4u) continue;
        if ((use == 1u || (use == 2u && (w2 & 1u) != 0u)) &&
            (stat & (1u << ((index >> 5) & 0x0fu))) != 0u)
            return (int)(index & 0x1fu);
    }
    return -1;
}

/* CREATURE_1c9a_1b16: a text record that names this kind of creature. */
static int mind_text_mark(DM2_Mind *m, int use, int who)
{
    if ((m->cache_tile & 0x10) == 0) return -1;
    for (uint16_t at = mind_first(m, m->cache_x, m->cache_y);
         at != DM2_MIND_END && mind_db(at) <= 3; at = mind_next(m, at)) {
        const uint16_t w2 = mind_word(m, at, 2);
        const unsigned index = w2 >> 3;
        if (mind_db(at) == 2 && (w2 & 6u) == 4u &&
            (int)((index >> 9) & 0x0fu) == use &&
            (int)((index >> 5) & 0x0fu) == who)
            return (int)(index & 0x1fu);
    }
    return -1;
}

/* DM_LOCATE_OTHER_LEVEL from the map under test. */
static int mind_other_level(DM2_Mind *m, int delta, int *x, int *y)
{
    DM2_V1_SkprojectMapDescriptor maps[DM2_V1_MAX_LEVELS];
    uint8_t candidates[DM2_V1_MAX_LEVELS + 1];
    uint16_t count = 0;
    int16_t tx = (int16_t)*x, ty = (int16_t)*y;
    const int level = (int)m->dungeon->map_level_number[m->map] + delta;
    int target;
    if (m->dungeon->level_count > DM2_V1_MAX_LEVELS ||
        !dm2_runtime_build_locate_map_descriptors(m->rt, m->dungeon, m->map,
                                                  *x, *y, maps))
        return -1;
    for (int i = 0; i < m->dungeon->level_count; ++i)
        if ((int)m->dungeon->map_level_number[i] == level)
            candidates[count++] = (uint8_t)i;
    if (count == 0u) return -1;
    candidates[count++] = 0xffu;
    target = dm2_v1_skproject_locate_other_level(
        maps, (uint16_t)m->dungeon->level_count, (int16_t)m->map,
        (int16_t)delta, &tx, &ty, candidates, count, 0, NULL, NULL);
    if (target < 0 || target >= m->dungeon->level_count || tx < 0 || ty < 0 ||
        tx >= m->dungeon->level_widths[target] ||
        ty >= m->dungeon->level_heights[target])
        return -1;
    *x = tx;
    *y = ty;
    return target;
}

/* DM2_query_0cee_06dc: the way a staircase runs. */
static int mind_stair_side(DM2_Mind *m, int x, int y)
{
    const int across = (mind_tile(m, x, y) & 8) == 0;
    const int kind = mind_tile(m, x + dm2_v1_dir_dx[across],
                               y + dm2_v1_dir_dy[across]) >> 5;
    return across + (kind == 0 || kind == 3 ? 2 : 0);
}

/* Kind of the tile in the cache, as bits of AI word 10; -1 forbidden. */
static int mind_tile_kind(DM2_Mind *m, int mode, int doors, int ladder)
{
    const int raw = m->cache_tile;
    switch (raw >> 5) {
    case 0: return 0x0001;
    case 1: return 0x0002;
    case 2:
        if ((raw & 8) == 0) return 0x0006;
        if ((raw & 1) != 0) return 0x8024;
        return ladder ? 0x000c : 0x800c;
    case 3: return 0x0100;
    case 4: {
        const int state = raw & 7;
        uint16_t door, bits;
        if ((state == 0 && mode != 4 && mode != 5) || state == 5)
            return 0x0002;
        if (state == 4) return 0x4200;
        door = mind_door_at(m, m->cache_x, m->cache_y);
        bits = door == DM2_MIND_NULL ? 0u : mind_word(m, door, 2);
        if (doors && (bits & 0x0400u) != 0u)
            return (bits & 0x0200u) != 0u ? 0x0002 : 0x4200;
        if ((bits & 0x0600u) == 0x0400u) return 0x0200;
        return state > ((bits & 0x20u) != 0u
                            ? (m->ai->w0AIFlags >> 6) & 3 : 1)
            ? 0x4200 : 0x0002;
    }
    case 5: {
        uint16_t at;
        unsigned scope;
        if ((raw & 8) == 0) {
            if (!mind_teleporter_detail(m, m->cache_x, m->cache_y))
                return 0x0402;
            m->detail_valid = 1;
            return mind_allowed_on(m, m->detail_map) ? 0x2000 : -1;
        }
        at = mind_first(m, m->cache_x, m->cache_y);
        if (at == DM2_MIND_END || mind_db(at) != 1) return -1;
        scope = (mind_word(m, at, 2) >> 13) & 3u;
        return scope == 1u || scope == 3u ? 0x0400 : 0x0002;
    }
    case 6:
        if ((raw & 4) != 0) return 0x0002;
        return (raw & 1) != 0 ? 0x0080 : 0x0040;
    default: return -1;
    }
}

static int mind_missile_dir(DM2_Mind *m, uint16_t missile, int *energy)
{
    for (size_t i = 0; i < m->rt->timer_queue.count; ++i) {
        const DM2_V1_SourceTimer *timer = &m->rt->timer_queue.timers[i];
        const unsigned word = (uint16_t)timer->value_b;
        if ((timer->type == 0x1du || timer->type == 0x1eu) &&
            ((uint16_t)timer->value_a & 0x3fffu) == (missile & 0x3fffu)) {
            *energy = (int)(word >> 12);
            return (int)((word >> 10) & 3u);
        }
    }
    return -1;
}

/* CREATURE_GO_THERE (DM2_CREATURE_GO_THERE, SKULLWIN/c_1c9a.cpp): may the
 * creature step from (x,y) to (tx,ty), and with 0x80 set, which command does
 * it.  dir 0..3 or -1 from the vector, 4 up, 5 down, 6 already there.
 * The tile reached is left in the cache. */
static int mind_go_inner(DM2_Mind *m, int mode, int x, int y, int tx, int ty,
                         int dir)
{
    static const uint8_t look_only[9] = {0, 0, 0, 1, 0, 0, 0, 1, 1};
    const int act = (mode & 0x80) != 0;
    const int doors = mode & 0x40;
    const int fight = (mode & 0x20) != 0;
    const int start_map = m->map;
    int own = 0, face = dir, command = -1, ladder = 0, attackable = 0;
    int kind = 0, ok = 0, facing;
    mode &= 0x1f;
    if (mode == 2 || mode > 8) goto done;
    if (!look_only[mode] && m->moves == 0u) goto done;
    if (dir == 6) {
        face = mind_facing(m);
    } else if (dir < 4) {
        if (tx == -1) {
            tx = x + dm2_v1_dir_dx[dir & 3];
            ty = y + dm2_v1_dir_dy[dir & 3];
        } else {
            own = x == tx && y == ty;
            if (!own && dir == -1) dir = face = mind_vector(m, x, y, tx, ty);
        }
    } else {
        DM2_V1_SkprojectFindLadderSourceReceipt found;
        const int raw = mind_tile(m, x, y);
        int target_map, rule = 0;
        memset(&found, 0, sizeof(found));
        if ((m->moves & 0x2000u) == 0u) goto done;
        if ((raw >> 5) == 3) {
            if ((raw & 4) == 0 ? dir == 5 : dir == 4) {
                command = dir == 5 ? 0x36 : 0x35;
                face = (mind_stair_side(m, x, y) + 2) & 3;
                rule = 0x100;
            }
        } else if ((raw >> 5) == 2 && dir == 5 && (raw & 8) != 0 &&
                   (raw & 1) == 0) {
            command = 0x38;
            face = mind_facing(m);
            rule = 8;
        } else if (((raw >> 5) == 1 || (raw >> 5) == 2 || (raw >> 5) == 5 ||
                    (raw >> 5) == 6) && (raw & 2) != 0) {
            if (dm2_v1_skproject_find_ladder_around_source(
                    m->dungeon, &m->rt->record_pools, m->loader, m->map, x, y,
                    dir == 4 ? -1 : 1, DM2_V1_SKPROJECT_LADDER_SOURCE_DOS,
                    &found) >= 0 && found.found) {
                face = found.direction & 3;
                command = dir == 4 ? 0x39 : 0x3a;
                rule = 0x100;
            } else {
                command = 0x37;
                face = mind_facing(m);
                rule = 0x10;
            }
        }
        if ((m->moves & rule) == 0) goto done;
        tx = x;
        ty = y;
        if (found.found && found.actuator_record != DM2_MIND_NULL &&
            found.actuator_record != 0u &&
            mind_db((uint16_t)found.actuator_record) == 3) {
            const uint16_t lift = (uint16_t)found.actuator_record;
            const uint16_t w6 = mind_word(m, lift, 6);
            tx = (w6 >> 6) & 0x1f;
            ty = (w6 >> 11) & 0x1f;
            target_map = mind_word(m, lift, 2) >> 7;
            if (target_map >= m->dungeon->level_count) goto done;
        } else {
            target_map = mind_other_level(m, dir == 4 ? -1 : 1, &tx, &ty);
            if (target_map < 0) goto done;
            if (command == 0x37) {
                const int below = dm2_v1_dungeon_get_tile_raw(
                    m->dungeon, target_map, tx, ty);
                if (below < 0 || ((below >> 5) & 7) != 2 || (below & 8) == 0)
                    goto done;
            }
        }
        if (!mind_allowed_on(m, target_map)) goto done;
        ladder = 1;
        m->map = target_map;
        x = y = -1;
    }
    if (!mind_inside(m, tx, ty)) goto done;
    mind_look(m, tx, ty);
    if (mode == 3) {
        ok = (m->cache_tile >> 5) != 0 &&
            !((m->cache_tile >> 5) == 6 && (m->cache_tile & 5) == 0);
        goto done;
    }
    if (mode == 7) {
        ok = !mind_blocks_sight(m, tx, ty);
        goto done;
    }
    if (mode == 8) goto done; /* sound spreading, not used by creatures */
    if (m->avoid != 0u && dir != 6) {
        const int closed = mind_text_sides(m, m->avoid);
        if (closed != -1 && (closed & (1 << ((dir + 2) & 3))) != 0) goto done;
    }
    if ((mode == 4 || mode == 5) && m->ai->ArmorClass == 0xffu) mode = 0;
    kind = mind_tile_kind(m, mode, doors, ladder);
    if (kind < 0 || (kind &= m->moves) == 0) goto done;
    if (mode == 1 && mind_distance(tx, ty, mind_party_x(m),
                                   mind_party_y(m)) <= 1)
        goto done;
    {
        unsigned need = mind_party_at(m, tx, ty) ? 0x0800u : 0u;
        if (!own) {
            const uint16_t other = mind_cache_creature(m);
            if (other != DM2_MIND_END) {
                const DM2_AIDefinition *ai = mind_ai_of(m, other);
                if (!doors || !ai || ai->w10 == 0u) {
                    if (fight && !ladder)
                        attackable = mind_can_handle(m, other, 9);
                    if (!attackable) need |= 0x1000u;
                }
            }
        }
        if ((need & m->moves) != need) goto done;
    }
    if (mode == 4 || mode == 5) {
        int stunned = 0;
        for (uint16_t at = mind_first_loose(m, tx, ty); at != DM2_MIND_END;
             at = mind_next(m, at)) {
            if (mind_db(at) == 15) {
                const int cloud = mind_word(m, at, 2) & 0x7f;
                if (cloud == 0x0e) stunned = 1;
                if (cloud == 7 && dm2_runtime_mind_cloud_damage(
                                      m->rt, at, m->handle) != 0)
                    goto done;
            } else if (mind_db(at) == 14 && (tx != m->x || ty != m->y)) {
                DM2_V1_ImpactAttackReceipt impact;
                int energy = 0;
                const int flight = mind_missile_dir(m, at, &energy);
                if (flight >= 0 && flight != (dir == 6 ? face : dir) &&
                    dm2_runtime_missile_impact(m->rt, mind_at(m, at),
                                               &impact) &&
                    impact.impactAttack != 0)
                    goto done;
            }
        }
        if (mode == 5 && !stunned && mind_missile_coming(m, tx, ty))
            goto done;
    }
    /* c_1c9a.cpp: such a creature keeps out of the doorway in front of the
     * party unless one draw in four lets it through. */
    if (!own && m->map == mind_party_map(m) &&
        (m->flags & 0x4000u) != 0u && (m->ai->w0AIFlags & 0x20u) == 0u &&
        (m->cache_tile >> 5) == 4 &&
        mind_distance(tx, ty, mind_party_x(m), mind_party_y(m)) < 2 &&
        (m->x != x || m->y != y || mind_randdir(m) != 0))
        goto done;
    ok = 1;
    if (!ladder && kind != 0x0400) {
        if (own) goto done;
        if (kind == 0x4000)
            return mind_door(m, act ? 0x80 : 0, x, y, tx, ty, face);
        if ((kind & 0x8000) != 0) {
            const uint16_t moves = m->moves;
            ok = 0;
            if (mode != 6) {
                m->moves &= 0x7db7u;
                ok = mind_go(m, mode | doors, tx, ty,
                             tx + dm2_v1_dir_dx[face & 3],
                             ty + dm2_v1_dir_dy[face & 3], face);
                m->moves = moves;
                if (ok) command = 0x05;
            }
            if (!ok && (m->moves & 8u) != 0u) {
                m->moves &= 0x7fffu;
                ok = mind_go(m, mode | doors, x, y, tx, ty, face);
                m->moves = moves;
                if (ok) command = 0x38;
            }
            if (!ok) m->blocked_jump = 1;
        }
        goto done;
    }
    {
        int to_map = m->map, to_x = tx, to_y = ty, turned = 0, sound = 0;
        const int here = m->map;
        (void)dm2_runtime_record_tile_destination(
            m->rt, m->dungeon, m->handle, mind_facing(m), &to_map, &to_x,
            &to_y, &turned, &sound);
        if (to_map == m->map && to_x == tx && to_y == ty) goto done;
        if (to_map != m->map && ((m->moves & 0x2000u) == 0u ||
                                 !mind_allowed_on(m, to_map))) {
            ok = 0;
            goto done;
        }
        m->map = to_map;
        ok = mind_go(m, mode | doors, to_x, to_y, to_x, to_y, 6);
        m->map = here;
    }
done:
    if (!act) goto leave;
    if (!ok) {
        m->result = DM2_MIND_NO;
        goto leave;
    }
    if (own) {
        m->result = DM2_MIND_YES;
        goto leave;
    }
    if (attackable && mind_attack(m, 0x82, x, y, tx, ty, -1)) goto leave;
    if ((m->doors & 0x20u) != 0u && x >= 0) {
        for (int side = 0; side < 4; ++side) {
            const int nx = x + dm2_v1_dir_dx[side];
            const int ny = y + dm2_v1_dir_dy[side];
            if (side != face && (mind_tile(m, nx, ny) >> 5) == 4 &&
                mind_door(m, 0x82, x, y, nx, ny, side))
                goto leave;
        }
    }
    if (mode == 6) {
        face = (face + 2) & 3;
        command = 0x09;
    } else if (command == -1) {
        command = mind_distance(x, y, tx, ty) > 1 ? 0x01 : 0x02;
    }
    facing = mind_facing(m);
    if (facing != face && (((face + 2) & 3) == facing || command != 0x02)) {
        if ((mode != 4 && mode != 5) || (m->flags & 0x100u) != 0u ||
            mind_randdir(m) == 0) {
            (void)mind_turn(m, face);
            goto leave;
        }
        command = 0x09;
    } else if (facing != face && command != 0x09) {
        command = ((facing + 1) & 3) == face ? 0x04 : 0x03;
    } else {
        int proven = 0;
        if ((dm2_v1_ccm_dispatch_timing_flags(
                 (uint8_t)m->start_command, &proven) & 2u) != 0u &&
            proven && mode != 6 && !ladder)
            command = 0;
    }
    mind_target(m, tx, ty, m->map);
    m->slot[0x1b] = (uint8_t)dir;
    m->slot[0x1d] = (uint8_t)face;
    m->slot[0x20] = (uint8_t)mode;
    m->slot[0x1a] = (uint8_t)command;
    m->result = DM2_MIND_AGAIN;
leave:
    m->map = start_map;
    return ok;
}

static int mind_go(DM2_Mind *m, int mode, int x, int y, int tx, int ty,
                   int dir)
{
    int answer = 0;
    if (m->depth < 12) {
        ++m->depth;
        answer = mind_go_inner(m, mode, x, y, tx, ty, dir);
        --m->depth;
    }
    return answer;
}

/* ------------------------------------------------------------------ */
/* Items and wall switches                                              */
/* ------------------------------------------------------------------ */

static uint16_t mind_possession(DM2_Mind *m, uint16_t creature)
{
    const uint16_t head = mind_word(m, creature, 2);
    return head == DM2_MIND_NULL ? DM2_MIND_END : head;
}

static int mind_is_chest(uint16_t item)
{
    return mind_db(item) == 9 && dm2_v1_runtime_floor_object_is_chest(item);
}

static int mind_is_carried(uint16_t item)
{
    const int type = mind_db(item);
    return type > 4 && type < 14;
}

/* CREATURE_CAN_HANDLE_ITEM_IN */
static uint16_t mind_find_item(DM2_Mind *m, int mask, uint16_t at, int side)
{
    for (int hop = 0; at != DM2_MIND_END && hop < 512;
         ++hop, at = mind_next(m, at))
        if (mind_is_carried(at) && (side == -1 || mind_side(at) == side) &&
            mind_can_handle(m, at, mask))
            return at;
    return DM2_MIND_END;
}

/* DM2_query_48ae_01af: the quarters of a table that can be reached from the
 * side it is seen from. */
static unsigned mind_table_sides(unsigned word, int dir)
{
    if ((word & 0x0600u) != 0x0400u) return 0x0fu;
    if ((word & 0x0fu) == 0u || (word & 0x0fu) > 4u) return 0u;
    return (uint8_t)dm2_v1_table_1d2660[((word & 0x0fu) - 1u) * 4u +
                                        (unsigned)(dir & 3)];
}

/* DM2_19f0_2024: something the creature wants inside a chest or in another
 * creature's hands.  Returns the quarter, plus 8 for a creature; -1 none. */
static int mind_item_inside(DM2_Mind *m, uint16_t owner, int mask, int dir,
                            int depth)
{
    unsigned sides = 0x0fu;
    int answer;
    uint16_t at;
    if (depth > 8) return -1;
    if ((m->items & 0x10u) != 0u && mind_is_chest(owner)) {
        answer = mind_side(owner);
    } else if (mind_db(owner) == 4) {
        const DM2_AIDefinition *ai = mind_ai_of(m, owner);
        const int still = ai && (ai->w0AIFlags & 1u) != 0u;
        if (!ai || (m->items & (still ? 8u : 0x20u)) == 0u) return -1;
        answer = 8;
        if (still) sides = mind_table_sides(ai->w30, dir);
    } else {
        return -1;
    }
    at = mind_possession(m, owner);
    for (int hop = 0; at != DM2_MIND_END && hop < 512;
         ++hop, at = mind_next(m, at)) {
        if (((sides >> mind_side(at)) & 1u) == 0u) continue;
        if (mind_can_handle(m, at, mask) ||
            mind_item_inside(m, at, mask, dir, depth + 1) != -1)
            return answer == 8 ? 8 + mind_side(at) : answer;
    }
    return -1;
}

/* Ornament of a wall text or wall actuator (QUERY_CLS2_FROM_RECORD). */
static int mind_wall_ornament(DM2_Mind *m, uint16_t record)
{
    if (mind_db(record) == 2) {
        const uint16_t w2 = mind_word(m, record, 2);
        const unsigned use = (w2 >> 11) & 0x1fu;
        return ((w2 >> 1) & 3u) == 1u &&
                (use == 0u || use == 2u || use == 5u || use == 0x0du)
            ? (int)((w2 >> 3) & 0xffu) : 0xff;
    }
    if (mind_db(record) == 3) {
        uint8_t ornaments[16];
        const int ordinal = mind_word(m, record, 4) >> 12;
        const int count = dm2_v1_dungeon_get_map_wall_gfx_list(
            m->dungeon, m->map, ornaments, (int)sizeof(ornaments));
        return ordinal > 0 && ordinal <= count ? ornaments[ordinal - 1] : 0xff;
    }
    return 0xff;
}

static int mind_is_alcove(DM2_Mind *m, uint16_t record)
{
    DM2_V1_WallOrnateAlcoveTypeReceipt alcove;
    const int ornament = mind_wall_ornament(m, record);
    return ornament != 0xff &&
        dm2_v1_GET_WALL_ORNATE_ALCOVE_TYPE(m->loader, (uint8_t)ornament,
                                           &alcove) &&
        alcove.valid && alcove.alcove_type == 1u;
}

/* DM2_19f0_2165: pick something up (mode 0) or put something down (mode 1)
 * on (tx,ty), from the creature's own tile or the one next to it. */
static int mind_items(DM2_Mind *m, int mode, int x, int y, int tx, int ty,
                      int dir, int mask)
{
    static const uint8_t put_down[4] = {0x29u, 0x2au, 0x2eu, 0x2du};
    const int act = (mode & 0x80) != 0;
    int own = 0, command = -1, side = 0;
    uint16_t at;
    mode &= 0x7f;
    if (m->items == 0u) goto no;
    if (tx == -1) {
        tx = x + dm2_v1_dir_dx[dir & 3];
        ty = y + dm2_v1_dir_dy[dir & 3];
    } else {
        own = x == tx && y == ty;
        if (!own && dir == -1) dir = mind_vector(m, x, y, tx, ty);
    }
    if (!mind_inside(m, tx, ty)) goto no;
    mind_look(m, tx, ty);
    if (mode == 0 && (m->cache_tile & 0x10) == 0) goto no;
    if ((m->cache_tile >> 5) != 0) {
        if (m->item_scan == 0xff) {
            m->item_scan = 0;
            m->item_side[0] = 0xff;
        }
        if (!own && mind_party_at(m, tx, ty)) goto no;
        if ((m->items & (own ? 1u : 0x2au)) == 0u) goto no;
        if (mode == 1) {
            if (!own) command = 0x17;
        } else {
            at = mind_first_loose(m, tx, ty);
            for (; at != DM2_MIND_END; at = mind_next(m, at)) {
                if (mind_db(at) < 4 || mind_db(at) >= 14) continue;
                side = mind_side(at);
                if (mind_db(at) == 4 || !mind_can_handle(m, at, mask))
                    side = mind_item_inside(m, at, mask, dir, 0);
                if (side == -1) continue;
                if (side >= 8) {
                    command = 0x18;
                    side &= 3;
                    break;
                }
                if (m->item_side[0] == 0xff) {
                    unsigned open = own ? (dir == -1 ? 0x0fu : 3u) : 0x0cu;
                    int quarter = dir == -1 ? 0 : dir;
                    for (int i = 0; i < 4; ++i, open >>= 1) {
                        m->item_side[quarter] = (int)(open & 1u);
                        quarter = (quarter + 1) & 3;
                    }
                }
                if (m->item_side[side] != 0) break;
                m->item_scan = 1;
            }
            if (at == DM2_MIND_END) goto no;
        }
    } else {
        if (m->item_scan == 0xff) {
            m->item_scan = 0;
            m->item_alcove = 0;
            m->item_first = DM2_MIND_END;
            if (!own && (m->items & 4u) != 0u) {
                m->item_side[0] = (dir + 2) & 3;
                for (at = mind_first(m, tx, ty);
                     at != DM2_MIND_END && mind_db(at) <= 3;
                     at = mind_next(m, at)) {
                    if (!mind_is_alcove(m, at)) continue;
                    if (mind_side(at) == m->item_side[0]) m->item_alcove = 1;
                    else m->item_scan = 1;
                }
                m->item_first = at;
            }
        }
        if (m->item_alcove == 0) goto no;
        if (mode == 1) {
            command = 0x19;
        } else {
            command = 0x1a;
            side = m->item_side[0];
            for (at = m->item_first; at != DM2_MIND_END;
                 at = mind_next(m, at))
                if (mind_side(at) == side && mind_db(at) != 4 &&
                    mind_db(at) < 14 &&
                    (mind_can_handle(m, at, mask) ||
                     mind_item_inside(m, at, mask, dir, 0) != -1))
                    break;
            if (at == DM2_MIND_END) goto no;
        }
    }
    if (!act) return 1;
    if (dir == -1) dir = mind_facing(m);
    if (!own && mind_turn(m, dir)) return 1;
    m->slot[0x1d] = (uint8_t)dir;
    if (mode != 1) {
        if (command == -1) {
            const int turn = (side - dir + 1) & 3;
            if (!own) {
                command = turn < 2 ? 0x2b : 0x2c;
            } else {
                command = turn < 2 ? 0x0c : 0x0d;
                if (turn == 0) dir = (dir + 3) & 3;
                if (turn == 3) dir = (dir + 1) & 3;
                m->slot[0x1d] = (uint8_t)dir;
                if ((m->flags & 0x1000u) != 0u && dir != mind_facing(m)) {
                    (void)mind_turn(m, dir);
                    return 1;
                }
            }
        }
    } else if (command == 0x19) {
        side = dir;
    } else if (command == 0x17) {
        const DM2_AIDefinition *ai = mind_ai_of(m, mind_cache_creature(m));
        const unsigned sides = ai ? mind_table_sides(ai->w30, dir) : 0u;
        unsigned pick;
        if (sides == 0u) goto no;
        pick = mind_pick_bit(m, sides);
        for (side = 0; (pick & 1u) == 0u; pick >>= 1) ++side;
    } else {
        const int half = mind_randbit(m) + (own ? 0 : 2);
        side = (dir + half) & 3;
        command = put_down[half];
    }
    mind_target(m, m->cache_x, m->cache_y, m->cache_map);
    m->slot[0x1c] = (uint8_t)side;
    m->slot[0x1e] = (uint8_t)mask;
    m->slot[0x20] = (uint8_t)mode;
    m->slot[0x1a] = (uint8_t)command;
    m->result = DM2_MIND_AGAIN;
    return 1;
no:
    if (act) m->result = DM2_MIND_NO;
    return 0;
}

/* DM2_19f0_266c: the actuator on that side of the wall which would answer.
 * A key hole that fits wins over the ones around it. */
static uint16_t mind_wall_actuator(DM2_Mind *m, uint16_t at, int side,
                                   int mode, int mask)
{
    uint16_t found = DM2_MIND_NULL;
    for (; at != DM2_MIND_END && mind_db(at) <= 3; at = mind_next(m, at)) {
        const unsigned type = mind_word(m, at, 2) & 0x7fu;
        if (mind_db(at) != 3 || mind_side(at) != side || type == 0u ||
            type == 0x26u)
            continue;
        found = at;
        if (type == 0x1au &&
            mode == ((mind_word(m, at, 4) & 4u) != 0u ? 2 : 1) &&
            mind_can_handle(m, at, mask))
            break;
    }
    return found;
}

/* DM2_19f0_2723 */
static int mind_wall_answers(DM2_Mind *m, uint16_t actuator, int mode,
                             int mask, int wanted)
{
    const uint16_t w2 = mind_word(m, actuator, 2);
    const uint16_t w4 = mind_word(m, actuator, 4);
    switch (w2 & 0x7fu) {
    case 0x01: case 0x18: case 0x4a: return mode == 0;
    case 0x02: return mode == 0 && mask != 0xffff;
    case 0x03: return mode == 0 && mind_can_handle(m, actuator, mask);
    case 0x17: return mode == 0 && ((w4 & 4u) == 0u) != (wanted != 0);
    case 0x1a: return mode == ((w4 & 4u) != 0u ? 2 : 1) &&
        mind_can_handle(m, actuator, mask);
    case 0x1b: return mode == 1 && (w2 & 0x80u) != 0u &&
        mind_can_handle(m, actuator, mask);
    default: return 0;
    }
}

/* DM2_19f0_2813: press or feed a wall switch that is meant for creatures. */
static int mind_wall(DM2_Mind *m, int mode, int x, int y, int tx, int ty,
                     int dir, int mask)
{
    const int act = (mode & 0x80) != 0;
    uint16_t at, sign = DM2_MIND_NULL, w4;
    mode &= 0x7f;
    if ((m->walls & 1u) == 0u) goto no;
    if (tx == -1) {
        tx = x + dm2_v1_dir_dx[dir & 3];
        ty = y + dm2_v1_dir_dy[dir & 3];
    } else if (x == tx && y == ty) {
        goto no;
    }
    if (!mind_inside(m, tx, ty) || (x != tx && y != ty)) goto no;
    if (dir == -1) dir = mind_vector(m, x, y, tx, ty);
    mind_look(m, tx, ty);
    if ((m->cache_tile & 0x10) == 0) goto no;
    for (at = mind_first(m, tx, ty); at != DM2_MIND_END && mind_db(at) <= 3;
         at = mind_next(m, at)) {
        unsigned type;
        if (mind_db(at) != 3 || mind_side(at) != ((dir + 2) & 3)) continue;
        type = mind_word(m, at, 2) & 0x7fu;
        if (type == 0x26u ||
            (type == 0x4au && (mind_word(m, at, 4) & 1u) == 0u)) {
            sign = at;
            break;
        }
    }
    if (sign == DM2_MIND_NULL) goto no;
    w4 = mind_word(m, sign, 4);
    if ((mind_word(m, sign, 2) & 0x7fu) == 0x26u &&
        ((mind_word(m, sign, 2) >> 7) != m->type || (w4 & 4u) == 0u))
        goto no;
    at = mind_wall_actuator(m, mind_first(m, tx, ty), (dir + 2) & 3, mode,
                            mask);
    if (at == DM2_MIND_NULL ||
        !mind_wall_answers(m, at, mode, mask, (w4 >> 3) & 3))
        goto no;
    if (!act) return 1;
    if (mind_turn(m, dir)) return 1;
    mind_target(m, tx, ty, m->map);
    m->slot[0x1b] = m->slot[0x1d] = (uint8_t)dir;
    m->slot[0x1e] = (uint8_t)mask;
    m->slot[0x20] = (uint8_t)mode;
    m->slot[0x1a] = mode == 0 ? 0x2fu : mode == 1 ? 0x30u : 0x31u;
    m->result = mode == 0 && (w4 & 0x18u) < 0x10u ? DM2_MIND_AGAIN
                                                  : DM2_MIND_YES;
    return 1;
no:
    if (act) m->result = DM2_MIND_NO;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Finding the way                                                      */
/* ------------------------------------------------------------------ */

typedef struct {
    uint8_t distance; /* 0 unseen, step + 1 */
    uint8_t dir;
    uint16_t from;    /* packed position */
} DM2_MindNode;

typedef struct {
    int8_t x, y, map;
    uint8_t distance;
} DM2_MindGoalState;

#define DM2_MIND_GRID (32 * 32)

static DM2_MindNode *mind_node(DM2_MindNode **maps, int map, int x, int y)
{
    static DM2_MindNode nowhere;
    if (map < 0 || map >= DM2_V1_MAX_LEVELS || x < 0 || y < 0 || x > 31 ||
        y > 31)
        return &nowhere;
    if (!maps[map])
        maps[map] = (DM2_MindNode *)calloc(DM2_MIND_GRID,
                                           sizeof(DM2_MindNode));
    return maps[map] ? &maps[map][x * 32 + y] : &nowhere;
}

/* DM2_19f0_05e8: attack another creature, or a wall that carries ornament
 * `mask`, along a straight line from (x,y).  Fills the tile to stand on into
 * the cache and the victim into *victim. */
static int mind_other_target(DM2_Mind *m, int mask, DM2_MindNode **maps,
                             uint16_t *victim, int x, int y, int dir,
                             int wall)
{
    const int range = (m->attacks & 0x0ff8u) == 0u ? 1 : m->ai->w20 >> 12;
    const int all = dir == -1;
    if (all) dir = 0;
    for (int last = all ? 3 : dir; dir <= last; ++dir) {
        int cx = x, cy = y, step, hit = 0;
        for (step = 0; step < range; ++step) {
            int raw;
            cx += dm2_v1_dir_dx[dir];
            cy += dm2_v1_dir_dy[dir];
            if (!mind_inside(m, cx, cy)) continue;
            raw = mind_tile(m, cx, cy);
            if ((raw & 0x10) != 0 && (raw >> 5) == 0) {
                if (!wall) break;
                for (uint16_t at = mind_first(m, cx, cy);
                     at != DM2_MIND_END && !hit; at = mind_next(m, at)) {
                    int ornament;
                    uint16_t word = 0u;
                    if ((mind_db(at) != 2 && mind_db(at) != 3) ||
                        mind_side(at) != ((dir + 2) & 3) ||
                        (ornament = mind_wall_ornament(m, at)) == 0xff)
                        continue;
                    hit = dm2_v1_query_gdat_entry_data_index(
                              m->loader, 9, (uint8_t)ornament,
                              DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0xf0, &word) &&
                        word == (uint16_t)mask;
                }
                if (hit) break;
                continue;
            }
            if ((raw & 0x10) != 0 && !wall && (cx != m->x || cy != m->y)) {
                const uint16_t other = mind_creature_at(m, cx, cy);
                if (other != DM2_MIND_NULL &&
                    mind_can_handle(m, other, mask)) {
                    hit = 1;
                    break;
                }
            }
            if (mind_node(maps, m->map, cx, cy)->distance != 0 ||
                mind_blocks_past_party(m, cx, cy))
                break;
        }
        if (!hit) continue;
        /* Stand farther back when that is on the way. */
        {
            const int start = mind_node(maps, m->map, x, y)->distance;
            const int back = (dir + 2) & 3;
            while (++step < range) {
                const int bx = x + dm2_v1_dir_dx[back];
                const int by = y + dm2_v1_dir_dy[back];
                const int far = mind_inside(m, bx, by)
                    ? mind_node(maps, m->map, bx, by)->distance : 0;
                if (far == 0 || far > start ||
                    mind_blocks_past_party(m, bx, by))
                    break;
                x = bx;
                y = by;
            }
        }
        if (!mind_attack(m, wall ? 3 : 2, x, y, cx, cy, dir)) return 0;
        mind_look(m, x, y);
        *victim = mind_pack(cx, cy, m->map);
        return 1;
    }
    return 0;
}

static int mind_shift(void)
{
    const unsigned low = g_dm2_mind_shift & 1u;
    g_dm2_mind_shift = (uint16_t)(g_dm2_mind_shift >> 1);
    if (low != 0u) g_dm2_mind_shift ^= 0xb400u;
    return g_dm2_mind_shift;
}

static int mind_world_distance(DM2_Mind *m, int map, int x, int y)
{
    const int party = mind_party_map(m);
    if (map == party)
        return mind_distance(x, y, mind_party_x(m), mind_party_y(m));
    return mind_distance(m->dungeon->map_offset_x[map] + x,
                         m->dungeon->map_offset_y[map] + y,
                         m->dungeon->map_offset_x[party] + mind_party_x(m),
                         m->dungeon->map_offset_y[party] + mind_party_y(m));
}

/* What the party looks like to a creature when it is invisible or in the
 * dark: 0 seen, otherwise the goal is dropped or shortened. */
static int mind_party_unseen(DM2_Mind *m)
{
    const uint8_t *fixed = m->rt->source_savegames1;
    const int light = m->rt->c_light_receipt.valid
        ? m->rt->c_light_receipt.light_level : 0;
    const int16_t bonus = (int16_t)(uint16_t)(fixed[0] | (fixed[1] << 8));
    const int hidden = fixed[2] != 0u && (m->ai->w0AIFlags & 0x0400u) == 0u;
    const int dark = !hidden && light != 0 && bonus < 0 &&
        (m->ai->w0AIFlags & 0x0800u) == 0u;
    const int sight = m->ai->w20 & 15;
    int distance, draw;
    if (!hidden && !dark) return 0;
    distance = mind_world_distance(m, m->home, m->x, m->y);
    draw = mind_rand(m);
    if ((draw & 0x8000) == 0 &&
        (distance == 0 ||
         (distance == 1 &&
          mind_vector(m, m->x, m->y, mind_party_x(m), mind_party_y(m)) ==
              mind_facing(m))))
        return 0;
    if (distance <= 4) {
        if (hidden) {
            if ((draw & 15) - (4 - distance) <= sight &&
                (draw & 0x4000) == 0)
                return 0;
        } else if (distance * light - ((draw >> 8) & 7) <= sight) {
            return 0;
        }
    }
    return (draw & 0x70) == 0 ? 1 : 2;
}

static void mind_strike_creature(DM2_Mind *m, uint16_t victim, int x, int y,
                                 uint16_t how)
{
    /* DM2_1c9a_19d4 */
    const unsigned type = how & 0x7fffu;
    DM2_V1_CaiiAttackReceipt attack;
    if (type < 6u || type > 0x15u) return;
    memset(&attack, 0, sizeof(attack));
    (void)dm2_v1_caii_attack_creature(
        &m->rt->record_pools, m->dungeon, &m->rt->caii, &m->rt->timer_queue,
        &m->rt->session_rng, m->map, (unsigned long)m->rt->tick_count,
        (int16_t)victim, x, y,
        dm2_v1_runtime_get_party_x(), dm2_v1_runtime_get_party_y(),
        (uint16_t)((type - 6u) | (how & 0x8000u)), 100, 0, &attack);
}

static int mind_at_position(const DM2_MindGoalState *state, int map, int x,
                            int y)
{
    return state->map == map && state->x == x && state->y == y;
}

typedef struct {
    int map;          /* the tile reached, and where the creature stood */
    int x, y;
    int dir;          /* -1 at the start */
    int step;
    int via_map;      /* a teleporter that also counts as reached; -1 none */
    int via_x, via_y;
} DM2_MindStep;

/* First pass of FIND_WALK_PATH: is the goal met by standing on this tile? */
static int mind_goal_here(DM2_Mind *m, DM2_MindCandidate *goal,
                          DM2_MindGoalState *state, DM2_MindNode **maps,
                          const DM2_MindStep *at, int start_x, int start_y)
{
    const uint16_t attacks = m->attacks;
    const int on_party_map = at->map == mind_party_map(m);
    const int px = mind_party_x(m), py = mind_party_y(m);
    int found = 0, value;
    switch (goal->kind) {
    case 0: return 1;
    case 1: case 3: case 11:
        return mind_at_position(state, at->map, at->x, at->y) ||
            (at->via_map >= 0 && mind_at_position(state, at->via_map,
                                                  at->via_x, at->via_y));
    case 2:
        if (goal->w8 == 0u) return mind_party_at(m, at->x, at->y);
        if (goal->w8 == 2u) {
            if (mind_vector(m, px, py, at->x, at->y) != mind_party_dir(m))
                return 0;
            value = mind_line(m, px, py, at->x, at->y, mind_blocks_sight);
            return value > 0 && value <= (int)goal->w10;
        }
        if (goal->w8 == 4u)
            return mind_distance(at->x, at->y, px, py) == (int)goal->w10 &&
                ((at->x != px && at->y != py) ||
                 mind_line(m, px, py, at->x, at->y, mind_blocks_shot) == 0);
        return 0;
    case 4:
        return on_party_map && mind_distance(at->x, at->y, px, py) == 2;
    case 5:
        if (goal->position != DM2_MIND_NOWHERE)
            return mind_at_position(state, at->map, at->x, at->y) ||
                (at->via_map >= 0 && mind_at_position(
                    state, at->via_map, at->via_x, at->via_y));
        if (goal->steps > 0 && (mind_shift() & 7) != 0) return 0;
        value = mind_world_distance(m, at->map, at->x, at->y);
        if (m->dungeon->map_level_number[at->map] !=
            m->dungeon->map_level_number[mind_party_map(m)])
            value <<= 1;
        if (value <= (int)state->distance ||
            (on_party_map && value < 5 && (at->x == px || at->y == py) &&
             mind_line(m, px, py, at->x, at->y, mind_blocks_shot) != 0))
            return 0;
        state->distance = (uint8_t)(value > 255 ? 255 : value);
        return 1;
    case 6: case 7:
        if (!on_party_map) return 0;
        m->attacks &= goal->w10;
        found = mind_attack(m, goal->kind == 6 ? 1 : 0, at->x, at->y, px, py,
                            -1);
        m->attacks = attacks;
        return found;
    case 8: case 9:
        if (goal->reach != at->step) return 0;
        m->attacks &= goal->w10;
        found = mind_other_target(m, goal->w8, maps, &goal->target, at->x,
                                  at->y, -1, goal->kind == 9);
        m->attacks = attacks;
        if (found) {
            goal->stand = mind_pack(m->cache_x, m->cache_y, m->cache_map);
            goal->steps = (int8_t)(m->cache_x == at->x &&
                                   m->cache_y == at->y &&
                                   m->cache_map == at->map
                ? at->step
                : mind_node(maps, m->cache_map, m->cache_x,
                            m->cache_y)->distance - 1);
        }
        return found;
    case 10: {
        int proven = 0;
        if (!on_party_map ||
            (dm2_v1_ccm_dispatch_timing_flags((uint8_t)m->start_command,
                                              &proven) & 3u) != 0u)
            return 0;
        m->attacks &= goal->w10;
        found = mind_attack(m, 0, at->x, at->y, -1, -1, mind_facing(m));
        m->attacks = attacks;
        return found;
    }
    case 12:
        value = at->map == state->map
            ? mind_distance(at->x, at->y, state->x, state->y) : 0x7fff;
        if (value >= (int)state->distance) {
            if (at->via_map != state->map) return 0;
            value = mind_distance(at->via_x, at->via_y, state->x, state->y);
            if (value >= (int)state->distance) return 0;
        }
        state->distance = (uint8_t)value;
        if (value == 0) goal->flags &= 0xfbu;
        return 1;
    case 13:
        if (goal->position != DM2_MIND_NOWHERE)
            return mind_at_position(state, at->map, at->x, at->y) ||
                (at->via_map >= 0 && mind_at_position(
                    state, at->via_map, at->via_x, at->via_y));
        return at->step > 0 && (goal->steps <= 0 || (mind_shift() & 7) == 0);
    case 14:
        value = (int16_t)goal->w8;
        if (value < 0) return mind_rand_n(m, -value) != 0;
        return value > 0 && mind_rand_n(m, value) == 0;
    case 15: case 16:
        return mind_items(m, 0, at->x, at->y, at->x, at->y, -1, goal->w8);
    case 20: {
        uint16_t other;
        if (at->x == start_x && at->y == start_y) return 0;
        other = mind_cache_creature(m);
        if (other == DM2_MIND_END || !mind_can_handle(m, other, goal->w8))
            return 0;
        mind_strike_creature(m, other, at->x, at->y, goal->w10);
        return 1;
    }
    case 21:
        return mind_go(m, goal->w8, at->x, at->y, at->x, at->y, -1);
    case 24:
        value = mind_text_mark(m, goal->w8, goal->w10);
        if (value < 0 || (int)state->distance <= value) return 0;
        if (value == 0 || state->distance < 0x7fu || goal->reach == 0) {
            goal->flags &= 0xfbu;
            return 1;
        }
        state->distance = (uint8_t)value;
        return 0;
    case 25:
        if (at->dir == -1 || (value = mind_text_sides(m, m->avoid)) == -1)
            return 0;
        return (value & (1 << ((at->dir + 2) & 3))) == 0;
    default: return 0;
    }
}

/* Second pass: the step from `at` in direction dir onto (tx,ty) is closed.
 * Does that tile itself satisfy the goal?  *closed marks it as a wall for
 * the rest of the search. */
static int mind_goal_ahead(DM2_Mind *m, DM2_MindCandidate *goal,
                           DM2_MindNode **maps, int map, int x, int y,
                           int tx, int ty, int dir, int *closed)
{
    const uint16_t attacks = m->attacks;
    int found = 0;
    switch (goal->kind) {
    case 2:
        if (!mind_party_at(m, tx, ty)) return 0;
        if (goal->w8 == 1u) {
            if (goal->w10 == 0u ||
                (goal->w10 & (1u << ((mind_vector(m, tx, ty, x, y) -
                                      mind_party_dir(m)) & 3))) != 0u)
                return 1;
            *closed = 1;
        } else if (goal->w8 == 3u) {
            const int beyond = mind_tile(m, tx + dm2_v1_dir_dx[dir],
                                         ty + dm2_v1_dir_dy[dir]);
            if ((beyond >> 5) == 2 && (beyond & 9) == 8) return 1;
            *closed = 1;
        }
        return 0;
    case 3: return mind_party_at(m, tx, ty);
    case 8:
        if ((m->cache_tile >> 5) == 0) return 0;
        /* fall through */
    case 9:
        m->attacks &= goal->w10;
        found = mind_other_target(m, goal->w8, maps, &goal->target, x, y, dir,
                                  goal->kind == 9);
        m->attacks = attacks;
        if (found) {
            goal->stand = mind_pack(m->cache_x, m->cache_y, m->cache_map);
            goal->steps = (int8_t)(mind_node(maps, m->cache_map, m->cache_x,
                                             m->cache_y)->distance - 1);
        }
        return found;
    case 15: case 17:
        found = mind_items(m, 0, x, y, tx, ty, dir, goal->w8);
        if (!found && m->item_scan != 0) *closed = 1;
        return found;
    case 19:
        if (mind_facing(m) != dir) return 0;
        /* fall through */
    case 18: {
        const uint16_t other = mind_cache_creature(m);
        const uint8_t *record = other == DM2_MIND_END ? NULL
                                                      : mind_at(m, other);
        const int bx = tx + dm2_v1_dir_dx[dir], by = ty + dm2_v1_dir_dy[dir];
        uint16_t beyond;
        if (!record || record[4] != goal->w8) return 0;
        if (goal->w10 == 1u) return 1;
        if (goal->w10 == 2u) {
            uint16_t item = mind_possession(m, other);
            for (int hop = 0; item != DM2_MIND_END && hop < 512;
                 ++hop, item = mind_next(m, item))
                if (mind_db(item) != 14 && mind_side(item) != dir) return 1;
            return 0;
        }
        if (mind_party_at(m, bx, by)) return 1;
        beyond = mind_creature_at(m, bx, by);
        if (beyond != DM2_MIND_NULL && (mind_ai_flags(m, beyond) & 1u) == 0u)
            return 1;
        *closed = 1;
        return 0;
    }
    case 20: {
        const uint16_t other = mind_cache_creature(m);
        if (other == DM2_MIND_END || !mind_can_handle(m, other, goal->w8))
            return 0;
        mind_strike_creature(m, other, tx, ty, goal->w10);
        return 1;
    }
    case 22:
        if ((m->cache_tile & 0x10) == 0) return 0;
        found = mind_wall(m, goal->w10 & 0x7f, x, y, tx, ty, dir, goal->w8);
        if (!found) *closed = 1;
        return found;
    case 26: {
        uint16_t door, bits;
        int state;
        if (goal->w8 == 1u && !mind_party_at(m, tx, ty)) return 0;
        if (!mind_door(m, goal->w10 & 0x7f, x, y, tx, ty, dir) ||
            (goal->w8 == 2u && mind_distance(tx, ty, mind_party_x(m),
                                             mind_party_y(m)) != 1))
            return 0;
        mind_look(m, tx, ty);
        state = m->cache_tile & 7;
        if ((goal->w10 == 0u && state == 0) ||
            (goal->w10 == 1u && state == 4) ||
            (door = mind_door_at(m, tx, ty)) == DM2_MIND_NULL)
            return 0;
        bits = mind_word(m, door, 2);
        if ((bits & 0x0400u) == 0u) return 1;
        if ((bits & 0x0200u) != 0u) return goal->w10 != 0u;
        return goal->w10 != 1u;
    }
    default: break;
    }
    (void)map;
    return 0;
}

/* FIND_WALK_PATH (SKULLWIN/c_1c9a.cpp): spread out from (x,y) over at most
 * three levels of doors, stairs, pits and teleporters until one of the goals
 * is met.  Earlier goals may overrule later ones that are a little closer.
 * Returns the goal's index, or -1, and the way there. */
static int mind_find_way(DM2_Mind *m, int x, int y, int mode, int count,
                         DM2_MindCandidate *goals, uint16_t *path)
{
    static const uint8_t traits[28] = {
        0x41, 0x01, 0x23, 0x21, 0x21, 0x25, 0x21, 0x21, 0x1b, 0x1b,
        0x21, 0x01, 0x05, 0x45, 0x01, 0x03, 0x01, 0x02, 0x0a, 0x0a,
        0x4f, 0x01, 0x0a, 0x4f, 0x05, 0x01, 0x02, 0x47};
    DM2_MindNode *maps[DM2_V1_MAX_LEVELS];
    DM2_MindGoalState states[DM2_MIND_MAX_GOALS];
    struct { uint8_t x, y, map; } queue[256];
    unsigned head = 0u, tail = 0u;
    const int start_map = m->map;
    int best = -1, longest = 0, wanted = 0, vertical = 0;
    int node_x = x, node_y = y, node_map = m->map;
    int turns = 1, turn = 0, wall = 0, winner = -1;
    int keen;
    DM2_MindStep at;

    if (count <= 0) return -1;
    if (goals[0].kind == 0u) {
        goals[0].target = goals[0].stand = mind_pack(x, y, m->map);
        goals[0].steps = 0;
        return 0;
    }
    /* FIND_WALK_PATH (c_1c9a.cpp:6615-6625) looks the whole mode up in the nine
     * bytes of table1d6290, the 0x20 of a careless creature included. The PC
     * program then reads the words behind the table: 0xff for mode 0x20, zero
     * for 0x24 and 0x25. Such a walk ignores darkness, invisibility and the
     * rule that keeps the creature near its own map. */
    keen = mode == 3 || mode == 7 || mode == 8 || mode == 0x20;
    memset(maps, 0, sizeof(maps));
    memset(states, 0, sizeof(states));
    for (int i = 0; i < count; ++i) {
        DM2_MindCandidate *goal = &goals[i];
        DM2_MindGoalState *state = &states[i];
        uint16_t place = goal->position;
        goal->steps = -1;
        goal->flags = goal->kind < 28u ? traits[goal->kind] : 0u;
        if (goal->kind == 1u)
            place = dm2_runtime_record_rd16(m->rt, m->record + 12);
        if (goal->kind == 3u) {
            place = mind_slot16(m, 0x0c);
            /* The PC program compares x with the party's map and so on
             * (FIND_WALK_PATH, goal 3); the mix-up is part of the game. */
            if ((place & 0x1f) == mind_party_map(m) &&
                ((place >> 5) & 0x1f) == mind_party_x(m) &&
                (place >> 10) == mind_party_y(m))
                goal->flags ^= 3u;
        }
        state->x = (int8_t)(place & 0x1f);
        state->y = (int8_t)((place >> 5) & 0x1f);
        state->map = (int8_t)(place >> 10);
        wanted |= goal->flags;
        if (goal->kind == 5u) {
            int away = m->map == mind_party_map(m)
                ? mind_distance(m->x, m->y, mind_party_x(m),
                                mind_party_y(m)) : 100;
            if (away < (int16_t)goal->w8) away = (int16_t)goal->w8;
            state->distance = (uint8_t)away;
        } else if (goal->kind == 12u) {
            const int away = state->map == m->map
                ? mind_distance(m->x, m->y, state->x, state->y) : 100;
            state->distance = (uint8_t)(away < 1 ? 1 : away);
        } else if (goal->kind == 24u) {
            state->distance = 0x7fu;
        }
        if (!keen && goal->kind < 28u &&
            (traits[goal->kind] & 0x20u) != 0u) {
            const int unseen = mind_party_unseen(m);
            if (unseen == 1) goal->reach = (int8_t)(goal->reach >> 3);
            else if (unseen == 2) goal->reach = -1;
        }
        {
            const int reach = goal->reach + ((goal->flags & 2u) != 0u);
            if (reach > longest) longest = reach;
        }
    }
    if ((m->moves & 0x2000u) != 0u && (m->moves & 0x0118u) != 0u)
        vertical = ((m->moves & 0x0110u) != 0u ? 1 : 0) |
            ((m->moves & 0x0108u) != 0u ? 2 : 0);
    at.map = m->map;
    at.x = x;
    at.y = y;
    at.dir = -1;
    at.step = 0;
    at.via_map = -1;
    at.via_x = at.via_y = 0;
    mind_look(m, x, y);
    if (mind_teleporter_detail(m, x, y)) {
        at.via_map = m->detail_map;
        at.via_x = m->detail_x;
        at.via_y = m->detail_y;
    }
    for (;;) {
        /* the tile in `at` has just been reached */
        winner = -1;
        wall = 0;
        if ((wanted & 1) != 0) {
            for (int i = 0; i < count; ++i) {
                if (goals[i].reach < at.step || (goals[i].flags & 1u) == 0u ||
                    !mind_goal_here(m, &goals[i], &states[i], maps, &at, x,
                                    y))
                    continue;
                if (!keen && (m->flags & 0x2000u) != 0u && m->map != start_map &&
                    m->map != mind_party_map(m))
                    continue;
                winner = i;
                break;
            }
        }
        if (at.step + 1 <= longest) {
            queue[tail].x = (uint8_t)at.x;
            queue[tail].y = (uint8_t)at.y;
            queue[tail].map = (uint8_t)at.map;
            tail = (tail + 1u) & 255u;
        }
        {
            DM2_MindNode *node = mind_node(maps, at.map, at.x, at.y);
            node->distance = (uint8_t)(at.step + 1);
            node->dir = (uint8_t)(at.dir & 7);
            node->from = mind_pack(node_x, node_y, node_map);
        }
next:
        if (winner >= 0) {
            DM2_MindCandidate *goal = &goals[winner];
            int i = winner, last;
            if ((goal->flags & 0x10u) == 0u) {
                goal->target = (goal->flags & 0x20u) != 0u
                    ? mind_pack(mind_party_x(m), mind_party_y(m),
                                mind_party_map(m))
                    : mind_pack(at.x, at.y, at.map);
                goal->steps = (int8_t)(wall ? at.step - 1 : at.step);
                goal->stand = wall ? mind_pack(node_x, node_y, node_map)
                                   : mind_pack(at.x, at.y, at.map);
            }
            best = winner;
            if (i == 0 && ((goal->flags & 4u) == 0u ||
                           goal->reach <= at.step))
                goto found;
            last = i + 1;
            while (--i >= 0 && goals[i].rival < 0)
                if (i == 0) goto found;
            if ((goal->flags & 4u) == 0u) last = i + 1;
            if ((goal->flags & 0x40u) == 0u) {
                int slack = 0;
                for (int j = i; j >= 0; --j) {
                    if (goals[j].rival > 0) slack += goals[j].rival;
                    if (goals[j].reach > at.step + slack)
                        goals[j].reach = (int8_t)(at.step + slack);
                }
            }
            count = last < 1 ? 1 : last;
            wanted = 0;
            longest = 0;
            for (int j = 0; j < count; ++j) {
                wanted |= goals[j].flags;
                if (j == 0 || goals[j].steps < 0) {
                    const int reach = goals[j].reach +
                        ((goals[j].flags & 2u) != 0u);
                    if (reach > longest) longest = reach;
                }
            }
            winner = -1;
        }
        /* the next neighbour, or the next tile of the queue */
        at.dir = (at.dir + turn) & 3;
        for (;;) {
            DM2_MindNode *node;
            int tx, ty, closed, seen;
            if (--turns > 0 && ((tail + 1u) & 255u) != head) {
                m->map = node_map;
                if (vertical != 0 && turns <= 2) {
                    if ((vertical & (turns == 2 ? 2 : 1)) == 0) continue;
                    at.dir = turns == 2 ? 5 : 4;
                    tx = node_x;
                    ty = node_y;
                } else {
                    tx = node_x + dm2_v1_dir_dx[at.dir];
                    ty = node_y + dm2_v1_dir_dy[at.dir];
                    if (!mind_inside(m, tx, ty)) {
                        at.dir = (at.dir + turn) & 3;
                        continue;
                    }
                }
                m->blocked_jump = 0;
                node = mind_node(maps, m->map, tx, ty);
                seen = node->distance != 0;
                /* 0xff is closed from one side only: ask the goals again from
                 * this side (FIND_WALK_PATH). */
                closed = seen && node->distance == 0xffu && at.dir < 4;
                if (seen && at.dir < 4 && !closed) {
                    at.dir = (at.dir + turn) & 3;
                    continue;
                }
                if (!closed && mind_go(m, mode, node_x, node_y, tx, ty, at.dir)) {
                    at.via_map = -1;
                    if (m->cache_map != m->map) {
                        if (at.dir < 4) at.via_map = m->map;
                        at.via_x = tx;
                        at.via_y = ty;
                    } else if (at.dir < 4 && m->detail_valid) {
                        at.via_map = m->detail_map;
                        at.via_x = m->detail_x;
                        at.via_y = m->detail_y;
                    } else {
                        if (at.dir < 4 &&
                            (m->cache_x != tx || m->cache_y != ty))
                            at.via_map = m->map;
                        at.via_x = tx;
                        at.via_y = ty;
                    }
                    m->map = m->cache_map;
                    if (mind_node(maps, m->map, m->cache_x,
                                  m->cache_y)->distance != 0) {
                        if (at.dir < 4) at.dir = (at.dir + turn) & 3;
                        continue;
                    }
                    at.map = m->map;
                    at.x = m->cache_x;
                    at.y = m->cache_y;
                    break; /* reached a new tile */
                }
                if (at.dir >= 4) continue;
                {
                    const int jump = m->blocked_jump;
                    closed = 0;
                    if ((wanted & 2) != 0) {
                        if ((wanted & 8) != 0) mind_look(m, tx, ty);
                        for (int i = 0; i < count; ++i) {
                            if (goals[i].reach + 1 < at.step ||
                                (goals[i].flags & 2u) == 0u ||
                                !mind_goal_ahead(m, &goals[i], maps, m->map,
                                                 node_x, node_y, tx, ty,
                                                 at.dir, &closed))
                                continue;
                            if (!keen && (m->flags & 0x2000u) != 0u &&
                                m->map != start_map &&
                                m->map != mind_party_map(m))
                                continue;
                            winner = i;
                            break;
                        }
                    }
                    if (!jump)
                        mind_node(maps, m->map, tx, ty)->distance =
                            closed ? 0xffu : (uint8_t)at.step;
                }
                if (winner >= 0) {
                    wall = 1;
                    at.map = m->map;
                    at.x = tx;
                    at.y = ty;
                    goto next;
                }
                at.dir = (at.dir + turn) & 3;
                continue;
            }
            if (head == tail) {
                if (best < 0) goto leave;
                goto found;
            }
            node_x = queue[head].x;
            node_y = queue[head].y;
            node_map = queue[head].map;
            head = (head + 1u) & 255u;
            m->map = node_map;
            at.step = mind_node(maps, node_map, node_x, node_y)->distance;
            if (at.step > longest) {
                if (best < 0) goto leave;
                goto found;
            }
            if (at.step > 6) mode |= 0x40;
            if ((mode & 0x1f) == 5 && at.step > 1)
                mode = (mode & 0xe0) | 4;
            turn = (g_dm2_mind_shift & 1u) != 0u ? 1 : -1;
            at.dir = mind_shift() & 3;
            turns = vertical != 0 ? 7 : 5;
        }
    }
found:
    {
        uint16_t place = goals[best].stand;
        for (int i = goals[best].steps - 1; i >= 0; --i) {
            const DM2_MindNode *node = mind_node(maps, place >> 10,
                place & 0x1f, (place >> 5) & 0x1f);
            if (i < DM2_MIND_MAX_PATH)
                path[i] = (uint16_t)((node->dir & 7u) |
                    ((place & 0x1fu) << 3) | (((place >> 5) & 0x1fu) << 8) |
                    ((node->from >> 10) != (place >> 10) ? 0x2000u : 0u));
            place = node->from;
        }
    }
leave:
    for (int i = 0; i < DM2_V1_MAX_LEVELS; ++i) free(maps[i]);
    m->map = start_map;
    return best;
}

/* ------------------------------------------------------------------ */
/* Moving records between owners                                        */
/* ------------------------------------------------------------------ */

/* The dungeon image keeps a second copy of the records. */
static void mind_sync(DM2_Mind *m, uint16_t handle)
{
    int size = 0;
    const uint8_t *record;
    uint8_t *image;
    if (handle == DM2_MIND_END || handle == DM2_MIND_NULL ||
        !(record = mind_at(m, handle)))
        return;
    image = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        m->dungeon, handle, NULL, NULL, &size);
    if (image && size == dm2_v1_record_pool_record_size(mind_db(handle)))
        memcpy(image, record, (size_t)size);
}

static void mind_sync_chain(DM2_Mind *m, uint16_t at)
{
    for (int hop = 0; at != DM2_MIND_END && hop < 512;
         ++hop, at = mind_next(m, at))
        mind_sync(m, at);
}

/* CUT_RECORD_FROM / APPEND_RECORD_TO on what a creature or a container
 * holds; both keep the first link in word 2. */
static int mind_take_from(DM2_Mind *m, uint16_t owner, uint16_t item)
{
    uint8_t *record = dm2_v1_record_pool_address_mut(&m->rt->record_pools,
                                                     (int16_t)owner);
    int16_t head;
    if (!record) return 0;
    head = (int16_t)dm2_runtime_record_rd16(m->rt, record + 2);
    if (!dm2_v1_record_pool_cut_from_list(&m->rt->record_pools, &head,
                                          (int16_t)item))
        return 0;
    dm2_runtime_record_wr16(m->rt, record + 2, (uint16_t)head);
    mind_sync(m, item);
    mind_sync(m, owner);
    mind_sync_chain(m, (uint16_t)head);
    return 1;
}

static int mind_give_to(DM2_Mind *m, uint16_t owner, uint16_t item)
{
    uint8_t *record = dm2_v1_record_pool_address_mut(&m->rt->record_pools,
                                                     (int16_t)owner);
    int16_t head;
    if (!record) return 0;
    head = (int16_t)dm2_runtime_record_rd16(m->rt, record + 2);
    if ((uint16_t)head == DM2_MIND_NULL) head = (int16_t)DM2_MIND_END;
    if (!dm2_v1_record_pool_append_to_list(&m->rt->record_pools, &head,
                                           (int16_t)item))
        return 0;
    dm2_runtime_record_wr16(m->rt, record + 2, (uint16_t)head);
    mind_sync(m, owner);
    mind_sync_chain(m, (uint16_t)head);
    return 1;
}

static void mind_destroy(DM2_Mind *m, uint16_t item)
{
    (void)dm2_v1_record_pool_dealloc_record(&m->rt->record_pools,
                                            (int16_t)item);
    mind_sync(m, item);
}

/* DM2_1c9a_078b: use up everything of one kind that `owner` holds. */
static void mind_consume(DM2_Mind *m, uint16_t owner, int mask, int side,
                         int depth)
{
    uint16_t at = mind_possession(m, owner);
    for (int hop = 0; at != DM2_MIND_END && hop < 512 && depth < 8; ++hop) {
        const uint16_t item = at;
        int wanted;
        at = mind_next(m, item);
        if (!mind_is_carried(item) || (side != -1 && mind_side(item) != side))
            continue;
        wanted = mind_can_handle(m, item, mask);
        if (mind_db(item) == 9) {
            uint16_t inside;
            if (!wanted && dm2_runtime_floor_moneybox(m->rt, item)) continue;
            mind_consume(m, item, mask, -1, depth + 1);
            if (!wanted) continue;
            inside = mind_possession(m, item);
            for (int n = 0; inside != DM2_MIND_END && n < 512; ++n) {
                const uint16_t next = mind_next(m, inside);
                if (!mind_take_from(m, item, inside)) break;
                (void)mind_give_to(m, owner, (uint16_t)((inside & 0x3fffu) |
                    ((unsigned)(side & 3) << 14)));
                inside = next;
            }
        }
        if (wanted && mind_take_from(m, owner, item)) mind_destroy(m, item);
    }
}

/* DM2_14cd_102e: how many fitting items, looking into chests. */
static int mind_count_items(DM2_Mind *m, int mask, uint16_t at, int depth)
{
    int count = 0;
    for (int hop = 0; at != DM2_MIND_END && hop < 512 && depth < 8;
         ++hop, at = mind_next(m, at)) {
        if (mind_is_chest(at))
            count += mind_count_items(m, mask, mind_possession(m, at),
                                      depth + 1);
        if (mind_is_carried(at) && mind_can_handle(m, at, mask)) ++count;
    }
    return count;
}

/* DM2_14cd_2886 with DM2_14cd_2807: what the creature thinks the fitting
 * items are worth; -1 when there are none.  argl0 says whether the
 * creature's percentage is added or taken off, argl1 whether it counts. */
static int mind_worth(DM2_Mind *m, uint16_t at, int mask, int side,
                      int argl0, int argl1, int charges, int sum, int depth)
{
    for (int hop = 0; at != DM2_MIND_END && hop < 512 && depth < 8;
         ++hop, at = mind_next(m, at)) {
        uint16_t type = 0xffffu;
        int32_t value = 0;
        if (side != -1 && mind_side(at) != side) continue;
        if (mind_is_chest(at))
            sum = mind_worth(m, mind_possession(m, at), mask, -1, argl0,
                             argl1, charges, sum, depth + 1);
        if (!mind_can_handle(m, at, mask)) continue;
        if (sum == -1) sum = 0;
        if (!dm2_runtime_shop_item_distinctive_type(m->rt, at, &type))
            continue;
        if (charges) {
            uint16_t w2 = mind_word(m, at, 2);
            charges = (int)dm2_v1_skproject_add_item_charge(at, &w2, 0, NULL);
        } else {
            charges = 0xffff;
        }
        if (dm2_v1_query_48ae_05ae_asset_loader_variant(
                DM2_V1_QUERY_48AE_05AE_DOS, type, m->type,
                dm2_runtime_record_rd16(m->rt, m->record + 8), argl1, argl0,
                (int16_t)charges, &value, m->loader))
            sum += value;
        charges = charges != 0xffff;
    }
    return (int16_t)sum;
}

/* DM2_query_48ae_0767: split an amount into at most 18 coins, largest
 * first.  Returns the amount the coins add up to. */
static int mind_coins(DM2_Mind *m, int amount, uint16_t coins[18], int *count)
{
    uint16_t ids[10], values[10];
    int kind = dm2_runtime_money_items(m->loader, ids, values) - 1, total = 0;
    *count = 0;
    while (*count < 18 && amount > 0 && kind >= 0 && values[kind] != 0u) {
        if (amount < (int)values[kind]) {
            --kind;
            continue;
        }
        coins[(*count)++] = ids[kind];
        amount -= values[kind];
        total += values[kind];
    }
    return total;
}

/* ------------------------------------------------------------------ */
/* Goals                                                                */
/* ------------------------------------------------------------------ */

/* CREATURE_THINK_1316: does the row's condition hold? */
static int mind_condition(DM2_Mind *m, int test, int arg, int machine)
{
    const int px = mind_party_x(m), py = mind_party_y(m);
    const int here = m->map == mind_party_map(m);
    const uint16_t word = dm2_runtime_record_rd16(m->rt, m->record + 10);
    const uint16_t post = dm2_runtime_record_rd16(m->rt, m->record + 12);
    int yes = 0, dir;
    if ((test & 0x40) != 0 && machine == (int)m->slot[0x12]) return 1;
    switch (test & 0x3f) {
    case 0: yes = 1; break;
    case 1: case 22:
        if (!here || mind_vector(m, px, py, m->x, m->y) !=
                mind_party_dir(m))
            break;
        dir = mind_distance(px, py, m->x, m->y);
        yes = (test & 0x3f) == 1 || dir <= 1 ||
            (dir <= arg && mind_line(m, px, py, m->x, m->y,
                                     mind_blocks_sight) != 0);
        break;
    case 2: yes = mind_party_at(m, m->x, m->y); break;
    case 4: yes = m->ready; break;
    case 5: case 13:
        if (post != mind_pack(m->x, m->y, m->map)) break;
        if ((test & 0x3f) == 5) {
            yes = 1;
            break;
        }
        /* fall through */
    case 3:
        yes = mind_find_item(m, arg, mind_possession(m, (uint16_t)m->handle),
                             -1) != DM2_MIND_END;
        break;
    case 6: yes = ((word >> (arg & 15)) & 1u) != 0u; break;
    case 7: yes = here; break;
    case 8:
        for (int rank = 0; rank < 4 && !yes; ++rank) {
            const int hero = dm2_runtime_ccm_get_player_at_position(
                m->goal, (uint8_t)rank);
            for (int hand = 1; hero >= 0 && hand >= 0 && !yes; --hand)
                yes = mind_can_handle(m, (uint16_t)
                    m->rt->source_party.hero[hero].item[hand], 0x0b);
        }
        break;
    case 9: { /* DM2_2c1d_09d9: how experienced the party is */
        uint32_t sum = 0u;
        int level = 1;
        for (int hero = 0; hero < m->rt->source_party.heros_in_party &&
             hero < DM2_MAX_HEROES; ++hero)
            for (int skill = 0; skill < 4; ++skill)
                sum += (uint32_t)
                    m->rt->source_party.hero[hero].skill[0][skill];
        for (; sum >= 0x200u; sum >>= 1) ++level;
        yes = level >= arg;
        break;
    }
    case 10: { /* a pit behind the party to push it into */
        int tile;
        if (!here || mind_distance(m->x, m->y, px, py) != 1) break;
        dir = mind_vector(m, m->x, m->y, px, py);
        tile = mind_tile(m, px + dm2_v1_dir_dx[dir], py + dm2_v1_dir_dy[dir]);
        yes = (tile >> 5) == 2 && (tile & 9) == 8;
        break;
    }
    case 11:
        dir = (mind_facing(m) + 2) & 3;
        yes = (m->doors & 0x20u) != 0u &&
            (mind_tile(m, m->x + dm2_v1_dir_dx[dir],
                       m->y + dm2_v1_dir_dy[dir]) >> 5) == 4 &&
            mind_door(m, 1, m->x, m->y, -1, -1, dir);
        break;
    case 12: { /* a shop counter ahead and a shop sign next to the party */
        uint16_t other;
        dir = mind_facing(m);
        if (!here) break;
        other = mind_creature_at(m, m->x + dm2_v1_dir_dx[dir],
                                 m->y + dm2_v1_dir_dy[dir]);
        if (other == DM2_MIND_NULL || (mind_ai_flags(m, other) & 1u) == 0u)
            break;
        for (dir = 0; dir < 4 && !yes; ++dir) {
            const int x = px + dm2_v1_dir_dx[dir], y = py + dm2_v1_dir_dy[dir];
            if ((mind_tile(m, x, y) >> 5) != 0) continue;
            for (uint16_t at = mind_first(m, x, y);
                 at != DM2_MIND_END && mind_db(at) <= 3 && !yes;
                 at = mind_next(m, at))
                yes = mind_db(at) == 3 &&
                    (mind_word(m, at, 2) & 0x7fu) == 0x3fu;
        }
        break;
    }
    case 14:
        /* skcrture.cpp prints 100 here and c_ai.cpp 52; the rows compare
         * with 25, 50, 75 and 100, so it is a percentage. */
        yes = m->ai->BaseHP != 0u &&
            (int)(100u * dm2_runtime_record_rd16(m->rt, m->record + 6) /
                  m->ai->BaseHP) <= arg;
        break;
    case 15: { /* fewer of its helpers on this map than wanted */
        int same = 0, makers = 0;
        for (int x = 0; x < m->dungeon->level_widths[m->map]; ++x)
            for (int y = 0; y < m->dungeon->level_heights[m->map]; ++y) {
                const uint16_t other = mind_creature_at(m, x, y);
                const uint8_t *record = other == DM2_MIND_NULL
                    ? NULL : mind_at(m, other);
                if (!record) continue;
                if (record[4] == arg) ++same;
                else if (record[4] == 0x34u || record[4] == 0x31u) ++makers;
            }
        yes = same < (makers + 1 < 4 ? makers + 1 : 4);
        break;
    }
    case 16: yes = (post >> 10) == m->map; break;
    case 17:
        mind_look(m, m->x, m->y);
        yes = (m->cache_tile & 0x10) != 0 &&
            mind_text_mark(m, arg,
                           dm2_runtime_record_rd16(m->rt, m->record + 8)) == 0;
        break;
    case 18: yes = m->map == m->rt->dungeon_level; break;
    case 19:
        yes = ((word >> (arg & 15)) & 1u) == 0u &&
            m->map != m->rt->dungeon_level;
        break;
    case 20:
        yes = ((word >> (arg & 15)) & 1u) != 0u &&
            m->map == m->rt->dungeon_level;
        break;
    case 21:
        yes = arg >= 0 && arg < 2 &&
            mind_slot16(m, 0x0e + 2 * arg) == mind_pack(m->x, m->y, m->map);
        break;
    default: break;
    }
    return (test & 0x80) != 0 ? !yes : yes;
}

/* DM2_14cd_0f3c */
static void mind_add_goal(DM2_Mind *m, int kind, const DM2_MindGoal *row,
                          const DM2_MindGoal *copy, int list, int extra,
                          uint16_t position, int machine, int stop)
{
    DM2_MindCandidate *goal;
    int reach = copy->reach;
    if (!row || m->goal_count >= DM2_MIND_MAX_GOALS) return;
    if (m->map != mind_party_map(m) && reach > 0 &&
        (m->ai->w0AIFlags & 0x4000u) == 0u) {
        reach >>= 2;
        extra >>= 2;
    }
    reach += extra;
    if (reach < 0) return;
    goal = &m->goals[m->goal_count++];
    memset(goal, 0, sizeof(*goal));
    goal->reach = (int8_t)(reach > 127 ? 127 : reach);
    goal->rival = copy->rival;
    goal->kind = (uint8_t)kind;
    goal->w8 = (uint16_t)copy->w4;
    goal->w10 = copy->w6 & g_dm2_mind_word_mask;
    goal->position = position;
    goal->machine = (uint8_t)machine;
    goal->stop = (uint8_t)stop;
    goal->list = (uint8_t)list;
    goal->goals = row;
}

/* DM2_14cd_18f2.  A negative list keeps the goals but only where the
 * creature already stands. */
static void mind_add_list(DM2_Mind *m, int list, int machine,
                          const DM2_MindGoal *rows, int extra,
                          uint16_t position)
{
    const int wanted = list < 0 ? -list : list;
    if (!rows) return;
    for (;; ++rows) {
        if (rows->list == wanted &&
            mind_condition(m, rows->cond, rows->cond_arg, machine)) {
            DM2_MindGoal copy = *rows;
            if (list < 0) copy.reach = copy.rival = 0;
            mind_add_goal(m, rows->kind, rows, &copy, wanted, extra, position,
                          machine, list < 0 ? list : 0);
        }
        if (rows->more == 0u) return;
    }
}

/* DM2_14cd_10d2: how the creature's possessions match the rows of a list. */
static const DM2_MindStock *mind_stock(DM2_Mind *m, const DM2_MindGoal *rows,
                                       int list)
{
    DM2_MindStock *stock = NULL;
    int need = 0, need_used = 0, space = 0, space_used = 0;
    int at = 0, need_from = 0, space_from = 0;
    const uint16_t held = mind_possession(m, (uint16_t)m->handle);
    for (int i = 0; i < m->stock_count; ++i)
        if (m->stock[i].goals == rows && m->stock[i].list == list)
            return &m->stock[i];
    stock = &m->stock[m->stock_count < 4 ? m->stock_count++ : 0];
    memset(stock, 0, sizeof(*stock));
    stock->goals = rows;
    stock->list = list;
    for (; rows && at < 6; ++rows) {
        if (rows->list == list) {
            if (rows->w4 != -1 && rows->kind != 8u) {
                int count;
                if (rows->hands != -1) {
                    for (; need_from < at; ++need_from)
                        stock->sub[need_from].missing =
                            (int8_t)(need - need_used);
                    need = rows->hands;
                    stock->missing += need;
                    need_used = 0;
                }
                if (rows->slots != -1) {
                    for (; space_from < at; ++space_from)
                        stock->sub[space_from].room =
                            (int8_t)(space - space_used);
                    space = rows->slots;
                    stock->room += space;
                    space_used = 0;
                }
                count = mind_count_items(m, rows->w4, held, 0);
                stock->sub[at].have = (int8_t)(count > 127 ? 127 : count);
                stock->have += count;
                stock->missing -= count < need - need_used
                    ? count : need - need_used;
                stock->room -= count < space - space_used
                    ? count : space - space_used;
                need_used = need < need_used + count
                    ? need : need_used + count;
                space_used = space < space_used + count
                    ? space : space_used + count;
            }
            ++at;
        }
        if (rows->more == 0u) break;
    }
    return stock;
}

/* DM2_14cd_1a78: fetch items while there is room for them. */
static void mind_add_fetch(DM2_Mind *m, int only_here, int machine,
                           const DM2_MindGoal *rows, int list)
{
    const DM2_MindStock *stock;
    int sub = 0;
    if (!rows) return;
    stock = mind_stock(m, rows, list);
    if (stock->room == 0) return;
    for (;; ++rows) {
        if (rows->list == list) {
            if (rows->w4 != -1 &&
                mind_condition(m, rows->cond, rows->cond_arg, machine)) {
                DM2_MindGoal copy = *rows;
                const int have = sub < 6 ? stock->sub[sub].have : 0;
                int extra = -(copy.reach < have ? copy.reach : have);
                if (only_here) {
                    copy.reach = copy.rival = 0;
                    extra = 0;
                }
                mind_add_goal(m, rows->kind, rows, &copy, list, extra,
                              DM2_MIND_NOWHERE, machine, only_here);
            }
            ++sub;
        }
        if (rows->more == 0u) return;
    }
}

/* DM2_14cd_1d6c */
static void mind_add_deliver(DM2_Mind *m, int only_here, int machine,
                             const DM2_MindGoal *rows, int list)
{
    if (!rows) return;
    for (;; ++rows) {
        if (rows->list == list &&
            (rows->w4 == -1 || rows->w6 > 1u ||
             mind_find_item(m, rows->w4,
                            mind_possession(m, (uint16_t)m->handle), -1) !=
                 DM2_MIND_END) &&
            mind_condition(m, rows->cond, rows->cond_arg, machine)) {
            DM2_MindGoal copy = *rows;
            if (only_here) copy.reach = copy.rival = 0;
            mind_add_goal(m, rows->kind, rows, &copy, list, 0,
                          DM2_MIND_NOWHERE, machine, only_here);
        }
        if (rows->more == 0u) return;
    }
}

/* DM2_14cd_0f0a: the seventeen ways a state machine turns its rows into
 * goals. */
static void mind_build(DM2_Mind *m, int how, int arg, int machine,
                       const DM2_MindGoal *rows)
{
    static const DM2_MindGoal stay = {0, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0};
    const DM2_MindStock *stock;
    const int post = m->memory->valid && m->memory->kind == 0x0du;
    int list;
    g_dm2_mind_word_mask = 0xffffu;
    switch (how & 0x1f) {
    case 0:
        mind_add_goal(m, 0, rows ? rows : &stay, &stay, 0, 0,
                      DM2_MIND_NOWHERE, machine, 0);
        break;
    case 1: mind_add_list(m, (int8_t)arg, machine, rows, 0, DM2_MIND_NOWHERE);
        break;
    case 2: case 3: case 6: case 7:
        if (!rows || !m->ready) break;
        list = (how & 1) == 0 ? 2 : 4;
        stock = mind_stock(m, rows, list - 1);
        if (stock->have <= 0 && ((how & 0x1f) < 4 || (m->attacks & 8u) != 0u))
            g_dm2_mind_word_mask &= 0xfff7u;
        if (m->attacks == 0u) break;
        mind_add_list(m, arg != 0 ? -list : list, machine, rows, 0,
                      DM2_MIND_NOWHERE);
        break;
    case 4: mind_add_fetch(m, arg, machine, rows, 1); break;
    case 5: mind_add_fetch(m, arg, machine, rows, 3); break;
    case 8:
        mind_add_list(m, 5, machine, rows, 0,
                      post ? m->memory->position : DM2_MIND_NOWHERE);
        break;
    case 9:
        if (arg == 0 || dm2_runtime_record_rd16(m->rt, m->record + 12) !=
                mind_pack(m->x, m->y, m->map))
            mind_add_list(m, 6, machine, rows, 0, DM2_MIND_NOWHERE);
        break;
    case 10: { /* follow what a sent item points at */
        uint16_t at = mind_possession(m, (uint16_t)m->handle);
        for (int hop = 0; at != DM2_MIND_END && hop < 512;
             ++hop, at = mind_next(m, at)) {
            uint16_t box;
            if (mind_db(at) != 14) continue;
            box = mind_word(m, at, 2);
            if (box != DM2_MIND_END && box != DM2_MIND_NULL &&
                mind_db(box) == 9)
                mind_add_list(m, 7, machine, rows, 0, mind_word(m, box, 6));
            break;
        }
        break;
    }
    case 11:
        mind_add_list(m, 0x12, machine, rows, 0,
                      m->memory->valid && m->memory->kind == 5u
                          ? m->memory->position : DM2_MIND_NOWHERE);
        break;
    case 12: mind_add_deliver(m, arg, machine, rows, 0x0f); break;
    case 13: mind_add_deliver(m, arg, machine, rows, 0x10); break;
    case 14: { /* lie in wait on maps that are made for it */
        const int tileset = (int)((mind_map_word(m, m->map, 0x0e) >> 4) & 15u);
        uint16_t traits = 0u, word =
            dm2_runtime_record_rd16(m->rt, m->record + 10);
        /* c_ai.cpp:3655-3735 (14cd_1e6e): bit 0x20 forbids it. */
        if (!dm2_v1_query_gdat_entry_data_index(
                m->loader, 8, (uint8_t)tileset,
                DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x65, &traits))
            traits = 0u;
        if ((traits & 0x20u) != 0u || (arg == 0 && (word & 0x80u) != 0u)) {
            dm2_runtime_record_wr16(m->rt, m->record + 10,
                                    (uint16_t)(word & ~0x80u));
            break;
        }
        if (arg != 0) {
            if ((mind_rand(m) & 0x1f) == 0) word &= (uint16_t)~0x80u;
        } else {
            if ((mind_rand(m) & 0x3f) != 0) break;
            word |= 0x80u;
        }
        dm2_runtime_record_wr16(m->rt, m->record + 10, word);
        mind_add_goal(m, 0, rows ? rows : &stay, &stay, 0x0e, 0,
                      DM2_MIND_NOWHERE, machine, 0);
        break;
    }
    case 15:
        for (; rows; ++rows) {
            if (rows->list == 0x15 &&
                mind_condition(m, rows->cond, rows->cond_arg, machine)) {
                DM2_MindGoal copy = *rows;
                copy.w6 = dm2_runtime_record_rd16(m->rt, m->record + 8);
                mind_add_goal(m, rows->kind, rows, &copy, 0x15, 0,
                              DM2_MIND_NOWHERE, machine, 0);
            }
            if (rows->more == 0u) break;
        }
        break;
    case 16:
        mind_add_list(m, 0x16, machine, rows, 0,
                      mind_pack(mind_party_x(m), mind_party_y(m),
                                mind_party_map(m)));
        break;
    default: break;
    }
}

static const uint8_t *mind_step(const DM2_Mind *m, int machine, int row)
{
    if (machine < 0 || machine >= m->tables->machine_count || row < 0 ||
        row >= m->tables->machines[machine].count)
        return NULL;
    return m->tables->machines[machine].steps[row];
}

/* DM2_14cd_062e: what the running state machine says about interruptions. */
static int mind_stop_flags(const DM2_Mind *m)
{
    const uint8_t *step = mind_step(m, m->slot[0x12], m->slot[0x13]);
    if (m->slot[0x12] == 0xffu || !step ||
        ((step[5] & 0x60u) == 0x40u && m->map != mind_party_map(m)))
        return 0;
    return step[5] & 0xe0;
}

/* DM2_1c9a_38a8: is the remembered goal still there and the way free? */
static int mind_goal_stands(DM2_Mind *m)
{
    DM2_MindMemory *memory = m->memory;
    uint16_t path[DM2_MIND_MAX_PATH];
    const int gx = memory->position & 0x1f;
    const int gy = (memory->position >> 5) & 0x1f;
    const int gmap = memory->position >> 10;
    int index = 0, ok = 0, left, x, y;
    while (index < m->goal_count &&
           (m->goals[index].kind != memory->kind ||
            m->goals[index].w8 != memory->w4))
        ++index;
    if (index >= m->goal_count || memory->position == DM2_MIND_NOWHERE ||
        gmap >= m->dungeon->level_count)
        return 0;
    if (index != 0) m->goals[0] = m->goals[index];
    m->goals[0].reach = 0;
    m->map = gmap;
    if (mind_inside(m, gx, gy) &&
        /* DM2_1c9a_38a8 (c_1c9a.cpp:9808) asks with mode 2: no step counts. */
        mind_find_way(m, gx, gy, 2, 1, m->goals, path) == 0 &&
        m->goals[0].steps == 0) {
        left = memory->left;
        if (left == 0) {
            ok = gx == m->x && gy == m->y && gmap == m->home;
        } else {
            x = m->x;
            y = m->y;
            m->map = m->home;
            for (int ahead = 0; ahead < 5 && left > 0; ++ahead, --left) {
                const int at = memory->length - left;
                uint16_t step;
                if (at < 0 || at >= DM2_MIND_MAX_PATH) break;
                step = memory->path[at];
                if (!mind_go(m, 0, x, y, -1, -1, step & 7) ||
                    m->cache_x != ((step >> 3) & 0x1f) ||
                    m->cache_y != ((step >> 8) & 0x1f) ||
                    (m->cache_map != m->map) != ((step & 0x2000u) != 0u))
                    break;
                m->map = m->cache_map;
                x = m->cache_x;
                y = m->cache_y;
                if (ahead == 4 || left == 1) ok = 1;
            }
        }
    }
    m->map = m->home;
    return ok;
}

/* DM2_14cd_0389 */
static int mind_keep_goal(DM2_Mind *m)
{
    const uint8_t *step = mind_step(m, m->slot[0x12], m->slot[0x13]);
    if (m->memory->length == 0u || m->memory->left == 0u ||
        m->memory->kind == 0xffu)
        return 0;
    m->goal_count = 0;
    if (m->slot[0x12] != 0xffu && step)
        mind_build(m, step[5], (int8_t)step[6], m->slot[0x12],
                   m->memory->goals);
    if (m->goal_count == 0 || !mind_goal_stands(m)) return 0;
    mind_set_slot16(m, 0x18, m->goals[0].target);
    return 1;
}

/* DM2_14cd_0550 */
static void mind_collect_goals(DM2_Mind *m, const DM2_MindList *list,
                               int valid)
{
    m->goal_count = 0;
    for (int i = 0; i < list->count; ++i) {
        const DM2_MindEntry *entry = &list->entries[i];
        const uint8_t *step;
        int stop = 0, row = 0;
        if (entry->machine == m->slot[0x12]) {
            stop = valid || m->stop_flags != 0;
            row = m->slot[0x13];
        } else if (m->stop_flags != 0 ||
                   (entry->chance > 0 && mind_rand_n(m, entry->chance) != 0) ||
                   (entry->chance < 0 &&
                    mind_rand_n(m, -entry->chance) == 0)) {
            continue;
        }
        step = mind_step(m, entry->machine, row);
        if (step)
            mind_build(m, step[5], (int8_t)step[6], entry->machine,
                       entry->goals);
        if (stop) return;
    }
}

/* DM2_14cd_0457: with a goal still standing, others must be much nearer. */
static void mind_prefer_goal(DM2_Mind *m)
{
    int count = m->goal_count, at;
    const int limit = m->memory->length - 2;
    for (int i = 0; i < count; ++i)
        if (m->goals[i].reach > 0) {
            int reach = m->goals[i].reach / 2;
            if (limit < reach) reach = limit;
            m->goals[i].reach = (int8_t)reach;
        }
    for (at = 0; at < count; ++at) {
        int next;
        if (m->goals[at].reach >= 0) continue;
        for (next = at + 1; next < count && m->goals[next].reach < 0; ++next)
            ;
        if (next >= count) {
            count = at + 1;
            break;
        }
        memmove(&m->goals[at], &m->goals[next],
                (size_t)(count - next) * sizeof(m->goals[0]));
        count -= next - at;
    }
    if (count > 0 && m->goals[count - 1].reach < 0) --count;
    m->goal_count = count;
}

/* DM2_14cd_0684 with 0276: pick the goal and with it the state machine.
 * Returns the machine to start, 0xff to go on, DM2_MIND_NO when the running
 * machine has to end. */
static int mind_choose_goal(DM2_Mind *m, const DM2_MindList *list)
{
    DM2_MindMemory *memory = m->memory;
    const int valid = mind_keep_goal(m);
    int machine = 0xff;
    if ((m->flags & 1u) != 0u || !valid || mind_randdir(m) == 0) {
        m->stop_flags = mind_stop_flags(m);
        mind_collect_goals(m, list, valid);
        if (valid) mind_prefer_goal(m);
        if (m->goal_count > 0) {
            const uint16_t word =
                dm2_runtime_record_rd16(m->rt, m->record + 10);
            uint16_t path[DM2_MIND_MAX_PATH];
            int mode = (word & 0x2048u) != 0u ? m->mode : 0, found;
            if ((word & 0x1000u) != 0u) mode |= 0x20;
            memset(path, 0, sizeof(path));
            ++m->rt->dynamic_path_attempts;
            found = mind_find_way(m, m->x, m->y, mode, m->goal_count,
                                  m->goals, path);
            if (found < 0) {
                if (m->stop_flags != 0) return DM2_MIND_NO;
            } else {
                const DM2_MindCandidate *goal = &m->goals[found];
                ++m->rt->dynamic_path_admissions;
                machine = goal->machine;
                mind_set_slot16(m, 0x18, goal->target);
                memory->length = memory->left =
                    (uint8_t)(goal->steps > 0 ? goal->steps : 0);
                memory->position = goal->stand;
                memory->kind = goal->kind;
                memory->w4 = goal->w8;
                memory->w6 = goal->w10;
                memory->list = goal->list;
                memory->goals = goal->goals;
                memory->valid = 1u;
                memcpy(memory->path, path, sizeof(path));
            }
        }
    }
    if (machine != 0xff) {
        if (m->slot[0x12] != 0xffu) {
            if (machine == m->slot[0x12]) {
                machine = 0xff;
            } else {
                m->slot[0x12] = 0xffu;
                m->slot[0x13] = 0u;
            }
        }
    } else if (!valid) {
        machine = 0x11;
        memory->left = 0u;
        memory->kind = 0xffu;
    }
    return machine;
}

/* DM2_1c9a_381c: the next step of the way, 0 when there is none. */
static int mind_follow_path(DM2_Mind *m)
{
    DM2_MindMemory *memory = m->memory;
    if (memory->length != 0u && memory->left != 0u &&
        memory->length >= memory->left &&
        memory->length - memory->left < DM2_MIND_MAX_PATH) {
        m->slot[0x1b] = (uint8_t)(
            memory->path[memory->length - memory->left] & 7u);
        return memory->left;
    }
    if (memory->position == mind_pack(m->x, m->y, m->map))
        memory->position = DM2_MIND_NOWHERE;
    return 0;
}

/* ------------------------------------------------------------------ */
/* State machine steps (PROCEED_XACT)                                   */
/* ------------------------------------------------------------------ */

static uint16_t mind_creature_ahead(DM2_Mind *m)
{
    const int dir = mind_facing(m);
    return mind_creature_at(m, m->x + dm2_v1_dir_dx[dir],
                            m->y + dm2_v1_dir_dy[dir]);
}

static int mind_command(DM2_Mind *m, int command, int result)
{
    m->slot[0x1a] = (uint8_t)command;
    return result;
}

/* DM2_1c9a_2662: goods on the counter ahead that are not money. */
static int mind_goods_ahead(DM2_Mind *m, int side)
{
    const uint16_t other = mind_creature_ahead(m);
    uint16_t at;
    if (other == DM2_MIND_NULL) return 0;
    if (side != -1) side = (mind_facing(m) + 2 + side) & 3;
    at = mind_possession(m, other);
    for (int hop = 0; at != DM2_MIND_END && hop < 512;
         ++hop, at = mind_next(m, at))
        if (mind_is_carried(at) && (side == -1 || mind_side(at) == side) &&
            !mind_can_handle(m, at, 0x10) && !mind_can_handle(m, at, 7))
            return 1;
    return 0;
}

static int mind_ahead_has(DM2_Mind *m, int mask, int side)
{
    const uint16_t other = mind_creature_ahead(m);
    if (mask == -1 || other == DM2_MIND_NULL) return 0;
    if (side != -1) side = (mind_facing(m) + side + 2) & 3;
    return mind_find_item(m, mask, mind_possession(m, other), side) !=
        DM2_MIND_END;
}

/* PROCEED_XACT_62: get stock from the shop's shelf. */
static int mind_restock(DM2_Mind *m)
{
    const uint16_t reach = m->items;
    int x = m->x, y = m->y, result;
    uint16_t at, first, wanted, target = DM2_MIND_END;
    if ((reach & 0x77u) == 0u) return DM2_MIND_NO;
    if (m->p2 == 1 &&
        mind_find_item(m, 0x10, mind_possession(m, (uint16_t)m->handle),
                       -1) != DM2_MIND_END)
        return DM2_MIND_YES;
    if (m->p1 == 0) {
        x = m->slot[0x18] & 0x1f;
        y = (mind_slot16(m, 0x18) >> 5) & 0x1f;
    }
    for (at = mind_first(m, x, y); at != DM2_MIND_END && mind_db(at) <= 3;
         at = mind_next(m, at))
        if (mind_db(at) == 3 && (mind_word(m, at, 2) & 0x7fu) == 0x30u) break;
    if (at == DM2_MIND_END || mind_db(at) != 3) return DM2_MIND_NO;
    wanted = (uint16_t)(mind_word(m, at, 2) >> 7);
    if (m->p2 == 2) {
        const uint16_t other = mind_creature_ahead(m);
        if (other != DM2_MIND_NULL) {
            const int side = (mind_facing(m) + 2) & 3;
            at = mind_possession(m, other);
            for (int hop = 0; at != DM2_MIND_END && hop < 512;
                 ++hop, at = mind_next(m, at)) {
                uint16_t type;
                if (mind_side(at) == side &&
                    dm2_runtime_shop_item_distinctive_type(m->rt, at,
                                                           &type) &&
                    type == wanted)
                    return DM2_MIND_YES;
            }
            return DM2_MIND_NO;
        }
    }
    for (at = mind_first_loose(m, x, y);
         at != DM2_MIND_END && mind_db(at) < 5; at = mind_next(m, at))
        ;
    first = at;
    for (; at != DM2_MIND_END && mind_db(at) <= 10; at = mind_next(m, at)) {
        uint16_t type;
        if (dm2_runtime_shop_item_distinctive_type(m->rt, at, &type) &&
            type == wanted) {
            target = at;
            break;
        }
    }
    if (target == DM2_MIND_END) {
        const int16_t left = (int16_t)mind_slot16(m, 0x0e);
        mind_set_slot16(m, 0x0e, left - 1);
        if (left > 0) return mind_command(m, 0x1d, DM2_MIND_NO);
        mind_set_slot16(m, 0x0e, 3);
        return mind_command(m, 0x1e, DM2_MIND_NO);
    }
    /* Bring the wanted kind to the front of the pile. */
    while (first != target) {
        const uint16_t next = mind_next(m, first);
        int16_t head = (int16_t)mind_first(m, x, y);
        const int16_t root = head;
        if (next == DM2_MIND_END ||
            !dm2_v1_record_pool_cut_from_list(&m->rt->record_pools, &head,
                                              (int16_t)first) ||
            !dm2_v1_record_pool_append_to_list(&m->rt->record_pools, &head,
                                               (int16_t)first))
            break;
        if (head != root)
            (void)dm2_v1_dungeon_set_first_thing(m->dungeon, m->map, x, y,
                                                 (uint16_t)head);
        dm2_runtime_copy_tile_chain_to_image(m->rt, m->dungeon, m->map, x, y);
        first = next;
    }
    m->items &= 0x77u;
    m->cache_x = -1;
    (void)mind_items(m, 0x80, m->x, m->y, x, y, -1, 0x10);
    result = m->result;
    m->items = reach;
    return result;
}

/* PROCEED_XACT_64: put something on the counter. */
static int mind_put_on_table(DM2_Mind *m)
{
    const uint16_t reach = m->items;
    const uint16_t held = mind_possession(m, (uint16_t)m->handle);
    const int mask = m->p1 == -1 ? 0x3f : m->p1;
    if (held == DM2_MIND_END || (reach & 8u) == 0u ||
        mind_find_item(m, mask, held, -1) == DM2_MIND_END)
        return DM2_MIND_NO;
    m->items &= 8u;
    m->cache_x = -1;
    (void)mind_items(m, 0x81, m->x, m->y, -1, -1, mind_facing(m), mask);
    m->items = reach;
    return m->result;
}

static int mind_deal_mood(DM2_Mind *m, int percent)
{
    const int spare = 100 - percent > 1 ? 100 - percent : 1;
    const int close = mind_rand_n(m, spare) < 5;
    return close != (mind_randdir(m) == 0) ? 0x20 : 0x1b;
}

/* PROCEED_XACT_67: weigh what the party offers for the goods. */
static int mind_haggle(DM2_Mind *m)
{
    const int facing = mind_facing(m), opposite = (facing + 2) & 3;
    const uint16_t other = mind_creature_ahead(m);
    int16_t left = (int16_t)mind_slot16(m, 0x0e), before;
    uint16_t goods, coins[18];
    int offer, more, need, lower, percent, count;
    if (mind_goods_ahead(m, 2)) {
        mind_set_slot16(m, 0x0e, left - 1);
        if (left > 6) return mind_command(m, 0x1d, DM2_MIND_AGAIN);
        mind_set_slot16(m, 0x0e, mind_randdir(m) + 9);
        return mind_command(m, 0x1f, DM2_MIND_AGAIN);
    }
    if (other == DM2_MIND_NULL) return DM2_MIND_NO;
    (void)mind_command(m, 0x1d, 0);
    goods = mind_possession(m, other);
    offer = mind_worth(m, goods, 0x10, facing, 0, 0, 0, -1, 0);
    more = mind_worth(m, goods, 7, facing, 0, 0, 0, -1, 0);
    if (more != -1) offer = offer == -1 ? more : offer + more;
    if (offer == -1) {
        mind_set_slot16(m, 0x10, 0);
        return DM2_MIND_NO;
    }
    need = mind_coins(m, mind_worth(m, goods, 0x10, opposite, 1, 1, 0, -1, 0),
                      coins, &count);
    before = (int16_t)mind_slot16(m, 0x10);
    mind_set_slot16(m, 0x10, offer);
    lower = need > 16 ? need - mind_rand_n(m, 16) * need / 100 : need;
    percent = lower > 0 ? 100 * offer / lower : 100;
    if (offer >= lower) {
        mind_set_slot16(m, 0x0e, offer < need ? offer : need);
        return mind_command(m, 0x1c, DM2_MIND_YES);
    }
    if (offer == before) {
        mind_set_slot16(m, 0x0e, left - 1);
        if (left > 0) {
            if (left - 1 > 6) mind_set_slot16(m, 0x0e, left - 5);
            return DM2_MIND_AGAIN;
        }
        return mind_command(m, percent > 0x4c ? mind_deal_mood(m, percent)
                                              : 0x1b, DM2_MIND_NO);
    }
    if (before == -1 || offer <= before) return DM2_MIND_AGAIN;
    if (mind_randdir(m) == 0 || percent > (mind_rand(m) & 7) + 0x4c) {
        mind_set_slot16(m, 0x0c, 0);
        return mind_command(m, mind_deal_mood(m, percent), DM2_MIND_AGAIN);
    }
    return DM2_MIND_AGAIN;
}

/* PROCEED_XACT_68: is the agreed price on the counter? */
static int mind_check_price(DM2_Mind *m)
{
    const int side = (mind_facing(m) + m->p1) & 3;
    const uint16_t other = mind_creature_ahead(m);
    uint16_t goods, coins[18];
    int cost, extra, paid, more, count;
    if (mind_goods_ahead(m, (m->p1 + 2) & 3))
        return mind_command(m, 0x1f, DM2_MIND_NO);
    if (other == DM2_MIND_NULL) return DM2_MIND_NO;
    goods = mind_possession(m, other);
    cost = mind_coins(m, mind_worth(m, goods, 0x10, (side + 2) & 3, 1, 1, 0,
                                    -1, 0), coins, &count);
    extra = mind_worth(m, goods, 7, (side + 2) & 3, 0, 0, 0, -1, 0);
    if (extra == -1) extra = 0;
    paid = mind_worth(m, goods, 0x10, side, 0, 0, 0, -1, 0);
    if (paid == -1) paid = 0;
    more = mind_worth(m, goods, 7, side, 0, 0, 0, -1, 0);
    if (more != -1) paid += more;
    if ((uint16_t)((int16_t)mind_slot16(m, 0x0e) + extra) > (uint16_t)paid)
        return mind_command(m, 0x1b, DM2_MIND_NO);
    if ((int16_t)mind_slot16(m, 0x10) != paid) {
        (void)mind_command(m, 0x1c, 0);
        mind_set_slot16(m, 0x10, paid);
    }
    paid -= cost + extra;
    mind_set_slot16(m, 0x0c, paid > 0 ? paid : 0);
    return DM2_MIND_YES;
}

/* PROCEED_XACT_82: name a price, or pay an amount out in coins. */
static int mind_pay(DM2_Mind *m)
{
    const uint16_t other = mind_creature_ahead(m);
    const int opposite = (mind_facing(m) + 2) & 3;
    uint16_t at, box = DM2_MIND_NULL, coins[18];
    int offset, amount, count;
    if (other == DM2_MIND_NULL || (mind_ai_flags(m, other) & 1u) == 0u)
        return DM2_MIND_NO;
    (void)mind_command(m, 0x1d, 0);
    if (m->p1 == 0) {
        const uint16_t goods = mind_possession(m, other);
        const int price = mind_worth(m, goods, 0x10, opposite, 0, 1, 1, -1,
                                     0);
        if (mind_find_item(m, 0x3e, goods, opposite) == DM2_MIND_END &&
            (price == 0 || price == -1))
            return DM2_MIND_NO;
        mind_set_slot16(m, 0x10, price > 0 ? price : 0);
        return DM2_MIND_YES;
    }
    offset = m->p1 == 1 ? 0x10 : m->p1 == 2 ? 0x0e : 0x0c;
    at = mind_possession(m, (uint16_t)m->handle);
    for (int hop = 0; at != DM2_MIND_END && hop < 512;
         ++hop, at = mind_next(m, at))
        if (dm2_runtime_floor_moneybox(m->rt, at)) {
            box = at;
            (void)dm2_runtime_wallet_tidy(m->rt, box);
        }
    m->p1 = 0x47;
    amount = (int16_t)mind_slot16(m, offset);
    if (amount <= 0)
        return mind_put_on_table(m) == DM2_MIND_AGAIN ? DM2_MIND_AGAIN
                                                      : DM2_MIND_YES;
    (void)mind_coins(m, amount, coins, &count);
    mind_set_slot16(m, offset, -1);
    if (count <= 0) return DM2_MIND_YES;
    while (--count >= 0) {
        const int16_t coin = dm2_v1_alloc_new_dbitem(&m->rt->record_pools,
                                                     coins[count]);
        if (coin == DM2_V1_RECORD_HANDLE_NULL) break;
        if (box == DM2_MIND_NULL ||
            !dm2_runtime_wallet_add(m->rt, box, (uint16_t)coin))
            (void)mind_give_to(m, (uint16_t)m->handle, (uint16_t)coin);
    }
    (void)mind_put_on_table(m);
    return DM2_MIND_AGAIN;
}

/* PROCEED_XACT_84: eat the first thing it carries. */
static int mind_eat(DM2_Mind *m)
{
    const uint16_t item = mind_possession(m, (uint16_t)m->handle);
    uint16_t w2;
    int gone = 0, draw;
    if (item == DM2_MIND_END) return DM2_MIND_NO;
    w2 = mind_word(m, item, 2);
    switch (mind_db(item)) {
    case 5: case 6: gone = (w2 & 0x80u) == 0u; break;
    case 8: gone = (w2 & 0x8000u) == 0u; break;
    case 10: {
        DM2_V1_GdatWordQueryReceipt food;
        memset(&food, 0, sizeof(food));
        gone = (w2 & 0x80u) == 0u ||
            (dm2_v1_query_gdat_food_value_from_record_receipt(
                 m->loader, DM2_GDAT_CATEGORY_MISCELLANEOUS, w2 & 0x7f,
                 &food) && food.accepted && food.value != 0u);
        break;
    }
    default: break;
    }
    if (gone) {
        if (mind_take_from(m, (uint16_t)m->handle, item))
            mind_destroy(m, item);
        return mind_command(m, 0, DM2_MIND_YES);
    }
    draw = mind_rand(m);
    if ((draw & 7) == 0) {
        (void)mind_items(m, 0x81, m->x, m->y, m->x, m->y, -1, 6);
        mind_set_slot16(m, 0x0e, mind_pack(m->x, m->y, m->map));
    } else if ((mind_rand(m) & 15) == 0) { /* a second draw, m_19BA4 */
        mind_set_slot16(m, 0x0e, -1);
    }
    return DM2_MIND_NO;
}

/* PROCEED_XACT_73: the creature's own marks. */
static int mind_marks(DM2_Mind *m)
{
    uint16_t word = dm2_runtime_record_rd16(m->rt, m->record + 10);
    const uint16_t before = word;
    const uint16_t bit = (uint16_t)(1u << (m->p1 & 15));
    int set;
    switch (m->p2) {
    case 0: case 1: case 2: case 16: case 17: case 18:
        set = (word & bit) != 0u;
        if ((m->p2 & 15) == 0) word &= (uint16_t)~bit;
        if ((m->p2 & 15) == 1) word |= bit;
        break;
    case 3: case 4: {
        const DM2_MindGoal *row = m->memory->goals;
        const int list = m->p2 == 3 ? 0x13 : 0x14;
        for (; row; ++row) {
            const uint16_t mark = (uint16_t)(1u << (row->w6 & 15u));
            if (row->list == list && row->w4 == 0) word |= mark;
            if (row->list == list && row->w4 == 1) word &= (uint16_t)~mark;
            if (row->more == 0u) break;
        }
        set = word != before;
        break;
    }
    default: return DM2_MIND_NO;
    }
    dm2_runtime_record_wr16(m->rt, m->record + 10, word);
    if (word != before && (m->p2 & 16) == 0) (void)mind_command(m, 0x33, 0);
    return set ? DM2_MIND_YES : DM2_MIND_NO;
}

/* PROCEED_XACT_74: take the next step of the way. */
static int mind_walk_on(DM2_Mind *m)
{
    const uint16_t word = dm2_runtime_record_rd16(m->rt, m->record + 10);
    const uint16_t target = mind_slot16(m, 0x18);
    int idle = m->ai->w22 >> 12;
    idle = idle != 0 && (mind_rand(m) & 15) <
        ((word & 0x2000u) != 0u ? idle >> 2 : idle);
    if (mind_follow_path(m) == 0) {
        int dir;
        if (target == mind_pack(m->x, m->y, m->map)) return DM2_MIND_YES;
        dir = mind_vector(m, m->x, m->y, target & 0x1f, (target >> 5) & 0x1f);
        if (dir == mind_facing(m)) return DM2_MIND_YES;
        if (idle && mind_randbit(m))
            return mind_command(m, 0, DM2_MIND_AGAIN);
        (void)mind_turn(m, dir);
        return m->result;
    }
    if (idle) return mind_command(m, 0, DM2_MIND_AGAIN);
    (void)mind_go(m, 0x80 | ((word & 0x1000u) != 0u ? 0x20 : 0), m->x, m->y,
                  -1, -1, m->slot[0x1b]);
    return m->result;
}

/* PROCEED_XACT.  The numbers are the DOS step codes; the readable source
 * names the functions seven lower from 63 on. */
static int mind_do_step(DM2_Mind *m, int code)
{
    const int facing = mind_facing(m);
    const uint16_t target = mind_slot16(m, 0x18);
    const int tx = target & 0x1f, ty = (target >> 5) & 0x1f;
    const uint16_t moves = m->moves, attacks = m->attacks;
    const uint16_t self = (uint16_t)m->handle;
    m->result = DM2_MIND_YES;
    m->cache_x = -1;
    switch (code) {
    case 63: /* straight on */
        return mind_go(m, 0x80, m->x, m->y, -1, -1, facing)
            ? DM2_MIND_AGAIN : DM2_MIND_YES;
    case 64: { /* turn, preferably towards a free tile */
        const int turn = mind_randbit(m) ? 1 : 3;
        if (!mind_go(m, 0x80, m->x, m->y, -1, -1, (facing + turn) & 3) &&
            !mind_go(m, 0x80, m->x, m->y, -1, -1, (facing - turn) & 3))
            (void)mind_turn(m, (facing + turn) & 3);
        /* The dispatcher drops the answer (SKULL.EXE 0x1aacf7). */
        return DM2_MIND_YES;
    }
    case 65: return mind_command(m, 0x13, DM2_MIND_YES);
    case 83: m->p1 = -1; m->p2 = 0;
        /* fall through */
    case 66: { /* pick up */
        const int mask = m->p1 == -1 ? m->memory->w4 : m->p1;
        if (m->p2 != 0 &&
            mind_find_item(m, mask, mind_possession(m, self), -1) !=
                DM2_MIND_END)
            return DM2_MIND_YES;
        (void)mind_items(m, 0x80, m->x, m->y, tx, ty, -1, mask);
        return m->result;
    }
    case 67: return mind_command(m, 0, DM2_MIND_YES);
    case 69: return mind_restock(m);
    case 70: return mind_ahead_has(m, m->p1, m->p2) ? DM2_MIND_YES
                                                    : DM2_MIND_NO;
    case 71: return mind_put_on_table(m);
    case 72: { /* wait for a customer behind the counter */
        const int x = m->x + 2 * dm2_v1_dir_dx[facing];
        const int y = m->y + 2 * dm2_v1_dir_dy[facing];
        const uint16_t other = mind_creature_at(m, x, y);
        mind_set_slot16(m, 0x0c, -1);
        if ((other != DM2_MIND_NULL &&
             (mind_ai_flags(m, other) & 1u) == 0u) || mind_party_at(m, x, y))
            return DM2_MIND_YES;
        return mind_command(m, 0x1d, DM2_MIND_AGAIN);
    }
    case 73: { /* wait for goods */
        const int16_t left = (int16_t)mind_slot16(m, 0x0e);
        if (mind_goods_ahead(m, 2)) {
            mind_set_slot16(m, 0x0e, left > 5 ? left - 1 : 9);
            return mind_command(m, left > 5 ? 0x1d : 0x1f, DM2_MIND_AGAIN);
        }
        if (mind_ahead_has(m, 0x10, 2) ||
            (m->p1 != 0 && mind_ahead_has(m, 7, 2)))
            return DM2_MIND_YES;
        if (left <= 0) {
            mind_set_slot16(m, 0x0e, 5);
            return mind_command(m, 0x1e, DM2_MIND_NO);
        }
        mind_set_slot16(m, 0x0e, left - 1 > 5 ? left - 6 : left - 1);
        return mind_command(m, 0x1d, DM2_MIND_NO);
    }
    case 74: return mind_haggle(m);
    case 75: return mind_check_price(m);
    case 76: /* turn the counter */
        mind_target(m, m->x + dm2_v1_dir_dx[facing],
                    m->y + dm2_v1_dir_dy[facing], target >> 10);
        m->slot[0x1d] = (uint8_t)m->p1;
        return mind_command(m, m->p1 == 1 ? 0x16 : 0x15, DM2_MIND_YES);
    case 77: { /* take from the counter */
        const int mask = m->p1 == -1 ? 0x3f : m->p1;
        const uint16_t other = mind_creature_ahead(m);
        mind_target(m, m->x + dm2_v1_dir_dx[facing],
                    m->y + dm2_v1_dir_dy[facing], target >> 10);
        m->slot[0x1c] = (uint8_t)((facing + 2) & 3);
        m->slot[0x1e] = (uint8_t)mask;
        if (other == DM2_MIND_NULL) return DM2_MIND_NO;
        if (mind_find_item(m, mask, mind_possession(m, other),
                           (facing + 2) & 3) == DM2_MIND_END)
            return DM2_MIND_YES;
        return mind_command(m, 0x18, DM2_MIND_AGAIN);
    }
    case 78: { /* use some things up and put others down */
        int mask = m->p2;
        if (mask != -2 &&
            (mask != -1 || (mask = (int16_t)m->memory->w6) != -1))
            mind_consume(m, self, mask & 0xff, -1, 0);
        if (mind_possession(m, self) == DM2_MIND_END) return DM2_MIND_NO;
        mask = m->p1;
        if (mask == -1 && (mask = (int16_t)m->memory->w4) == -1)
            return DM2_MIND_YES;
        if (mind_find_item(m, mask, mind_possession(m, self), -1) ==
            DM2_MIND_END)
            return DM2_MIND_NO;
        (void)mind_items(m, 0x81, m->x, m->y, m->x, m->y, -1, mask);
        return m->result;
    }
    case 79: case 94: case 95:
        return mind_command(m, m->p1 == -1 ? m->memory->w4 : m->p1,
                            DM2_MIND_YES);
    case 80: return mind_marks(m);
    case 81: return mind_walk_on(m);
    case 82: { /* attack */
        const DM2_MindMemory *memory = m->memory;
        const int mode = memory->kind == 8u ? 2 : memory->kind == 9u ? 3 : 0;
        m->slot[0x1e] = (uint8_t)memory->w4;
        if ((m->attacks & 8u) != 0u && memory->goals &&
            mind_stock(m, memory->goals, memory->list)->have <= 0)
            m->attacks &= (uint16_t)~8u;
        m->attacks &= memory->w6;
        (void)mind_attack(m, mode | 0x80, m->x, m->y, tx, ty, -1);
        m->attacks = attacks;
        return m->result;
    }
    case 84: { /* is there a way for one of the errands? */
        uint16_t path[DM2_MIND_MAX_PATH];
        const DM2_MindGoal *row = m->memory->goals;
        m->goal_count = 0;
        /* The mask stays as the last state machine of any creature left it
         * (v1e0580 is a global: DM2_PROCEED_XACT_77, c_ai.cpp:1569-1599). */
        for (; row; ++row) {
            if (row->list == 0x11 && row->w4 != -1)
                mind_add_goal(m, 0x14, row, row, 0x11, 0, DM2_MIND_NOWHERE,
                              0xff, 0);
            if (row->more == 0u) break;
        }
        /* c_ai.cpp:1596 asks with mode 3: only walls are in the way. */
        return m->goal_count > 0 &&
                mind_find_way(m, m->x, m->y, 3, m->goal_count, m->goals,
                              path) >= 0 ? DM2_MIND_YES : DM2_MIND_NO;
    }
    case 85: { /* face the party */
        int dir;
        m->result = DM2_MIND_NO;
        if (m->map != mind_party_map(m)) return DM2_MIND_NO;
        dir = mind_vector(m, m->x, m->y, mind_party_x(m), mind_party_y(m));
        if ((mind_tile(m, m->x + dm2_v1_dir_dx[dir],
                       m->y + dm2_v1_dir_dy[dir]) >> 5) != 0)
            (void)mind_turn(m, dir);
        return m->result;
    }
    case 86: { /* a lightning bolt to nowhere in particular */
        const int side = mind_randbit(m);
        m->slot[0x1e] = 0x82u;
        m->slot[0x1b] = (uint8_t)mind_randdir(m);
        m->slot[0x1c] = (uint8_t)((m->slot[0x1b] + side) & 3);
        m->slot[0x20] = 0u;
        return mind_command(m, 0x27 + side, DM2_MIND_YES);
    }
    case 87: /* a side step */
        m->moves |= 0x1800u;
        (void)mind_go(m, (m->p1 != 0 ? 6 : 0) | 0x80, m->x, m->y, -1, -1,
                      (facing + m->p1) & 3);
        m->moves = moves;
        return m->result;
    case 88:
        (void)mind_wall(m, m->memory->w6 | 0x80, m->x, m->y, tx, ty, -1,
                        m->memory->w4);
        return m->result;
    case 89: return mind_pay(m);
    case 90: { /* come out of hiding */
        const int hidden = (m->record[10] & 0x80u) != 0u;
        if (!hidden && m->p1 == 0) return DM2_MIND_NO;
        return mind_command(m, 0x23 + (m->p1 < 0 ? 0 : m->p1 > 2 ? 2 : m->p1),
                            hidden && m->p1 == 1 ? DM2_MIND_AGAIN
                                                 : DM2_MIND_YES);
    }
    case 91: return mind_eat(m);
    case 92: /* a mark on the floor turns it into another creature */
        for (uint16_t at = mind_first(m, m->x, m->y);
             at != DM2_MIND_END && mind_db(at) <= 3; at = mind_next(m, at)) {
            const uint16_t w2 = mind_word(m, at, 2);
            if (mind_db(at) != 2 || (w2 & 6u) != 2u ||
                ((w2 >> 11) & 0x1fu) != 1u)
                continue;
            m->slot[0x1e] = (uint8_t)(w2 >> 3);
            return mind_command(m, 0x3b, DM2_MIND_YES);
        }
        m->slot[0x17] = 0x13u;
        return mind_command(m, 0x33, DM2_MIND_NO);
    case 93: /* explode or summon */
        m->slot[0x20] = (uint8_t)m->memory->w4;
        m->slot[0x1e] = (uint8_t)m->memory->w6;
        return mind_command(m, m->p1 + 61, DM2_MIND_YES);
    case 96:
        (void)mind_door(m, m->memory->w6 | 0x80, m->x, m->y, tx, ty, -1);
        return m->result;
    case 97: return m->p1 > mind_rand_n(m, 100) ? DM2_MIND_YES : DM2_MIND_NO;
    case 98: {
        const uint16_t held = mind_possession(m, self);
        return mind_find_item(m, m->p1, held, -1) != DM2_MIND_END ||
            mind_find_item(m, m->p2, held, -1) != DM2_MIND_END
            ? DM2_MIND_YES : DM2_MIND_NO;
    }
    default: return DM2_MIND_YES;
    }
}

/* DM2_14cd_08f5: go to the row that belongs to the answer.  Returns whether
 * the state machine has moved. */
static int mind_next_step(DM2_Mind *m, int answer)
{
    const int row = m->slot[0x13];
    const uint8_t *step = mind_step(m, m->slot[0x12], row);
    int next;
    if (!step) {
        m->slot[0x12] = 0xffu;
        m->slot[0x13] = 0u;
        return 1;
    }
    next = answer == DM2_MIND_YES ? step[1] : step[2];
    switch (next) {
    case 0xfe: case 0xfd:
        m->slot[0x12] = 0xffu;
        m->slot[0x13] = 0u;
        return 1;
    case 0xfb: m->slot[0x13] = (uint8_t)(row + 1); return 1;
    case 0xfa: m->slot[0x13] = (uint8_t)(row - 1); return 1;
    case 0xf9: return 0;
    case 0xf8: m->slot[0x13] = (uint8_t)(row + 2); return 1;
    default:
        m->slot[0x13] = (uint8_t)next;
        return next != row;
    }
}

/* DECIDE_NEXT_XACT */
static int mind_decide_step(DM2_Mind *m)
{
    int row = m->slot[0x13];
    const uint8_t *step = mind_step(m, m->slot[0x12], row);
    while (step && (step[0] & 0x80u) != 0u) {
        if (step[0] == 0xf6u && step[1] < 2u)
            mind_set_slot16(m, 0x0e + 2 * step[1], (int8_t)step[2]);
        step = mind_step(m, m->slot[0x12], ++row);
    }
    if (!step) return -1;
    m->slot[0x13] = (uint8_t)row;
    m->p1 = (int8_t)step[3];
    m->p2 = (int8_t)step[4];
    return step[0];
}

/* ------------------------------------------------------------------ */
/* The think step                                                       */
/* ------------------------------------------------------------------ */

/* DM2_14cd_0067 (SELECT_CREATURE_4EFE): roll the creature's moods and pick
 * the list of goals that goes with them. */
static const DM2_MindList *mind_pick_list(DM2_Mind *m, int *index)
{
    uint16_t word = dm2_runtime_record_rd16(m->rt, m->record + 10);
    const int draw = mind_rand(m);
    const DM2_MindRule *rule = m->tables->rules[m->brain];
    int any = -1, full = -1, chosen = -1, rows = 2;
    if (m->map != mind_party_map(m)) {
        if ((draw & (m->slot[0x12] == 0xffu ? 0x30 : 0x70)) == 0) {
            word |= 0x8000u;
            word &= (uint16_t)~0x4000u;
        }
    } else {
        word &= 0x7fffu;
    }
    if ((word & 0x8000u) == 0u &&
        (draw & ((word & 8u) != 0u ? 0x380 : 0xf80)) == 0)
        word ^= 0x4000u;
    if (draw % (16 - ((m->ai->w22 >> 4) & 15)) == 0) word &= (uint16_t)~0x20u;
    if ((m->flags & 0x400u) != 0u) word |= 0x2000u;
    else if ((draw & 0x38) == 0) word &= (uint16_t)~0x2000u;
    if ((draw & 0x3000) == 0) word &= (uint16_t)~0x10u;
    if ((draw & 3) == 0) word &= (uint16_t)~0x40u;
    if ((draw & 0x8008) == 0) word &= (uint16_t)~0x1000u;
    if ((m->flags & 2u) == 0u) rows *= 2 * ((m->handle & 3) + 1) - 1;
    if (mind_rand_n(m, rows) == 0) {
        const int full_hp = m->ai->BaseHP > 1u ? m->ai->BaseHP : 1;
        if (dm2_runtime_record_rd16(m->rt, m->record + 6) * 100 / full_hp >=
            0x19)
            word &= (uint16_t)~8u;
        else
            word |= 8u;
    }
    dm2_runtime_record_wr16(m->rt, m->record + 10, (uint16_t)(word & ~2u));
    for (int i = 0;; ++i) {
        const uint16_t want = rule[i].condition;
        if (want == 0u) {
            chosen = full >= 0 ? full : any >= 0 ? any : i;
            break;
        }
        if ((want & 0xc000u) == 0xc000u) {
            if (dm2_v1_get_glob_var(
                    (const DM2_V1_GlobVarState *)&m->game->glob_vars,
                    (uint16_t)(want & 0x3fffu)) != 0) {
                chosen = i;
                break;
            }
            continue;
        }
        if (want == word) {
            chosen = i;
            break;
        }
        if (any < 0 && (want & word) != 0u) any = i;
        if (full < 0 && (want & word) == want) full = i;
    }
    if (m->slot[0x16] != (uint8_t)chosen) {
        m->slot[0x16] = (uint8_t)chosen;
        m->slot[0x12] = 0xffu;
        m->slot[0x13] = 0u;
        /* DM2_14cd_0067 clears v1e07d8 here (c_ai.cpp:4710), but the first
         * DM2_13e4_01a3 of a thought comes later and loads the stored copy
         * over it, so the clearing only counts once that has run. */
        if (m->goal->loop && m->goal->loop->init_01a3_runs != 0) {
            m->memory->left = 0u;
            m->memory->kind = 0xffu;
        }
    }
    *index = rule[chosen].list;
    return &m->tables->lists[rule[chosen].list];
}

/* DM2_13e4_01a3: can the creature act right now?  Drawn once per think, after
 * the goal list is chosen; the message loop uses the same answer. */
static void mind_get_ready(DM2_Mind *m)
{
    DM2_V1_CcmLoopReceipt *loop = m->goal->loop;
    const int slow = 2 * (15 - (m->ai->w22 & 15));
    if (loop && loop->init_01a3_runs != 0) return;
    m->ready = mind_rand_n(m, slow + 1) + slow / 4 <=
        (int)(uint8_t)((uint8_t)m->rt->tick_count - m->slot[4]);
    if (loop) {
        ++loop->init_01a3_runs;
        loop->v1e058d = m->ready;
    }
}

static int mind_open(DM2_Mind *m, DM2_RuntimeCcmGoalContext *goal,
                     uint8_t *slot)
{
    DM2_V1_RuntimeState *rt = goal->runtime;
    DM2_MindMemory *memory;
    uint16_t brain = 0u;
    memset(m, 0, sizeof(*m));
    if (!rt || !rt->boot || !rt->record_pools_valid || !slot) return 0;
    m->goal = goal;
    m->rt = rt;
    m->slot = slot;
    m->dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    m->game = (DM2_V1_GameState *)rt->boot->dm2_state;
    m->loader = dm2_v1_boot_asset_loader(rt->boot);
    m->handle = goal->record_handle;
    m->record = dm2_v1_record_pool_address_mut(&rt->record_pools, m->handle);
    if (!m->dungeon || !m->game || !m->loader || !m->record ||
        !m->dungeon->record_graph_complete || m->dungeon->square_bytes != 1 ||
        dm2_v1_record_handle_pool(m->handle) != 4 ||
        dm2_v1_record_pool_record_size(4) < 16 ||
        goal->map < 0 || goal->map >= m->dungeon->level_count ||
        goal->x < 0 || goal->y < 0 ||
        goal->x >= m->dungeon->level_widths[goal->map] ||
        goal->y >= m->dungeon->level_heights[goal->map] ||
        !dm2_v1_creature_ai_spec_def((int)m->record[4], &m->ai) || !m->ai ||
        !dm2_v1_creature_gdat_word1((int)m->record[4], &brain))
        return 0;
    m->tables = rt->boot->platform == DM2_PLATFORM_FMTOWNS_JA
        ? &dm2_mind_tables_towns : &dm2_mind_tables_pc;
    if (brain >= m->tables->brains) return 0;
    m->type = m->record[4];
    m->brain = brain;
    m->flags = m->tables->flags[brain];
    m->x = goal->x;
    m->y = goal->y;
    m->home = m->map = goal->map;
    m->start_command = g_dm2_mind_start_command;
    m->moves = m->ai->w10;
    if (slot[0x1a] == 0x05u && (slot[0x1f] == 1u || slot[0x1f] == 2u))
        m->moves &= 0x7fffu;
    m->attacks = m->ai->AttacksSpells;
    m->doors = m->ai->w16;
    m->items = m->ai->w12;
    m->walls = m->ai->w18;
    if (!dm2_v1_query_gdat_entry_data_index(
            m->loader, DM2_GDAT_CATEGORY_CREATURES, m->type,
            DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 7, &m->avoid))
        m->avoid = 0u;
    m->item_scan = 0xff;
    m->behind = dm2_runtime_party_behind_gate(rt);
    m->party.map = m->game->current_level;
    m->party.x = m->game->party_x;
    m->party.y = m->game->party_y;
    m->party.dir = m->game->party_dir;
    m->cache_x = m->cache_y = -1;
    memory = &g_dm2_mind_memory[m->record[5]];
    if (memory->owner != m->handle || !memory->valid) {
        memset(memory, 0, sizeof(*memory));
        memory->owner = m->handle;
        memory->valid = 1u;
        memory->kind = 0xffu;
        memory->position = DM2_MIND_NOWHERE;
    }
    m->memory = memory;
    m->ready = goal->loop && goal->loop->init_01a3_runs != 0 &&
        goal->loop->v1e058d;
    return 1;
}

/* Stand here any longer?  The middle part of DM2_14cd_09e2. */
static int mind_in_danger(DM2_Mind *m)
{
    if ((m->flags & 0x40u) != 0u ||
        mind_go(m, m->mode, m->x, m->y, m->x, m->y, -1))
        return 0;
    if (m->mode == 5 && mind_missile_coming(m, m->x, m->y)) return 1;
    if (!m->ready || !mind_attack(m, 0, m->x, m->y, -1, -1, mind_facing(m)))
        return 1;
    return mind_rand_n(m, ((m->ai->w24 >> 8) & 15) / 4 + 1) <= 1;
}

/* Returns 1 when a way out was found. */
static int mind_flee(DM2_Mind *m, int careless)
{
    uint16_t word = dm2_runtime_record_rd16(m->rt, m->record + 10);
    word |= 0x2000u;
    dm2_runtime_record_wr16(m->rt, m->record + 10, word);
    for (;; careless = 1) {
        int dir, turn;
        if ((m->flags & 0x10u) != 0u &&
            (((word & 8u) != 0u && mind_randdir(m) != 0) ||
             ((word & 0x40u) != 0u && mind_randbit(m)) ||
             mind_randdir(m) == 0) &&
            mind_missile_coming(m, m->x, m->y)) {
            m->slot[0x12] = 0xffu;
            m->slot[0x13] = 0u;
            m->slot[0x1a] = 0x55u;
            return 1;
        }
        if (mind_follow_path(m) > 0) dir = m->slot[0x1b] & 3;
        else dir = mind_randbit(m) ? (mind_facing(m) + 2) & 3
                                   : mind_randdir(m);
        turn = mind_randbit(m) ? 1 : 3;
        for (int i = 0; i < 4; ++i, dir = (dir + turn) & 3)
            if (mind_go(m, (careless ? 0 : m->mode) | 0x80, m->x, m->y, -1,
                        -1, dir)) {
                m->slot[0x12] = 0xffu;
                m->slot[0x13] = 0u;
                return 1;
            }
        if (careless || !mind_randbit(m)) return 0;
    }
}

/* DM2_14cd_09e2: decide the next command.  Returns 0 when the session lacks
 * what the source needs and the older routines have to do. */
static int mind_think(DM2_Mind *m)
{
    const DM2_MindList *list;
    const uint8_t *step;
    uint8_t *slot = m->slot;
    int index, machine, how, arg, moved = 0;

    list = mind_pick_list(m, &index);
    m->mode = (m->flags & 0x40u) != 0u ? 0 : (m->flags & 0x20u) != 0u ? 4 : 5;
    if (index == m->tables->idle) {
        slot[0x1a] = 0u;
        return 1;
    }
    if (index == m->tables->stroll) {
        const int draw = mind_rand(m) & 7, dir = mind_facing(m);
        const int x = m->x + dm2_v1_dir_dx[dir], y = m->y + dm2_v1_dir_dy[dir];
        int kind;
        slot[0x1a] = 0u;
        if (draw > 3) return 1;
        if (draw == 0) {
            (void)mind_turn(m, (int)(m->rt->tick_count & 3));
            return 1;
        }
        slot[0x1b] = (uint8_t)dir;
        mind_target(m, x, y, 0); /* the source leaves the map bits clear */
        kind = mind_tile(m, x, y) >> 5;
        if (kind != 0 && kind != 7 &&
            (kind != 5 || !mind_teleporter_detail(m, x, y) ||
             mind_allowed_on(m, m->detail_map)))
            slot[0x1a] = 2u;
        return 1;
    }
    mind_get_ready(m);
    {
        const int careless = mind_randdir(m) == 0;
        if (mind_in_danger(m) && mind_flee(m, careless)) return 1;
    }
    slot[0x1a] = 0xffu;
    machine = mind_choose_goal(m, list);
    if (machine == DM2_MIND_NO) {
        slot[0x1a] = 0u;
        if ((m->stop_flags & 0x80) != 0) {
            if (mind_next_step(m, DM2_MIND_NO)) m->memory->left = 0u;
            slot[0x1a] = 0x33u;
        }
        return 1;
    }
    if (machine >= 0 && machine < m->tables->machine_count) {
        slot[0x12] = (uint8_t)machine;
        slot[0x13] = 0u;
    }
    step = mind_step(m, slot[0x12], slot[0x13]);
    if (!step) {
        slot[0x12] = 0xffu;
        slot[0x13] = 0u;
        slot[0x1a] = 0u;
        return 1;
    }
    how = step[5] & 0x1f;
    arg = step[6];
    for (int n = 0; slot[0x1a] == 0xffu; ++n) {
        int code, answer;
        if (moved) {
            const int now = (step = mind_step(m, slot[0x12], slot[0x13]))
                ? step[5] & 0x1f : 0;
            if (now != 0 && !(now == how && now != 1) &&
                !(now == 1 && how == 1 && step[6] == arg)) {
                slot[0x1a] = 0x33u;
                break;
            }
        }
        code = mind_decide_step(m);
        answer = code < 0 ? DM2_MIND_NO : mind_do_step(m, code);
        if (answer != DM2_MIND_AGAIN && mind_next_step(m, answer)) moved = 1;
        if (moved) m->memory->left = 0u;
        if (n > 0x20) slot[0x1a] = 0u;
        if (slot[0x1a] == 0xffu && answer != DM2_MIND_AGAIN &&
            slot[0x12] == 0xffu)
            slot[0x1a] = 0u;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Carrying the command out                                             */
/* ------------------------------------------------------------------ */

static void dm2_runtime_turn_creature(DM2_V1_RuntimeState *rt,
                                      DM2_V1_DungeonData *dungeon,
                                      int16_t creature, int direction);
static void dm2_runtime_advance_tiles_time(DM2_V1_RuntimeState *rt,
                                           DM2_V1_DungeonData *dungeon,
                                           int map, int x, int y);
static void dm2_runtime_item_tile_opened(DM2_V1_RuntimeState *rt,
                                         DM2_V1_DungeonData *dungeon,
                                         int16_t item, int map, int x, int y);
static int dm2_runtime_move_record_between_tiles(
    DM2_V1_RecordPoolSet *pools, DM2_V1_DungeonData *dungeon,
    int source_map, int source_x, int source_y,
    int destination_map, int destination_x, int destination_y,
    int16_t missile, int16_t destination_missile);
static int dm2_runtime_missile_cloud(
    DM2_V1_RuntimeState *rt, DM2_V1_DungeonData *dungeon, int map, int x,
    int y, uint16_t effect, int strength, int cell);
static void dm2_runtime_queue_wall_switch_sound(
    DM2_V1_RuntimeState *rt, const DM2_V1_DungeonData *dungeon,
    const DM2_V1_GameState *game, const uint8_t *live, uint16_t handle);
static int dm2_runtime_process_moverec_timer(
    void *user, const DM2_V1_SourceTimer *timer, uint16_t source_index,
    DM2_V1_ProceedTimersReceipt *receipt);
static void dm2_runtime_note_creature_move(
    DM2_V1_RuntimeState *rt, int16_t handle, int from_map, int from_x,
    int from_y, int to_map, int to_x, int to_y);
static int dm2_runtime_mind_minion(DM2_V1_RuntimeState *rt, uint8_t type,
                                   int power, int direction, int x, int y,
                                   int map, int facing);
/* A thing that falls out of the air where its missile ends comes from no tile
 * (x = -2): teleporters do not turn it (c_move.cpp:2646, c_record.cpp:1513). */
static int g_dm2_destination_unturned;
static int g_dm2_destination_falls; /* pits passed by the last resolution */

/* Rollbacks may replace the pools, so the record is looked up again. */
static int mind_refresh(DM2_Mind *m)
{
    m->record = dm2_v1_record_pool_address_mut(&m->rt->record_pools,
                                               m->handle);
    return m->record != NULL;
}

static void mind_noise_env(DM2_Mind *m, DM2_V1_SoundQueueEnv *env)
{
    *env = m->rt->sound_env;
    env->current_map = (int16_t)m->map;
    env->facing = (uint16_t)m->rt->view_dir;
    env->party_x = (int16_t)mind_party_x(m);
    env->party_y = (int16_t)mind_party_y(m);
    env->gametick = m->rt->tick_count;
}

/* QUEUE_NOISE_GEN1 with sound category 3 or 0x0f. */
static void mind_noise(DM2_Mind *m, int category, int index, int sound,
                       int volume, int range, int x, int y)
{
    DM2_V1_SoundQueueEnv env;
    DM2_V1_SoundQueueReceipt receipt;
    if (!m->rt->sound_queue_ready) return;
    mind_noise_env(m, &env);
    memset(&receipt, 0, sizeof(receipt));
    (void)dm2_runtime_noise_gen1(
        &m->rt->sound_queue, (uint8_t)category, (uint8_t)index,
        (int8_t)sound, (int16_t)volume, (int16_t)range, (int16_t)x,
        (int16_t)y, 1, &env, &receipt);
}

/* The knock of an item that is put down. */
static void mind_item_noise(DM2_Mind *m, uint16_t item, int x, int y)
{
    DM2_V1_SkprojectQueryCls1Receipt first;
    DM2_V1_SkprojectQueryCls2Receipt second;
    DM2_V1_SoundQueueEnv env;
    DM2_V1_SoundQueueReceipt receipt;
    uint8_t cls1 = 0xffu, cls2 = 0xffu;
    memset(&first, 0, sizeof(first));
    memset(&second, 0, sizeof(second));
    if (!m->rt->sound_queue_ready ||
        !dm2_v1_skproject_query_cls1_from_record_ex(
            item, &m->rt->record_pools, &cls1, &first) || !first.valid ||
        !dm2_v1_skproject_query_cls2_from_record(
            item, &m->rt->record_pools, &cls2, &second) || !second.valid)
        return;
    mind_noise_env(m, &env);
    memset(&receipt, 0, sizeof(receipt));
    (void)dm2_runtime_noise_gen2(
        &m->rt->sound_queue, (int8_t)cls1, (int8_t)0x85, (int8_t)0xfe,
        (int8_t)cls2, (int16_t)x, (int16_t)y, 1, 0x3a, 0x80, &env, &receipt);
}

static void mind_target_xy(const DM2_Mind *m, int *x, int *y)
{
    const uint16_t packed = mind_slot16(m, 0x18);
    *x = packed & 0x1f;
    *y = (packed >> 5) & 0x1f;
}

/* table1d613a: 4 marks the commands that move the creature. */
static int mind_moves_tile(const DM2_Mind *m)
{
    int proven = 0;
    return (dm2_v1_ccm_dispatch_timing_flags(m->slot[0x1a], &proven) & 4u) !=
        0u && proven;
}

/* MOVE_RECORD_TO deletes a creature that would land on a level whose list
 * lacks its kind (c_moverec.cpp:520-540): what it carries and what it leaves
 * behind when it dies drop there, and it is taken off its old tile with
 * nothing more to drop. (from_map, from_x, from_y) is where it stands now;
 * one that stands nowhere has a from_x below 0 and keeps its record.
 * Returns 1 when that happened. */
static int dm2_runtime_creature_banished(
    DM2_V1_RuntimeState *rt, DM2_V1_DungeonData *dungeon, int16_t creature,
    int from_map, int from_x, int from_y, int map, int x, int y)
{
    const DM2_V1_GameState *game =
        (const DM2_V1_GameState *)rt->boot->dm2_state;
    const uint8_t *record =
        dm2_v1_record_pool_address(&rt->record_pools, creature);
    const DM2_AIDefinition *ai = NULL;
    uint16_t drops[DM2_DROP_SLOT_COUNT];
    DM2_V1_DropPossessionReceipt drop;
    DM2_V1_DeleteCreatureFullReceipt death;
    if (!record || !game ||
        !dm2_v1_creature_ai_spec_def((int)record[4], &ai) || !ai ||
        dm2_runtime_kind_allowed_on(dungeon, ai, record[4], map) ||
        (from_x >= 0 &&
         dm2_v1_get_creature_at(&rt->record_pools, dungeon, from_map, from_x,
                                from_y) != creature))
        return 0;
    memset(&drop, 0, sizeof(drop));
    memset(&death, 0, sizeof(death));
    for (int i = 0; i < DM2_DROP_SLOT_COUNT; ++i)
        drops[i] = dm2_v1_creature_drop_slot_word((int)record[4], i);
    (void)dm2_v1_drop_creature_possession(
        &rt->record_pools, dungeon, map, &rt->session_rng,
        dm2_v1_caii_get_ai_spec_flags_fn(), creature, x, y, 0, 1,
        game->party_x, game->party_y, game->party_dir, drops, NULL, 0, &drop);
    dm2_runtime_copy_tile_chain_to_image(rt, dungeon, map, x, y);
    if (from_x < 0) return 1;
    if (!dm2_v1_delete_creature_record_full(
            &rt->record_pools, dungeon, &rt->caii, &rt->timer_queue,
            &rt->session_rng, from_map, (unsigned long)rt->tick_count, from_x,
            from_y, 2, -1, game->party_x, game->party_y, game->party_dir,
            drops, &death))
        return 0;
    dm2_runtime_copy_tile_chain_to_image(rt, dungeon, from_map, from_x,
                                         from_y);
    return 1;
}

/* MOVE_RECORD_TO for the thinking creature: teleporters and pits first, then
 * the record, then the timer that is about to be queued again. */
static int mind_move_to(DM2_Mind *m, int map, int x, int y)
{
    DM2_V1_RuntimeState *rt = m->rt;
    const int from_map = m->map, from_x = m->x, from_y = m->y;
    const int facing = mind_facing(m), to_map = map, to_x = x, to_y = y;
    int dir = facing, sound = 0, damage, pushed = 0;
    g_dm2_destination_falls = 0;
    (void)dm2_runtime_record_tile_destination(rt, m->dungeon, m->handle,
                                              facing, &map, &x, &y, &dir,
                                              &sound);
    if (!mind_allowed_on(m, map) &&
        dm2_runtime_creature_banished(rt, m->dungeon, m->handle, from_map,
                                      from_x, from_y, map, x, y)) {
        m->gone = 1;
        return 1;
    }
    damage = 20 * g_dm2_destination_falls;
    if (map != from_map || x != from_x || y != from_y) {
        const int occupied = dm2_v1_get_creature_at(
            &rt->record_pools, m->dungeon, map, x, y) !=
            DM2_V1_RECORD_HANDLE_NULL ||
            /* A creature with flag 0x8000 shares the party's tile
             * (c_moverec.cpp:775). */
            ((m->ai->w0AIFlags & 0x8000u) == 0u &&
             map == mind_party_map(m) && x == mind_party_x(m) &&
             y == mind_party_y(m));
        if (occupied) {
            /* At the far end of a pit or teleporter it makes room for itself,
             * or waits outside until there is some (c_moverec.cpp:760-1005). */
            if (map == to_map && x == to_x && y == to_y) return 0;
            if (!dm2_runtime_creature_leaves(rt, m->dungeon, m->handle,
                                             from_map, from_x, from_y, 0))
                return 0;
            if (!dm2_runtime_make_room(rt, m->dungeon, map, m->handle, &x,
                                       &y)) {
                dm2_runtime_creature_gives_up_slot(rt, m->dungeon, m->handle);
                dm2_runtime_creature_waits(rt, map, x, y, m->handle, sound);
                m->gone = 1;
                return 1;
            }
            pushed = 1;
        }
        ++rt->dynamic_move_queue_admissions;
        if (map == from_map && !pushed) {
            DM2_V1_SourceTimer timer;
            memset(&timer, 0, sizeof(timer));
            timer.ticks_and_map = ((uint32_t)map << 24) |
                ((uint32_t)rt->tick_count & DM2_V1_SOURCE_TIMER_TICK_MASK);
            timer.type = sound ? 0x3du : 0x3cu;
            timer.value_a = (int16_t)(uint16_t)(x | (y << 8));
            timer.value_b = m->handle;
            rt->dynamic_move_pending_source_map = from_map;
            rt->dynamic_move_pending_source_x = from_x;
            rt->dynamic_move_pending_source_y = from_y;
            rt->dynamic_move_pending_record = m->handle;
            if (!dm2_runtime_process_moverec_timer(rt, &timer, 0u, NULL)) {
                rt->dynamic_move_pending_record = DM2_V1_RECORD_HANDLE_NULL;
                (void)mind_refresh(m);
                return 0;
            }
        } else {
            DM2_V1_MoveRecordToReceipt arrival;
            if (pushed ? !dm2_v1_move_record_to(
                             &rt->record_pools, m->dungeon, &rt->timer_queue,
                             m->handle, -4, 0, (int16_t)x, (int16_t)y, -1, map,
                             (uint32_t)rt->tick_count, &arrival) ||
                             !arrival.record_appended
                       : !dm2_runtime_move_record_between_tiles(
                             &rt->record_pools, m->dungeon, from_map, from_x,
                             from_y, map, x, y, m->handle, m->handle)) {
                (void)mind_refresh(m);
                return 0;
            }
            (void)dm2_v1_caii_note_minion_place(&rt->record_pools, m->handle,
                map, x, y, 0);
            ++rt->dynamic_move_timer_consumptions;
            ++rt->dynamic_move_successes;
            dm2_runtime_note_creature_move(rt, m->handle, from_map, from_x,
                                           from_y, map, x, y);
        }
        if (!mind_refresh(m)) return 0;
        m->map = m->home = m->goal->map = map;
        m->x = m->goal->x = x;
        m->y = m->goal->y = y;
        if (sound && map != from_map)
            mind_noise(m, 3, 0, 0x89, 0x61, 0x80, x, y);
        if (m->goal->timer) {
            m->goal->timer->value_a = (int16_t)(uint16_t)(x | (y << 8));
            m->goal->timer->ticks_and_map =
                (m->goal->timer->ticks_and_map & 0x00ffffffu) |
                (((uint32_t)map & 0xffu) << 24);
        }
    }
    if (dir != facing) dm2_runtime_turn_creature(rt, m->dungeon, m->handle,
                                                 dir);
    if (damage != 0)
        mind_set_slot16(m, 0x14, (int)mind_slot16(m, 0x14) + damage);
    return 1;
}

/* OPERATE_PIT_TELE_TILE: some creatures close the pit or teleporter that they
 * stand on while they leave it, and open it again behind them. */
static void mind_operate_tile(DM2_Mind *m, int x, int y, int close)
{
    const int raw = mind_tile(m, x, y);
    if ((raw >> 5) == 5) {
        const uint16_t first = mind_first(m, x, y);
        if (first == DM2_MIND_END || mind_db(first) != 1 ||
            ((mind_word(m, first, 4) >> 1) & 3u) == 3u)
            return;
    } else if ((raw >> 5) != 2) {
        return;
    }
    if (dm2_v1_dungeon_set_tile_raw(m->dungeon, m->map, x, y,
                                    close ? raw & ~8 : raw | 8) != 0)
        return;
    if (!close)
        dm2_runtime_advance_tiles_time(m->rt, m->dungeon, m->map, x, y);
    (void)mind_refresh(m);
}

static void mind_one_step_less(DM2_Mind *m)
{
    if (m->memory->left > 0u) --m->memory->left;
}

/* CREATURE_WALK_NOW */
static int32_t mind_walk_now(DM2_Mind *m)
{
    const int operates = (m->ai->b9x & 0x40u) != 0u;
    const int from_x = m->x, from_y = m->y;
    int x, y;
    mind_target_xy(m, &x, &y);
    if ((m->ai->w0AIFlags & 0x100u) != 0u) {
        m->slot[0x1a] = 0x26u;
        m->slot[0x1c] = 4u;
        /* c_creature.cpp, WALK_NOW: it rams what is ahead and then tries the
         * step all the same. */
        (void)dm2_runtime_ccm_attack_party(m->goal, m->slot, 0x26u, m->type);
    }
    if (!mind_go(m, m->slot[0x20] | 0x80, m->x, m->y, x, y,
                 (int8_t)m->slot[0x1b]) ||
        !mind_moves_tile(m))
        return 1;
    mind_target_xy(m, &x, &y);
    if (operates) mind_operate_tile(m, from_x, from_y, 1);
    if (!mind_move_to(m, m->map, x, y)) {
        if (operates) mind_operate_tile(m, from_x, from_y, 0);
        return 1;
    }
    if (m->gone) return 0;
    if (operates) mind_operate_tile(m, m->x, m->y, 0);
    mind_one_step_less(m);
    return 0;
}

/* CREATURE_CCM06 */
static void mind_face_next(DM2_Mind *m)
{
    int dir = m->slot[0x1d];
    if (((mind_facing(m) - dir) & 3) == 2)
        dir = (mind_rand(m) & 2) + dir + 1;
    m->record[0x0f] = (uint8_t)((m->record[0x0f] & 0xfcu) |
                                ((unsigned)dir & 3u));
    mind_sync(m, (uint16_t)m->handle);
}

/* CREATURE_JUMPS */
static int32_t mind_jump(DM2_Mind *m)
{
    int32_t result = 0;
    if (m->slot[0x1f] == 0u) {
        const uint8_t left = m->memory->left;
        int x, y;
        m->slot[0x1f] = 1u;
        result = mind_walk_now(m);
        m->memory->left = left;
        mind_target_xy(m, &x, &y);
        mind_target(m, x + dm2_v1_dir_dx[m->slot[0x1b] & 3],
                    y + dm2_v1_dir_dy[m->slot[0x1b] & 3],
                    mind_slot16(m, 0x18) >> 10);
    } else if (m->slot[0x1f] == 1u) {
        result = mind_walk_now(m);
        m->slot[0x1f] = result != 0 ? 2u : 3u;
    } else if (m->slot[0x1f] == 2u) {
        m->slot[0x1f] = 3u;
        (void)mind_move_to(m, m->map, m->x, m->y);
    }
    return result;
}

static int mind_take_from_tile(DM2_Mind *m, uint16_t item, int x, int y)
{
    DM2_V1_MoveRecordToReceipt move;
    memset(&move, 0, sizeof(move));
    return dm2_v1_move_record_to(
               &m->rt->record_pools, m->dungeon, &m->rt->timer_queue,
               (int16_t)item, (int16_t)x, (int16_t)y, -1, -1, -1, m->map,
               (uint32_t)m->rt->tick_count, &move) &&
        !move.fail_closed && move.record_cut;
}

/* CREATURE_TAKES_ITEM; appending ends the source's walk after one item. */
static int32_t mind_take_item(DM2_Mind *m)
{
    int x, y;
    mind_target_xy(m, &x, &y);
    for (uint16_t at = mind_first_loose(m, x, y); at != DM2_MIND_END;
         at = mind_next(m, at)) {
        if (mind_db(at) == 4 || !mind_is_carried(at) ||
            (m->slot[0x1c] != 0xffu && mind_side(at) != m->slot[0x1c]) ||
            !mind_can_handle(m, at, m->slot[0x1e]))
            continue;
        if (!mind_take_from_tile(m, at, x, y)) return 1;
        return mind_give_to(m, (uint16_t)m->handle, at) ? 0 : 1;
    }
    return 1;
}

/* MOVE_RECORD_TO(item, -1, 0, x, y) */
static int mind_put_on_tile(DM2_Mind *m, uint16_t item, int side, int x,
                            int y)
{
    const uint16_t placed = (uint16_t)((item & 0x3fffu) |
                                       ((unsigned)(side & 3) << 14));
    DM2_V1_MoveRecordToReceipt move;
    memset(&move, 0, sizeof(move));
    if (!dm2_v1_move_record_to(
            &m->rt->record_pools, m->dungeon, &m->rt->timer_queue,
            (int16_t)placed, -1, -1, (int16_t)x, (int16_t)y, -1, m->map,
            (uint32_t)m->rt->tick_count, &move) ||
        move.fail_closed || !move.record_appended)
        return 0;
    if ((mind_tile(m, x, y) >> 5) != 0)
        dm2_runtime_item_tile_opened(m->rt, m->dungeon, (int16_t)placed,
                                     m->map, x, y);
    return 1;
}

/* CREATURE_PUTS_DOWN_ITEM */
static int32_t mind_put_item(DM2_Mind *m)
{
    int x, y, count = 0;
    mind_target_xy(m, &x, &y);
    for (int hop = 0; hop < 64; ++hop) {
        const uint16_t item = mind_find_item(
            m, m->slot[0x1e], mind_possession(m, (uint16_t)m->handle), -1);
        if (item == DM2_MIND_END ||
            !mind_take_from(m, (uint16_t)m->handle, item))
            break;
        if (!mind_put_on_tile(m, item, m->slot[0x1c], x, y)) {
            (void)mind_give_to(m, (uint16_t)m->handle, item);
            break;
        }
        if (++count == 1) mind_item_noise(m, item, x, y);
        if ((m->slot[0x1e] & 0x40u) == 0u) break;
    }
    return count == 0 ? 1 : 0;
}

/* PLACE_MERCHANDISE and TAKE_MERCHANDISE: the table is a static creature on
 * the target tile and the goods are what it holds. */
static uint16_t mind_shop_table(DM2_Mind *m, int *x, int *y)
{
    uint16_t table;
    mind_target_xy(m, x, y);
    table = mind_creature_at(m, *x, *y);
    return table != DM2_MIND_NULL && (mind_ai_flags(m, table) & 1u) != 0u
        ? table : DM2_MIND_NULL;
}

static int32_t mind_place_goods(DM2_Mind *m)
{
    int x, y, count = 0;
    const uint16_t table = mind_shop_table(m, &x, &y);
    if (table == DM2_MIND_NULL) return 1;
    for (int hop = 0; hop < 64; ++hop) {
        const uint16_t item = mind_find_item(
            m, m->slot[0x1e], mind_possession(m, (uint16_t)m->handle), -1);
        DM2_V1_MoveRecordToReceipt move;
        int side;
        uint16_t placed;
        if (item == DM2_MIND_END ||
            !mind_take_from(m, (uint16_t)m->handle, item))
            break;
        side = m->slot[0x1c] == 0xffu ? mind_randdir(m) : m->slot[0x1c] & 3;
        placed = (uint16_t)((item & 0x3fffu) | ((unsigned)side << 14));
        if (dm2_runtime_floor_moneybox(m->rt, placed)) {
            uint8_t *box = dm2_v1_record_pool_address_mut(
                &m->rt->record_pools, (int16_t)placed);
            if (box) box[7] |= 4u;
        }
        /* SKULLWIN c_creature.cpp:2470 DM2_MOVE_RECORD_TO: the goods reach
         * the table through the tile, so its floor plates see them. */
        memset(&move, 0, sizeof(move));
        if (!dm2_v1_move_record_into_holder(
                &m->rt->record_pools, m->dungeon, &m->rt->timer_queue,
                (int16_t)placed, -1, -1, (int16_t)x, (int16_t)y, -1, m->map,
                (uint32_t)m->rt->tick_count, &move) ||
            move.fail_closed || !move.record_appended) {
            (void)mind_give_to(m, (uint16_t)m->handle, item);
            break;
        }
        if (++count == 1) mind_item_noise(m, placed, x, y);
        if ((m->slot[0x1e] & 0x40u) == 0u) break;
    }
    return count == 0 ? 1 : 0;
}

static int32_t mind_take_goods(DM2_Mind *m)
{
    int x, y, count = 0;
    const uint16_t table = mind_shop_table(m, &x, &y);
    if (table == DM2_MIND_NULL) return 1;
    for (int hop = 0; hop < 64; ++hop) {
        const uint16_t item = mind_find_item(
            m, m->slot[0x1e], mind_possession(m, table),
            m->slot[0x1c] == 0xffu ? -1 : m->slot[0x1c]);
        if (item == DM2_MIND_END || !mind_take_from(m, table, item)) break;
        /* c_creature.cpp:2544: DM2_MOVE_RECORD_TO off the map. */
        dm2_v1_move_record_notify(
            &m->rt->record_pools, m->dungeon, &m->rt->timer_queue,
            DM2_V1_MOVE_TRIGGER_GONE, item, m->map, x, y,
            (uint32_t)m->rt->tick_count);
        if (!mind_give_to(m, (uint16_t)m->handle, item & 0x3fffu)) {
            (void)mind_give_to(m, table, item);
            break;
        }
        ++count;
        if ((m->slot[0x1e] & 0x40u) == 0u) break;
    }
    return count == 0 ? 1 : 0;
}

/* FIND_LADDER_AROUND: the wall beside (x, y) with a ladder that leads up
 * (delta -1) or down.  *actuator is set for the old ladder actuator. */
static int mind_ladder_side(DM2_Mind *m, int x, int y, int delta,
                            uint16_t *actuator)
{
    *actuator = DM2_MIND_NULL;
    for (int dir = 0; dir < 4; ++dir) {
        uint16_t at = mind_first(m, x + dm2_v1_dir_dx[dir],
                                 y + dm2_v1_dir_dy[dir]);
        for (; at != DM2_MIND_END && mind_db(at) <= 3; at = mind_next(m, at)) {
            const uint16_t w2 = mind_word(m, at, 2);
            if (mind_db(at) == 3 && (w2 & 0x7fu) == 0x1cu) {
                const int map = w2 >> 7;
                if (map < m->dungeon->level_count &&
                    (int)m->dungeon->map_level_number[map] -
                        (int)m->dungeon->map_level_number[m->map] == delta) {
                    *actuator = at;
                    return dir;
                }
            } else if (mind_db(at) == 2 && (w2 & 6u) == 2u &&
                       ((w2 >> 11) & 0x1fu) >= 6u &&
                       ((w2 >> 11) & 0x1fu) <= 7u) {
                uint16_t up = 0u;
                (void)dm2_v1_query_gdat_entry_data_index(
                    m->loader, 9, (uint8_t)(w2 >> 3),
                    DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0x11, &up);
                if (delta == (up != 0u ? -1 : 1)) return dir;
            }
        }
    }
    return -1;
}

/* CREATURE_USES_LADDER_HOLE: stairs, pits taken on purpose and ladders. */
static int32_t mind_change_level(DM2_Mind *m)
{
    const int operates = (m->ai->b9x & 0x40u) != 0u;
    const int from_x = m->x, from_y = m->y;
    int x, y, facing, map;
    mind_target_xy(m, &x, &y);
    if (!mind_go(m, m->slot[0x20] | 0x80, m->x, m->y, x, y,
                 (int8_t)m->slot[0x1b]) ||
        !mind_moves_tile(m))
        return 1;
    facing = mind_facing(m);
    mind_target_xy(m, &x, &y);
    map = mind_slot16(m, 0x18) >> 10;
    if (map >= m->dungeon->level_count) return 1;
    if (m->slot[0x1a] == 0x39u || m->slot[0x1a] == 0x3au) {
        const int delta = m->slot[0x1a] == 0x39u ? -1 : 1;
        uint16_t actuator;
        int side = mind_ladder_side(m, m->x, m->y, delta, &actuator);
        if (actuator != DM2_MIND_NULL) {
            const uint16_t w4 = mind_word(m, actuator, 4);
            facing = (((w4 >> 3) & 3) + ((w4 & 0x20u) != 0u ? 0 : side)) & 3;
        } else {
            int other_x = m->x, other_y = m->y;
            const int here = m->map;
            const int other = mind_other_level(m, delta, &other_x, &other_y);
            side = -1;
            if (other >= 0) {
                m->map = other;
                side = mind_ladder_side(m, other_x, other_y, -delta,
                                        &actuator);
                m->map = here;
            }
            facing = side < 0 ? mind_randdir(m) : side;
        }
    } else if (m->slot[0x1a] == 0x35u || m->slot[0x1a] == 0x36u) {
        const int here = m->map;
        m->map = map;
        facing = mind_stair_side(m, x, y);
        m->map = here;
    }
    if (operates) mind_operate_tile(m, from_x, from_y, 1);
    {
        const uint8_t before = m->record[0x0f];
        m->record[0x0f] = (uint8_t)((before & 0xfcu) | (unsigned)facing);
        if (!mind_move_to(m, map, x, y)) {
            m->record[0x0f] = before;
            if (operates) mind_operate_tile(m, from_x, from_y, 0);
            return 1;
        }
        if (m->gone) return 0;
        mind_sync(m, (uint16_t)m->handle);
    }
    if (operates) mind_operate_tile(m, m->x, m->y, 0);
    mind_one_step_less(m);
    return 0;
}

static void mind_write_actuator(DM2_Mind *m, uint16_t actuator, int offset,
                                uint16_t value)
{
    uint8_t *record = dm2_v1_record_pool_address_mut(&m->rt->record_pools,
                                                     (int16_t)actuator);
    if (!record) return;
    dm2_runtime_record_wr16(m->rt, record + offset, value);
    mind_sync(m, actuator);
}

static int mind_fire(DM2_Mind *m, uint16_t actuator, int action, int delay)
{
    const uint8_t *record = mind_at(m, actuator);
    if (!record) return 0;
    (void)dm2_v1_invoke_actuator(&m->rt->timer_queue, &m->rt->record_pools,
                                 record, action, delay, m->map,
                                 (uint32_t)m->rt->tick_count);
    return 1;
}

/* The wall button half of MOVE_RECORD_AT_WALL: the button stays pressed for
 * data + 2 ticks, and action 3 sends an opening and a later closing event. */
static int mind_press_button(DM2_Mind *m, uint16_t actuator, uint16_t w4,
                             int data)
{
    const int action = (w4 >> 3) & 3, delay = (w4 & 0x20u) != 0u ? 0x10 : 0;
    DM2_V1_SourceTimer release;
    memset(&release, 0, sizeof(release));
    release.ticks_and_map = ((uint32_t)m->map << 24) |
        (((uint32_t)m->rt->tick_count + (uint32_t)data + 2u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    release.type = DM2_V1_TIMER_RELEASE_WALL_BUTTON;
    release.value_a = (int16_t)actuator;
    if (dm2_v1_source_timer_enqueue_allocated(&m->rt->timer_queue, &release,
                                              NULL, NULL) !=
        DM2_V1_SOURCE_TIMER_OK)
        return 0;
    mind_write_actuator(m, actuator, 4, (uint16_t)(w4 | 1u));
    if (action != 3) return mind_fire(m, actuator, action, delay);
    (void)mind_fire(m, actuator, 0, delay);
    return mind_fire(m, actuator, 1, data + 1 + delay);
}

/* The object a key hole or a coin slot takes; 0 when there is none. */
static int mind_wanted_item(DM2_Mind *m, uint16_t actuator, uint16_t *type)
{
    const int ornament = mind_wall_ornament(m, actuator);
    return ornament >= 0 &&
        dm2_v1_query_gdat_entry_data_index(m->loader, 9, (uint8_t)ornament,
                                           DM2_GDAT_ENTRY_TYPE_WORD_VALUE,
                                           0x0e, type);
}

/* MOVE_RECORD_TO of an item on a wall works every key hole on that side which
 * belongs to the item. */
static void mind_turn_key(DM2_Mind *m, int x, int y, int side, uint16_t item,
                          int placed)
{
    uint16_t type = 0xffffu;
    if (!dm2_runtime_shop_item_distinctive_type(m->rt, item, &type)) return;
    for (uint16_t at = mind_first(m, x, y);
         at != DM2_MIND_END && mind_db(at) <= 3; at = mind_next(m, at)) {
        uint16_t wanted = 0xffffu, w4;
        int action, signal;
        if (mind_db(at) != 3 || mind_side(at) != side ||
            (mind_word(m, at, 2) & 0x7fu) != 0x1au ||
            !mind_wanted_item(m, at, &wanted) || wanted != type)
            continue;
        w4 = mind_word(m, at, 4);
        if (((w4 >> 2) & 1) == placed) continue;
        signal = placed ^ ((w4 >> 5) & 1);
        action = (w4 >> 3) & 3;
        mind_write_actuator(m, at, 4, (uint16_t)(w4 ^ 4u));
        if (action == 3) action = signal ? 0 : 1;
        else if (!signal) continue;
        (void)mind_fire(m, at, action, 0);
    }
}

/* ADD_ITEM_CHARGE(item, 0) and ADD_ITEM_CHARGE(item, 15) */
static int mind_charge(DM2_Mind *m, uint16_t item)
{
    DM2_V1_SkprojectItemChargeReceipt charge;
    uint16_t word = mind_word(m, item, 2);
    memset(&charge, 0, sizeof(charge));
    return (int)dm2_v1_skproject_add_item_charge(item, &word, 0, &charge);
}

static void mind_recharge(DM2_Mind *m, uint16_t item)
{
    DM2_V1_SkprojectItemChargeReceipt charge;
    uint16_t word = mind_word(m, item, 2);
    uint8_t *record = dm2_v1_record_pool_address_mut(&m->rt->record_pools,
                                                     (int16_t)item);
    memset(&charge, 0, sizeof(charge));
    if (!record ||
        dm2_v1_record_pool_record_size(mind_db(item)) < 4) return;
    (void)dm2_v1_skproject_add_item_charge(item, &word, 15, &charge);
    if (charge.valid) dm2_runtime_record_wr16(m->rt, record + 2, word);
    mind_sync(m, item);
}

/* MOVE_RECORD_AT_WALL (SKULLWIN/c_events.cpp:3C1E5) as a creature uses it.
 * *item is what it holds out and becomes what it gets back. */
static void mind_operate_wall(DM2_Mind *m, int x, int y, int side,
                              uint16_t *item)
{
    uint16_t next;
    for (uint16_t at = mind_first(m, x, y);
         at != DM2_MIND_END && mind_db(at) <= 3; at = next) {
        const int empty = *item == DM2_MIND_NULL;
        uint16_t w2, w4, wanted = 0xffffu;
        int type, data, action, revert, idle, held = -1;
        next = mind_next(m, at);
        if (mind_db(at) != 3 || mind_side(at) != side) continue;
        w2 = mind_word(m, at, 2);
        w4 = mind_word(m, at, 4);
        type = w2 & 0x7f;
        data = w2 >> 7;
        action = (w4 >> 3) & 3;
        revert = (w4 >> 5) & 1;
        if (mind_is_alcove(m, at)) {
            if (!empty) {
                if (mind_put_on_tile(m, *item, side, x, y)) {
                    mind_turn_key(m, x, y, side, *item, 1);
                    *item = DM2_MIND_NULL;
                }
            } else {
                uint16_t last = DM2_MIND_NULL;
                for (uint16_t loose = mind_first_loose(m, x, y);
                     loose != DM2_MIND_END; loose = mind_next(m, loose))
                    if (mind_side(loose) == side && mind_is_carried(loose))
                        last = loose;
                if (last != DM2_MIND_NULL &&
                    mind_take_from_tile(m, last, x, y)) {
                    mind_turn_key(m, x, y, side, last, 0);
                    *item = last;
                }
            }
            continue;
        }
        if (!empty) {
            uint16_t found = 0u;
            if (dm2_runtime_shop_item_distinctive_type(m->rt, *item, &found))
                held = found;
        }
        switch (type) {
        case 0x01:
            if (action == 3) continue;
            idle = 0;
            break;
        case 0x02:
            idle = revert != (empty ? 1 : 0);
            break;
        case 0x15:
            if (empty || mind_charge(m, *item) == 0) {
                idle = 1;
                break;
            }
            /* fall through */
        case 0x03: {
            const int match = held == data;
            idle = revert == match;
            if (match && !idle && (w4 & 4u) != 0u) {
                mind_destroy(m, *item);
                *item = DM2_MIND_NULL;
            }
            break;
        }
        case 0x17: {
            const int state = (w4 & 4u) == 0u;
            if (!empty) continue;
            mind_write_actuator(m, at, 4, (uint16_t)(w4 ^ 4u));
            idle = state == revert;
            break;
        }
        case 0x46: {
            const uint16_t w6 = mind_word(m, at, 6);
            const uint16_t door = mind_first(m, (w6 >> 6) & 0x1f, w6 >> 11);
            if (door == DM2_MIND_END || mind_db(door) != 0 ||
                (mind_word(m, door, 2) & 0x2000u) == 0u)
                continue;
        }
            /* fall through */
        case 0x18: case 0x4a:
            if (!empty || (w4 & 1u) != 0u) continue;
            if (mind_press_button(m, at, w4, data) &&
                m->map == m->rt->dungeon_level)
                dm2_runtime_queue_wall_switch_sound(
                    m->rt, m->dungeon, m->game, mind_at(m, at), at);
            continue;
        case 0x1a: {
            uint16_t key = DM2_MIND_NULL;
            if (!mind_wanted_item(m, at, &wanted)) continue;
            if ((w4 & 4u) == 0u) {
                if (held != wanted || !mind_put_on_tile(m, *item, side, x, y))
                    continue;
                mind_turn_key(m, x, y, side, *item, 1);
                *item = DM2_MIND_NULL;
                return;
            }
            if (!empty) return;
            for (uint16_t loose = mind_first_loose(m, x, y);
                 loose != DM2_MIND_END; loose = mind_next(m, loose)) {
                uint16_t found = 0u;
                if (mind_side(loose) == side &&
                    dm2_runtime_shop_item_distinctive_type(m->rt, loose,
                                                           &found) &&
                    found == wanted) {
                    key = loose;
                    break;
                }
            }
            if (key == DM2_MIND_NULL) {
                key = (uint16_t)dm2_v1_alloc_new_dbitem(&m->rt->record_pools,
                                                        wanted);
                if (key == DM2_MIND_NULL) continue;
            } else if (!mind_take_from_tile(m, key, x, y)) {
                continue;
            }
            mind_recharge(m, key);
            mind_turn_key(m, x, y, side, key, 0);
            *item = key;
            return;
        }
        case 0x1b:
            if (data == 0 || held < 0 || !mind_wanted_item(m, at, &wanted) ||
                held != wanted)
                continue;
            mind_destroy(m, *item);
            *item = DM2_MIND_NULL;
            mind_write_actuator(m, at, 2,
                                (uint16_t)((w2 & 0x7fu) |
                                           ((unsigned)(data - 1) << 7)));
            idle = data != 1;
            if (!idle) mind_write_actuator(m, at, 4, (uint16_t)(w4 | 1u));
            break;
        default:
            continue;
        }
        if (action == 3) {
            action = idle ? 1 : 0;
            idle = 0;
        }
        if (idle) continue;
        if (m->map == m->rt->dungeon_level)
            dm2_runtime_queue_wall_switch_sound(
                m->rt, m->dungeon, m->game, mind_at(m, at), at);
        (void)mind_fire(m, at, action, 0);
    }
}

/* CREATURE_ACTIVATES_WALL */
static int32_t mind_use_wall(DM2_Mind *m)
{
    uint16_t item = DM2_MIND_NULL;
    const int side = ((int)m->slot[0x1d] + 2) & 3;
    int x, y;
    mind_target_xy(m, &x, &y);
    if (!mind_wall(m, m->slot[0x20] | 0x80, m->x, m->y, x, y, mind_facing(m),
                   m->slot[0x1e]))
        return 1;
    if (m->slot[0x20] != 2u && m->slot[0x1e] != 0xffu) {
        item = mind_find_item(m, m->slot[0x1e],
                              mind_possession(m, (uint16_t)m->handle), -1);
        if (item == DM2_MIND_END ||
            !mind_take_from(m, (uint16_t)m->handle, item))
            return 1;
    }
    mind_target_xy(m, &x, &y);
    mind_operate_wall(m, x, y, side, &item);
    if (item != DM2_MIND_NULL)
        (void)mind_give_to(m, (uint16_t)m->handle, item);
    (void)mind_refresh(m);
    return 0;
}

static int32_t mind_delete_self(DM2_Mind *m)
{
    uint16_t drops[DM2_DROP_SLOT_COUNT];
    DM2_V1_DeleteCreatureFullReceipt death;
    memset(&death, 0, sizeof(death));
    for (int i = 0; i < DM2_DROP_SLOT_COUNT; ++i)
        drops[i] = dm2_v1_creature_drop_slot_word((int)m->record[4], i);
    if (!dm2_v1_delete_creature_record_full(
            &m->rt->record_pools, m->dungeon, &m->rt->caii,
            &m->rt->timer_queue, &m->rt->session_rng, m->map,
            (unsigned long)m->rt->tick_count, m->x, m->y, 0, 1,
            mind_party_x(m), mind_party_y(m), mind_party_dir(m), drops,
            &death))
        return 0;
    dm2_runtime_copy_tile_chain_to_image(m->rt, m->dungeon, m->map, m->x,
                                         m->y);
    g_dm2_last_creature_damage.deallocated = death.dealloc_performed;
    g_dm2_last_creature_damage.drops_placed = death.drop.drops_placed;
    dm2_runtime_dropped_goods_fall(m->rt, m->dungeon, m->map, m->x, m->y);
    return DM2_V1_CCM_PROCEED_SUPPRESS_REQUEUE;
}

/* The creature becomes another kind (item byte) and starts `command`. */
static int32_t mind_become(DM2_Mind *m, int command)
{
    DM2_V1_CreatureAnimFrameReceipt frame;
    const DM2_AIDefinition *ai = NULL;
    const uint8_t type = m->slot[0x1e];
    uint16_t base = m->goal->adj ? (uint16_t)m->goal->adj[0] : 0u;
    int16_t info = m->goal->adj ? m->goal->adj[1] : 0;
    const uint8_t *row = NULL;
    if (!dm2_v1_creature_ai_spec_def((int)type, &ai) || !ai) return 1;
    memset(&frame, 0, sizeof(frame));
    (void)dm2_v1_creature_get_animation_frame(
        m->loader, &m->rt->session_rng, type, command, &base, &info, &row, 0,
        &frame);
    if (!frame.valid) return 1;
    m->slot[0x1a] = (uint8_t)command;
    m->slot[0x1f] = 0u;
    m->record[4] = type;
    m->type = type;
    m->ai = ai;
    dm2_runtime_record_wr16(m->rt, m->record + 6, (uint16_t)(ai->BaseHP +
        mind_rand_n(m, ai->BaseHP / 8 + 1)));
    mind_sync(m, (uint16_t)m->handle);
    if (m->goal->adj) {
        m->goal->adj[0] = (int16_t)base;
        m->goal->adj[1] = info;
    }
    if (m->goal->anim_row) *m->goal->anim_row = row;
    return mind_allowed_on(m, m->map) ? 0 : mind_delete_self(m);
}

static void mind_cloud(DM2_Mind *m, unsigned effect, int strength, int cell)
{
    (void)dm2_runtime_missile_cloud(m->rt, m->dungeon, m->map, m->x, m->y,
                                    (uint16_t)effect, strength, cell);
    (void)mind_refresh(m);
}

/* CREATURE_TRANSFORM */
static int32_t mind_transform(DM2_Mind *m)
{
    const int phase = m->slot[0x1f]++;
    int sound = 0x81;
    int32_t result = 0;
    if (m->slot[0x1a] != 0x3bu) {
        mind_cloud(m, 0xffa8u, 0xff, 0xff);
    } else {
        for (int n = mind_randdir(m) + 1; n > 0; --n) {
            const int cell = mind_rand_n(m, 5);
            mind_cloud(m, 0xff83u, mind_rand_n(m, 156) + 100,
                       cell == 4 ? 0xff : cell);
        }
        if (phase >= 1) mind_cloud(m, 0xffa8u, phase * 0x55, 0xff);
        if (phase < 3) {
            sound = 0x8b;
        } else {
            dm2_runtime_record_wr16(m->rt, m->record + 10, 0u);
            result = mind_become(m, 0x3c);
        }
    }
    mind_noise(m, 3, 0, sound, 0x6c, 0xc8, m->x, m->y);
    return result;
}

/* CREATURE_EXPLODE_OR_SUMMON */
static int32_t mind_explode(DM2_Mind *m)
{
    switch (m->slot[0x20]) {
    case 0: {
        int strength = m->ai->AttackStrength / 4 + 1;
        const int kill = m->slot[0x1e] != 0u;
        strength += mind_rand_n(m, strength);
        strength += mind_rand_n(m, strength);
        mind_cloud(m, 0xff80u,
                   strength < 20 ? 20 : strength > 255 ? 255 : strength, 0xff);
        return kill ? mind_delete_self(m) : 0;
    }
    case 1: {
        const int facing = mind_facing(m), dir = mind_randdir(m);
        const int made = dm2_runtime_mind_minion(
            m->rt, m->slot[0x1e], 7, dir, m->x, m->y, m->map, facing);
        (void)mind_refresh(m);
        return made ? 0 : 1;
    }
    case 2: return mind_become(m, 0x11);
    default: return 0;
    }
}

/* PROCEED_CCM for the commands that need the tables above.  *handled stays 0
 * for the ones the other owners carry out. */
static int32_t mind_proceed(DM2_Mind *m, uint8_t command, int *handled)
{
    int32_t result;
    int x, y;
    mind_target_xy(m, &x, &y);
    *handled = 1;
    switch (command) {
    case 0x01: case 0x02: case 0x09:
        return mind_walk_now(m);
    case 0x03: case 0x04:
        result = 0;
        if (m->slot[0x1f] == 0u) mind_face_next(m);
        else if (m->slot[0x1f] == 1u) result = mind_walk_now(m);
        ++m->slot[0x1f];
        return result;
    case 0x05:
        return mind_jump(m);
    case 0x06: case 0x07:
        mind_face_next(m);
        return 0;
    case 0x0b:
        /* CREATURE_CCM0B (skcrture.cpp:4495-4520): open or close the door,
         * whichever slot 0x20 asked for. */
        if (!mind_door(m, m->slot[0x20] | 0x80, m->x, m->y, x, y,
                       mind_facing(m)) || m->slot[0x1a] != 0x0bu) return 1;
        return dm2_v1_invoke_message(&m->rt->timer_queue, m->map, x, y, 0, 2,
                                     (int32_t)m->rt->tick_count, NULL) ? 0 : 1;
    case 0x0c: case 0x0d:
        result = 0;
        if (m->slot[0x1f] == 0u) {
            const uint8_t before = (uint8_t)mind_facing(m);
            mind_face_next(m);
            m->slot[0x1d] = before;
        } else if (m->slot[0x1f] == 1u) {
            mind_face_next(m);
            result = mind_take_item(m);
        }
        ++m->slot[0x1f];
        return result;
    case 0x13:
        return mind_delete_self(m);
    case 0x15: case 0x16: {
        const uint16_t other = mind_creature_at(m, x, y);
        const uint8_t *seen;
        if (other == DM2_MIND_NULL) return 1;
        seen = dm2_v1_record_pool_address_mut(&m->rt->record_pools,
                                              (int16_t)other);
        if (!seen) return 1;
        /* c_creature.cpp:2407 passes rotation type 0, so slot 0x1d is a
         * number of quarter turns: 3, then 1 back, or 2 to hand goods over. */
        dm2_runtime_turn_creature(m->rt, m->dungeon, (int16_t)other,
            ((dm2_runtime_record_rd16(m->rt, seen + 14) >> 8) +
             m->slot[0x1d]) & 3);
        return 0;
    }
    case DM2_CCM_PLACE_MERCHANDISE: return mind_place_goods(m);
    case DM2_CCM_TAKE_MERCHANDISE: return mind_take_goods(m);
    case 0x19: case 0x29: case 0x2a: case 0x2d: case 0x2e:
        return mind_put_item(m);
    case 0x1a: case 0x2b: case 0x2c:
        return mind_take_item(m);
    case 0x2f: case 0x30: case 0x31:
        return mind_use_wall(m);
    case 0x35: case 0x36: case 0x37: case 0x38: case 0x39: case 0x3a:
        return mind_change_level(m);
    case 0x3b: case 0x3c:
        return mind_transform(m);
    case 0x3d: case 0x3e: case 0x3f: case 0x40:
        return mind_explode(m);
    case 0x55:
        mind_cloud(m, 0xff8eu, mind_rand_n(m, 40) + 20, 0xff);
        return 0;
    default:
        *handled = 0;
        return 0;
    }
}

/* DM2_13e4_0982 (c_ai.cpp:5619-5637) stores v1e07d8 after a thought only
 * while it holds a way or a goal.  Otherwise the older copy stays, and the
 * next thought starts from it. */
static void dm2_runtime_mind_store(uint8_t caii_index, int16_t handle)
{
    DM2_MindMemory *working = &g_dm2_mind_memory[caii_index];
    DM2_MindMemory *stored = &g_dm2_mind_stored[caii_index];
    if (!working->valid || working->owner != handle) return;
    if (working->length != 0u || working->kind != 0xffu)
        *stored = *working;
    else if (stored->valid && stored->owner == handle)
        *working = *stored;
}

/* A new session knows nothing about what the creatures were up to. */
static void dm2_runtime_mind_reset(void)
{
    memset(g_dm2_mind_memory, 0, sizeof(g_dm2_mind_memory));
    memset(g_dm2_mind_stored, 0, sizeof(g_dm2_mind_stored));
    g_dm2_mind_shift = 1u;
}
