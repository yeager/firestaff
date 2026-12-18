#include "m11_game_view.h"
#include "csb_v1_boot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void M11_GameView_TestDrawCsbFmtownsInventoryValues(
    const M11_GameViewState *, unsigned char *, int, int);

static void word(unsigned char *p, int value)
{
    p[0] = (unsigned char)value;
    p[1] = (unsigned char)(value >> 8);
}

static void record(unsigned char *layout, int n, int type, int parent, int x, int y)
{
    unsigned char *p = layout + 8 + (n - 3) * 8;
    word(p, type);
    word(p + 2, parent);
    word(p + 4, x);
    word(p + 6, y);
}

int main(void)
{
    unsigned char layout[8 + 557 * 8] = {0};
    unsigned char pixels[320 * 200], original[320 * 200];
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    CSB_V1_Champion *champion;
    int variants[] = {CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA};
    if (!view || !profile) return 2;
    word(layout, 0xfc0d); word(layout + 2, 1);
    word(layout + 4, 3); word(layout + 6, 559);
    record(layout, 3, 9, 0, 224, 136);
    record(layout, 4, 1, 3, 0, 0);
    record(layout, 100, 9, 4, 144, 73);
    record(layout, 101, 0, 100, 152, 89);
    for (int i = 0; i < 3; ++i) {
        record(layout, 550 + i, 3, 4, 95, 116 + i * 8);
        record(layout, 547 + i, 4, 4, 5, 116 + i * 8);
    }
    record(layout, 553, 4, 4, 3, 7);
    record(layout, 554, 4, 4, 104, 132);
    record(layout, 555, 3, 4, 218, 132);
    profile->fmtowns_layout696_bytes = layout;
    profile->fmtowns_layout696_size = sizeof(layout);
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.leader_index = 0;
    profile->runtime.party_state.LeaderHandThing = 0xffff;
    champion = &profile->runtime.party_state.Champions[0];
    champion->CurrentHealth = 40; champion->MaximumHealth = 50;
    champion->CurrentStamina = 100; champion->MaximumStamina = 150;
    champion->CurrentMana = 20; champion->MaximumMana = 30;
    memset(champion->Name, ' ', sizeof(champion->Name));
    memcpy(champion->Name, "TEST", 4);
    for (int i = 0; i < 30; ++i) champion->Slots[i] = 0xffff;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->originalFontAvailable = 1;
    view->originalFont.loaded = 1;
    view->originalFont.graphicIndex = M11_FONT_GRAPHIC_INDEX_PC34;
    memset(view->originalFont.bitmap, 0xff, sizeof(view->originalFont.bitmap));
    memset(original, 0xee, sizeof(original));
    for (size_t v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        profile->variant_id = variants[v];
        memcpy(pixels, original, sizeof(pixels));
        view->inventoryPanelActive = 0;
        M11_GameView_TestDrawCsbFmtownsInventoryValues(view, pixels, 320, 200);
        if (memcmp(pixels, original, sizeof(pixels))) {
            fprintf(stderr, "closed inventory painted variant %zu\n", v);
            return 1;
        }
        view->inventoryPanelActive = 1;
        M11_GameView_TestDrawCsbFmtownsInventoryValues(view, pixels, 320, 200);
        if (!memcmp(pixels, original, sizeof(pixels))) {
            fprintf(stderr, "open inventory did not paint variant %zu\n", v);
            return 1;
        }
    }
    free(profile);
    free(view);
    puts("CSB F31 inventory gate passed");
    return 0;
}
