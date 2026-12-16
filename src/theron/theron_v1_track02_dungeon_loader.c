#include "theron_v1_track02_dungeon_loader.h"
#include "theron_v1_track02_dungeon_map.h"
#include "theron_v1_track02_thing_data.h"
#include "theron_v1_track02_ground_ref.h"
#include "theron_v1_track02_actuator.h"
#include "theron_v1_track02_door.h"
#include "theron_v1_track02_item_id_map.h"
#include "theron_v1_track02_item_categories.h"
#include "theron_v1_track02_item_name_source.h"
#include "theron_v1_track02_retrieval_text_source.h"
#include "theron_v1_track02_campaign_mask_source.h"
#include "theron_v1_world.h"
#include "theron_v1_mechanics.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned int map;
    unsigned int x;
    unsigned int y;
} TilePosition;

static int build_gref_position_table(
    const Theron_DungeonData *dd,
    TilePosition *pos_table,
    unsigned int max_entries)
{
    unsigned int k = 0;
    for (unsigned int m = 0; m < dd->map_count; m++) {
        unsigned int w = dd->maps[m].header.x_dim;
        unsigned int h = dd->maps[m].header.y_dim;
        for (unsigned int x = 0; x < w; x++) {
            for (unsigned int y = 0; y < h; y++) {
                if (theron_tile_has_things(dd->maps[m].tiles[x][y])) {
                    if (k >= max_entries) return -1;
                    pos_table[k].map = m;
                    pos_table[k].x = x;
                    pos_table[k].y = y;
                    k++;
                }
            }
        }
    }
    return (int)k;
}

static uint16_t get_item_next_ref(const Theron_ThingData *td,
                                   unsigned int cat, unsigned int id) {
    if (cat >= 16 || id >= td->object_counts[cat]) return THERON_REF_NONE;
    size_t item_size = theron_item_bytes[cat];
    if (item_size < 2) return THERON_REF_NONE;
    const uint8_t *rec = &td->items[cat][id * item_size];
    return (uint16_t)rec[0] | ((uint16_t)rec[1] << 8);
}

static uint8_t tile_type_at(const Theron_DungeonData *dd,
                             unsigned int map, unsigned int x, unsigned int y) {
    if (map >= dd->map_count) return 0;
    return theron_tile_type(dd->maps[map].tiles[x][y]);
}

static int materialize_source_item(
    Theron_V1_Object *object,
    unsigned int category,
    unsigned int position,
    uint16_t source_ref,
    unsigned int source_index,
    const uint8_t *raw,
    size_t raw_size,
    const Theron_Track02ItemRecord *record,
    int property_table_verified,
    const Theron_Track02ItemNameSource *item_source,
    int *property_bound)
{
    if (!object || !raw || !record || raw_size > sizeof(object->source_raw) ||
        source_index > UINT16_MAX || position > UINT8_MAX)
        return 0;

    if (property_bound) *property_bound = 0;

    /* DMBUILDER6/src/dms.h:244-258 supplies the byte layouts.  The
     * category-to-host-kind mapping is only emitted for categories whose
     * object role is explicit in the source table; misc remains source-only
     * until its consumer is identified. */
    object->source_ref = source_ref;
    object->source_next_ref = record->next_ref;
    object->source_index = (uint16_t)source_index;
    object->source_category = (uint8_t)category;
    object->source_position = (uint8_t)position;
    object->source_raw_size = (uint8_t)raw_size;
    memcpy(object->source_raw, raw, raw_size);

    switch (category) {
    case THERON_CAT_WEAPON:
        object->type = THERON_OBJTYPE_WEAPON;
        object->item_index = record->value.weapon.type;
        object->source_item_type = record->value.weapon.type;
        object->source_keep = record->value.weapon.keep;
        object->source_cursed = record->value.weapon.cursed;
        object->source_poisoned = record->value.weapon.poisoned;
        object->source_broken = record->value.weapon.broken;
        object->quantity = record->value.weapon.charges;
        break;
    case THERON_CAT_CLOTHING:
        object->type = THERON_OBJTYPE_ARMOR;
        object->item_index = record->value.clothing.type;
        object->source_item_type = record->value.clothing.type;
        object->source_keep = record->value.clothing.keep;
        object->source_cursed = record->value.clothing.cursed;
        object->source_dump = record->value.clothing.dump;
        object->source_broken = record->value.clothing.broken;
        break;
    case THERON_CAT_SCROLL:
        object->type = THERON_OBJTYPE_SCROLL;
        object->item_index = record->value.scroll.type;
        object->source_item_type = record->value.scroll.type;
        object->source_closed = record->value.scroll.closed;
        object->source_text_ref = record->value.scroll.reftxt;
        break;
    case THERON_CAT_POTION:
        object->type = THERON_OBJTYPE_POTION;
        object->item_index = record->value.potion.type;
        object->source_item_type = record->value.potion.type;
        object->source_keep = record->value.potion.keep;
        object->source_power = record->value.potion.power;
        break;
    case THERON_CAT_MISC:
        /* Category 10 is a real carried-record family in DMBUILDER6.  The
         * type byte is an item-table index, but the original T900 consumer
         * that turns it into food/key/equipment semantics is not identified.
         * Keep the occurrence playable as a neutral source item instead of
         * inventing that consumer. */
        object->type = THERON_OBJTYPE_SOURCE_ITEM;
        object->item_index = record->value.misc.type;
        object->source_item_type = record->value.misc.type;
        object->source_keep = record->value.misc.keep;
        object->source_capacity = record->value.misc.capacity;
        object->quantity = 1;
        break;
    case THERON_CAT_CHEST:
        object->type = THERON_OBJTYPE_CHEST;
        object->source_chested = record->value.chest.chested;
        object->source_data1 = record->value.chest.data1;
        object->quantity = record->value.chest.chested;
        break;
    default:
        return 0;
    }

    /* Track 02 US UD $21A046 and UD $099825 are parallel 66-entry tables.
     * Match the source object type against both before exposing its raw
     * property bytes to later inventory/equip consumers.  JP uses its own
     * banked source offsets; the caller verifies the complete table in the
     * selected real variant before passing this gate. */
    if (property_table_verified &&
        (unsigned int)object->item_index <
            THERON_TRACK02_ITEM_SLOT_COUNT) {
        uint8_t expected = 0;
        switch (category) {
        case THERON_CAT_WEAPON:   expected = THERON_ITEM_CAT_WEAPON; break;
        case THERON_CAT_CLOTHING: expected = THERON_ITEM_CAT_ARMOR; break;
        case THERON_CAT_SCROLL:
        case THERON_CAT_POTION:   expected = THERON_ITEM_CAT_CONSUMABLE; break;
        case THERON_CAT_MISC:
            expected = THERON_ITEM_CAT_SOURCE_MISC;
            break;
        /* DMBUILDER6/src/dms.h: category-9 dm_chest stores chested/data1
         * and has no global item-id field.  Binding its data1 byte through
         * the 66-entry item table would invent a T900 inventory identity. */
        default: break;
        }
        if ((expected == THERON_ITEM_CAT_WEAPON ||
             expected == THERON_ITEM_CAT_ARMOR ||
             expected == THERON_ITEM_CAT_CONSUMABLE ||
             expected == THERON_ITEM_CAT_SOURCE_MISC)) {
            const uint8_t *source_property;
            if (!item_source || !item_source->valid ||
                (unsigned int)object->item_index >=
                    THERON_TRACK02_ITEM_SLOT_COUNT)
                return 0;
            source_property =
                item_source->raw_properties[(unsigned int)object->item_index];
            object->source_item_category = expected;
            object->source_property_valid = 1;
            memcpy(object->source_property, source_property,
                   sizeof(object->source_property));
            if (property_bound) *property_bound = 1;
        }
    }
    return 1;
}

static int retain_source_object_occurrence(
    Theron_DungeonLoadResult *result,
    uint16_t source_ref,
    unsigned int category,
    unsigned int source_index,
    unsigned int position,
    const uint8_t *raw,
    size_t raw_size,
    unsigned int map,
    unsigned int x,
    unsigned int y,
    const Theron_Track02ItemRecord *decoded)
{
    Theron_Track02SourceObjectOccurrence *occurrence;

    if (!result || !raw || category >= THERON_ITEM_CATEGORY_COUNT ||
        source_index > UINT16_MAX || position > UINT8_MAX ||
        raw_size == 0u || raw_size > sizeof(occurrence->raw) ||
        result->source_object_count >= THERON_TRACK02_SOURCE_OBJECT_MAX)
        return 0;
    occurrence = &result->source_objects[result->source_object_count++];
    memset(occurrence, 0, sizeof(*occurrence));
    occurrence->source_ref = source_ref;
    occurrence->next_ref = (uint16_t)raw[0] | ((uint16_t)raw[1] << 8);
    occurrence->category = (uint8_t)category;
    occurrence->source_index = (uint16_t)source_index;
    occurrence->position = (uint8_t)position;
    occurrence->raw_size = (uint8_t)raw_size;
    memcpy(occurrence->raw, raw, raw_size);
    occurrence->map = (uint16_t)map;
    occurrence->x = (uint16_t)x;
    occurrence->y = (uint16_t)y;
    if (decoded && decoded->category == category) {
        unsigned int type_value = 0;
        int has_type = 1;
        occurrence->decoded_valid = 1;
        occurrence->decoded = *decoded;
        switch (category) {
        case THERON_CAT_MONSTER:
            type_value = decoded->value.monster.type;
            break;
        case THERON_CAT_WEAPON:
            type_value = decoded->value.weapon.type;
            break;
        case THERON_CAT_CLOTHING:
            type_value = decoded->value.clothing.type;
            break;
        case THERON_CAT_SCROLL:
            type_value = decoded->value.scroll.type;
            break;
        case THERON_CAT_POTION:
            type_value = decoded->value.potion.type;
            break;
        case THERON_CAT_MISC:
            type_value = decoded->value.misc.type;
            break;
        default:
            has_type = 0;
            break;
        }
        if (has_type)
            result->source_type_value_mask[category][type_value >> 5] |=
                1u << (type_value & 31u);
    }
    result->source_category_counts[category]++;
    return 1;
}

int theron_v1_track02_load_full_dungeon(
    Theron_V1_World *world,
    int dungeon_id,
    const uint8_t *ud_data,
    size_t ud_size,
    Theron_DungeonLoadResult *result)
{
    return theron_v1_track02_load_full_dungeon_for_variant(
        world, dungeon_id, ud_data, ud_size,
        THERON_TRACK02_VARIANT_US_BIN, result);
}

int theron_v1_track02_load_full_dungeon_for_variant(
    Theron_V1_World *world,
    int dungeon_id,
    const uint8_t *ud_data,
    size_t ud_size,
    Theron_Track02Variant variant,
    Theron_DungeonLoadResult *result)
{
    if (!world || !ud_data || !result) return -1;
    if (dungeon_id < 1 || dungeon_id > 7) return -1;

    unsigned int di = (unsigned int)(dungeon_id - 1);
    int property_table_verified;
    int source_variant = variant == THERON_TRACK02_VARIANT_JP_BIN ? 1 :
        variant == THERON_TRACK02_VARIANT_US_CLONECD_RAW ? 3 : 2;
    int world_variant = variant == THERON_TRACK02_VARIANT_JP_BIN ? 1 : 2;
    size_t property_table_offset = 0u;
    Theron_Track02ItemNameSource item_name_source;
    Theron_Track02RetrievalTextSource retrieval_text_source;
    Theron_Track02CampaignMaskSource campaign_mask_source;
    memset(result, 0, sizeof(*result));

    /* The item index belongs to this quest block.  Admit its parallel raw
     * type-code and name tables before any object is materialized; a direct
     * dungeon load must not depend on startup having preloaded another
     * table. */
    if (!theron_v1_track02_decode_item_name_source(
            ud_data, ud_size,
            source_variant,
            (unsigned int)dungeon_id, &item_name_source) ||
        !theron_v1_world_bind_track02_item_name_source(
            world, &item_name_source, world_variant))
        return -1;
    if (!theron_v1_track02_decode_retrieval_text_source(
            ud_data, ud_size,
            source_variant,
            &retrieval_text_source) ||
        !theron_v1_world_bind_track02_retrieval_text_source(
            world, &retrieval_text_source, world_variant))
        return -1;
    if (!theron_v1_track02_decode_campaign_mask_source(
            ud_data, ud_size,
            source_variant,
            &campaign_mask_source) ||
        !theron_v1_world_bind_track02_campaign_mask_source(
            world, &campaign_mask_source, world_variant))
        return -1;
    property_table_verified = 1;
    property_table_offset = item_name_source.property_source_offset;
    result->source_property_table_verified = property_table_verified;
    result->source_property_table_offset = property_table_offset;

    Theron_DungeonData dd;
    if (!theron_v1_track02_dungeon_map_load_for_variant(
            ud_data, ud_size, variant, di, &dd))
        return -1;

    result->levels_loaded = theron_v1_world_load_track02_dungeon(world, dungeon_id, &dd);
    if (result->levels_loaded <= 0) return -1;

    /* Keep the table-authentication boundary attached to each loaded level.
     * T900 inventory transitions must not infer this from the map header:
     * the object records and the 66-row property table are separate source
     * consumers. */
    for (int level = 0; level < result->levels_loaded &&
                       level < THERON_MAX_LEVELS_PER_DUNGEON; ++level) {
        world->levels[di][level].source_item_property_table_verified =
            (uint8_t)(property_table_verified != 0);
    }

    unsigned int total_tiles = 0;
    uint8_t flat_tiles[8192];
    unsigned int fp2 = 0;
    for (unsigned int m = 0; m < dd.map_count; m++) {
        unsigned int w = dd.maps[m].header.x_dim;
        unsigned int h = dd.maps[m].header.y_dim;
        total_tiles += w * h;
        for (unsigned int x = 0; x < w; x++)
            for (unsigned int y = 0; y < h; y++)
                flat_tiles[fp2++] = dd.maps[m].tiles[x][y];
    }

    unsigned int gref_count =
        theron_v1_track02_compute_ground_ref_count(flat_tiles, total_tiles);

    Theron_ThingData *td = calloc(1, sizeof(Theron_ThingData));
    if (!td) return -1;

    if (!theron_v1_track02_thing_data_load_for_variant(
            ud_data, ud_size, variant, di, dd.object_counts,
            gref_count, td)) {
        free(td);
        return -1;
    }

    /* Preserve the authentic text stream before the temporary decoder is
     * released.  The current text consumer still rejects unresolved
     * HuC6280 control codes, so this is a lossless source handoff only. */
    if (td->text_data_count > THERON_TRACK02_SOURCE_TEXT_MAX) {
        free(td);
        return -1;
    }
    if (td->text_data_count > THERON_MAX_SOURCE_DUNGEON_TEXT) {
        free(td);
        return -1;
    }
    result->source_text_data_count = td->text_data_count;
    memcpy(result->source_text_data, td->text_data,
           (size_t)td->text_data_count * sizeof(td->text_data[0]));
    /* Keep the lossless source stream and its positional token view in the
     * live world as well as in the transient receipt.  This does not publish
     * text or resolve controls. */
    world->source_dungeon_text_dungeon_id = dungeon_id;
    if (theron_v1_world_load_dungeon_text(
            world, td->text_data, td->text_data_count) < 0) {
        free(td);
        return -1;
    }

    TilePosition *pos_table = NULL;
    if (gref_count > 0u) {
        pos_table = calloc(gref_count, sizeof(TilePosition));
        if (!pos_table) { free(td); return -1; }
    }

    int pos_count = build_gref_position_table(&dd, pos_table, gref_count);
    if (pos_count < 0 || (unsigned int)pos_count != gref_count) {
        free(pos_table);
        free(td);
        return -1;
    }

    for (unsigned int g = 0; g < gref_count; g++) {
        uint16_t ref = td->ground_refs[g];
        unsigned int map = pos_table[g].map;
        unsigned int tx = pos_table[g].x;
        unsigned int ty = pos_table[g].y;
        unsigned int depth = 0;

        while (!theron_ref_is_end(ref) && depth < 100) {
            unsigned int cat = theron_ref_category(ref);
            unsigned int id = theron_ref_id(ref);
            unsigned int pos = theron_ref_position(ref);

            if (cat >= 16 || id >= td->object_counts[cat]) break;

            Theron_V1_Object obj = {0};
            obj.x = (int16_t)tx;
            obj.y = (int16_t)ty;
            obj.level = (int)map;
            obj.dungeon_id = dungeon_id;
            /* Ground-reference position is source-record metadata.  Keep it
             * away from the low generic mutation flags for every category;
             * control records at positions 1/2 must not look PICKED_UP or
             * OPENED before their original consumer has run. */
            obj.flags = (uint32_t)pos << THERON_OBJ_F_SOURCE_POSITION_SHIFT;

            int place = 1;
            Theron_Track02ItemRecord source_record;
            int source_record_valid = 0;

            /* Keep one source-faithful occurrence for every real placable
             * category.  The old path only retained categories 4..10, 14
             * and 15 even though DMBUILDER6/src/dms.h defines the same
             * linked-record prefix for doors, teleporters, text and
             * actuators.  This is record provenance, not gameplay admission.
             */
            if (cat <= THERON_CAT_MISC || cat == THERON_CAT_MISSILE ||
                cat == THERON_CAT_CLOUD) {
                const uint8_t *raw =
                    &td->items[cat][id * theron_item_bytes[cat]];
                if (!theron_v1_track02_item_record_decode(
                        cat, raw, theron_item_bytes[cat], &source_record) ||
                    !retain_source_object_occurrence(
                        result, ref, cat, id, pos, raw, theron_item_bytes[cat],
                        map, tx, ty, &source_record)) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                source_record_valid = 1;
                result->source_occurrences_decoded++;
                if (cat >= THERON_CAT_MONSTER)
                    result->source_records_decoded++;

                /* Keep the same lossless source occurrence in the world
                 * ledger, not only in the temporary load result.  The
                 * DMBUILDER6 ground-reference chain contains control records
                 * (doors, teleporters, text and actuators) as well as carried
                 * objects.  Dropping those four categories here made the
                 * post-load world claim to retain every object record while
                 * actually retaining only the item subset.  This is still
                 * provenance: no control record is promoted to a gameplay
                 * consumer by this copy.
                 *
                 * Source: DMBUILDER6/src/loaddungeon.c ground-reference
                 * traversal; layouts: DMBUILDER6/src/dms.h:69-176. */
                if (theron_v1_world_bind_track02_source_object(
                        world, dungeon_id, (int)map, ref,
                        source_record.next_ref, (uint16_t)id,
                        (uint8_t)cat, (uint8_t)pos, (int)tx, (int)ty,
                        raw, (uint8_t)theron_item_bytes[cat]) != 0) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                /* Bind the same occurrence to the live object before its
                 * category-specific host representation is selected.  This
                 * is required for control records too: doors, teleporters,
                 * text and actuators previously existed in the lossless
                 * ledger while their live objects had no source identity. */
                obj.source_ref = ref;
                obj.source_next_ref = source_record.next_ref;
                obj.source_index = (uint16_t)id;
                obj.source_category = (uint8_t)cat;
                obj.source_position = (uint8_t)pos;
                obj.source_origin_valid = 1u;
                obj.source_dungeon = (uint8_t)dungeon_id;
                obj.source_level = (uint8_t)map;
                obj.source_x = (uint8_t)tx;
                obj.source_y = (uint8_t)ty;
                obj.source_raw_size = (uint8_t)theron_item_bytes[cat];
                memcpy(obj.source_raw, raw, theron_item_bytes[cat]);
            }

            switch (cat) {
            case THERON_CAT_DOOR: {
                Theron_Door door;
                /* The map byte and the category-0 record are two independent
                 * source fields.  A door record supplies material/ornament
                 * metadata; it must not manufacture a door square when the
                 * real map says otherwise.  Reject that inconsistent source
                 * handoff instead of overwriting the authenticated tile. */
                if (tile_type_at(&dd, map, tx, ty) != THERON_TILE_DOOR) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                theron_v1_track02_door_decode(
                    &td->items[cat][id * theron_item_bytes[cat]], &door);
                obj.type = THERON_OBJTYPE_DOOR;
                /* `door.type` is the source material bit (wood/iron), not a
                 * runtime animation state.  Likewise, the two-bit thing
                 * position must not occupy the low object/door flag bits:
                 * position 1 previously looked LOCKED and position 2 looked
                 * BROKEN to the mechanics layer. The map tile's bit 2 is
                 * the initial closed flag (DMBUILDER6 src/tile.h:51-58,
                 * dm_tile_door at 7f080387). Retain record fields separately. */
                obj.state = (dd.maps[map].tiles[tx][ty] & 0x04u)
                    ? THERON_DOOR_STATE_CLOSED : THERON_DOOR_STATE_OPEN;
                obj.quantity = door.ornate;
                obj.flags = ((uint32_t)pos <<
                             THERON_OBJ_F_SOURCE_POSITION_SHIFT);
                if (door.type) obj.flags |= THERON_OBJ_F_SOURCE_DOOR_IRON;
                if (door.opens_up)
                    obj.flags |= THERON_OBJ_F_SOURCE_DOOR_OPENS_UP;
                if (door.button)
                    obj.flags |= THERON_OBJ_F_SOURCE_DOOR_BUTTON;
                if (door.destroyable)
                    obj.flags |= THERON_OBJ_F_SOURCE_DOOR_DESTROYABLE;
                if (door.bashable)
                    obj.flags |= THERON_OBJ_F_SOURCE_DOOR_BASHABLE;
                result->doors_placed++;
                break;
            }
            case THERON_CAT_TELEPORTER: {
                Theron_Teleporter tp;
                uint8_t source_tile;
                /* As with doors, the map byte owns the square kind.  A
                 * category-1 record may describe only a real teleporter
                 * tile; it must never manufacture geometry. */
                if (tile_type_at(&dd, map, tx, ty) !=
                    THERON_TILE_TELEPORTER) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                source_tile = dd.maps[map].tiles[tx][ty];
                theron_v1_track02_teleporter_decode(
                    &td->items[cat][id * theron_item_bytes[cat]], &tp);
                obj.type = THERON_OBJTYPE_TELEPORTER;
                /* The grid's OPEN bit is the original runtime state.  Keep
                 * record scope as non-overlapping source metadata instead
                 * of aliasing it onto the mutable object state. */
                obj.state = (source_tile & 0x08u) ? 1u : 0u;
                obj.quantity = tp.rotation;
                obj.flags = ((uint32_t)pos <<
                             THERON_OBJ_F_SOURCE_POSITION_SHIFT) |
                            ((uint32_t)tp.scope <<
                             THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT) |
                            ((uint32_t)tp.absolute << 8) |
                            ((uint32_t)tp.sound << 9) |
                            THERON_OBJ_F_TRACK02_COORD_LINK;
                obj.linked_id = (int)((tp.level_dest << 10) |
                                       (tp.y_dest << 5) |
                                       tp.x_dest);
                result->teleporters_placed++;
                break;
            }
            case THERON_CAT_TEXT:
                obj.type = 0x03;
                place = 0;
                break;
            case THERON_CAT_ACTUATOR: {
                Theron_Actuator act;
                theron_v1_track02_actuator_decode(
                    &td->items[cat][id * theron_item_bytes[cat]], &act);

                int is_wall = (tile_type_at(&dd, map, tx, ty) == THERON_TILE_WALL);
                if (theron_v1_track02_actuator_needs_value_fix(act.type, is_wall)) {
                    uint8_t translated = theron_v1_track02_translate_item_id(
                        (uint8_t)(act.value & 0xFF));
                    if (translated != (act.value & 0xFF)) {
                        act.value = translated;
                        result->actuator_value_fixes++;
                    }
                }

                if (!is_wall && act.type == TQ_ACT_FLOOR_MONSTER_GEN &&
                    theron_v1_world_bind_track02_generator(
                        world, dungeon_id, (int)map, ref, id, (int)tx, (int)ty,
                        act.type, act.value, act.once, act.effect,
                        act.revert_effect, act.sound,
                        act.delay, act.local_effect, act.graphism,
                        act.target_x, act.target_y, act.target_facing,
                        act.generator_fields_valid, act.generator_generation,
                        act.generator_toughness, act.generator_pause) != 0) {
                    free(pos_table);
                    free(td);
                    return -1;
                }

                obj.type = THERON_OBJTYPE_SOURCE_ACTUATOR;
                obj.state = act.type;
                obj.quantity = act.value;
                obj.flags = ((uint32_t)act.graphism << 16) |
                            ((uint32_t)act.effect << 8) |
                            ((uint32_t)pos <<
                             THERON_OBJ_F_SOURCE_POSITION_SHIFT);
                if (act.once) obj.flags |= THERON_OBJ_F_SOURCE_ACTUATOR_ONCE;
                if (act.sound) obj.flags |= THERON_OBJ_F_SOURCE_ACTUATOR_SOUND;
                if (act.local_effect)
                    obj.flags |= THERON_OBJ_F_SOURCE_ACTUATOR_LOCAL_EFFECT;
                if (act.revert_effect)
                    obj.flags |= THERON_OBJ_F_SOURCE_ACTUATOR_REVERT_EFFECT;
                obj.linked_id = (int)((act.target_y << 11) |
                                       (act.target_x << 6) |
                                       (act.target_facing << 4));
                result->actuators_placed++;
                break;
            }
            case THERON_CAT_MONSTER:
            case THERON_CAT_WEAPON:
            case THERON_CAT_CLOTHING:
            case THERON_CAT_SCROLL:
            case THERON_CAT_POTION:
            case THERON_CAT_CHEST:
            case THERON_CAT_MISC: {
                const uint8_t *raw =
                    &td->items[cat][id * theron_item_bytes[cat]];
                if (!source_record_valid) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                if (cat == THERON_CAT_MONSTER &&
                    theron_v1_world_bind_track02_monster(
                        world, dungeon_id, (int)map, ref, id, (int)tx, (int)ty,
                        source_record.value.monster.type,
                        source_record.value.monster.position,
                        source_record.value.monster.health,
                        source_record.value.monster.number,
                        source_record.value.monster.direction_flags,
                        source_record.value.monster.flags_word,
                        source_record.value.monster.unknown_word,
                        source_record.value.monster.chested) != 0) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                /* The decoded fields above are not a substitute for the
                 * source record. Attach the exact 16-byte category-4 row
                 * only after the authenticated decoder and ledger bind have
                 * succeeded. */
                if (cat == THERON_CAT_MONSTER &&
                    world->source_monster_count != 0u) {
                    Theron_V1_SourceMonsterRecord *bound =
                        &world->source_monsters[
                            world->source_monster_count - 1u];
                    if (bound->source_ref != ref || bound->source_index != id) {
                        free(pos_table);
                        free(td);
                        return -1;
                    }
                    bound->raw_size = (uint8_t)theron_item_bytes[cat];
                    memcpy(bound->raw, raw, sizeof(bound->raw));
                }
                int property_bound = 0;
                if (cat != THERON_CAT_MONSTER &&
                    materialize_source_item(&obj, cat, pos, ref, id, raw,
                                             theron_item_bytes[cat], &source_record,
                                             property_table_verified,
                                             &item_name_source,
                                             &property_bound)) {
                    place = 1;
                    obj.source_origin_valid = 1u;
                    obj.source_dungeon = (uint8_t)dungeon_id;
                    obj.source_level = (uint8_t)map;
                    obj.source_x = (uint8_t)tx;
                    obj.source_y = (uint8_t)ty;
                    result->items_placed++;
                    result->source_objects_materialized++;
                    result->source_item_properties_bound += property_bound;
                }
                /* Every source record remains counted as not yet owned by an
                 * inventory/consumer path.  A materialized ground object is
                 * only the source-faithful world representation. */
                result->unbound_item_refs++;
                break;
            }
            case THERON_CAT_MISSILE:
            case THERON_CAT_CLOUD:
            {
                if (!source_record_valid) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                /* Missile/cloud source layouts are now decoded as records,
                 * but remain unbound from the host projectile/cloud owners. */
                result->unbound_item_refs++;
                place = 0;
                break;
            }
            default:
                free(pos_table);
                free(td);
                return -1;
            }

            if (place) {
                if (theron_v1_object_place(world, &obj) != 0) {
                    free(pos_table);
                    free(td);
                    return -1;
                }
                world->levels[di][map].thing_count++;
                result->total_things_placed++;
            }

            result->ground_refs_linked++;
            ref = get_item_next_ref(td, cat, id);
            depth++;
        }
    }

    free(pos_table);
    /* Preserve the initial $5034 ground table before the temporary
     * decoder is released. Runtime object chains remain separate. */
    if (!theron_v1_world_bind_initial_ground_refs(
            world, dungeon_id, &dd, td->ground_refs, td->ground_ref_count)) {
        free(td);
        return -1;
    }

    free(td);

    /* Initial level entry and later transitions use the same source-owned
     * category-4 group admission.  This publishes only static monster
     * records; random generators still require their original consumer. */
    if (world->current_dungeon == dungeon_id &&
        world->current_level >= 0 &&
        world->current_level < THERON_MAX_LEVELS_PER_DUNGEON &&
        theron_v1_world_spawn_level_creatures(world) != 0)
        return -1;
    return 0;
}
