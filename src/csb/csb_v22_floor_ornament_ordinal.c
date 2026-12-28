#include "csb_v1_boot.h"
#include "csb_v1_f0169_native.h"

int csb_v1_boot_floor_ornament_ordinal_pc34(
    const CSB_V1_BootProfile *profile,
    int relative_forward,
    int relative_side)
{
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    int map_x;
    int map_y;
    int raw_square;
    int element;
    int ordinal = 0;
    uint16_t thing;
    int guard = 0;

    if (!profile) return 0;
    runtime = &profile->runtime;
    dungeon = runtime->dungeon_handle;
    if (!dungeon || dungeon->square_bytes != 1 ||
        runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir, relative_forward, relative_side,
            runtime->party_x, runtime->party_y, &map_x, &map_y) != 0) {
        return 0;
    }

    raw_square = csb_v1_dungeon_f0151_get_square_pc34(
        dungeon, runtime->current_level, map_x, map_y);
    if (raw_square < 0 || raw_square > 0xff) return 0;
    element = (raw_square >> 5) & 0x07;

    /* F0172 open fake walls fall through the corridor case, including
     * F0170 and the floor sensor scan. Closed fake walls bypass both.
     * Pits and teleporters reach the sensor scan;
     * stairs take T0172046 and explicitly bypass floor ornaments. */
    if (element == 6 && (raw_square & 0x04) != 0) element = 1;
    if (element != DUNGEON_ELEMENT_CORRIDOR &&
        element != DUNGEON_ELEMENT_PIT &&
        element != DUNGEON_ELEMENT_TELEPORTER) return 0;
    if (element == 1 && (raw_square & 0x08) != 0 &&
        dungeon->map_random_floor_ornament_count[runtime->current_level] > 0) {
        const int count =
            dungeon->map_random_floor_ornament_count[runtime->current_level];
        if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
            profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
            profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
            profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI ||
            profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
            profile->variant_id == CSB_V1_VARIANT_ST21_EN) {
            /* F0169 uses 16-bit unsigned int with Aztec C and Megamax C.
             * The F31 compatibility helper retains 32-bit intermediates. */
            unsigned index = csb_v1_f0169_native_index(
                (uint16_t)(2000 + map_x * 32 + map_y),
                (uint16_t)(3000 + (runtime->current_level << 6) +
                    dungeon->level_widths[runtime->current_level] +
                    dungeon->level_heights[runtime->current_level]),
                dungeon->ornament_random_seed, 1);
            ordinal = index < (unsigned)count ? (int)index + 1 : 0;
        } else {
            ordinal = csb_v1_viewport_f0170_random_floor_ornament_ordinal_pc34(
                1, runtime->current_level, map_x, map_y,
                dungeon->level_widths[runtime->current_level],
                dungeon->level_heights[runtime->current_level],
                dungeon->ornament_random_seed, count);
        }
    }

    /* F0172 walks only the compact SFT prefix through SENSOR, replacing the
     * random result unconditionally. Ordinal zero is an explicit suppressor. */
    {
        const int first_thing = csb_v1_dungeon_get_first_thing(
            dungeon, runtime->current_level, map_x, map_y);
        thing = first_thing < 0 ? THING_ENDOFLIST : (uint16_t)first_thing;
    }
    while (thing != THING_ENDOFLIST && thing != THING_NONE && guard++ < 64) {
        int thing_type = -1;
        int record_size = 0;
        const uint8_t *record = csb_v1_dungeon_get_thing_record(
            dungeon, thing, &thing_type, NULL, &record_size);
        if (!record) break;
        if (thing_type > THING_TYPE_SENSOR) break;
        if (thing_type == THING_TYPE_SENSOR) {
            if (record_size >= 6) {
                const uint16_t flags_word =
                    (uint16_t)record[4] | ((uint16_t)record[5] << 8);
                ordinal = (int)((flags_word >> 12) & 0x0fu);
            }
        }
        thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, thing);
    }
    return ordinal;
}

int csb_v1_boot_floor_footprints_visible_pc34(
    const CSB_V1_BootProfile *profile,
    int relative_forward,
    int relative_side)
{
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    const DM1_V1_NeedsScentListPc34Compat *scents;
    int map_x;
    int map_y;
    int raw_square;
    int element;
    int footprints_allowed = 0;
    int scent_ordinal;

    if (!profile) return 0;
    runtime = &profile->runtime;
    dungeon = runtime->dungeon_handle;
    if (!dungeon || dungeon->square_bytes != 1 ||
        runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir, relative_forward, relative_side,
            runtime->party_x, runtime->party_y, &map_x, &map_y) != 0) {
        return 0;
    }

    raw_square = csb_v1_dungeon_f0151_get_square_pc34(
        dungeon, runtime->current_level, map_x, map_y);
    if (raw_square < 0 || raw_square > 0xff) return 0;
    element = (raw_square >> 5) & 0x07;
    switch (element) {
        case DUNGEON_ELEMENT_CORRIDOR:
        case DUNGEON_ELEMENT_TELEPORTER:
        case DUNGEON_ELEMENT_DOOR:
            footprints_allowed = 1;
            break;
        case DUNGEON_ELEMENT_PIT:
            /* F0172 allows footprints on closed pits (which render as
             * corridors) and on open imaginary pits only. */
            footprints_allowed = (raw_square & 0x08) == 0 ||
                                 (raw_square & 0x01) != 0;
            break;
        case DUNGEON_ELEMENT_FAKEWALL:
            /* ReDMCSB DUNGEON.C F0172:2654-2669 falls through the
             * corridor case for an open fake wall. T0172029 overwrites
             * the earlier bit-3 value with C1_TRUE before the scent test. */
            footprints_allowed = (raw_square & 0x04) != 0;
            break;
        default:
            footprints_allowed = 0;
            break;
    }
    if (!footprints_allowed) return 0;

    scents = &runtime->pc34_party_scents;
    if (scents->count > DM1_V1_NEEDS_SCENT_CAPACITY ||
        scents->firstScentIndex > scents->count ||
        scents->lastScentIndex > scents->count) return 0;
    scent_ordinal = DM1_V1_Needs_GetScentOrdinalPc34Compat(
        scents, (uint16_t)runtime->current_level,
        (uint16_t)map_x, (uint16_t)map_y);
    if (scent_ordinal <= 0) return 0;
    --scent_ordinal; /* F0315 returns one-based; G0407's window is zero-based. */
    return scent_ordinal >= (int)scents->firstScentIndex &&
           scent_ordinal < (int)scents->lastScentIndex;
}
