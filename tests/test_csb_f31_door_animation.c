#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/csb/csb_v1_viewport_pc34_compat.c"

static uint8_t panel[96 * 88];
static int provider(void *user, int graphic, const uint8_t **pixels, int *w, int *h)
{
    (void)user;
    (void)graphic;
    *pixels = panel;
    *w = 96;
    *h = 88;
    return 1;
}

int main(void)
{
    CSB_V1_ViewportConfig *cfg = calloc(1, sizeof(*cfg));
    CSB_V1_RuntimeProfile *runtime = calloc(1, sizeof(*runtime));
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    uint8_t *page = malloc(DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
    uint8_t door[4] = {0};
    uint32_t rng = 7u, expected_rng = rng;
    int random4 = 0, failures = 0;
    DM1_CenterDoorHostMaterialReceiptPc34 receipt;
    if (!cfg || !runtime || !dungeon || !page) return 2;
    runtime->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime->dungeon_handle = dungeon;
    runtime->current_level = 0;
    dungeon->level_count = 1;
    dungeon->map_door_set0[0] = 3;
    dungeon->map_door_set1[0] = 0;
    cfg->runtime_profile = runtime;
    cfg->viewport_pixels = page;
    cfg->viewport_stride = DM1_VIEWPORT_WIDTH;
    cfg->graphic_provider_callback = provider;
    cfg->field_random_state = &rng;
    for (int i = 0; i < (int)sizeof(panel); ++i) panel[i] = (uint8_t)((i / 96 + i % 96) % 8);
    memset(page, 0xee, DM1_VIEWPORT_WIDTH * DM1_VIEWPORT_HEIGHT);
    csb_v1_f0247_launcher_next_random_masked_pc34_compat(&expected_rng, 3, &random4);
    if (!dm1_v1_center_door_host_material_receipt_pc34(0, 4, 1, 0, &receipt) ||
        receipt.blitCount <= receipt.frameCount) return 2;
    door[2] = 0x20;
    (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 4, DM1_VIEW_DOOR_BUTTON_D1C);
    if (cfg->ra_state[0] != 4 || cfg->ra_flip[0] != random4) ++failures;
    if (rng != expected_rng) { fprintf(stderr, "animated door RNG was not consumed\n"); ++failures; }
    for (int i = receipt.frameCount; i < receipt.blitCount; ++i) {
        const DM1_CenterDoorBlitPc34 *b = &receipt.blits[i];
        for (int y = 0; y < b->height; ++y) for (int x = 0; x < b->width; ++x) {
            int sx = (random4 & 1) ? 95 - (b->srcX + x) : b->srcX + x;
            int sy = (random4 & 2) ? 87 - (b->srcY + y) : b->srcY + y;
            if (page[(b->dstY+y)*DM1_VIEWPORT_WIDTH+b->dstX+x] != panel[sy*96+sx]) {
                fprintf(stderr, "animated door pixel mismatch\n");
                ++failures;
                goto done;
            }
        }
    }
done:
    /* Open doors and nonanimated sets must leave the shared random stream alone. */
    rng = 123;
    (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 0, DM1_VIEW_DOOR_BUTTON_D1C);
    if (rng != 123) ++failures;
    dungeon->map_door_set0[0] = 0;
    (void)csb_v1_viewport_draw_f31_door_panel_pc34(cfg, door, 4, DM1_VIEW_DOOR_BUTTON_D1C);
    if (rng != 123) ++failures;
    cfg->viewport_pixels = NULL;
    csb_v1_viewport_render_frame(cfg, 0, 0, 0);
    if (cfg->ra_state[0] || cfg->ra_flip[0]) ++failures;
    free(page); free(dungeon); free(runtime); free(cfg);
    return failures ? 1 : 0;
}
