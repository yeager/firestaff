#include "csb_v22_scene_things_pc34.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "dm1_v1_projectile_explosion_render_pc34_compat.h"

#include <math.h>
#include <string.h>

static int is_wall_square(const CSB_V22_SnapshotCell *cell)
{
    return cell->square_type == 0 ||
        (cell->square_type == 6 && !(cell->raw_square & 4));
}

int csb_v22_scene_projectile_object_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime,
    CSB_V1_RuntimeObjectOverlayInfo *out_object)
{
    CSB_V1_RuntimeObjectOverlayInfo object;
    const uint8_t *record;
    int type, size;
    /* ReDMCSB DUNGEON.C F0142 resolves the associated C05..C0B
     * record. C05 can select a weapon projectile aspect instead of an
     * object aspect. Only a zero M066 ordinal uses G0209 object art. */
    if (!projectile || !runtime || !runtime->dungeon_handle || !out_object ||
        projectile->type != 14 ||
        projectile->projectile_slot == 0xfffeu ||
        projectile->projectile_slot == 0xffffu) return 0;
    record = csb_v1_dungeon_get_thing_record(runtime->dungeon_handle,
        projectile->projectile_slot, &type, NULL, &size);
    if (!record || size < 4 || type < 5 || type > 10 ||
        (type == 9 && (size < 8 || ((record[4] >> 1) & 3u) != 0)) ||
        !csb_v1_runtime_object_overlay_info(runtime,
            projectile->projectile_slot, &object) ||
        object.thing_type != type ||
        object.subtype_index < 0 || object.icon_index < 0) return 0;
    if (type == 5) {
        DM1_WeaponInfo weapon;
        if (!dm1_weapon_info_pc34(object.subtype_index, &weapon) ||
            ((weapon.attributes >> 8) & 0x1f) != 0) return 0;
    }
    *out_object = object;
    return 1;
}

/* ReDMCSB DUNVIEW.C G2026 supplies the source view lane for each
 * F0115 square. The same lanes determine the lightning and weapon flips. */
static const int8_t projectile_view_lane[CSB_V22_SCENE_SNAPSHOT_CELLS] = {
    0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2,
    0, -1, 1, -2, 2, 0, -1, 1
};

int csb_v22_scene_weapon_projectile_image_lane_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int party_direction,
    int view_lane,
    int *out_graphic, int *out_flip_flags)
{
    CSB_V1_RuntimeObjectOverlayInfo object;
    DM1_WeaponInfo weapon;
    int direction, ordinal, graphic, flags;
    if (!projectile || !runtime || !runtime->dungeon_handle ||
        projectile->type != 14 || view_lane < -2 || view_lane > 2 ||
        projectile->cell > 3 ||
        party_direction < 0 || party_direction > 3 ||
        !out_graphic || !out_flip_flags ||
        !csb_v1_runtime_object_overlay_info(runtime,
            projectile->projectile_slot, &object) ||
        object.thing_type != 5 || object.subtype_index < 0 ||
        !dm1_weapon_info_pc34(object.subtype_index, &weapon) ||
        !csb_v22_scene_projectile_direction_pc34(
            projectile, runtime, &direction)) return 0;
    /* F0142 negates the nonzero M066 ordinal. F0115 converts it
     * to a zero-based G0210 aspect and selects the native orientation. */
    ordinal = (weapon.attributes >> 8) & 0x1f;
    if (ordinal < 1 || ordinal > DM1_PROJECTILE_ASPECT_COUNT ||
        !dm1_v1_projectile_orientation_pc34(ordinal - 1,
            (direction - party_direction + 4) & 3,
            (projectile->cell - party_direction + 4) & 3,
            view_lane,
            projectile->map_x, projectile->map_y, &graphic, &flags))
        return 0;
    *out_graphic = graphic;
    *out_flip_flags = flags;
    return 1;
}

int csb_v22_scene_weapon_projectile_image_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int party_direction,
    int *out_graphic, int *out_flip_flags)
{
    if (!projectile || projectile->view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS)
        return 0;
    return csb_v22_scene_weapon_projectile_image_lane_pc34(projectile,
        runtime, party_direction, projectile_view_lane[projectile->view_square],
        out_graphic, out_flip_flags);
}

int csb_v22_scene_things_filter_wall_groups_pc34(
    const CSB_V22_SceneSnapshot *snapshot,
    const CSB_V22_SceneThings *input,
    CSB_V22_SceneThings *output)
{
    CSB_V22_SceneThings candidate;
    int item;
    if (!snapshot || !input || !output || input->count < 0 ||
        input->count > CSB_V22_SCENE_MAX_THINGS) return 0;
    memset(&candidate, 0, sizeof(candidate));
    for (item = 0; item < input->count; ++item) {
        const CSB_V22_SceneThing *thing = &input->items[item];
        if (thing->view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS) return 0;
        /* ReDMCSB DUNVIEW.C F0115:5190-5191 breaks after the wall
         * alcove object pass, before creature drawing at 5204-5209. */
        if (thing->type == 4 &&
            is_wall_square(&snapshot->cells[thing->view_square])) continue;
        candidate.items[candidate.count++] = *thing;
    }
    *output = candidate;
    return 1;
}

int csb_v22_scene_things_frame_supported_pc34(
    const CSB_V22_SceneSnapshot *snapshot,
    const CSB_V22_SceneThings *things)
{
    int item;
    if (!snapshot || !things || things->count < 0 ||
        things->count > CSB_V22_SCENE_MAX_THINGS) return 0;
    for (item = 0; item < things->count; ++item) {
        int square = things->items[item].view_square;
        if (square < 0 || square >= CSB_V22_SCENE_SNAPSHOT_CELLS)
            return 0;
        /* ReDMCSB DUNVIEW.C F0116:6426-6437 returns on an ordinary
         * wall; F0107 may instead admit an alcove and call F0115. The
         * square byte alone does not distinguish those cases. */
        /* ReDMCSB DUNGEON.C F0172:2651-2670 also resolves a closed
         * fake wall (type 6 without bit 2) to a wall. */
        if (is_wall_square(&snapshot->cells[square])) return 0;
    }
    return 1;
}

/* Decode one F0162/F0159 chain into source candidates. */
static int collect_thing_chain(const CSB_V1_DungeonData *dungeon,
    int level, int party_x, int party_y, const CSB_V22_SnapshotCell *cell,
    int square, int maximum_links, CSB_V22_SceneThing *items, int capacity,
    int *count, int *cell_indices, int wide_index)
{
    uint16_t thing;
    int visited = 0;
    /* ReDMCSB DUNGEON.C F0172:2623-2624 sets FIRST_THING to
     * ENDOFLIST for a closed fake wall off both party axes. Its
     * wall ornament branch must still run for aligned squares. */
    if (cell->square_type == 6 && !(cell->raw_square & 4) &&
        party_x != cell->map_x &&
        party_y != cell->map_y) return 1;
    thing = csb_v1_dungeon_f0162_get_square_first_object_pc34(
        dungeon, level, cell->map_x, cell->map_y);
    /* ReDMCSB DUNGEON.C F0162:1748-1760 obtains an empty list when
     * F0161 has no square outside the map. A near-edge viewport still
     * samples those coordinates; they contain no drawable Things. */
    if (cell->map_x < 0 || cell->map_y < 0) return 1;
    while (thing != 0xfffeu) {
        const uint8_t *record;
        uint16_t next;
        int record_size, type;
        CSB_V22_SceneThing *item;
        if (thing == 0xffffu || ++visited > maximum_links ||
            *count >= capacity)
            return 0;
        record = csb_v1_dungeon_get_thing_record(
            dungeon, thing, &type, NULL, &record_size);
        if (!record || record_size < 2 || type < 4 || type > 15)
            return 0;
        item = &items[(*count)++];
        item->handle = thing;
        item->type = (uint8_t)type;
        item->cell = (uint8_t)(thing >> 14);
        item->object_subtype = 0xffu;
        item->projectile_slot = 0xffffu;
        item->explosion_type = 0xffu;
        if (type == 5 || type == 6 || type == 10) {
            unsigned subtype, maximum;
            /* ReDMCSB DEFS.H WEAPON/ARMOUR/JUNK:1381-1400,
             * 1417-1433,1499-1515 keeps F31 Type in the low
             * seven bits of the record word at +2. */
            if (record_size < 4) return 0;
            subtype = (unsigned)record[2] & 0x7fu;
            maximum = type == 5 ? 45u : type == 6 ? 57u : 52u;
            if (subtype > maximum) return 0;
            item->object_subtype = (uint8_t)subtype;
        }
        if (type == 7) item->object_subtype = 0;
        if (type == 8) {
            unsigned subtype;
            /* ReDMCSB DUNGEON.C F0141:1157-1159 reads POTION.Type;
             * DEFS.H:1454-1466 packs it in bits 8..14 of word +2
             * for F31E/F31J. */
            if (record_size < 4) return 0;
            subtype = (unsigned)record[3] & 0x7fu;
            if (subtype > 20u) return 0;
            item->object_subtype = (uint8_t)subtype;
        }
        if (type == 9) {
            unsigned subtype;
            /* ReDMCSB DEFS.H CONTAINER:1482-1497 stores Type
             * in bits 1..2 of word +4 for F31E/F31J. */
            if (record_size < 8) return 0;
            subtype = ((unsigned)record[4] >> 1) & 3u;
            if (subtype != 0u) return 0;
            item->object_subtype = 0;
        }
        if (type == 14) {
            /* ReDMCSB DEFS.H PROJECTILE:1529-1535 keeps the raw
             * associated THING (including pseudo-explosion values),
             * energy, attack and event index in F31 record order. */
            if (record_size < 8) return 0;
            item->projectile_slot = (uint16_t)record[2] |
                ((uint16_t)record[3] << 8);
            item->projectile_kinetic_energy = record[4];
            item->projectile_attack = record[5];
            item->projectile_event_index = (uint16_t)record[6] |
                ((uint16_t)record[7] << 8);
        }
        if (type == 15) {
            /* ReDMCSB DEFS.H EXPLOSION:1537-1543 packs F31 Type
             * and Centered into the first byte after Next. */
            if (record_size < 4) return 0;
            item->explosion_type = record[2] & 0x7fu;
            item->explosion_centered = record[2] >> 7;
            item->explosion_attack = record[3];
        }
        item->creature_type =
            (uint8_t)(type == 4 && record_size >= 5 ? record[4] : 0xffu);
        if (type == 4) {
            uint16_t group_word;
            if (record_size < 16) return 0;
            /* ReDMCSB DEFS.H GROUP:1310-1336: packed Cells byte and
             * Behavior/Count/Direction word on an inactive map. */
            group_word = (uint16_t)record[14] |
                         ((uint16_t)record[15] << 8);
            item->creature_count =
                (uint8_t)(((group_word >> 5) & 3u) + 1u);
            item->group_cells = record[5];
            item->group_direction =
                (uint8_t)((group_word >> 8) & 3u);
        }
        item->view_square = (uint8_t)square;
        if (cell_indices) cell_indices[*count - 1] = wide_index;
        item->map_x = cell->map_x;
        item->map_y = cell->map_y;
        item->depth = cell->local.depth;
        item->lateral = cell->local.lateral;
        next = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, thing);
        if (next != 0xfffeu &&
            !csb_v1_dungeon_get_thing_record(dungeon, next, NULL,
                                              NULL, NULL)) return 0;
        thing = next;
    }
    return 1;
}

int csb_v22_scene_things_collect_pc34(
    const CSB_V1_DungeonData *dungeon,
    const CSB_V22_SceneSnapshot *snapshot,
    CSB_V22_SceneThings *output)
{
    CSB_V22_SceneThings candidate;
    int maximum_links = 0;
    if (!dungeon || dungeon->square_bytes != 1 || !snapshot || !output ||
        snapshot->level < 0 || snapshot->level >= dungeon->level_count)
        return 0;
    for (int type = 0; type < 16; ++type) {
        if (dungeon->thing_type_counts[type] < 0 ||
            maximum_links > 32767 - dungeon->thing_type_counts[type])
            return 0;
        maximum_links += dungeon->thing_type_counts[type];
    }
    memset(&candidate, 0, sizeof(candidate));
    for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        if (!collect_thing_chain(dungeon, snapshot->level, snapshot->party_x,
                snapshot->party_y, &snapshot->cells[square], square,
                maximum_links, candidate.items, CSB_V22_SCENE_MAX_THINGS,
                &candidate.count, NULL, -1)) return 0;
    }
    *output = candidate;
    return 1;
}

int csb_v22_wide_things_collect_pc34(
    const CSB_V1_DungeonData *dungeon, const CSB_V22_WideCells *cells,
    const CSB_V22_SceneSnapshot *snapshot, CSB_V22_WideThings *output)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    CSB_V22_WideThings candidate;
    uint8_t seen[0x4000] = {0};
    int source_ids[CSB_V22_WIDE_MAX_CELLS];
    int maximum_links = 0;
    if (!dungeon || dungeon->square_bytes != 1 || !cells || !snapshot || !output ||
        cells->count < 0 || cells->count > CSB_V22_WIDE_MAX_CELLS ||
        snapshot->level < 0 || snapshot->level >= dungeon->level_count ||
        snapshot->party_x < 0 || snapshot->party_x > 31 ||
        snapshot->party_y < 0 || snapshot->party_y > 31 ||
        snapshot->party_direction < 0 || snapshot->party_direction > 3) return 0;
    for (int type = 0; type < 16; ++type) {
        if (dungeon->thing_type_counts[type] < 0 ||
            maximum_links > 32767 - dungeon->thing_type_counts[type]) return 0;
        maximum_links += dungeon->thing_type_counts[type];
    }
    for (int i = 0; i < cells->count; ++i) {
        const CSB_V22_WideCell *cell = &cells->cells[i];
        int dir = snapshot->party_direction, right = (dir + 1) & 3;
        CSB_V22_SceneCell local;
        if (cell->depth < 0 || cell->depth > CSB_V22_WIDE_MAX_DEPTH ||
            cell->lateral < -16 || cell->lateral > 16 ||
            cell->map_x != snapshot->party_x + cell->depth * dx[dir] +
                           cell->lateral * dx[right] ||
            cell->map_y != snapshot->party_y + cell->depth * dy[dir] +
                           cell->lateral * dy[right] ||
            !csb_v22_wide_same_square(csb_v1_dungeon_f0151_get_square_pc34(
                dungeon, snapshot->level, cell->map_x, cell->map_y),
                cell->raw_square)) return 0;
        for (int j = 0; j < i; ++j)
            if (cells->cells[j].depth == cell->depth &&
                cells->cells[j].lateral == cell->lateral) return 0;
        /* F0162 skips non-drawable records and returns ENDOFLIST on a
         * malformed prefix. Validate the entire F0161 chain first so a
         * broken or shared link cannot silently disappear from the view. */
        if (csb_v1_dungeon_get_raw_square(dungeon, snapshot->level,
                cell->map_x, cell->map_y) >= 0 && (cell->raw_square & 0x10)) {
            int first = csb_v1_dungeon_get_first_thing(
                dungeon, snapshot->level, cell->map_x, cell->map_y);
            int visited = 0;
            if (first < 0 || first > 0xffff) return 0;
            uint16_t thing = (uint16_t)first;
            while (thing != 0xfffeu) {
                unsigned identity = thing & 0x3fffu;
                if (thing == 0xffffu || ++visited > maximum_links ||
                    seen[identity] || !csb_v1_dungeon_get_thing_record(
                        dungeon, thing, NULL, NULL, NULL)) return 0;
                seen[identity] = 1;
                thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, thing);
            }
        }
        source_ids[i] = -1;
        for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
            if (!csb_v22_scene_cell_from_pc34_view_square(square, &local)) return 0;
            if (local.depth == cell->depth && local.lateral == cell->lateral) {
                source_ids[i] = square;
                break;
            }
        }
    }
    memset(&candidate, 0, sizeof(candidate));
    /* Preserve F31 source view order before appending Modern-only cells. */
    for (int pass = 0; pass <= CSB_V22_SCENE_SNAPSHOT_CELLS; ++pass) {
        for (int i = 0; i < cells->count; ++i) {
            const CSB_V22_WideCell *wide = &cells->cells[i];
            CSB_V22_SnapshotCell cell = {0};
            if (pass < CSB_V22_SCENE_SNAPSHOT_CELLS ? source_ids[i] != pass :
                source_ids[i] >= 0) continue;
            cell.local.depth = wide->depth;
            cell.local.lateral = wide->lateral;
            cell.map_x = wide->map_x;
            cell.map_y = wide->map_y;
            cell.raw_square = wide->raw_square;
            cell.square_type = wide->raw_square >> 5;
            if (!collect_thing_chain(dungeon, snapshot->level, snapshot->party_x,
                    snapshot->party_y, &cell, source_ids[i] < 0
                        ? CSB_V22_NO_SOURCE_VIEW_SQUARE : source_ids[i],
                    maximum_links, candidate.items, CSB_V22_WIDE_MAX_THINGS,
                    &candidate.count, candidate.cell_indices, i)) return 0;
        }
    }
    *output = candidate;
    return 1;
}

/* Returns the new item on its cell, or NULL when the view does not hold it. */
static CSB_V22_SceneThing *add_live(const CSB_V1_RuntimeProfile *runtime,
    const CSB_V22_WideCells *cells, CSB_V22_WideThings *things,
    int type, int slot, int level, int x, int y, int cell, int in_alcove)
{
    CSB_V22_SceneThing *item;
    int at = -1;
    if (level != runtime->current_level || things->count >= CSB_V22_WIDE_MAX_THINGS)
        return NULL;
    for (int i = 0; i < cells->count && at < 0; ++i)
        if (cells->cells[i].map_x == x && cells->cells[i].map_y == y) at = i;
    /* F0172 gives a closed false wall no list. */
    if (at < 0 || (!in_alcove && (cells->cells[at].raw_square >> 5) == 0) ||
        ((cells->cells[at].raw_square >> 5) == 6 && !(cells->cells[at].raw_square & 4)))
        return NULL;
    item = &things->items[things->count];
    memset(item, 0, sizeof(*item));
    item->handle = (uint16_t)((cell & 3) << 14 | type << 10 | slot);
    item->type = (uint8_t)type;
    item->cell = (uint8_t)(cell & 3);
    item->object_subtype = item->explosion_type = item->creature_type = 0xffu;
    item->projectile_slot = item->projectile_event_index = 0xffffu;
    item->map_x = x;
    item->map_y = y;
    item->depth = cells->cells[at].depth;
    item->lateral = cells->cells[at].lateral;
    item->view_square = CSB_V22_NO_SOURCE_VIEW_SQUARE;
    for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        CSB_V22_SceneCell local;
        if (csb_v22_scene_cell_from_pc34_view_square(square, &local) &&
            local.depth == item->depth && local.lateral == item->lateral) {
            item->view_square = (uint8_t)square;
            break;
        }
    }
    things->cell_indices[things->count] = at;
    return item;
}

void csb_v22_wide_things_add_live(
    const CSB_V1_RuntimeProfile *runtime, const CSB_V22_WideCells *cells,
    CSB_V22_WideThings *things)
{
    const int listed = things->count;
    for (int i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
        const struct ProjectileInstance_Compat *p = &runtime->projectiles.entries[i];
        CSB_V22_SceneThing *item;
        uint16_t slot;
        int known = 0;
        if (p->slotIndex < 0 || !p->reserved3) continue;
        slot = p->projectileCategory == PROJECTILE_CATEGORY_MAGICAL
            ? (uint16_t)(0xff00u | (unsigned)p->projectileSubtype)
            : (uint16_t)p->reserved1;
        /* F0142 knows only these looks. Anything else has no picture. */
        if (slot >= 0xff80u ? slot > 0xff87u || slot == 0xff85u
                : ((slot >> 10) & 15u) < 5u || ((slot >> 10) & 15u) > 10u) continue;
        /* A C14 of a loaded game keeps its place in the list. */
        for (int j = 0; j < listed && !known; ++j)
            known = things->items[j].type == 14 && things->items[j].map_x == p->mapX &&
                things->items[j].map_y == p->mapY &&
                ((things->items[j].handle & 0x3ff) == i ||
                 (things->items[j].projectile_slot == slot &&
                  things->items[j].cell == (p->cell & 3)));
        if (known || !(item = add_live(runtime, cells, things, 14, i,
                p->mapIndex, p->mapX, p->mapY, p->cell, 0))) continue;
        item->projectile_slot = slot;
        item->projectile_kinetic_energy = (uint8_t)p->kineticEnergy;
        item->projectile_attack = (uint8_t)p->attack;
        item->live_direction = (uint8_t)(1 + (p->direction & 3));
        ++things->count;
    }
    for (int i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
        const struct ExplosionInstance_Compat *e = &runtime->explosions.entries[i];
        CSB_V22_SceneThing *item;
        int known = 0;
        if (e->slotIndex < 0 || !e->reserved0) continue;
        for (int j = 0; j < listed && !known; ++j)
            known = things->items[j].type == 15 && things->items[j].map_x == e->mapX &&
                things->items[j].map_y == e->mapY &&
                things->items[j].explosion_type == (e->explosionType & 0x7f);
        if (known || !(item = add_live(runtime, cells, things, 15, i,
                e->mapIndex, e->mapX, e->mapY, e->centered ? 0 : e->cell,
                /* A rebirth lies in the Altar of Vi. */
                e->explosionType == 100 || e->explosionType == 101))) continue;
        item->explosion_type = (uint8_t)(e->explosionType & 0x7f);
        item->explosion_centered = !!e->centered;
        item->explosion_attack = (uint8_t)e->attack;
        ++things->count;
    }
}

int csb_v22_scene_things_resolve_active_groups_pc34(
    const CSB_V1_RuntimeProfile *runtime,
    const CSB_V22_SceneThings *input,
    CSB_V22_SceneThings *output)
{
    CSB_V22_SceneThings candidate;
    int item_index;
    if (!runtime || !input || !output || input->count < 0 ||
        input->count > CSB_V22_SCENE_MAX_THINGS ||
        runtime->active_group_state_count > CSB_V1_RUNTIME_ACTIVE_GROUP_CAP)
        return 0;
    candidate = *input;
    /* ReDMCSB DUNVIEW.C F0115:5220-5224 and 5244-5257 obtain Cells,
     * Directions and Aspect through GROUP.ActiveGroupIndex for the current
     * map. The Firestaff runtime owns the equivalent live table. */
    for (item_index = 0; item_index < candidate.count; ++item_index) {
        CSB_V22_SceneThing *item = &candidate.items[item_index];
        int slot, found = -1;
        if (item->type != 4) continue;
        /* Places can be free in between, so the count is not the end. */
        for (slot = 0; slot < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++slot) {
            const CSB_V1_RuntimeActiveGroupState *group =
                &runtime->active_group_state[slot];
            if (!group->valid ||
                (group->group_thing & 0x3fffu) !=
                    (item->handle & 0x3fffu) ||
                group->map_index != runtime->current_level ||
                group->map_x != item->map_x ||
                group->map_y != item->map_y) continue;
            if (found >= 0) return 0;
            found = slot;
        }
        if (found < 0) return 0;
        {
            const CSB_V1_RuntimeActiveGroupState *group =
                &runtime->active_group_state[found];
            item->active_group_resolved = 1u;
            item->active_cells = group->cells;
            item->active_directions = group->directions;
            memcpy(item->active_aspects, group->aspect,
                   sizeof(item->active_aspects));
        }
    }
    *output = candidate;
    return 1;
}

static int position_for_cell(const CSB_V22_SceneThing *thing,
                             int party_direction, int cell,
                             float *out_x, float *out_z)
{
    static const float cell_dx[4] = {-0.25f, 0.25f, 0.25f, -0.25f};
    static const float cell_dy[4] = {-0.25f, -0.25f, 0.25f, 0.25f};
    static const int forward_x[4] = {0, 1, 0, -1};
    static const int forward_y[4] = {-1, 0, 1, 0};
    int right;
    float dx, dy;
    if (!thing || !out_x || !out_z || cell < 0 || cell > 4 ||
        party_direction < 0 || party_direction > 3) return 0;
    /* ReDMCSB DEFS.H:445-448 numbers NW, NE, SE, SW; M050:1369 packs
     * each creature's cell in two bits. GROUP.C F0176:69-105 reads live
     * ActiveGroup.Cells, with 0xff reserved for a centered singleton. */
    if (cell == 4) {
        dx = dy = 0.0f;
    } else {
        dx = cell_dx[cell];
        dy = cell_dy[cell];
    }
    right = (party_direction + 1) & 3;
    *out_x = (float)thing->lateral +
        dx * forward_x[right] + dy * forward_y[right];
    *out_z = -(float)thing->depth -
        dx * forward_x[party_direction] -
        dy * forward_y[party_direction];
    return 1;
}

int csb_v22_scene_explosion_position_pc34(
    const CSB_V22_SceneThing *explosion, int party_direction,
    int *out_visible, float *out_x, float *out_z)
{
    /* ReDMCSB DUNVIEW.C G2028:373 maps F31 view squares to the
     * explosion zone rows used by F0115:6099-6117. An unlisted row
     * has no C15 source image in that pass. */
    static const int8_t zone_row[CSB_V22_SCENE_SNAPSHOT_CELLS] = {
        11, -1, -1, 8, 9, 10, 5, 6, 7, -1, -1,
        0, 1, 2, 3, 4, -1, -1, -1
    };
    if (!explosion || explosion->type != 15 || explosion->cell > 3 ||
        explosion->explosion_centered > 1 ||
        explosion->view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS ||
        !out_visible || !out_x || !out_z) return 0;
    *out_visible = zone_row[explosion->view_square] >= 0;
    return position_for_cell(explosion, party_direction,
                             explosion->explosion_centered ? 4 :
                             explosion->cell, out_x, out_z);
}

int csb_v22_scene_explosion_scale_pc34(const CSB_V22_SceneThing *explosion)
{
    /* DUNVIEW.C G2027/G0216 and F0115:6129, followed by F0114's
     * even-scale clamp. D0C uses a separate pattern path. */
    static const int base_by_depth[] = {32, 32, 21, 14, 9};
    unsigned square, depth, strength;
    int scale;
    if (!explosion || explosion->type != 15 ||
        explosion->view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS) return 0;
    square = explosion->view_square;
    depth = square <= 2u ? 0u : square <= 5u ? 1u :
            square <= 10u ? 2u : square <= 15u ? 3u : 4u;
    strength = (unsigned)explosion->explosion_attack + 1u;
    if (strength < 48u) strength = 48u;
    scale = ((int)strength * base_by_depth[depth] >> 8) & ~1;
    if (scale < 4) scale = 4;
    if (scale > 32) scale = 32;
    return scale;
}

int csb_v22_scene_projectile_position_pc34(
    const CSB_V22_SceneThing *projectile, int party_direction,
    int *out_visible, float *out_x, float *out_z)
{
    /* ReDMCSB DUNVIEW.C G2028:373 marks F31's source-visible squares.
     * F0115:5668-5686 excludes front cells at depth 3 and back cells
     * at depth 0; F0115:4830 maps the source absolute cell to the view
     * cell. The world position remains V2.2's quarter-square model. */
    static const int8_t zone_row[CSB_V22_SCENE_SNAPSHOT_CELLS] = {
        11, -1, -1, 8, 9, 10, 5, 6, 7, -1, -1,
        0, 1, 2, 3, 4, -1, -1, -1
    };
    int view_cell;
    if (!projectile || projectile->type != 14 || projectile->cell > 3 ||
        projectile->view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS ||
        party_direction < 0 || party_direction > 3 ||
        !out_visible || !out_x || !out_z) return 0;
    view_cell = (projectile->cell - party_direction + 4) & 3;
    *out_visible = zone_row[projectile->view_square] >= 0 &&
        !(projectile->view_square == 0 && view_cell >= 2) &&
        !(projectile->view_square >= 11 && view_cell <= 1);
    return position_for_cell(projectile, party_direction,
                             projectile->cell, out_x, out_z);
}

int csb_v22_scene_projectile_direction_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int *out_direction)
{
    const struct DM1_EventQueue_V1 *queue;
    const struct DM1_Event_V1 *event;
    unsigned index, queued;
    unsigned event_slot, event_x, event_y, event_direction;
    int found = 0;
    if (projectile && projectile->type == 14 && out_direction &&
        projectile->live_direction) {
        *out_direction = (projectile->live_direction - 1) & 3;
        return 1;
    }
    if (!projectile || projectile->type != 14 || !runtime ||
        !out_direction || projectile->projectile_event_index == 0xffffu ||
        projectile->map_x < 0 || projectile->map_x > 31 ||
        projectile->map_y < 0 || projectile->map_y > 31 ||
        runtime->current_level < 0 || runtime->current_level > 255)
        return 0;
    queue = &runtime->timeline_queue;
    index = projectile->projectile_event_index;
    if (queue->eventCount < 1 || queue->eventCount > DM1_EVENT_MAX_COUNT ||
        queue->firstUnusedIndex < 1 ||
        queue->firstUnusedIndex > DM1_EVENT_MAX_COUNT ||
        index >= (unsigned)queue->firstUnusedIndex) return 0;
    for (queued = 0; queued < (unsigned)queue->eventCount; ++queued)
        if (queue->timeline[queued] == index) {
            if (found) return 0;
            found = 1;
        }
    if (!found) return 0;
    event = &queue->events[index];
    /* ReDMCSB DEFS.H EVENT:880-920 overlays B.Location with B.Slot
     * and packs C.Projectile as MapX:5, MapY:5, Direction:2,
     * StepEnergy:4. DUNVIEW.C F0115:5741 reads the direction through
     * C14.EventIndex. Require the exact queued C48/C49, source Slot,
     * map and location before exposing the two direction bits. */
    event_slot = (unsigned)event->b_mapX |
        ((unsigned)event->b_mapY << 8);
    event_x = event->c_cell & 31u;
    event_y = ((unsigned)event->c_cell >> 5) |
        (((unsigned)event->c_effect & 3u) << 3);
    event_direction = ((unsigned)event->c_effect >> 2) & 3u;
    if ((event->type != DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
         event->type != DM1_EVENT_MOVE_PROJECTILE) ||
        event_slot != projectile->handle ||
        (event->map_time >> 24) != (unsigned)runtime->current_level ||
        event_x != (unsigned)projectile->map_x ||
        event_y != (unsigned)projectile->map_y)
        return 0;
    *out_direction = (int)event_direction;
    return 1;
}

int csb_v22_scene_lightning_image_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int party_direction,
    int *out_image_delta, int *out_flip_horizontal)
{
    /* ReDMCSB DUNVIEW.C G2026:371 supplies F31 view lanes;
     * G0210:1511-1527 makes lightning aspect 3 type 2 with SIDE.
     * F0115:5741-5809 selects its second native image when movement
     * orientation differs from the viewing direction and mirrors the
     * side image by travel direction or lane/view-cell position. */
    int direction, view_cell, transverse, flip;
    if (!projectile || projectile->type != 14 ||
        projectile->projectile_slot != 0xff82u ||
        projectile->view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS ||
        party_direction < 0 || party_direction > 3 ||
        !out_image_delta || !out_flip_horizontal ||
        !csb_v22_scene_projectile_direction_pc34(
            projectile, runtime, &direction)) return 0;
    view_cell = (projectile->cell - party_direction + 4) & 3;
    transverse = ((direction ^ party_direction) & 1) != 0;
    flip = transverse ? ((party_direction + 1) & 3) == direction :
        !(projectile_view_lane[projectile->view_square] >= 1 ||
          (projectile_view_lane[projectile->view_square] == 0 &&
           (view_cell == 1 || view_cell == 2)));
    *out_image_delta = transverse;
    *out_flip_horizontal = flip;
    return 1;
}

int csb_v22_scene_creature_position_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, float *out_x, float *out_z)
{
    int cell;
    if (!group || group->type != 4 || !group->active_group_resolved ||
        group->creature_count < 1 || group->creature_count > 4 ||
        creature_index < 0 || creature_index >= group->creature_count)
        return 0;
    cell = group->active_cells == 0xffu ? 4 :
        (group->active_cells >> (creature_index * 2)) & 3;
    if (cell == 4 && group->creature_count != 1) return 0;
    if (!position_for_cell(group, party_direction, cell, out_x, out_z)) return 0;
    /* ReDMCSB DUNGEON.C:709 marks C15 half-square. GROUP.C F0176:86-99
     * pairs cells by group direction. DUNVIEW.C F0115:5244-5284 keeps
     * the occupied column for front/rear views and row for side views. */
    if (group->creature_type == 15 && cell != 4) {
        if ((group->active_directions ^ party_direction) & 1)
            *out_x = (float)group->lateral;
        else
            *out_z = -(float)group->depth;
    }
    return 1;
}

static int fit_footprint(float *vertices, int count, float width, float depth,
                         int shrink_only)
{
    float min_x, max_x, min_z, max_z;
    if (!vertices || count <= 0) return 0;
    min_x = max_x = vertices[0];
    min_z = max_z = vertices[2];
    for (int i = 1; i < count; ++i) {
        const float *v = vertices + (size_t)i * 8;
        if (v[0] < min_x) min_x = v[0];
        if (v[0] > max_x) max_x = v[0];
        if (v[2] < min_z) min_z = v[2];
        if (v[2] > max_z) max_z = v[2];
    }
    if (max_x <= min_x || max_z <= min_z) return 0;

    /* Leave 0.01 square on each edge of the occupied area. The shared
     * template is already rotated and has its F31 pose height. */
    const float mid_x = (min_x + max_x) * 0.5f;
    const float mid_z = (min_z + max_z) * 0.5f;
    float sx = width / (max_x - min_x);
    float sz = depth / (max_z - min_z);
    /* C16 already fits in depth except during its club strike. */
    if (shrink_only) {
        sx = fminf(1.0f, sx);
        sz = fminf(1.0f, sz);
    }
    for (int i = 0; i < count; ++i) {
        float *v = vertices + (size_t)i * 8;
        const float nx = v[5] / sx, ny = v[6], nz = v[7] / sz;
        const float length = sqrtf(nx * nx + ny * ny + nz * nz);
        if (!(length > 0.0f)) return 0;
        v[0] = (v[0] - mid_x) * sx;
        v[2] = (v[2] - mid_z) * sz;
        v[5] = nx / length;
        v[6] = ny / length;
        v[7] = nz / length;
    }
    return 1;
}

int csb_v22_scene_fit_worm_template(float *vertices, int count, int delta)
{
    if (delta < 0 || delta > 3) return 0;
    return fit_footprint(vertices, count, delta & 1 ? 0.98f : 0.48f,
                         delta & 1 ? 0.48f : 0.98f, 0);
}

int csb_v22_scene_fit_quarter_copy(float *vertices, int count)
{
    return fit_footprint(vertices, count, 0.48f, 0.48f, 1);
}

static int cell_in_f0115_order(int view_square, int view_cell)
{
    if (view_square == 0) return view_cell == 0 || view_cell == 1;
    if (view_square == 1) return view_cell == 1;
    if (view_square == 2) return view_cell == 0;
    if (view_square == 4) return view_cell == 1 || view_cell == 2;
    if (view_square == 5) return view_cell == 0 || view_cell == 3;
    if (view_square >= 16 && view_square <= 18) return view_cell == 0;
    return 1;
}

static int f31_floor_object_position(
    const CSB_V22_SceneThing *object, int party_direction,
    int *out_visible, float *out_x, float *out_z);

int csb_v22_scene_scroll_position_pc34(
    const CSB_V22_SceneThing *scroll, int party_direction,
    int *out_visible, float *out_x, float *out_z)
{
    return scroll && scroll->type == 7 &&
        f31_floor_object_position(scroll, party_direction, out_visible,
                                  out_x, out_z);
}

static int f31_floor_object_position(
    const CSB_V22_SceneThing *object, int party_direction,
    int *out_visible, float *out_x, float *out_z)
{
    static const int8_t object_zone_row[19] = {
        11, -1, -1, 8, 9, 10, 5, 6, 7, -1, -1,
        0, 1, 2, 3, 4, -1, -1, -1
    };
    int view_cell, depth;
    if (!object || object->view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS ||
        object->cell > 3 || party_direction < 0 || party_direction > 3 ||
        !out_visible || !out_x || !out_z) return 0;
    /* ReDMCSB DUNVIEW.C G2027/G2028:372-373, F0115:4806-4812 and
     * 4923: F31 floor objects need a source zone row, rear cells only
     * at D3, and front cells only at D0. */
    view_cell = ((int)object->cell - party_direction + 4) & 3;
    depth = object->view_square <= 2 ? 0 :
        object->view_square <= 5 ? 1 :
        object->view_square <= 10 ? 2 : 3;
    *out_visible = object_zone_row[object->view_square] >= 0 &&
        (depth != 3 || view_cell > 1) &&
        (depth != 0 || view_cell < 2);
    return position_for_cell(object, party_direction, object->cell,
                             out_x, out_z);
}

int csb_v22_scene_potion_position_pc34(
    const CSB_V22_SceneThing *potion, int party_direction,
    int *out_visible, float *out_x, float *out_z)
{
    return potion && potion->type == 8 && potion->object_subtype <= 20 &&
        f31_floor_object_position(potion, party_direction, out_visible,
                                  out_x, out_z);
}

int csb_v22_scene_chest_position_pc34(
    const CSB_V22_SceneThing *chest, int party_direction,
    int *out_visible, int *out_mirror, float *out_x, float *out_z)
{
    return chest && chest->type == 9 && chest->object_subtype == 0 &&
        csb_v22_scene_floor_object_position_pc34(
            chest, party_direction, 498, out_visible, out_mirror,
            out_x, out_z);
}

int csb_v22_scene_floor_object_position_pc34(
    const CSB_V22_SceneThing *object, int party_direction,
    int native_graphic, int *out_visible, int *out_mirror,
    float *out_x, float *out_z)
{
    static const int8_t lane[19] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2,
        0, -1, 1, -2, 2, 0, -1, 1
    };
    int view_cell;
    if (!object || object->type < 5 || object->type > 10 ||
        native_graphic < 498 || native_graphic > 583 ||
        !out_mirror || !f31_floor_object_position(
            object, party_direction, out_visible, out_x, out_z)) return 0;
    /* ReDMCSB DUNVIEW.C G0209:1424-1510 marks native items 498,
     * 562 and 578 FLIP_ON_RIGHT. G2026:371 and F0115:4995-4998
     * flip them on the right lane or center lane's right cells. */
    view_cell = ((int)object->cell - party_direction + 4) & 3;
    *out_mirror = (native_graphic == 498 || native_graphic == 562 ||
                   native_graphic == 578) &&
        (lane[object->view_square] >= 1 ||
         (lane[object->view_square] == 0 &&
          (view_cell == 1 || view_cell == 2)));
    return 1;
}

int csb_v22_scene_floor_pile_shift_pc34(
    int view_square, int absolute_cell, int party_direction,
    int pile_ordinal, int *out_shift_x, int *out_shift_y)
{
    static const uint8_t indices[16][2] = {
        {2,5}, {0,6}, {5,7}, {3,0},
        {7,1}, {1,2}, {6,3}, {3,3},
        {5,5}, {2,6}, {7,7}, {1,0},
        {3,1}, {6,2}, {1,3}, {5,3}
    };
    static const int8_t shift_sets[3][8] = {
        {0,1,2,3,0,-3,-2,-1},
        {0,1,1,2,0,-2,-1,-1},
        {0,1,1,1,0,-1,-1,-1}
    };
    static const int8_t object_zone_row[19] = {
        11, -1, -1, 8, 9, 10, 5, 6, 7, -1, -1,
        0, 1, 2, 3, 4, -1, -1, -1
    };
    int view_cell, depth, shift_set, index;
    if (view_square < 0 || view_square >= CSB_V22_SCENE_SNAPSHOT_CELLS ||
        object_zone_row[view_square] < 0 || absolute_cell < 0 ||
        absolute_cell > 3 || party_direction < 0 || party_direction > 3 ||
        pile_ordinal < 0 || pile_ordinal >= CSB_V22_SCENE_MAX_THINGS ||
        !out_shift_x || !out_shift_y) return 0;
    /* ReDMCSB DUNVIEW.C G0217:1573-1590/G0223:1825-1835 and
     * F0115:4833-4835,5001-5030,5073-5088 advance a separate
     * 16-entry shift cycle for each absolute floor cell. */
    view_cell = (absolute_cell - party_direction + 4) & 3;
    depth = view_square <= 2 ? 0 : view_square <= 5 ? 1 :
        view_square <= 10 ? 2 : 3;
    shift_set = depth == 0 || (depth == 1 && view_cell >= 2) ? 0 :
        depth == 1 || (depth == 2 && view_cell >= 2) ? 1 : 2;
    index = (((absolute_cell & 1) << 3) + pile_ordinal) & 15;
    *out_shift_x = shift_sets[shift_set][indices[index][0]];
    *out_shift_y = shift_sets[shift_set][indices[index][1]];
    return 1;
}

int csb_v22_scene_creature_in_f0115_order_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, int *out_visible)
{
    int cell, view_cell, visible = 1;
    if (!group || !out_visible || group->type != 4 ||
        (group->creature_type != 10 && group->creature_type != 7 &&
         group->creature_type != 6 && group->creature_type != 8 &&
         group->creature_type != 12 && group->creature_type != 9 &&
         group->creature_type != 11 && group->creature_type != 13 &&
         group->creature_type != 14 && group->creature_type != 15 &&
         group->creature_type != 16 && group->creature_type != 17 &&
         group->creature_type != 18 && group->creature_type != 20 &&
         group->creature_type != 21 && group->creature_type != 22 &&
         group->creature_type != 23 && group->creature_type != 24 &&
         group->creature_type != 26 && group->creature_type != 0 &&
         group->creature_type != 1 && group->creature_type != 2 &&
         group->creature_type != 3 && group->creature_type != 4 &&
         group->creature_type != 5 && group->creature_type != 19 &&
         group->creature_type != 25) ||
        !group->active_group_resolved || group->creature_count < 1 ||
        group->creature_count > 4 || creature_index < 0 ||
        creature_index >= group->creature_count || party_direction < 0 ||
        party_direction > 3) return 0;
    if (group->active_cells != 0xffu) {
        /* ReDMCSB DUNVIEW.C F0115:4830 maps view cell to absolute cell
         * using party direction. F0125:8005/F0126:8115 admit one back
         * cell on D0L/D0R; F0127:8294 admits both back cells on D0C.
         * F0122:7536/F0123:7704 admit the right/left column on D1L/D1R;
         * F0128:8469-8477 admits only back-left in all D4 squares.
         * COMPILE.H M001:1039 subtracts one from each order nibble:
         * 0x0021 selects view cells 0/1, and 0x0001 selects cell 0.
         * DUNGEON.C G0243 gives Mummy and Rockpile quarter-square size. */
        cell = (group->active_cells >> (creature_index * 2)) & 3;
        view_cell = (cell - party_direction + 4) & 3;
        visible = cell_in_f0115_order(group->view_square, view_cell);
    }
    *out_visible = visible;
    return 1;
}
