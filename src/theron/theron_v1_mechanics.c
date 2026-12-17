/*
 * theron_v1_mechanics.c — Theron's Quest V1 Phase 5: Mechanics Parity
 *
 * Movement, click/command routing, doors, pits, teleporters,
 * altar-of-vi resurrection, pool recovery, and per-move stat processing.
 *
 * Source references:
 *   THQUEST.ASM T520  — party placement / start position
 *   THQUEST.ASM T560  — dungeon loading
 *   THQUEST.ASM T600  — map transitions / teleporter chains
 *   THQUEST.ASM T700  — per-tick champion stat updates
 *   THQUEST.ASM T800  — original gameplay routine label; save semantics gated
 *   THQUEST.ASM T900  — object database / altar-of-vi
 *
 *   docs/source-lock/tqr_v1_phase2_data_formats_H2339.md
 *   docs/source-lock/movement_forward_step.md
 */

#include "theron_v1_mechanics.h"
#include "theron_v1_scene_motion_commit.h"
#include "theron_v1_scene_world_source_internal.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_grid_step.h"
#include "theron_v1_combat.h"
#include "theron_v1_world.h"
#include "theron_v1_track02_thing_data.h"
#include "theron_v1_track02_dungeon_map.h"
#include "theron_v1_track02_actuator.h"
#include "theron_v1_track02_item_categories.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ── Compile-time checks ─────────────────────────────────────────── */
_Static_assert(THERON_DIR_COUNT == 4, "four cardinal directions");

/* ── Directional delta lookup ────────────────────────────────────── */
const int8_t g_theron_dir_dx[THERON_DIR_COUNT] = { 0, +1,  0, -1 };
const int8_t g_theron_dir_dy[THERON_DIR_COUNT] = { -1, 0, +1,  0 };

/* ── World party position helpers ─────────────────────────────────── */
/* Party position is stored in world->party.leader_pos{x,y,dir}
 * (Phase 3 world struct may store these in world or party struct);
 * for Phase 5, Theron_V1_Party keeps x, y, dir. */
static __attribute__((unused)) Theron_V1_Party *world_party(Theron_V1_World *world) {
    return &world->party;
}

/* ── Helper: resolve grid square from party at (x+dx, y+dy) ─────── */
static uint8_t look_ahead(const Theron_V1_World *world, int x, int y) {
    return theron_v1_world_get_square(world, x, y);
}

/* ── Helper: canonicalize direction (-1 left, +1 right) ──────────── */
static int normalize_dir(int dir) {
    return ((dir % THERON_DIR_COUNT) + THERON_DIR_COUNT) % THERON_DIR_COUNT;
}

/* JP $DB42-$DB9E and the corresponding US routine use per-dungeon
 * relocated arrays for offsets, map ordinals and inclusive dimensions.
 * ADC wraps to a byte; SBC rejects coordinates below a target offset.
 * See docs/source-lock/theron-disassembly/theron-map-lookup-20261216.md. */
int theron_v1_source_map_lookup(const Theron_V1_World *world,
                                int dungeon, int source_level,
                                uint8_t x, uint8_t y, uint8_t delta,
                                Theron_V1_SourceMapPosition *out) {
    int count;
    const Theron_V1_Level *source;
    uint8_t global_x, global_y, ordinal;
    if (!world || !out || dungeon < 1 || dungeon > THERON_DUNGEON_COUNT)
        return 0;
    count = theron_v1_track02_dungeon_map_count((unsigned int)(dungeon - 1));
    if (count <= 0 || count > THERON_MAX_LEVELS_PER_DUNGEON ||
        source_level < 0 || source_level >= count)
        return 0;
    /* A missing earlier map could change the first matching result. */
    for (int i = 0; i < count; ++i) {
        const Theron_V1_Level *level = &world->levels[dungeon - 1][i];
        if (!world->level_loaded[dungeon - 1][i] ||
            !level->source_header_verified || level->source_header_level_index > 255u ||
            level->width < 1 || level->width > 256 ||
            level->height < 1 || level->height > 256)
            return 0;
    }
    source = &world->levels[dungeon - 1][source_level];
    if (x >= source->width || y >= source->height) return 0;
    global_x = (uint8_t)(x + source->source_map_x_offset);
    global_y = (uint8_t)(y + source->source_map_y_offset);
    ordinal = (uint8_t)(source->source_header_level_index + delta);
    for (int i = 0; i < count; ++i) {
        const Theron_V1_Level *target = &world->levels[dungeon - 1][i];
        int local_x = (int)global_x - target->source_map_x_offset;
        int local_y = (int)global_y - target->source_map_y_offset;
        /* $DB6F/$DB7E compare against raw counts and accept equality.
         * A returned coordinate can be outside the tile grid. */
        if (target->source_header_level_index == ordinal &&
            local_x >= 0 && local_x <= target->width &&
            local_y >= 0 && local_y <= target->height) {
            out->level = i;
            out->x = local_x;
            out->y = local_y;
            return 1;
        }
    }
    return 0;
}

/* Model the single stair step at $C3FC. $DB16 probes from
 * the destination tile, then $C404 advances in the selected direction.
 * $C41A adjusts facing relative to the reverse direction. This prepares
 * a candidate only. The caller must handle the next $C23B tile dispatch. */
int theron_v1_source_stair_exit(const Theron_V1_World *world, int dungeon,
                               int source_level, uint8_t x, uint8_t y,
                               uint8_t facing, Theron_V1_SourceStairExit *out) {
    Theron_V1_SourceMapPosition landing;
    uint8_t tile, probe;
    int direction, reverse, exit_x, exit_y;
    const Theron_V1_Level *map;
    if (!out || facing > 3u ||
        !theron_v1_world_track02_runtime_tile(
            world, dungeon, source_level, x, y, &tile) ||
        (tile >> 5) != 3u)
        return 0;
    if (tile & 4u) {
        landing.level = source_level;
        landing.x = x;
        landing.y = y;
    } else if (!theron_v1_source_map_lookup(world, dungeon, source_level,
                                            x, y, 1u, &landing)) return 0;
    if (!theron_v1_world_track02_runtime_tile(
            world, dungeon, landing.level, landing.x, landing.y, &tile))
        return 0;
    map = &world->levels[dungeon - 1][landing.level];
    direction = (tile & 8u) ? 0 : 1;
    {
        TheronV1GridPosition step;
        if (!theron_v1_grid_step((uint8_t)landing.x, (uint8_t)landing.y,
                                  (uint8_t)direction, &step)) return 0;
        int px = step.x;
        int py = step.y;
        /* $50F1 returns zero outside the map, which $DB16 treats as wall. */
        if (px >= map->width || py >= map->height)
            probe = 0u;
        else if (!theron_v1_world_track02_runtime_tile(
                     world, dungeon, landing.level, px, py, &probe))
            return 0;
    }
    if ((probe >> 5) == 0u || (probe >> 5) == 3u) direction += 2;
    {
        TheronV1GridPosition step;
        if (!theron_v1_grid_step((uint8_t)landing.x, (uint8_t)landing.y,
                                  (uint8_t)direction, &step)) return 0;
        exit_x = step.x;
        exit_y = step.y;
    }
    if (exit_x >= map->width || exit_y >= map->height) return 0;
    reverse = (direction + 2) & 3;
    out->position.level = landing.level;
    out->position.x = exit_x;
    out->position.y = exit_y;
    out->facing = (reverse + (((int)facing - reverse + 1) & 2) / 2) & 3;
    return 1;
}

/* Control-square consumers own a source category, not whichever object was
 * placed first at the coordinate.  Track 02 currently orders all real US/JP
 * door and teleporter occurrences first, but that ordering is not a runtime
 * identity and may change after inventory/object mutations. */
static Theron_V1_Object *theron_v1_control_object_at(
    Theron_V1_World *world, int level, int x, int y, uint8_t type) {
    if (!world) return NULL;
    for (int i = 0; i < world->object_count; ++i) {
        Theron_V1_Object *candidate = &world->objects[i];
        if (candidate->dungeon_id == world->current_dungeon &&
            candidate->level == level && candidate->x == x &&
            candidate->y == y && candidate->type == type)
            return candidate;
    }
    return NULL;
}

/* LOCKED is a sentinel state, not a later opening animation frame.  Keep
 * this predicate centralized so movement queries and the mutating route do
 * not accidentally treat state 6 as passable merely because it is numerically
 * greater than OPEN (state 4). */
static int theron_v1_door_state_is_passable(int state) {
    return state >= THERON_DOOR_STATE_QUARTER_OPEN &&
           state <= THERON_DOOR_STATE_DESTROYED;
}

/* T800 stores carried items as the compact item id, while the level object
 * record stores the source object class.  Keep this mapping limited to the
 * item classes whose ids are source-locked in theron_v1_champions.h; quest
 * object ids remain unclaimed until the Track 02 object table is decoded. */
static int object_item_id(const Theron_V1_Object *object) {
    if (!object) return THERON_ITEM_NONE;
    if (object->item_index == 0 && object->source_ref != 0u &&
        object->source_property_valid &&
        (object->source_category == THERON_CAT_WEAPON ||
         object->source_category == THERON_CAT_CLOTHING ||
         object->source_category == THERON_CAT_SCROLL ||
         object->source_category == THERON_CAT_POTION ||
         object->source_category == THERON_CAT_MISC)) {
        return THERON_ITEM_SOURCE_TYPE_ZERO;
    }
    if (object->item_index >= 0)
        return object->item_index;
    switch (object->type) {
    case THERON_OBJTYPE_POTION: return THERON_ITEM_POTION;
    case THERON_OBJTYPE_SCROLL: return THERON_ITEM_SCROLL;
    case THERON_OBJTYPE_FOOD:   return THERON_ITEM_FOOD;
    case THERON_OBJTYPE_KEY:    return THERON_ITEM_KEY;
    case THERON_OBJTYPE_WEAPON: return THERON_ITEM_WEAPON;
    case THERON_OBJTYPE_ARMOR:  return THERON_ITEM_ARMOR;
    default:                    return THERON_ITEM_NONE;
    }
}

static int theron_v1_source_level_requires_item_provenance_at(
    const Theron_V1_World *world, int dungeon_id, int level_id) {
    if (!world || dungeon_id < 1 ||
        dungeon_id > THERON_DUNGEON_COUNT || level_id < 0 ||
        level_id >= THERON_MAX_LEVELS_PER_DUNGEON) {
        return 0;
    }
    /* Once the level header is authenticated, the generic host object path
     * is no longer an admissible fallback.  The property table is checked by
     * the pickup predicate below; keeping this gate at the header boundary
     * makes a missing table fail closed instead of silently accepting a
     * synthetic compact item ID. */
    return world->level_loaded[dungeon_id - 1][level_id] &&
           world->levels[dungeon_id - 1][level_id].source_header_verified;
}

static int theron_v1_source_level_requires_item_provenance(
    const Theron_V1_World *world) {
    return world &&
           theron_v1_source_level_requires_item_provenance_at(
               world, world->current_dungeon, world->current_level);
}

/* Declared here because T900 altar handling appears before the T700 helper
 * body below.  A verified Track 02 level may only use this path for the
 * common tick dispatch until the real field consumer is captured. */
static int theron_v1_source_level_needs_stat_consumer(
    const Theron_V1_World *world);

static int theron_v1_source_item_category_is_carryable(uint8_t category) {
    /* T900 inventory ownership is defined for the decoded carried-object
     * categories. Monster, actuator and raw-only categories are not items. */
    return category == THERON_CAT_WEAPON ||
           category == THERON_CAT_CLOTHING ||
           category == THERON_CAT_SCROLL ||
           category == THERON_CAT_POTION ||
           category == THERON_CAT_MISC;
}

static uint8_t theron_v1_source_item_category_for_record(uint8_t category) {
    switch (category) {
    case THERON_CAT_WEAPON:   return THERON_ITEM_CAT_WEAPON;
    case THERON_CAT_CLOTHING: return THERON_ITEM_CAT_ARMOR;
    case THERON_CAT_SCROLL:
    case THERON_CAT_POTION:   return THERON_ITEM_CAT_CONSUMABLE;
    case THERON_CAT_MISC:     return THERON_ITEM_CAT_SOURCE_MISC;
    default:                  return 0u;
    }
}

/* Validate the semantic fields that the loader exposes against the exact
 * source bytes retained on the object.  This is deliberately narrower than
 * an equip/use implementation: it proves that a real T900 item occurrence
 * has not been replaced by a host-side record before pickup.
 *
 * Source: DMBUILDER6/src/dms.h:69-176 and
 * theron_v1_track02_item_record_decode(). */
static int theron_v1_source_item_record_matches_object(
    const Theron_V1_World *world, const Theron_V1_Object *object) {
    Theron_Track02ItemRecord record;
    const uint8_t *property;
    size_t property_size;

    if (!object || !theron_v1_source_item_category_is_carryable(
                       object->source_category) ||
        object->source_raw_size == 0u ||
        !theron_v1_track02_item_record_decode(
            object->source_category, object->source_raw,
            object->source_raw_size, &record) ||
        record.next_ref != object->source_next_ref ||
        !object->source_property_valid ||
        object->source_item_category !=
            theron_v1_source_item_category_for_record(
                object->source_category) ||
        !theron_v1_world_object_item_property_raw(
            world, object, &property, &property_size) ||
        property_size != sizeof(object->source_property) ||
        memcmp(object->source_property, property,
               sizeof(object->source_property)) != 0) {
        return 0;
    }
    switch (object->source_category) {
    case THERON_CAT_WEAPON:
        return record.value.weapon.type == object->source_item_type &&
               record.value.weapon.keep == object->source_keep &&
               record.value.weapon.cursed == object->source_cursed &&
               record.value.weapon.poisoned == object->source_poisoned &&
               record.value.weapon.charges == (uint8_t)object->quantity &&
               record.value.weapon.broken == object->source_broken;
    case THERON_CAT_CLOTHING:
        return record.value.clothing.type == object->source_item_type &&
               record.value.clothing.keep == object->source_keep &&
               record.value.clothing.cursed == object->source_cursed &&
               record.value.clothing.dump == object->source_dump &&
               record.value.clothing.broken == object->source_broken;
    case THERON_CAT_SCROLL:
        return record.value.scroll.type == object->source_item_type &&
               record.value.scroll.closed == object->source_closed &&
               record.value.scroll.reftxt == object->source_text_ref;
    case THERON_CAT_POTION:
        return record.value.potion.type == object->source_item_type &&
               record.value.potion.power == object->source_power &&
               record.value.potion.keep == object->source_keep;
    case THERON_CAT_MISC:
        return record.value.misc.type == object->source_item_type &&
               record.value.misc.keep == object->source_keep;
    default:
        return 0;
    }
}

static int theron_v1_source_item_occurrence_exists(
    const Theron_V1_World *world, const Theron_V1_Object *object) {
    if (!world || !object || object->source_raw_size == 0u ||
        object->source_raw_size > sizeof(object->source_raw)) {
        return 0;
    }
    for (unsigned int i = 0u; i < world->source_object_count; ++i) {
        const Theron_V1_SourceObjectRecord *source =
            &world->source_objects[i];
        if (source->dungeon_id != (object->source_origin_valid ?
                                      object->source_dungeon :
                                      object->dungeon_id) ||
            source->level != (object->source_origin_valid ?
                                  object->source_level : object->level) ||
            (object->source_origin_valid &&
             (source->x != object->source_x || source->y != object->source_y)) ||
            source->source_ref != object->source_ref ||
            source->next_ref != object->source_next_ref ||
            source->source_index != object->source_index ||
            source->category != object->source_category ||
            source->position != object->source_position ||
            source->raw_size != object->source_raw_size ||
            memcmp(source->raw, object->source_raw, source->raw_size) != 0) {
            continue;
        }
        return 1;
    }
    return 0;
}

static int theron_v1_is_unresolved_source_door(
    const Theron_V1_World *world, const Theron_V1_Object *object) {
    if (!world || !object || !object->source_origin_valid ||
        object->source_category != THERON_CAT_DOOR ||
        object->source_raw_size != 4u ||
        !theron_v1_source_item_occurrence_exists(world, object)) {
        return 0;
    }
    if (object->source_dungeon < 1u ||
        object->source_dungeon > THERON_DUNGEON_COUNT ||
        object->source_level >= THERON_MAX_LEVELS_PER_DUNGEON) {
        return 0;
    }
    return world->level_loaded[object->source_dungeon - 1u]
                              [object->source_level] &&
           world->levels[object->source_dungeon - 1u]
                        [object->source_level].source_header_verified;
}

/* ══════════════════════════════════════════════════════════════════════
 * Command / click routing
 * ══════════════════════════════════════════════════════════════════════ */

int theron_v1_click_route(Theron_V1_World *world, int x, int y, int command) {
    if (!world) return -1;
    uint8_t tile = theron_v1_world_get_square(world, x, y);

    switch (command) {
    case THERON_CMD_MOVE: {
        /* Determine direction from party leader to clicked square */
        int px = world->party.leader_x;
        int py = world->party.leader_y;
        int dx = x - px;
        int dy = y - py;
        int dir;
        if (dy < 0) dir = THERON_DIR_NORTH;
        else if (dy > 0) dir = THERON_DIR_SOUTH;
        else if (dx > 0) dir = THERON_DIR_EAST;
        else if (dx < 0) dir = THERON_DIR_WEST;
        else return 0;
        return theron_v1_move_party(world, dir);
    }
    case THERON_CMD_LOOK:
    case THERON_CMD_EXAMINE:
        /* Phase 4: description lookup; for now just return the tile type */
        return (int)tile;
    case THERON_CMD_USE: {
        /* Check for any object at (x,y) that can be used */
        Theron_V1_Object *o = theron_v1_control_object_at(
            world, world->current_level, x, y, THERON_OBJTYPE_DOOR);
        if (o) {
            /* Dispatch door use; source-backed behavior remains T900-gated. */
            return theron_v1_door_open(world, x, y);
        }
        return -1;
    }
    case THERON_CMD_TAKE: {
        Theron_V1_Object *o = NULL;
        Theron_V1_Champion *champion;
        int item_id;
        int inventory_slot = -1;
        if (theron_v1_source_level_requires_item_provenance(world)) {
            /* Ground-reference traversal materializes objects in authentic
             * chain order.  Select the first remaining carryable occurrence,
             * not merely the first control/chest/monster record at the cell.
             * This also lets a later TAKE advance past an already-carried
             * occurrence without inventing an item or reordering the chain. */
            for (int i = 0; i < world->object_count; ++i) {
                Theron_V1_Object *candidate = &world->objects[i];
                if (candidate->dungeon_id == world->current_dungeon &&
                    candidate->level == world->current_level &&
                    candidate->x == x && candidate->y == y &&
                    !(candidate->flags & THERON_OBJ_F_PICKED_UP) &&
                    theron_v1_source_item_category_is_carryable(
                        candidate->source_category)) {
                    o = candidate;
                    break;
                }
            }
        } else {
            o = theron_v1_object_at_in_dungeon(
                world, world->current_dungeon, world->current_level, x, y);
        }
        if (!o || (o->flags & THERON_OBJ_F_PICKED_UP)) return -1;
        if (o->type == THERON_OBJTYPE_CHEST) return 0;
        item_id = object_item_id(o);
        if (item_id == THERON_ITEM_NONE) return -1;
        if (theron_v1_source_level_requires_item_provenance(world) &&
            (o->source_ref == 0u ||
             !theron_v1_source_item_category_is_carryable(
                 o->source_category) ||
             !o->source_property_valid ||
             !theron_v1_inventory_id_matches_source_type(
                 (uint8_t)item_id, o->source_item_type) ||
             !theron_v1_source_item_record_matches_object(world, o) ||
             !theron_v1_source_item_occurrence_exists(world, o))) {
            /* ReDMCSB THQUEST T900 owns the object/category transition. A
             * real Track 02 level must never turn an unbound host object into
             * a carried item merely because its compact ID looks usable. The
             * source property row and exact source-object occurrence are also
             * required: without them the later equip/use consumer would have
             * no authenticated stat payload or ownership origin. */
            return -1;
        }
        champion = theron_v1_party_getChampion(&world->party,
                                                world->party.active_slot);
        if (!champion) return -1;
        for (int i = 0; i < THERON_INVENTORY_SLOTS; ++i) {
            if (champion->inventory[i] == THERON_ITEM_NONE) {
                inventory_slot = i;
                break;
            }
        }
        if (inventory_slot < 0) return -1;
        champion->inventory[inventory_slot] = (uint8_t)item_id;
        if (o->source_ref != 0u &&
            theron_v1_source_item_category_is_carryable(o->source_category)) {
            Theron_V1_InventorySourceRecord *carried =
                &world->inventory_source[world->party.active_slot]
                                           [inventory_slot];
            memset(carried, 0, sizeof(*carried));
            carried->valid = 1;
            carried->category = o->source_category;
            carried->item_type = o->source_item_type;
            carried->keep = o->source_keep;
            carried->cursed = o->source_cursed;
            carried->broken = o->source_broken;
            carried->poisoned = o->source_poisoned;
            carried->closed = o->source_closed;
            carried->dump = o->source_dump;
            carried->power = o->source_power;
            carried->charges = (uint8_t)(o->quantity & 0xff);
            carried->source_ref = o->source_ref;
            carried->source_next_ref = o->source_next_ref;
            carried->source_index = o->source_index;
            carried->source_position = o->source_position;
            if (o->source_origin_valid) {
                carried->source_origin_valid = 1u;
                carried->source_dungeon = o->source_dungeon;
                carried->source_level = o->source_level;
                carried->source_x = o->source_x;
                carried->source_y = o->source_y;
            }
            for (unsigned int source_i = 0u;
                 source_i < world->source_object_count; ++source_i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world->source_objects[source_i];
                if ((!o->source_origin_valid ||
                     (source->dungeon_id == o->source_dungeon &&
                      source->level == o->source_level &&
                      source->x == o->source_x && source->y == o->source_y)) &&
                    source->source_ref == o->source_ref &&
                    source->next_ref == o->source_next_ref &&
                    source->source_index == o->source_index &&
                    source->category == o->source_category &&
                    source->position == o->source_position &&
                    source->raw_size == o->source_raw_size &&
                    memcmp(source->raw, o->source_raw,
                           source->raw_size) == 0) {
                    carried->source_origin_valid = 1u;
                    carried->source_dungeon = (uint8_t)source->dungeon_id;
                    carried->source_level = (uint8_t)source->level;
                    carried->source_x = (uint8_t)source->x;
                    carried->source_y = (uint8_t)source->y;
                    break;
                }
            }
            carried->text_ref = o->source_text_ref;
            carried->chested = o->source_chested;
            carried->data1 = o->source_data1;
            carried->item_category = o->source_item_category;
            carried->property_valid = o->source_property_valid;
            memcpy(carried->property, o->source_property,
                   sizeof(carried->property));
            carried->source_raw_size = o->source_raw_size;
            memcpy(carried->source_raw, o->source_raw,
                   sizeof(carried->source_raw));
        }
        o->flags |= THERON_OBJ_F_PICKED_UP;
        theron_v1_party_recalculate_loads(&world->party);
        return 0;
    }
    case THERON_CMD_ATTACK:
        if (tile == THERON_SQUARE_FLOOR || tile == THERON_SQUARE_DOOR) {
            /* Attack creature at that square */
            Theron_V1_Creature *cr =
                theron_v1_creature_at_in_dungeon(
                    world, world->current_dungeon, world->current_level,
                    x, y);
            if (cr) {
                return theron_v1_champion_attack(world,
                        world->party.active_slot, cr->id);
            }
        }
        return -1;
    default:
        return -1;
    }
}

/* ══════════════════════════════════════════════════════════════════════
 * Movement
 * ══════════════════════════════════════════════════════════════════════ */

/* Forward-declare for mutual recursion */
static int move_party_internal(Theron_V1_World *world, int direction);

static int queue_party_pose_change_events(
    Theron_V1_World *world,
    int old_level, int old_x, int old_y, unsigned int old_direction,
    int old_party_square,
    int new_level, int new_x, int new_y, unsigned int new_direction,
    int new_party_square)
{
    const unsigned int queued_before = world->source_actuator_event_count;

    /* The source teleporter-square departure is evaluated after the party
     * has left that square. JP $6D:C4A7..C4B1 reaches $C000 with the
     * linked actuator and its reverted SET is queued through $C05E.
     * Keep the existing occupancy argument for turns and other families. */
    int departure_occupied = old_party_square;
    uint8_t departure_tile;
    if ((old_level != new_level || old_x != new_x || old_y != new_y) &&
        theron_v1_world_track02_runtime_tile(
            world, world->current_dungeon, old_level, old_x, old_y,
            &departure_tile) &&
        (departure_tile >> 5) == THERON_TILE_TELEPORTER)
        departure_occupied = 0;
    if (theron_v1_world_queue_track02_party_events(
            world, old_level, old_x, old_y, 0, departure_occupied,
            old_direction) < 0 ||
        theron_v1_world_queue_track02_party_events(
            world, new_level, new_x, new_y, 1, new_party_square,
            new_direction) < 0) {
        /* Keep queue failure from publishing only half of a pose change. */
        while (world->source_actuator_event_count > queued_before) {
            --world->source_actuator_event_count;
            memset(&world->source_actuator_events[
                       world->source_actuator_event_count], 0,
                   sizeof(world->source_actuator_events[0]));
        }
        return 0;
    }
    return 1;
}

/* JP/US Track 02 movement $C332-$C344 tests the active and imaginary
 * bits before entering the pit handler. Resolve only the bypass here.
 * The active real-pit landing and damage route remains gated. */
static int source_pit_is_bypassed(
    const Theron_V1_World *world, int x, int y) {
    uint8_t tile;
    if (!theron_v1_world_track02_runtime_tile(
            world, world->current_dungeon, world->current_level, x, y,
            &tile) || (tile >> 5) != 2u)
        return 0;
    return !(tile & 0x08u) || (tile & 0x01u);
}

/* A single source stair step can be published when both destination
 * squares are open. Only source actuators at the final exit may be present,
 * and they use the ordinary arrival queue. Other routes remain gated. */
static int source_stair_plain_exit(const Theron_V1_World *world, int x, int y,
                                   Theron_V1_SourceStairExit *out) {
    Theron_V1_SourceMapPosition landing;
    uint8_t tile, stair;
    int dungeon, level;
    if (!world || !out || world->transition_pending || x < 0 || x > 255 ||
        y < 0 || y > 255 || world->party.leader_dir < 0 ||
        world->party.leader_dir > 3) return 0;
    dungeon = world->current_dungeon;
    level = world->current_level;
    if (!theron_v1_source_stair_exit(world, dungeon, level, (uint8_t)x,
            (uint8_t)y, (uint8_t)world->party.leader_dir, out) ||
        !theron_v1_world_track02_runtime_tile(world, dungeon, level, x, y, &stair))
        return 0;
    if (stair & 4u) {
        landing.level = level;
        landing.x = x;
        landing.y = y;
    } else if (!theron_v1_source_map_lookup(world, dungeon, level, (uint8_t)x,
                                            (uint8_t)y, 1u, &landing) ||
        !theron_v1_world_track02_runtime_tile(world, dungeon, landing.level,
                                              landing.x, landing.y, &tile) ||
        ((tile >> 5) != 1u && (tile >> 5) != 3u)) return 0;
    if (!theron_v1_world_track02_runtime_tile(world, dungeon, out->position.level,
            out->position.x, out->position.y, &tile) || (tile >> 5) != 1u)
        return 0;
    for (unsigned int i = 0u; i < world->source_object_count; ++i) {
        const Theron_V1_SourceObjectRecord *o = &world->source_objects[i];
        if (o->dungeon_id != dungeon) continue;
        if ((o->level == level && o->x == x && o->y == y) ||
            (o->level == landing.level && o->x == landing.x && o->y == landing.y))
            return 0;
        if (o->level == landing.level && o->x == out->position.x &&
            o->y == out->position.y) {
            Theron_Actuator actuator;
            int matched = 0;
            if (o->category != THERON_CAT_ACTUATOR || o->raw_size != 8u ||
                theron_v1_track02_actuator_decode(o->raw, &actuator) != 0 ||
                (actuator.type != TQ_ACT_FLOOR_PARTY &&
                 actuator.type != TQ_ACT_FLOOR_MONSTER))
                return 0;
            for (int j = 0; j < world->object_count; ++j) {
                const Theron_V1_Object *live = &world->objects[j];
                if (live->type == THERON_OBJTYPE_SOURCE_ACTUATOR &&
                    live->dungeon_id == dungeon && live->level == o->level &&
                    live->x == o->x && live->y == o->y &&
                    live->source_ref == o->source_ref &&
                    live->source_index == o->source_index &&
                    live->source_raw_size == o->raw_size &&
                    memcmp(live->source_raw, o->raw, o->raw_size) == 0) {
                    matched = 1;
                    break;
                }
            }
            if (!matched) return 0;
        }
    }
    /* Runtime objects may have moved or been created after the source load. */
    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *o = &world->objects[i];
        if (o->dungeon_id == dungeon &&
            ((o->level == level && o->x == x && o->y == y) ||
             (o->level == landing.level && o->x == landing.x && o->y == landing.y)))
            return 0;
        if (o->dungeon_id == dungeon && o->level == landing.level &&
            o->x == out->position.x && o->y == out->position.y) {
            int matched = 0;
            if (o->type != THERON_OBJTYPE_SOURCE_ACTUATOR ||
                o->source_category != THERON_CAT_ACTUATOR) return 0;
            for (unsigned int j = 0u; j < world->source_object_count; ++j) {
                const Theron_V1_SourceObjectRecord *source = &world->source_objects[j];
                if (source->dungeon_id == dungeon && source->level == o->level &&
                    source->x == o->x && source->y == o->y &&
                    source->category == THERON_CAT_ACTUATOR &&
                    source->source_ref == o->source_ref &&
                    source->source_index == o->source_index) {
                    matched = 1;
                    break;
                }
            }
            if (!matched) return 0;
        }
    }
    for (unsigned int i = 0u; i < world->source_monster_count; ++i) {
        const Theron_V1_SourceMonsterRecord *m = &world->source_monsters[i];
        if (m->dungeon_id == dungeon &&
            ((m->level == level && m->x == x && m->y == y) ||
             (m->level == landing.level &&
              ((m->x == landing.x && m->y == landing.y) ||
               (m->x == out->position.x && m->y == out->position.y))))) return 0;
    }
    for (int i = 0; i < world->creature_count; ++i) {
        const Theron_V1_Creature *creature = &world->creatures[i];
        if ((creature->flags & THERON_CF_ACTIVE) && creature->dungeon_id == dungeon &&
            creature->level == out->position.level && creature->x == out->position.x &&
            creature->y == out->position.y) return 0;
    }
    return 1;
}

/* Track 02 movement tests the decoded scope against the moving actor mask.
 * The party mask is 2. The absolute bit is retained in source flag bit 8. */
static int source_coordinate_teleporter_moves_party(
    const Theron_V1_Object *teleporter) {
    return (teleporter->flags &
            (2u << THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT)) != 0u;
}

/* Keep the read-only preview aligned with the host coordinate resolver.
 * The JP tile test and packed destination decode are at $C23B-$C2D5.
 * See docs/source-lock/theron-disassembly/theron-jp-coordinate-teleporter-scope-20261216.md.
 * The candidate $C328 return path stops when $A6 marks a self-link.
 * Its live MPR mapping remains unconfirmed.
 */
static int source_coordinate_teleporter_query_resolves(
    const Theron_V1_World *world,
    const Theron_V1_Object *source) {
    const Theron_V1_Object *current = source;
    int visited_level[THERON_TELEPORTER_CHAIN_MAX];
    int visited_x[THERON_TELEPORTER_CHAIN_MAX];
    int visited_y[THERON_TELEPORTER_CHAIN_MAX];
    unsigned int visited_count = 0u;

    if (!world || !source || world->current_dungeon < 1 ||
        world->current_dungeon > THERON_DUNGEON_COUNT ||
        world->object_count < 0 ||
        world->object_count > THERON_MAX_OBJECTS)
        return 0;

    for (unsigned int iteration = 0u;
         iteration < THERON_TELEPORTER_CHAIN_MAX;
         ++iteration) {
        int target_level;
        int target_x;
        int target_y;
        int dungeon_slot = world->current_dungeon - 1;
        const Theron_V1_Level *destination;

        if (!current || current->dungeon_id != world->current_dungeon ||
            current->type != THERON_OBJTYPE_TELEPORTER ||
            !(current->flags & THERON_OBJ_F_TRACK02_COORD_LINK) ||
            current->state == 0u ||
            !source_coordinate_teleporter_moves_party(current) ||
            current->level < 0 ||
            current->level >= THERON_MAX_LEVELS_PER_DUNGEON)
            return 0;
        for (unsigned int i = 0u; i < visited_count; ++i) {
            if (visited_level[i] == current->level &&
                visited_x[i] == current->x &&
                visited_y[i] == current->y)
                return 0;
        }
        visited_level[visited_count] = current->level;
        visited_x[visited_count] = current->x;
        visited_y[visited_count] = current->y;
        ++visited_count;

        target_level = (current->linked_id >> 10) & 0x3f;
        target_x = current->linked_id & 0x1f;
        target_y = (current->linked_id >> 5) & 0x1f;
        if (target_level < 0 ||
            target_level >= THERON_MAX_LEVELS_PER_DUNGEON ||
            !world->level_loaded[dungeon_slot][target_level])
            return 0;
        destination = &world->levels[dungeon_slot][target_level];
        if (target_x < 0 || target_x >= destination->width ||
            target_y < 0 || target_y >= destination->height)
            return 0;

        if (destination->squares[target_y][target_x] == THERON_SQUARE_WALL)
            return 0;
        if (destination->squares[target_y][target_x] !=
            THERON_SQUARE_TELEPORTER)
            return 1;

        current = NULL;
        for (int i = 0; i < world->object_count; ++i) {
            const Theron_V1_Object *candidate = &world->objects[i];
            if (candidate->dungeon_id == world->current_dungeon &&
                candidate->level == target_level &&
                candidate->x == target_x && candidate->y == target_y &&
                candidate->type == THERON_OBJTYPE_TELEPORTER) {
                current = candidate;
                break;
            }
        }
        if (!current ||
            !(current->flags & THERON_OBJ_F_TRACK02_COORD_LINK))
            return 0;
        /* $C293 increments $A6 when level and coordinates are unchanged.
         * $C328 then exits after applying this pad's rotation. */
        if (target_level == visited_level[visited_count - 1u] &&
            target_x == visited_x[visited_count - 1u] &&
            target_y == visited_y[visited_count - 1u])
            return 1;
        /* A closed destination pad is a terminal arrival, just as in the
         * mutating resolver; it is not another link in the chain. */
        if (current->state == 0u ||
            !source_coordinate_teleporter_moves_party(current))
            return 1;
    }
    return 0;
}

Theron_MoveResult theron_v1_get_move_result(const Theron_V1_World *world, int direction) {
    if (!world) return THERON_MOVE_BLOCKED;
    int dir = normalize_dir(direction);
    int nx = world->party.leader_x + g_theron_dir_dx[dir];
    int ny = world->party.leader_y + g_theron_dir_dy[dir];
    uint8_t tile = look_ahead(world, nx, ny);

    if (tile == THERON_SQUARE_WALL || tile == THERON_SQUARE_SECRET) {
        return THERON_MOVE_BLOCKED;
    }
    /* The authenticated Track 02 format inventory identifies tile family 7
     * but leaves its gameplay attributes unresolved; see
     * docs/source-lock/tqr_v1_phase2_data_formats_H2339.md:115-136. */
    if (tile == THERON_SQUARE_TYPE7_UNRESOLVED) {
        return THERON_MOVE_BLOCKED;
    }
    if (tile == THERON_SQUARE_DOOR) {
        /* ReDMCSB THQUEST.ASM T560/T600 keeps door state with the level
         * object.  Read the actual object here; the party-level override is
         * a legacy fixture field and must not decide a real-data query. */
        const Theron_V1_Object *door = NULL;
        for (int i = 0; i < world->object_count; ++i) {
            const Theron_V1_Object *candidate = &world->objects[i];
            if (candidate->dungeon_id == world->current_dungeon &&
                candidate->level == world->current_level &&
                candidate->x == nx && candidate->y == ny &&
                candidate->type == THERON_OBJTYPE_DOOR) {
                door = candidate;
                break;
            }
        }
        if (!door || !theron_v1_door_state_is_passable(door->state)) {
            return THERON_MOVE_BLOCKED;
        }
        return THERON_MOVE_SPECIAL;
    }
    if (tile == THERON_SQUARE_PIT) {
        if (theron_v1_source_level_needs_stat_consumer(world)) {
            if (!source_pit_is_bypassed(world, nx, ny))
                return THERON_MOVE_BLOCKED;
            tile = THERON_SQUARE_FLOOR;
        } else {
        /* Phase 5 pit logic: fall through */
            return THERON_MOVE_PIT_FALL;
        }
    }
    if (tile == THERON_SQUARE_STAIRS_UP || tile == THERON_SQUARE_STAIRS_DOWN ||
        tile == THERON_SQUARE_STAIRS_UNRESOLVED) {
        if (theron_v1_source_level_requires_item_provenance(world)) {
            Theron_V1_SourceStairExit exit;
            return source_stair_plain_exit(world, nx, ny, &exit)
                ? THERON_MOVE_STAIRS : THERON_MOVE_BLOCKED;
        }
        int target_level = world->current_level +
            (tile == THERON_SQUARE_STAIRS_UP ? -1 : 1);
        if (target_level < 0 ||
            target_level >= THERON_MAX_LEVELS_PER_DUNGEON ||
            world->current_dungeon < 1 ||
            world->current_dungeon > THERON_DUNGEON_COUNT ||
            !world->level_loaded[world->current_dungeon - 1][target_level]) {
            return THERON_MOVE_BLOCKED;
        }
        return THERON_MOVE_STAIRS;
    }
    if (tile == THERON_SQUARE_TELEPORTER) {
        const Theron_V1_Object *teleporter = NULL;
        for (int i = 0; i < world->object_count; ++i) {
            const Theron_V1_Object *candidate = &world->objects[i];
            if (candidate->dungeon_id == world->current_dungeon &&
                candidate->level == world->current_level &&
                candidate->x == nx && candidate->y == ny &&
                candidate->type == THERON_OBJTYPE_TELEPORTER) {
                teleporter = candidate;
                break;
            }
        }
        /* The JP $C23B-$C2D5 route tests the tile and decodes the packed
         * coordinate link. See the coordinate-teleporter source lock.
         * Authenticated Track 02
         * map bytes cannot fall back to a host object-ID route when the
         * matching coordinate-link record is missing. Keep this preview
         * aligned with the mutating resolver; unauthenticated fixtures retain
         * their legacy behavior. */
        if (theron_v1_source_level_requires_item_provenance(world) &&
            (!teleporter ||
             !(teleporter->flags & THERON_OBJ_F_TRACK02_COORD_LINK))) {
            return THERON_MOVE_BLOCKED;
        }
        if (teleporter &&
            (teleporter->flags & THERON_OBJ_F_TRACK02_COORD_LINK)) {
            if (teleporter->state == 0u ||
                !source_coordinate_teleporter_moves_party(teleporter))
                return THERON_MOVE_OK;
            if (!source_coordinate_teleporter_query_resolves(world,
                                                              teleporter))
                return THERON_MOVE_BLOCKED;
        }
        return THERON_MOVE_TELEPORT;
    }
    if (tile == THERON_SQUARE_EXIT) {
        if (!world->dungeon_complete)
            return THERON_MOVE_BLOCKED;
        return THERON_MOVE_EXIT;
    }
    if (tile == THERON_SQUARE_FLOOR || tile == THERON_SQUARE_ALARM ||
        tile == THERON_SQUARE_TRIGGER || tile == THERON_SQUARE_POOL) {
        return THERON_MOVE_OK;
    }
    return THERON_MOVE_OK;
}

int theron_v1_move_party(Theron_V1_World *world, int direction) {
    return move_party_internal(world, direction);
}

#define MOTION_COMMIT_TAG UINT32_C(0x4d434631)

bool theron_v1_scene_motion_commit_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneMotionCommitSource *out)
{
    static const uint8_t transfer[]={0x73,0xb4,0x20,0x40,0x20,2,0,
                                    0xa9,2,0x85,0xb3};
    static const uint8_t facing[]={0xa5,0x3f,0x85,0xb1};
    TheronV1SceneMotionCommitSource s={0};
    uint8_t actual[sizeof transfer];
    if (!out || !md5 || strlen(md5)!=32u ||
        !theron_v1_scene_pose_owner_read(track,size,md5,&s.pose) ||
        !theron_v1_scene_command_target_read(track,size,md5,&s.target)) return false;
    size_t base=(s.pose.jp?0x81800u:0x82000u)+6u*8192u;
    if (!scene_media_copy_user(track,size,md5,base+0x1fcu,actual,sizeof transfer) ||
        memcmp(actual,transfer,sizeof transfer) ||
        !scene_media_copy_user(track,size,md5,base+0x212u,actual,sizeof facing) ||
        memcmp(actual,facing,sizeof facing)) return false;
    memcpy(s.md5,md5,33); s.tag=MOTION_COMMIT_TAG; *out=s; return true;
}

static bool motion_commit_tile(void *context,uint8_t x,uint8_t y,uint8_t *tile)
{
    const Theron_V1_World *w=context;
    return theron_v1_world_track02_runtime_tile(w,w->current_dungeon,
        w->current_level,x,y,tile)!=0;
}

bool theron_v1_scene_motion_commit_floor(const TheronV1SceneMotionCommitSource *s,
    Theron_V1_World *w,const TheronV1SceneRecordPoseAfterCalls *live,
    const TheronV1SceneRecordPoseState *party_live,uint8_t high,uint8_t facing,
    uint8_t command)
{
    TheronV1SceneRecordPoseXY xy;
    TheronV1ScenePartyFields fields;
    uint8_t tile;
    if (!s || s->tag!=MOTION_COMMIT_TAG || !memchr(s->md5,0,sizeof s->md5) ||
        !w || !live || !party_live || !theron_scene_world_source_matches(w,s->md5) ||
        !theron_v1_source_level_requires_item_provenance(w) || w->transition_pending ||
        command<THERON_ORIGINAL_COMMAND_MOVE_FORWARD ||
        command>THERON_ORIGINAL_COMMAND_MOVE_LEFT || facing>3u ||
        w->party.leader_dir!=facing ||
        w->object_count<0 || w->object_count>THERON_MAX_OBJECTS ||
        w->creature_count<0 || w->creature_count>THERON_MAX_CREATURES_PER_LEVEL ||
        w->source_object_count>THERON_MAX_SOURCE_OBJECT_RECORDS ||
        w->source_monster_count>THERON_MAX_SOURCE_MONSTERS ||
        theron_v1_scene_record_pose_copy(&s->pose.pose,live,&xy)!=THERON_RECORD_POSE_COPIED ||
        !theron_v1_scene_pose_party_store(&s->pose,party_live,high,&fields) ||
        fields.x_27ee!=xy.x || fields.y_27ef!=xy.y) return false;
    if (w->current_dungeon<1 || w->current_dungeon>THERON_DUNGEON_COUNT ||
        w->current_level<0 || w->current_level>=THERON_MAX_LEVELS_PER_DUNGEON ||
        w->party.leader_x<0 || w->party.leader_x>=128 ||
        w->party.leader_y<0 || w->party.leader_y>=128 ||
        !w->level_loaded[w->current_dungeon-1][w->current_level]) return false;
    const Theron_V1_Level *map=&w->levels[w->current_dungeon-1][w->current_level];
    if (!map->source_header_verified || map->width<=0 || map->width>128 ||
        map->height<=0 || map->height>128) return false;
    TheronV1SceneCommandTargetResult projected;
    if (theron_v1_scene_command_target(&s->target,command,
            (uint8_t)w->party.leader_x,(uint8_t)w->party.leader_y,facing,
            (uint8_t)map->width,(uint8_t)map->height,motion_commit_tile,w,&projected)
            !=THERON_COMMAND_TARGET_CONTINUE ||
        projected.staged_x!=xy.x || projected.staged_y!=xy.y) return false;
    int x=projected.staged_x, y=projected.staged_y;
    tile=projected.target_tile;
    if ((tile>>5)!=THERON_TILE_OPEN || theron_v1_world_get_square(w,x,y)!=THERON_SQUARE_FLOOR)
        return false;
    for (int i=0;i<w->object_count;i++) {
        const Theron_V1_Object *o=&w->objects[i];
        if (o->dungeon_id==w->current_dungeon && o->level==w->current_level &&
            o->x==x && o->y==y) return false;
    }
    for (unsigned i=0;i<w->source_object_count;i++) {
        const Theron_V1_SourceObjectRecord *o=&w->source_objects[i];
        if (o->dungeon_id==w->current_dungeon && o->level==w->current_level &&
            o->x==x && o->y==y) return false;
    }
    for (unsigned i=0;i<w->source_monster_count;i++) {
        const Theron_V1_SourceMonsterRecord *m=&w->source_monsters[i];
        if (m->dungeon_id==w->current_dungeon && m->level==w->current_level &&
            m->x==x && m->y==y) return false;
    }
    for (int i=0;i<w->creature_count;i++) {
        const Theron_V1_Creature *c=&w->creatures[i];
        if ((c->flags&THERON_CF_ACTIVE) && c->dungeon_id==w->current_dungeon &&
            c->level==w->current_level && c->x==x && c->y==y) return false;
    }
    if (!queue_party_pose_change_events(w,w->current_level,w->party.leader_x,
            w->party.leader_y,facing,1,w->current_level,x,y,facing,0)) return false;
    w->party.leader_x=fields.x_27ee; w->party.leader_y=fields.y_27ef;
    theron_v1_apply_post_move_effects(w);
    return true;
}

int theron_v1_move_party_original_command(Theron_V1_World *world,
                                           uint8_t command_type) {
    int facing;
    int result;
    if (!world || command_type < THERON_ORIGINAL_COMMAND_MOVE_FORWARD ||
        command_type > THERON_ORIGINAL_COMMAND_MOVE_LEFT)
        return THERON_MOVE_BLOCKED;
    facing = world->party.leader_dir & 3;
    result = theron_v1_move_party(
        world, (facing + command_type -
                THERON_ORIGINAL_COMMAND_MOVE_FORWARD) & 3);
    if (result != THERON_MOVE_TELEPORT &&
        !(result == THERON_MOVE_STAIRS &&
          theron_v1_source_level_requires_item_provenance(world)))
        world->party.leader_dir = (int8_t)facing;
    return result;
}

static int move_party_internal(Theron_V1_World *world, int direction) {
    if (!world) return THERON_MOVE_BLOCKED;
    int dir = normalize_dir(direction);
    const unsigned int party_direction =
        (unsigned int)(world->party.leader_dir & 3);
    int nx = world->party.leader_x + g_theron_dir_dx[dir];
    int ny = world->party.leader_y + g_theron_dir_dy[dir];
    uint8_t tile = look_ahead(world, nx, ny);

    /* ── Walls / solid barriers ── */
    if (tile == THERON_SQUARE_WALL || tile == THERON_SQUARE_SECRET) {
        return THERON_MOVE_BLOCKED;
    }
    /* Match the read-only route above: unresolved authentic map families
     * cannot be entered until a Theron consumer establishes their behavior. */
    if (tile == THERON_SQUARE_TYPE7_UNRESOLVED) {
        return THERON_MOVE_BLOCKED;
    }
    /* Apply the original pit bypass before combat. The active real-pit
     * handler remains unresolved and must not mutate combat or party state. */
    if (tile == THERON_SQUARE_PIT &&
        theron_v1_source_level_needs_stat_consumer(world)) {
        if (!source_pit_is_bypassed(world, nx, ny))
            return THERON_MOVE_BLOCKED;
        tile = THERON_SQUARE_FLOOR;
    }

    /* ── Creature collision (combat) ── */
    {
        Theron_V1_Creature *cr =
            theron_v1_creature_at_in_dungeon(
                world, world->current_dungeon, world->current_level, nx, ny);
        if (cr && (cr->flags & THERON_CF_ACTIVE)) {
            int killed = theron_v1_champion_attack(world,
                                                   world->party.active_slot,
                                                   cr->id);
            theron_v1_apply_post_move_effects(world);
            if (killed > 0) {
                /* Creature died — party steps onto the vacated square. */
                world->party.leader_x = nx;
                world->party.leader_y = ny;
                world->party.leader_dir = dir;
                return THERON_MOVE_OK;
            }
            return THERON_MOVE_BLOCKED;
        }
    }

    /* ── Door squares ── */
    if (tile == THERON_SQUARE_DOOR) {
        /* Doors block movement unless already open or quarter-open.
         * Block if locked or fully closed. */
        Theron_V1_Object *d = theron_v1_control_object_at(
            world, world->current_level, nx, ny, THERON_OBJTYPE_DOOR);
        /* T900 separates the door-use command from the movement route:
         * stepping onto a closed/locked door does not implicitly consume a
         * key or mutate the object.  The explicit door_open route owns that
         * state transition. */
        if (!d || d->type != THERON_OBJTYPE_DOOR ||
            !theron_v1_door_state_is_passable(d->state)) {
            return THERON_MOVE_BLOCKED;
        }
        tile = THERON_SQUARE_FLOOR; /* treat an already-open door as floor */
    }

    /* ── Special squares: teleporter ── */
    if (tile == THERON_SQUARE_TELEPORTER) {
        Theron_V1_Object *teleporter = theron_v1_control_object_at(
            world, world->current_level, nx, ny,
            THERON_OBJTYPE_TELEPORTER);
        /* An authenticated Track 02 pad with the source OPEN attribute
         * clear is ordinary passable floor. Pads excluding the party are
         * also passable without teleporting the party. */
        if (teleporter &&
            (teleporter->flags & THERON_OBJ_F_TRACK02_COORD_LINK) &&
            (teleporter->state == 0u ||
             !source_coordinate_teleporter_moves_party(teleporter))) {
            tile = THERON_SQUARE_FLOOR;
        } else {
            const int previous_level = world->current_level;
            const int previous_x = world->party.leader_x;
            const int previous_y = world->party.leader_y;
            const int previous_facing = world->party.leader_dir;
            const int previous_transition_pending = world->transition_pending;
            const int previous_transition_type = world->transition_type;
            const int previous_target_level = world->transition_target_level;
            const int previous_spawn_x = world->transition_spawn_x;
            const int previous_spawn_y = world->transition_spawn_y;

            /* The original C27A-C2D8 path commits the coordinate-linked
             * destination and re-tests its arrival tile; see the authentic
             * Track 02 witness in
             * docs/source-lock/theron-disassembly/
             * theron-runtime-spawn-capture.md:466-477. */
            if (theron_v1_teleporter_resolve(world, nx, ny) < 0)
                return THERON_MOVE_BLOCKED;

            /* Resolving is only preparation. Publish the loaded destination
             * and arrival pose together; restore caller-visible state if the
             * queued handoff cannot be committed. */
            if (!world->transition_pending ||
                world->transition_type != THERON_TRANSITION_TELEPORTER ||
                theron_v1_transition_execute(world) < 0) {
                world->current_level = previous_level;
                world->party.leader_x = previous_x;
                world->party.leader_y = previous_y;
                world->party.leader_dir = (int8_t)previous_facing;
                world->transition_pending = previous_transition_pending;
                world->transition_type = previous_transition_type;
                world->transition_target_level = previous_target_level;
                world->transition_spawn_x = previous_spawn_x;
                world->transition_spawn_y = previous_spawn_y;
                return THERON_MOVE_BLOCKED;
            }
            theron_v1_apply_post_move_effects(world);
            return THERON_MOVE_TELEPORT;
        }
    }

    /* ── Special squares: pit ── */
    if (tile == THERON_SQUARE_PIT) {
        bool fell = theron_v1_pit_check_and_trigger(world, nx, ny);
        if (fell) {
            theron_v1_apply_post_move_effects(world);
            return THERON_MOVE_PIT_FALL;
        }
        /* Fixture-only pit routes remain available to source-less probes. */
    }

    /* ── Special squares: stairs ── */
    if (tile == THERON_SQUARE_STAIRS_UP || tile == THERON_SQUARE_STAIRS_DOWN ||
        tile == THERON_SQUARE_STAIRS_UNRESOLVED) {
        if (theron_v1_source_level_requires_item_provenance(world)) {
            Theron_V1_SourceStairExit exit;
            Theron_V1_Creature previous[THERON_MAX_CREATURES_PER_LEVEL];
            int previous_level = world->current_level;
            int previous_count = world->creature_count;
            unsigned int queued = world->source_actuator_event_count;
            if (!source_stair_plain_exit(world, nx, ny, &exit))
                return THERON_MOVE_BLOCKED;
            if (!queue_party_pose_change_events(world,
                    previous_level, world->party.leader_x, world->party.leader_y,
                    party_direction, 1, exit.position.level, exit.position.x,
                    exit.position.y, (unsigned int)exit.facing, 0))
                return THERON_MOVE_BLOCKED;
            memcpy(previous, world->creatures, sizeof(previous));
            world->current_level = exit.position.level;
            if (previous_level != exit.position.level &&
                theron_v1_world_spawn_level_creatures(world) < 0) {
                world->current_level = previous_level;
                world->creature_count = previous_count;
                memcpy(world->creatures, previous, sizeof(previous));
                while (world->source_actuator_event_count > queued) {
                    --world->source_actuator_event_count;
                    memset(&world->source_actuator_events[world->source_actuator_event_count],
                           0, sizeof(world->source_actuator_events[0]));
                }
                return THERON_MOVE_BLOCKED;
            }
            world->party.leader_x = exit.position.x;
            world->party.leader_y = exit.position.y;
            world->party.leader_dir = (int8_t)exit.facing;
            if (previous_level != exit.position.level)
                theron_v1_world_init_generators(world);
            theron_v1_world_runtime_media_invalidate_cache(world);
            theron_v1_apply_post_move_effects(world);
            return THERON_MOVE_STAIRS;
        }
        /* Teleporter-style result: queue transition but don't move */
        if (theron_v1_check_transition(world, nx, ny) == 0)
            return THERON_MOVE_BLOCKED;
        /* MOVESENS.C F0267 reaches the entered stair square's F0276 pass
         * before CLIKMENU.C F0366 hands the party to F0364.  A cross-map
         * destination is deferred and does not run a second add pass here. */
        if (!queue_party_pose_change_events(
                world,
                world->current_level, world->party.leader_x,
                world->party.leader_y, party_direction, 1,
                world->current_level, nx, ny, party_direction, 0)) {
            world->transition_pending = 0;
            return THERON_MOVE_BLOCKED;
        }
        if (theron_v1_transition_execute(world) < 0)
            return THERON_MOVE_BLOCKED;
        theron_v1_apply_post_move_effects(world);
        return THERON_MOVE_STAIRS;
    }

    /* ── Special squares: exit ── */
    if (tile == THERON_SQUARE_EXIT) {
        if (!world->dungeon_complete ||
            theron_v1_check_transition(world, nx, ny) == 0 ||
            theron_v1_transition_execute(world) < 0)
            return THERON_MOVE_BLOCKED;
        theron_v1_apply_post_move_effects(world);
        return THERON_MOVE_EXIT;
    }

    /* ── Normal floor move ── */
    if (!queue_party_pose_change_events(
            world,
            world->current_level, world->party.leader_x,
            world->party.leader_y, party_direction, 1,
            world->current_level, nx, ny, party_direction, 0))
        return THERON_MOVE_BLOCKED;
    world->party.leader_x = nx;
    world->party.leader_y = ny;
    world->party.leader_dir = dir;

    /* Handle alarm square immediately */
    if (tile == THERON_SQUARE_ALARM) {
        theron_v1_alarm_trigger(world, nx, ny);
    }
    /* Handle trigger square */
    if (tile == THERON_SQUARE_TRIGGER) {
        theron_v1_trigger_activate(world, nx, ny);
    }
    /* Handle pool — water/food recovery */
    if (tile == THERON_SQUARE_POOL) {
        theron_v1_pool_use(world, nx, ny);
    }

    /* Handle altar-of-vi (TQ-specific resurrection square) */
    /* TQ altar squares are stored in the object map, not a tile type.
     * When a dead party member steps onto an altar square, T900 kicks in. */
    {
        Theron_V1_Object *o = theron_v1_object_at_in_dungeon(
                                world, world->current_dungeon,
                                world->current_level, nx, ny);
        if (o && o->type == THERON_OBJTYPE_ALTAR_VI) {
            theron_v1_altar_of_vi_resurrect(world, nx, ny);
        }
    }

    /* Handle decoded sound-trigger objects (one-shot or ambient). */
    {
        Theron_V1_Object *o = theron_v1_object_at_in_dungeon(
                                world, world->current_dungeon,
                                world->current_level, nx, ny);
        if (o && o->type == THERON_OBJTYPE_SOUND) {
            theron_v1_play_sound((Theron_SoundID)o->quantity);
        }
    }

    /* Per-move stat updates: stamina drain, poison, food/water */
    theron_v1_apply_post_move_effects(world);

    return THERON_MOVE_OK;
}

int theron_v1_turn_party(Theron_V1_World *world, int turn) {
    if (!world) return -1;
    int old_direction = world->party.leader_dir;
    int new_direction = ((old_direction + turn) % THERON_DIR_COUNT +
                         THERON_DIR_COUNT) % THERON_DIR_COUNT;
    if (!queue_party_pose_change_events(
            world, world->current_level, world->party.leader_x,
            world->party.leader_y, (unsigned int)old_direction, 1,
            world->current_level, world->party.leader_x,
            world->party.leader_y, (unsigned int)new_direction, 1))
        return -1;
    world->party.leader_dir = new_direction;
    return 0;
}

int theron_v1_turn_party_original_command(Theron_V1_World *world,
                                           uint8_t command_type) {
    if (command_type == THERON_ORIGINAL_COMMAND_TURN_LEFT)
        return theron_v1_turn_party(world, -1);
    if (command_type == THERON_ORIGINAL_COMMAND_TURN_RIGHT)
        return theron_v1_turn_party(world, 1);
    return -1;
}

/* ══════════════════════════════════════════════════════════════════════
 * Door interactions
 * ══════════════════════════════════════════════════════════════════════ */

int theron_v1_door_open(Theron_V1_World *world, int x, int y) {
    if (!world) return -1;
    Theron_V1_Object *d = theron_v1_control_object_at(
        world, world->current_level, x, y, THERON_OBJTYPE_DOOR);
    if (!d) return -1;
    if (theron_v1_door_state_is_passable(d->state)) return 0;
    /* Track 02 proves the door occurrence and its static record fields, but
     * not the T900 button/actuator consumer which changes runtime state.
     * Keep real doors closed instead of applying the host fixture's instant
     * open transition to authentic dungeon data. */
    if (theron_v1_is_unresolved_source_door(world, d)) return -1;
    if (d->state == THERON_DOOR_STATE_LOCKED)
        d->flags |= THERON_DOOR_F_LOCKED;
    if (d->flags & THERON_DOOR_F_BROKEN) return -1;

    if (d->flags & THERON_DOOR_F_LOCKED) {
        if (theron_v1_source_level_requires_item_provenance(world)) {
            /* The legacy THERON_ITEM_KEY value is a host compatibility ID,
             * not the authenticated Track 02 object identity.  Until the
             * original T900 key/object consumer is captured, never let it
             * unlock a real source-bound door. */
            return -1;
        }
        Theron_V1_Champion *champion =
            theron_v1_party_getChampion(&world->party,
                                        world->party.active_slot);
        int has_key = 0;
        if (champion) {
            for (int i = 0; i < THERON_INVENTORY_SLOTS; ++i) {
                if (champion->inventory[i] == THERON_ITEM_KEY) {
                    has_key = 1;
                    break;
                }
            }
        }
        /* T900's locked-door path requires the active champion's key
         * inventory; do not silently unlock a real level object. */
        if (!has_key) return -1;
        d->flags &= ~THERON_DOOR_F_LOCKED;
    }
    d->state = THERON_DOOR_STATE_OPEN;
    theron_v1_play_sound(THERON_SOUND_DOOR_OPEN);
    return 0;
}

int theron_v1_door_close(Theron_V1_World *world, int x, int y) {
    if (!world) return -1;
    Theron_V1_Object *d = theron_v1_control_object_at(
        world, world->current_level, x, y, THERON_OBJTYPE_DOOR);
    if (!d) return -1;
    if (d->state == THERON_DOOR_STATE_DESTROYED) return -1;
    if (theron_v1_is_unresolved_source_door(world, d)) return -1;
    d->state = THERON_DOOR_STATE_CLOSED;
    theron_v1_play_sound(THERON_SOUND_DOOR_CLOSE);
    return 0;
}

int theron_v1_door_is_open(const Theron_V1_World *world, int x, int y) {
    if (!world) return 0;
    const Theron_V1_Object *d = theron_v1_control_object_at(
        (Theron_V1_World *)world, world->current_level, x, y,
        THERON_OBJTYPE_DOOR);
    if (!d) return 0;
    return theron_v1_door_state_is_passable(d->state);
}

int theron_v1_door_is_locked(const Theron_V1_World *world, int x, int y) {
    if (!world) return 0;
    const Theron_V1_Object *d = theron_v1_control_object_at(
        (Theron_V1_World *)world, world->current_level, x, y,
        THERON_OBJTYPE_DOOR);
    if (!d) return 0;
    return d->state == THERON_DOOR_STATE_LOCKED ||
           (d->flags & THERON_DOOR_F_LOCKED) != 0;
}

int theron_v1_door_unlock_with_key(Theron_V1_World *world,
                                      int x, int y, int key_item) {
    if (!world) return -1;
    if (key_item != THERON_ITEM_KEY) return -1;
    if (theron_v1_source_level_requires_item_provenance(world)) return -1;
    Theron_V1_Object *d = theron_v1_control_object_at(
        world, world->current_level, x, y, THERON_OBJTYPE_DOOR);
    if (!d) return -1;
    d->flags &= ~THERON_DOOR_F_LOCKED;
    return theron_v1_door_open(world, x, y);
}

/* Source-less fixture pit behavior retained for probes. The DM1/CSB
 * ReDMCSB movement reference in docs/source-lock/movement_features.md is not
 * evidence for Theron's pit gate; authenticated Track 02 pits return blocked
 * before reaching this fixture path. */

bool theron_v1_pit_check_and_trigger(Theron_V1_World *world,
                                      int x, int y) {
    if (!world) return false;
    uint8_t tile = theron_v1_world_get_square(world, x, y);
    if (tile != THERON_SQUARE_PIT) return false;
    if (theron_v1_source_level_needs_stat_consumer(world))
        return false;

    /* TQ pits always have OPEN bit set in the grid attribute byte.
     * For Phase 5, treat any PIT tile as active (no anti-pit flags in TQ grid). */
    if (!(world->party.levitating)) {
        /* Party falls: wound the leader's legs, drain stamina */
        Theron_V1_Champion *c =
            &world->party.champions[world->party.active_slot];
        if (c->alive) {
            /* 20 HP self-damage (pit fall) — matches ReDMCSB F0128 chain */
            int dmg = 20;
            if (c->wounds & THERON_WOUND_LEGS) dmg += 10;
            c->health -= dmg;
            if (c->health <= 0) {
                c->health = 0;
                c->alive  = 0;
                theron_v1_champion_die(world, world->party.active_slot);
            }
            /* Stamina penalty for fall */
            if (c->stamina >= 5) c->stamina -= 5;
        }
        world->party.leader_x = x;
        world->party.leader_y = y;
        theron_v1_play_sound(THERON_SOUND_PIT_FALL);
        return true;
    }
    return false;
}

/* ══════════════════════════════════════════════════════════════════════
 * Track 02 coordinate-teleporter chain
 *
 * The JP $C23B-$C2D5 route tests the tile and decodes the coordinate link.
 * The candidate $C328-$C446 return path retests arrivals through $C23B
 * unless $A6 marks a self-link. Live MPR mapping remains unconfirmed.
 * See the coordinate-teleporter source lock. The iteration limit is a host
 * fail-closed guard, not a claim about an original iteration cap.
 * ══════════════════════════════════════════════════════════════════════ */

int theron_v1_teleporter_resolve(Theron_V1_World *world, int x, int y) {
    if (!world) return -1;
    int iteration = 0;
    int cx = x, cy = y;
    int current_level = world->current_level;
    int party_facing = world->party.leader_dir & 3;

    while (iteration < THERON_TELEPORTER_CHAIN_MAX) {
        Theron_V1_Object *o = theron_v1_control_object_at(
            world, current_level, cx, cy, THERON_OBJTYPE_TELEPORTER);
        if (!o) break;
        /* The JP $C27A-$C2D5 coordinate path consumes the packed
         * destination directly. See the coordinate-teleporter source lock.
         * Never reinterpret an
         * authenticated Track 02 coordinate word as a legacy object ID. */
        if (theron_v1_source_level_requires_item_provenance_at(
                world, world->current_dungeon, current_level) &&
            !(o->flags & THERON_OBJ_F_TRACK02_COORD_LINK))
            return -1;
        if ((o->flags & THERON_OBJ_F_TRACK02_COORD_LINK) && o->state == 0u)
            return -1;
        if ((o->flags & THERON_OBJ_F_TRACK02_COORD_LINK) &&
            !source_coordinate_teleporter_moves_party(o))
            return -1;

        /* Find the teleporter's target */
        int link_id = o->linked_id;
        int target_level = current_level;
        int target_x = 0;
        int target_y = 0;
        if (o->flags & THERON_OBJ_F_TRACK02_COORD_LINK) {
            /* Track 02 movement preserves the absolute flag across the
             * rotation decode (PHP/PLP), adds the old facing for relative
             * rotation, and masks it to two bits before setting facing.
             * Apply each traversed pad in order, committing only on arrival.
             * JP Track 02 instruction bytes at the coordinate route:
             * 20 A9 53 08 20 B0 53 28 D0 05 18 65 3F 29 03 20 DD 45.
             */
            party_facing = (o->flags & (1u << 8))
                ? (o->quantity & 3)
                : ((party_facing + o->quantity) & 3);
            target_x = link_id & 0x1F;
            target_y = (link_id >> 5) & 0x1F;
            target_level = (link_id >> 10) & 0x3F;
            /* JP $C27A-$C2D5 decodes the destination and copies x/y
             * through TII $20B4,$2040,$0002 at $C2AF. The host then
             * checks the destination tile for a further coordinate link.
             * The candidate $C293/$C328 self-link path exits after rotation. */
            int dungeon_slot = world->current_dungeon - 1;
            Theron_V1_Level *destination = NULL;
            Theron_V1_Object *target_teleporter = NULL;
            if (dungeon_slot < 0 || dungeon_slot >= THERON_DUNGEON_COUNT ||
                target_level < 0 ||
                target_level >= THERON_MAX_LEVELS_PER_DUNGEON ||
                !world->level_loaded[dungeon_slot][target_level])
                return -1;
            destination = &world->levels[dungeon_slot][target_level];
            if (target_x < 0 || target_x >= destination->width ||
                target_y < 0 || target_y >= destination->height ||
                destination->squares[target_y][target_x] ==
                    THERON_SQUARE_WALL)
                return -1;

            if (destination->squares[target_y][target_x] ==
                THERON_SQUARE_TELEPORTER) {
                target_teleporter = theron_v1_control_object_at(
                    world, target_level, target_x, target_y,
                    THERON_OBJTYPE_TELEPORTER);
                /* A teleporter map byte without its source record is an
                 * incomplete bank.  Do not infer a destination. */
                if (!target_teleporter ||
                    !(target_teleporter->flags &
                      THERON_OBJ_F_TRACK02_COORD_LINK))
                    return -1;
                if (!(target_level == current_level && target_x == cx &&
                      target_y == cy) &&
                    target_teleporter->state != 0u &&
                    source_coordinate_teleporter_moves_party(
                        target_teleporter)) {
                    cx = target_x;
                    cy = target_y;
                    current_level = target_level;
                    iteration++;
                    continue;
                }
                /* The JP $C24C open-bit test distinguishes closed pads.
                 * The host treats a closed arrival pad as a terminal. */
            }

            world->transition_spawn_x = target_x;
            world->transition_spawn_y = target_y;
            world->transition_pending = 1;
            world->transition_type = THERON_TRANSITION_TELEPORTER;
            world->transition_target_level = target_level;
            world->party.leader_x = target_x;
            world->party.leader_y = target_y;
            world->party.leader_dir = (int8_t)party_facing;
            /* The JP coordinate decode is recorded in the coordinate-
             * teleporter source lock. Event/sample ownership remains open;
             * do not map this transition to a generic host sample. */
            return 0;
        }
        Theron_V1_Object *target = NULL;
        for (int i = 0; i < world->object_count; i++) {
            if (world->objects[i].dungeon_id == world->current_dungeon &&
                world->objects[i].id == link_id) {
                target = &world->objects[i];
                break;
            }
        }
        if (!target) {
            /* A non-Track-02 object link without an endpoint is incomplete.
             * Keep the fixture/object-id route fail-closed. */
            return -1;
        }
        if (target->type == THERON_OBJTYPE_TELEPORTER) {
            cx = target->x;
            cy = target->y;
            current_level = target_level;
            iteration++;
            continue; /* chain continues */
        }
        /* Non-teleporter target: settle here */
        world->transition_spawn_x = target->x;
        world->transition_spawn_y = target->y;
        world->transition_pending = 1;
        world->transition_type = THERON_TRANSITION_TELEPORTER;
        world->transition_target_level = target_level;
        world->party.leader_x = target->x;
        world->party.leader_y = target->y;
        /* The compatibility object-ID route has no authenticated sound
         * event/sample mapping; keep it behind the same production gate. */
        return 0;
    }

    /* A cycle or chain-limit hit has no authenticated terminal destination.
     * Leave transition and party state untouched until a real target record
     * is available. */
    return -1;
}

/* ══════════════════════════════════════════════════════════════════════
 * Altar of Vi resurrection
 *
 * TQ-specific: altar squares placed in dungeon 3 (Abyss of Flames) and
 * dungeon 6 (Castle of Fate). When a dead champion (health == 0,
 * alive == 0) steps onto an altar square, they are resurrected for a
 * gold cost. This code does not implement or assert cross-dungeon save
 * persistence; the authentic Backup RAM restore boundary is documented
 * separately in the DMS-SG.001 source lock.
 *
 * Source: THQUEST.ASM T900 altar processing.
 *
 * Cost: 500 gold per resurrection. No anti-magic field blocking in TQ.
 * ══════════════════════════════════════════════════════════════════════ */

int theron_v1_altar_of_vi_resurrect(Theron_V1_World *world,
                                     int altar_x, int altar_y) {
    if (!world) return -1;
    if (theron_v1_source_level_needs_stat_consumer(world)) {
        /* The cost/HP/wound mutation below is a legacy fixture rule until
         * the source T900 altar consumer is joined to the real object row. */
        return -1;
    }
    Theron_V1_Object *altar = theron_v1_object_at_in_dungeon(
        world, world->current_dungeon, world->current_level,
        altar_x, altar_y);
    if (!altar || altar->type != THERON_OBJTYPE_ALTAR_VI) return -1;
    if (altar->state == THERON_OBJ_F_DESTROYED) return -1;

    int cost_per_champion = 500;
    int total_cost = 0;
    int revived_count = 0;

    /* Check for dead champions */
    for (int i = 0; i < world->party.champion_count &&
                        i < THERON_MAX_CHAMPIONS; i++) {
        Theron_V1_Champion *c = &world->party.champions[i];
        if (!c->alive && c->health == 0) {
            total_cost += cost_per_champion;
        }
    }

    if (total_cost == 0) return -1; /* no dead champions */
    if ((int)world->party.gold < total_cost) return -1; /* not enough gold */

    world->party.gold -= (uint32_t)total_cost;

    int revived_slot = -1;

    /* Revive all dead champions */
    for (int i = 0; i < world->party.champion_count &&
                        i < THERON_MAX_CHAMPIONS; i++) {
        Theron_V1_Champion *c = &world->party.champions[i];
        if (!c->alive && c->health == 0) {
            c->health = c->max_health >> 1; /* half max HP on resurrection */
            if (c->health < 1) c->health = 1;
            c->alive = 1;
            c->wounds &= ~(THERON_WOUND_HEAD | THERON_WOUND_BODY |
                           THERON_WOUND_ARMS | THERON_WOUND_LEGS);
            if (revived_slot < 0) revived_slot = i;
            revived_count++;
        }
    }

    if (revived_count > 0) {
        altar->state = THERON_OBJ_F_USED;
        theron_v1_play_sound(THERON_SOUND_ALTAR_USE);
    }
    return revived_slot; /* return first revived slot, or -1 if none */
}

/* ══════════════════════════════════════════════════════════════════════
 * Per-move stat updates
 *
 * Called after every successful party move (or blocked move).
 * Source: THQUEST.ASM T700 — per-tick stat processing (HP, poison, food/water)
 *
 * Per move:
 *   - Stamina drain: 1 per step on normal floor
 *   - Food drain: 1 per 20 ticks
 *   - Water drain: 1 per 15 ticks
 *   - Poison processing: if wounded + poisoned, 1 HP/tick + end poison
 *   - Wound effects: leg wounds reduce max_load (handled at equip time)
 * ══════════════════════════════════════════════════════════════════════ */

static int theron_v1_source_level_needs_stat_consumer(const Theron_V1_World *world) {
    if (!world) return 0;
    if (world->current_dungeon < 1 || world->current_dungeon > THERON_DUNGEON_COUNT ||
        world->current_level < 0 || world->current_level >= THERON_MAX_LEVELS_PER_DUNGEON) {
        return 0;
    }

    const Theron_V1_Level *level =
        &world->levels[world->current_dungeon - 1][world->current_level];
    return world->level_loaded[world->current_dungeon - 1][world->current_level] &&
           level->source_header_verified;
}

void theron_v1_apply_post_move_effects(Theron_V1_World *world) {
    if (!world) return;

    /*
     * The current T700 reconstruction is still a host-side fixture model:
     * its food/water cadence and poison lifetime are not connected to the
     * PCE bank-switched stat-consumer routine.  Never mutate a real captured
     * level with that model.  This keeps source-authenticated play fail-closed
     * until the original consumer is recovered; fixture probes retain the
     * legacy model so they can continue to exercise the surrounding routes.
     *
     * Source: THQUEST.ASM T700; consumer destination remains unresolved.
     */
    if (theron_v1_source_level_needs_stat_consumer(world)) {
        /* A real move still advances the source world clock.  The previous
         * early return skipped T700's tick orchestrator altogether, so a
         * verified Track 02 level could move without timers (or any later
         * source-bound consumer) seeing a tick.  Keep the unresolved stat
         * fields untouched, but dispatch the common world tick. */
        theron_v1_world_tick(world);
        return;
    }

    world->world_tick++;

    for (int i = 0; i < world->party.champion_count &&
                        i < THERON_MAX_CHAMPIONS; i++) {
        Theron_V1_Champion *c = &world->party.champions[i];
        if (!c->alive) continue;

        /* Stamina drain */
        if (c->stamina > 0) {
            c->stamina--;
            if (c->stamina <= 0) {
                c->stamina = 0;
                /* Stamina exhausted: no HP drain in TQ; just can't move fast */
            }
        }

        /* HP from wounds (1 HP / world tick when wounded) */
        if (c->wounds != 0) {
            c->health--;
            if (c->health <= 0) {
                c->health = 0;
                c->alive  = 0;
                theron_v1_champion_die(world, i);
                continue;
            }
        }

        /* Food drain */
        c->food--;
        if (c->food <= 0) {
            c->food = 0;
            c->health--;
            if (c->health <= 0) {
                c->health = 0;
                c->alive  = 0;
                theron_v1_champion_die(world, i);
                continue;
            }
        }

        /* Water drain */
        c->water--;
        if (c->water <= 0) {
            c->water = 0;
            c->health--;
            if (c->health <= 0) {
                c->health = 0;
                c->alive  = 0;
                theron_v1_champion_die(world, i);
                continue;
            }
        }

        /* Poison processing — TQ uses dungeon poison squares (PIT tile) */
        if (c->attributes & THERON_ATTR_POISONED) {
            c->health--;
            if (c->health <= 0) {
                c->health = 0;
                c->alive  = 0;
                theron_v1_champion_die(world, i);
                continue;
            }
            /* TQ: poison ends after 30 ticks (matching DM1) */
            c->attributes &= ~THERON_ATTR_POISONED;
        }
    }

    /* World tick timers */
    theron_v1_tick_timers(world);
    /* Creature AI tick */
    theron_v1_creature_ai_tick(world);
}

/* ══════════════════════════════════════════════════════════════════════
 * Pool / recovery square
 * ══════════════════════════════════════════════════════════════════════ */

int theron_v1_pool_use(Theron_V1_World *world, int x, int y) {
    if (!world) return -1;
    if (theron_v1_source_level_needs_stat_consumer(world)) {
        /* Pool recovery mutates the same T700 fields as hunger and poison;
         * do not let the fixture's max-stamina shortcut run on real data. */
        return -1;
    }
    Theron_V1_Object *p = theron_v1_object_at_in_dungeon(
        world, world->current_dungeon, world->current_level, x, y);
    if (!p || p->type != THERON_OBJTYPE_POOL) return -1;

    for (int i = 0; i < world->party.champion_count &&
                        i < THERON_MAX_CHAMPIONS; i++) {
        Theron_V1_Champion *c = &world->party.champions[i];
        if (!c->alive) continue;
        c->water = c->max_stamina;  /* restore water/stamina */
        c->food  = c->max_stamina;  /* restore food */
        c->stamina = c->max_stamina;
        if (c->attributes & THERON_ATTR_POISONED) {
            c->attributes &= ~THERON_ATTR_POISONED;
        }
        c->wounds = 0; /* clear wounds */
    }
    p->state = THERON_OBJ_F_USED;
    theron_v1_play_sound(THERON_SOUND_POOL_USE);
    return 0;
}

/* ══════════════════════════════════════════════════════════════════════
 * Alarm trigger
 * ══════════════════════════════════════════════════════════════════════ */

int theron_v1_alarm_trigger(Theron_V1_World *world, int x, int y) {
    if (!world) return -1;
    /* THQUEST.ASM T500's source generator consumer is not authenticated.
     * Never apply the fixture spawner mutation to a real Track 02 level. */
    if (theron_v1_source_level_needs_stat_consumer(world)) return -1;
    Theron_V1_Object *a = theron_v1_object_at_in_dungeon(
        world, world->current_dungeon, world->current_level, x, y);
    if (!a || a->type != THERON_OBJTYPE_ALARM) return -1;

    /* Activate every creature spawner on the current level.  Source:
     * THQUEST.ASM T500 alarm wave trigger.  The real creature/object-tail
     * spawn table is not decoded from Track 02 yet, so do not fabricate a
     * Goblin or any other creature here; leave materialization fail-closed. */
    for (int i = 0; i < world->object_count; i++) {
        Theron_V1_Object *o = &world->objects[i];
        if (o->dungeon_id == world->current_dungeon &&
            o->level == world->current_level &&
            o->type == THERON_OBJTYPE_CREATURE_SPAWNER) {
            o->flags |= THERON_OBJ_F_ACTIVATED;
        }
    }
    theron_v1_play_sound(THERON_SOUND_ALARM_TRIG);
    return 0;
}

/* ══════════════════════════════════════════════════════════════════════
 * Trigger / event square
 * ══════════════════════════════════════════════════════════════════════ */

int theron_v1_trigger_activate(Theron_V1_World *world, int x, int y) {
    if (!world) return -1;
    /* The source actuator/linked-object consumer remains capture-gated.
     * Fixture trigger semantics must not mutate authenticated source state. */
    if (theron_v1_source_level_needs_stat_consumer(world)) return -1;
    Theron_V1_Object *t = theron_v1_object_at_in_dungeon(
        world, world->current_dungeon, world->current_level, x, y);
    if (!t || t->type != THERON_OBJTYPE_TRIGGER) return -1;

    /* Activate linked objects */
    int link = t->linked_id;
    for (int i = 0; i < world->object_count; i++) {
        if (world->objects[i].dungeon_id == world->current_dungeon &&
            world->objects[i].id == link) {
            world->objects[i].flags |= THERON_OBJ_F_ACTIVATED;
        }
    }
    t->flags |= THERON_OBJ_F_ACTIVATED;
    return 0;
}

/* ── Source evidence ─────────────────────────────────────────────── */

const char *theron_v1_mechanics_source_evidence(void) {
    return "THQUEST.ASM T520/T560/T600/T700/T800/T900  "
           "+ tqr_v1_phase2_data_formats_H2339.md  "
           "+ Theron Track 02 movement source lock "
           "(JP C23B-C2D5; theron-jp-coordinate-teleporter-scope-20261216.md)";
}
