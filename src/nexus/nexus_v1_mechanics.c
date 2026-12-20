#include "nexus_v1_mechanics.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_scene_resources.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_squares.h"
#include "nexus_v1_creatures.h"
#include "nexus_v1_combat.h"
#include "nexus_v1_inventory.h"
#include "nexus_v1_item_use.h"
#include "nexus_v1_drops.h"
#include "nexus_v1_script_vm.h"
#include "nexus_v1_sound.h"
#include "nexus_v1_rasterizer.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_magic.h"
#include "nexus_v1_automap.h"
#include "nexus_v1_light.h"
#include "nexus_v1_status.h"
#include "nexus_v1_rest.h"
#include "nexus_v1_encumbrance.h"
#include "nexus_v1_throw.h"
#include "nexus_v1_save.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_saturn_position.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ReDMCSB/DM.BIN are useful format and compatibility references, but they do
 * not prove that Nexus Saturn owns the same command routing or state writes.
 * The V1 tick loop gates all retail subsystem dispatch behind this function.
 * Keep the production answer false until an original Saturn trace binds the
 * action producer, consumer order and writes; source-less fixture callers
 * are handled explicitly by the surrounding NEXUS_SRC_NONE branches. */
int nexus_v1_action_semantics_proven(void)
{
    return 0;
}

/* The source-less engine is the explicit compatibility/diagnostic owner for
 * parser and mechanics probes.  It is never used by a retail ISO/extracted
 * session; those still require the Saturn action receipt above. */
static int mechanics_action_owner_available(const Nexus_V1_Engine *engine)
{
    return engine && (engine->source == NEXUS_SRC_NONE ||
                      nexus_v1_action_semantics_proven());
}

/* Nexus V1 mechanics — assembled game loop.
 * Combines: movement, square events, creature AI, combat, resource drain,
 * script triggers, sound triggers.
 * Source: DM1 game loop (CLIKMENU.C F0366 + FIRESTAFF game loop),
 * ReDMCSB COMMAND.C, MOVESENS.C, CHAMPION.C, CREATURE.C.
 *
 * Tick rate: 55ms (18.2 Hz) — same as DM1.
 *
 * Order per tick:
 *   1. Input queue → command dispatch
 *   2. Movement (if command == step/turn)
 *   3. Square event (stairs/teleport/pit/alarm/exit)
 *   4. Creature AI tick
 *   5. Creature attack resolution (adjacent creatures attack party)
 *   6. Resource drain (food/water every N ticks)
 *   7. Script VM events (party move, level load, etc.)
 *   8. Sound triggers
 *
 * DM1 source references:
 *   CLIKMENU.C:167-169 (stairs turn), 176-179 (movement sensor order)
 *   CLIKMENU.C:237-255 (stamina), 264-276 (stairs step), 269-323 (step result)
 *   CLIKMENU.C:325-346 (cooldown assignment)
 *   MOVESENS.C:316-328 (move result), 752-783 (walk-on/off sensors)
 *   CHAMPION.C:2025-2048 (stamina decrement), 117-130 (turn)
 *   F0209_GROUP_ProcessEvents29to41 (creature AI timeline) */

#define FOOD_DRAIN_TICKS   60
#define WATER_DRAIN_TICKS  60
#define NEXUS_MAX_LEVEL    (NEXUS_MAX_LEVELS - 1)

/* A host command supplies one input tick. Retail dash doubles the travel
 * scale while retaining the collision probe scale. */
static int mechanics_saturn_travel(Nexus_MechanicsState *st,
                                    Nexus_V1_Engine *engine, int command)
{
    Nexus_V1_GameState next;
    const uint16_t retained[5] = {0xffffU, 0xffffU, 0xffffU, 0xffffU, 0xffffU};
    uint32_t response;
    uint16_t angle;
    int32_t terrain, offset;
    int64_t difference;
    int status, square;
    Nexus_SaturnTravelStatus previous_status;
    int previous_x, previous_y;
    if (!st) return 0;
    previous_status = st->saturn_travel_status;
    previous_x = st->saturn_travel_x;
    previous_y = st->saturn_travel_y;
    st->saturn_travel_status = NEXUS_SATURN_TRAVEL_UNAVAILABLE;
    st->saturn_travel_x = st->saturn_travel_y = -1;
    st->saturn_travel_square = -1;
    if (!engine || !engine->game.saturn_live_pose_bound ||
        !engine->current_level_dgn_data || engine->current_level_dgn_size <= 0 ||
        engine->game.current_level != st->map_index ||
        engine->game.party_x != st->party_x || engine->game.party_y != st->party_y ||
        engine->game.party_dir != st->party_dir) return 0;
    {
        size_t dm_size;
        if (!nexus_v1_engine_scene_dm(engine, &dm_size)) return 0;
    }
    if (!engine->saturn_motion_dm ||
        !nexus_v1_grid_placement_height(engine->current_level_dgn_data,
            (size_t)engine->current_level_dgn_size, engine->game.saturn_live_placement,
            16, &terrain)) return 0;
    difference = (int64_t)engine->game.saturn_live_height - terrain;
    if (difference < INT32_MIN || difference > INT32_MAX) return 0;
    offset = (int32_t)difference;
    angle = engine->game.saturn_live_heading;
    if (command == NEXUS_CMD_BACKWARD) angle = (uint16_t)(angle + 0x8000U);
    else if (command == NEXUS_CMD_STRAFE_RIGHT) angle = (uint16_t)(angle - 0x4000U);
    else if (command == NEXUS_CMD_STRAFE_LEFT) angle = (uint16_t)(angle + 0x4000U);
    next = engine->game;
    status = nexus_v1_game_advance_saturn_pose(&next, &engine->current_level,
            engine->current_level_dgn_data, (size_t)engine->current_level_dgn_size,
            engine->saturn_motion_dm, (size_t)engine->saturn_motion_dm_size,
            angle, st->saturn_dash ? 0x800 : 0x400, st->saturn_dash ? 0x800 : 0x400,
            1, 0x9000, offset, retained, 0xffffU, &response);
    if (status != 1) {
        if (status == 0) st->saturn_travel_status = NEXUS_SATURN_TRAVEL_COLLISION;
        return 0;
    }
    square = nexus_v1_level_get_square(&engine->current_level, next.party_x, next.party_y);
    st->saturn_travel_x = next.party_x;
    st->saturn_travel_y = next.party_y;
    st->saturn_travel_square = square;
    /* Crossing special squares requires their separate event owner. */
    if ((next.party_x != st->party_x || next.party_y != st->party_y) &&
        square != NEXUS_SQUARE_FLOOR) {
        st->saturn_travel_status = NEXUS_SATURN_TRAVEL_EVENT_BLOCKED;
        if (engine->debug_enabled &&
            (previous_status != st->saturn_travel_status ||
             previous_x != st->saturn_travel_x || previous_y != st->saturn_travel_y))
            printf("Nexus: travel to (%d,%d) square %d awaits event owner\n",
                   st->saturn_travel_x, st->saturn_travel_y, square);
        return 0;
    }
    st->saturn_travel_status = NEXUS_SATURN_TRAVEL_MOVED;
    engine->game = next;
    st->party_x = next.party_x;
    st->party_y = next.party_y;
    return 1;
}

void nexus_mechanics_init(Nexus_MechanicsState *st,
                            int start_x, int start_y, int start_dir) {
    if (!st) return;
    memset(st, 0, sizeof(*st));
    st->party_x = start_x;
    st->party_y = start_y;
    st->party_dir = start_dir;
    /* No retail start selector has been captured yet. Keep mechanics
     * unplaced instead of inventing LEV00 as the active map. */
    st->map_index = -1;
    /* A native Saturn start selector has not placed the party yet. Do not
     * manufacture a living party from the caller's coordinates: explicit
     * fixture callers may still provide a concrete position, while the
     * unplaced (-1,-1,-1) state must remain inert until source-owned startup
     * evidence supplies the pose. */
    st->party_alive = (start_x >= 0 && start_y >= 0 && start_dir >= 0) ? 1 : 0;
    st->gold_pieces = 0;
    st->game_over = 0;
    st->game_over_reason = 0;
    st->pending_level_change = -1;
    st->pending_teleport = 0;
    st->move_cooldown_ticks = 0;
    st->saturn_turn_speed = 0x0a0000;
    st->total_ticks = 0;
    st->food_drain_timer = FOOD_DRAIN_TICKS;
    st->water_drain_timer = WATER_DRAIN_TICKS;
    st->input_head = 0;
    st->input_tail = 0;
    st->input_count = 0;
    st->use_item_slot = -1;
    st->spell_power = -1;
    st->spell_element = -1;
    st->spell_form = -1;
    st->spell_align = -1;
}

int nexus_mechanics_saturn_press(Nexus_MechanicsState *st, int command, uint32_t frame)
{
    int repeated;
    if (!st || (command != NEXUS_CMD_FORWARD && command != NEXUS_CMD_BACKWARD &&
        command != NEXUS_CMD_TURN_LEFT && command != NEXUS_CMD_TURN_RIGHT &&
        command != NEXUS_CMD_STRAFE_LEFT && command != NEXUS_CMD_STRAFE_RIGHT)) return -1;
    repeated = st->saturn_has_press && st->saturn_last_press_command == command &&
               (uint32_t)(frame - st->saturn_last_press_frame) <= 14u;
    st->saturn_has_press = 1;
    st->saturn_last_press_command = command;
    st->saturn_last_press_frame = frame;
    st->saturn_quarter_request = 0;
    if (repeated && command == NEXUS_CMD_FORWARD) st->saturn_dash = 1;
    if (repeated && command == NEXUS_CMD_BACKWARD) st->saturn_dash = 0;
    if (repeated && (command == NEXUS_CMD_TURN_LEFT || command == NEXUS_CMD_TURN_RIGHT))
        st->saturn_quarter_request = command;
    return repeated;
}

int nexus_mechanics_push_command(Nexus_MechanicsState *st, int command) {
    if (!st || command <= NEXUS_CMD_NONE || command >= NEXUS_CMD_COUNT ||
        st->input_count >= 8) return -1;
    st->input_queue[st->input_tail] = command;
    st->input_tail = (st->input_tail + 1) % 8;
    st->input_count++;
    return 0;
}

int nexus_mechanics_pop_command(Nexus_MechanicsState *st, int *out_cmd) {
    if (!st || st->input_count <= 0) return 0;
    if (out_cmd) *out_cmd = st->input_queue[st->input_head];
    st->input_head = (st->input_head + 1) % 8;
    st->input_count--;
    return 1;
}

int nexus_mechanics_party_alive(const Nexus_MechanicsState *st, Nexus_V1_Engine *engine) {
    /* Check if at least one living party champion is alive.
     * engine pointer required — st does not carry engine state.
     * Source: DM1 CLIKMENU.C F0366 — party dead when all 4 champions dead.
     * A party with zero members cannot be alive. */
    int i;
    (void)st;  /* engine carries the live champion state */
    if (!engine) return 0;
    if (engine->champions.party_count == 0) return 0; /* no party = dead */
    for (i = 0; i < engine->champions.party_count; i++) {
        int ci = engine->champions.party[i];
        if (ci < 0 || ci >= engine->champions.champion_count) continue;
        if (engine->champions.champions[ci].alive) return 1;
    }
    /* All dead */
    return 0;
}

void nexus_mechanics_get_party_pos(const Nexus_MechanicsState *st,
                                     int *out_x, int *out_y, int *out_dir) {
    if (!st) return;
    if (out_x) *out_x = st->party_x;
    if (out_y) *out_y = st->party_y;
    if (out_dir) *out_dir = st->party_dir;
}

void nexus_mechanics_teleport(Nexus_MechanicsState *st,
                                int target_x, int target_y, int target_level) {
    if (!st) return;
    st->pending_teleport = 1;
    st->teleport_target_x = target_x;
    st->teleport_target_y = target_y;
    st->teleport_target_level = target_level;
}

void nexus_mechanics_change_level(Nexus_MechanicsState *st, int target_level,
                                    int target_x, int target_y) {
    if (!st) return;
    st->pending_level_change = target_level;
    st->party_x = target_x;
    st->party_y = target_y;
    (void)target_y;
}

void nexus_mechanics_set_use_item_slot(Nexus_MechanicsState *st, int slot) {
    if (!st) return;
    st->use_item_slot = slot;
}

void nexus_mechanics_set_spell_runes(Nexus_MechanicsState *st,
                                     int power, int element, int form, int align) {
    if (!st) return;
    st->spell_power = power;
    st->spell_element = element;
    st->spell_form = form;
    st->spell_align = align;
}

void nexus_mechanics_clear_spell(Nexus_MechanicsState *st) {
    if (!st) return;
    st->spell_power = -1;
    st->spell_element = -1;
    st->spell_form = -1;
    st->spell_align = -1;
}

void nexus_mechanics_set_leader_slot(Nexus_MechanicsState *st, int slot) {
    if (!st) return;
    st->set_leader_slot = slot;
}

static uint64_t mechanics_fnv1a64_bytes(const uint8_t *data, size_t size) {
    uint64_t h = 1469598103934665603ULL;
    size_t i;
    if (!data) return 0;
    for (i = 0; i < size; i++) {
        h ^= data[i];
        h *= 1099511628211ULL;
    }
    return h;
}

/* Compute the actor-model signature for a Structure3 model index: FNV-1a64
 * over the extracted typed mesh rows (vertices + faces) of the exact
 * authenticated DGN buffer that loaded the level.  Returns 0 when the
 * retained buffer is unavailable or the entry cannot be extracted, which
 * degrades actor binding to the Structure3 index alone (documented in
 * nexus_v1_creature_actor_type_for).
 * Source: DMWeb DGN Structure3 model format,
 *         nexus_v1_dungeon.c nexus_v1_level_extract_structure3_mesh_entry. */
#define MECHANICS_ACTOR_MESH_MAX_VERTICES 512
#define MECHANICS_ACTOR_MESH_MAX_FACES 512
static uint64_t mechanics_structure3_model_signature(Nexus_V1_Engine *engine,
                                                     int model_index) {
    Nexus_V1_DgnStructure3Vector vertices[MECHANICS_ACTOR_MESH_MAX_VERTICES];
    Nexus_V1_DgnStructure3Face faces[MECHANICS_ACTOR_MESH_MAX_FACES];
    Nexus_V1_DgnStructure3MeshEntryReceipt receipt;
    uint64_t h = 1469598103934665603ULL;
    int i;

    if (!engine || !engine->current_level_dgn_data ||
            engine->current_level_dgn_size <= 0 || model_index < 0)
        return 0;
    memset(&receipt, 0, sizeof(receipt));
    if (!nexus_v1_level_extract_structure3_mesh_entry(
            &engine->current_level,
            engine->current_level_dgn_data,
            engine->current_level_dgn_size,
            model_index,
            vertices, MECHANICS_ACTOR_MESH_MAX_VERTICES,
            faces, MECHANICS_ACTOR_MESH_MAX_FACES,
            NULL, 0, &receipt) ||
            !receipt.valid ||
            receipt.vertex_count <= 0 ||
            receipt.vertex_count > MECHANICS_ACTOR_MESH_MAX_VERTICES ||
            receipt.face_count < 0 ||
            receipt.face_count > MECHANICS_ACTOR_MESH_MAX_FACES)
        return 0;
    for (i = 0; i < receipt.vertex_count; i++) {
        h ^= mechanics_fnv1a64_bytes((const uint8_t *)&vertices[i],
                                     sizeof(vertices[i]));
        h *= 1099511628211ULL;
    }
    for (i = 0; i < receipt.face_count; i++) {
        h ^= mechanics_fnv1a64_bytes((const uint8_t *)&faces[i],
                                     sizeof(faces[i]));
        h *= 1099511628211ULL;
    }
    return h;
}

/* Spawn creatures from authenticated DGN Structure1A actor records.
 * DMWeb documents Structure1A byte 0 as 00h/01h/02h (in LEV1.DGN only the
 * talking-head apparition model carries 01h) and Structure1B cell byte 4
 * bit 4 as "3D model is invisible by default (set only for Grey Lord in
 * LEV1.DGN)".  Across the retail LEV01-LEV15 corpus every Structure1A
 * record with kind 01h/02h is a creature actor placement: kind 01h
 * corresponds to the invisible-by-default cell bit (hidden actor), kind
 * 02h to a visible actor, and each record has exactly one Structure1B
 * owner cell.  Records with a missing or ambiguous owner stay fail-closed
 * (not spawned).  Returns the number of spawned actors.
 * Source: DMWeb DGN Structure1A/Structure1B, ReDMCSB DUNGEON.C F0151,
 *         GROUP.C F0183, CREATURE.C. */
static int mechanics_spawn_creatures_from_dgn(Nexus_V1_Engine *engine,
                                              int level_index) {
    const Nexus_V1_Level *level;
    int spawned = 0;
    int m, x, y;

    if (!engine) return 0;
    level = &engine->current_level;
    if (!level->structure1a_table_valid ||
            level->structure1a_model_count <= 0 ||
            level->structure1a_model_count > NEXUS_DGN_MAX_STRUCTURE1A_ENTRIES)
        return 0;

    for (m = 0; m < level->structure1a_model_count; m++) {
        const Nexus_V1_DgnStructure1AModel *model =
            &level->structure1a_models[m];
        int owner_x = -1, owner_y = -1, owners = 0;
        int dir, hidden;
        uint64_t signature;

        if (model->kind != 1U && model->kind != 2U) continue;

        /* Resolve the unique Structure1B owner cell for this model. */
        for (y = 0; y < NEXUS_MAX_MAP_SIZE; y++) {
            for (x = 0; x < NEXUS_MAX_MAP_SIZE; x++) {
                if (level->structure1a_owner_ref_valid[y][x] &&
                        level->structure1a_owner_refs[y][x] == (uint16_t)m) {
                    owner_x = x;
                    owner_y = y;
                    owners++;
                }
            }
        }
        if (owners != 1) continue; /* fail-closed: no unique spawn cell */

        /* Structure1A byte 2: Z rotation, 64 per quarter turn
         * (DMWeb).  Map onto NEXUS_DIR_NORTH/EAST/SOUTH/WEST. */
        dir = ((int)model->z_rotation >> 6) & 3;
        /* kind 01h == Structure1B invisible-by-default actor
         * (DMWeb: the Grey Lord on LEV1.DGN). */
        hidden = (model->kind == 1U) ? 1 : 0;
        signature = mechanics_structure3_model_signature(
            engine, (int)model->structure3_model_index);
        if (nexus_v1_creature_spawn_actor(&engine->creatures,
                                          owner_x, owner_y, dir, level_index,
                                          hidden,
                                          model->structure3_model_index,
                                          signature) >= 0) {
            spawned++;
        }
    }
    return spawned;
}

/* Load real Track 1 mechanics data for the current engine level.
 * Resets the registries before admitting only source-bound runtime data.
 * Structure1B door-like geometry is deliberately not copied into the
 * DM1-shaped door-state registry: no retail source join or Saturn consumer
 * trace proves that mapping. Synthetic fallbacks are blocked when real
 * records are present.
 * Source: DMWeb DGN Structure1F layout, DM1 MOVESENS.C/CHAMPION.C item use,
 *         ReDMCSB DUNGEON.C / COMMAND.C.
 * Returns 0 on success, -1 on bad arguments. */
int nexus_v1_mechanics_load_level(Nexus_V1_Engine *engine, int level_index) {
    const Nexus_V1_Level *level;
    int i;
    int has_real_data;

    if (!engine || level_index < 0 || level_index >= NEXUS_MAX_LEVELS) return -1;
    level = &engine->current_level;
    if (!engine->level_loaded || level->width != NEXUS_MAX_MAP_SIZE ||
        level->height != NEXUS_MAX_MAP_SIZE)
        return -1;

    has_real_data = level->geometry_info.structure1f_valid &&
                    level->structure1f_entry_count >= 0;

    /* Keep the API available for explicit NEXUS_SRC_NONE compatibility
     * callers, but do not interpret Structure1B geometry candidates as
     * closed doors. The authored Structure1E table has no proven cell join. */
    nexus_doors_init();
    nexus_teleporters_init();
    nexus_stairs_init();
    nexus_pits_init();
    nexus_altars_init();
    nexus_floor_init();
    nexus_gold_init();
    /* Reset the active creature pool for the new level (roster types and
     * evidence-gated actor bindings survive).
     * Source: ReDMCSB GROUP.C F0183 per-map active-group pool. */
    nexus_v1_creatures_reset_active(&engine->creatures);

    /* Spawn creatures from authenticated DGN Structure1A actor records
     * before any synthetic path may run: when real actor records exist,
     * real_actor_spawn_count > 0 blocks synthetic spawn fixtures. */
    (void)mechanics_spawn_creatures_from_dgn(engine, level_index);

    if (has_real_data) {
        /* Drop source-declared items only when ITEM.IBS has been
         * authenticated and parsed.  DMWeb Nexus DGN Structure1Fa byte 4 is
         * the ITEM.IBS item-declaration number.  ITEM.IBS word 20 is only the
         * inventory image association; it is not a second runtime item ID.
         * Keep the DGN declaration number as the source identity so a visual
         * receipt cannot silently turn into a different item. */
        if (engine->item_ibs_runtime_source.source_bound &&
            engine->item_ibs_bank.valid) {
            for (i = 0; i < level->structure1f_entry_count; ++i) {
                const Nexus_V1_DgnStructure1FEntry *e =
                    &level->structure1f_entries[i];
                if (e->family != NEXUS_V1_DGN_STRUCTURE1F_ITEMS) continue;
                if (e->x >= (uint8_t)level->width || e->y >= (uint8_t)level->height)
                    continue;
                if (e->item_id >= NEXUS_V1_ITEM_IBS_DECLARATION_COUNT) continue;
                if ((int)e->item_id >= nexus_itemdef_count()) continue;
                if (!nexus_itemdef_get((int)e->item_id)) continue;
                nexus_floor_drop_source(e->x, e->y, (int)e->item_id, 1,
                                        e->attribute1, e->attribute2, i);
            }
        }

        /* Structure1F records are retained as raw, source-bound evidence.
         * Their relation to the Structure1B square byte, destination fields,
         * and the Saturn event dispatcher is not proven.  In particular,
         * SDDRVS.TSK is authenticated as a sound-driver task, while the
         * SLEV/SAL event owner and selector order remain capture-gated.
         * Do not turn an apparent DGN sensor record into a live door,
         * teleporter, pit, or stairs route until an original-Saturn trace
         * proves that ownership and dispatch. */

        /* Structure1F floor decorations remain raw source-bound DGN records.
         * They do not identify Vi altars: the model/aspect-to-altar relation
         * and Saturn interaction owner are not source-locked. Keep them out
         * of the semantic altar registry until a retail consumer proves both
         * joins. */
    }

    /* Structure1B square values remain geometry evidence only.  A door-like
     * value is not enough to establish Saturn door state or passability. */

    if (engine->mechanics) {
        engine->mechanics->map_index = level_index;
    }
    return 0;
}

static int get_champion_defense(Nexus_V1_ChampionPool *pool) {
    /* Sum defense from all equipped armor on the party leader.
     * Defense comes from: head, torso, legs, feet, hands, shield, amulet.
     * Weapons contribute attack, not defense.
     * Source: DM1 CHAMPION.C combat defense calculation,
     * CHAMPION.C F0309 equipment slot layout (C05_SLOT_WEAPON..C13_SLOT_AMULET). */
    int total_def = 0;
    int leader_idx, leader_slot, item_id, i;
    Nexus_V1_Champion *leader;
    const Nexus_ItemDef *def;

    if (!pool || pool->party_count == 0) return 0;
    if (pool->leader_index < 0 || pool->leader_index >= pool->party_count) return 0;

    leader_idx = pool->party[pool->leader_index];
    if (leader_idx < 0 || leader_idx >= pool->champion_count) return 0;
    leader = &pool->champions[leader_idx];
    if (!leader->alive) return 0;

    /* Iterate all equipment slots (NEXUS_SLOT_HEAD..NEXUS_SLOT_AMULET).
     * The slot indices in the champion slots[] array match NEXUS_SLOT_* values.
     * Source: CHAMPION.C F0309 slot layout, nexus_v1_champions.h NEXUS_SLOT_COUNT.
     * Slot mapping: HEAD=1, TORSO=2, LEGS=3, FEET=4, HANDS=5,
     *                WEAPON=6, SHIELD=7, RING1=8, RING2=9, AMULET=10. */
    for (leader_slot = 1; leader_slot <= 10; leader_slot++) {
        if (leader_slot == 6 || leader_slot == 8 || leader_slot == 9) {
            /* WEAPON, RING1, RING2 — these contribute attack not defense.
             * Source: DM1 combat — defense only from armor slots. */
            continue;
        }
        item_id = leader->slots[leader_slot];
        if (item_id < 0) continue;
        def = nexus_itemdef_get(item_id);
        if (def && def->defense > 0) {
            total_def += def->defense;
        }
    }

    /* Ring slots can also contribute defense in some DM1 configurations.
     * Rings (RING1=8, RING2=9) sometimes give defense if equipped.
     * Source: DM1 ring slot defense. */
    for (i = 8; i <= 9; i++) {
        item_id = leader->slots[i];
        if (item_id < 0) continue;
        def = nexus_itemdef_get(item_id);
        if (def && def->defense > 0) {
            total_def += def->defense;
        }
    }

    /* Minimum defense of 1 so attacks always deal at least 1 damage.
     * Source: DM1 CREATURE.C minimum damage rule. */
    return total_def > 0 ? total_def : 1;
}

/* Return the champion pool index of the current party leader, or -1. */
static int mechanics_party_leader_index(const Nexus_V1_Engine *engine) {
    int idx;
    if (!engine || engine->champions.party_count <= 0) return -1;
    if (engine->champions.leader_index < 0 ||
        engine->champions.leader_index >= engine->champions.party_count) {
        return -1;
    }
    idx = engine->champions.party[engine->champions.leader_index];
    if (idx < 0 || idx >= engine->champions.champion_count) return -1;
    return idx;
}

/* Attack an adjacent creature from the party leader's facing/front square.
 * Implements DM1 melee attack resolution (weapon power + champion attack roll
 * vs creature defense).  On kill, award fighter XP and roll creature drops.
 * Returns 1 if a creature was attacked (hit or miss), 0 if no adjacent target.
 * Source: DM1 CREATURE.C / CHAMPION.C melee attack wiring,
 *         KILLMON.C drop roll, GOLDDROP.C gold generation. */
static int mechanics_attack_adjacent_creature(Nexus_V1_Engine *engine,
                                              Nexus_MechanicsState *st) {
    Nexus_V1_CreatureManager *mgr;
    Nexus_V1_Champion *leader;
    int leader_idx, target_idx = -1;
    int fx, fy, i;
    int weapon_power = 2; /* unarmed base */
    int weapon_item_id = -1;
    Nexus_CombatResult result;

    if (!engine || !st) return 0;
    /* ITEM.IBS declaration bytes do not prove the Saturn combat-action ABI.
     * In particular, the old unarmed power=2 path was inherited from DM1.
     * Keep live Nexus combat fail-closed until a Saturn attack dispatcher
     * capture/disassembly binds the player attack value and target routing. */
    if (!mechanics_action_owner_available(engine)) return 0;
    mgr = &engine->creatures;
    if (mgr->active_count <= 0) return 0;

    leader_idx = mechanics_party_leader_index(engine);
    if (leader_idx < 0 || leader_idx >= engine->champions.champion_count)
        return 0;
    leader = &engine->champions.champions[leader_idx];
    if (!leader->alive) return 0;

    /* Front square from current facing */
    nexus_dir_deltas(st->party_dir, &fx, &fy);
    fx += st->party_x;
    fy += st->party_y;

    /* Prefer a creature directly in front; fallback to any adjacent square.
     * Fail-closed: hidden actors (Structure1B invisible-by-default bit) and
     * type-unbound actors (no proven stats) cannot be targeted. */
    for (i = 0; i < mgr->active_count; i++) {
        Nexus_Creature *c = &mgr->active[i];
        if (!c->alive || c->level != st->map_index) continue;
        if (c->type_index < 0 || c->hidden) continue;
        if (c->x == fx && c->y == fy) {
            target_idx = i;
            break;
        }
    }
    if (target_idx < 0) {
        static const int dx[4] = {0, 1, 0, -1};
        static const int dy[4] = {-1, 0, 1, 0};
        for (i = 0; i < mgr->active_count && target_idx < 0; i++) {
            Nexus_Creature *c = &mgr->active[i];
            int d;
            if (!c->alive || c->level != st->map_index) continue;
            if (c->type_index < 0 || c->hidden) continue;
            for (d = 0; d < 4; d++) {
                if (c->x == st->party_x + dx[d] && c->y == st->party_y + dy[d]) {
                    target_idx = i;
                    break;
                }
            }
        }
    }
    if (target_idx < 0) return 0;

    /* Equipped weapon contributes its attack value. */
    weapon_item_id = leader->slots[NEXUS_SLOT_WEAPON];
    if (weapon_item_id >= 0) {
        const Nexus_ItemDef *wdef = nexus_itemdef_get(weapon_item_id);
        if (wdef && wdef->attack > 0) weapon_power = wdef->attack;
    }

    result = nexus_v1_attack(leader, weapon_power,
                             mgr->types[mgr->active[target_idx].type_index].defense);
    if (result.hit) {
        Nexus_Creature *c = &mgr->active[target_idx];
        c->health -= result.damage;
        nexus_sound_play(&engine->audio, NEXUS_SFX_ATTACK_HIT);
        if (c->health <= 0) {
            c->alive = 0;
            nexus_v1_gain_experience(leader, NEXUS_CLASS_FIGHTER,
                                     mgr->types[c->type_index].experience_value);
            nexus_sound_play(&engine->audio, NEXUS_SFX_CREATURE_DEATH);
            {
                int drop_ids[8], drop_qty[8];
                int ndrops = nexus_drops_roll(c->type_index, c->x, c->y,
                                              drop_ids, drop_qty, 8);
                int di;
                for (di = 0; di < ndrops; di++) {
                    if (drop_ids[di] == -1) {
                        nexus_gold_add(c->x, c->y, drop_qty[di]);
                    } else {
                        nexus_floor_drop(c->x, c->y,
                                         drop_ids[di], drop_qty[di]);
                    }
                }
            }
        }
    } else {
        nexus_sound_play(&engine->audio, NEXUS_SFX_ATTACK_MISS);
    }
    return 1;
}

int nexus_mechanics_tick(Nexus_MechanicsState *st, Nexus_V1_Engine *engine) {
    int needs_redraw = 0;
    int cmd = 0;
    int tx, ty, tl, td;
    int i;
    int saturn_actions;

    if (!st || !engine) return 0;
    saturn_actions = engine->source == NEXUS_SRC_NONE ||
                     nexus_v1_action_semantics_proven();

    /* Retail Ymir --debug captures bind D-pad up/down to stepping and
     * left/right to turning in the live dungeon.  Admit only those six
     * host movement commands against the authenticated DGN grid; all other
     * Saturn action consumers remain capture-gated below.  Do not infer
     * interaction, combat, item, spell, sensor, or transition behavior from
     * this movement receipt. */
    /* Advance door animation each tick, independent of input cooldown.
     * Source: DM1 viewport door open/close stepping (SDDRVS.TSK / renderer). */
    /* Door animation is still a DM1-shaped compatibility state machine.  A
     * retail DGN door record does not prove the Saturn SDDRVS transition or
     * VDP1 frame owner, so do not advance it in production retail state. */
    if ((engine->source == NEXUS_SRC_NONE ||
         nexus_v1_action_semantics_proven()) &&
        nexus_doors_tick_animation()) {
        needs_redraw = 1;
    }

    /* Process pending teleport before the movement cooldown gate.
     * Teleporter warps are immediate level/position transitions; they must
     * not be blocked by the normal step cooldown that was set when the
     * party walked onto the teleporter square.
     * Source: DM1 MOVESENS.C F0267/F0268 teleporter sensor (immediate). */
    if (st->pending_teleport && !saturn_actions) {
        /* Keep an unproven SDDRVS event pending for diagnostics; never turn
         * it into a retail pose or level write. */
        return 0;
    }
    if (st->pending_teleport) {
        st->party_x = st->teleport_target_x;
        st->party_y = st->teleport_target_y;
        if (st->teleport_target_level >= 0 &&
            st->teleport_target_level != st->map_index) {
            st->pending_level_change = st->teleport_target_level;
        }
        st->pending_teleport = 0;
        needs_redraw = 1;
        if (engine->audio_enabled)
            nexus_sound_play(&engine->audio, NEXUS_SFX_TELEPORT);
        if (st->move_cooldown_ticks > 0) {
            st->move_cooldown_ticks--;
            return needs_redraw;
        }
    }

    /* Retail movement has no meaningful consumer until a DGN level and a
     * placed party pose are both available. Preserve queued input and the
     * session tick while the title/startup route still owns the view. */
    if (engine->source != NEXUS_SRC_NONE &&
        (!engine->level_loaded || engine->current_level.width <= 0 ||
         engine->current_level.width > NEXUS_MAX_MAP_SIZE ||
         engine->current_level.height <= 0 ||
         engine->current_level.height > NEXUS_MAX_MAP_SIZE ||
         st->map_index < 0 || st->map_index >= NEXUS_MAX_LEVELS ||
         st->party_x < 0 || st->party_x >= engine->current_level.width ||
         st->party_y < 0 || st->party_y >= engine->current_level.height)) {
        return needs_redraw;
    }

    if (st->move_cooldown_ticks > 0) {
        st->move_cooldown_ticks--;
        return 0;
    }

    /* Dequeue command */
    if (!nexus_mechanics_pop_command(st, &cmd)) {
        cmd = 0;
    }

    if (!saturn_actions &&
        cmd != NEXUS_CMD_FORWARD && cmd != NEXUS_CMD_BACKWARD &&
        cmd != NEXUS_CMD_TURN_LEFT && cmd != NEXUS_CMD_TURN_RIGHT &&
        cmd != NEXUS_CMD_STRAFE_LEFT && cmd != NEXUS_CMD_STRAFE_RIGHT) {
        /* Consume unsupported queued actions without mutating retail state.
         * This also prevents an unsupported command from blocking a later
         * verified movement command in the queue. */
        cmd = NEXUS_CMD_NONE;
    }

    /* A continuous pose invalidated by a level or direction change cannot
     * fall back to the cardinal compatibility turn. Rendering and movement
     * both require a newly bound source pose in this state. */
    if (engine->source != NEXUS_SRC_NONE && engine->game.saturn_live_pose_required &&
        !engine->game.saturn_live_pose_bound &&
        (cmd == NEXUS_CMD_FORWARD || cmd == NEXUS_CMD_BACKWARD ||
         cmd == NEXUS_CMD_TURN_LEFT || cmd == NEXUS_CMD_TURN_RIGHT ||
         cmd == NEXUS_CMD_STRAFE_LEFT || cmd == NEXUS_CMD_STRAFE_RIGHT))
        cmd = NEXUS_CMD_NONE;

    /* A retail double-tap completes the quadrant even after key release.
     * Start only when the matching command reaches the input dispatcher. */
    if (engine->game.saturn_live_pose_bound && st->saturn_quarter_request == cmd && cmd) {
        Nexus_V1_SaturnTurnState turn;
        if (nexus_v1_saturn_quarter_turn(&turn, engine->game.saturn_live_heading,
                cmd == NEXUS_CMD_TURN_RIGHT, &st->saturn_quarter_rate)) {
            st->saturn_quarter_remaining = turn.remaining;
            st->saturn_quarter_active = 1;
        }
        st->saturn_quarter_request = 0;
    }
    if (st->saturn_quarter_active && engine->game.saturn_live_pose_bound) {
        Nexus_V1_SaturnTurnState turn = {
            engine->game.saturn_live_heading, st->saturn_quarter_remaining
        };
        Nexus_V1_GameState next = engine->game;
        int direction;
        if (!nexus_v1_saturn_turn_step(&turn, st->saturn_quarter_rate, 1)) return 0;
        direction = ((uint16_t)(0x8000U - turn.angle + 0x2000U)) >> 14;
        nexus_v1_game_sync_pose(&next, st->map_index, st->party_x, st->party_y, direction);
        if (!nexus_v1_game_bind_saturn_pose(&next, engine->game.saturn_live_placement,
                16, engine->game.saturn_live_height, turn.angle)) return 0;
        engine->game = next;
        st->party_dir = direction;
        st->saturn_quarter_remaining = turn.remaining;
        st->saturn_quarter_active = turn.remaining != 0;
        if (cmd == NEXUS_CMD_TURN_LEFT || cmd == NEXUS_CMD_TURN_RIGHT)
            cmd = NEXUS_CMD_NONE;
        needs_redraw = 1;
    }

    if (cmd != NEXUS_CMD_TURN_LEFT && cmd != NEXUS_CMD_TURN_RIGHT)
        st->saturn_turn_speed = 0x0a0000;

    if (!saturn_actions && cmd == NEXUS_CMD_NONE) return needs_redraw;
    st->total_ticks++;

    /* Dispatch command */
    if (cmd != 0) {
        if (cmd == NEXUS_CMD_TURN_LEFT || cmd == NEXUS_CMD_TURN_RIGHT) {
            int turn_right = (cmd == NEXUS_CMD_TURN_RIGHT) ? 1 : 0;
            if (engine->source != NEXUS_SRC_NONE && engine->game.saturn_live_pose_bound) {
                Nexus_V1_GameState next = engine->game;
                Nexus_V1_SaturnTurnMotion motion = {
                    {engine->game.saturn_live_heading, 0}, st->saturn_turn_speed
                };
                int direction;
                if (!motion.speed_accumulator) motion.speed_accumulator = 0x0a0000;
                if (nexus_v1_saturn_turn_input(&motion, turn_right, 0x3000, 1, 1) != 1)
                    return needs_redraw;
                direction = ((uint16_t)(0x8000U - motion.turn.angle + 0x2000U)) >> 14;
                nexus_v1_game_sync_pose(&next, st->map_index, st->party_x, st->party_y, direction);
                if (nexus_v1_game_bind_saturn_pose(&next, engine->game.saturn_live_placement,
                        16, engine->game.saturn_live_height, motion.turn.angle)) {
                    engine->game = next;
                    st->party_dir = direction;
                    st->saturn_turn_speed = motion.speed_accumulator;
                    needs_redraw = 1;
                }
            } else {
                nexus_turn(&st->party_dir, turn_right);
                needs_redraw = 1;
            }
        } else if (cmd == NEXUS_CMD_USE_ITEM) {
            /* Use the selected inventory item on the party leader.
             * Source: DM1 COMMAND.C item-use dispatch; CLIKMENU.C action menu. */
            int leader_idx = -1;
            if (engine->champions.party_count > 0 &&
                engine->champions.leader_index >= 0 &&
                engine->champions.leader_index < engine->champions.party_count) {
                leader_idx = engine->champions.party[engine->champions.leader_index];
            }
            if (leader_idx >= 0 && leader_idx < engine->champions.champion_count &&
                st->use_item_slot >= 0 && st->use_item_slot < 30) {
                Nexus_V1_Champion *leader = &engine->champions.champions[leader_idx];
                int item_id = leader->inventory[st->use_item_slot];
                if (item_id != 0 && item_id != 0xFF) {
                    const Nexus_ItemDef *def = nexus_itemdef_get(item_id);
                    if (def) {
                        if (engine->source == NEXUS_SRC_NONE &&
                            (def->flags & NEXUS_ITEMF_CONSUMABLE) &&
                            def->category == NEXUS_ITEM_POTION) {
                            /* Explicit source-less fixture lane.  Retail
                             * Nexus never reaches this branch until its
                             * Saturn action owner is admitted. */
                            int amount = def->attribute > 0 ? def->attribute : 0;
                            if (amount > 0 && leader->health < leader->max_health) {
                                leader->health += amount;
                                if (leader->health > leader->max_health)
                                    leader->health = leader->max_health;
                            }
                            leader->inventory[st->use_item_slot] = 0xFF;
                            needs_redraw = 1;
                        } else if (nexus_v1_item_can_use(def)) {
                            nexus_v1_item_use(leader, NULL, def);
                            leader->inventory[st->use_item_slot] = 0xFF;
                            needs_redraw = 1;
                        } else if (def->flags & NEXUS_ITEMF_EQUIPPABLE) {
                            int target_slot = -1;
                            if (def->carry_locations & (1 << (NEXUS_SLOT_WEAPON - 1)))
                                target_slot = NEXUS_SLOT_WEAPON - 1;
                            else if (def->carry_locations & (1 << (NEXUS_SLOT_HEAD - 1)))
                                target_slot = NEXUS_SLOT_HEAD - 1;
                            else if (def->carry_locations & (1 << (NEXUS_SLOT_TORSO - 1)))
                                target_slot = NEXUS_SLOT_TORSO - 1;
                            else if (def->carry_locations & (1 << (NEXUS_SLOT_LEGS - 1)))
                                target_slot = NEXUS_SLOT_LEGS - 1;
                            else if (def->carry_locations & (1 << (NEXUS_SLOT_FEET - 1)))
                                target_slot = NEXUS_SLOT_FEET - 1;
                            if (target_slot >= 0) {
                                uint8_t old = leader->slots[target_slot];
                                leader->slots[target_slot] = (uint8_t)item_id;
                                leader->inventory[st->use_item_slot] = old;
                                needs_redraw = 1;
                            }
                        }
                    }
                }
            }
        } else if (cmd == NEXUS_CMD_INTERACT) {
            /* Click-route interaction: pick up a floor item at the party's
             * current square.  If there is no floor item, attack an adjacent
             * creature (melee combat).
             * Source: DM1 COMMAND.C object/floor-item click dispatch,
             *         CREATURE.C / CHAMPION.C melee attack wiring. */
            int leader_idx = -1;
            int attacked = 0;
            if (engine->champions.party_count > 0 &&
                engine->champions.leader_index >= 0 &&
                engine->champions.leader_index < engine->champions.party_count) {
                leader_idx = engine->champions.party[engine->champions.leader_index];
            }
            if (leader_idx >= 0 && leader_idx < engine->champions.champion_count) {
                Nexus_V1_Champion *leader = &engine->champions.champions[leader_idx];
                int item_id = -1, qty = 0;
                int idx = nexus_floor_get_at(st->party_x, st->party_y, 0,
                                              &item_id, &qty);
                int fnt_idx = nexus_v1_fountain_find_at(&engine->fountains,
                                                        st->party_x, st->party_y);
                int altar_state = nexus_altar_at(st->party_x, st->party_y);
                int sw_idx = nexus_v1_switch_find_at(&engine->switches,
                                                     st->party_x, st->party_y);
                int ct_idx = nexus_v1_container_find_at(&engine->containers,
                                                        st->party_x, st->party_y);
                if (sw_idx >= 0 && nexus_v1_action_semantics_proven()) {
                    Nexus_SwitchResult sr = nexus_v1_switch_activate(
                        &engine->switches, sw_idx);
                    if (sr.activated && sr.target_type == NEXUS_SWITCH_TARGET_DOOR)
                    {
                        int door_is_open;
                        nexus_v1_door_toggle(&engine->doors, sr.target_id);
                        door_is_open = nexus_v1_door_is_passable(&engine->doors, sr.target_id);
                        nexus_script_on_door_change(&engine->script_vm,
                            st->party_x, st->party_y, door_is_open);
                    }
                    needs_redraw = 1;
                } else if (ct_idx >= 0 && nexus_v1_action_semantics_proven()) {
                    nexus_v1_container_open(&engine->containers, ct_idx, -1);
                    needs_redraw = 1;
                } else if (fnt_idx >= 0 && nexus_v1_action_semantics_proven()) {
                    nexus_v1_fountain_drink(&engine->fountains, fnt_idx, leader);
                    /* Nexus HUD text ownership is not established by the
                     * retail fountain record. Do not substitute the DM1
                     * English action label in the production HUD. */
                    needs_redraw = 1;
                } else if (altar_state != 0 && nexus_v1_action_semantics_proven()) {
                    /* Altar square: attempt ritual.  Real effect is blocked
                     * until COMMAND.C altar semantics are source-locked.
                     * Source: DM1 COMMAND.C altar use dispatch. */
                    nexus_altar_perform_ritual(st->party_x, st->party_y, leader);
                    needs_redraw = 1;
                } else if (idx >= 0 && item_id >= 0 && saturn_actions) {
                    int slot;
                    /* Find first empty slot in the flat uint8_t inventory. */
                    for (slot = 0; slot < NEXUS_INVENTORY_SLOTS; slot++) {
                        if (leader->inventory[slot] == 0xFFU) {
                            leader->inventory[slot] = (uint8_t)item_id;
                            nexus_floor_pickup(idx, &item_id, &qty);
                            nexus_champion_recalc_load(leader);
                            nexus_sound_play(&engine->audio, NEXUS_SFX_PICKUP_ITEM);
                            needs_redraw = 1;
                            break;
                        }
                    }
                } else if (idx >= 0 && item_id >= 0) {
                    /* ITEM.IBS and a DGN floor record identify a candidate
                     * object, but do not prove Saturn pickup/slot mutation. */
                } else {
                    attacked = mechanics_attack_adjacent_creature(engine, st);
                    if (attacked) needs_redraw = 1;
                }
            }
        } else if (cmd == NEXUS_CMD_CAST_SPELL) {
            /* Cast a spell using the buffered rune selection.
             * Resolves rune combination, deducts mana, and dispatches
             * by spell category: party buffs heal/shield the caster,
             * attack spells damage adjacent creatures.
             * Source: DM1 COMMAND.C F0412 spell cast dispatch;
             *         DM.BIN 0x0383AC spell handler vtable. */
            int leader_idx = mechanics_party_leader_index(engine);
            if (mechanics_action_owner_available(engine) &&
                leader_idx >= 0 && st->spell_power >= 0 && st->spell_element >= 0 &&
                st->spell_form >= 0) {
                Nexus_V1_Champion *leader = &engine->champions.champions[leader_idx];
                Nexus_SpellClass cls = (leader->wizard_level >= leader->priest_level)
                    ? NEXUS_SPELL_CLASS_WIZARD : NEXUS_SPELL_CLASS_PRIEST;
                Nexus_SpellLookup sp = nexus_v1_spell_lookup(st->spell_power,
                    st->spell_element, st->spell_form, cls);
                if (!sp.valid) {
                    cls = (cls == NEXUS_SPELL_CLASS_PRIEST)
                        ? NEXUS_SPELL_CLASS_WIZARD : NEXUS_SPELL_CLASS_PRIEST;
                    sp = nexus_v1_spell_lookup(st->spell_power,
                        st->spell_element, st->spell_form, cls);
                }
                if (sp.valid) {
                    int effect = nexus_v1_cast_spell(leader, st->spell_power,
                                                     st->spell_element, st->spell_form,
                                                     st->spell_align);
                    if (effect > 0) {
                        Nexus_SpellCategory cat = nexus_v1_spell_category(sp.spell_type);
                        if (cat == NEXUS_SPELL_CAT_PARTY) {
                            if (sp.spell_type == NEXUS_SPELL_EFFECT_HEAL) {
                                leader->health += effect;
                                if (leader->health > leader->max_health)
                                    leader->health = leader->max_health;
                            }
                        } else {
                            enum Nexus_ProjectileType pt = NEXUS_PROJ_FIREBALL;
                            if (sp.spell_type == NEXUS_SPELL_EFFECT_LIGHTNING)
                                pt = NEXUS_PROJ_LIGHTNING;
                            else if (sp.spell_type == NEXUS_SPELL_EFFECT_POISON)
                                pt = NEXUS_PROJ_POISON_CLOUD;
                            nexus_v1_projectile_spawn(&engine->projectiles, pt,
                                st->party_x, st->party_y, st->party_dir,
                                effect, 2, leader_idx);
                        }
                        nexus_sound_play(&engine->audio, NEXUS_SFX_SPELL_CAST);
                        nexus_v1_experience_award_spell(&engine->experience,
                                                        leader, leader_idx,
                                                        st->spell_power);
                        needs_redraw = 1;
                    }
                }
                nexus_mechanics_clear_spell(st);
            }
        } else if (cmd == NEXUS_CMD_REST) {
            /* Rest input and its regeneration are still DM1-shaped.  A
             * retail Saturn source may not mutate champion state until the
             * original action dispatcher/consumer is captured. */
            if (nexus_v1_action_semantics_proven()) {
                if (nexus_v1_rest_is_resting(&engine->rest))
                    nexus_v1_rest_stop(&engine->rest);
                else
                    nexus_v1_rest_start(&engine->rest);
            }
        } else if (cmd == NEXUS_CMD_SET_LEADER) {
            int slot = st->set_leader_slot;
            if (slot >= 0 && slot < engine->champions.party_count) {
                int idx = engine->champions.party[slot];
                if (idx >= 0 && idx < engine->champions.champion_count &&
                    engine->champions.champions[idx].alive) {
                    engine->champions.leader_index = slot;
                    needs_redraw = 1;
                }
            }
        } else if (cmd == NEXUS_CMD_DROP_ITEM) {
            int li4 = mechanics_party_leader_index(engine);
            if (mechanics_action_owner_available(engine) && li4 >= 0 &&
                st->drop_slot >= 0 && st->drop_slot < NEXUS_INVENTORY_SLOTS) {
                Nexus_V1_Champion *ldr = &engine->champions.champions[li4];
                uint8_t item_id = ldr->inventory[st->drop_slot];
                if (item_id != 0xFFU) {
                    ldr->inventory[st->drop_slot] = 0xFFU;
                    nexus_floor_drop(st->party_x, st->party_y, item_id, 1);
                    nexus_champion_recalc_load(ldr);
                    needs_redraw = 1;
                }
            }
        } else if (cmd == NEXUS_CMD_THROW) {
            int li3 = mechanics_party_leader_index(engine);
            if (mechanics_action_owner_available(engine) && li3 >= 0) {
                Nexus_V1_Champion *ldr = &engine->champions.champions[li3];
                nexus_v1_throw_item(&engine->thrown, &engine->projectiles,
                                    ldr, li3, st->throw_slot,
                                    NULL, st->party_x, st->party_y, st->party_dir);
                needs_redraw = 1;
            }
        } else if (engine->source != NEXUS_SRC_NONE && engine->game.saturn_live_pose_required &&
                   (cmd == NEXUS_CMD_FORWARD || cmd == NEXUS_CMD_BACKWARD ||
                    cmd == NEXUS_CMD_STRAFE_LEFT || cmd == NEXUS_CMD_STRAFE_RIGHT)) {
            needs_redraw |= mechanics_saturn_travel(st, engine, cmd);
        } else if (cmd == NEXUS_CMD_FORWARD || cmd == NEXUS_CMD_BACKWARD ||
                   cmd == NEXUS_CMD_STRAFE_LEFT || cmd == NEXUS_CMD_STRAFE_RIGHT) {
            /* Step movement */
            int forward = (cmd == NEXUS_CMD_FORWARD) ? 1 : 0;
            int strafe = (cmd == NEXUS_CMD_STRAFE_LEFT || cmd == NEXUS_CMD_STRAFE_RIGHT) ? 1 : 0;
            int strafe_left = (cmd == NEXUS_CMD_STRAFE_LEFT) ? 1 : 0;
            int t_x, t_y;

            /* BACKWARD: pass forward=0 so target_square moves in opposite dir.
             * Source: nexus_v1_movement.c nexus_target_square(), CLIKMENU.C:224. */
            if (cmd == NEXUS_CMD_BACKWARD) forward = 0;

            nexus_target_square(st->party_x, st->party_y, st->party_dir,
                                 forward, strafe, strafe_left,
                                 &t_x, &t_y);

            int sq = nexus_v1_level_get_square(&engine->current_level, t_x, t_y);

            /* Door blocking: check if door is passable (open or animating
             * past the threshold).  Locked doors require a key; the first
             * successful key check starts an opening animation.
             * Source: DM1 door processing — locked doors block without key;
             *         viewport door animation steps open/closed. */
            if (sq == NEXUS_SQUARE_DOOR && !nexus_doors_is_passable(t_x, t_y)) {
                /* A registered local door is not enough to authorize the
                 * Saturn action transition.  Keep retail movement closed
                 * until SDDRVS/VDP1 state is captured. */
                if (engine->source != NEXUS_SRC_NONE &&
                    !mechanics_action_owner_available(engine)) {
                    sq = 0;
                }
            }
            if (sq == NEXUS_SQUARE_DOOR && !nexus_doors_is_passable(t_x, t_y)) {
                uint8_t leader_inv[30] = {[0 ... 29] = (uint8_t)-1};
                int leader_idx = mechanics_party_leader_index(engine);
                if (leader_idx >= 0) {
                    memcpy(leader_inv, engine->champions.champions[leader_idx].inventory, 30);
                }
                if (!nexus_doors_can_open(t_x, t_y, leader_inv)) {
                    /* Locked and no key — blocked */
                    sq = 0; /* treat as wall */
                } else {
                    nexus_doors_open(t_x, t_y);
                    nexus_sound_play(&engine->audio, NEXUS_SFX_DOOR_OPEN);
                    needs_redraw = 1;
                }
            }

            /* Water/fire square traversal — DM.BIN disassembly evidence:
             *
             * Water (type 21): no crossing gate found in movement path.
             * All four CMP/EQ #21,R0 sites (0x01CE40, 0x020E3A, 0x02CBAA,
             * 0x02CD52) are rendering/dispatch, not passability checks.
             * Water squares are always passable; damage is applied on entry.
             *
             * Fire (type 22): DM.BIN 0x0603C386 gates on bit 0 of a 16-bit
             * attribute word at offset 310 from state pointer. If fire
             * protection is active (fire_shield_ticks > 0), the party can
             * cross. Otherwise, the square blocks movement. */
            if (sq == NEXUS_SQUARE_FIRE && st->fire_shield_ticks <= 0) {
                sq = 0; /* block: no fire protection */
            }

            /* A teleporter without a decoded source link is not an ordinary
             * floor square. Reject it before mutating party position; the
             * square-event dispatcher may consume only registered links. */
            if ((sq == NEXUS_SQUARE_TELEPORT ||
                 sq == NEXUS_SQUARE_TELEPORT2 ||
                 sq == NEXUS_SQUARE_TELEPORT3) &&
                nexus_teleporters_resolve(t_x, t_y, NULL, NULL, NULL) != 0) {
                sq = 0;
            }

            /* Unregistered stairs use sentinel fallback (-2/-3) in the
             * square event handler; do not block movement onto them. */

            if (sq != 0 && nexus_v1_level_move_allowed(&engine->current_level,
                                                       st->party_x, st->party_y,
                                                       t_x, t_y)) {
                st->party_x = t_x;
                st->party_y = t_y;
                {
                    int li2 = mechanics_party_leader_index(engine);
                    if (li2 >= 0) {
                        Nexus_V1_Champion *ldr = &engine->champions.champions[li2];
                        st->move_cooldown_ticks = nexus_v1_encumbrance_move_ticks(ldr);
                        /* Encumbrance/stamina cost is a DM1-derived state
                         * write; the Saturn movement consumer is not yet
                         * captured.  Keep it fixture-only. */
                        if (engine->source == NEXUS_SRC_NONE ||
                            nexus_v1_action_semantics_proven()) {
                            int stam_cost = nexus_v1_encumbrance_stamina_cost(ldr);
                            if (ldr->stamina > stam_cost)
                                ldr->stamina -= stam_cost;
                            else
                                ldr->stamina = 0;
                        }
                    } else {
                        st->move_cooldown_ticks = 8;
                    }
                }
                needs_redraw = 1;

                /* Check traps at new position */
                {
                    int li = mechanics_party_leader_index(engine);
                    if (li >= 0) {
                        if (engine->source == NEXUS_SRC_NONE ||
                            nexus_v1_action_semantics_proven()) {
                            Nexus_V1_TrapResult tr = nexus_v1_trap_trigger(
                                &engine->traps,
                                &engine->champions.champions[li],
                                st->map_index, t_x, t_y);
                            if (tr.triggered && tr.damage_dealt > 0) {
                                nexus_v1_damage_display_add(&engine->damage_display,
                                    li, tr.damage_dealt, NEXUS_DMG_TAKEN);
                            }
                        }
                    }
                }

                /* Check transition table for level changes.  The table is
                 * still a compatibility owner until the Saturn event
                 * dispatcher is captured. */
                if (saturn_actions) {
                    const Nexus_V1_Transition *trans =
                        nexus_v1_transition_find(&engine->transitions,
                                                  st->map_index, t_x, t_y);
                    if (trans) {
                        int dl, dx, dy, dd;
                        if (nexus_v1_transition_apply(trans, &dl, &dx, &dy, &dd)) {
                            st->pending_level_change = dl;
                            st->party_x = dx;
                            st->party_y = dy;
                            if (dd >= 0) st->party_dir = dd;
                        }
                    }
                }

                /* Process square event */
                Nexus_SquareEvent sq_event = nexus_process_square_event(sq, t_x, t_y, &tx, &ty, &tl, &td);
                switch (sq_event) {
                case NEXUS_EVENT_STAIRS_DOWN:
                case NEXUS_EVENT_STAIRS_UP:
                    if (saturn_actions) {
                        if (tl == -2) tl = st->map_index + 1;
                        else if (tl == -3) tl = st->map_index - 1;
                        if (tl < 0) tl = 0;
                        st->pending_level_change = tl;
                        st->party_x = tx;
                        st->party_y = ty;
                        if (td >= 0) st->party_dir = td;
                    }
                    if (saturn_actions)
                        nexus_sound_play(&engine->audio, NEXUS_SFX_STAIRS);
                    break;
                case NEXUS_EVENT_TELEPORT:
                    if (saturn_actions)
                        nexus_mechanics_teleport(st, tx, ty, tl);
                    break;
                case NEXUS_EVENT_PIT_FALL:
                case NEXUS_EVENT_CHUTE_FALL:
                    if (!saturn_actions) break;
                    if (tl == -2) tl = st->map_index + 1;
                    if (tl < 0) break;
                    st->pending_level_change = tl;
                    if (st->pending_level_change > NEXUS_MAX_LEVEL)
                        st->pending_level_change = NEXUS_MAX_LEVEL;
                    st->party_x = tx;
                    st->party_y = ty;
                    if (saturn_actions)
                        nexus_sound_play(&engine->audio, NEXUS_SFX_PIT_FALL);
                    break;
                case NEXUS_EVENT_ALARM_TRIGGER:
                    /* Alarm: alert all creatures on the current level and start
                     * a bounded alarm timer that keeps them chasing.
                     * Source: DM1 MOVESENS.C F0277 — ALARM sets creature alert=255. */
                    if (saturn_actions) {
                        nexus_v1_creatures_alert_all(&engine->creatures,
                                                    st->map_index);
                        nexus_sound_play(&engine->audio, NEXUS_SFX_ALARM);
                    }
                    break;
                case NEXUS_EVENT_DOOR_OPEN:
                    if (saturn_actions)
                        nexus_sound_play(&engine->audio, NEXUS_SFX_DOOR_OPEN);
                    break;
                case NEXUS_EVENT_EXIT_REACHED:
                    /* Exit: only the final level exit completes the game.
                     * Earlier exits are treated as ordinary floor squares;
                     * the original may use them as decorative markers or
                     * return-to-previous-level portals, but that behavior is
                     * not source-locked here.
                     * Source: DM1 MOVESENS.C exit square sensor. */
                    if (saturn_actions && st->map_index >= NEXUS_MAX_LEVEL) {
                        st->game_over = 1;
                        st->game_over_reason = 1;
                        nexus_sound_play(&engine->audio, NEXUS_SFX_EXIT_REACHED);
                    }
                    break;
                case NEXUS_EVENT_CROSS_WATER:
                    /* Water crossed with rope. No additional effect in V1.
                     * Source: DM1 MOVESENS.C water square sensor. */
                    break;
                case NEXUS_EVENT_CROSS_FIRE:
                    /* Fire crossed with fire-rune protection. No additional
                     * effect in V1.
                     * Source: DM1 MOVESENS.C fire square sensor. */
                    break;
                default:
                    break;
                }
            }
        }
    }

    /* The host automap storage is retained for isolated state tests, but the
     * retail Saturn explored-state write path is not yet authenticated. Do
     * not turn a host radius reveal into a claimed Nexus HUD behavior. */
    if (engine->smap_runtime_receipt.explored_state_write_proven) {
        nexus_v1_automap_reveal_radius(&engine->automap, st->map_index,
                                        st->party_x, st->party_y, 1);
        nexus_v1_automap_set_level(&engine->automap, st->map_index);
    }

    /* Creature AI is not a format fact.  Retail CRET bytes provide bounded
     * fields, but the Saturn SLEV/DM.BIN dispatcher and actor-state writes are
     * still uncaptured.  Keep direct AI helpers available to diagnostics while
     * refusing to mutate production actors from the host model. */
    if (mechanics_action_owner_available(engine) &&
        engine->creatures.type_count > 0 && engine->level_loaded) {
        nexus_v1_creatures_tick(&engine->creatures,
                                 st->party_x, st->party_y,
                                 engine->current_level.squares,
                                 st->map_index);

        /* Creature attack against adjacent party.
         * Source: DM1 CREATURE.C F0209 creature attack vs champion;
         *         CHAMPION.C F0309 defense/absorb wiring.
         * Damage is applied to the party leader when possible; if the leader
         * is dead, the first living party member absorbs the blow. */
        for (i = 0; i < engine->creatures.active_count; i++) {
            Nexus_Creature *c = &engine->creatures.active[i];
            if (!c->alive) continue;
            /* Only creatures on the current level can attack the party. */
            if (c->level != st->map_index) continue;
            if (c->state == 3) { /* attack range */
                int champ_def = get_champion_defense(&engine->champions);
                int dmg = 0;
                if (mechanics_action_owner_available(engine) &&
                    nexus_v1_creature_attack(&engine->creatures, i, champ_def, &dmg)) {
                    if (dmg > 0) {
                        int target_idx = -1;
                        int pi;
                        /* Prefer party leader. */
                        if (engine->champions.leader_index >= 0 &&
                            engine->champions.leader_index < engine->champions.party_count) {
                            int li = engine->champions.party[engine->champions.leader_index];
                            if (li >= 0 && li < engine->champions.champion_count &&
                                engine->champions.champions[li].alive) {
                                target_idx = li;
                            }
                        }
                        /* Fallback to first living party member. */
                        for (pi = 0; target_idx < 0 && pi < engine->champions.party_count; pi++) {
                            int ci = engine->champions.party[pi];
                            if (ci >= 0 && ci < engine->champions.champion_count &&
                                engine->champions.champions[ci].alive) {
                                target_idx = ci;
                            }
                        }
                        if (target_idx >= 0) {
                            int was_alive = engine->champions.champions[target_idx].alive;
                            int died = nexus_v1_take_damage(&engine->champions.champions[target_idx], dmg);
                            if (died && was_alive) {
                                nexus_v1_champion_on_death_update_leader(
                                    &engine->champions, target_idx);
                            }
                            nexus_sound_play(&engine->audio, NEXUS_SFX_CHAMPION_HURT);
                            nexus_v1_rest_interrupt(&engine->rest);
                            {
                                int psn = engine->creatures.types[c->type_index].poison;
                                if (psn > 0) {
                                    int pi;
                                    for (pi = 0; pi < engine->champions.party_count && pi < 4; pi++) {
                                        if (engine->champions.party[pi] == target_idx) {
                                            nexus_v1_status_apply(&engine->champion_status[pi],
                                                NEXUS_STATUS_POISON, psn * 10, psn);
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                        nexus_sound_play(&engine->audio, NEXUS_SFX_CREATURE_ATTACK);
                    }
                }
            }
        }

        /* Creature ranged attacks — creatures with ranged_type != 0 fire
         * projectiles when chasing (state==2) and within detection range.
         * CRET byte 4 ranged_type: 4=fireball, 6=poison, 10=lightning.
         * Source: DM1 CREATURE.C ranged creature attacks; CRET stat table. */
        for (i = 0; i < engine->creatures.active_count; i++) {
            Nexus_Creature *c = &engine->creatures.active[i];
            int rtype, dir_to_party;
            enum Nexus_ProjectileType pt;
            if (!c->alive || c->level != st->map_index) continue;
            if (c->type_index < 0 || c->hidden) continue;
            rtype = engine->creatures.types[c->type_index].ranged_type;
            if (rtype == 0 || !mechanics_action_owner_available(engine)) continue;
            if (c->state != 2) continue;
            {
                int dist = nexus_v1_creature_distance(c->x, c->y,
                    st->party_x, st->party_y);
                if (dist <= 1 || dist > 6) continue;
            }
            if (c->ai_timer % 8 != 0) continue;
            if (abs(st->party_x - c->x) > abs(st->party_y - c->y))
                dir_to_party = (st->party_x > c->x) ? 1 : 3;
            else
                dir_to_party = (st->party_y > c->y) ? 2 : 0;
            switch (rtype) {
                case 6:  pt = NEXUS_PROJ_POISON; break;
                case 10: pt = NEXUS_PROJ_LIGHTNING; break;
                default: pt = NEXUS_PROJ_FIREBALL; break;
            }
            nexus_v1_projectile_spawn(&engine->projectiles, pt,
                c->x, c->y, dir_to_party,
                engine->creatures.types[c->type_index].attack / 2,
                2, -1);
            nexus_sound_play(&engine->audio, NEXUS_SFX_CREATURE_ATTACK);
        }

        /* Projectile tick — move active projectiles and apply damage.
         * Source: DM1 OBJECTMAN.C F0258 projectile movement,
         *         PROJECTIL.C F0218 collision resolution. */
        if (nexus_v1_action_semantics_proven()) {
            Nexus_ProjectileHit proj_hits[NEXUS_MAX_PROJECTILES];
            int n_hits = nexus_v1_projectiles_tick(&engine->projectiles,
                engine->current_level.squares, proj_hits, NEXUS_MAX_PROJECTILES);
            for (i = 0; i < n_hits; i++) {
                if (!mechanics_action_owner_available(engine)) continue;
                if (proj_hits[i].hit_wall) continue;
                if (proj_hits[i].source_champion >= 0) {
                    int killed = nexus_v1_creature_manager_damage_at(
                        &engine->creatures,
                        proj_hits[i].hit_x, proj_hits[i].hit_y,
                        proj_hits[i].damage);
                    if (killed > 0) {
                        needs_redraw = 1;
                        if (proj_hits[i].source_champion >= 0 &&
                            proj_hits[i].source_champion < 4) {
                            nexus_v1_xp_add(
                                &engine->champion_xp[proj_hits[i].source_champion],
                                NEXUS_XP_CLASS_WIZARD, killed * 50);
                            nexus_v1_xp_check_levelup(
                                &engine->champion_xp[proj_hits[i].source_champion],
                                NEXUS_XP_CLASS_WIZARD);
                        }
                    }
                } else if (proj_hits[i].hit_x == st->party_x &&
                           proj_hits[i].hit_y == st->party_y) {
                    int target_idx = -1, pi;
                    if (engine->champions.leader_index >= 0 &&
                        engine->champions.leader_index < engine->champions.party_count) {
                        int li = engine->champions.party[engine->champions.leader_index];
                        if (li >= 0 && li < engine->champions.champion_count &&
                            engine->champions.champions[li].alive)
                            target_idx = li;
                    }
                    for (pi = 0; target_idx < 0 && pi < engine->champions.party_count; pi++) {
                        int ci = engine->champions.party[pi];
                        if (ci >= 0 && ci < engine->champions.champion_count &&
                            engine->champions.champions[ci].alive)
                            target_idx = ci;
                    }
                    if (target_idx >= 0) {
                        int was_alive = engine->champions.champions[target_idx].alive;
                        int died = nexus_v1_take_damage(
                            &engine->champions.champions[target_idx],
                            proj_hits[i].damage);
                        if (died && was_alive)
                            nexus_v1_champion_on_death_update_leader(
                                &engine->champions, target_idx);
                        nexus_sound_play(&engine->audio, NEXUS_SFX_CHAMPION_HURT);
                    }
                }
            }
        }

        /* Check for total party death.
         * Source: DM1 CLIKMENU.C F0366 — game ends when all champions die. */
        if (saturn_actions && !nexus_mechanics_party_alive(st, engine)) {
            st->game_over = 1;
            st->game_over_reason = 2; /* all_dead */
        }
    }

    if (engine->source == NEXUS_SRC_NONE ||
        nexus_v1_action_semantics_proven()) {
        /* Light tick — decay ambient light, burn torches/FUL spells */
        nexus_v1_light_tick(&engine->light);

        /* Status effect tick — poison damage, buff expiry */
        for (i = 0; i < engine->champions.party_count && i < 4; i++) {
            int ci = engine->champions.party[i];
            if (ci < 0 || ci >= engine->champions.champion_count) continue;
            if (!engine->champions.champions[ci].alive) continue;
            nexus_v1_status_tick(&engine->champion_status[i]);
            {
                int pdmg = nexus_v1_status_poison_damage(&engine->champion_status[i]);
                if (pdmg > 0) {
                    int was_alive = engine->champions.champions[ci].alive;
                    int died = nexus_v1_take_damage(&engine->champions.champions[ci], pdmg);
                    if (died && was_alive)
                        nexus_v1_champion_on_death_update_leader(&engine->champions, ci);
                }
            }
        }

        /* Rest tick — regenerate stamina/mana/health while resting */
        nexus_v1_rest_tick(&engine->rest, &engine->champions);
    }

    /* Resource drain is a DM1-derived compatibility path, not a Nexus data
     * fact. PLRD has no provision fields, and the Saturn start/save and
     * hunger consumer is still uncaptured. Keep diagnostic fixture behavior
     * for NEXUS_SRC_NONE, but never manufacture stamina damage in a real
     * ISO/extracted engine with unbound food/water. */
    if (engine->source == NEXUS_SRC_NONE ||
        nexus_v1_action_semantics_proven()) {
        if (st->food_drain_timer > 0) st->food_drain_timer--;
        if (st->water_drain_timer > 0) st->water_drain_timer--;
        if (st->fire_shield_ticks > 0) st->fire_shield_ticks--;
        if (st->food_drain_timer <= 0) {
            st->food_drain_timer = FOOD_DRAIN_TICKS;
            for (i = 0; i < engine->champions.party_count; i++) {
                int ci = engine->champions.party[i];
                if (ci < 0 || ci >= engine->champions.champion_count) continue;
                Nexus_V1_Champion *c = &engine->champions.champions[ci];
                if (!c->alive) continue;
                if (c->food > 0) c->food--;
                if (c->food == 0) {
                    c->stamina = (c->stamina > 2) ? c->stamina - 2 : 0;
                }
            }
        }
        if (st->water_drain_timer <= 0) {
            st->water_drain_timer = WATER_DRAIN_TICKS;
            for (i = 0; i < engine->champions.party_count; i++) {
                int ci = engine->champions.party[i];
                if (ci < 0 || ci >= engine->champions.champion_count) continue;
                Nexus_V1_Champion *c = &engine->champions.champions[ci];
                if (!c->alive) continue;
                if (c->water > 0) c->water--;
                if (c->water == 0) {
                    c->stamina = (c->stamina > 2) ? c->stamina - 2 : 0;
                }
            }
        }
    }

    /* Stamina cost per step — party leader spends 3 stamina per step.
     * Source: DM1 CLIKMENU.C:237-255 (living champion stamina decrement),
     * CHAMPION.C F0325_DECREMENTSTAMINA lines 2025-2048. */
    if ((engine->source == NEXUS_SRC_NONE ||
         nexus_v1_action_semantics_proven()) &&
        needs_redraw && cmd != NEXUS_CMD_TURN_LEFT && cmd != NEXUS_CMD_TURN_RIGHT) {
        int leader_idx;
        if (engine->champions.party_count > 0 &&
            engine->champions.leader_index >= 0 &&
            engine->champions.leader_index < engine->champions.party_count) {
            leader_idx = engine->champions.party[engine->champions.leader_index];
            if (leader_idx >= 0 && leader_idx < engine->champions.champion_count) {
                int was_alive = engine->champions.champions[leader_idx].alive;
                nexus_champion_decrement_stamina(
                    &engine->champions.champions[leader_idx], 3);
                if (was_alive && !engine->champions.champions[leader_idx].alive) {
                    nexus_v1_champion_on_death_update_leader(
                        &engine->champions, leader_idx);
                }
            }
        }
    }

    /* Script VM: party move event.
     * Fires ON_XY rules when party steps on a scripted square.
     * Source: nexus_v1_script_vm.c nexus_script_on_party_move(). */
    if (needs_redraw && saturn_actions) {
        nexus_script_on_party_move(&engine->script_vm,
                                   st->party_x,
                                   st->party_y,
                                   st->map_index);
    }

    /* Gold pickup — only if party is alive.
     * Source: DM1 GOLDDROP.C gold pile pickup on move result. */
    if (mechanics_action_owner_available(engine) &&
        engine->champions.party_count > 0) {
        int gold = nexus_gold_at(st->party_x, st->party_y);
        if (gold > 0) {
            st->gold_pieces += gold;
            nexus_gold_remove(st->party_x, st->party_y);
            nexus_sound_play(&engine->audio, NEXUS_SFX_GOLD_PICKUP);
        }
    }

    return needs_redraw || (saturn_actions && st->pending_level_change >= 0);
}

int nexus_mechanics_dispatch_event(Nexus_MechanicsState *st,
                                   Nexus_V1_Engine *engine,
                                   int event_type, int param)
{
    if (!st || !engine) return -1;

    /* Real DGN/DM.BIN admission does not prove the Saturn UI-event producer,
     * queue, or state-write contract. Keep retail host events fail-closed so
     * clicks cannot mutate automap, command, inventory, leader, throw/drop, or
     * save state before SLEV/SDDRVS capture binds their owner. The source-less
     * lane remains available for isolated compatibility tests.
     * Source boundary: DMWeb SLEV/SAL descriptions; SDDRVS.TSK is the
     * authenticated sound task, not proof of the gameplay event owner. */
    if (engine->source != NEXUS_SRC_NONE &&
        !mechanics_action_owner_available(engine)) {
        return -1;
    }

    switch (event_type) {
    case NEXUS_UI_EVENT_MAP:
        nexus_v1_automap_toggle(&engine->automap);
        return 0;
    case NEXUS_UI_EVENT_SPELL:
        nexus_mechanics_push_command(st, NEXUS_CMD_CAST_SPELL);
        return 0;
    case NEXUS_UI_EVENT_INVENTORY:
        nexus_mechanics_set_use_item_slot(st, param);
        nexus_mechanics_push_command(st, NEXUS_CMD_USE_ITEM);
        return 0;
    case NEXUS_UI_EVENT_REST:
        nexus_mechanics_push_command(st, NEXUS_CMD_REST);
        return 0;
    case NEXUS_UI_EVENT_SAVE:
        nexus_v1_save_full(&engine->save_manager, (uint8_t)param,
                           engine->game.current_level,
                           st->party_x, st->party_y, st->party_dir,
                           (uint32_t)engine->game.tick_count,
                           0, &engine->champions, NULL);
        /* Save success has no authenticated Nexus text owner yet. Avoid
         * presenting a fabricated English HUD string. */
        return 0;
    case NEXUS_UI_EVENT_SET_LEADER:
        nexus_mechanics_set_leader_slot(st, param);
        nexus_mechanics_push_command(st, NEXUS_CMD_SET_LEADER);
        return 0;
    case NEXUS_UI_EVENT_THROW:
        st->throw_slot = param;
        nexus_mechanics_push_command(st, NEXUS_CMD_THROW);
        return 0;
    case NEXUS_UI_EVENT_DROP:
        st->drop_slot = param;
        nexus_mechanics_push_command(st, NEXUS_CMD_DROP_ITEM);
        return 0;
    default:
        return -1;
    }
}
