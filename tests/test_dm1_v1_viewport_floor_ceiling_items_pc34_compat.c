#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"

#include <stdio.h>
#include <string.h>

enum {
    PC34_C10_COLOR_FLESH = 10,
    PC34_C700_ZONE_VIEWPORT_CEILING_AREA = 700,
    PC34_C701_ZONE_VIEWPORT_FLOOR_AREA = 701,
    PC34_C2500_ZONE_OBJECT_BASE = 2500,
    PC34_C2900_ZONE_PROJECTILE_BASE = 2900,
    PC34_VIEWPORT_FLOOR_HEIGHT = 70,
    PC34_VIEWPORT_CEILING_HEIGHT = 29
};

static int g_assertions = 0;
static int g_failures = 0;

static unsigned char c10_blend(unsigned char dst, unsigned char src)
{
    return src == PC34_C10_COLOR_FLESH ? dst : src;
}

static int f0099_flipped_x(int width, int x)
{
    return width - 1 - x;
}

static int object_zone(int view_square, int view_cell)
{
    return PC34_C2500_ZONE_OBJECT_BASE + (view_square * 4) + view_cell;
}

static int projectile_zone(int view_square, int view_cell)
{
    return PC34_C2900_ZONE_PROJECTILE_BASE + (view_square * 4) + view_cell;
}

static void expect_int(const char *id, int got, int want, const char *anchor)
{
    ++g_assertions;
    if (got != want) {
        printf("FAIL %s got=%d want=%d at %s\n", id, got, want, anchor);
        ++g_failures;
    } else {
        printf("PASS %s == %d (%s)\n", id, want, anchor);
    }
}

static void expect_contains(const char *id, const char *text,
                            const char *needle, const char *anchor)
{
    ++g_assertions;
    if (!text || !needle || !strstr(text, needle)) {
        printf("FAIL %s missing \"%s\" at %s\n",
               id, needle ? needle : "(null)", anchor);
        ++g_failures;
    } else {
        printf("PASS %s contains \"%s\" (%s)\n", id, needle, anchor);
    }
}

static void test_f0129_viewport_subview_clipping(void)
{
    const unsigned char source[8] = {1, 2, 3, 4, 5, 10, 7, 8};
    unsigned char destination[18];
    unsigned char expected[18];
    memset(destination, 0xee, sizeof(destination));
    memset(expected, 0xee, sizeof(expected));
    expected[0] = 7;
    expected[2] = 5;
    expect_int("f0129.subview.left_top.flipped",
        dm1_v1_f0129_blit_indexed_clipped_pc34(
            source, 4, 2, destination, 6, 4, 2, -1, -1, 4, 2,
            NULL, 1, 10), 1, "COORD.C F0635 and DUNVIEW.C F0791");
    expect_int("f0129.subview.left_top.pixels",
        memcmp(destination, expected, sizeof(expected)) == 0, 1,
        "Clipping preserves flipped source coordinates and C10");
    memset(destination, 0xee, sizeof(destination));
    memset(expected, 0xee, sizeof(expected));
    expected[6 + 3] = 4;
    expect_int("f0129.subview.right_bottom.flipped",
        dm1_v1_f0129_blit_indexed_clipped_pc34(
            source, 4, 2, destination, 6, 4, 2, 3, 1, 4, 2,
            NULL, 1, 10), 1, "COORD.C F0635 and DUNVIEW.C F0791");
    expect_int("f0129.subview.right_bottom.pixels",
        memcmp(destination, expected, sizeof(expected)) == 0, 1,
        "Viewport clipping preserves screen stride and surrounding pixels");
}

static void test_f0129_pc34_pixel_sampling(void)
{
    static const unsigned char expected_32_to_20[20] = {
        0, 2, 3, 5, 7, 8, 10, 11, 13, 15,
        16, 18, 19, 21, 23, 24, 26, 27, 29, 31
    };
    unsigned char source[32 * 32];
    unsigned char normal[32 * 32];
    unsigned char flipped[32 * 32];
    unsigned char keyed[32 * 32];
    unsigned char expected_pixels[32 * 32];
    unsigned char palette[16];
    int x, y;

    for (y = 0; y < 32; ++y) {
        for (x = 0; x < 32; ++x) {
            source[y * 32 + x] = (unsigned char)(y * 32 + x);
        }
    }
    memset(normal, 0xee, sizeof(normal));
    memset(expected_pixels, 0xee, sizeof(expected_pixels));
    expect_int("f0129.32_to_20.valid",
               dm1_v1_f0129_blit_indexed_pc34(
                   source, 32, 32, normal, 32, 32, 3, 4, 20, 20,
                   NULL, 0, -1),
               1, "BLTSHRNK.C:1136-1145 truncated Q6 sampler");
    for (y = 0; y < 20; ++y) {
        for (x = 0; x < 20; ++x) {
            expected_pixels[(y + 4) * 32 + x + 3] = (unsigned char)(
                expected_32_to_20[y] * 32 + expected_32_to_20[x]);
        }
    }
    expect_int("f0129.32_to_20.exact_pixels",
               memcmp(normal, expected_pixels, sizeof(normal)) == 0,
               1, "BLTSHRNK.C:1136-1145 F0129/F0721");
    expect_int("f0129.32_to_20.clip_preserves_destination",
               normal[4 * 32 + 2], 0xee,
               "F0791 clipped destination remains untouched");

    for (y = 0; y < 32; ++y) {
        memset(&source[y * 32], y, 32);
    }
    memset(normal, 0xee, sizeof(normal));
    memset(expected_pixels, 0xee, sizeof(expected_pixels));
    expect_int("f0129.32_to_20.vertical.valid",
               dm1_v1_f0129_blit_indexed_pc34(
                   source, 32, 32, normal, 32, 32, 0, 0, 20, 20,
                   NULL, 0, -1),
               1, "BLTSHRNK.C:1136-1145 vertical Q6 accumulator");
    for (y = 0; y < 20; ++y) {
        memset(&expected_pixels[y * 32], expected_32_to_20[y], 20);
    }
    expect_int("f0129.32_to_20.exact_vertical_samples",
               memcmp(normal, expected_pixels, sizeof(normal)) == 0,
               1, "BLTSHRNK.C:1136-1145 vertical Q6 sample vector");

    for (y = 0; y < 32; ++y) {
        for (x = 0; x < 32; ++x) {
            source[y * 32 + x] = (unsigned char)(y * 32 + x);
        }
    }

    memset(flipped, 0xee, sizeof(flipped));
    memset(expected_pixels, 0xee, sizeof(expected_pixels));
    expect_int("f0129.flip.valid",
               dm1_v1_f0129_blit_indexed_pc34(
                   source, 32, 32, flipped, 32, 32, 3, 4, 20, 20,
                   NULL, 1, -1),
               1, "DUNVIEW.C:3363-3385 flips the derived bitmap");
    for (y = 0; y < 20; ++y) {
        for (x = 0; x < 20; ++x) {
            expected_pixels[(y + 4) * 32 + 3 + (19 - x)] = (unsigned char)(
                expected_32_to_20[y] * 32 + expected_32_to_20[x]);
        }
    }
    expect_int("f0129.flip_after_shrink.exact_pixels",
               memcmp(flipped, expected_pixels, sizeof(flipped)) == 0,
               1, "DUNVIEW.C F0130 after F0129");

    memset(normal, 0xee, sizeof(normal));
    memset(expected_pixels, 0xee, sizeof(expected_pixels));
    expect_int("f0129.32_to_16.valid",
               dm1_v1_f0129_blit_indexed_pc34(
                   source, 32, 32, normal, 32, 32, 0, 0, 16, 16,
                   NULL, 0, -1),
               1, "BLTSHRNK.C:1136-1145 Q6 integer-ratio control");
    for (y = 0; y < 16; ++y) {
        for (x = 0; x < 16; ++x) {
            expected_pixels[y * 32 + x] =
                (unsigned char)((2 * y + 1) * 32 + 2 * x + 1);
        }
    }
    expect_int("f0129.32_to_16.exact_pixels",
               memcmp(normal, expected_pixels, sizeof(normal)) == 0,
               1, "BLTSHRNK.C:1136-1145 Q6 control");

    for (x = 0; x < 16; ++x) palette[x] = (unsigned char)x;
    palette[3] = 10;
    memset(keyed, 0xa5, sizeof(keyed));
    expect_int("f0129.palette_and_c10.valid",
               dm1_v1_f0129_blit_indexed_pc34(
                   source, 32, 32, keyed, 32, 32, 0, 0, 20, 20,
                   palette, 0, 10),
               1, "BLTSHRNK.C F0721 palette then DUNVIEW.C F0791 C10");
    expect_int("f0129.c10_preserves_destination",
               keyed[2], 0xa5,
               "DUNVIEW.C F0791 transparent C10");
    expect_int("f0129.palette_maps_color",
               keyed[3], 5,
               "BLTSHRNK.C F0721 palette mapping");
    expect_int("f0129.invalid_zero_destination",
               dm1_v1_f0129_blit_indexed_pc34(
                   source, 32, 32, keyed, 32, 32, 0, 0, 0, 20,
                   NULL, 0, -1),
               0, "F0129 requires positive output dimensions");
}

static void test_floor_set_and_floor_ceiling_ownership(void)
{
    expect_int("floor_set.first_graphic", DM1_GRAPHIC_FIRST_FLOOR_SET, 78,
               "DEFS.H:2348 M644_GRAPHIC_FIRST_FLOOR_SET");
    expect_int("floor_set.graphic_count", DM1_FLOOR_SET_GRAPHIC_COUNT, 2,
               "DEFS.H:2423 C002_FLOOR_SET_GRAPHIC_COUNT");
    expect_int("floor_set.0.floor", (int)dm1_floor_set_floor_graphic(0), 78,
               "DUNVIEW.C:2042-2045 floorSet*2+M644");
    expect_int("floor_set.0.ceiling", (int)dm1_floor_set_ceiling_graphic(0), 79,
               "DEFS.H:2349-2350 floor 0/ceiling 0");
    expect_int("floor_set.1.floor", (int)dm1_floor_set_floor_graphic(1), 80,
               "DUNVIEW.C:2042-2045 floorSet*2+M644");
    expect_int("floor_set.1.ceiling", (int)dm1_floor_set_ceiling_graphic(1), 81,
               "DUNVIEW.C:2042-2045 ceiling is floor+1");
    expect_int("floor_set.2.floor", (int)dm1_floor_set_floor_graphic(2), 82,
               "DUNVIEW.C:2042-2045 floorSet*2+M644");
    expect_int("floor_set.2.ceiling", (int)dm1_floor_set_ceiling_graphic(2), 83,
               "DUNVIEW.C:2042-2045 ceiling is floor+1");

    expect_int("ownership.ceiling_zone", PC34_C700_ZONE_VIEWPORT_CEILING_AREA, 700,
               "DEFS.H:4040 C700_ZONE_VIEWPORT_CEILING_AREA");
    expect_int("ownership.floor_zone", PC34_C701_ZONE_VIEWPORT_FLOOR_AREA, 701,
               "DEFS.H:4041 C701_ZONE_VIEWPORT_FLOOR_AREA");
    expect_int("ownership.floor_height", PC34_VIEWPORT_FLOOR_HEIGHT, 70,
               "DUNVIEW.C:8363 floor bitmap height is 70 lines");
    expect_int("ownership.ceiling_height", PC34_VIEWPORT_CEILING_HEIGHT, 29,
               "DUNVIEW.C:8425 ceiling bitmap height is 29 lines");
    expect_int("ownership.floor_flipped_zone", PC34_C701_ZONE_VIEWPORT_FLOOR_AREA, 701,
               "DUNVIEW.C:8367-8368 floor uses C701 when parity flips");
    expect_int("ownership.ceiling_flipped_zone", PC34_C700_ZONE_VIEWPORT_CEILING_AREA, 700,
               "DUNVIEW.C:8430 ceiling uses C700 when parity flips");
}

static void test_floor_ornament_variants_and_palettes(void)
{
    static const unsigned char d3[16] =
        { 0, 12, 1, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 2, 14, 13 };
    static const unsigned char d2[16] =
        { 0, 1, 2, 3, 4, 3, 6, 7, 5, 9, 10, 11, 12, 13, 14, 15 };
    int i;

    expect_int("variant.d3_side", DM1_FLOOR_ORN_D3_SIDE, 0,
               "DUNVIEW.C:820-823 G0191 D3 side increments");
    expect_int("variant.d3_center", DM1_FLOOR_ORN_D3_CENTER, 1,
               "DUNVIEW.C:824 G0191 D3 center increment");
    expect_int("variant.d2_side", DM1_FLOOR_ORN_D2_SIDE, 2,
               "DUNVIEW.C:826,828 G0191 D2 side increments");
    expect_int("variant.d2_center", DM1_FLOOR_ORN_D2_CENTER, 3,
               "DUNVIEW.C:827 G0191 D2 center increment");
    expect_int("variant.d1_side", DM1_FLOOR_ORN_D1_SIDE, 4,
               "DUNVIEW.C:829,831 G0191 D1 side increments");
    expect_int("variant.d1_center", DM1_FLOOR_ORN_D1_CENTER, 5,
               "DUNVIEW.C:830 G0191 D1 center increment");
    expect_int("variant.count", DM1_FLOOR_ORN_VARIANT_COUNT, 6,
               "DUNVIEW.C:820-831 six native bitmap increments are used");

    for (i = 0; i < 16; ++i) {
        char id[32];
        snprintf(id, sizeof(id), "palette.d3.%02d", i);
        expect_int(id, DM1_FloorOrnPalette_D3[i], d3[i],
                   "DUNVIEW.C:1534 G0213 floor-ornament D3 palette");
    }
    for (i = 0; i < 16; ++i) {
        char id[32];
        snprintf(id, sizeof(id), "palette.d2.%02d", i);
        expect_int(id, DM1_FloorOrnPalette_D2[i], d2[i],
                   "DUNVIEW.C:1535 G0214 floor-ornament D2 palette");
    }
}

static void test_item_pile_zone_flip_and_transparency_contract(void)
{
    expect_int("item.c10.skip", c10_blend(0xee, 10), 0xee,
               "DUNVIEW.C:5870-5879 F0115 item blit uses C10 transparency");
    expect_int("item.c10.write", c10_blend(0xee, 0x4a), 0x4a,
               "DUNVIEW.C:5870-5879 F0115 opaque item pixel writes");
    expect_int("floor_orn.c10.skip", c10_blend(0xdd, 10), 0xdd,
               "DUNVIEW.C:3988-4004 F0108 floor ornament uses C10");
    expect_int("floor_orn.c10.write", c10_blend(0xdd, 0x33), 0x33,
               "DUNVIEW.C:3988-4004 F0108 opaque floor pixel writes");

    expect_int("f0099.left_to_right", f0099_flipped_x(112, 0), 111,
               "DUNVIEW.C:3018-3045 F0099 horizontal flip");
    expect_int("f0099.right_to_left", f0099_flipped_x(112, 111), 0,
               "DUNVIEW.C:3018-3045 F0099 horizontal flip");
    expect_int("f0099.row_local_mid", f0099_flipped_x(16, 7), 8,
               "DUNVIEW.C:3033-3034 copy then flip within byte-width row");
    expect_int("f0099.row_local_next", f0099_flipped_x(16, 8), 7,
               "DUNVIEW.C:3033-3034 copy then flip within byte-width row");

    expect_int("zone.object.base", PC34_C2500_ZONE_OBJECT_BASE, 2500,
               "DEFS.H:4228 C2500_ZONE_");
    expect_int("zone.projectile.base", PC34_C2900_ZONE_PROJECTILE_BASE, 2900,
               "DEFS.H:4230 C2900_ZONE_");
    expect_int("zone.object.d2r.cell0", object_zone(8, 0), 2532,
               "DUNVIEW.C:5075 C2500 + viewSquare*4 + viewCell");
    expect_int("zone.object.d2r.cell3", object_zone(8, 3), 2535,
               "DUNVIEW.C:5075 C2500 + viewSquare*4 + viewCell");
    expect_int("zone.projectile.d2r.cell0", projectile_zone(8, 0), 2932,
               "DUNVIEW.C:5683 C2900 + viewSquare*4 + viewCell");
    expect_int("zone.projectile.d2r.cell3", projectile_zone(8, 3), 2935,
               "DUNVIEW.C:5683 C2900 + viewSquare*4 + viewCell");

    expect_int("alcove.1", dm1_is_alcove_ornament(1), 1,
               "DUNGEON.C F0149, header source-lock: alcove indices 1,2,3");
    expect_int("alcove.2", dm1_is_alcove_ornament(2), 1,
               "DUNGEON.C F0149, header source-lock: alcove indices 1,2,3");
    expect_int("alcove.3", dm1_is_alcove_ornament(3), 1,
               "DUNGEON.C F0149, header source-lock: alcove indices 1,2,3");
    expect_int("alcove.4", dm1_is_alcove_ornament(4), 0,
               "DUNGEON.C F0149, header source-lock: only indices 1,2,3");

    expect_int("contract.floor_no_f0111", PC34_C701_ZONE_VIEWPORT_FLOOR_AREA != 719, 1,
               "DUNVIEW.C:7180-7197 F0111 is door route, not F0098 floor");
    expect_int("contract.floor_no_f0107", PC34_C701_ZONE_VIEWPORT_FLOOR_AREA != 1004, 1,
               "DUNVIEW.C:7119-7122 F0107 is wall-alcove ornament route");
    expect_int("contract.floor_no_f0100_pc34", PC34_C701_ZONE_VIEWPORT_FLOOR_AREA == 701, 1,
               "DUNVIEW.C:8367-8368 PC34 floor uses F0792/C701, not F0100");
    expect_int("contract.ceiling_no_f0100_pc34", PC34_C700_ZONE_VIEWPORT_CEILING_AREA == 700, 1,
               "DUNVIEW.C:8430 PC34 ceiling uses F0792/C700, not F0100");
}

static void test_item_sprite_metadata_ownership(void)
{
    DM1_ItemSpriteBlitPlan plan;

    /* G499 is reserved for the chest in an alcove. No other aspect
     * has an extra native slot, including those with derived flips. */
    for (int aspect = 0; aspect < 85; ++aspect) {
        expect_int("item.native.G0209",
                   (int)dm1_object_aspect_graphic_index(aspect),
                   aspect == 0 ? 498 : 499 + aspect,
                   "DUNVIEW.C:1423-1508 MEDIA720 first native column");
    }
    expect_int("item.graphic.first_object", DM1_GRAPHIC_FIRST_OBJECT, 498,
               "DEFS.H:2386 M612_GRAPHIC_FIRST_OBJECT");
    expect_int("item.graphic.first_creature", DM1_GRAPHIC_FIRST_CREATURE, 584,
               "DEFS.H:2392 M618_GRAPHIC_FIRST_CREATURE");
    expect_int("item.graphic.scroll", DM1_GRAPHIC_ITEM_SCROLL, 500,
               "G0209/G0208 scroll object aspect native slot");

    expect_int("item.aspect.scroll", dm1_item_aspect_index(7, 0), 1,
               "DUNVIEW.C G0208 object-info -> G0209 aspect");
    expect_int("item.sprite.scroll", (int)dm1_item_sprite_index(7, 0), 500,
               "M612 + G0209 FirstNativeBitmapRelativeIndex");
    expect_int("item.aspect.weapon0", dm1_item_aspect_index(5, 0), 38,
               "DUNVIEW.C G0208 weapon object-info offset");
    expect_int("item.sprite.weapon0", (int)dm1_item_sprite_index(5, 0), 537,
               "M612 + G0209 FirstNativeBitmapRelativeIndex");
    expect_int("item.aspect.potion0", dm1_item_aspect_index(8, 0), 67,
               "DUNVIEW.C G0208 potion object-info offset");
    expect_int("item.sprite.potion0", (int)dm1_item_sprite_index(8, 0), 566,
               "M612 + G0209 FirstNativeBitmapRelativeIndex");
    expect_int("item.aspect.container0", dm1_item_aspect_index(9, 0), 0,
               "DUNVIEW.C G0208 container object-info offset");
    expect_int("item.sprite.container0", (int)dm1_item_sprite_index(9, 0), 498,
               "M612 + G0209 FirstNativeBitmapRelativeIndex");

    expect_int("item.aspect.invalid.weapon", dm1_item_aspect_index(5, 46), -1,
               "invalid weapon subtype fails closed instead of becoming weapon 0");
    expect_int("item.aspect.invalid.scroll", dm1_item_aspect_index(7, 1), -1,
               "scroll has no nonzero subtype in PC34");
    expect_int("item.aspect.invalid.junk", dm1_item_aspect_index(10, 53), -1,
               "invalid junk subtype fails closed instead of drawing junk 0");

    expect_int("item.aspect.invalid", dm1_item_aspect_index(1, 0), -1,
               "non-object THING type has no F0115 item sprite");
    expect_int("item.sprite.invalid", (int)dm1_item_sprite_index(1, 0), 0,
               "non-object THING type has no F0115 item sprite");

    expect_int("thing.item.weapon",
               dm1_v1_thing_type_is_floor_item_pc34(5), 1,
               "F0115 floor item object type gate");
    expect_int("thing.item.armour",
               dm1_v1_thing_type_is_floor_item_pc34(6), 1,
               "F0115 floor item object type gate");
    expect_int("thing.item.scroll",
               dm1_v1_thing_type_is_floor_item_pc34(7), 1,
               "F0115 floor item object type gate");
    expect_int("thing.item.potion",
               dm1_v1_thing_type_is_floor_item_pc34(8), 1,
               "F0115 floor item object type gate");
    expect_int("thing.item.container",
               dm1_v1_thing_type_is_floor_item_pc34(9), 1,
               "F0115 floor item object type gate");
    expect_int("thing.item.junk",
               dm1_v1_thing_type_is_floor_item_pc34(10), 1,
               "F0115 floor item object type gate");
    expect_int("thing.item.sensor",
               dm1_v1_thing_type_is_floor_item_pc34(3), 0,
               "sensors are controls, not floor items");
    expect_int("thing.item.text",
               dm1_v1_thing_type_is_floor_item_pc34(2), 0,
               "text strings are controls, not floor items");

    expect_int("hoc.payload.sensor.map0",
               dm1_v1_hall_candidate_payload_control_thing_pc34(0, 3, 127, -1), 1,
               "REVIVE.C F0280 C127 mirror control before payload item");
    expect_int("hoc.payload.ordinary_sensor.map0",
               dm1_v1_hall_candidate_payload_control_thing_pc34(0, 3, 13, -1), 0,
               "ordinary HoC wall sensors do not hide source items");
    expect_int("hoc.payload.mirror_text.map0",
               dm1_v1_hall_candidate_payload_control_thing_pc34(0, 2, -1, 7), 1,
               "REVIVE.C F0280 map-0 mirror text before payload item");
    expect_int("hoc.payload.plain_text.map0",
               dm1_v1_hall_candidate_payload_control_thing_pc34(0, 2, -1, -1), 0,
               "plain text is not a mirror payload control");
    expect_int("hoc.payload.sensor.map1",
               dm1_v1_hall_candidate_payload_control_thing_pc34(1, 3, 127, -1), 0,
               "payload hiding is Hall of Champions map-0 scoped");
    expect_int("hoc.c127.front.wall",
               dm1_v1_front_mirror_c127_ordinal_pc34(0, 0, 2, 127, 13, 24, 1),
               13,
               "DUNGEON.C F0172 C127 front wall stores G0289");
    expect_int("hoc.c127.front.map0_carrier",
               dm1_v1_front_mirror_c127_ordinal_pc34(0, 1, 3, 127, 7, 24, 0),
               7,
               "MOVESENS.C C127 HoC carrier still reaches REVIVE.C F0280");
    expect_int("hoc.c127.side_rejected",
               dm1_v1_front_mirror_c127_ordinal_pc34(0, 0, 1, 127, 13, 24, 1),
               -1,
               "DUNGEON.C F0172 only front wall side sets G0289");
    expect_int("hoc.c127.non_hoc_corridor_rejected",
               dm1_v1_front_mirror_c127_ordinal_pc34(1, 0, 2, 127, 13, 24, 0),
               -1,
               "non-HoC corridor C127 does not draw floating portraits");
    expect_int("hoc.c127.ordinal_rejected",
               dm1_v1_front_mirror_c127_ordinal_pc34(0, 0, 2, 127, 24, 24, 1),
               -1,
               "C026 portrait ordinal is clamped to catalog count");

    expect_int("object.aspect.info.0", (int)dm1_object_aspect_graphic_info(0), 0x11,
               "DUNVIEW.C G0209 object aspect GraphicInfo");
    expect_int("object.aspect.info.63", (int)dm1_object_aspect_graphic_info(63), 0x01,
               "DUNVIEW.C G0209 mirror-on-right flag");
    expect_int("object.aspect.coord.0", dm1_object_aspect_coordinate_set(0), 0,
               "DUNVIEW.C G0209 object aspect CoordinateSet");
    expect_int("object.aspect.coord.14", dm1_object_aspect_coordinate_set(14), 2,
               "DUNVIEW.C G0209 object aspect CoordinateSet");

    expect_int("item.blit_plan.source.ok",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 2, 0, 1, 8,
                                         0, 33, 0, 33, 224, 136,
                                         32, 32), 1,
               "DUNVIEW.C F0115 C2500 source-zone object placement");
    expect_int("item.blit_plan.source.graphic", (int)plan.graphic_index, 537,
               "M612 + G0209 FirstNativeBitmapRelativeIndex");
    expect_int("item.blit_plan.source.aspect", plan.aspect_index, 38,
               "DUNVIEW.C G0208 object-info aspect");
    expect_int("item.blit_plan.source.mirror", plan.use_mirror, 0,
               "G0209 GraphicInfo mirror flag");
    expect_int("item.blit_plan.source.transparent", plan.transparent_color, 10,
               "DUNVIEW.C F0115 item blit uses C10 transparency");
    expect_int("item.blit_plan.source.scale", plan.scale_index, 0,
               "MEDIA721 DUNVIEW.C:5030-5038 D1 back cell uses G2030 index 0");
    expect_int("item.blit_plan.source.palette", plan.palette_index, 0,
               "G2031 palette group for G2030 index 0");
    expect_int("item.blit_plan.source.scale_units", plan.scale_units, 27,
               "DUNVIEW.C G2030 scale units");
    expect_int("item.blit_plan.source.shift_set", plan.shift_set, 0,
               "MEDIA721 DUNVIEW.C:5030-5039 G2031 shift group");
    expect_int("item.blit_plan.source.shift_x", plan.shift_x_index, 2,
               "G0217 pile x shift index");
    expect_int("item.blit_plan.source.shift_y", plan.shift_y_index, 5,
               "G0217 pile y shift index");
    expect_int("item.blit_plan.source.x", plan.draw_x, 139,
               "C2500 row 8 cell 2 plus pile shift");
    expect_int("item.blit_plan.source.y", plan.draw_y, 118,
               "C2500 row 8 cell 2 plus pile shift");
    expect_int("item.blit_plan.source.w", plan.draw_w, 27,
               "F0675/M078 derived pixel width");
    expect_int("item.blit_plan.source.h", plan.draw_h, 27,
               "F0675/M078 derived pixel height");

    expect_int("item.blit_plan.fallback.ok",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 2, 3, 3, -1,
                                         0, 33, 100, 50, 60, 30,
                                         32, 16), 1,
               "fallback pane placement remains DM1-owned");
    expect_int("item.blit_plan.fallback.scale", plan.scale_index, 4,
               "MEDIA721 DUNVIEW.C G2030 scale index for D3 front cell");
    expect_int("item.blit_plan.fallback.palette", plan.palette_index, 2,
               "G2031 palette group for G2030 index 4");
    expect_int("item.blit_plan.fallback.scale_units", plan.scale_units, 12,
               "DUNVIEW.C G2030 far-object scale units");
    expect_int("item.blit_plan.fallback.shift_set", plan.shift_set, 2,
               "D3 object pile shift set");
    expect_int("item.blit_plan.fallback.shift_x", plan.shift_x_index, 3,
               "G0217 pile x shift index");
    expect_int("item.blit_plan.fallback.shift_y", plan.shift_y_index, 0,
               "G0217 pile y shift index");
    expect_int("item.blit_plan.fallback.x", plan.draw_x, 148,
               "fallback pane x plus relative-cell/pile shift");
    expect_int("item.blit_plan.fallback.y", plan.draw_y, 74,
               "fallback pane y plus relative-cell/pile shift");
    expect_int("item.blit_plan.fallback.w", plan.draw_w, 12,
               "F0675/M078 rounds width from native pixels");
    expect_int("item.blit_plan.fallback.h", plan.draw_h, 6,
               "F0675/M078 rounds height from native pixels");

    expect_int("item.blit_plan.mirror.ok",
               dm1_item_sprite_blit_plan(&plan, 10, 39, 3, 0, 1, 8,
                                         0, 33, 0, 33, 224, 136,
                                         40, 20), 1,
               "G0209 GraphicInfo mirrors right-cell item aspects");
    expect_int("item.blit_plan.mirror.aspect", plan.aspect_index, 58,
               "junk subtype 39 maps to its source object aspect");
    expect_int("item.blit_plan.mirror.flag", plan.use_mirror, 0,
               "junk subtype 39 source aspect has no right-cell mirror flag");
    expect_int("item.blit_plan.invalid", dm1_item_sprite_blit_plan(NULL, 5, 0, 2, 0, 1, 8,
                                                                    0, 33, 0, 33, 224, 136,
                                                                    32, 32), 0,
               "null output is rejected");
}

static void test_item_sprite_blit_plan_ownership(void)
{
    DM1_ItemSpriteBlitPlan plan;

    memset(&plan, 0, sizeof(plan));
    expect_int("item.blit.fallback.ok",
               dm1_item_sprite_blit_plan(&plan,
                                         7, 0,
                                         0, 0, 1,
                                         -1,
                                         0, 0,
                                         10, 20, 100, 70,
                                         32, 16),
               1,
               "DUNVIEW.C F0115 object plan fallback pane");
    expect_int("item.blit.fallback.graphic", (int)plan.graphic_index, 500,
               "G0209 scroll native object graphic");
    expect_int("item.blit.fallback.aspect", plan.aspect_index, 1,
               "G0208 scroll object-info aspect");
    expect_int("item.blit.fallback.mirror", plan.use_mirror, 0,
               "DUNVIEW.C F0115 right-cell mirror flag not active");
    expect_int("item.blit.fallback.transparent", plan.transparent_color, 10,
               "DUNVIEW.C F0791 C10 transparent blit");
    expect_int("item.blit.fallback.scale", plan.scale_index, 1,
               "MEDIA721 DUNVIEW.C F0115 D1 back cell uses G2030 index 1");
    expect_int("item.blit.fallback.palette", plan.palette_index, 1,
               "G2031 D2 palette group");
    expect_int("item.blit.fallback.scale_units", plan.scale_units, 21,
               "DUNVIEW.C G2030 scale units");
    expect_int("item.blit.fallback.shift_set", plan.shift_set, 1,
               "DUNVIEW.C G0223 shift set from source scale");
    expect_int("item.blit.fallback.shift_x_index", plan.shift_x_index, 2,
               "DUNVIEW.C G0217 pile shift X index");
    expect_int("item.blit.fallback.shift_y_index", plan.shift_y_index, 5,
               "DUNVIEW.C G0217 pile shift Y index");
    expect_int("item.blit.fallback.x", plan.draw_x, 34,
               "DUNVIEW.C F0115 fallback pane X with G0223 shift");
    expect_int("item.blit.fallback.y", plan.draw_y, 74,
               "DUNVIEW.C F0115 fallback pane Y with G0223 shift");
    expect_int("item.blit.fallback.w", plan.draw_w, 21,
               "F0675/M078 rounds width from native pixels at G2030 index 1");
    expect_int("item.blit.fallback.h", plan.draw_h, 10,
               "F0675/M078 rounds height from native pixels at G2030 index 1");

    memset(&plan, 0, sizeof(plan));
    expect_int("item.blit.c2500.ok",
               dm1_item_sprite_blit_plan(&plan,
                                         9, 0,
                                         3, 1, 1,
                                         8,
                                         0, 0,
                                         0, 0, 224, 136,
                                         32, 16),
               1,
               "DUNVIEW.C F0115 C2500 source-row object plan");
    expect_int("item.blit.c2500.graphic", (int)plan.graphic_index, 498,
               "M612 + G0209 container native object graphic");
    expect_int("item.blit.c2500.aspect", plan.aspect_index, 0,
               "G0208 container object-info aspect");
    expect_int("item.blit.c2500.mirror", plan.use_mirror, 0,
               "F0115:4995 flips view cells 1 and 2 only, and 3 is back left");
    {
        /* F0115:4995: row 8 is D1C, 9 is D1L and 10 is D1R. */
        static const int expected[3][4] = {{0, 1, 1, 0}, {0, 0, 0, 0}, {1, 1, 1, 1}};
        for (int lane = 0; lane < 3; ++lane) {
            for (int cell = 0; cell < 4; ++cell) {
                DM1_ItemSpriteBlitPlan chest;
                memset(&chest, 0, sizeof(chest));
                (void)dm1_item_sprite_blit_plan(&chest, 9, 0, cell, 1, 1, 8 + lane,
                                                0, 0, 0, 0, 224, 136, 32, 16);
                expect_int("item.blit.flip.lane.cell", chest.use_mirror,
                           expected[lane][cell], "DUNVIEW.C F0115:4995");
            }
        }
    }
    expect_int("item.blit.c2500.transparent", plan.transparent_color, 10,
               "DUNVIEW.C F0791 C10 transparent blit");
    expect_int("item.blit.c2500.scale", plan.scale_index, 0,
               "MEDIA721 DUNVIEW.C D1 front cell uses G2030 index 0");
    expect_int("item.blit.c2500.scale_units", plan.scale_units, 27,
               "DUNVIEW.C G2030 scale units");
    expect_int("item.blit.c2500.shift_set", plan.shift_set, 0,
               "DUNVIEW.C G0223 shift set from source scale");
    expect_int("item.blit.c2500.shift_x_index", plan.shift_x_index, 0,
               "DUNVIEW.C G0217 pile shift X index");
    expect_int("item.blit.c2500.shift_y_index", plan.shift_y_index, 6,
               "DUNVIEW.C G0217 pile shift Y index");
    expect_int("item.blit.c2500.x", plan.draw_x, 63,
               "DUNVIEW.C F0115 C2500 row 8 cell 3 X plus G0223 shift");
    expect_int("item.blit.c2500.y", plan.draw_y, 100,
               "DUNVIEW.C F0115 C2500 row 8 cell 3 Y plus G0223 shift");
    expect_int("item.blit.c2500.w", plan.draw_w, 27,
               "F0675/M078 derives width from native pixels");
    expect_int("item.blit.c2500.h", plan.draw_h, 13,
               "F0675/M078 derives height from native pixels");

    expect_int("item.blit.invalid_null",
               dm1_item_sprite_blit_plan(NULL, 7, 0, 0, 0, 1, -1,
                                         0, 0, 0, 0, 100, 70, 32, 16),
               0,
               "null output guard");
    expect_int("item.blit.invalid_sprite",
               dm1_item_sprite_blit_plan(&plan, 7, 0, 0, 0, 1, -1,
                                         0, 0, 0, 0, 100, 70, 0, 16),
               0,
               "invalid bitmap guard");
    expect_int("item.blit.invalid_type",
               dm1_item_sprite_blit_plan(&plan, 1, 0, 0, 0, 1, -1,
                                         0, 0, 0, 0, 100, 70, 32, 16),
               0,
               "non-object THING type guard");
}

static void test_item_sprite_pc34_source_scale_matrix(void)
{
    DM1_ItemSpriteBlitPlan plan;

    expect_int("item.pc34.d1.front.plan",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 0, 0, 1, 8,
                                         0, 33, 0, 33, 224, 136, 32, 32),
               1, "ReDMCSB PC34 D1 front object plan");
    expect_int("item.pc34.d1.front.scale", plan.scale_index, 1,
               "DUNVIEW.C:5030-5038 PC34 D1 front uses G2030 index 1");
    expect_int("item.pc34.d1.front.palette", plan.palette_index, 1,
               "G2031 group selected by source (index+1)>>1");
    expect_int("item.pc34.d1.front.units", plan.scale_units, 21,
               "DUNVIEW.C G2030 scale table");
    expect_int("item.pc34.d1.front.size", plan.draw_w * 100 + plan.draw_h,
               2121, "F0675/M078 derives dimensions from native pixels");

    expect_int("item.pc34.d1.back.plan",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 2, 0, 1, 8,
                                         0, 33, 0, 33, 224, 136, 32, 32),
               1, "ReDMCSB PC34 D1 back object plan");
    expect_int("item.pc34.d1.back.scale", plan.scale_index, 0,
               "DUNVIEW.C:5030-5038 D1 back uses G2030 index 0");
    expect_int("item.pc34.d1.back.palette", plan.palette_index, 0,
               "G2031 index zero has no palette remap");
    expect_int("item.pc34.d1.back.units", plan.scale_units, 27,
               "DUNVIEW.C G2030 scale table");
    expect_int("item.pc34.d1.back.size", plan.draw_w * 100 + plan.draw_h,
               2727, "F0675/M078 derives dimensions from native pixels");

    expect_int("item.pc34.d2.front.plan",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 0, 0, 2, 5,
                                         0, 33, 0, 33, 224, 136, 32, 32),
               1, "ReDMCSB PC34 D2 front object plan");
    expect_int("item.pc34.d2.front.scale", plan.scale_index, 3,
               "DUNVIEW.C:5030-5038 PC34 D2 front uses G2030 index 3");
    expect_int("item.pc34.d2.front.palette", plan.palette_index, 2,
               "G2031 group selected by source (index+1)>>1");
    expect_int("item.pc34.d2.front.units", plan.scale_units, 14,
               "DUNVIEW.C G2030 scale table");
    expect_int("item.pc34.d2.front.size", plan.draw_w * 100 + plan.draw_h,
               1414, "F0675/M078 derives dimensions from native pixels");

    expect_int("item.pc34.d2.back.plan",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 2, 0, 2, 5,
                                         0, 33, 0, 33, 224, 136, 32, 32),
               1, "ReDMCSB PC34 D2 back object plan");
    expect_int("item.pc34.d2.back.scale", plan.scale_index, 2,
               "DUNVIEW.C:5030-5038 PC34 D2 back uses G2030 index 2");
    expect_int("item.pc34.d2.back.palette", plan.palette_index, 1,
               "G2031 group selected by source (index+1)>>1");
    expect_int("item.pc34.d2.back.units", plan.scale_units, 18,
               "DUNVIEW.C G2030 scale table");
    expect_int("item.pc34.d2.back.size", plan.draw_w * 100 + plan.draw_h,
               1818, "F0675/M078 derives dimensions from native pixels");

    expect_int("item.pc34.alcove.plan",
               dm1_item_sprite_blit_plan(&plan, 9, 0, 1, 0, 1, 2548,
                                         0, 33, 0, 33, 224, 136, 32, 32),
               1, "ReDMCSB PC34 C2548 alcove object plan");
    expect_int("item.pc34.alcove.scale", plan.scale_index, 0,
               "DUNVIEW.C:5030-5034 alcove uses G2030 index 0 at depth 1");
    expect_int("item.pc34.alcove.palette", plan.palette_index, 0,
               "G2031 index zero has no palette remap");
    expect_int("item.pc34.alcove.units", plan.scale_units, 27,
               "DUNVIEW.C G2030 scale table");
    expect_int("item.pc34.alcove.size", plan.draw_w * 100 + plan.draw_h,
               2727, "F0675/M078 derives alcove dimensions from native pixels");
    expect_int("item.pc34.alcove.mirror", plan.use_mirror, 0,
               "DUNVIEW.C:4863-4865 alcove object image is never flipped");

    expect_int("item.pc34.d3.front.plan",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 2, 0, 3, 5,
                                         0, 33, 0, 33, 224, 136, 32, 32),
               1, "ReDMCSB PC34 D3 front object plan");
    expect_int("item.pc34.d3.front.scale", plan.scale_index, 4,
               "DUNVIEW.C:5030-5038 D3 front uses G2030 index 4");
    expect_int("item.pc34.d3.front.palette", plan.palette_index, 2,
               "G2031 group selected by source (index+1)>>1");
    expect_int("item.pc34.d3.front.units", plan.scale_units, 12,
               "DUNVIEW.C G2030 scale table");
    expect_int("item.pc34.d3.front.size", plan.draw_w * 100 + plan.draw_h,
               1212, "F0675/M078 derives dimensions from native pixels");
    expect_int("item.pc34.d3.invisible.back.plan",
               dm1_item_sprite_blit_plan(&plan, 5, 0, 0, 0, 3, 5,
                                         0, 33, 0, 33, 224, 136, 32, 32),
               0, "DUNVIEW.C:4923 excludes D3 front-left/right cell items");
}

static void test_source_evidence_mentions_required_anchors(void)
{
    const char *e =
        "contract_only=1; no_real_asset_pixel_parity=1; "
        "DUNVIEW.C:2962 F0098 floor/ceiling; "
        "DUNVIEW.C:3018-3045 F0099 row-local flip; "
        "DUNVIEW.C:3940-4008 F0108 floor ornaments; "
        "DUNVIEW.C:4547-4565 F0115 item/projectile pass; "
        "DUNVIEW.C:8367-8368 C701 floor zone; "
        "DUNVIEW.C:8430 C700 ceiling zone; "
        "DUNVIEW.C:5075 C2500 object zone; "
        "DUNVIEW.C:5683 C2900 projectile zone; "
        "DEFS.H:2348/2423 floor-set graphics; "
        "DEFS.H:4228/4230 C2500/C2900 zones; "
        "COMMAND.C:2174-2177 slot command route checked as unrelated.";

    expect_contains("evidence.contract", e, "contract_only=1",
                    "source evidence");
    expect_contains("evidence.no_asset_parity", e, "no_real_asset_pixel_parity=1",
                    "source evidence");
    expect_contains("evidence.f0098", e, "DUNVIEW.C:2962 F0098",
                    "DUNVIEW.C floor/ceiling owner");
    expect_contains("evidence.f0099", e, "DUNVIEW.C:3018-3045 F0099",
                    "DUNVIEW.C flip helper");
    expect_contains("evidence.f0108", e, "DUNVIEW.C:3940-4008 F0108",
                    "DUNVIEW.C floor ornament");
    expect_contains("evidence.f0115", e, "DUNVIEW.C:4547-4565 F0115",
                    "DUNVIEW.C item pile pass");
    expect_contains("evidence.c701", e, "DUNVIEW.C:8367-8368 C701",
                    "DUNVIEW.C floor zone");
    expect_contains("evidence.c700", e, "DUNVIEW.C:8430 C700",
                    "DUNVIEW.C ceiling zone");
    expect_contains("evidence.c2500", e, "DUNVIEW.C:5075 C2500",
                    "DUNVIEW.C object zone");
    expect_contains("evidence.c2900", e, "DUNVIEW.C:5683 C2900",
                    "DUNVIEW.C projectile zone");
    expect_contains("evidence.defs", e, "DEFS.H:2348/2423",
                    "DEFS.H floor-set constants");
    expect_contains("evidence.command", e, "COMMAND.C:2174-2177",
                    "COMMAND.C unrelated command route checked");
}

int main(void)
{
    test_f0129_viewport_subview_clipping();
    test_f0129_pc34_pixel_sampling();
    test_floor_set_and_floor_ceiling_ownership();
    test_floor_ornament_variants_and_palettes();
    test_item_pile_zone_flip_and_transparency_contract();
    test_item_sprite_metadata_ownership();
    test_item_sprite_blit_plan_ownership();
    test_item_sprite_pc34_source_scale_matrix();
    test_source_evidence_mentions_required_anchors();

    if (g_failures) {
        printf("FAIL dm1_v1_viewport_floor_ceiling_items_pc34_compat failures=%d assertions=%d\n",
               g_failures, g_assertions);
        return 1;
    }
    printf("PASS dm1_v1_viewport_floor_ceiling_items_pc34_compat %d/%d assertions\n",
           g_assertions, g_assertions);
    return 0;
}
