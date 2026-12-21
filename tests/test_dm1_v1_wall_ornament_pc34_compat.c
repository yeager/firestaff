#include "dm1_v1_wall_ornament_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int g_passed;
static int g_failed;

static void expect_int(const char *name, int got, int want)
{
    if (got != want) {
        printf("FAIL %s got=%d want=%d\n", name, got, want);
        ++g_failed;
        return;
    }
    printf("PASS %s == %d\n", name, want);
    ++g_passed;
}

static void expect_zone(const char *name,
                        int coordSet,
                        int viewWallIndex,
                        int x,
                        int y,
                        int w,
                        int h)
{
    DM1_WallOrnamentZoneBlitPc34 blit;
    int ok = dm1_v1_wall_ornament_zone_pc34(
        coordSet, viewWallIndex, &blit);
    expect_int(name, ok, 1);
    if (!ok) {
        return;
    }
    expect_int("zone.srcX", blit.srcX, 0);
    expect_int("zone.srcY", blit.srcY, 0);
    expect_int("zone.dstX", blit.dstX, x);
    expect_int("zone.dstY", blit.dstY, y);
    expect_int("zone.width", blit.width, w);
    expect_int("zone.height", blit.height, h);
}

int main(void)
{
    DM1_WallOrnamentZoneBlitPc34 blit;
    DM1_WallOrnamentViewSpecPc34 spec;
    DM1_WallOrnamentRenderPlanPc34 plan;
    DM1_FrontMirrorRenderPlanPc34 mirrorPlan;
    DM1_V1_WallOrnamentDefPc34 defaultDef;

    /* I34E GRAPHICS.DAT item 696, D1C records for sets 0,1,2,4,5,6,7,8.
     * F0107 copies F0791's F0635 result to C05; F0798 includes the last
     * pixel. Bitmap sizes are the corresponding native front graphics. */
    {
        static const struct {
            int16_t record[4];
            int width, height, x, y, w, h;
        } cases[] = {
            {{0,4,112,50}, 28,28, 98,36,28,28},
            {{0,4,112,64}, 96,56, 64,36,96,56},
            {{7,4,112,119},22,28,101,92,22,28},
            {{0,4,111,46}, 88, 4, 67,44,88, 4},
            {{0,4,112,51}, 48,43, 88,29,48,43},
            {{7,4,112,119},96,111,64,9,96,111},
            {{5,4,112,36}, 90,56, 67,36,90,56},
            {{0,4,111,77}, 12,28,105,63,12,28}
        };
        for (size_t i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
            int ok = dm1_v1_wall_ornament_layout_zone_pc34(
                cases[i].record, cases[i].width, cases[i].height, &blit);
            expect_int("layout.valid", ok, 1);
            if (!ok) continue;
            expect_int("layout.x", blit.dstX, cases[i].x);
            expect_int("layout.y", blit.dstY, cases[i].y);
            expect_int("layout.width", blit.width, cases[i].w);
            expect_int("layout.height", blit.height, cases[i].h);
        }
        {
            static const int16_t clipped[4] = {0,4,2,2};
            static const int16_t bad_parent[4] = {0,5,112,64};
            expect_int("layout.clip", dm1_v1_wall_ornament_layout_zone_pc34(clipped, 8, 8, &blit), 1);
            expect_int("layout.clip.srcX", blit.srcX, 2);
            expect_int("layout.clip.srcY", blit.srcY, 2);
            expect_int("layout.clip.width", blit.width, 6);
            expect_int("layout.clip.height", blit.height, 6);
            expect_int("layout.parent", dm1_v1_wall_ornament_layout_zone_pc34(bad_parent, 8, 8, &blit), 0);
            expect_int("layout.empty", dm1_v1_wall_ornament_layout_zone_pc34(clipped, 0, 8, &blit), 0);
        }
    }

    /* ReDMCSB DUNVIEW.C G0194: wall ornament global index to G0205
     * coordinate-set index. */
    expect_int("coord_set.out_of_range.low",
               dm1_v1_wall_ornament_coord_set_index_pc34(-1), 0);
    expect_int("coord_set.0",
               dm1_v1_wall_ornament_coord_set_index_pc34(0), 7);
    expect_int("coord_set.11",
               dm1_v1_wall_ornament_coord_set_index_pc34(11), 2);
    expect_int("coord_set.43",
               dm1_v1_wall_ornament_coord_set_index_pc34(43), 5);
    expect_int("coord_set.59",
               dm1_v1_wall_ornament_coord_set_index_pc34(59), 6);
    expect_int("coord_set.out_of_range.high",
               dm1_v1_wall_ornament_coord_set_index_pc34(60), 0);

    /* No source-owned G0205 table means no geometry. The legacy helper must
     * not manufacture perspective rectangles. */
    memset(&defaultDef, 0xA5, sizeof(defaultDef));
    DM1_V1_WallOrnament_SetupDefaultCoordsPc34Compat(&defaultDef);
    expect_int("default_coords.closed.x", defaultDef.coords[0].x, 0);
    expect_int("default_coords.closed.y", defaultDef.coords[0].y, 0);
    expect_int("default_coords.closed.w", defaultDef.coords[0].w, 0);
    expect_int("default_coords.closed.h", defaultDef.coords[0].h, 0);
    expect_int("default_coords.closed.depth", defaultDef.coords[0].depth, 0);
    expect_int("default_coords.closed.side", defaultDef.coords[0].side, 0);

    /* ReDMCSB DUNVIEW.C G0205: {X1, X2, Y1, Y2, ByteWidth, Height};
     * destination width/height are derived from inclusive X/Y bounds. */
    expect_zone("zone.coord0.d1c",
                0, 12, 96, 36, 32, 28);
    expect_zone("zone.coord5.d1c_mirror",
                5, 12, 80, 29, 64, 43);
    expect_zone("zone.coord7.fullscreen_d1c",
                7, 12, 32, 9, 160, 111);
    expect_int("zone.null",
               dm1_v1_wall_ornament_zone_pc34(0, 0, NULL), 0);
    expect_int("zone.bad_coord",
               dm1_v1_wall_ornament_zone_pc34(-1, 0, &blit), 0);
    expect_int("zone.bad_view",
               dm1_v1_wall_ornament_zone_pc34(0, 13, &blit), 0);

    /* ReDMCSB DUNVIEW.C F0107 PC34/I34E right-side left-wall flips. */
    expect_int("flip.d3r_left",
               dm1_v1_wall_ornament_flip_horizontal_pc34(1), 1);
    expect_int("flip.d2r_left",
               dm1_v1_wall_ornament_flip_horizontal_pc34(6), 1);
    expect_int("flip.d1r_left",
               dm1_v1_wall_ornament_flip_horizontal_pc34(11), 1);
    expect_int("flip.front",
               dm1_v1_wall_ornament_flip_horizontal_pc34(12), 0);
    expect_int("flip.left_side",
               dm1_v1_wall_ornament_flip_horizontal_pc34(10), 0);

    /* The old global helper has no source F0174 map alcove list and must not
     * substitute the former hard-coded 1/2/3 list. */
    expect_int("alcove.global.no_map_metadata",
               dm1_v1_wall_ornament_is_alcove_global_pc34(1), 0);

    /* F0174 current-map alcove list wiring: with the DUNGEON.DAT-loaded
     * wall ornament table wired (G0261 equivalent), the G0267-equivalent
     * list is built by matching each slot's global index against the G0192
     * source table, and both classifiers consult that real map data. */
    {
        /* Map-shaped table: slot 2 -> global 2 (Vi Altar), slot 5 ->
         * global 1 (Square Alcove), slot 7 -> 0 (inscription), rest -1. */
        static const int kMapWallOrnaments[16] = {
            -1, -1, 2, -1, -1, 1, -1, 0,
            -1, -1, -1, -1, -1, -1, -1, -1
        };
        expect_int("alcove.wire.count",
                   dm1_v1_wall_ornament_wire_current_map_alcove_list_pc34(
                       3, kMapWallOrnaments, 16), 2);
        expect_int("alcove.wire.map",
                   dm1_v1_wall_ornament_current_map_alcove_list_map_pc34(), 3);
        expect_int("alcove.global.vi_altar",
                   dm1_v1_wall_ornament_is_alcove_global_pc34(2), 1);
        expect_int("alcove.global.square_alcove",
                   dm1_v1_wall_ornament_is_alcove_global_pc34(1), 1);
        expect_int("alcove.global.arched_not_on_map",
                   dm1_v1_wall_ornament_is_alcove_global_pc34(3), 0);
        expect_int("alcove.global.inscription_never",
                   dm1_v1_wall_ornament_is_alcove_global_pc34(0), 0);
        expect_int("alcove.global.negative",
                   dm1_v1_wall_ornament_is_alcove_global_pc34(-1), 0);
        expect_int("alcove.ordinal.slot2",
                   dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(3), 1);
        expect_int("alcove.ordinal.slot5",
                   dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(6), 1);
        expect_int("alcove.ordinal.slot0_not_alcove",
                   dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(1), 0);
        expect_int("alcove.ordinal.inscription_slot",
                   dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(8), 0);
        expect_int("alcove.ordinal.zero",
                   dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(0), 0);
        dm1_v1_wall_ornament_clear_current_map_alcove_list_pc34();
        expect_int("alcove.clear.map",
                   dm1_v1_wall_ornament_current_map_alcove_list_map_pc34(), -1);
        expect_int("alcove.clear.fails_closed",
                   dm1_v1_wall_ornament_is_alcove_global_pc34(2), 0);
        expect_int("alcove.clear.ordinal_fails_closed",
                   dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(3), 0);
        expect_int("alcove.wire.null_table",
                   dm1_v1_wall_ornament_wire_current_map_alcove_list_pc34(
                       0, NULL, 16), 0);
        expect_int("alcove.wire.null_fails_closed",
                   dm1_v1_wall_ornament_is_alcove_global_pc34(1), 0);
    }

    /* DM1-owned F0107 projection list. */
    expect_int("view_spec.count",
               dm1_v1_wall_ornament_view_spec_count_pc34(), 15);
    expect_int("view_spec.null",
               dm1_v1_wall_ornament_view_spec_pc34(0, NULL), 0);
    expect_int("view_spec.bad_low",
               dm1_v1_wall_ornament_view_spec_pc34(-1, &spec), 0);
    expect_int("view_spec.bad_high",
               dm1_v1_wall_ornament_view_spec_pc34(15, &spec), 0);
    expect_int("view_spec.0.ok",
               dm1_v1_wall_ornament_view_spec_pc34(0, &spec), 1);
    expect_int("view_spec.0.forward", spec.relForward, 3);
    expect_int("view_spec.0.side", spec.relSide, -1);
    expect_int("view_spec.0.view", spec.viewWallIndex, 0);
    expect_int("view_spec.0.compact", spec.unreadableInscriptionCompactBox, 0);
    expect_int("view_spec.12.ok",
               dm1_v1_wall_ornament_view_spec_pc34(12, &spec), 1);
    expect_int("view_spec.12.forward", spec.relForward, 1);
    expect_int("view_spec.12.side", spec.relSide, 0);
    expect_int("view_spec.12.view", spec.viewWallIndex, 12);
    expect_int("view_spec.13.ok",
               dm1_v1_wall_ornament_view_spec_pc34(13, &spec), 1);
    expect_int("view_spec.13.forward", spec.relForward, 3);
    expect_int("view_spec.13.side", spec.relSide, -2);
    expect_int("view_spec.13.view", spec.viewWallIndex, 13);
    expect_int("view_spec.14.ok",
               dm1_v1_wall_ornament_view_spec_pc34(14, &spec), 1);
    expect_int("view_spec.14.side", spec.relSide, 2);
    expect_int("view_spec.14.view", spec.viewWallIndex, 14);
    expect_int("view_draw_order.0",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(0), 13);
    expect_int("view_draw_order.1",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(1), 14);
    expect_int("view_draw_order.2",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(2), 0);
    expect_int("view_draw_order.4",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(4), 1);
    expect_int("view_draw_order.5",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(5), 4);
    expect_int("view_draw_order.6",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(6), 3);
    expect_int("view_draw_order.9",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(9), 6);
    expect_int("view_draw_order.bad_low",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(-1), -1);
    expect_int("view_draw_order.bad_high",
               dm1_v1_wall_ornament_view_draw_order_at_pc34(15), -1);

    {
        static const int expected[8][2][3] = {
            {{0,31,42},{0,192,43}}, {{0,22,48},{0,202,50}},
            {{7,30,67},{7,191,66}}, {{0,22,51},{0,202,51}},
            {{0,22,42},{0,202,43}}, {{0,24,45},{0,202,44}},
            {{7,19,75},{7,206,75}}, {{5,18,41},{5,205,38}}
        };
        int set, side;
        for (set = 0; set < 8; ++set) for (side = 0; side < 2; ++side) {
            int type = -1, x = -1, y = -1;
            expect_int("outer.anchor.ok",
                dm1_v1_wall_ornament_outer_d3_layout_anchor_pc34(
                    set, 13 + side, &type, &x, &y), 1);
            expect_int("outer.anchor.type", type, expected[set][side][0]);
            expect_int("outer.anchor.x", x, expected[set][side][1]);
            expect_int("outer.anchor.y", y, expected[set][side][2]);
        }
        expect_int("outer.anchor.bad_set",
            dm1_v1_wall_ornament_outer_d3_layout_anchor_pc34(-1,13,NULL,NULL,NULL),0);
    }

    /* Render plans own native graphic binding, palette, transparency,
     * flip, and optional unreadable-inscription height clamp. */
    expect_int("plan.null",
               dm1_v1_wall_ornament_render_plan_pc34(0, 12, 0, NULL), 0);
    expect_int("plan.bad_global",
               dm1_v1_wall_ornament_render_plan_pc34(-1, 12, 0, &plan), 0);
    expect_int("plan.bad_global.after_g0194",
               dm1_v1_wall_ornament_render_plan_pc34(60, 12, 0, &plan), 0);
    expect_int("plan.bad_view",
               dm1_v1_wall_ornament_render_plan_pc34(0, 15, 0, &plan), 0);
    expect_int("plan.outer_d3l2.ok",
               dm1_v1_wall_ornament_render_plan_pc34(0, 13, 0, &plan), 1);
    expect_int("plan.outer_d3l2.graphic", plan.graphicIndex, 259);
    expect_int("plan.outer_d3l2.anchor_x", plan.dstX, 18);
    expect_int("plan.outer_d3l2.anchor_y", plan.dstY, 41);
    expect_int("plan.outer_d3l2.scale_x", plan.sourceScaleX32, 30);
    expect_int("plan.outer_d3l2.scale_y", plan.sourceScaleY32, 14);
    expect_int("plan.outer_d3l2.flip", plan.flipHorizontal, 0);
    expect_int("plan.outer_d3r2.ok",
               dm1_v1_wall_ornament_render_plan_pc34(0, 14, 0, &plan), 1);
    expect_int("plan.outer_d3r2.flip", plan.flipHorizontal, 1);

    expect_int("plan.inscription.d1c.ok",
               dm1_v1_wall_ornament_render_plan_pc34(0, 12, 0, &plan), 1);
    expect_int("plan.inscription.d1c.graphic", plan.graphicIndex, 260);
    expect_int("plan.inscription.d1c.dstX", plan.dstX, 32);
    expect_int("plan.inscription.d1c.dstY", plan.dstY, 9);
    expect_int("plan.inscription.d1c.width", plan.width, 160);
    expect_int("plan.inscription.d1c.height", plan.height, 111);
    expect_int("plan.inscription.d1c.transparent", plan.transparentColor, 10);
    expect_int("plan.inscription.d1c.flip", plan.flipHorizontal, 0);
    expect_int("plan.inscription.d1c.native_palette", plan.paletteMapValid, 0);

    expect_int("plan.inscription.clamp.ok",
               dm1_v1_wall_ornament_render_plan_pc34(0, 12, 9, &plan), 1);
    expect_int("plan.inscription.clamp.height", plan.height, 9);

    expect_int("plan.mirror.d1c.ok",
               dm1_v1_wall_ornament_render_plan_pc34(43, 12, 0, &plan), 1);
    expect_int("plan.mirror.d1c.graphic", plan.graphicIndex, 346);
    expect_int("plan.mirror.d1c.dstX", plan.dstX, 80);
    expect_int("plan.mirror.d1c.dstY", plan.dstY, 29);
    expect_int("plan.mirror.d1c.width", plan.width, 64);
    expect_int("plan.mirror.d1c.height", plan.height, 43);

    expect_int("plan.d3r_left.ok",
               dm1_v1_wall_ornament_render_plan_pc34(1, 1, 0, &plan), 1);
    expect_int("plan.d3r_left.graphic", plan.graphicIndex, 261);
    expect_int("plan.d3r_left.flip", plan.flipHorizontal, 1);
    expect_int("plan.d3r_left.palette2", plan.paletteMap[2], 12);
    expect_int("plan.d3r_left.no_map_metadata", plan.isAlcove, 0);

    expect_int("plan.d2r_left.ok",
               dm1_v1_wall_ornament_render_plan_pc34(1, 6, 0, &plan), 1);
    expect_int("plan.d2r_left.graphic", plan.graphicIndex, 261);
    expect_int("plan.d2r_left.flip", plan.flipHorizontal, 1);
    expect_int("plan.d2r_left.palette1", plan.paletteMap[1], 12);

    /* F0174/F0107: the two original graphics are side/front variants.
     * G0190 belongs to the derived cache, not this native bitmap lookup. */
    {
        static const int expectedOffsets[13] = {
            0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1
        };
        int view;
        for (view = 0; view < 13; ++view) {
            char name[64];
            int scale = view <= 4 ? 14 : (view <= 9 ? 21 : 32);
            snprintf(name, sizeof(name), "plan.source.view%d.ok", view);
            expect_int(name,
                       dm1_v1_wall_ornament_render_plan_pc34(
                           1, view, 0, &plan), 1);
            snprintf(name, sizeof(name), "plan.source.view%d.index", view);
            expect_int(name, plan.graphicIndex,
                       259 + 2 + expectedOffsets[view]);
            snprintf(name, sizeof(name), "plan.source.view%d.scale_x", view);
            expect_int(name, plan.sourceScaleX32, scale);
            snprintf(name, sizeof(name), "plan.source.view%d.scale_y", view);
            expect_int(name, plan.sourceScaleY32, scale);
            snprintf(name, sizeof(name), "plan.source.view%d.derived", view);
            expect_int(name, plan.usesDerivedBitmap, view <= 9);
        }
        /* F0107 increments the native bitmap for both D1 side walls.
         * D1R additionally flips it horizontally. */
        expect_int("plan.d1l_right.native",
                   dm1_v1_wall_ornament_render_plan_pc34(1, 10, 0, &plan), 1);
        expect_int("plan.d1l_right.front_bitmap", plan.graphicIndex, 262);
        expect_int("plan.d1l_right.unflipped", plan.flipHorizontal, 0);
        expect_int("plan.d1r_left.native",
                   dm1_v1_wall_ornament_render_plan_pc34(1, 11, 0, &plan), 1);
        expect_int("plan.d1r_left.front_bitmap", plan.graphicIndex, 262);
        expect_int("plan.d1r_left.flipped", plan.flipHorizontal, 1);
    }

    /* The geometry-free PC admission includes native coordinate set 8,
     * which the eight-set legacy G0205 accessor cannot represent. */
    {
        DM1_WallOrnamentHostMaterialReceiptPc34 native;
        int global, view;
        expect_int("native.null", dm1_v1_wall_ornament_native_material_pc34(0, 0, NULL), 0);
        expect_int("native.bad_global", dm1_v1_wall_ornament_native_material_pc34(60, 0, &native), 0);
        expect_int("native.bad_view", dm1_v1_wall_ornament_native_material_pc34(0, 15, &native), 0);
        for (global = 0; global < 60; ++global) {
            for (view = 0; view < 15; ++view) {
                static const int front[15] = {0,0,1,1,1,0,0,1,1,1,1,1,1,0,0};
                int scale = view >= 13 || view <= 4 ? 14 : (view <= 9 ? 21 : 32);
                expect_int("native.all.ok", dm1_v1_wall_ornament_native_material_pc34(global, view, &native), 1);
                expect_int("native.all.graphic", native.plan.graphicIndex, 259 + global * 2 + front[view]);
                expect_int("native.all.scale_x", native.plan.sourceScaleX32, view >= 13 ? 30 : scale);
                expect_int("native.all.scale_y", native.plan.sourceScaleY32, scale);
                expect_int("native.all.no_geometry", native.plan.width | native.plan.height | native.plan.dstX | native.plan.dstY, 0);
            }
        }
        expect_int("native.set8.global7", dm1_v1_wall_ornament_coord_set_index_pc34(7), 8);
        expect_int("native.set8.global9", dm1_v1_wall_ornament_coord_set_index_pc34(9), 8);
        expect_int("legacy.set8.rejected", dm1_v1_wall_ornament_render_plan_pc34(7, 10, 0, &plan), 0);
    }

    /* DUNVIEW.C:3913-3928 front champion mirror render plan:
     * C346 ornament + C026 atlas portrait inside G0109. */
    expect_int("mirror.plan.null",
               dm1_v1_front_mirror_render_plan_pc34(0, NULL), 0);
    expect_int("mirror.plan.bad_ordinal",
               dm1_v1_front_mirror_render_plan_pc34(-1, &mirrorPlan), 0);
    expect_int("mirror.plan.18.ok",
               dm1_v1_front_mirror_render_plan_pc34(18, &mirrorPlan), 1);
    expect_int("mirror.plan.18.orn_graphic",
               mirrorPlan.ornament.graphicIndex, 346);
    expect_int("mirror.plan.18.orn_dstX", mirrorPlan.ornament.dstX, 80);
    expect_int("mirror.plan.18.orn_dstY", mirrorPlan.ornament.dstY, 29);
    expect_int("mirror.plan.18.orn_w", mirrorPlan.ornament.width, 64);
    expect_int("mirror.plan.18.orn_h", mirrorPlan.ornament.height, 43);
    expect_int("mirror.plan.18.orn_transparent",
               mirrorPlan.ornament.transparentColor, 10);
    /* dm1_v1_front_mirror_render_plan_pc34 applies the D2 palette override
     * for the C346 champion mirror (source color 5 -> display 3) so the
     * brown mirror frame paints correctly.  See test_dm1_v1_champion_mirror
     * for the render-receipt contract. */
    expect_int("mirror.plan.18.orn_native_palette",
               mirrorPlan.ornament.paletteMapValid, 1);
    expect_int("mirror.plan.18.portrait_graphic",
               mirrorPlan.portraitGraphicIndex, 26);
    expect_int("mirror.plan.18.srcX", mirrorPlan.portraitSrcX, 64);
    expect_int("mirror.plan.18.srcY", mirrorPlan.portraitSrcY, 58);
    expect_int("mirror.plan.18.dstX", mirrorPlan.portraitDstX, 96);
    expect_int("mirror.plan.18.dstY", mirrorPlan.portraitDstY, 35);
    expect_int("mirror.plan.18.w", mirrorPlan.portraitWidth, 32);
    expect_int("mirror.plan.18.h", mirrorPlan.portraitHeight, 29);
    expect_int("mirror.plan.18.transparent",
               mirrorPlan.portraitTransparentColor, 1);
    expect_int("mirror.plan.18.backingX", mirrorPlan.backingDstX, 80);
    expect_int("mirror.plan.18.backingY", mirrorPlan.backingDstY, 29);
    expect_int("mirror.plan.18.backingSourceW", mirrorPlan.backingSourceWidth, 48);
    expect_int("mirror.plan.18.backingSourceH", mirrorPlan.backingSourceHeight, 43);
    expect_int("mirror.plan.18.backingW", mirrorPlan.backingWidth, 64);
    expect_int("mirror.plan.18.backingH", mirrorPlan.backingHeight, 43);

    printf("# passed=%d failed=%d\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
