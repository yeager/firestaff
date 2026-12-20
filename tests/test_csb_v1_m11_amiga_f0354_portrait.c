/* Exercise the M11 F0354 dispatch with a controlled native CSB party.
 * No game data or host font is needed. The portrait bytes are synthetic.
 */
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Internal M11 presentation entry point. */
void m11_csb_draw_amiga_inventory_status_portrait(
    const M11_GameViewState *, const CSB_V1_BootProfile *,
    unsigned char *, int, int);

int m11_csb_blit_amiga_action_movement_arrows(
    const M11_AssetSlot *, unsigned char *, int, int);

void m11_csb_draw_amiga_status_names(
    const M11_GameViewState *, const CSB_V1_BootProfile *,
    unsigned char *, int, int);

void m11_csb_draw_amiga_champion_bars(
    const M11_GameViewState *, const CSB_V1_BootProfile *,
    unsigned char *, int, int);

static void put16_be(unsigned char *p, unsigned int v)
{ p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v; }

int m11_csb_blit_amiga_shield_border(const M11_AssetSlot *, unsigned char *,
                                      int, int, int);
int m11_csb_draw_amiga_status_hand_frames(M11_GameViewState *,
    const CSB_V1_BootProfile *, unsigned char *, int, int);
int m11_csb_paint_amiga_status_box(const M11_AssetSlot *, unsigned char *,
                                    int, int, int, int);

int m11_csb_atari_st_blit_shield_border(const M11_AssetSlot *, uint8_t *, int, int, int);
int m11_csb_atari_st_inventory_owns_hand_slots(const M11_GameViewState *, int);

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char frame[320 * 200];
    CHECK(view && profile);
    /* F0291 status frames are independent of the slot icon. Exercise the
     * production pass with synthetic C033..C035, including C12 transparency. */
    {
        unsigned char pixels[3][18 * 18];
        memset(pixels, 12, sizeof(pixels));
        for (int j = 0; j < 3; ++j) pixels[j][0] = (unsigned char)(3 + j);
        view->assetLoader.initialized = 1;
        view->assetLoader.cacheUsed = 3;
        for (int j = 0; j < 3; ++j) {
            M11_AssetSlot *slot = &view->assetLoader.cache[j];
            slot->loaded = 1; slot->graphicIndex = 33u + (unsigned)j;
            slot->width = 18; slot->height = 18; slot->pixels = pixels[j];
        }
        profile->runtime.party_state_valid = 1;
        profile->runtime.party_state.ChampionCount = 4;
        for (int i = 0; i < 4; ++i)
            profile->runtime.party_state.Champions[i].CurrentHealth = 100;
        profile->runtime.party_state.Champions[0].Wounds = 1;
        profile->runtime.acting_champion_ordinal = 2;
        profile->runtime.candidate_champion_ordinal = 3;
        memset(frame, 0xEE, sizeof(frame));
        CHECK(m11_csb_draw_amiga_status_hand_frames(view, profile, frame, 320, 200));
        CHECK(frame[9 * 320 + 3] == 4); /* wounded ready */
        CHECK(frame[9 * 320 + 23] == 3); /* normal action */
        CHECK(frame[9 * 320 + 72] == 3); /* normal ready */
        CHECK(frame[9 * 320 + 92] == 5); /* acting action */
        CHECK(frame[9 * 320 + 210] == 3 && frame[9 * 320 + 230] == 3); /* fourth */
        CHECK(frame[9 * 320 + 73] == 0xEE); /* transparent */
        CHECK(frame[9 * 320 + 141] == 0xEE); /* candidate suppressed */
        view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
        view->inventoryPanelActive = 1;
        view->dm1InventoryChampionOrdinal = 2;
        view->world.party.championCount = 3;
        view->world.party.champions[1].present = 1;
        memset(frame, 0xEE, sizeof(frame));
        CHECK(m11_csb_draw_amiga_status_hand_frames(view, profile, frame, 320, 200));
        CHECK(frame[9 * 320 + 72] == 0xEE); /* inventory owns hands */
        CHECK(frame[9 * 320 + 3] == 4);
        memset(&view->assetLoader, 0, sizeof(view->assetLoader));
        memset(view, 0, sizeof(*view));
        memset(profile, 0, sizeof(*profile));
    }

    /* F0292/F0291: only the selected Atari CSB champion's slots move
     * from the status box to the inventory viewport. */
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbAtariStRuntimeHandoffComplete = 1;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 2;
    view->world.party.championCount = 2;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[1].present = 1;
    CHECK(m11_csb_atari_st_inventory_owns_hand_slots(view, 1));
    CHECK(!m11_csb_atari_st_inventory_owns_hand_slots(view, 0));
    CHECK(!m11_csb_atari_st_inventory_owns_hand_slots(view, -1));
    view->inventoryPanelActive = 0;
    CHECK(!m11_csb_atari_st_inventory_owns_hand_slots(view, 1));
    view->inventoryPanelActive = 1;
    view->csbAtariStRuntimeHandoffComplete = 0;
    CHECK(!m11_csb_atari_st_inventory_owns_hand_slots(view, 1));
    view->csbAtariStRuntimeHandoffComplete = 1;

    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 2;
    view->world.party.championCount = 2;
    view->world.party.champions[1].present = 1;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 2;
    profile->runtime.party_state.Champions[1].CurrentHealth = 100;
    memset(profile->runtime.party_state.Champions[0].Portrait, 0x37,
           sizeof(profile->runtime.party_state.Champions[0].Portrait));
    memset(profile->runtime.party_state.Champions[1].Portrait, 0xA5,
           sizeof(profile->runtime.party_state.Champions[1].Portrait));
    memset(frame, 0xEE, sizeof(frame));
    m11_csb_draw_amiga_inventory_status_portrait(view, profile, frame, 320, 200);
    CHECK(frame[76] == 10 && frame[77] == 5 && frame[75] == 0xEE);
    CHECK(frame[28 * 320 + 107] == 5 && frame[29 * 320 + 76] == 0xEE);
    CHECK(frame[7] == 0xEE); /* selected party slot, not portrait ordinal */
    memset(frame, 0xEE, sizeof(frame));
    profile->runtime.csbwin_character_tail_invisible = 1;
    m11_csb_draw_amiga_inventory_status_portrait(view, profile, frame, 320, 200);
    CHECK(frame[76] == 12 && frame[77] == 5);
    CHECK(frame[320 + 76] == 10 && frame[320 + 77] == 12);
    memset(frame, 0xEE, sizeof(frame));
    {
        M11_AssetSlot dead = {0};
        unsigned char pixels[67 * 29];
        memset(pixels, 5, sizeof(pixels));
        dead.loaded = 1; dead.width = 67; dead.height = 29; dead.pixels = pixels;
        memset(frame, 0xEE, sizeof(frame));
        CHECK(m11_csb_paint_amiga_status_box(NULL, frame, 320, 200, 1, 1));
        CHECK(frame[69] == 12 && frame[28 * 320 + 135] == 12);
        CHECK(frame[68] == 0xEE && frame[136] == 0xEE && frame[29 * 320 + 69] == 0xEE);
        CHECK(m11_csb_paint_amiga_status_box(&dead, frame, 320, 200, 2, 0));
        CHECK(frame[138] == 5 && frame[28 * 320 + 204] == 5 && frame[205] == 0xEE);
        CHECK(!m11_csb_paint_amiga_status_box(NULL, frame, 320, 200, 0, 0));
        CHECK(!m11_csb_paint_amiga_status_box(&dead, frame, 320, 200, 4, 0));
        dead.width = 66;
        CHECK(!m11_csb_paint_amiga_status_box(&dead, frame, 320, 200, 0, 0));
    }
    memset(frame, 0xEE, sizeof(frame));
    {
        M11_AssetSlot border = {0};
        unsigned char pixels[67 * 29];
        memset(pixels, 10, sizeof(pixels));
        pixels[0] = 3; pixels[67 * 29 - 1] = 6;
        border.loaded = 1; border.width = 67; border.height = 29; border.pixels = pixels;
        memset(frame, 12, sizeof(frame));
        CHECK(m11_csb_blit_amiga_shield_border(&border, frame, 320, 200, 1));
        CHECK(frame[69] == 3 && frame[28 * 320 + 135] == 6);
        CHECK(frame[70] == 12 && frame[68] == 12 && frame[136] == 12);
        pixels[0] = 10; pixels[1] = 7;
        CHECK(m11_csb_blit_amiga_shield_border(&border, frame, 320, 200, 1));
        CHECK(frame[69] == 3 && frame[70] == 7);
        border.width = 66;
        CHECK(!m11_csb_blit_amiga_shield_border(&border, frame, 320, 200, 1));
        CHECK(!m11_csb_blit_amiga_shield_border(NULL, frame, 320, 200, 1));
    }
    memset(frame, 0xEE, sizeof(frame));
    {
        M11_AssetSlot border = {0};
        unsigned char pixels[80 * 29];
        memset(pixels, 10, sizeof(pixels));
        pixels[0] = 3; pixels[80] = 7; pixels[28 * 80 + 66] = 6;
        pixels[67] = 5; /* planar padding must never reach the next cell */
        border.loaded = 1; border.width = 80; border.height = 29; border.pixels = pixels;
        memset(frame, 12, sizeof(frame));
        CHECK(m11_csb_atari_st_blit_shield_border(&border, frame, 320, 200, 1));
        CHECK(frame[69] == 3 && frame[320 + 69] == 7 && frame[28 * 320 + 135] == 6);
        CHECK(frame[70] == 12 && frame[136] == 12 && frame[68] == 12);
        border.width = 67;
        CHECK(!m11_csb_atari_st_blit_shield_border(&border, frame, 320, 200, 1));
        CHECK(!m11_csb_atari_st_blit_shield_border(NULL, frame, 320, 200, 1));
    }
    memset(frame, 0xEE, sizeof(frame));
    view->candidateMirrorPanelActive = 1;
    m11_csb_draw_amiga_inventory_status_portrait(view, profile, frame, 320, 200);
    CHECK(frame[76] == 0xEE);
    view->candidateMirrorPanelActive = 0;
    profile->runtime.party_state.Champions[1].CurrentHealth = 0;
    m11_csb_draw_amiga_inventory_status_portrait(view, profile, frame, 320, 200);
    CHECK(frame[76] == 0xEE);
    {
        M11_AssetSlot arrows = {0};
        unsigned char pixels[87 * 45];
        for (int i = 0; i < (int)sizeof(pixels); ++i) pixels[i] = (unsigned char)(i % 16);
        arrows.loaded = 1;
        arrows.width = 87;
        arrows.height = 45;
        arrows.pixels = pixels;
        memset(frame, 0xEE, sizeof(frame));
        CHECK(m11_csb_blit_amiga_action_movement_arrows(&arrows, frame, 320, 200));
        CHECK(frame[124 * 320 + 233] == pixels[0]);
        CHECK(frame[168 * 320 + 319] == pixels[45 * 87 - 1]);
        CHECK(frame[123 * 320 + 233] == 0xEE && frame[124 * 320 + 232] == 0xEE);
        CHECK(frame[169 * 320 + 233] == 0xEE);
        memset(frame, 0xEE, sizeof(frame));
        arrows.width = 86;
        CHECK(!m11_csb_blit_amiga_action_movement_arrows(&arrows, frame, 320, 200));
        CHECK(frame[124 * 320 + 233] == 0xEE);
        arrows.width = 87;
        CHECK(!m11_csb_blit_amiga_action_movement_arrows(&arrows, frame, 319, 200));
    }
    {
        unsigned char layout[8 + 57 * 8] = {0};
        unsigned char *r = layout + 8;
        put16_be(layout, 0xfc0d); put16_be(layout + 2, 1);
        put16_be(layout + 4, 150); put16_be(layout + 6, 206);
#define BAR_REC(id,t,p,a,b) do { \
            unsigned char *q = r + ((id) - 150) * 8; \
            put16_be(q,t); put16_be(q+2,p); put16_be(q+4,a); put16_be(q+6,b); \
        } while (0)
        BAR_REC(150,9,0,67,29);
        for (int i = 0; i < 4; ++i) {
            BAR_REC(151+i,1,150,69*i,0);
            BAR_REC(183+i,9,151+i,24,29);
            BAR_REC(187+i,1,183+i,43,0);
            BAR_REC(191+i,9,187+i,4,25);
            for (int j = 0; j < 3; ++j)
                BAR_REC(195+i+4*j,7,191+i,5+7*j,26);
        }
#undef BAR_REC
        view->csbAmigaLayout696 = layout;
        view->csbAmigaLayout696Size = sizeof(layout);
        profile->runtime.party_state.ChampionCount = 4;
        for (int i = 0; i < 4; ++i) {
            CSB_V1_Champion *c = &profile->runtime.party_state.Champions[i];
            c->CurrentHealth = 50; c->MaximumHealth = 100;
            c->CurrentStamina = 0; c->MaximumStamina = 100;
            c->CurrentMana = 100; c->MaximumMana = 100;
        }
        memset(frame, 0xEE, sizeof(frame));
        m11_csb_draw_amiga_champion_bars(view, profile, frame, 320, 200);
        CHECK(frame[2 * 320 + 46] == 12 && frame[15 * 320 + 46] == 7);
        CHECK(frame[2 * 320 + 53] == 12 && frame[26 * 320 + 53] == 12);
        CHECK(frame[2 * 320 + 60] == 7 && frame[26 * 320 + 60] == 7);
        CHECK(frame[15 * 320 + 115] == 11 && frame[15 * 320 + 184] == 8);
        CHECK(frame[15 * 320 + 253] == 14 && frame[1 * 320 + 46] == 0xEE);
    }
    {
        unsigned char font[M11_FONT_BITMAP_BYTES] = {0};
        unsigned char dead_pixels[67 * 29];
        M11_AssetSlot dead = {0};
        font[0 * 128 + 'A'] = 0x10;
        font[0 * 128 + 'B'] = 0x08;
        CHECK(M11_Font_LoadFromRawBitmap(&view->originalFont, 695, font, sizeof(font)));
        view->originalFontAvailable = 1;
        view->csbBootProfile = profile;
        view->inventoryPanelActive = 0;
        profile->runtime.party_state.ChampionCount = 2;
        profile->runtime.party_state.Champions[0].CurrentHealth = 100;
        profile->runtime.party_state.Champions[1].CurrentHealth = 0;
        strcpy(profile->runtime.party_state.Champions[0].Name, "A");
        strcpy(profile->runtime.party_state.Champions[1].Name, "B");
        memset(dead_pixels, 12, sizeof(dead_pixels));
        dead.loaded = 1; dead.width = 67; dead.height = 29; dead.pixels = dead_pixels;
        memset(frame, 12, sizeof(frame));
        CHECK(m11_csb_paint_amiga_status_box(&dead, frame, 320, 200, 1, 0));
        m11_csb_draw_amiga_status_names(view, profile, frame, 320, 200);
        CHECK(frame[1 * 320 + 1] == (profile->runtime.leader_index == 0 ? 9 : 13));
        CHECK(frame[1 * 320 + 70] == 1 && frame[1 * 320 + 71] == 13);
        CHECK(frame[1 * 320 + 75] == 12 && frame[7 * 320 + 70] == 12);
        CHECK(frame[1 * 320 + 76] == 12 && frame[0 * 320 + 69] == 12);
    }
    free(profile);
    free(view);
    puts("PASS: Amiga F0354 M11 selected portrait and invisibility");
    return 0;
}
