#include "csb_v1_viewport_pc34_compat.h"

#include <stdio.h>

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

int main(void)
{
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
