/*
 * DM1 V1 real Hall-of-Champions party top-row and hand-slot probe.
 *
 * The probe builds its four-member party only by selecting and resurrecting
 * four distinct C127 mirrors from the hash-verified PC 3.4 DUNGEON.DAT.
 * It then captures the live M11 V1 top row and checks C151..C154 geometry,
 * the two-pixel inter-box gutters, real champion names, and C211..C218
 * hand-slot perimeters against their GRAPHICS.DAT source assets.
 *
 * ReDMCSB: DUNGEON.C F0172/F0174 and DUNVIEW.C F0128 expose C127 mirrors;
 * REVIVE.C F0280/F0282 selects and resurrects candidates; CHAMDRAW.C F0292
 * draws C151..C154; CHAMDRAW.C F0291 lines 632-651 draws C211..C218 using
 * C033/C034/C035. DEFS.H:2157 fixes the 69-pixel top-row stride.
 */
#include "asset_loader_m11.h"
#include "dm1_v1_champion_panel_material_pc34_compat.h"
#include "dm1_v1_champion_leader_ownership_handoff_pc34_compat.h"
#include "dm1_v1_champion_portrait_status_redraw_policy_pc34_compat.h"
#include "dm1_v1_champion_status_bar_redraw_receipt_pc34_compat.h"
#include "dm1_v1_champion_top_row_assets_pc34_compat.h"
#include "dm1_v1_champion_top_row_frame_pc34_compat.h"
#include "dm1_v1_champion_top_row_presentation_pc34_compat.h"
#include "dm1_v1_champion_status_layout_pc34_compat.h"
#include "dm1_v1_graphic_ids_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "render_sdl_m11.h"
#include "vga_palette_pc34_compat.h"

#include <stdio.h>
#include <string.h>

unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

int DM1_ChampionPanel_EmptyHandIconIndex(int slotIndex, uint16_t wounds);

enum {
    PROBE_FB_W = 320,
    PROBE_FB_H = 200,
    PROBE_PARTY_SIZE = 4,
    PROBE_STATUS_W = 67,
    PROBE_STATUS_H = 29,
    PROBE_STATUS_STRIDE = 69,
    PROBE_HAND_W = 18,
    PROBE_HAND_H = 18
};

static int expected_fill_height(int current, int maximum, int full_height)
{
    long scaled;
    if (current <= 0 || maximum <= 0 || full_height <= 0) {
        return 0;
    }
    scaled = (long)full_height * (long)current / (long)maximum;
    if (scaled < 1) {
        scaled = 1;
    }
    if (scaled > full_height) {
        scaled = full_height;
    }
    return (int)scaled;
}

static int expect_int(const char* label, int got, int want)
{
    if (got != want) {
        fprintf(stderr, "FAIL %s got=%d want=%d\n", label, got, want);
        return 0;
    }
    printf("PASS %s got=%d\n", label, got);
    return 1;
}

static int expect_true(const char* label, int value)
{
    if (!value) {
        fprintf(stderr, "FAIL %s\n", label);
        return 0;
    }
    printf("PASS %s\n", label);
    return 1;
}

static unsigned char pixel_index(const unsigned char* fb, int x, int y)
{
    return (unsigned char)M11_FB_DECODE_INDEX(fb[y * PROBE_FB_W + x]);
}

static int count_color(const unsigned char* fb,
                       int x, int y, int w, int h, int color)
{
    int count = 0;
    int yy;
    for (yy = 0; yy < h; ++yy) {
        int xx;
        for (xx = 0; xx < w; ++xx) {
            if (pixel_index(fb, x + xx, y + yy) == color) {
                ++count;
            }
        }
    }
    return count;
}

static int recruit_real_hoc_party(M11_GameViewState* game)
{
    int recruited[24] = {0};
    int map_index;
    int ok = 1;

    if (!game || !game->world.dungeon) {
        return 0;
    }
    for (map_index = 0;
         map_index < (int)game->world.dungeon->header.mapCount &&
         game->world.party.championCount < PROBE_PARTY_SIZE;
         ++map_index) {
        const struct DungeonMapDesc_Compat* map =
            &game->world.dungeon->maps[map_index];
        int y;
        for (y = 0;
             y < (int)map->height &&
             game->world.party.championCount < PROBE_PARTY_SIZE;
             ++y) {
            int x;
            for (x = 0;
                 x < (int)map->width &&
                 game->world.party.championCount < PROBE_PARTY_SIZE;
                 ++x) {
                int direction;
                for (direction = 0;
                     direction < 4 &&
                     game->world.party.championCount < PROBE_PARTY_SIZE;
                     ++direction) {
                    int ordinal;
                    int before;
                    game->world.party.mapIndex = map_index;
                    game->world.party.mapX = x;
                    game->world.party.mapY = y;
                    game->world.party.direction = direction;
                    ordinal = M11_GameView_GetFrontMirrorOrdinal(game);
                    if (ordinal < 0 || ordinal >= 24 || recruited[ordinal]) {
                        continue;
                    }
                    before = game->world.party.championCount;
                    if (M11_GameView_SelectFrontMirrorCandidate(game) != 1 ||
                        M11_GameView_ConfirmMirrorCandidate(game, 0) != 1 ||
                        game->world.party.championCount != before + 1) {
                        return 0;
                    }
                    recruited[ordinal] = 1;
                }
            }
        }
    }
    ok &= expect_int("four real HoC candidates resurrected",
                     game->world.party.championCount, PROBE_PARTY_SIZE);
    return ok;
}

static int check_hand_perimeter(const M11_GameViewState* game,
                                const unsigned char* fb,
                                int slot,
                                int hand)
{
    DM1_V1_ChampionStatusRectPc34 rect;
    const struct ChampionState_Compat* champion =
        &game->world.party.champions[slot];
    const M11_AssetSlot* asset;
    int graphic;
    int expected = 0;
    int matched = 0;
    int iconIndex;
    int yy;
    int ok = 1;
    char label[128];

    graphic = dm1_v1_champion_status_hand_slot_graphic_pc34(
        hand, champion->wounds,
        game->actingChampionOrdinal == (unsigned int)(slot + 1));
    asset = M11_AssetLoader_Load((M11_AssetLoader*)&game->assetLoader,
                                 (unsigned int)graphic);
    snprintf(label, sizeof(label), "slot%d hand%d source slot asset", slot, hand);
    ok &= expect_true(label, asset && asset->loaded && asset->pixels &&
                      asset->width == PROBE_HAND_W && asset->height == PROBE_HAND_H);
    snprintf(label, sizeof(label), "slot%d hand%d top-row zone", slot, hand);
    ok &= expect_true(label,
                      dm1_v1_champion_status_hand_slot_box_rect_pc34(
                          slot, hand, &rect) &&
                      rect.w == PROBE_HAND_W && rect.h == PROBE_HAND_H);
    if (!ok || !asset || !asset->pixels) {
        return 0;
    }
    for (yy = 0; yy < rect.h; ++yy) {
        int xx;
        for (xx = 0; xx < rect.w; ++xx) {
            unsigned char source;
            if (xx > 0 && xx < rect.w - 1 && yy > 0 && yy < rect.h - 1) {
                continue;
            }
            source = (unsigned char)(asset->pixels[yy * rect.w + xx] & 0x0f);
            if (source == 0) {
                continue;
            }
            ++expected;
            if (pixel_index(fb, rect.x + xx, rect.y + yy) == source) {
                ++matched;
            }
        }
    }
    snprintf(label, sizeof(label), "slot%d hand%d GRAPHICS.DAT perimeter", slot, hand);
    ok &= expect_true(label, expected > 0 && matched == expected);

    /* ReDMCSB OBJECT.C F0036 extracts the exact 16x16 icon atlas cell and
     * F0038 blits it with no transparency. Compare the live hand crop against
     * original PC34 pixels so a corrupt atlas stride or displayed crop cannot
     * hide behind a correct outer slot frame. */
    {
        DM1_V1_ObjectIconSourceZonePc34 sourceZone;
        DM1_V1_ChampionStatusRectPc34 iconRect;
        const M11_AssetSlot* atlas = NULL;
        int iconMatched = 0;
        int iconExpected = 0;
        /* This real HoC recruitment frame leaves both status hands empty;
         * ReDMCSB CHAMDRAW.C F0291 uses the wound-aware empty-hand source. */
        iconIndex = DM1_ChampionPanel_EmptyHandIconIndex(
            hand, (uint16_t)champion->wounds);
        if (iconIndex >= 0 &&
            dm1_v1_object_icon_source_zone_pc34(iconIndex, &sourceZone)) {
            atlas = M11_AssetLoader_Load(
                (M11_AssetLoader*)&game->assetLoader,
                (unsigned int)sourceZone.graphic_index);
        }
        snprintf(label, sizeof(label), "slot%d hand%d original icon atlas crop", slot, hand);
        ok &= expect_true(label, atlas && atlas->loaded && atlas->pixels &&
                          sourceZone.w == 16 && sourceZone.h == 16 &&
                          sourceZone.x + 16 <= (int)atlas->width &&
                          sourceZone.y + 16 <= (int)atlas->height &&
                          dm1_v1_champion_status_hand_icon_rect_pc34(
                              slot, hand, &iconRect) &&
                          iconRect.w == 16 && iconRect.h == 16);
        if (ok && atlas && atlas->pixels) {
            for (yy = 0; yy < 16; ++yy) {
                int xx;
                for (xx = 0; xx < 16; ++xx) {
                    const unsigned char expectedPixel = (unsigned char)(
                        atlas->pixels[(sourceZone.y + yy) * (int)atlas->width +
                                      sourceZone.x + xx] & 0x0f);
                    ++iconExpected;
                    if (pixel_index(fb, iconRect.x + xx, iconRect.y + yy) ==
                        expectedPixel) {
                        ++iconMatched;
                    }
                }
            }
        }
        snprintf(label, sizeof(label),
                 "slot%d hand%d icon %d exact PC34 atlas pixels", slot, hand,
                 iconIndex);
        ok &= expect_true(label, iconExpected == 256 &&
                          iconMatched == iconExpected);
    }
    return ok;
}

static int check_source_admission(const M11_GameViewState* game)
{
    Dm1V1ChampionPanelMaterialReceiptPc34 panel;
    Dm1V1ChampionTopRowAssetsReceiptPc34 assets;
    Dm1V1ChampionTopRowFramePc34 frame;
    Dm1V1ChampionTopRowPresentationReceiptPc34 presentation;
    Dm1V1ChampionLeaderOwnershipInputPc34 ownership_input;
    Dm1V1ChampionLeaderOwnershipReceiptPc34 ownership;
    Dm1V1ChampionPortraitStatusRedrawReceiptPc34 policy;
    Dm1V1ChampionStatusBarRedrawReceiptPc34 bars;
    int ok = 1;

    memset(&panel, 0, sizeof(panel));
    memset(&assets, 0, sizeof(assets));
    memset(&frame, 0, sizeof(frame));
    memset(&presentation, 0, sizeof(presentation));
    ok &= expect_true("real GRAPHICS.DAT panel material admission",
                      dm1_v1_champion_panel_material_from_m11_loader_pc34(
                          (M11_AssetLoader*)&game->assetLoader,
                          &game->originalFont,
                          &G9010_auc_VgaPaletteBrightest_Compat[0][0], 16,
                          &panel) && panel.valid &&
                      panel.suppressSyntheticFallback);
    ok &= expect_true("real GRAPHICS.DAT top-row asset admission",
                      dm1_v1_champion_top_row_assets_from_m11_loader_pc34(
                          (M11_AssetLoader*)&game->assetLoader, &assets) &&
                      assets.valid);
    ok &= expect_true("F0293 real HoC party frame admission",
                      assets.valid &&
                      dm1_v1_champion_top_row_frame_from_party_pc34(
                          &game->world.party,
                          (int)game->actingChampionOrdinal,
                          (int)game->world.magic.event71CountInvisibility,
                          &assets.assets, &frame) && frame.valid);
    ok &= expect_true("F0292 real HoC presentation admission",
                      frame.valid &&
                      dm1_v1_champion_top_row_presentation_from_frame_pc34(
                          &frame, &assets, &presentation) && presentation.valid);
    memset(&ownership_input, 0, sizeof(ownership_input));
    ownership_input.inventoryPanelActive = game->inventoryPanelActive;
    ownership_input.inventoryChampionOrdinal = game->inventoryPanelActive
        ? game->world.party.activeChampionIndex + 1 : 0;
    memset(&ownership, 0, sizeof(ownership));
    memset(&policy, 0, sizeof(policy));
    memset(&bars, 0, sizeof(bars));
    ok &= expect_true("F0287 real HoC leader ownership admission",
                      dm1_v1_champion_leader_ownership_handoff_pc34(
                          &game->world.party, &ownership_input, &ownership));
    ok &= expect_true("F0287 real HoC portrait/status policy admission",
                      ownership.valid &&
                      dm1_v1_champion_portrait_status_redraw_policy_pc34(
                          &game->world.party, &ownership, &assets, &policy));
    ok &= expect_true("F0292 real HoC portrait bytes retained",
                      game->world.party.champions[0].portraitBitmapValid &&
                      game->world.party.champions[1].portraitBitmapValid &&
                      game->world.party.champions[2].portraitBitmapValid &&
                      game->world.party.champions[3].portraitBitmapValid &&
                      policy.ownedCount == PROBE_PARTY_SIZE &&
                      policy.clearCount == 0);
    ok &= expect_true("F0287 real HoC bar receipt admission",
                      policy.valid &&
                      dm1_v1_champion_status_bar_redraw_receipt_pc34(
                          &game->world.party, &policy, &bars));
    return ok;
}

static int check_top_row(const M11_GameViewState* game, const unsigned char* fb)
{
    int slot;
    int ok = 1;
    const int fill_color = dm1_v1_champion_status_box_fill_color_pc34();

    for (slot = 0; slot < PROBE_PARTY_SIZE; ++slot) {
        DM1_V1_ChampionStatusRectPc34 status;
        DM1_V1_ChampionStatusRectPc34 name;
        const struct ChampionState_Compat* champion =
            &game->world.party.champions[slot];
        const int current[3] = {
            champion->hp.current,
            champion->stamina.current,
            champion->mana.current
        };
        const int maximum[3] = {
            champion->hp.maximum,
            champion->stamina.maximum,
            champion->mana.maximum
        };
        int stat;
        char label[128];
        int x;
        int y;
        int w;
        int h;

        /* C150 is the shared 67x29 source template; C151..C154 are its
         * four live top-row instances.  The party is recruited from the
         * loaded DUNGEON.DAT above, never constructed as a test fixture. */
        snprintf(label, sizeof(label), "slot%d C150/C151 status zone id", slot);
        ok &= expect_int(label, M11_GameView_GetV1StatusBoxZoneId(slot), 151 + slot);
        snprintf(label, sizeof(label), "slot%d C151-C154 top-row geometry", slot);
        ok &= expect_true(label,
                          dm1_v1_champion_status_box_rect_pc34(slot, &status) &&
                          status.x == slot * PROBE_STATUS_STRIDE && status.y == 0 &&
                          status.w == PROBE_STATUS_W && status.h == PROBE_STATUS_H);
        snprintf(label, sizeof(label), "slot%d live status-box fill", slot);
        ok &= expect_true(label,
                          count_color(fb, status.x, status.y,
                                      status.w, status.h, fill_color) > 300);
        snprintf(label, sizeof(label), "slot%d C159-C162 name-clear id", slot);
        ok &= expect_int(label,
                         M11_GameView_GetV1StatusNameClearZoneId(slot), 159 + slot);
        snprintf(label, sizeof(label), "slot%d C163-C166 name-text id", slot);
        ok &= expect_int(label,
                         M11_GameView_GetV1StatusNameTextZoneId(slot), 163 + slot);
        snprintf(label, sizeof(label), "slot%d real champion name zone", slot);
        ok &= expect_true(label,
                          champion->present && champion->name[0] != ' ' &&
                          dm1_v1_champion_status_name_text_rect_pc34(slot, &name) &&
                          count_color(fb, name.x, name.y, name.w, name.h,
                                      dm1_v1_champion_status_name_color_pc34(
                                          1, champion->hp.current,
                                          slot == game->world.party.activeChampionIndex)) > 0);
        snprintf(label, sizeof(label), "slot%d C187-C190 bar graph id", slot);
        ok &= expect_int(label,
                         M11_GameView_GetV1StatusBarGraphZoneId(slot), 187 + slot);
        for (stat = 0; stat < 3; ++stat) {
            const int root_zone = 195 + stat * 4;
            const int value_zone = root_zone + slot;
            const int fill_height = expected_fill_height(current[stat], maximum[stat], 25);
            const int blank_height = 25 - fill_height;
            snprintf(label, sizeof(label), "slot%d stat%d C195/C199/C203 root", slot, stat);
            ok &= expect_int(label, M11_GameView_GetV1StatusBarZoneId(stat), root_zone);
            snprintf(label, sizeof(label), "slot%d stat%d value zone", slot, stat);
            ok &= expect_int(label,
                             M11_GameView_GetV1StatusBarValueZoneId(slot, stat),
                             value_zone);
            snprintf(label, sizeof(label), "slot%d stat%d F0287 geometry", slot, stat);
            ok &= expect_true(label,
                              M11_GameView_GetV1StatusBarZone(slot, stat,
                                                               &x, &y, &w, &h) &&
                              x == slot * PROBE_STATUS_STRIDE + 46 + stat * 7 &&
                              y == 2 && w == 4 && h == 25);
            snprintf(label, sizeof(label), "slot%d stat%d F0287 blank pixels", slot, stat);
            ok &= expect_int(label,
                             count_color(fb, x, y, w, blank_height,
                                         M11_GameView_GetV1StatusBarBlankColor()),
                             w * blank_height);
            snprintf(label, sizeof(label), "slot%d stat%d F0287 fill pixels", slot, stat);
            ok &= expect_int(label,
                             count_color(fb, x, y + blank_height, w, fill_height,
                                         M11_GameView_GetV1ChampionBarColor(slot)),
                             w * fill_height);
        }
        snprintf(label, sizeof(label), "slot%d C207-C210 hand parent", slot);
        ok &= expect_int(label,
                         M11_GameView_GetV1StatusHandParentZoneId(slot), 207 + slot);
        ok &= check_hand_perimeter(game, fb, slot, 0);
        ok &= check_hand_perimeter(game, fb, slot, 1);
        if (slot + 1 < PROBE_PARTY_SIZE) {
            snprintf(label, sizeof(label), "slot%d top-row two-pixel gutter", slot);
            ok &= expect_int(label,
                             count_color(fb, status.x + status.w, status.y,
                                         PROBE_STATUS_STRIDE - status.w,
                                         status.h, 0),
                             (PROBE_STATUS_STRIDE - status.w) * status.h);
        }
    }
    return ok;
}

static int count_white_pixels(const unsigned char* fb, int x, int y, int w, int h)
{
    return count_color(fb, x, y, w, h, 15);
}

/* This stays on the real C127/C026 HoC party above. The only transient
 * input is the live F0320 notification: C016 pixels, M653 glyphs, geometry,
 * and palette all come from the hash-verified PC34 session. */
static int check_inventory_pending_damage_receipt(M11_GameViewState* game,
                                                  unsigned char* fb)
{
    const M11_AssetSlot* damage;
    const int amounts[] = {7, 37, 137};
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    int amountIndex;
    int ok = 1;

    if (!game || !fb) return 0;
    game->world.party.activeChampionIndex = 0;
    game->inventoryPanelActive = 1;
    damage = M11_AssetLoader_Load((M11_AssetLoader*)&game->assetLoader,
                                  (unsigned int)M11_GameView_GetV1ChampionBigDamageGraphicId());
    ok &= expect_true("real C016 inventory damage material",
                      damage && damage->loaded && damage->pixels &&
                      damage->width == 32 && damage->height == 29);
    ok &= expect_true("C179 inventory damage geometry",
                      M11_GameView_GetV1InventoryDamageIndicatorZone(
                          0, 32, 29, &x, &y, &w, &h) &&
                      x == 7 && y == 0 && w == 32 && h == 29);
    if (!ok || !damage || !damage->pixels) return 0;

    for (amountIndex = 0;
         amountIndex < (int)(sizeof(amounts) / sizeof(amounts[0]));
         ++amountIndex) {
        int originX = 0;
        int originY = 0;
        int expected = 0;
        int matched = 0;
        int yy;
        char label[128];

        M11_GameView_NotifyChampionDamage(game, 0, amounts[amountIndex]);
        memset(fb, 0, PROBE_FB_W * PROBE_FB_H);
        M11_GameView_Draw(game, fb, PROBE_FB_W, PROBE_FB_H);
        for (yy = 0; yy < h; ++yy) {
            int xx;
            for (xx = 0; xx < w; ++xx) {
                const unsigned char source =
                    (unsigned char)(damage->pixels[yy * w + xx] & 0x0f);
                if (!source) continue;
                ++expected;
                if (pixel_index(fb, x + xx, y + yy) == source) ++matched;
            }
        }
        snprintf(label, sizeof(label), "damage %d C016 source pixels", amounts[amountIndex]);
        ok &= expect_true(label, expected > 0 && matched * 100 >= expected * 60);
        snprintf(label, sizeof(label), "damage %d F0320 inventory origin", amounts[amountIndex]);
        ok &= expect_true(label, M11_GameView_GetV1DamageNumberOriginPc34(
                          0, amounts[amountIndex], 1, &originX, &originY));
        /* TEXT.C F0040 assembly `subq.w #4,D0` shifts the caller's Y up
         * by 4 -- glyphs land at framebuffer rows (Y-4..Y+1) top-down.
         * The prior check window (originX, originY, 18, 7) reached
         * from row originY downward and completely missed the glyph
         * (see the sibling champion_panel_damage_flash_decay fix).
         * Cover (originY-4..originY+2), the 7 rows that hold the glyph
         * plus a descender guard band. */
        snprintf(label, sizeof(label), "damage %d C016/M653 digits", amounts[amountIndex]);
        ok &= expect_true(label,
                          count_white_pixels(fb, originX, originY - 4, 18, 7) > 0);
    }
    game->inventoryPanelActive = 0;
    return ok;
}

static unsigned short first_real_floor_weapon(const M11_GameViewState* game)
{
    int mapIndex;
    if (!game || !game->world.dungeon || !game->world.things) {
        return THING_NONE;
    }
    for (mapIndex = 0;
         mapIndex < (int)game->world.dungeon->header.mapCount; ++mapIndex) {
        const struct DungeonMapDesc_Compat* map =
            &game->world.dungeon->maps[mapIndex];
        int x;
        for (x = 0; x < (int)map->width; ++x) {
            int y;
            for (y = 0; y < (int)map->height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    game->world.dungeon, game->world.things, mapIndex, x, y);
                for (int guard = 0; guard < 1024 &&
                     thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_WEAPON &&
                        dm1_v1_dungeon_get_object_icon_index_pc34(
                            game->world.things, thing,
                            game->world.party.direction) >= 0) {
                        return thing;
                    }
                    thing = F0512_DUNGEON_GetThingNext_Compat(
                        game->world.things, thing);
                }
            }
        }
    }
    return THING_NONE;
}

static int check_real_held_weapon_icon(M11_GameViewState* game,
                                       unsigned char* fb)
{
    const unsigned short thing = first_real_floor_weapon(game);
    const struct ChampionState_Compat* champion;
    DM1_V1_ObjectIconSourceZonePc34 source;
    DM1_V1_ActionIconStatePc34 iconState;
    DM1_V1_ActionIconReceiptPc34 iconReceipt;
    const M11_AssetSlot* atlas;
    int iconIndex;
    int matched = 0;
    int total = 0;
    int ok = 1;

    ok &= expect_true("original HoC dungeon has a drawable floor weapon",
                      thing != THING_NONE && thing != THING_ENDOFLIST);
    if (!ok) return 0;
    game->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = thing;
    champion = &game->world.party.champions[0];
    iconIndex = dm1_v1_dungeon_get_object_icon_index_pc34(
        game->world.things, thing, game->world.party.direction);
    ok &= expect_true("original weapon resolves through OBJECT.C F0033",
                      iconIndex >= 0 &&
                      dm1_v1_object_icon_source_zone_pc34(iconIndex, &source));
    if (!ok) return 0;
    iconState.champion_slot = 0;
    iconState.champion_count = game->world.party.championCount;
    iconState.champion_present = champion->present;
    iconState.champion_dead = champion->hp.current == 0;
    iconState.global_hatch = 0;
    iconReceipt = dm1_v1_action_icon_build_receipt_pc34(&iconState);
    ok &= expect_true("original weapon action-hand destination is drawable",
                      iconReceipt.accepted && !iconReceipt.draw_dead_only &&
                      iconReceipt.inner_rect.w == 16 &&
                      iconReceipt.inner_rect.h == 16);
    if (!ok) return 0;
    atlas = M11_AssetLoader_Load((M11_AssetLoader*)&game->assetLoader,
                                 (unsigned int)source.graphic_index);
    ok &= expect_true("original weapon icon atlas is loaded",
                      atlas && atlas->loaded && atlas->pixels &&
                      source.x + 16 <= (int)atlas->width &&
                      source.y + 16 <= (int)atlas->height);
    if (!ok || !atlas || !atlas->pixels) return 0;

    ++game->world.gameTick;
    memset(fb, 0, PROBE_FB_W * PROBE_FB_H);
    M11_GameView_Draw(game, fb, PROBE_FB_W, PROBE_FB_H);
    for (int y = 0; y < 16; ++y) {
        for (int x = 0; x < 16; ++x) {
            unsigned char expected = (unsigned char)(
                atlas->pixels[(source.y + y) * (int)atlas->width +
                              source.x + x] & 0x0f);
            if (expected == 12u) expected = 4u;
            ++total;
            if (pixel_index(fb, iconReceipt.inner_rect.x + x,
                            iconReceipt.inner_rect.y + y) ==
                expected) {
                ++matched;
            }
        }
    }
    printf("real held weapon Thing=0x%04x champion=0 icon=%d graphic=%d "
           "destination=%d,%d matched=%d/%d\n", (unsigned)thing, iconIndex,
           source.graphic_index, iconReceipt.inner_rect.x,
           iconReceipt.inner_rect.y, matched, total);
    ok &= expect_true("held original weapon matches all 256 atlas pixels",
                      total == 256 && matched == total);
    (void)champion;
    return ok;
}

int main(int argc, char** argv)
{
    const char* data_dir;
    M11_GameViewState game;
    unsigned char framebuffer[PROBE_FB_W * PROBE_FB_H];
    int ok;

    if (argc != 2) {
        fprintf(stderr, "usage: %s DATA_DIR\n", argv[0]);
        return 2;
    }
    data_dir = argv[1];
    M11_GameView_Init(&game);
    if (!M11_GameView_StartDm1(&game, data_dir)) {
        fprintf(stderr, "FAIL could not open hash-verified DM1 data from %s\n",
                data_dir);
        M11_GameView_Shutdown(&game);
        return 1;
    }
    game.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    game.showDebugHUD = 0;
    game.debugMovementTraceEnabled = 1;
    ok = recruit_real_hoc_party(&game);
    if (ok) {
        ok = check_source_admission(&game);
    }
    if (ok) {
        memset(framebuffer, 0, sizeof(framebuffer));
        M11_GameView_Draw(&game, framebuffer, PROBE_FB_W, PROBE_FB_H);
        ok = check_top_row(&game, framebuffer);
    }
    if (ok) {
        ok = check_inventory_pending_damage_receipt(&game, framebuffer);
    }
    if (ok) {
        ok = check_real_held_weapon_icon(&game, framebuffer);
    }
    M11_GameView_Shutdown(&game);
    printf("%s DM1 V1 real HoC party top-row hand-slot probe\n",
           ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
