#include "dm1_v1_champion_top_row_presentation_pc34_compat.h"

#include "dm1_v1_champion_panel_hud_pc34_compat.h"
#include "dm1_v1_champion_status_layout_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static unsigned char pixels[76 * 29];

static int check(const char *label, int value)
{
    if (!value) fprintf(stderr, "FAIL %s\n", label);
    return value;
}

static void surface(Dm1V1ChampionTopRowSurfacePc34 *out, int graphic, int w, int h)
{
    out->graphicIndex = graphic; out->loaded = 1; out->pixels = pixels;
    out->width = w; out->height = h;
}

/* Exercise the receipt's background writes before glyphs are drawn. C008
 * uses a distinctive synthetic pixel so a spurious C159 fill is observable. */
static int check_name_backgrounds(const Dm1V1ChampionTopRowPresentationReceiptPc34 *receipt)
{
    static unsigned char raster[200][320];
    memset(raster, 0, sizeof(raster));
    for (int i = 0; i < receipt->operationCount; ++i) {
        const Dm1V1ChampionTopRowPresentationOpPc34 *op = &receipt->operations[i];
        if (op->kind != DM1_V1_CHAMPION_TOP_ROW_OP_CLEAR_STATUS_PC34 &&
            op->kind != DM1_V1_CHAMPION_TOP_ROW_OP_BLIT_DEAD_STATUS_PC34 &&
            op->kind != DM1_V1_CHAMPION_TOP_ROW_OP_CLEAR_NAME_PC34) continue;
        if (op->x < 0 || op->y < 0 || op->x + op->width > 320 ||
            op->y + op->height > 200) return 0;
        for (int y = 0; y < op->height; ++y) {
            for (int x = 0; x < op->width; ++x) {
                raster[op->y + y][op->x + x] =
                    op->kind == DM1_V1_CHAMPION_TOP_ROW_OP_BLIT_DEAD_STATUS_PC34 ?
                    op->sourcePixels[(op->sourceY + y) * op->sourceWidth + op->sourceX + x] :
                    (unsigned char)op->color;
            }
        }
    }
    for (int slot = 0; slot < 2; ++slot) {
        DM1_V1_ChampionStatusRectPc34 rect;
        if (!dm1_v1_champion_status_name_rect_pc34(slot, &rect)) return 0;
        for (int y = rect.y; y < rect.y + rect.h; ++y) {
            for (int x = rect.x; x < rect.x + rect.w; ++x) {
                if (raster[y][x] != (slot == 0 ? DM1_COLOR_DARK_GRAY : 6)) return 0;
            }
        }
    }
    return 1;
}

int main(void)
{
    struct PartyState_Compat party;
    Dm1V1ChampionTopRowAssetsReceiptPc34 assets;
    Dm1V1ChampionTopRowFramePc34 frame;
    Dm1V1ChampionTopRowPresentationReceiptPc34 receipt;
    int foundDeadStatus = 0;
    int ok = 1;

    memset(&party, 0, sizeof(party));
    memset(&assets, 0, sizeof(assets));
    party.championCount = 2; party.activeChampionIndex = 0; party.direction = 0;
    for (int i = 0; i < 2; ++i) {
        party.champions[i].cell = (unsigned char)(3 - i);
        party.champions[i].present = 1; party.champions[i].direction = (unsigned char)i;
        party.champions[i].hp.maximum = 100; party.champions[i].stamina.maximum = 100;
        party.champions[i].mana.maximum = 100; party.champions[i].hp.current = 50;
        party.champions[i].stamina.current = 60; party.champions[i].mana.current = 70;
    }
    party.champions[1].hp.current = 0;
    memset(pixels, 6, sizeof(pixels));
    surface(&assets.assets.deadStatusBox, DM1_GFX_DEAD_CHAMPION, 67, 29);
    surface(&assets.assets.championIcons, DM1_GFX_CHAMPION_ICONS, 76, 14);
    surface(&assets.assets.slotNormal, DM1_GFX_SLOT_NORMAL, 18, 18);
    surface(&assets.assets.slotWounded, DM1_GFX_SLOT_WOUNDED, 18, 18);
    surface(&assets.assets.slotActing, DM1_GFX_SLOT_ACTING, 18, 18);
    assets.valid = assets.c008Accepted = assets.c028Accepted = assets.c033Accepted =
        assets.c034Accepted = assets.c035Accepted = 1;

    ok &= check("live frame", dm1_v1_champion_top_row_frame_from_party_pc34(
        &party, 1, 0, &assets.assets, &frame));
    ok &= check("presentation receipt", dm1_v1_champion_top_row_presentation_from_frame_pc34(
        &frame, &assets, &receipt));
    ok &= check("receipt source-bound", receipt.valid && receipt.operationCount == 15);
    ok &= check("first op status fill", receipt.operations[0].kind ==
                DM1_V1_CHAMPION_TOP_ROW_OP_CLEAR_STATUS_PC34 &&
                receipt.operations[0].color == DM1_COLOR_DARKEST_GRAY);
    ok &= check("living name clears C159 before drawing", receipt.operations[1].kind ==
                DM1_V1_CHAMPION_TOP_ROW_OP_CLEAR_NAME_PC34 && receipt.operations[2].kind ==
                DM1_V1_CHAMPION_TOP_ROW_OP_DRAW_NAME_PC34);
    ok &= check("icon uses C028 bytes", receipt.operations[3].kind ==
                DM1_V1_CHAMPION_TOP_ROW_OP_COMPOSE_ICON_PC34 &&
                receipt.operations[3].graphicIndex == DM1_GFX_CHAMPION_ICONS &&
                receipt.operations[3].sourcePixels == pixels);
    ok &= check("icon destination follows cell while identity stays slot zero",
                receipt.operations[3].championSlot == 0 &&
                receipt.operations[3].zoneId == 116 &&
                receipt.operations[3].x == 281 && receipt.operations[3].y == 15);
    for (int op = 0; op < receipt.operationCount; ++op) {
        if (receipt.operations[op].kind ==
                DM1_V1_CHAMPION_TOP_ROW_OP_BLIT_DEAD_STATUS_PC34 &&
            receipt.operations[op].championSlot == 1 &&
            receipt.operations[op].graphicIndex == DM1_GFX_DEAD_CHAMPION &&
            receipt.operations[op].sourcePixels == pixels) {
            foundDeadStatus = op + 1 < receipt.operationCount &&
                receipt.operations[op + 1].kind == DM1_V1_CHAMPION_TOP_ROW_OP_DRAW_NAME_PC34 &&
                receipt.operations[op + 1].championSlot == 1;
        }
    }
    ok &= check("dead C008 raster is followed directly by F0650", foundDeadStatus);
    ok &= check("dead name background retains C008 pixels", check_name_backgrounds(&receipt));
    assets.valid = 0;
    ok &= check("invalid asset receipt fails closed", !dm1_v1_champion_top_row_presentation_from_frame_pc34(
        &frame, &assets, &receipt));
    return ok ? 0 : 1;
}
