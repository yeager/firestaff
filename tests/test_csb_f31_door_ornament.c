#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/csb/csb_v1_viewport_pc34_compat.c"

static uint8_t panel[96 * 88], ornament[16], mask[96 * 88], eye[80 * 74];
static int panel_width = 96, panel_height = 88;
static int provider(void *user, int graphic, const uint8_t **pixels, int *w, int *h)
{
    (void)user;
    if (graphic >= 246 && graphic <= 257) {
        *pixels = panel; *w = panel_width; *h = panel_height; return 1;
    }
    *w = 4; *h = 4;
    if (graphic == 441 || graphic == 442 || graphic == 447 || graphic == 452) *pixels = ornament;
    else if (graphic == 439) { *pixels = mask; *w = 96; *h = 88; }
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
    free(page); free(dungeon); free(runtime); free(cfg);
    return failures ? 1 : 0;
}
