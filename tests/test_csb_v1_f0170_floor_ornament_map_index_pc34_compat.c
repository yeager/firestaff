#include "csb_v1_viewport_pc34_compat.h"
#include "csb_v1_f0169_native.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "redmcsb_f0804_draw_magic_map_pc34_compat.h"
#include <string.h>

#include <stdio.h>

/* Compile the production magic-map square callback against a small map.
 * The callback only needs these three members of the render context. */
typedef struct M11_CsbMagicMap {
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    int map;
    int amiga_int16;
} M11_CsbMagicMap;

static unsigned m11_csb_map_word(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

#include "../src/engine/m11_csb_magic_map_square.inc"

static int failures;

static void expect_ordinal(const char *label, int got, int expected)
{
    if (got != expected) {
        ++failures;
        printf("FAIL %s: got %d, expected %d\n", label, got, expected);
    } else {
        printf("PASS %s: %d\n", label, got);
    }
}

static void check_magic_map_fake_wall_floor_ornaments(void)
{
    CSB_V1_DungeonData dungeon = {0};
    static CSB_V1_RuntimeProfile runtime;
    M11_CsbMagicMap context = {&runtime, &dungeon, 0, 0};
    RedmcsbF0804Square_Compat corridor = {0}, open_fake = {0};
    RedmcsbF0804Square_Compat closed_fake = {0}, plain_fake = {0};
    unsigned char raw[9] = {0};

    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 3;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.map_random_floor_ornament_count[0] = 30;
    raw[4] = 0x28; /* corridor, random floor ornament enabled */
    expect_ordinal("magic map corridor accepted",
                   m11_csb_map_square(&context, 1, 1, 0, &corridor), 1);
    raw[4] = 0xcc; /* open fake wall, random floor ornament enabled */
    expect_ordinal("magic map open fake wall accepted",
                   m11_csb_map_square(&context, 1, 1, 0, &open_fake), 1);
    expect_ordinal("open fake wall uses corridor element", open_fake.element, 1);
    expect_ordinal("open fake wall uses corridor floor ornament",
                   open_fake.floorOrnamentOrdinalWithFootprints,
                   corridor.floorOrnamentOrdinalWithFootprints);
    expect_ordinal("corridor has a nonzero ornament",
                   corridor.floorOrnamentOrdinalWithFootprints > 0, 1);
    raw[4] = 0xc8; /* closed fake wall */
    expect_ordinal("closed fake wall accepted",
                   m11_csb_map_square(&context, 1, 1, 0, &closed_fake), 1);
    expect_ordinal("closed fake wall has no floor ornament",
                   closed_fake.floorOrnamentOrdinalWithFootprints, 0);
    raw[4] = 0xc4; /* open fake wall, random floor ornament disabled */
    expect_ordinal("plain fake wall accepted",
                   m11_csb_map_square(&context, 1, 1, 0, &plain_fake), 1);
    expect_ordinal("plain fake wall has no floor ornament",
                   plain_fake.floorOrnamentOrdinalWithFootprints, 0);
}

static void check_native_magic_map_arithmetic(void)
{
    CSB_V1_DungeonData dungeon = {0};
    M11_CsbMagicMap context = {NULL, &dungeon, 0, 0};
    dungeon.ornament_random_seed = 13;
    expect_ordinal("F31 magic map F0170", m11_csb_map_random(
        &context, &dungeon, 0, 0, 0, 30), 14);
    context.amiga_int16 = 1;
    expect_ordinal("Amiga magic map F0170", m11_csb_map_random(
        &context, &dungeon, 0, 0, 0, 30), 18);
    expect_ordinal("Amiga count gate", m11_csb_map_random(
        &context, &dungeon, 0, 0, 0, 17), 0);
}

int main(void)
{
    check_native_magic_map_arithmetic();
    check_magic_map_fake_wall_floor_ornaments();
    const uint16_t seed = UINT16_C(0x1234);
    const int map_zero =
        csb_v1_viewport_f0170_random_floor_ornament_ordinal_pc34(
            1, 0, 7, 13, 20, 20, seed, 30);
    const int map_one =
        csb_v1_viewport_f0170_random_floor_ornament_ordinal_pc34(
            1, 1, 7, 13, 20, 20, seed, 30);

    printf("probe=csb_v1_f0170_floor_ornament_map_index_pc34_compat\n");
    expect_ordinal("ReDMCSB F0170 map 0 vector", map_zero, 4);
    expect_ordinal("ReDMCSB F0170 map 1 vector", map_one, 30);
    expect_ordinal("map index changes the assigned ordinal",
                   map_zero != map_one, 1);
    expect_ordinal("random count rejects out-of-range map 1 result",
        csb_v1_viewport_f0170_random_floor_ornament_ordinal_pc34(
            1, 1, 7, 13, 20, 20, seed, 8), 0);
    expect_ordinal("disabled source bit has no random ordinal",
        csb_v1_viewport_f0170_random_floor_ornament_ordinal_pc34(
            0, 0, 7, 13, 20, 20, seed, 30), 0);
    expect_ordinal("out-of-map coordinate is rejected",
        csb_v1_viewport_f0170_random_floor_ornament_ordinal_pc34(
            1, 1, 20, 13, 20, 20, seed, 30), 0);
    expect_ordinal("corridor 0x08 enables F0170",
        csb_v1_viewport_f0172_random_floor_ornament_allowed_pc34(0x28u), 1);
    expect_ordinal("open fake wall uses the corridor F0170 path",
        csb_v1_viewport_f0172_random_floor_ornament_allowed_pc34(0xCCu), 1);
    expect_ordinal("closed fake wall does not use F0170",
        csb_v1_viewport_f0172_random_floor_ornament_allowed_pc34(0xC8u), 0);
    expect_ordinal("pit state bit does not use F0170",
        csb_v1_viewport_f0172_random_floor_ornament_allowed_pc34(0x48u), 0);
    expect_ordinal("teleporter state bit does not use F0170",
        csb_v1_viewport_f0172_random_floor_ornament_allowed_pc34(0xA8u), 0);
    expect_ordinal("G0191 D3L2 native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(0), 0);
    expect_ordinal("G0191 D3R2 native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(1), 0);
    expect_ordinal("G0191 D3L native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(2), 0);
    expect_ordinal("G0191 D3C native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(3), 1);
    expect_ordinal("G0191 D3R native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(4), 0);
    expect_ordinal("G0191 D2L native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(5), 2);
    expect_ordinal("G0191 D2C native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(6), 3);
    expect_ordinal("G0191 D2R native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(7), 2);
    expect_ordinal("G0191 D1L native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(8), 4);
    expect_ordinal("G0191 D1C native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(9), 5);
    expect_ordinal("G0191 D1R native variant increment",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(10), 4);
    expect_ordinal("G0191 variant resolver rejects an unknown view slot",
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(11), -1);

    if (failures != 0) {
        printf("FAIL csb_v1_f0170_floor_ornament_map_index_pc34_compat: %d failures\n",
               failures);
        return 1;
    }
    printf("PASS csb_v1_f0170_floor_ornament_map_index_pc34_compat\n");
    return 0;
}
