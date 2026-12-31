/*
 * CTest integration test for DM1 V1 projectile/explosion viewport rendering.
 *
 * Verifies source-locked data tables and rendering queries against ReDMCSB
 * DUNVIEW.C F0115, DUNGEON.C F0142, and DEFS.H constants.
 */

#include "dm1_v1_projectile_explosion_render_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_dungeon_square_structs_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_projectile_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;

static unsigned short make_thing(int type, int index, int cell) {
    return (unsigned short)(((cell & 3) << 14) |
                            ((type & 15) << 10) |
                            (index & 0x03ff));
}

#define ASSERT_EQ(actual, expected, label) do { \
    int _a = (actual), _e = (expected); \
    if (_a != _e) { \
        fprintf(stderr, "FAIL %s: expected %d, got %d\n", label, _e, _a); \
        ++g_failures; \
    } \
} while(0)

#define ASSERT_NE(actual, unexpected, label) do { \
    int _a = (actual), _u = (unexpected); \
    if (_a == _u) { \
        fprintf(stderr, "FAIL %s: unexpected %d\n", label, _u); \
        ++g_failures; \
    } \
} while(0)

#define ASSERT_GE(actual, lower, label) do { \
    int _a = (actual), _l = (lower); \
    if (_a < _l) { \
        fprintf(stderr, "FAIL %s: %d < %d\n", label, _a, _l); \
        ++g_failures; \
    } \
} while(0)

#define ASSERT_LE(actual, upper, label) do { \
    int _a = (actual), _u = (upper); \
    if (_a > _u) { \
        fprintf(stderr, "FAIL %s: %d > %d\n", label, _a, _u); \
        ++g_failures; \
    } \
} while(0)

#define ASSERT_TRUE(cond, label) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s\n", label); \
        ++g_failures; \
    } \
} while(0)


/* ── Test: Projectile aspect table dimensions ────────────────────── */

static void test_projectile_aspect_table(void) {
    int i;
    printf("  projectile aspect table...\n");
    for (i = 0; i < DM1_PROJECTILE_ASPECT_COUNT; ++i) {
        int t = dm1_v1_projectile_aspect_type(i);
        ASSERT_GE(t, 0, "aspect type >= 0");
        ASSERT_LE(t, 3, "aspect type <= 3");
    }
    /* Out of range returns -1 */
    ASSERT_EQ(dm1_v1_projectile_aspect_type(-1), -1, "aspect type -1");
    ASSERT_EQ(dm1_v1_projectile_aspect_type(14), -1, "aspect type 14");
}


/* ── Test: Projectile graphic index ranges ───────────────────────── */

static void test_projectile_graphic_indices(void) {
    int aspect, dir;
    printf("  projectile graphic indices...\n");
    for (aspect = 0; aspect < DM1_PROJECTILE_ASPECT_COUNT; ++aspect) {
        for (dir = 0; dir < 4; ++dir) {
            int gfx = dm1_v1_projectile_graphic_index(aspect, dir);
            char label[64];
            snprintf(label, sizeof(label), "gfx[%d][%d] range", aspect, dir);
            ASSERT_GE(gfx, DM1_GFX_FIRST_PROJECTILE, label);
            /* Max projectile bitmap = 454 + 31 + 2 = 487, but we only
             * go up to 485 (486 is first explosion).  Verify < 486. */
            ASSERT_LE(gfx, DM1_GFX_FIRST_EXPLOSION - 1, label);
        }
    }
    /* Out of range */
    ASSERT_EQ(dm1_v1_projectile_graphic_index(-1, 0), -1, "gfx[-1]");
    ASSERT_EQ(dm1_v1_projectile_graphic_index(14, 0), -1, "gfx[14]");
}


/* ── Test: Projectile bitmap deltas match aspect type rules ──────── */

static void test_projectile_bitmap_deltas(void) {
    int i;
    printf("  projectile bitmap deltas...\n");

    /* Type 3 (no back, no rotation) always delta=0 */
    for (i = 10; i <= 13; ++i) {
        ASSERT_EQ(dm1_v1_projectile_aspect_type(i), 3, "type3 aspect");
        ASSERT_EQ(dm1_v1_projectile_bitmap_delta(i, 0), 0, "type3 delta dir0");
        ASSERT_EQ(dm1_v1_projectile_bitmap_delta(i, 1), 0, "type3 delta dir1");
        ASSERT_EQ(dm1_v1_projectile_bitmap_delta(i, 2), 0, "type3 delta dir2");
        ASSERT_EQ(dm1_v1_projectile_bitmap_delta(i, 3), 0, "type3 delta dir3");
    }

    /* Type 2 (no back, rotation): delta=1 for perpendicular, 0 for parallel */
    ASSERT_EQ(dm1_v1_projectile_aspect_type(3), 2, "lightning type2");
    ASSERT_EQ(dm1_v1_projectile_bitmap_delta(3, 0), 0, "type2 delta dir0");
    ASSERT_EQ(dm1_v1_projectile_bitmap_delta(3, 1), 1, "type2 delta dir1");
    ASSERT_EQ(dm1_v1_projectile_bitmap_delta(3, 2), 0, "type2 delta dir2");
    ASSERT_EQ(dm1_v1_projectile_bitmap_delta(3, 3), 1, "type2 delta dir3");

    /* Type 0 (has back, rotation): delta=2 for perpendicular */
    ASSERT_EQ(dm1_v1_projectile_aspect_type(0), 1, "arrow type");
    /* arrow is actually type 1 due to GraphicInfo 0x0011 & 3 = 1; skip */
}


/* ── Test: Specific projectile subtype->aspect mapping ───────────── */

static void test_projectile_subtype_mapping(void) {
    printf("  projectile subtype mapping...\n");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_FIREBALL),
              DM1_PROJ_ASPECT_FIREBALL, "F0142 fireball->10");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_SLIME),
              DM1_PROJ_ASPECT_SLIME, "F0142 slime->12");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_LIGHTNING_BOLT),
              DM1_PROJ_ASPECT_LIGHTNING_BOLT, "F0142 lightning->3");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_POISON_BOLT),
              DM1_PROJ_ASPECT_POISON, "F0142 poison_bolt->13");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_POISON_CLOUD),
              DM1_PROJ_ASPECT_POISON, "F0142 poison_cloud->13");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_HARM_NON_MATERIAL),
              DM1_PROJ_ASPECT_DEFAULT, "F0142 harm->11");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_OPEN_DOOR),
              DM1_PROJ_ASPECT_DEFAULT, "F0142 open-door->11");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_KINETIC_ARROW),
              0, "F0142 kinetic->0");
    ASSERT_EQ(F0142_DUNGEON_GetProjectileAspect(-1),
              0, "F0142 invalid->0");

    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_FIREBALL),
              DM1_PROJ_ASPECT_FIREBALL, "fireball->10");
    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_SLIME),
              DM1_PROJ_ASPECT_SLIME, "slime->12");
    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_LIGHTNING_BOLT),
              DM1_PROJ_ASPECT_LIGHTNING_BOLT, "lightning->3");
    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_POISON_BOLT),
              DM1_PROJ_ASPECT_POISON, "poison_bolt->13");
    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_POISON_CLOUD),
              DM1_PROJ_ASPECT_POISON, "poison_cloud->13");
    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_HARM_NON_MATERIAL),
              DM1_PROJ_ASPECT_DEFAULT, "harm->11");
    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_KINETIC_ARROW),
              0, "kinetic->0");
    ASSERT_EQ(dm1_v1_projectile_subtype_to_aspect(PROJECTILE_SUBTYPE_FIREBALL),
              F0142_DUNGEON_GetProjectileAspect(PROJECTILE_SUBTYPE_FIREBALL),
              "compat helper aliases F0142");

    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_FIREBALL),
              DM1_GFX_FIRST_PROJECTILE + 28, "fireball subtype gfx");
    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_SLIME),
              DM1_GFX_FIRST_PROJECTILE + 30, "slime subtype gfx");
    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_LIGHTNING_BOLT),
              DM1_GFX_FIRST_PROJECTILE + 9, "lightning subtype gfx");
    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_POISON_BOLT),
              DM1_GFX_FIRST_PROJECTILE + 31, "poison bolt subtype gfx");
    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_POISON_CLOUD),
              DM1_GFX_FIRST_PROJECTILE + 31, "poison cloud subtype gfx");
    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_HARM_NON_MATERIAL),
              DM1_GFX_FIRST_PROJECTILE + 29, "harm subtype gfx");
    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_OPEN_DOOR),
              DM1_GFX_FIRST_PROJECTILE + 29, "open-door subtype gfx");
    ASSERT_EQ(dm1_v1_projectile_subtype_graphic_index(PROJECTILE_SUBTYPE_KINETIC_ARROW),
              DM1_GFX_FIRST_PROJECTILE, "kinetic subtype gfx");
}

static void test_f0142_signed_projectile_aspect_contract(void) {
    int potionAspect;

    printf("  F0142 signed projectile aspect contract...\n");

    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_FIREBALL, -1, -1, 0),
              -(DM1_PROJ_ASPECT_FIREBALL + 1),
              "fireball returns negative projectile-aspect ordinal");
    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_LIGHTNING_BOLT, -1, -1, 0),
              -(DM1_PROJ_ASPECT_LIGHTNING_BOLT + 1),
              "lightning returns negative projectile-aspect ordinal");
    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_POISON_CLOUD, -1, -1, 0),
              -(DM1_PROJ_ASPECT_POISON + 1),
              "poison cloud returns negative projectile-aspect ordinal");
    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_OPEN_DOOR, -1, -1, 0),
              -(DM1_PROJ_ASPECT_DEFAULT + 1),
              "open-door returns default negative projectile-aspect ordinal");
    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_KINETIC_ARROW, -1, -1, 0),
              -1,
              "kinetic arrow returns first projectile-aspect ordinal");

    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_KINETIC_ARROW,
                  THING_TYPE_WEAPON, 8, 2),
              -2,
              "weapon M066 ordinal remains negative");

    potionAspect = dm1_item_aspect_index(THING_TYPE_POTION, 0);
    ASSERT_TRUE(potionAspect >= 0, "potion object aspect exists");
    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_KINETIC_ARROW,
                  THING_TYPE_POTION, 0, 0),
              potionAspect,
              "ordinary object returns G0237 object-aspect index");

    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_KINETIC_ARROW,
                  THING_TYPE_WEAPON, 8, DM1_PROJECTILE_ASPECT_COUNT + 1),
              DM1_F0142_INVALID_PROJECTILE_ASPECT_PC34,
              "out-of-range weapon projectile ordinal fails closed");
    ASSERT_EQ(dm1_v1_f0142_get_projectile_aspect_pc34(
                  PROJECTILE_SUBTYPE_KINETIC_ARROW,
                  THING_TYPE_POTION, 99, 0),
              DM1_F0142_INVALID_PROJECTILE_ASPECT_PC34,
              "unresolved object aspect fails closed");
}

/* ReDMCSB DUNGEON.C F0142 and DUNVIEW.C F0115:5891-5900: a live thrown
 * Slot is not always a 454.. projectile bitmap.  This verifies the same
 * G0237/G0209 object-material handoff without fabricating any pixels. */
static void test_thrown_object_material_resolution(void) {
    DM1_ProjectileMaterialResolutionPc34 resolution;
    DM1_ThrownObjectProjectileBlitPlanPc34 blit;

    printf("  thrown object material resolution...\n");
    ASSERT_TRUE(dm1_v1_projectile_material_resolve_pc34(
                    PROJECTILE_SUBTYPE_KINETIC_ARROW,
                    THING_TYPE_POTION, 0, 0, &resolution),
                "ordinary thrown potion resolves original object material");
    ASSERT_EQ(resolution.valid, 1, "potion resolution valid");
    ASSERT_EQ(resolution.uses_object_aspect, 1, "potion uses F0115 object route");
    ASSERT_EQ(resolution.aspect_index,
              dm1_item_aspect_index(THING_TYPE_POTION, 0),
              "potion uses G0237 object aspect");
    ASSERT_EQ(resolution.graphic_index,
              (int)dm1_item_sprite_index(THING_TYPE_POTION, 0),
              "potion uses M612 original graphic");
    ASSERT_TRUE(resolution.graphic_index >= DM1_GRAPHIC_FIRST_OBJECT,
                "potion never falls back to M613 projectile bank");

    ASSERT_TRUE(dm1_v1_thrown_object_projectile_blit_plan_pc34(
                    &blit, resolution.graphic_index, resolution.aspect_index,
                    1, 2, 0, 2, 0, 0, 224, 136, 16, 16),
                "object projectile gets C2900 placement plan");
    ASSERT_EQ(blit.transparent_color, 10, "object projectile keeps C10");
    ASSERT_EQ(blit.uses_source_row, 1, "object projectile uses C2900 row");
    ASSERT_TRUE(blit.draw_x >= -15 && blit.draw_x < 224,
                "object projectile C2900 X is viewport bounded");

    ASSERT_TRUE(dm1_v1_thrown_object_projectile_blit_plan_pc34(
                    &blit, (int)dm1_object_aspect_graphic_index(63), 63,
                    2, 0, -1, 6, 0, 0, 224, 136, 16, 16),
                "D2L thrown object uses its real C2900 row");
    ASSERT_EQ(blit.use_mirror, 0,
              "D2L does not mirror a G0209 right-facing object aspect");
    ASSERT_EQ(blit.source_scale_index, 4,
              "D2L preserves its D2 back-row object scale");
    ASSERT_EQ(blit.draw_x, 7,
              "D2L uses C2900 row 6 cell 0, not a pane fallback");

    ASSERT_TRUE(dm1_v1_thrown_object_projectile_blit_plan_pc34(
                    &blit, (int)dm1_object_aspect_graphic_index(63), 63,
                    2, 0, 1, 7, 0, 0, 224, 136, 16, 16),
                "D2R thrown object uses its real C2900 row");
    ASSERT_EQ(blit.use_mirror, 1,
              "D2R mirrors the G0209 right-facing object aspect");
    ASSERT_EQ(blit.source_scale_index, 4,
              "D2R preserves its D2 back-row object scale");
    ASSERT_EQ(blit.draw_x, 168,
              "D2R uses C2900 row 7 cell 0, not a pane fallback");

    ASSERT_TRUE(dm1_v1_thrown_object_projectile_blit_plan_pc34(
                    &blit, (int)dm1_object_aspect_graphic_index(63), 63,
                    0, 0, 0, 11, 0, 0, 224, 136, 16, 16),
                "D0C thrown object uses F0127 C2900 row 11");
    ASSERT_EQ(blit.source_scale_index, 0,
              "D0C retains the original native object scale");
    ASSERT_EQ(blit.draw_x, 60,
              "D0C uses C2900 row 11 cell 0 without a pane fallback");
    ASSERT_EQ(blit.draw_y, 35,
              "D0C uses the original C2900 baseline");

    ASSERT_TRUE(dm1_v1_projectile_material_resolve_pc34(
                    PROJECTILE_SUBTYPE_KINETIC_ARROW,
                    THING_TYPE_WEAPON, 8, 2, &resolution),
                "weapon projectile aspect resolves");
    ASSERT_EQ(resolution.uses_object_aspect, 0,
              "weapon M066 aspect retains projectile material route");
    ASSERT_EQ(resolution.graphic_index,
              dm1_v1_projectile_graphic_index(1, 0),
              "weapon M066 ordinal maps to G0210 projectile art");

    ASSERT_TRUE(!dm1_v1_projectile_material_resolve_pc34(
                     PROJECTILE_SUBTYPE_KINETIC_ARROW,
                     THING_TYPE_POTION, 99, 0, &resolution),
                "unresolvable carried Slot fails closed");

    ASSERT_TRUE(dm1_v1_projectile_material_resolve_pc34(
                    PROJECTILE_SUBTYPE_KINETIC_ARROW,
                    -1, -1, 0, &resolution),
                "spell projectile resolves only without an associated object");
    ASSERT_EQ(resolution.uses_object_aspect, 0,
              "empty Slot retains the native M613 projectile route");
    ASSERT_EQ(resolution.graphic_index,
              dm1_v1_projectile_graphic_index(0, 0),
              "empty Slot uses the original M613 projectile graphic");
}


/* ── Test: Projectile depth scaling ──────────────────────────────── */

static void test_projectile_scale(void) {
    printf("  projectile depth scaling...\n");
    /* D0 closest: scale = 32 (native) regardless of sub-cell */
    ASSERT_EQ(dm1_v1_projectile_scale_units(0, -1), 32, "D0 scale");
    ASSERT_EQ(dm1_v1_projectile_scale_units(0, 0), 32, "D0 cell0");
    ASSERT_EQ(dm1_v1_projectile_scale_units(0, 3), 32, "D0 cell3");

    /* Greater depth: scale decreases */
    ASSERT_TRUE(dm1_v1_projectile_scale_units(1, 2) > dm1_v1_projectile_scale_units(2, 2),
                "D1 > D2 scale");
    ASSERT_TRUE(dm1_v1_projectile_scale_units(2, 2) > dm1_v1_projectile_scale_units(3, 2),
                "D2 > D3 scale");

    /* Front row cells (2,3) get slightly larger scale than back (0,1) */
    ASSERT_GE(dm1_v1_projectile_scale_units(2, 2),
              dm1_v1_projectile_scale_units(2, 0),
              "front >= back scale D2");
}

static void test_projectile_d4_far_box(void) {
    int lx = 0, ly = 0, lw = 0, lh = 0;
    int cx = 0, cy = 0, cw = 0, ch = 0;
    int rx = 0, ry = 0, rw = 0, rh = 0;
    printf("  projectile D4 far boxes...\n");

    ASSERT_EQ(dm1_v1_projectile_d4_far_box(-2, &lx, &ly, &lw, &lh), 0,
              "D4 rejects outside left lane");
    ASSERT_EQ(dm1_v1_projectile_d4_far_box(2, &rx, &ry, &rw, &rh), 0,
              "D4 rejects outside right lane");
    ASSERT_EQ(dm1_v1_projectile_d4_far_box(-1, &lx, &ly, &lw, &lh), 1,
              "D4 left box exists");
    ASSERT_EQ(dm1_v1_projectile_d4_far_box(0, &cx, &cy, &cw, &ch), 1,
              "D4 center box exists");
    ASSERT_EQ(dm1_v1_projectile_d4_far_box(1, &rx, &ry, &rw, &rh), 1,
              "D4 right box exists");
    ASSERT_EQ(lx, 78, "D4 left x");
    ASSERT_EQ(cx, 108, "D4 center x");
    ASSERT_EQ(rx, 138, "D4 right x");
    ASSERT_EQ(ly, 42, "D4 left y");
    ASSERT_EQ(cy, 42, "D4 center y");
    ASSERT_EQ(ry, 42, "D4 right y");
    ASSERT_EQ(lw, 10, "D4 width");
    ASSERT_EQ(cw, 10, "D4 center width");
    ASSERT_EQ(rw, 10, "D4 right width");
    ASSERT_EQ(lh, 8, "D4 height");
    ASSERT_EQ(ch, 8, "D4 center height");
    ASSERT_EQ(rh, 8, "D4 right height");
    ASSERT_TRUE(lx < cx && cx < rx, "D4 boxes stay left-center-right");
}

static void test_projectile_renderable_and_effect_particle(void) {
    uint32_t color = 0;
    float size = 0.0f;
    printf("  projectile renderable and effect particle...\n");

    ASSERT_EQ(dm1_v1_projectile_renderable_pc34(0, DM1_GFX_FIRST_PROJECTILE),
              0, "no projectile count is not renderable");
    ASSERT_EQ(dm1_v1_projectile_renderable_pc34(1, -1),
              0, "missing projectile graphic is not renderable");
    ASSERT_EQ(dm1_v1_projectile_renderable_pc34(1, DM1_GFX_FIRST_PROJECTILE),
              1, "projectile count plus graphic is renderable");

    ASSERT_EQ(dm1_v1_projectile_effect_particle_pc34(
                  PROJECTILE_SUBTYPE_LIGHTNING_BOLT, &color, &size),
              1, "lightning effect particle");
    ASSERT_EQ((int)color, (int)0x00ffffffu, "lightning effect color");
    ASSERT_EQ((int)(size * 10.0f), 10, "lightning effect size");

    ASSERT_EQ(dm1_v1_projectile_effect_particle_pc34(
                  PROJECTILE_SUBTYPE_POISON_BOLT, &color, &size),
              1, "poison effect particle");
    ASSERT_EQ((int)color, (int)0x00ff00ffu, "poison effect color");
    ASSERT_EQ((int)(size * 10.0f), 20, "poison effect size");

    ASSERT_EQ(dm1_v1_projectile_effect_particle_pc34(
                  PROJECTILE_SUBTYPE_FIREBALL, &color, &size),
              1, "fireball/default effect particle");
    ASSERT_EQ((int)color, (int)0xffaa00ffu, "fireball/default effect color");
    ASSERT_EQ((int)(size * 10.0f), 20, "fireball/default effect size");
}

static void test_f0115_thing_layer_receipt(void) {
    DM1_F0115ThingLayerReceiptPc34 receipt;
    unsigned short chain[] = {
        (unsigned short)((THING_TYPE_SENSOR << 10) | 2),
        (unsigned short)((THING_TYPE_WEAPON << 10) | 7),
        (unsigned short)((THING_TYPE_PROJECTILE << 10) | 3),
        (unsigned short)(((THING_TYPE_EXPLOSION << 10) | 1) |
                         (unsigned short)(2u << 14)),
        (unsigned short)((THING_TYPE_GROUP << 10) | 4),
        THING_ENDOFLIST
    };

    printf("  F0115 thing layer receipt...\n");

    memset(&receipt, 0, sizeof(receipt));
    ASSERT_EQ(dm1_v1_f0115_thing_layer_receipt_pc34(
                  chain, 6, -1, 0, &receipt), 1,
              "runtime-only F0115 receipt builds");
    ASSERT_EQ(receipt.valid, 1, "runtime-only F0115 receipt valid");
    ASSERT_EQ(receipt.items, 1, "runtime-only receipt counts floor item");
    ASSERT_EQ(receipt.groups, 1, "runtime-only receipt counts group");
    ASSERT_EQ(receipt.drawableTotal, 2,
              "runtime-only receipt drawable total excludes controls/effects");
    ASSERT_EQ(receipt.sensors, 1, "runtime-only receipt reports sensor");
    ASSERT_EQ(receipt.projectiles, 0,
              "runtime-only receipt ignores static projectile refs");
    ASSERT_EQ(receipt.explosions, 0,
              "runtime-only receipt ignores static explosion refs");
    ASSERT_EQ(receipt.ignoredStaticEffects, 2,
              "runtime-only receipt reports ignored static effects");
    ASSERT_EQ(receipt.firstItemThing, chain[1],
              "runtime-only receipt first item thing");

    memset(&receipt, 0, sizeof(receipt));
    ASSERT_EQ(dm1_v1_f0115_thing_layer_receipt_pc34(
                  chain, 6, -1, 1, &receipt), 1,
              "source F0115 static-effect receipt builds");
    ASSERT_EQ(receipt.projectiles, 1,
              "source F0115 receipt counts projectile layer");
    ASSERT_EQ(receipt.explosions, 1,
              "source F0115 receipt counts explosion layer");
    ASSERT_EQ(receipt.drawableTotal, 4,
              "source F0115 receipt drawable total includes static effects");
    ASSERT_EQ(receipt.firstProjectileThing, chain[2],
              "source F0115 receipt first projectile thing");
    ASSERT_EQ(receipt.firstExplosionThing, chain[3],
              "source F0115 receipt first explosion thing");

    memset(&receipt, 0, sizeof(receipt));
    ASSERT_EQ(dm1_v1_f0115_thing_layer_receipt_pc34(
                  chain, 6, 2, 1, &receipt), 1,
              "view-cell F0115 receipt builds");
    ASSERT_EQ(receipt.total, 1,
              "view-cell receipt filters to matching cell");
    ASSERT_EQ(receipt.drawableTotal, 1,
              "view-cell drawable total follows matching effect");
    ASSERT_EQ(receipt.explosions, 1,
              "view-cell receipt keeps matching explosion");
}

static void test_f0115_runtime_summary(void) {
    DM1_F0115RuntimeSummaryPc34 summary;
    unsigned short chain[] = {
        (unsigned short)((THING_TYPE_SENSOR << 10) | 2),
        (unsigned short)((THING_TYPE_WEAPON << 10) | 7),
        (unsigned short)((THING_TYPE_GROUP << 10) | 4),
        (unsigned short)((THING_TYPE_PROJECTILE << 10) | 3),
        THING_ENDOFLIST
    };

    printf("  F0115 runtime summary...\n");
    memset(&summary, 0, sizeof(summary));
    ASSERT_EQ(dm1_v1_f0115_runtime_summary_pc34(
                  chain, 5, 2, 3, &summary), 1,
              "runtime summary builds");
    ASSERT_EQ(summary.valid, 1, "runtime summary valid");
    ASSERT_EQ(summary.items, 1, "runtime summary retains item");
    ASSERT_EQ(summary.groups, 1, "runtime summary retains group");
    ASSERT_EQ(summary.sensors, 1, "runtime summary retains sensor");
    ASSERT_EQ(summary.projectiles, 2,
              "runtime summary uses live projectiles only");
    ASSERT_EQ(summary.explosions, 3,
              "runtime summary uses live explosions only");
    ASSERT_EQ(summary.total, 7,
              "runtime summary joins static drawable and live layers");

    ASSERT_EQ(dm1_v1_f0115_runtime_summary_pc34(
                  chain, 5, -1, 0, &summary), 0,
              "runtime summary rejects negative live count");
    ASSERT_EQ(summary.valid, 0,
              "rejected runtime summary clears output");
    ASSERT_EQ(dm1_v1_f0115_runtime_summary_pc34(
                  NULL, 1, 0, 0, &summary), 0,
              "runtime summary rejects missing static chain");
}

static void test_f0115_runtime_instance_summary(void) {
    unsigned short things[1] = { 0x1001u };
    struct ProjectileList_Compat projectiles;
    struct ExplosionList_Compat explosions;
    DM1_F0115RuntimeInstanceInputPc34 input;
    DM1_F0115RuntimeSummaryPc34 summary;

    memset(&projectiles, 0, sizeof(projectiles));
    memset(&explosions, 0, sizeof(explosions));
    memset(&input, 0, sizeof(input));
    projectiles.count = 3;
    projectiles.entries[0].slotIndex = 0;
    projectiles.entries[0].reserved3 = 1;
    projectiles.entries[0].mapIndex = 2;
    projectiles.entries[0].mapX = 4;
    projectiles.entries[0].mapY = 5;
    projectiles.entries[1] = projectiles.entries[0];
    projectiles.entries[1].slotIndex = 1;
    projectiles.entries[1].mapX = 6;
    projectiles.entries[2] = projectiles.entries[0];
    projectiles.entries[2].slotIndex = 2;
    projectiles.entries[2].reserved3 = 0;

    explosions.count = 3;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].explosionType = 4;
    explosions.entries[0].mapIndex = 2;
    explosions.entries[0].mapX = 4;
    explosions.entries[0].mapY = 5;
    explosions.entries[1] = explosions.entries[0];
    explosions.entries[1].slotIndex = 1;
    explosions.entries[1].explosionType = -1;
    explosions.entries[2] = explosions.entries[0];
    explosions.entries[2].slotIndex = 2;
    explosions.entries[2].mapY = 6;

    input.thingRefs = things;
    input.thingCount = 1;
    input.projectiles = &projectiles;
    input.explosions = &explosions;
    input.mapIndex = 2;
    input.mapX = 4;
    input.mapY = 5;
    ASSERT_EQ(dm1_v1_f0115_runtime_instance_summary_pc34(&input, &summary), 1,
              "F0115 typed runtime instance summary builds");
    ASSERT_EQ(summary.projectiles, 1,
              "F0115 typed runtime summary filters inactive and off-square projectiles");
    ASSERT_EQ(summary.explosions, 1,
              "F0115 typed runtime summary filters invalid and off-square explosions");
}

static int mirror_text_ordinal(void *unused, int index) {
    (void)unused;
    return index == 0 ? 17 : -1;
}

static void test_f0115_runtime_summary_from_world(void) {
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct GameWorld_Compat world;
    unsigned char squareData[1] = { DUNGEON_SQUARE_MASK_THING_LIST };
    unsigned short columnFirstThing[1] = { 0 };
    unsigned short squareFirstThings[1];
    unsigned char groupRaw[16];
    unsigned char weaponRaw[16];
    unsigned short groupThing = make_thing(THING_TYPE_GROUP, 0, 0);
    unsigned short weaponThing = make_thing(THING_TYPE_WEAPON, 0, 0);
    DM1_F0115RuntimeSummaryPc34 summary;

    printf("  F0115 world summary...\n");
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&map, 0, sizeof(map));
    memset(&tiles, 0, sizeof(tiles));
    memset(&things, 0, sizeof(things));
    memset(&world, 0, sizeof(world));
    memset(groupRaw, 0, sizeof(groupRaw));
    memset(weaponRaw, 0, sizeof(weaponRaw));

    map.width = 1;
    map.height = 1;
    tiles.squareData = squareData;
    tiles.squareCount = 1;
    dungeon.header.mapCount = 1;
    dungeon.maps = &map;
    dungeon.tiles = &tiles;
    dungeon.tilesLoaded = 1;
    dungeon.columnsCumulativeSquareFirstThingCount = columnFirstThing;
    dungeon.dungeonColumnCount = 1;
    squareFirstThings[0] = groupThing;
    groupRaw[0] = (unsigned char)(weaponThing & 0xffu);
    groupRaw[1] = (unsigned char)(weaponThing >> 8);
    weaponRaw[0] = (unsigned char)(THING_ENDOFLIST & 0xffu);
    weaponRaw[1] = (unsigned char)(THING_ENDOFLIST >> 8);
    things.loaded = 1;
    things.squareFirstThings = squareFirstThings;
    things.squareFirstThingCount = 1;
    things.rawThingData[THING_TYPE_GROUP] = groupRaw;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    things.rawThingData[THING_TYPE_WEAPON] = weaponRaw;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    world.dungeon = &dungeon;
    world.things = &things;
    world.projectiles.count = 1;
    world.projectiles.entries[0].slotIndex = 0;
    world.projectiles.entries[0].reserved3 = 1;
    world.projectiles.entries[0].mapIndex = 0;
    world.projectiles.entries[0].mapX = 0;
    world.projectiles.entries[0].mapY = 0;
    world.explosions.count = 1;
    world.explosions.entries[0].slotIndex = 0;
    world.explosions.entries[0].reserved0 = 1;
    world.explosions.entries[0].explosionType = 0;
    world.explosions.entries[0].mapIndex = 0;
    world.explosions.entries[0].mapX = 0;
    world.explosions.entries[0].mapY = 0;

    ASSERT_EQ(dm1_v1_f0115_runtime_summary_from_world_pc34(
                  &world, 0, 0, 0, &summary), 1,
              "F0115 world summary builds through M10 SFT accessors");
    ASSERT_EQ(summary.groups, 1,
              "F0115 world summary retains M10 group chain entry");
    ASSERT_EQ(summary.items, 1,
              "F0115 world summary retains M10 weapon chain entry");
    ASSERT_EQ(summary.projectiles, 1,
              "F0115 world summary includes active local projectile");
    ASSERT_EQ(summary.explosions, 1,
              "F0115 world summary includes active local explosion");
    ASSERT_EQ(summary.total, 4,
              "F0115 world summary joins M10 static and live layers");

    /* F0172 skips corridor text, including a match in the mirror catalog.
     * Hold the compact C02 -> C05 chain fixed and vary only wall status. */
    {
        static const unsigned char surfaces[] = {
            DUNGEON_ELEMENT_WALL << 5, DUNGEON_ELEMENT_FAKEWALL << 5,
            (DUNGEON_ELEMENT_FAKEWALL << 5) | DM1_FAKEWALL_OPEN,
            DUNGEON_ELEMENT_CORRIDOR << 5
        };
        struct DungeonTextString_Compat text = {0};
        unsigned char textRaw[4] = {(unsigned char)weaponThing, (unsigned char)(weaponThing >> 8)};
        text.next = weaponThing;
        squareFirstThings[0] = make_thing(THING_TYPE_TEXTSTRING, 0, 0);
        things.rawThingData[THING_TYPE_TEXTSTRING] = textRaw;
        things.thingCounts[THING_TYPE_TEXTSTRING] = 1;
        things.textStrings = &text;
        things.textStringCount = 1;
        for (unsigned i = 0; i < sizeof(surfaces) / sizeof(surfaces[0]); ++i) {
            DM1_F0115WorldCandidatesPc34 candidates;
            squareData[0] = DUNGEON_SQUARE_MASK_THING_LIST | surfaces[i];
            ASSERT_EQ(dm1_v1_f0115_world_candidates_pc34(&world, 0, 0, 0,
                          mirror_text_ordinal, NULL, &candidates), 1,
                      "F0172 reads the text and floor Thing from the same chain");
            ASSERT_EQ(candidates.staticReceipt.ignoredHallPayloadItems, i < 2,
                      "wall and closed fake wall protect mirror inventory");
            ASSERT_EQ(candidates.itemCount, i >= 2,
                      "floor text permits a normal item on a traversable square");
        }
    }
}

static const char* dm1_pc34_dungeon_dat_path(void) {
    static char path[2048];
    const char* root = getenv("FIRESTAFF_DM1_DATA_DIR");

    if (!root || !root[0]) return NULL;
    snprintf(path, sizeof(path), "%s/DUNGEON.DAT", root);
    return path;
}

static void test_f0115_world_candidates_real_pc34_data(void) {
    const char* path = dm1_pc34_dungeon_dat_path();
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct GameWorld_Compat world;
    int sawChain = 0;
    int sawDrawableCandidate = 0;
    int mapIndex;

    printf("  F0115 world candidates with PC34 corpus...\n");
    if (!path) {
        puts("  SKIP: FIRESTAFF_DM1_DATA_DIR is not selected");
        return;
    }
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&things, 0, sizeof(things));
    memset(&world, 0, sizeof(world));
    if (!F0500_DUNGEON_LoadDatHeader_Compat(path, &dungeon) ||
        !F0502_DUNGEON_LoadTileData_Compat(path, &dungeon) ||
        !F0504_DUNGEON_LoadThingData_Compat(path, &dungeon, &things)) {
        fputs("configured PC34 DUNGEON.DAT is unavailable\n", stderr);
        ASSERT_EQ(0, 1, "configured PC34 corpus loads");
        F0504_DUNGEON_FreeThingData_Compat(&things);
        F0500_DUNGEON_FreeDatHeader_Compat(&dungeon);
        return;
    }
    world.dungeon = &dungeon;
    world.things = &things;
    for (mapIndex = 0; mapIndex < (int)dungeon.header.mapCount; ++mapIndex) {
        const struct DungeonMapDesc_Compat* map = &dungeon.maps[mapIndex];
        int x;
        for (x = 0; x < (int)map->width; ++x) {
            int y;
            for (y = 0; y < (int)map->height; ++y) {
                DM1_F0115WorldCandidatesPc34 candidates;
                if (!dm1_v1_f0115_world_candidates_pc34(
                        &world, mapIndex, x, y, NULL, NULL, &candidates) ||
                    candidates.chainCount == 0) {
                    continue;
                }
                sawChain = 1;
                if (candidates.groupCount > 0 || candidates.itemCount > 0) {
                    sawDrawableCandidate = 1;
                    break;
                }
            }
            if (sawDrawableCandidate) break;
        }
        if (sawDrawableCandidate) break;
    }
    ASSERT_EQ(sawChain, 1, "PC34 corpus yields a compact SFT chain");
    ASSERT_EQ(sawDrawableCandidate, 1,
              "PC34 corpus yields a source-backed F0115 group or item candidate");
    F0504_DUNGEON_FreeThingData_Compat(&things);
    F0500_DUNGEON_FreeDatHeader_Compat(&dungeon);
}

static void test_f0141_f0032_f0033_raw_object_icon_path(void)
{
    struct DungeonThings_Compat things;
    unsigned char weapon[4] = { 0, 0, 2, 0x90u };
    unsigned char scroll[4] = { 0, 0, 0, 0 };
    unsigned char junk[4] = { 0, 0, 0, 0 };
    unsigned char potion[4] = { 0, 0, 0, 0 };
    unsigned short weaponThing = make_thing(THING_TYPE_WEAPON, 0, 0);
    unsigned short scrollThing = make_thing(THING_TYPE_SCROLL, 0, 0);
    unsigned short junkThing = make_thing(THING_TYPE_JUNK, 0, 0);
    unsigned short potionThing = make_thing(THING_TYPE_POTION, 0, 0);

    printf("  F0141/F0032/F0033 raw object icon path...\n");
    memset(&things, 0, sizeof(things));
    things.loaded = 1;
    things.rawThingData[THING_TYPE_WEAPON] = weapon;
    things.rawThingData[THING_TYPE_SCROLL] = scroll;
    things.rawThingData[THING_TYPE_JUNK] = junk;
    things.rawThingData[THING_TYPE_POTION] = potion;
    things.thingCounts[THING_TYPE_WEAPON] = 1;
    things.thingCounts[THING_TYPE_SCROLL] = 1;
    things.thingCounts[THING_TYPE_JUNK] = 1;
    things.thingCounts[THING_TYPE_POTION] = 1;

    ASSERT_EQ(dm1_v1_dungeon_get_object_subtype_pc34(&things, weaponThing), 2,
              "F0156 raw weapon subtype");
    ASSERT_EQ(dm1_v1_dungeon_get_object_info_index_pc34(&things, weaponThing), 25,
              "F0141 weapon G0237 index");
    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(&things, weaponThing), 4,
              "F0032 torch base icon");
    ASSERT_EQ(dm1_v1_dungeon_get_object_icon_index_pc34(&things, weaponThing, 0), 6,
              "F0033 lit torch charge icon via G0029");

    ASSERT_EQ(dm1_v1_dungeon_get_object_info_index_pc34(&things, scrollThing), 0,
              "F0141 scroll G0237 index");
    ASSERT_EQ(dm1_v1_dungeon_get_object_icon_index_pc34(&things, scrollThing, 0), 30,
              "F0033 open scroll icon");
    scroll[3] = 0x04u;
    ASSERT_EQ(dm1_v1_dungeon_get_object_icon_index_pc34(&things, scrollThing, 0), 31,
              "F0033 closed scroll icon");

    ASSERT_EQ(dm1_v1_dungeon_get_object_info_index_pc34(&things, junkThing), 127,
              "F0141 compass G0237 index");
    ASSERT_EQ(dm1_v1_dungeon_get_object_icon_index_pc34(&things, junkThing, 2), 2,
              "F0033 compass follows G0308 party direction");
    junk[2] = 2; /* G0237 row 129: Jewel Symal. */
    junk[3] = 0x40u; /* Source JUNK.ChargeCount = 1. */
    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(&things, junkThing), 10,
              "F0032 Jewel Symal base icon");
    ASSERT_EQ(dm1_v1_dungeon_get_object_icon_index_pc34(&things, junkThing, 0), 11,
              "F0033 charged Jewel Symal icon");
    ASSERT_EQ(dm1_v1_dungeon_get_object_info_index_pc34(&things, potionThing), 2,
              "F0141 potion G0237 index");
    ASSERT_EQ(dm1_v1_dungeon_get_object_type_pc34(&things, potionThing), 148,
              "F0032 potion icon from G0237 type column");

    weapon[2] = 127;
    ASSERT_EQ(dm1_v1_dungeon_get_object_info_index_pc34(&things, weaponThing), 150,
              "F0141 preserves source arithmetic for raw in-range G0237 row");
    things.rawThingData[THING_TYPE_WEAPON] = NULL;
    ASSERT_EQ(dm1_v1_dungeon_get_object_info_index_pc34(&things, weaponThing), -1,
              "missing raw weapon record rejects without subtype fallback");
    ASSERT_EQ(dm1_v1_dungeon_get_object_icon_index_pc34(&things, THING_NONE, 0), -1,
              "THING_NONE rejects without an icon fallback");
}

static void test_f0144_raw_group_attributes(void)
{
    struct DungeonThings_Compat things;
    struct DungeonGroup_Compat decodedGroup;
    unsigned char group[16] = {0};
    unsigned short attributes = 0xffffu;
    unsigned short groupThing = make_thing(THING_TYPE_GROUP, 0, 0);

    printf("  F0144 raw group attributes...\n");
    memset(&things, 0, sizeof(things));
    memset(&decodedGroup, 0, sizeof(decodedGroup));
    things.loaded = 1;
    things.rawThingData[THING_TYPE_GROUP] = group;
    things.thingCounts[THING_TYPE_GROUP] = 1;
    /* A stale decoded mirror must not replace F0156 raw GROUP.Type. */
    decodedGroup.creatureType = 0;
    things.groups = &decodedGroup;
    things.groupCount = 1;

    group[4] = 3; /* Wizard Eye, G0243 Attributes 0x04B4. */
    ASSERT_EQ(dm1_v1_dungeon_get_creature_attributes_f0144_pc34(
                  &things, groupThing, &attributes), 1,
              "F0144 reads loaded raw GROUP.Type");
    ASSERT_EQ(attributes, 0x04B4,
              "F0144 returns Wizard Eye G0243 attributes, not decoded Giant Scorpion");

    group[4] = 23; /* Lord Chaos, PC3.4 G0243 Attributes 0x78AA. */
    ASSERT_EQ(dm1_v1_dungeon_get_creature_attributes_f0144_pc34(
                  &things, groupThing, &attributes), 1,
              "F0144 reads raw Lord Chaos type");
    ASSERT_EQ(attributes, 0x78AA, "F0144 preserves PC3.4 Lord Chaos attributes");

    group[4] = 27;
    ASSERT_EQ(dm1_v1_dungeon_get_creature_attributes_f0144_pc34(
                  &things, groupThing, &attributes), 0,
              "F0144 rejects an out-of-range raw GROUP.Type");
    ASSERT_EQ(attributes, 0, "failed F0144 supplies no fallback attributes");
    ASSERT_EQ(dm1_v1_dungeon_get_creature_attributes_f0144_pc34(
                  &things, make_thing(THING_TYPE_WEAPON, 0, 0), &attributes), 0,
              "F0144 rejects non-group Things");
    things.rawThingData[THING_TYPE_GROUP] = NULL;
    ASSERT_EQ(dm1_v1_dungeon_get_creature_attributes_f0144_pc34(
                  &things, groupThing, &attributes), 0,
              "F0144 rejects a missing raw GROUP record");
}

static void test_projectile_sprite_blit_plan(void) {
    DM1_ProjectileSpriteBlitPlan plan;
    printf("  projectile sprite blit plan...\n");

    ASSERT_EQ(dm1_v1_projectile_scale_units_for_energy(0, 0, 10, 255),
              32, "D0 maximum-energy spell keeps native size");
    ASSERT_EQ(dm1_v1_projectile_scale_units_for_energy(0, 0, 10, 95),
              12, "D0 fireball uses bounded kinetic scaling");
    ASSERT_EQ(dm1_v1_projectile_scale_units_for_energy(1, 0, 3, 95),
              7, "D1 back lightning uses depth and kinetic scaling");
    ASSERT_EQ(dm1_v1_projectile_scale_units_for_energy(1, 0, 3, 0),
              7, "a spent spell keeps 96/256 of its depth scale");
    ASSERT_EQ(dm1_v1_projectile_scale_units_for_energy(0, 0, 10, 200),
              25, "a strong spell is drawn larger than a weak one");
    ASSERT_EQ(dm1_v1_projectile_scale_units_for_energy(1, 0, 0, 0),
              21, "non-kinetic projectile keeps depth-only scaling");

    memset(&plan, 0, sizeof(plan));
    ASSERT_EQ(dm1_v1_projectile_sprite_blit_plan(&plan,
                                                 DM1_GFX_FIRST_PROJECTILE + 28,
                                                 1,
                                                 0,
                                                 0,
                                                 -1,
                                                 0, 0, 224, 136,
                                                 10, 20, 100, 70,
                                                 32, 16),
              1, "fallback plan ok");
    ASSERT_EQ(plan.graphic_index, DM1_GFX_FIRST_PROJECTILE + 28,
              "fallback graphic index");
    ASSERT_EQ(plan.transparent_color, 10, "fallback transparent C10");
    ASSERT_EQ(plan.flip_flags, 0, "fallback flip flags");
    ASSERT_EQ(plan.scale_units, 21, "fallback D1 back-row scale");
    ASSERT_EQ(plan.source_scale_index, 2, "fallback source scale index");
    ASSERT_EQ(plan.draw_x, 34, "fallback quadrant x");
    ASSERT_EQ(plan.draw_y, 39, "fallback quadrant y");
    ASSERT_EQ(plan.draw_w, 21, "fallback scaled width");
    ASSERT_EQ(plan.draw_h, 10, "fallback scaled height");
    ASSERT_EQ(plan.uses_source_row, 0, "fallback no source row");

    memset(&plan, 0, sizeof(plan));
    ASSERT_EQ(dm1_v1_projectile_sprite_blit_plan(&plan,
                                                 DM1_GFX_FIRST_PROJECTILE + 9,
                                                 1,
                                                 3,
                                                 3,
                                                 8,
                                                 0, 0, 224, 136,
                                                 0, 0, 224, 136,
                                                 32, 16),
              1, "C2900 raw plan ok");
    ASSERT_EQ(plan.graphic_index, DM1_GFX_FIRST_PROJECTILE + 9,
              "C2900 graphic index");
    ASSERT_EQ(plan.transparent_color, 10, "C2900 transparent C10");
    ASSERT_EQ(plan.flip_flags, 3, "C2900 preserves flip flags");
    ASSERT_EQ(plan.scale_units, 27, "C2900 D1 front-row scale");
    ASSERT_EQ(plan.source_scale_index, 1, "C2900 source scale index");
    ASSERT_EQ(plan.draw_x, 63, "C2900 raw row 8 cell 3 x");
    ASSERT_EQ(plan.draw_y, 41, "C2900 raw row 8 cell 3 y");
    ASSERT_EQ(plan.draw_w, 27, "C2900 scaled width");
    ASSERT_EQ(plan.draw_h, 13, "C2900 scaled height");
    ASSERT_EQ(plan.uses_source_row, 1, "C2900 uses raw source row");

    ASSERT_EQ(dm1_v1_projectile_sprite_blit_plan(NULL,
                                                 DM1_GFX_FIRST_PROJECTILE,
                                                 1, 0, 0, -1,
                                                 0, 0, 224, 136,
                                                 0, 0, 100, 70,
                                                 32, 16),
              0, "null plan rejected");
    ASSERT_EQ(dm1_v1_projectile_sprite_blit_plan(&plan,
                                                 DM1_GFX_FIRST_EXPLOSION,
                                                 1, 0, 0, -1,
                                                 0, 0, 224, 136,
                                                 0, 0, 100, 70,
                                                 32, 16),
              0, "non-projectile graphic rejected");
    ASSERT_EQ(dm1_v1_projectile_sprite_blit_plan(&plan,
                                                 DM1_GFX_FIRST_PROJECTILE,
                                                 1, 0, 0, -1,
                                                 0, 0, 224, 136,
                                                 0, 0, 100, 70,
                                                 0, 16),
              0, "invalid sprite dimensions rejected");
}


/* ── Test: Flip flags basic sanity ───────────────────────────────── */

static void test_projectile_orientation_source_contract(void) {
    /* Independent literal oracle for ReDMCSB DUNVIEW.C F0115:5730-5805.
     * Cells are view-relative (0=front-left, 3=back-left); MEDIA720's
     * signed view lanes include the two outer lanes. Do not derive this
     * oracle from the production aspect/bitmap/flip query helpers. */
    static const int first[14] = {
        454,457,460,463,465,468,471,474,477,480,482,483,484,485
    };
    static const int type[14] = {1,1,0,2,1,0,0,1,1,2,3,3,3,3};
    static const int delta[4][2][4] = {
        {{1,2,1,2}, {0,2,0,2}},
        {{1,2,0,2}, {1,2,0,2}},
        {{0,1,0,1}, {0,1,0,1}},
        {{0,0,0,0}, {0,0,0,0}}
    };
    static const int perpendicularType0[2][4] = {
        {0,1,1,0}, {3,2,2,3}
    };
    static const int parallelType0[4] = {2,2,0,0};
    static const int parallelSide[5][4] = {
        {1,1,1,1}, {1,1,1,1}, {1,0,0,1}, {0,0,0,0}, {0,0,0,0}
    };
    int a, parity, d, c, lane;
    printf("  full F0115 projectile orientation truth table...\n");
    for (a = 0; a < 14; ++a) for (parity = 0; parity < 2; ++parity)
    for (d = 0; d < 4; ++d) for (c = 0; c < 4; ++c)
    for (lane = -2; lane <= 2; ++lane) {
        int gfx = -101, flags = -102, expectedFlags = 0;
        char label[112];
        if (type[a] != 3) {
            if (d == 1 || d == 3) {
                expectedFlags = type[a] == 0
                    ? perpendicularType0[parity][c] : (d == 1 ? 1 : 0);
            } else {
                expectedFlags = parallelSide[lane + 2][c];
                if (type[a] == 0) expectedFlags |= parallelType0[c];
            }
        }
        snprintf(label, sizeof(label), "orientation aspect=%d parity=%d dir=%d cell=%d lane=%d",
                 a, parity, d, c, lane);
        ASSERT_EQ(dm1_v1_projectile_orientation_pc34(a, d, c, lane,
                      10, 8 + parity, &gfx, &flags), 1, label);
        ASSERT_EQ(gfx, first[a] + delta[type[a]][parity][d], label);
        ASSERT_EQ(flags, expectedFlags, label);
        if (lane == 0) {
            ASSERT_EQ(dm1_v1_projectile_flip_flags(a, d, c, 10, 8 + parity),
                      expectedFlags, "legacy center-lane flip shares source result");
        }
    }
    {
        static const int bad[8][4] = {
            {-1,0,0,0}, {14,0,0,0}, {2,-1,0,0}, {2,4,0,0},
            {2,0,-1,0}, {2,0,4,0}, {2,0,0,-3}, {2,0,0,3}
        };
        int i, gfx, flags;
        for (i = 0; i < 8; ++i) {
            gfx = 123; flags = 456;
            ASSERT_EQ(dm1_v1_projectile_orientation_pc34(bad[i][0], bad[i][1],
                          bad[i][2], bad[i][3], 10, 8, &gfx, &flags),
                      0, "invalid orientation input rejected");
            ASSERT_EQ(gfx, 123, "invalid input preserves graphic output");
            ASSERT_EQ(flags, 456, "invalid input preserves flip output");
        }
        gfx = 123; flags = 456;
        ASSERT_EQ(dm1_v1_projectile_orientation_pc34(2, 0, 0, 0, 10, 8,
                      NULL, &flags), 0, "null graphic output rejected");
        ASSERT_EQ(flags, 456, "null graphic output preserves flips");
        ASSERT_EQ(dm1_v1_projectile_orientation_pc34(2, 0, 0, 0, 10, 8,
                      &gfx, NULL), 0, "null flip output rejected");
        ASSERT_EQ(gfx, 123, "null flip output preserves graphic");
        ASSERT_EQ(dm1_v1_projectile_orientation_pc34(2, 0, 0, 0, 10, 8,
                      NULL, NULL), 0, "both null outputs rejected");
    }
}

static void test_projectile_flip_flags(void) {
    printf("  projectile flip flags...\n");
    /* Type 3 (fireball etc): no flipping ever */
    ASSERT_EQ(dm1_v1_projectile_flip_flags(10, 0, 0, 0, 0), 0, "fireball no flip");
    ASSERT_EQ(dm1_v1_projectile_flip_flags(10, 1, 1, 5, 3), 0, "fireball no flip r");
    ASSERT_EQ(dm1_v1_projectile_flip_flags(10, 3, 2, 7, 2), 0, "fireball no flip l");

    /* Flip flags are in range [0, 3] (2 bits) */
    {
        int a, d, c;
        for (a = 0; a < DM1_PROJECTILE_ASPECT_COUNT; ++a) {
            for (d = 0; d < 4; ++d) {
                for (c = 0; c < 4; ++c) {
                    int f = dm1_v1_projectile_flip_flags(a, d, c, 10, 7);
                    ASSERT_GE(f, 0, "flip >= 0");
                    ASSERT_LE(f, 3, "flip <= 3");
                }
            }
        }
    }
}


/* ── Test: Explosion type->aspect mapping ────────────────────────── */

static void test_explosion_type_to_aspect(void) {
    printf("  explosion type to aspect...\n");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_FIREBALL),
              DM1_EXPLOSION_ASPECT_FIRE, "fireball->fire");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_LIGHTNING_BOLT),
              DM1_EXPLOSION_ASPECT_FIRE, "lightning->fire");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_TYPE_REBIRTH_STEP2),
              DM1_EXPLOSION_ASPECT_FIRE, "rebirth2->fire");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_POISON_BOLT),
              DM1_EXPLOSION_ASPECT_POISON, "poison_bolt->poison");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_POISON_CLOUD),
              DM1_EXPLOSION_ASPECT_POISON, "poison_cloud->poison");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_SMOKE),
              DM1_EXPLOSION_ASPECT_SMOKE, "smoke->smoke");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_HARM_NON_MATERIAL),
              DM1_EXPLOSION_ASPECT_SPELL, "harm->spell");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_OPEN_DOOR),
              DM1_EXPLOSION_ASPECT_SPELL, "open_door->spell");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_SLIME),
              DM1_EXPLOSION_ASPECT_SPELL, "slime->spell");
    /* Fluxcage and rebirth step1 return -1 */
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_FLUXCAGE), -1, "fluxcage->-1");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(DM1_EXPLOSION_TYPE_REBIRTH_STEP1), -1, "rebirth1->-1");
    ASSERT_EQ(dm1_v1_explosion_type_to_aspect(-1), -1, "neg->-1");
}


/* ── Test: Explosion aspect->graphic mapping ─────────────────────── */

static void test_explosion_aspect_to_graphic(void) {
    printf("  explosion aspect to graphic...\n");
    ASSERT_EQ(dm1_v1_explosion_aspect_to_graphic(0), 486, "fire->486");
    ASSERT_EQ(dm1_v1_explosion_aspect_to_graphic(1), 487, "spell->487");
    ASSERT_EQ(dm1_v1_explosion_aspect_to_graphic(2), 488, "poison->488");
    ASSERT_EQ(dm1_v1_explosion_aspect_to_graphic(3), 488, "smoke->488");
    ASSERT_EQ(dm1_v1_explosion_aspect_to_graphic(-1), -1, "neg->-1");
}


/* ── Test: Explosion size classes from attack ────────────────────── */

static void test_explosion_size_class(void) {
    printf("  explosion size class...\n");
    ASSERT_EQ(dm1_v1_explosion_size_class(0), 0, "attack 0 -> small");
    ASSERT_EQ(dm1_v1_explosion_size_class(31), 0, "attack 31 -> small");
    ASSERT_EQ(dm1_v1_explosion_size_class(32), 1, "attack 32 -> medium");
    ASSERT_EQ(dm1_v1_explosion_size_class(63), 1, "attack 63 -> medium");
    ASSERT_EQ(dm1_v1_explosion_size_class(96), 1, "attack 96 -> medium");
    ASSERT_EQ(dm1_v1_explosion_size_class(127), 1, "attack 127 -> medium (127>>5=3, not >3)");
    ASSERT_EQ(dm1_v1_explosion_size_class(128), 2, "attack 128 -> large");
    ASSERT_EQ(dm1_v1_explosion_size_class(255), 2, "attack 255 -> large");
}


/* ── Test: Explosion pattern graphic index (D0C path) ────────────── */

static void test_explosion_pattern_graphic(void) {
    printf("  explosion pattern graphic index...\n");
    /* Fire small: 489 + 0*3 + 0 = 489 */
    ASSERT_EQ(dm1_v1_explosion_pattern_graphic_index(DM1_EXPLOSION_FIREBALL, 0), 489,
              "fire small");
    /* Fire medium: 489 + 0*3 + 1 = 490 */
    ASSERT_EQ(dm1_v1_explosion_pattern_graphic_index(DM1_EXPLOSION_FIREBALL, 32), 490,
              "fire medium");
    /* Fire large: 489 + 0*3 + 2 = 491 */
    ASSERT_EQ(dm1_v1_explosion_pattern_graphic_index(DM1_EXPLOSION_FIREBALL, 200), 491,
              "fire large");
    /* Spell small: 489 + 1*3 + 0 = 492 */
    ASSERT_EQ(dm1_v1_explosion_pattern_graphic_index(DM1_EXPLOSION_HARM_NON_MATERIAL, 0), 492,
              "spell small");
    /* Poison medium: 489 + 2*3 + 1 = 496 */
    ASSERT_EQ(dm1_v1_explosion_pattern_graphic_index(DM1_EXPLOSION_POISON_CLOUD, 64), 496,
              "poison medium");
    /* Smoke uses poison graphics: 489 + 2*3 + 0 = 495 */
    ASSERT_EQ(dm1_v1_explosion_pattern_graphic_index(DM1_EXPLOSION_SMOKE, 0), 495,
              "smoke small (=poison)");
    /* Fluxcage returns -1 */
    ASSERT_EQ(dm1_v1_explosion_pattern_graphic_index(DM1_EXPLOSION_FLUXCAGE, 100), -1,
              "fluxcage->-1");
}


/* ── Test: Explosion base scale decreases with depth ─────────────── */

static void test_explosion_base_scale(void) {
    printf("  explosion base scale...\n");
    ASSERT_EQ(dm1_v1_explosion_base_scale(0), 32, "D0 scale");
    ASSERT_TRUE(dm1_v1_explosion_base_scale(0) > dm1_v1_explosion_base_scale(1),
                "D0 > D1");
    ASSERT_TRUE(dm1_v1_explosion_base_scale(1) > dm1_v1_explosion_base_scale(2),
                "D1 > D2");
    ASSERT_TRUE(dm1_v1_explosion_base_scale(2) > dm1_v1_explosion_base_scale(3),
                "D2 > D3");
}


/* ── Test: Smoke detection ───────────────────────────────────────── */

static void test_smoke_detection(void) {
    printf("  smoke detection...\n");
    ASSERT_EQ(dm1_v1_explosion_is_smoke(DM1_EXPLOSION_SMOKE), 1, "smoke=1");
    ASSERT_EQ(dm1_v1_explosion_is_smoke(DM1_EXPLOSION_FIREBALL), 0, "fire=0");
    ASSERT_EQ(dm1_v1_explosion_is_smoke(DM1_EXPLOSION_POISON_CLOUD), 0, "poison=0");
}

static void test_explosion_sprite_blit_plan(void) {
    DM1_ExplosionSpriteBlitPlan plan;
    printf("  explosion sprite blit plan...\n");

    memset(&plan, 0, sizeof(plan));
    ASSERT_EQ(dm1_v1_explosion_sprite_blit_plan(&plan,
                                                DM1_EXPLOSION_ASPECT_FIRE,
                                                DM1_GFX_FIRST_EXPLOSION,
                                                0,
                                                0,
                                                3,
                                                64,
                                                1,
                                                10, 20, 100, 70,
                                                40, 20),
              1, "fire frame0 plan ok");
    ASSERT_EQ(plan.aspect_index, DM1_EXPLOSION_ASPECT_FIRE, "fire aspect");
    ASSERT_EQ(plan.graphic_index, DM1_GFX_FIRST_EXPLOSION, "fire graphic");
    ASSERT_EQ(plan.is_smoke, 0, "fire not smoke");
    ASSERT_EQ(plan.transparent_color, 0, "fire transparent black");
    ASSERT_EQ(plan.base_scale_percent, 70, "fire D1 base scale");
    ASSERT_EQ(plan.scale_percent, 77, "fire frame0 bloom scale");
    ASSERT_EQ(plan.draw_w, 30, "fire frame0 width");
    ASSERT_EQ(plan.draw_h, 15, "fire frame0 height");
    ASSERT_EQ(plan.draw_x, 45, "fire centered x");
    ASSERT_EQ(plan.draw_y, 47, "fire centered y");

    memset(&plan, 0, sizeof(plan));
    ASSERT_EQ(dm1_v1_explosion_sprite_blit_plan(&plan,
                                                DM1_EXPLOSION_ASPECT_SPELL,
                                                DM1_GFX_FIRST_EXPLOSION + 1,
                                                0,
                                                2,
                                                3,
                                                64,
                                                2,
                                                0, 0, 30, 12,
                                                80, 40),
              1, "spell fade clamp plan ok");
    ASSERT_EQ(plan.base_scale_percent, 45, "spell D2 base scale");
    ASSERT_EQ(plan.scale_percent, 29, "spell frame2 fade scale");
    ASSERT_EQ(plan.draw_w, 23, "spell clamped width");
    ASSERT_EQ(plan.draw_h, 11, "spell clamped height");
    ASSERT_EQ(plan.draw_x, 3, "spell centered x");
    ASSERT_EQ(plan.draw_y, 0, "spell centered y");

    memset(&plan, 0, sizeof(plan));
    ASSERT_EQ(dm1_v1_explosion_sprite_blit_plan(&plan,
                                                DM1_EXPLOSION_ASPECT_SMOKE,
                                                DM1_GFX_FIRST_EXPLOSION + 2,
                                                1,
                                                0,
                                                0,
                                                200,
                                                0,
                                                0, 0, 100, 70,
                                                40, 20),
              1, "smoke attack-scale plan ok");
    ASSERT_EQ(plan.is_smoke, 1, "smoke flag");
    ASSERT_EQ(plan.base_scale_percent, 100, "smoke D0 base scale");
    ASSERT_EQ(plan.scale_percent, 115, "smoke max attack scale");
    ASSERT_EQ(plan.draw_w, 46, "smoke width");
    ASSERT_EQ(plan.draw_h, 23, "smoke height");
    ASSERT_EQ(plan.draw_x, 27, "smoke centered x");
    ASSERT_EQ(plan.draw_y, 23, "smoke centered y");
    ASSERT_EQ(plan.replace_src_a, DM1_SMOKE_RECOLOR_SRC_A, "smoke repl src A");
    ASSERT_EQ(plan.replace_dst_a, DM1_SMOKE_RECOLOR_DST_A, "smoke repl dst A");
    ASSERT_EQ(plan.replace_src_b, DM1_SMOKE_RECOLOR_SRC_B, "smoke repl src B");
    ASSERT_EQ(plan.replace_dst_b, DM1_SMOKE_RECOLOR_DST_B, "smoke repl dst B");

    ASSERT_EQ(dm1_v1_explosion_sprite_blit_plan(NULL,
                                                DM1_EXPLOSION_ASPECT_FIRE,
                                                DM1_GFX_FIRST_EXPLOSION,
                                                0, 0, 3, 64, 1,
                                                0, 0, 100, 70, 40, 20),
              0, "null plan rejected");
    ASSERT_EQ(dm1_v1_explosion_sprite_blit_plan(&plan,
                                                -1,
                                                DM1_GFX_FIRST_EXPLOSION,
                                                0, 0, 3, 64, 1,
                                                0, 0, 100, 70, 40, 20),
              0, "invalid aspect rejected");
    ASSERT_EQ(dm1_v1_explosion_sprite_blit_plan(&plan,
                                                DM1_EXPLOSION_ASPECT_FIRE,
                                                -1,
                                                0, 0, 3, 64, 1,
                                                0, 0, 100, 70, 40, 20),
              0, "invalid graphic rejected");

    /* DUNVIEW.C F0114/F0115: a strong fireball one square ahead, a weak
     * one, and one far away. */
    ASSERT_EQ(dm1_v1_explosion_source_size_pc34(&plan, 200, 1, 112, 57,
                                                145, 111), 1, "source size");
    ASSERT_EQ(plan.transparent_color, 10, "source size C10 key");
    ASSERT_EQ(plan.draw_w * 1000 + plan.draw_h, 109083, "scale 24");
    ASSERT_EQ(plan.draw_x * 1000 + plan.draw_y, 57015, "centered");
    ASSERT_EQ(dm1_v1_explosion_source_size_pc34(&plan, 0, 1, 112, 57,
                                                145, 111), 1, "weak size");
    ASSERT_EQ(plan.draw_w * 1000 + plan.draw_h, 27020, "scale 6");
    ASSERT_EQ(dm1_v1_explosion_source_size_pc34(&plan, 255, 3, 112, 47,
                                                145, 111), 1, "far size");
    ASSERT_EQ(plan.draw_w * 1000 + plan.draw_h, 63048, "scale 14");
    ASSERT_EQ(dm1_v1_explosion_source_size_pc34(&plan, 255, 5, 112, 47,
                                                145, 111), 0, "too far");
}


/* ── Test: F0115 draw order verification ─────────────────────────── */

static void test_draw_order(void) {
    printf("  F0115 draw order...\n");
    {
        int correct[] = {
            DM1_F0115_LAYER_FLOOR_ORNAMENTS,
            DM1_F0115_LAYER_FLOOR_ITEMS,
            DM1_F0115_LAYER_CREATURES,
            DM1_F0115_LAYER_PROJECTILES,
            DM1_F0115_LAYER_EXPLOSIONS,
            DM1_F0115_LAYER_FLUXCAGE_FIELD
        };
        ASSERT_EQ(dm1_v1_verify_f0115_draw_order(correct, 6), 1, "correct order");
    }
    {
        /* Swap projectiles and explosions — should fail */
        int wrong[] = {0, 1, 2, 4, 3, 5};
        ASSERT_EQ(dm1_v1_verify_f0115_draw_order(wrong, 6), 0, "wrong order");
    }
    {
        /* Partial ordering: items before creatures before projectiles */
        int partial[] = {1, 2, 3};
        ASSERT_EQ(dm1_v1_verify_f0115_draw_order(partial, 3), 1, "partial order");
    }
}

static void test_f0115_thing_layer_receipt_filters_static_effects(void) {
    DM1_F0115ThingLayerReceiptPc34 receipt;
    unsigned short things[] = {
        make_thing(THING_TYPE_DOOR, 0, 1),
        make_thing(THING_TYPE_WEAPON, 2, 1),
        make_thing(THING_TYPE_PROJECTILE, 3, 1),
        make_thing(THING_TYPE_EXPLOSION, 4, 1),
        make_thing(THING_TYPE_SCROLL, 5, 2),
        THING_ENDOFLIST
    };

    printf("  F0115 thing layer receipt filters static effects...\n");
    ASSERT_EQ(dm1_v1_f0115_thing_layer_receipt_pc34(things,
                                                    6,
                                                    1,
                                                    0,
                                                    &receipt),
              1, "receipt accepts thing list");
    ASSERT_EQ(receipt.valid, 1, "receipt valid");
    ASSERT_EQ(receipt.total, 4, "cell-filtered total");
    ASSERT_EQ(receipt.drawableTotal, 1,
              "drawable total excludes door and static effects");
    ASSERT_EQ(receipt.doors, 1, "door counted as control");
    ASSERT_EQ(receipt.items, 1, "weapon counted as floor item");
    ASSERT_EQ(receipt.projectiles, 0, "static projectile suppressed");
    ASSERT_EQ(receipt.explosions, 0, "static explosion suppressed");
    ASSERT_EQ(receipt.ignoredStaticEffects, 2, "static effects ignored");
    ASSERT_EQ(receipt.firstItemThing,
              make_thing(THING_TYPE_WEAPON, 2, 1),
              "first item thing preserved");
    ASSERT_EQ(receipt.firstProjectileThing, THING_NONE,
              "no static projectile thing exposed");
    ASSERT_EQ(receipt.firstExplosionThing, THING_NONE,
              "no static explosion thing exposed");

    ASSERT_EQ(dm1_v1_f0115_thing_layer_receipt_pc34(things,
                                                    6,
                                                    1,
                                                    1,
                                                    &receipt),
              1, "receipt accepts static effects when requested");
    ASSERT_EQ(receipt.projectiles, 1, "projectile counted when allowed");
    ASSERT_EQ(receipt.explosions, 1, "explosion counted when allowed");
    ASSERT_EQ(receipt.drawableTotal, 3,
              "drawable total includes allowed static effects");
    ASSERT_EQ(receipt.firstProjectileThing,
              make_thing(THING_TYPE_PROJECTILE, 3, 1),
              "first projectile thing preserved");
    ASSERT_EQ(receipt.firstExplosionThing,
              make_thing(THING_TYPE_EXPLOSION, 4, 1),
              "first explosion thing preserved");
    ASSERT_EQ(receipt.items, 1, "other-cell item still filtered");
}

static void test_f0115_thing_route_receipt_filters_hoc_payload_items(void) {
    DM1_F0115ThingLayerReceiptPc34 receipt;
    DM1_F0115ThingRouteInputPc34 things[] = {
        { make_thing(THING_TYPE_TEXTSTRING, 7, 2), -1, 7 },
        { make_thing(THING_TYPE_WEAPON, 3, 2), -1, -1 },
        { make_thing(THING_TYPE_JUNK, 4, 2), -1, -1 },
        { THING_ENDOFLIST, -1, -1 }
    };
    DM1_F0115ThingRouteInputPc34 hoc_torch[] = {
        { make_thing(THING_TYPE_SENSOR, 1, 2), 13, -1 },
        { make_thing(THING_TYPE_WEAPON, 0, 2), -1, -1 },
        { THING_ENDOFLIST, -1, -1 }
    };
    DM1_F0115ThingRouteInputPc34 hoc_mirror_payload[] = {
        { make_thing(THING_TYPE_SENSOR, 1, 2), 127, -1 },
        { make_thing(THING_TYPE_WEAPON, 0, 2), -1, -1 },
        { THING_ENDOFLIST, -1, -1 }
    };

    printf("  F0115 thing route receipt filters HoC mirror payload items...\n");
    ASSERT_EQ(dm1_v1_f0115_thing_route_receipt_pc34(things,
                                                    4,
                                                    -1,
                                                    0,
                                                    0,
                                                    0,
                                                    &receipt),
              1, "route receipt accepts HoC mirror payload");
    ASSERT_EQ(receipt.items, 0, "HoC payload objects are not floor items");
    ASSERT_EQ(receipt.visibleFloorItemCount, 0,
              "HoC payload has no visible floor-item route");
    ASSERT_EQ(receipt.ignoredHallPayloadItems, 2,
              "HoC mirror text hides following champion payload items");
    ASSERT_EQ(receipt.firstItemThing, THING_NONE,
              "HoC payload exposes no first item thing");

    things[0].mirrorTextStringOrdinal = -1;
    ASSERT_EQ(dm1_v1_f0115_thing_route_receipt_pc34(things,
                                                    4,
                                                    -1,
                                                    0,
                                                    0,
                                                    0,
                                                    &receipt),
              1, "route receipt accepts ordinary HoC items");
    ASSERT_EQ(receipt.items, 2, "ordinary HoC items remain drawable");
    ASSERT_EQ(receipt.visibleFloorItemCount, 2,
              "non-HoC item route keeps both visible items");
    ASSERT_EQ(receipt.visibleFloorItemThings[0],
              make_thing(THING_TYPE_WEAPON, 3, 2),
              "first visible route item preserved");

    {
        /* F0115 draws the whole chain: a tenth object is as visible as the
         * first. */
        DM1_F0115ThingRouteInputPc34 heap[11];
        int i;
        for (i = 0; i < 10; ++i) {
            heap[i].thing = make_thing(THING_TYPE_JUNK, i, 0);
            heap[i].sensorType = -1;
            heap[i].mirrorTextStringOrdinal = -1;
        }
        heap[10].thing = THING_ENDOFLIST;
        ASSERT_EQ(dm1_v1_f0115_thing_route_receipt_pc34(
                      heap, 11, -1, 0, 0, 0, &receipt),
                  1, "a heap of objects is accepted");
        ASSERT_EQ(receipt.visibleFloorItemCount, 10,
                  "every object of the heap is drawn");
        ASSERT_EQ(receipt.visibleFloorItemThings[9],
                  make_thing(THING_TYPE_JUNK, 9, 0),
                  "the last object of the heap is drawn");
        ASSERT_EQ(receipt.overflow, 0, "the heap does not overflow");
    }

    ASSERT_EQ(dm1_v1_f0115_thing_route_receipt_pc34(
                  hoc_torch, 3, -1, 0, 0, 0, &receipt),
              1, "ordinary HoC wall sensor and original item are accepted");
    ASSERT_EQ(receipt.items, 1,
              "ordinary wall sensor does not suppress the stair torch");
    ASSERT_EQ(receipt.visibleFloorItemThings[0],
              make_thing(THING_TYPE_WEAPON, 0, 2),
              "wall torch remains an F0115 item candidate");

    ASSERT_EQ(dm1_v1_f0115_thing_route_receipt_pc34(
                  hoc_mirror_payload, 3, -1, 0, 0, 0, &receipt),
              1, "C127 mirror payload is accepted");
    ASSERT_EQ(receipt.items, 0,
              "C127 mirror payload objects are not rendered as loose items");
    ASSERT_EQ(receipt.ignoredHallPayloadItems, 1,
              "only C127 payload suppresses the candidate item");
}


/* ── Test: Projectile aspect data cross-check with m11_game_view ─── */

static void test_aspect_data_cross_check(void) {
    /* Cross-check FirstNativeBitmapRelativeIndex against the known
     * kFirstNative array from m11_game_view.c. */
    static const unsigned char kExpectedFirstNative[14] = {
        0,3,6,9,11,14,17,20,23,26,28,29,30,31
    };
    static const unsigned short kExpectedGraphicInfo[14] = {
        0x0011,0x0011,0x0010,0x0112,0x0011,0x0010,0x0010,
        0x0011,0x0011,0x0012,0x0103,0x0103,0x0103,0x0103
    };
    int i;
    printf("  aspect data cross-check...\n");
    for (i = 0; i < DM1_PROJECTILE_ASPECT_COUNT; ++i) {
        char label[64];
        snprintf(label, sizeof(label), "firstNative[%d]", i);
        ASSERT_EQ(dm1_v1_projectile_aspect_first_native(i),
                  (int)kExpectedFirstNative[i], label);
        ASSERT_EQ((int)DM1_ProjectileAspects[i].firstNativeBitmapRelativeIndex,
                  (int)kExpectedFirstNative[i], label);
        snprintf(label, sizeof(label), "graphicInfo[%d]", i);
        ASSERT_EQ((int)dm1_v1_projectile_aspect_graphic_info(i),
                  (int)kExpectedGraphicInfo[i], label);
        ASSERT_EQ((int)DM1_ProjectileAspects[i].graphicInfo,
                  (int)kExpectedGraphicInfo[i], label);
    }
    ASSERT_EQ(dm1_v1_projectile_aspect_first_native(-1), -1, "firstNative[-1]");
    ASSERT_EQ(dm1_v1_projectile_aspect_first_native(14), -1, "firstNative[14]");
    ASSERT_EQ((int)dm1_v1_projectile_aspect_graphic_info(-1), 0, "graphicInfo[-1]");
    ASSERT_EQ((int)dm1_v1_projectile_aspect_graphic_info(14), 0, "graphicInfo[14]");
}


/* ── Test: Full projectile graphic index for known spell subtypes ── */

static void test_spell_graphic_indices(void) {
    int gfx;
    printf("  spell graphic indices...\n");
    /* Fireball (aspect 10, type 3) flying forward: delta=0 */
    gfx = dm1_v1_projectile_graphic_index(10, 0);
    ASSERT_EQ(gfx, 454 + 28, "fireball fwd");
    /* Fireball flying right: type 3, still delta=0 */
    gfx = dm1_v1_projectile_graphic_index(10, 1);
    ASSERT_EQ(gfx, 454 + 28, "fireball right");
    /* Lightning (aspect 3, type 2) flying forward: delta=0 */
    gfx = dm1_v1_projectile_graphic_index(3, 0);
    ASSERT_EQ(gfx, 454 + 9, "lightning fwd");
    /* Lightning flying right: type 2, delta=1 */
    gfx = dm1_v1_projectile_graphic_index(3, 1);
    ASSERT_EQ(gfx, 454 + 10, "lightning right");
}


static struct ProjectileInstance_Compat make_travel_projectile(int category, int subtype) {
    struct ProjectileInstance_Compat p;
    memset(&p, 0, sizeof(p));
    p.slotIndex = 7;
    p.projectileCategory = category;
    p.projectileSubtype = subtype;
    p.ownerKind = PROJECTILE_OWNER_CHAMPION;
    p.mapIndex = 0;
    p.mapX = 2;
    p.mapY = 2;
    p.cell = 0;
    p.direction = 0;
    p.kineticEnergy = 40;
    p.attack = 24;
    p.stepEnergy = 4;
    p.reserved3 = 1;
    return p;
}

static struct CellContentDigest_Compat make_travel_digest(int destSquareType) {
    struct CellContentDigest_Compat d;
    memset(&d, 0, sizeof(d));
    d.sourceMapIndex = 0;
    d.sourceMapX = 2;
    d.sourceMapY = 2;
    d.sourceSquareType = PROJECTILE_ELEMENT_CORRIDOR;
    d.destMapIndex = 0;
    d.destMapX = 2;
    d.destMapY = 1;
    d.destSquareType = destSquareType;
    d.destDoorState = PROJECTILE_DOOR_STATE_NONE;
    d.destTeleporterNewDirection = -1;
    return d;
}

static void test_projectile_travel_blockers(void) {
    struct ProjectileInstance_Compat p;
    struct ProjectileInstance_Compat next;
    struct CellContentDigest_Compat d;
    struct ProjectileTickResult_Compat result;
    int blocker = -1;

    printf("  projectile travel blockers...\n");

    p = make_travel_projectile(PROJECTILE_CATEGORY_MAGICAL, PROJECTILE_SUBTYPE_FIREBALL);
    d = make_travel_digest(PROJECTILE_ELEMENT_WALL);
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "wall inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_WALL, "wall inspect blocker");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 100, NULL, &next, &result), 1, "wall advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_WALL, "wall hit result");
    ASSERT_EQ(result.despawn, 1, "wall hit despawns");
    ASSERT_EQ(result.emittedExplosion, 1, "fireball wall hit creates explosion");

    d = make_travel_digest(PROJECTILE_ELEMENT_FAKEWALL);
    d.destFakeWallIsImaginaryOrOpen = 0;
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "closed fakewall inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_WALL, "closed fakewall blocker");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 101, NULL, &next, &result), 1, "closed fakewall advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_WALL, "closed fakewall hit result");
    ASSERT_EQ(result.despawn, 1, "closed fakewall despawns");

    d.destFakeWallIsImaginaryOrOpen = 1;
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "open fakewall inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_OPEN, "open fakewall no blocker");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 102, NULL, &next, &result), 1, "open fakewall advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_FLEW, "open fakewall flies");
    ASSERT_EQ(result.despawn, 0, "open fakewall keeps projectile");

    d = make_travel_digest(PROJECTILE_ELEMENT_STAIRS);
    d.sourceSquareType = PROJECTILE_ELEMENT_STAIRS;
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "stairs inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_STAIRS, "stairs-to-stairs blocker");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 103, NULL, &next, &result), 1, "stairs advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_WALL, "stairs-to-stairs impacts as wall");
    ASSERT_EQ(result.despawn, 1, "stairs-to-stairs despawns");

    p = make_travel_projectile(PROJECTILE_CATEGORY_KINETIC, PROJECTILE_SUBTYPE_KINETIC_ARROW);
    d = make_travel_digest(PROJECTILE_ELEMENT_DOOR);
    d.destDoorState = PROJECTILE_DOOR_STATE_CLOSED_HALF;
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "closed door inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_CLOSED_DOOR, "closed door blocker");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 104, NULL, &next, &result), 1, "closed door advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_DOOR, "closed door hit result");
    ASSERT_EQ(result.despawn, 1, "closed door despawns");
    ASSERT_EQ(result.emittedDoorDestructionEvent, 1, "closed door emits attack event");

    d.destDoorState = PROJECTILE_DOOR_STATE_CLOSED_ONE_FOURTH;
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "one-fourth door inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_OPEN, "one-fourth door no blocker");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 105, NULL, &next, &result), 1, "one-fourth door advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_FLEW, "one-fourth door flies");
    ASSERT_EQ(result.despawn, 0, "one-fourth door keeps projectile");

    p = make_travel_projectile(PROJECTILE_CATEGORY_MAGICAL, PROJECTILE_SUBTYPE_HARM_NON_MATERIAL);
    d.destDoorState = PROJECTILE_DOOR_STATE_CLOSED_FULL;
    d.destDoorAllowsProjectilePassThrough = 1;
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "pass-through door inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_CLOSED_DOOR, "pass-through door still classified closed");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 106, NULL, &next, &result), 1, "pass-through door advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_FLEW, "allowed magical projectile flies through");
    ASSERT_EQ(result.despawn, 0, "allowed magical projectile not consumed");

    p = make_travel_projectile(PROJECTILE_CATEGORY_MAGICAL, PROJECTILE_SUBTYPE_OPEN_DOOR);
    d.destDoorHasButton = 0;
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 107, NULL, &next, &result), 1, "open-door projectile advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_DOOR, "open-door projectile still hits pass-through door");
    ASSERT_EQ(result.despawn, 1, "open-door projectile consumed");
    ASSERT_EQ(result.emittedDoorToggleEvent, 0, "open-door no-button emits no toggle");
    ASSERT_EQ(result.emittedDoorDestructionEvent, 0, "open-door never emits destruction");
    ASSERT_EQ(result.emittedSoundCode, 4, "open-door impact thud");

    d.destDoorHasButton = 1;
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 108, NULL, &next, &result), 1, "open-door button advance ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_DOOR, "open-door button hits door");
    ASSERT_EQ(result.emittedDoorToggleEvent, 1, "open-door button emits toggle");
    ASSERT_EQ(result.emittedDoorDestructionEvent, 0, "open-door button no destruction");
    ASSERT_EQ(result.outNextTick.kind, TIMELINE_EVENT_SENSOR_DELAYED, "open-door toggle event kind");
    ASSERT_EQ((int)result.outNextTick.fireAtTick, 109, "open-door toggle tick+1");
    ASSERT_EQ(result.outNextTick.mapX, d.destMapX, "open-door toggle x");
    ASSERT_EQ(result.outNextTick.mapY, d.destMapY, "open-door toggle y");
    ASSERT_EQ(result.outNextTick.aux0, 10, "open-door toggle C10_EVENT_DOOR");
    ASSERT_EQ(result.outNextTick.aux1, 2, "open-door toggle C02_EFFECT_TOGGLE");

    d.destDoorState = PROJECTILE_DOOR_STATE_OPEN;
    d.destDoorAllowsProjectilePassThrough = 0;
    ASSERT_EQ(F0814_PROJECTILE_InspectDestination_Compat(&d, &blocker), 1, "open door inspect ok");
    ASSERT_EQ(blocker, PROJECTILE_BLOCKER_OPEN, "open door normal blocker open");
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 109, NULL, &next, &result), 1, "open-door spell versus open door ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_DOOR, "open-door spell impacts open door");
    ASSERT_EQ(result.emittedDoorToggleEvent, 1, "open-door spell toggles open button door");
    ASSERT_EQ(result.despawn, 1, "open-door spell open door consumed");

    d.destDoorState = PROJECTILE_DOOR_STATE_CLOSED_ONE_FOURTH;
    d.destDoorHasButton = 0;
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 110, NULL, &next, &result), 1, "open-door spell versus one-fourth door ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_HIT_DOOR, "open-door spell impacts one-fourth door");
    ASSERT_EQ(result.emittedDoorToggleEvent, 0, "one-fourth no-button emits no toggle");
    ASSERT_EQ(result.despawn, 1, "open-door spell one-fourth consumed");

    d.destDoorState = PROJECTILE_DOOR_STATE_DESTROYED;
    d.destDoorHasButton = 1;
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 111, NULL, &next, &result), 1, "open-door spell versus destroyed door ok");
    ASSERT_EQ(result.resultKind, PROJECTILE_RESULT_FLEW, "open-door spell passes destroyed door");
    ASSERT_EQ(result.despawn, 0, "destroyed door keeps open-door projectile flying");
}

static void assert_side_cell_blocker_keeps_source(
    const char* label,
    int destSquareType,
    int doorState,
    int hasOtherProjectile,
    int expectedResultKind)
{
    char check[128];
    struct ProjectileInstance_Compat p;
    struct ProjectileInstance_Compat next;
    struct CellContentDigest_Compat d;
    struct ProjectileTickResult_Compat result;

    p = make_travel_projectile(PROJECTILE_CATEGORY_KINETIC,
                               PROJECTILE_SUBTYPE_KINETIC_ARROW);
    p.cell = 1;
    p.direction = 0;

    d = make_travel_digest(destSquareType);
    d.destDoorState = doorState;
    d.destHasOtherProjectile = hasOtherProjectile;

    /* ReDMCSB source-lock:
     *   PROJEXPL.C F0219 lines 714-725 tests whether the current cell
     *     crosses into the next square, then checks wall/stair impacts
     *     before applying the M015_THING_WITH_NEW_CELL update.
     *   PROJEXPL.C F0219 lines 743-749 applies the door impact check
     *     on intra-square handling before relinking the projectile. */
    snprintf(check, sizeof(check), "%s advance ok", label);
    ASSERT_EQ(F0811_PROJECTILE_Advance_Compat(&p, &d, 200, NULL, &next, &result),
              1, check);
    snprintf(check, sizeof(check), "%s result kind", label);
    ASSERT_EQ(result.resultKind, expectedResultKind, check);
    snprintf(check, sizeof(check), "%s despawns", label);
    ASSERT_EQ(result.despawn, 1, check);
    snprintf(check, sizeof(check), "%s next state stays source cell", label);
    ASSERT_EQ(next.cell, 1, check);
    snprintf(check, sizeof(check), "%s result stays source cell", label);
    ASSERT_EQ(result.newCell, 1, check);
    snprintf(check, sizeof(check), "%s result source x", label);
    ASSERT_EQ(result.newMapX, p.mapX, check);
    snprintf(check, sizeof(check), "%s result source y", label);
    ASSERT_EQ(result.newMapY, p.mapY, check);
}

static void test_projectile_side_cell_blockers(void) {
    printf("  projectile side-cell blockers...\n");

    assert_side_cell_blocker_keeps_source(
        "side wall", PROJECTILE_ELEMENT_WALL, PROJECTILE_DOOR_STATE_NONE, 0,
        PROJECTILE_RESULT_HIT_WALL);
    assert_side_cell_blocker_keeps_source(
        "side closed door", PROJECTILE_ELEMENT_DOOR, PROJECTILE_DOOR_STATE_CLOSED_HALF, 0,
        PROJECTILE_RESULT_HIT_DOOR);
    assert_side_cell_blocker_keeps_source(
        "side projectile blocker", PROJECTILE_ELEMENT_CORRIDOR, PROJECTILE_DOOR_STATE_NONE, 1,
        PROJECTILE_RESULT_HIT_OTHER_PROJECTILE);
}


static void test_poison_cloud_party_damage_over_time(void) {
    struct ExplosionInstance_Compat explosion;
    struct ExplosionInstance_Compat next;
    struct CellContentDigest_Compat digest;
    struct ExplosionTickResult_Compat result;

    printf("  poison cloud party damage over time...\n");

    memset(&explosion, 0, sizeof(explosion));
    explosion.slotIndex = 3;
    explosion.explosionType = C007_EXPLOSION_POISON_CLOUD;
    explosion.mapIndex = 0;
    explosion.mapX = 4;
    explosion.mapY = 5;
    explosion.cell = EXPLOSION_CELL_CENTERED;
    explosion.centered = 1;
    explosion.attack = 64;
    explosion.currentFrame = 2;
    explosion.ownerKind = PROJECTILE_OWNER_CHAMPION;
    explosion.ownerIndex = 1;

    memset(&digest, 0, sizeof(digest));
    digest.destMapIndex = 0;
    digest.destMapX = 4;
    digest.destMapY = 5;
    digest.destHasChampion = 1;

    ASSERT_EQ(F0822_EXPLOSION_Advance_Compat(&explosion, &digest, 250, NULL, &next, &result),
              1, "poison cloud advance ok");
    ASSERT_EQ(result.emittedCombatActionPartyCount, 1, "poison cloud damages party");
    ASSERT_EQ(result.outActionParty.allowedWounds, 0, "poison cloud party damage has no wound mask");
    ASSERT_EQ(result.outActionParty.rawAttackValue, 2, "poison cloud attack>>5 without rng");
    ASSERT_EQ(result.resultKind, EXPLOSION_RESULT_ADVANCED_FRAME, "poison cloud continues");
    ASSERT_EQ(result.despawn, 0, "poison cloud does not despawn while attack >= 6");
    ASSERT_EQ(next.attack, 61, "poison cloud attack decays by 3");
    ASSERT_EQ(result.outNextTick.kind, TIMELINE_EVENT_EXPLOSION_ADVANCE, "poison cloud schedules next tick");
    ASSERT_EQ((int)result.outNextTick.fireAtTick, 251, "poison cloud next tick +1");
}


static void test_poison_cloud_single_monster_overlap_tick_boundary(void) {
    struct ExplosionInstance_Compat explosion;
    struct ExplosionInstance_Compat next;
    struct CellContentDigest_Compat digest;
    struct ExplosionTickResult_Compat result;
    struct TimelineQueue_Compat queue;
    struct TimelineEvent_Compat queued;
    struct TimelineEvent_Compat popped;

    printf("  poison cloud single monster overlap tick boundary...\n");

    memset(&explosion, 0, sizeof(explosion));
    explosion.slotIndex = 7;
    explosion.explosionType = C007_EXPLOSION_POISON_CLOUD;
    explosion.mapIndex = 0;
    explosion.mapX = 10;
    explosion.mapY = 11;
    explosion.cell = EXPLOSION_CELL_CENTERED;
    explosion.centered = 1;
    explosion.attack = 96;
    explosion.currentFrame = 4;
    explosion.maxFrames = 30;
    explosion.ownerKind = PROJECTILE_OWNER_CHAMPION;
    explosion.ownerIndex = 2;

    memset(&digest, 0, sizeof(digest));
    digest.destMapIndex = 0;
    digest.destMapX = 10;
    digest.destMapY = 11;
    digest.destHasCreatureGroup = 1;
    /* C10 Mummy carries Resistances 0x0F15, i.e. M061 nibble 0xF =
     * C15_IMMUNE_TO_POISON, and GROUP.C F0192 short-circuits immunity to 0 —
     * a poison cloud emits NO group action against it.  Use C02 Giggler
     * (0x0235 -> r=2) so this gate still covers the damage path.  The old
     * "C10 (r=5)" expectation came from a fabricated resistance table. */
    digest.destCreatureType = 2;
    digest.destCreatureCellMask = 0x04;

    /* ReDMCSB source-lock:
     *   PROJEXPL.C F0220 lines 857-866: poison cloud damages the group
     *     only when the explosion is not on the party square, then decays
     *     Attack by 3 and schedules Map_Time+1.
     *   GROUP.C F0191/F0192 lines 932-1010: the group handoff is a single
     *     all-creatures damage call after poison-resistance adjustment. */
    ASSERT_EQ(F0822_EXPLOSION_Advance_Compat(&explosion, &digest, 777, NULL, &next, &result),
              1, "poison cloud single monster tick ok");
    ASSERT_EQ(result.emittedCombatActionPartyCount, 0, "monster overlap emits no party action");
    ASSERT_EQ(result.emittedCombatActionGroupCount, 1, "monster overlap emits one group action");
    ASSERT_EQ(result.outActionGroup.kind, COMBAT_ACTION_APPLY_DAMAGE_GROUP, "monster overlap group damage kind");
    ASSERT_EQ(result.outActionGroup.targetMapX, 10, "monster overlap group target x");
    ASSERT_EQ(result.outActionGroup.targetMapY, 11, "monster overlap group target y");
    ASSERT_EQ(result.outActionGroup.defenderSlotOrCreatureIndex, 2, "monster overlap preserves creature type");
    ASSERT_EQ(result.outActionGroup.rawAttackValue, 8, "poison cloud attack 96 >> 5 = 3, F0192 for C02 (r=2): 3*8/3 = 8");
    ASSERT_EQ(result.resultKind, EXPLOSION_RESULT_ADVANCED_FRAME, "monster overlap cloud continues");
    ASSERT_EQ(result.despawn, 0, "monster overlap cloud remains live");
    ASSERT_EQ(next.attack, 93, "monster overlap cloud decays by 3 at boundary");
    ASSERT_EQ(result.outNextTick.kind, TIMELINE_EVENT_EXPLOSION_ADVANCE, "monster overlap schedules next cloud tick");
    ASSERT_EQ((int)result.outNextTick.fireAtTick, 778, "monster overlap schedules tick+1");
    ASSERT_EQ(result.outNextTick.mapX, 10, "monster overlap next tick x");
    ASSERT_EQ(result.outNextTick.mapY, 11, "monster overlap next tick y");
    ASSERT_EQ(result.outNextTick.aux0, 7, "monster overlap next tick slot");
    ASSERT_EQ(result.newCurrentFrame, 5, "monster overlap advances exactly one frame");

    ASSERT_EQ(F0720_TIMELINE_Init_Compat(&queue, 777), 1, "monster overlap timeline init ok");
    ASSERT_EQ(F0721_TIMELINE_Schedule_Compat(&queue, &result.outNextTick),
              1, "monster overlap schedules follow-up into queue");
    ASSERT_EQ(F0722_TIMELINE_Peek_Compat(&queue, &queued),
              1, "monster overlap queued follow-up is visible");
    ASSERT_EQ(queued.fireAtTick <= 777u, 0, "monster overlap follow-up is not due on same tick");
    ASSERT_EQ(F0724_TIMELINE_Tick_Compat(&queue, 1), 1, "monster overlap advances queue one tick");
    ASSERT_EQ(queued.fireAtTick <= queue.nowTick, 1, "monster overlap follow-up is due at tick+1");
    ASSERT_EQ(F0723_TIMELINE_Pop_Compat(&queue, &popped), 1, "monster overlap pops one follow-up");
    ASSERT_EQ(popped.kind, TIMELINE_EVENT_EXPLOSION_ADVANCE, "monster overlap popped explosion event kind");
    ASSERT_EQ(popped.fireAtTick, 778u, "monster overlap popped tick boundary");
    ASSERT_EQ(queue.count, 0, "monster overlap queue contains no duplicate follow-up");
}


static void test_harm_non_material_materializer_attack_only(void) {
    int attack = -1;
    struct RngState_Compat rng;
    struct RngState_Compat expectedRng;
    int expectedAttack;

    printf("  harm non-material Materializer/Zytaz attack-only damage...\n");

    ASSERT_EQ(F0830_EXPLOSION_HarmNonMaterialCreatureAttack_Compat(
                  72, 19, 1, 0x00, NULL, &attack),
              1, "materializer idle helper ok");
    ASSERT_EQ(attack, 0, "party-map idle Materializer takes no harm-non-material damage");

    ASSERT_EQ(F0830_EXPLOSION_HarmNonMaterialCreatureAttack_Compat(
                  72, 19, 1, 0x80, NULL, &attack),
              1, "materializer attacking helper ok");
    ASSERT_EQ(attack, 63, "attacking Materializer uses base minus one-eighth without rng");

    F0730_COMBAT_RngInit_Compat(&rng, 5);
    F0730_COMBAT_RngInit_Compat(&expectedRng, 5);
    expectedAttack = 63 + F0732_COMBAT_RngRandom_Compat(&expectedRng, 19)
                         + F0732_COMBAT_RngRandom_Compat(&expectedRng, 4);
    ASSERT_EQ(F0830_EXPLOSION_HarmNonMaterialCreatureAttack_Compat(
                  72, 19, 1, 0x80, &rng, &attack),
              1, "materializer attacking rng helper ok");
    ASSERT_EQ(attack, expectedAttack, "attacking Materializer damage applies +random(2*(attack>>3)+1)+random(4)");
    ASSERT_EQ((int)rng.seed, (int)expectedRng.seed, "attacking Materializer consumes exactly two rng rolls");

    ASSERT_EQ(F0830_EXPLOSION_HarmNonMaterialCreatureAttack_Compat(
                  72, 8, 1, 0x00, NULL, &attack),
              1, "non-material non-Materializer helper ok");
    ASSERT_EQ(attack, 72, "other non-material creatures use normal harm-non-material damage");

    ASSERT_EQ(F0830_EXPLOSION_HarmNonMaterialCreatureAttack_Compat(
                  72, 19, 0, 0x00, NULL, &attack),
              1, "off-party-map Materializer helper ok");
    ASSERT_EQ(attack, 72, "off-party-map Materializer uses normal damage path");

    ASSERT_EQ(F0830_EXPLOSION_HarmNonMaterialCreatureAttack_Compat(
                  72, 19, 1, 0x80, NULL, NULL),
              0, "null out attack rejected");
}



/* ── Main ────────────────────────────────────────────────────────── */

int main(void) {
    printf("DM1 V1 Projectile/Explosion Render Tests\n");

    test_projectile_aspect_table();
    test_projectile_graphic_indices();
    test_projectile_bitmap_deltas();
    test_projectile_subtype_mapping();
    test_f0142_signed_projectile_aspect_contract();
    test_thrown_object_material_resolution();
    test_projectile_scale();
    test_projectile_d4_far_box();
    test_projectile_renderable_and_effect_particle();
    test_f0115_thing_layer_receipt();
    test_f0115_runtime_summary();
    test_f0115_runtime_instance_summary();
    test_f0115_runtime_summary_from_world();
    test_f0115_world_candidates_real_pc34_data();
    test_f0141_f0032_f0033_raw_object_icon_path();
    test_f0144_raw_group_attributes();
    test_projectile_sprite_blit_plan();
    test_projectile_flip_flags();
    test_projectile_orientation_source_contract();
    test_explosion_type_to_aspect();
    test_explosion_aspect_to_graphic();
    test_explosion_size_class();
    test_explosion_pattern_graphic();
    test_explosion_base_scale();
    test_smoke_detection();
    test_explosion_sprite_blit_plan();
    test_draw_order();
    test_f0115_thing_layer_receipt_filters_static_effects();
    test_f0115_thing_route_receipt_filters_hoc_payload_items();
    test_aspect_data_cross_check();
    test_spell_graphic_indices();
    test_projectile_travel_blockers();
    test_projectile_side_cell_blockers();
    test_poison_cloud_party_damage_over_time();
    test_poison_cloud_single_monster_overlap_tick_boundary();
    test_harm_non_material_materializer_attack_only();

    if (g_failures == 0) {
        printf("All tests passed.\n");
        return 0;
    } else {
        fprintf(stderr, "%d test failure(s).\n", g_failures);
        return 1;
    }
}
