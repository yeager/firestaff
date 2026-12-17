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

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char frame[320 * 200];
    CHECK(view && profile);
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
    view->candidateMirrorPanelActive = 1;
    m11_csb_draw_amiga_inventory_status_portrait(view, profile, frame, 320, 200);
    CHECK(frame[76] == 0xEE);
    view->candidateMirrorPanelActive = 0;
    profile->runtime.party_state.Champions[1].CurrentHealth = 0;
    m11_csb_draw_amiga_inventory_status_portrait(view, profile, frame, 320, 200);
    CHECK(frame[76] == 0xEE);
    free(profile);
    free(view);
    puts("PASS: Amiga F0354 M11 selected portrait and invisibility");
    return 0;
}
