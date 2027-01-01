#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/csb/csb_v1_viewport_pc34_compat.c"

static uint8_t panel[96 * 88], ornament[16], mask[96 * 88], eye[80 * 74], button[8 * 9];
static int panel_width = 96, panel_height = 88;
static uint8_t native_top[70 * 3], native_top_d1[102 * 4], native_side_d3[16 * 43];
static int d2l_dispatch_count, d2r_dispatch_count, d1l_dispatch_count, d1r_dispatch_count, d3l_dispatch_count, d3r_dispatch_count;
static void check_d2l_dispatch(void *user, int x, int y, int view)
{
    (void)user;
    if (x == 2 && y == 3 && view == DM1_VIEW_DOOR_TRANSACTION_D2L)
        ++d2l_dispatch_count;
    if (x == 4 && y == 3 && view == DM1_VIEW_DOOR_TRANSACTION_D2R)
        ++d2r_dispatch_count;
    if (x == 2 && y == 4 && view == DM1_VIEW_DOOR_TRANSACTION_D1L)
        ++d1l_dispatch_count;
    if (x == 4 && y == 4 && view == DM1_VIEW_DOOR_TRANSACTION_D1R)
        ++d1r_dispatch_count;
    if (x == 2 && y == 2 && view == DM1_VIEW_DOOR_TRANSACTION_D3L)
        ++d3l_dispatch_count;
    if (x == 4 && y == 2 && view == DM1_VIEW_DOOR_BUTTON_D3R)
        ++d3r_dispatch_count;
}
static uint8_t native_center_d3[10 * 42];
static uint8_t native_side_d2c[18 * 65];
static uint8_t native_side_d1c[25 * 94];
static int d0_order[16], d0_order_count;
static int d0_order_provider(void *user, int graphic, const uint8_t **pixels, int *w, int *h)
{
    (void)user; (void)pixels; (void)w; (void)h;
    if ((graphic == 86 || graphic == 93 || graphic == 94) && d0_order_count < 16)
        d0_order[d0_order_count++] = graphic;
    return 0;
}
static int provider(void *user, int graphic, const uint8_t **pixels, int *w, int *h)
{
    (void)user;
    if (graphic == 89) {
        *pixels = native_center_d3; *w = 10; *h = 42; return 1;
    }
    if (graphic == 90) {
        *pixels = native_side_d3; *w = 16; *h = 43; return 1;
    }
    if (graphic == 88) {
        *pixels = native_side_d2c; *w = 18; *h = 65; return 1;
    }
    if (graphic == 87) {
        *pixels = native_side_d1c; *w = 25; *h = 94; return 1;
    }
    if (graphic == 91) {
        *pixels = native_top_d1; *w = 102; *h = 4; return 1;
    }
    if (graphic == 92) {
        *pixels = native_top; *w = 70; *h = 3; return 1;
    }
    if (graphic >= 246 && graphic <= 257) {
        *pixels = panel; *w = panel_width; *h = panel_height; return 1;
    }
    *w = 4; *h = 4;
    if (graphic == 441 || graphic == 442 || graphic == 447 || graphic == 452) *pixels = ornament;
    else if (graphic == 439) { *pixels = mask; *w = 96; *h = 88; }
    else if (graphic == 453) { *pixels = button; *w = 8; *h = 9; }
    else if (graphic == 440) { *pixels = eye; *w = 80; *h = 74; }
    else return 0;
    return 1;
}

int main(void)
{
    CSB_V1_ViewportConfig *cfg = calloc(1, sizeof(*cfg));
    CSB_V1_RuntimeProfile *runtime = calloc(1, sizeof(*runtime));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    uint8_t *page = malloc(DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
    uint8_t raw[80] = {0}, door[4] = {0};
    uint32_t rng = 0;
    DM1_CenterDoorHostMaterialReceiptPc34 receipt;
    int failures = 0;
    if (!cfg || !runtime || !dungeon || !page) return 2;
    runtime->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime->dungeon_handle = dungeon;
    dungeon->level_count = 1;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = sizeof(raw);
    dungeon->level_offsets[0] = 60;
    dungeon->level_widths[0] = dungeon->level_heights[0] = 1;
    dungeon->map_door_set0[0] = 0;
    raw[56] = 1; /* map descriptor door-ornament count */
    raw[61] = 0; /* map-local ordinal 1 -> global ornament 0 */
    cfg->runtime_profile = runtime;
    cfg->viewport_pixels = page;
    cfg->viewport_stride = DM1_VIEWPORT_WIDTH;
    cfg->graphic_provider_callback = provider;
    cfg->field_random_state = &rng;
    memset(panel, 1, sizeof(panel)); memset(ornament, 2, sizeof(ornament));
    memset(mask, 4, sizeof(mask)); memset(eye, 6, sizeof(eye));
    ornament[0] = 9; /* C09 is transparent */
    door[2] = 2; /* ordinal 1, horizontal */
    if (!dm1_v1_center_door_host_material_receipt_pc34(0, 4, 0, 0, &receipt) ||
        receipt.blitCount <= receipt.frameCount) return 2;
    {
        const DM1_CenterDoorBlitPc34 *b = &receipt.blits[receipt.frameCount];
        int x = b->dstX - b->srcX, y = b->dstY - b->srcY;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        if (!csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 4, DM1_VIEW_DOOR_BUTTON_D1C))
            ++failures;
        if (page[(y+22)*DM1_VIEWPORT_WIDTH+x+46] != 1 ||
            page[(y+22)*DM1_VIEWPORT_WIDTH+x+47] != 2) {
            fprintf(stderr, "F31 native ornament anchor or transparency mismatch\n");
            ++failures;
        }
        runtime->party_state.Event73CountThievesEye = 1;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 5, DM1_VIEW_DOOR_BUTTON_D1C);
        /* Destroyed mask follows ordinary ornament and Thieves' Eye. */
        if (page[(y+42)*DM1_VIEWPORT_WIDTH+x+46] != 4) {
            fprintf(stderr, "F31 destroyed mask layering mismatch\n");
            ++failures;
        }
    }
    /* Global ornament 6 owns C2006..C2008, anchored at the
     * lower-right of the temporary door bitmap. Exercise map translation. */
    raw[61] = 6;
    runtime->party_state.Event73CountThievesEye = 0;
    memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
    (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 4, DM1_VIEW_DOOR_BUTTON_D1C);
    {
        const DM1_CenterDoorBlitPc34 *b = &receipt.blits[receipt.frameCount];
        int x = b->dstX - b->srcX, y = b->dstY - b->srcY;
        if (page[(y+76)*DM1_VIEWPORT_WIDTH+x+58] != 1 ||
            page[(y+76)*DM1_VIEWPORT_WIDTH+x+59] != 2) {
            fprintf(stderr, "F31 corner ornament anchor mismatch\n");
            ++failures;
        }
    }
    /* F31 G0196 index 11 uses coordinate set 1, like index 10. */
    raw[61] = 11;
    memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
    (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 4, DM1_VIEW_DOOR_BUTTON_D1C);
    {
        const DM1_CenterDoorBlitPc34 *b = &receipt.blits[receipt.frameCount];
        int x = b->dstX - b->srcX, y = b->dstY - b->srcY;
        if (page[(y+42)*DM1_VIEWPORT_WIDTH+x+46] != 1 ||
            page[(y+42)*DM1_VIEWPORT_WIDTH+x+47] != 2) {
            fprintf(stderr, "F31 last ornament coordinate set mismatch\n");
            ++failures;
        }
    }
    /* F0111 flips the panel and ordinary ornament before applying
     * the unflipped eye and destroyed masks. Use asymmetric pixels. */
    raw[61] = 0;
    dungeon->map_door_set0[0] = 3;
    rng = 7u;
    {
        uint32_t expected_rng = rng;
        int random4 = 0;
        const DM1_CenterDoorBlitPc34 *b = &receipt.blits[receipt.frameCount];
        int x = b->dstX - b->srcX, y = b->dstY - b->srcY;
        (void)csb_v1_f0247_launcher_next_random_masked_pc34_compat(
            &expected_rng, 3, &random4);
        if (!random4) return 2;
        runtime->party_state.Event73CountThievesEye = 1;
        memset(eye, 6, sizeof(eye)); eye[0] = 7;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 4, DM1_VIEW_DOOR_BUTTON_D1C);
        if (rng != expected_rng || page[(y+7)*DM1_VIEWPORT_WIDTH+x+8] != 7) {
            fprintf(stderr, "F31 eye mask must follow animated flip\n");
            ++failures;
        }
        rng = 7u;
        memset(mask, 4, sizeof(mask)); mask[0] = 7;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 5, DM1_VIEW_DOOR_BUTTON_D1C);
        if (rng != expected_rng || page[y*DM1_VIEWPORT_WIDTH+x] != 7) {
            fprintf(stderr, "F31 destroyed mask must follow animated flip\n");
            ++failures;
        }
        dungeon->map_door_set0[0] = 0;
    }
    raw[61] = 0;
    /* F31 D3 scales 4x4 to 1x1 (M078), samples at half the
     * 6-bit increment and applies G0200 before the C09 transparent test. */
    panel_width = 44; panel_height = 38;
    memset(ornament, 2, sizeof(ornament));
    ornament[10] = 8;
    runtime->party_state.Event73CountThievesEye = 0;
    memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
    if (!dm1_v1_center_door_host_material_receipt_pc34(2, 4, 0, 0, &receipt) ||
        receipt.blitCount <= receipt.frameCount) return 2;
    (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 4, DM1_VIEW_DOOR_BUTTON_D3C);
    {
        const DM1_CenterDoorBlitPc34 *b = &receipt.blits[receipt.frameCount];
        int x = b->dstX - b->srcX, y = b->dstY - b->srcY;
        if (page[(y+13)*DM1_VIEWPORT_WIDTH+x+21] != 3 ||
            page[(y+13)*DM1_VIEWPORT_WIDTH+x+22] != 1) {
            fprintf(stderr, "F31 D3 shrink or palette mismatch\n");
            ++failures;
        }
    }
    /* ReDMCSB DUNVIEW.C:1045 G0201 maps all 16 D2 colors.
     * Check the actual scaled layer, including C09 transparency. */
    {
        static const uint8_t expected[16] = {
            0,1,2,3,4,3,6,7,5,9,10,11,12,13,14,15
        };
        uint8_t layer[64 * 61], source[4 * 4];
        for (int color = 0; color < 16; ++color) {
            int painted = 0;
            memset(layer, 0xee, sizeof(layer));
            memset(source, color, sizeof(source));
            if (!csb_v1_viewport_f31_ornament_layer_pc34(
                    layer, 64, 61, source, 4, 4, 0, 1, 0)) {
                ++failures;
                continue;
            }
            for (size_t j = 0; j < sizeof(layer); ++j) {
                if (layer[j] == 0xee) continue;
                ++painted;
                if (layer[j] != expected[color]) ++failures;
            }
            if ((color == 9 && painted != 0) || (color != 9 && painted != 4))
                ++failures;
        }
    }
    /* F0116 uses C3720..29 under C131 (30,29). Both editions
     * store the same anchors as C3740..49 under C133 (150,29). */
    {
        DM1_SideDoorBlitPc34 b[2];
        if (csb_v1_viewport_f31_side_door_blits_pc34(0, 4, 0, 44, 38, b) != 1 ||
            b[0].srcX != 1 || b[0].dstX != 30 || b[0].dstY != 29 ||
            b[0].width != 43 || b[0].height != 38) ++failures;
        for (int state = 1; state <= 3; ++state) {
            if (csb_v1_viewport_f31_side_door_blits_pc34(0, state, 1, 44, 38, b) != 1 ||
                b[0].srcY != 37 - state*10 || b[0].dstX != 30 ||
                b[0].dstY != 29 || b[0].height != state*10+1) ++failures;
            if (csb_v1_viewport_f31_side_door_blits_pc34(0, state, 0, 44, 38, b) != 2 ||
                b[0].srcX != 43-6*state || b[0].dstX != 30 ||
                b[0].width != state*6+1 || b[1].srcX != 0 ||
                b[1].dstX != 78-state*6 || b[1].width != state*6-4) ++failures;
        }
    }
    /* C696 C3740..49 and F0635/F0654 clipping and shifts. */
    {
        DM1_SideDoorBlitPc34 b[2];
        if (csb_v1_viewport_f31_side_door_blits_pc34(1, 4, 0, 44, 38, b) != 1 ||
            b[0].dstX != 151 || b[0].dstY != 29 || b[0].width != 43 ||
            b[0].height != 38) ++failures;
        for (int state = 1; state <= 3; ++state) {
            if (csb_v1_viewport_f31_side_door_blits_pc34(1, state, 1, 44, 38, b) != 1 ||
                b[0].srcY != 37 - state*10 || b[0].height != state*10 + 1 ||
                b[0].dstX != 150 || b[0].dstY != 29) ++failures;
            if (csb_v1_viewport_f31_side_door_blits_pc34(1, state, 0, 44, 38, b) != 2 ||
                b[0].srcX != 43 - 6*state || b[0].dstX != 150 ||
                b[0].width != 6*state + 1 || b[1].srcX != 0 ||
                b[1].dstX != 198 - 6*state || b[1].width != 6*state - 4)
                ++failures;
        }
    }
    /* F0116 draws a D3L panel and never calls F0110 for its button. */
    {
        uint8_t side_raw[256] = {0};
        side_raw[70] = 0x9c; /* side door, closed */
        side_raw[92] = 0x40; /* button bit belongs to the door */
        dungeon->raw_data = side_raw;
        dungeon->raw_size = sizeof(side_raw);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 0;
        runtime->party_dir = 0;
        memset(panel, 3, sizeof(panel));
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, -1);
        if (page[29*DM1_VIEWPORT_WIDTH+30] != 3 ||
            page[29*DM1_VIEWPORT_WIDTH+29] != 0xee ||
            page[29*DM1_VIEWPORT_WIDTH+73] != 0xee) {
            fprintf(stderr, "F31 D3L panel clipping mismatch\n");
            ++failures;
        }
    }
    /* Active D3R side-door transaction, F0111 destroyed mask after flip. */
    {
        uint8_t side_raw[256] = {0};
        side_raw[70] = 0x9d; /* oriented side door, thing list, destroyed */
        dungeon->raw_data = side_raw;
        dungeon->raw_size = sizeof(side_raw);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 3;
        runtime->party_dir = 0;
        rng = 7u;
        memset(mask, 4, sizeof(mask));
        /* D3 scale maps bitmap (20,15) to mask source (44,35). */
        mask[35*96+44] = 7;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_BUTTON_D3R);
        /* G0198 maps source color 7 to 6 at D3. */
        if (page[44*DM1_VIEWPORT_WIDTH+171] != 6) {
            fprintf(stderr, "F31 D3R destroyed mask must follow animated flip\n");
            ++failures;
        }
    }
    /* F0110 D3R C1950 is center-anchored at (199,41).
     * An open door keeps the button visible without a panel overlay. */
    {
        uint8_t raw_button[256] = {0};
        raw_button[70] = 0x98;
        raw_button[92] = 0x40;
        dungeon->raw_data = raw_button;
        dungeon->raw_size = sizeof(raw_button);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        memset(button, 10, sizeof(button));
        button[1*8+1] = 2;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_BUTTON_D3R);
        if (page[39*DM1_VIEWPORT_WIDTH+197] != 0x1c ||
            page[39*DM1_VIEWPORT_WIDTH+198] != 0xee) {
            fprintf(stderr, "F31 D3R button anchor or scale mismatch\n");
            ++failures;
        }
    }
    /* C1950..53 are centered anchors; D3/D2 shrink with G0198/G0199,
     * while D1 retains native colors and dimensions. */
    {
        static const int x[4] = {197, 137, 150, 167};
        static const int y[4] = {39, 41, 42, 43};
        static const int color[4] = {0x1c, 0x1c, 0x11, 0x12};
        memset(button, 2, sizeof(button));
        for (int view = 0; view < 4; ++view) {
            memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
            if (!csb_v1_viewport_f31_door_button_raster_pc34(
                    button, 8, 9, view, page, DM1_VIEWPORT_WIDTH, 0) ||
                page[y[view]*DM1_VIEWPORT_WIDTH+x[view]] != color[view]) {
                fprintf(stderr, "F31 button view %d mismatch\n", view);
                ++failures;
            }
        }
    }
    /* F0110 is shared by the Amiga MEDIA720 variants. The panel is
     * deliberately open so this exercises only the live button transaction. */
    {
        static const int variants[] = {
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI,
            CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA,
            CSB_V1_VARIANT_ST21_EN
        };
        static const int x[] = {197, 137, 150, 167};
        static const int y[] = {39, 41, 42, 43};
        static const int color[] = {0x1c, 0x1c, 0x11, 0x12};
        uint8_t raw_button[256] = {0};
        raw_button[70] = 0x98;
        raw_button[92] = 0x40;
        dungeon->raw_data = raw_button;
        dungeon->raw_size = sizeof(raw_button);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        runtime->party_dir = 0;
        memset(button, 2, sizeof(button));
        for (size_t v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
            runtime->variant_id = variants[v];
            for (int view = 0; view < 4; ++view) {
                memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
                csb_v1_viewport_f31_door_front_transaction_pc34(cfg, 0, 0, view);
                int expected = variants[v] == CSB_V1_VARIANT_ST21_EN
                    ? 0xee : color[view];
                if (page[y[view] * DM1_VIEWPORT_WIDTH + x[view]] != expected) {
                    fprintf(stderr, "Native F0110 variant %d view %d mismatch\n",
                            variants[v], view);
                    ++failures;
                }
            }
        }
        runtime->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        raw_button[92] = 0;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(cfg, 0, 0, 3);
        if (page[43 * DM1_VIEWPORT_WIDTH + 167] != 0xee) ++failures;
    }
    /* MEDIA720 C3730/C3760/C3790, clipped by C126/C127/C128.
     * A33 GRAPHICS.DAT gives these zones. Exercise
     * the live callback with open and closed panels for every center view. */
    {
        static const int variants[] = {
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
        };
        static const int xs[] = {90, 80, 64}, ys[] = {30, 24, 16};
        static const int widths[] = {44, 64, 96}, heights[] = {38, 59, 86};
        static const int views[] = {
            DM1_VIEW_DOOR_BUTTON_D3C, DM1_VIEW_DOOR_BUTTON_D2C,
            DM1_VIEW_DOOR_BUTTON_D1C
        };
        uint8_t raw_center[256] = {0};
        raw_center[70] = 0x9c; /* closed front door with a thing list */
        dungeon->raw_data = raw_center;
        dungeon->raw_size = sizeof(raw_center);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 0;
        runtime->party_dir = 0;
        runtime->party_state.Event73CountThievesEye = 0;
        memset(panel, 1, sizeof(panel));
        for (size_t v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
            runtime->variant_id = variants[v];
            for (int d = 0; d < 3; ++d) {
                panel_width = widths[d];
                panel_height = d == 0 ? 38 : d == 1 ? 61 : 88;
                memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
                raw_center[70] = 0x9c;
                csb_v1_viewport_f31_door_front_transaction_pc34(cfg, 0, 0, views[d]);
                if (page[ys[d] * DM1_VIEWPORT_WIDTH + xs[d]] != 1 ||
                    page[(ys[d] + heights[d] - 1) * DM1_VIEWPORT_WIDTH +
                         xs[d] + widths[d] - 1] != 1 ||
                    page[(ys[d] - 1) * DM1_VIEWPORT_WIDTH + xs[d]] != 0xee ||
                    page[ys[d] * DM1_VIEWPORT_WIDTH + xs[d] - 1] != 0xee) {
                    fprintf(stderr, "Amiga center panel %d view %d mismatch\n",
                            variants[v], d);
                    ++failures;
                }
                memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
                raw_center[70] = 0x98; /* open */
                csb_v1_viewport_f31_door_front_transaction_pc34(cfg, 0, 0, views[d]);
                if (page[ys[d] * DM1_VIEWPORT_WIDTH + xs[d]] != 0xee) ++failures;
            }
        }
    }
    /* F0119 draws C729 before F0111, after the rear object pass.
     * Exercise the shared production dispatch with a native 70x3 strip. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7];
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[3 * 7 + 2] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_top, 7, sizeof(native_top));
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        viewport.door_front_transaction_callback = check_d2l_dispatch;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (d2l_dispatch_count != 1 ||
            page[22 * DM1_VIEWPORT_WIDTH + 6] != 7 ||
            page[22 * DM1_VIEWPORT_WIDTH + 75] != 7 ||
            page[22 * DM1_VIEWPORT_WIDTH + 76] == 7) {
            fprintf(stderr, "Amiga D2L dispatch %d top pixels %u %u %u\n",
                d2l_dispatch_count, page[22 * DM1_VIEWPORT_WIDTH + 6],
                page[22 * DM1_VIEWPORT_WIDTH + 75],
                page[22 * DM1_VIEWPORT_WIDTH + 76]);
            ++failures;
        }
    }
    /* F0120 draws C731 before F0111. The native 70x3 strip
     * is right-anchored and clipped to C4 at x=223. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7];
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[3 * 7 + 4] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_top, 7, sizeof(native_top));
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        viewport.door_front_transaction_callback = check_d2l_dispatch;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (d2r_dispatch_count != 1 ||
            page[22 * DM1_VIEWPORT_WIDTH + 159] == 7 ||
            page[22 * DM1_VIEWPORT_WIDTH + 160] != 7 ||
            page[22 * DM1_VIEWPORT_WIDTH + 223] != 7) ++failures;
    }
    /* C3770..79 are the D2C offsets at C136 (164,23), clipped at C4. */
    {
        uint8_t raw_side[256] = {0};
        raw_side[70] = 0x9c;
        dungeon->raw_data = raw_side;
        dungeon->raw_size = sizeof(raw_side);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 0;
        runtime->party_dir = 0;
        runtime->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        runtime->party_state.Event73CountThievesEye = 0;
        panel_width = 64; panel_height = 61;
        for (int y = 0; y < 61; ++y)
            for (int x = 0; x < 64; ++x)
                panel[y * 64 + x] = (uint8_t)((x + 3 * y) % 8);
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2R);
        if (page[23 * DM1_VIEWPORT_WIDTH + 164] != panel[0] ||
            page[81 * DM1_VIEWPORT_WIDTH + 223] != panel[58 * 64 + 59] ||
            page[22 * DM1_VIEWPORT_WIDTH + 164] != 0xee ||
            page[23 * DM1_VIEWPORT_WIDTH + 163] != 0xee) ++failures;
        raw_side[70] = 0x99;
        raw_side[92] = 0x20;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2R);
        if (page[23 * DM1_VIEWPORT_WIDTH + 164] != panel[44 * 64] ||
            page[39 * DM1_VIEWPORT_WIDTH + 223] != panel[60 * 64 + 59] ||
            page[40 * DM1_VIEWPORT_WIDTH + 164] != 0xee) ++failures;
        raw_side[92] = 0;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2R);
        if (page[23 * DM1_VIEWPORT_WIDTH + 164] != panel[55] ||
            page[23 * DM1_VIEWPORT_WIDTH + 172] != panel[63] ||
            page[23 * DM1_VIEWPORT_WIDTH + 173] != 0xee ||
            page[23 * DM1_VIEWPORT_WIDTH + 220] != panel[0] ||
            page[23 * DM1_VIEWPORT_WIDTH + 223] != panel[3]) ++failures;
        for (int edition = 0; edition < 2; ++edition) {
            runtime->variant_id = edition ? CSB_V1_VARIANT_FMTOWNS_JA :
                CSB_V1_VARIANT_FMTOWNS_EN;
            raw_side[70] = 0x9c; /* closed */
            raw_side[92] = 0;
            memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
            csb_v1_viewport_f31_door_front_transaction_pc34(
                cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2R);
            if (page[23 * DM1_VIEWPORT_WIDTH + 164] != panel[0]) ++failures;
        }
    }
    /* C3750..59 have the D2C child offsets, but C134 is at
     * (-4,24). The left four source columns are outside C4. */
    {
        uint8_t raw_side[256] = {0};
        raw_side[70] = 0x9c;
        dungeon->raw_data = raw_side;
        dungeon->raw_size = sizeof(raw_side);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 0;
        runtime->party_dir = 0;
        runtime->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        runtime->party_state.Event73CountThievesEye = 0;
        panel_width = 64; panel_height = 61;
        for (int y = 0; y < 61; ++y)
            for (int x = 0; x < 64; ++x)
                panel[y * 64 + x] = (uint8_t)((x + 3 * y) % 8);
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2L);
        if (page[24 * DM1_VIEWPORT_WIDTH] != panel[4] ||
            page[82 * DM1_VIEWPORT_WIDTH + 59] != panel[58 * 64 + 63] ||
            page[24 * DM1_VIEWPORT_WIDTH + 60] != 0xee ||
            page[23 * DM1_VIEWPORT_WIDTH] != 0xee) ++failures;
        raw_side[70] = 0x99; /* opening, vertical */
        raw_side[92] = 0x20;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2L);
        if (page[24 * DM1_VIEWPORT_WIDTH] != panel[44 * 64 + 4] ||
            page[40 * DM1_VIEWPORT_WIDTH + 59] != panel[60 * 64 + 63] ||
            page[41 * DM1_VIEWPORT_WIDTH] != 0xee) ++failures;
        raw_side[92] = 0; /* opening, horizontal */
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2L);
        if (page[24 * DM1_VIEWPORT_WIDTH] != panel[59] ||
            page[24 * DM1_VIEWPORT_WIDTH + 4] != panel[63] ||
            page[24 * DM1_VIEWPORT_WIDTH + 5] != 0xee ||
            page[24 * DM1_VIEWPORT_WIDTH + 52] != panel[0] ||
            page[24 * DM1_VIEWPORT_WIDTH + 59] != panel[7]) ++failures;
        for (int edition = 0; edition < 2; ++edition) {
            runtime->variant_id = edition ? CSB_V1_VARIANT_FMTOWNS_JA :
                CSB_V1_VARIANT_FMTOWNS_EN;
            raw_side[70] = 0x9c; /* closed */
            raw_side[92] = 0;
            memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
            csb_v1_viewport_f31_door_front_transaction_pc34(
                cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D2L);
            if (page[24 * DM1_VIEWPORT_WIDTH] != panel[4]) ++failures;
        }
    }
    /* F0122 C732, C137 and C3780..89. Check live dispatch, clipping,
     * animated halves and the D1C-only Thieves' Eye mask. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7], raw_side[256] = {0};
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[4 * 7 + 2] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_top_d1, 7, sizeof(native_top_d1));
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        viewport.door_front_transaction_callback = check_d2l_dispatch;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (d1l_dispatch_count != 1 ||
            page[14 * DM1_VIEWPORT_WIDTH] != 7 ||
            page[17 * DM1_VIEWPORT_WIDTH + 101] != 7 ||
            page[14 * DM1_VIEWPORT_WIDTH + 102] == 7) ++failures;
        raw_side[70] = 0x9c;
        dungeon->raw_data = raw_side;
        dungeon->raw_size = sizeof(raw_side);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 0;
        runtime->party_dir = 0;
        runtime->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        runtime->party_state.Event73CountThievesEye = 1;
        panel_width = 96; panel_height = 88;
        for (int y = 0; y < 88; ++y)
            for (int x = 0; x < 96; ++x)
                panel[y * 96 + x] = (uint8_t)((x + 3 * y) % 8);
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1L);
        if (page[18 * DM1_VIEWPORT_WIDTH] != panel[64] ||
            page[103 * DM1_VIEWPORT_WIDTH + 31] != panel[85 * 96 + 95] ||
            page[18 * DM1_VIEWPORT_WIDTH + 32] != 0xee ||
            page[17 * DM1_VIEWPORT_WIDTH] != 0xee) ++failures;
        raw_side[70] = 0x99;
        raw_side[92] = 0x20;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1L);
        if (page[17 * DM1_VIEWPORT_WIDTH] != panel[65 * 96 + 64] ||
            page[39 * DM1_VIEWPORT_WIDTH + 31] != panel[87 * 96 + 95] ||
            page[40 * DM1_VIEWPORT_WIDTH] != 0xee) ++failures;
        raw_side[92] = 0;
        for (int state = 1; state <= 3; ++state) {
            raw_side[70] = (uint8_t)(0x98 | state);
            memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
            csb_v1_viewport_f31_door_front_transaction_pc34(
                cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1L);
            int start = 32 - 12 * state;
            int x = start > 0 ? start : 0;
            if (page[17 * DM1_VIEWPORT_WIDTH + x] != panel[x - start] ||
                page[17 * DM1_VIEWPORT_WIDTH + 31] != panel[31 - start] ||
                page[17 * DM1_VIEWPORT_WIDTH + 32] != 0xee ||
                (x && page[17 * DM1_VIEWPORT_WIDTH + x - 1] != 0xee)) ++failures;
        }
        for (int edition = 0; edition < 2; ++edition) {
            runtime->variant_id = edition ? CSB_V1_VARIANT_FMTOWNS_JA :
                CSB_V1_VARIANT_FMTOWNS_EN;
            raw_side[70] = 0x9c; /* closed */
            raw_side[92] = 0;
            memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
            csb_v1_viewport_f31_door_front_transaction_pc34(
                cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1L);
            if (page[18 * DM1_VIEWPORT_WIDTH] != panel[64]) ++failures;
        }
    }
    /* F0123 C734, C139 and C3800..09. Verify the right edge,
     * animated halves and the D1C-only Thieves' Eye mask. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7], raw_side[256] = {0};
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[4 * 7 + 4] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_top_d1, 7, sizeof(native_top_d1));
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        viewport.door_front_transaction_callback = check_d2l_dispatch;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (d1r_dispatch_count != 1 ||
            page[14 * DM1_VIEWPORT_WIDTH + 122] != 7 ||
            page[17 * DM1_VIEWPORT_WIDTH + 223] != 7 ||
            page[14 * DM1_VIEWPORT_WIDTH + 121] == 7) ++failures;
        raw_side[70] = 0x9c;
        dungeon->raw_data = raw_side;
        dungeon->raw_size = sizeof(raw_side);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 0;
        runtime->party_dir = 0;
        runtime->variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        runtime->party_state.Event73CountThievesEye = 1;
        panel_width = 96; panel_height = 88;
        for (int y = 0; y < 88; ++y)
            for (int x = 0; x < 96; ++x)
                panel[y * 96 + x] = (uint8_t)((x + 3 * y) % 8);
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1R);
        if (page[18 * DM1_VIEWPORT_WIDTH + 192] != panel[0] ||
            page[103 * DM1_VIEWPORT_WIDTH + 223] != panel[85 * 96 + 31] ||
            page[18 * DM1_VIEWPORT_WIDTH + 191] != 0xee ||
            page[17 * DM1_VIEWPORT_WIDTH + 192] != 0xee) ++failures;
        raw_side[70] = 0x99;
        raw_side[92] = 0x20;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        csb_v1_viewport_f31_door_front_transaction_pc34(
            cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1R);
        if (page[17 * DM1_VIEWPORT_WIDTH + 192] != panel[65 * 96] ||
            page[39 * DM1_VIEWPORT_WIDTH + 223] != panel[87 * 96 + 31] ||
            page[40 * DM1_VIEWPORT_WIDTH + 192] != 0xee) ++failures;
        raw_side[92] = 0;
        for (int state = 1; state <= 3; ++state) {
            raw_side[70] = (uint8_t)(0x98 | state);
            memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
            csb_v1_viewport_f31_door_front_transaction_pc34(
                cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1R);
            int visible = 12 * state + 1;
            if (visible > 32) visible = 32;
            if (page[17 * DM1_VIEWPORT_WIDTH + 192] != panel[96 - (12 * state + 1)] ||
                page[17 * DM1_VIEWPORT_WIDTH + 192 + visible - 1] != panel[95 - (12 * state + 1) + visible] ||
                page[17 * DM1_VIEWPORT_WIDTH + 191] != 0xee ||
                (visible < 32 && page[17 * DM1_VIEWPORT_WIDTH + 192 + visible] != 0xee))
                ++failures;
        }
        for (int edition = 0; edition < 2; ++edition) {
            runtime->variant_id = edition ? CSB_V1_VARIANT_FMTOWNS_JA :
                CSB_V1_VARIANT_FMTOWNS_EN;
            raw_side[70] = 0x9c; /* closed */
            raw_side[92] = 0;
            memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
            csb_v1_viewport_f31_door_front_transaction_pc34(
                cfg, 0, 0, DM1_VIEW_DOOR_TRANSACTION_D1R);
            if (page[18 * DM1_VIEWPORT_WIDTH + 192] != panel[0]) ++failures;
        }
    }
    /* F0116/F0117: A33 C718..721, native M658 16x43.
     * Both frame strips precede F0111; only D3R has F0110. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7], raw_side[256] = {0};
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[2 * 7 + 2] = aspect[2 * 7 + 4] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_side_d3, 7, sizeof(native_side_d3));
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        viewport.door_front_transaction_callback = check_d2l_dispatch;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (d3l_dispatch_count != 1 || d3r_dispatch_count != 1 ||
            page[27 * DM1_VIEWPORT_WIDTH + 16] != 7 ||
            page[69 * DM1_VIEWPORT_WIDTH + 88] != 7 ||
            page[27 * DM1_VIEWPORT_WIDTH + 147] != 7 ||
            page[26 * DM1_VIEWPORT_WIDTH + 192] != 7 ||
            page[68 * DM1_VIEWPORT_WIDTH + 207] != 7 ||
            page[26 * DM1_VIEWPORT_WIDTH + 147] == 7 ||
            page[70 * DM1_VIEWPORT_WIDTH + 88] == 7) ++failures;
        raw_side[70] = 0x9c;
        dungeon->raw_data = raw_side;
        dungeon->raw_size = sizeof(raw_side);
        dungeon->level_offsets[0] = 70;
        dungeon->square_first_thing_base = 80;
        dungeon->square_first_thing_count = 1;
        dungeon->thing_data_bases[0] = 90;
        dungeon->thing_type_counts[0] = 1;
        dungeon->map_door_set0[0] = 0;
        runtime->party_dir = 0;
        runtime->party_state.Event73CountThievesEye = 0;
        panel_width = 44; panel_height = 38;
        for (int y = 0; y < 38; ++y)
            for (int x = 0; x < 44; ++x)
                panel[y * 44 + x] = (uint8_t)((x + 3 * y) % 8);
        static const int variants[] = {
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
        };
        for (size_t v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
            runtime->variant_id = variants[v];
            for (int right = 0; right < 2; ++right) {
                int view = right ? DM1_VIEW_DOOR_BUTTON_D3R : DM1_VIEW_DOOR_TRANSACTION_D3L;
                int x = right ? 151 : 30;
                raw_side[70] = 0x9c;
                raw_side[92] = 0;
                memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
                csb_v1_viewport_f31_door_front_transaction_pc34(cfg, 0, 0, view);
                if (page[29 * DM1_VIEWPORT_WIDTH + x] != panel[right ? 0 : 1] ||
                    page[66 * DM1_VIEWPORT_WIDTH + x + 42] != panel[37 * 44 + (right ? 42 : 43)] ||
                    page[28 * DM1_VIEWPORT_WIDTH + x] != 0xee) ++failures;
                raw_side[70] = 0x99;
                raw_side[92] = 0x20;
                memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
                csb_v1_viewport_f31_door_front_transaction_pc34(cfg, 0, 0, view);
                if (page[29 * DM1_VIEWPORT_WIDTH + (right ? 150 : 30)] != panel[27 * 44] ||
                    page[39 * DM1_VIEWPORT_WIDTH + (right ? 193 : 73)] != panel[37 * 44 + 43] ||
                    page[40 * DM1_VIEWPORT_WIDTH + (right ? 150 : 30)] != 0xee) ++failures;
                raw_side[92] = 0;
                for (int state = 1; state <= 3; ++state) {
                    int first = right ? 150 : 30;
                    int second = (right ? 198 : 78) - 6 * state;
                    raw_side[70] = (uint8_t)(0x98 | state);
                    memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
                    csb_v1_viewport_f31_door_front_transaction_pc34(cfg, 0, 0, view);
                    if (page[29 * DM1_VIEWPORT_WIDTH + first] != panel[43 - 6 * state] ||
                        page[29 * DM1_VIEWPORT_WIDTH + first + 6 * state] != panel[43] ||
                        page[29 * DM1_VIEWPORT_WIDTH + second] != panel[0] ||
                        page[29 * DM1_VIEWPORT_WIDTH + second + 6 * state - 5] != panel[6 * state - 5])
                        ++failures;
                }
            }
        }
    }
    /* F0118 C722/C723: native M657 is 10x42, with the left
     * strip right-anchored and the right strip horizontally flipped. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7];
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[2 * 7 + 3] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_center_d3, 7, sizeof(native_center_d3));
        native_center_d3[0] = 3;
        native_center_d3[9] = 4;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (page[27 * DM1_VIEWPORT_WIDTH + 82] != 3 ||
            page[27 * DM1_VIEWPORT_WIDTH + 91] != 4 ||
            page[27 * DM1_VIEWPORT_WIDTH + 132] != 4 ||
            page[27 * DM1_VIEWPORT_WIDTH + 141] != 3 ||
            page[68 * DM1_VIEWPORT_WIDTH + 141] != 7 ||
            page[26 * DM1_VIEWPORT_WIDTH + 82] == 3 ||
            page[27 * DM1_VIEWPORT_WIDTH + 81] == 3 ||
            page[27 * DM1_VIEWPORT_WIDTH + 142] == 3) ++failures;
        viewport.native_floor_ceiling_parity = false;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (page[27 * DM1_VIEWPORT_WIDTH + 64] != 3 ||
            page[27 * DM1_VIEWPORT_WIDTH + 128] != 4 ||
            page[27 * DM1_VIEWPORT_WIDTH + 82] == 3) ++failures;
    }
    /* F0121 C730/C724/C725 use the native 70x3 top and 18x65
     * side pair. The right side mirrors M656 after the top is drawn. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7];
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[3 * 7 + 3] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_top, 7, sizeof(native_top));
        memset(native_side_d2c, 3, sizeof(native_side_d2c));
        native_side_d2c[17] = 4;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (page[21 * DM1_VIEWPORT_WIDTH + 77] != 3 ||
            page[21 * DM1_VIEWPORT_WIDTH + 82] != 4 ||
            page[21 * DM1_VIEWPORT_WIDTH + 83] != 7 ||
            page[21 * DM1_VIEWPORT_WIDTH + 141] != 4 ||
            page[21 * DM1_VIEWPORT_WIDTH + 158] != 3 ||
            page[85 * DM1_VIEWPORT_WIDTH + 65] != 3 ||
            page[85 * DM1_VIEWPORT_WIDTH + 158] != 3 ||
            page[86 * DM1_VIEWPORT_WIDTH + 65] == 3 ||
            page[20 * DM1_VIEWPORT_WIDTH + 83] == 7) ++failures;
    }
    /* F0124 C733/C726/C727 use the native 102x4 top and 25x94
     * side pair. The right side mirrors M655 and overlays the top. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7];
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[4 * 7 + 3] = DM1_VP_ELEMENT_DOOR_FRONT;
        memset(native_top_d1, 7, sizeof(native_top_d1));
        memset(native_side_d1c, 3, sizeof(native_side_d1c));
        native_side_d1c[24] = 4;
        memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = provider;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        if (page[12 * DM1_VIEWPORT_WIDTH + 61] != 7 ||
            page[12 * DM1_VIEWPORT_WIDTH + 162] != 7 ||
            page[13 * DM1_VIEWPORT_WIDTH + 44] != 3 ||
            page[13 * DM1_VIEWPORT_WIDTH + 68] != 4 ||
            page[13 * DM1_VIEWPORT_WIDTH + 155] != 4 ||
            page[13 * DM1_VIEWPORT_WIDTH + 179] != 3 ||
            page[106 * DM1_VIEWPORT_WIDTH + 179] != 3 ||
            page[107 * DM1_VIEWPORT_WIDTH + 44] == 3 ||
            page[12 * DM1_VIEWPORT_WIDTH + 60] == 7) ++failures;
    }
    /* F0128 calls D0L and D0R before D0C. Record actual graphic
     * requests, including missing assets, to verify presentation order. */
    {
        DM1_Viewport3DState viewport;
        uint8_t aspect[7 * 7];
        int left = -1, right = -1, center = -1;
        memset(aspect, DM1_VP_ELEMENT_CORRIDOR, sizeof(aspect));
        aspect[5 * 7 + 2] = aspect[5 * 7 + 4] = DM1_VP_ELEMENT_WALL;
        aspect[5 * 7 + 3] = DM1_VP_ELEMENT_DOOR_SIDE;
        dm1_viewport_3d_init(&viewport, page, DM1_VIEWPORT_WIDTH);
        viewport.dungeon_grid = aspect;
        viewport.dungeon_aspect_grid = aspect;
        viewport.dungeon_width = viewport.dungeon_height = 7;
        viewport.native_floor_ceiling_parity = true;
        viewport.csb_native_wall_front_ornaments = true;
        viewport.source_graphics_required = true;
        viewport.graphic_provider_callback = d0_order_provider;
        d0_order_count = 0;
        dm1_viewport_3d_draw_frame(&viewport, 0, 3, 5);
        for (int i = 0; i < d0_order_count; ++i) {
            if (d0_order[i] == 94) left = i;
            if (d0_order[i] == 93) right = i;
            if (d0_order[i] == 86) center = i;
        }
        if (left < 0 || right < 0 || center <= left || center <= right) ++failures;
    }
    free(page); free(dungeon); free(runtime); free(cfg);
    return failures ? 1 : 0;
}
