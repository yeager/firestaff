/* F0433 Quit never writes a save. Exercise the live M11 modal boundary. */
#include "m11_game_view.h"
#include "csb_v1_boot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\n", message); ++failures; } \
} while (0)

static void open_quit(M11_GameViewState *view)
{
    M11_GameView_ShowDialogOverlayChoices(view, "DISK MENU",
        "CANCEL", "SAVE", "QUIT", NULL);
    view->csbDiskMenuActive = 1;
    view->csbDiskMenuSelectedChoice = 3;
    view->csbDiskMenuStage = 1; /* M11_CSB_SAVE_DISK_MENU_MAIN */
}

/* The disk on a champion's page opens LOADSAVE.C F0433's list on every
 * edition, over the page, with the choices of that edition. */
static void check_disk_icon(CSB_V1_VariantId variant, const char *drive,
                            const char *const choices[4], int cancel)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    int i;
    if (!view || !profile) { ++failures; free(view); free(profile); return; }
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->variant_id = variant;
    profile->runtime.game_time = 500;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 50;
    view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 50;
    view->world.party.champions[0].hp.maximum = 50;
    view->spellPanelOpen = 1;
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_SAVE_GAME) ==
              M11_GAME_INPUT_REDRAW && view->csbDiskMenuActive &&
              view->dialogOverlayActive, "the disk icon opens the save list");
    CHECK(strstr(view->dialogOverlayText, drive) != NULL,
          "the save list names the edition's own drive");
    for (i = 0; i < 4; ++i)
        CHECK(choices[i] ? i < view->dialogChoiceCount &&
                  strcmp(view->dialogChoices[i], choices[i]) == 0
                         : i >= view->dialogChoiceCount,
              "the save list has the edition's own choices");
    CHECK(view->inventoryPanelActive && view->spellPanelOpen,
          "the champion's page and the spell area stay open");
    view->csbDiskMenuSelectedChoice = cancel;
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_REDRAW && !view->csbDiskMenuActive &&
              !view->dialogOverlayActive && view->inventoryPanelActive &&
              view->spellPanelOpen && view->lastSaveTick == 0,
          "cancel returns to the page without saving");
    free(profile);
    free(view);
}

int main(void)
{
    static const char *const floppy[4] = {
        "SAVE AND PLAY", "SAVE AND QUIT", "LOAD GAME", "CANCEL" };
    static const char *const towns[4] = { "CANCEL", "SAVE", "QUIT", NULL };
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) return 1;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_EN; /* Only its list has QUIT. */
    view->loadGameTick = 100;
    view->lastSaveTick = 150;

    profile->runtime.game_time = 250;
    open_quit(view);
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_RETURN_TO_MENU,
          "100 ticks since the last save quits without confirmation");
    CHECK(view->lastSaveTick == 150 && !view->dialogOverlayActive,
          "quit does not save");

    profile->runtime.game_time = 251;
    open_quit(view);
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_REDRAW && view->returnToMenuConfirmActive &&
              view->quitGuardActive && !view->csbDiskMenuActive,
          "101 ticks since the last save asks for confirmation");
    CHECK(view->dialogChoiceCount == 2 &&
              strcmp(view->dialogChoices[0], "QUIT") == 0 &&
              strcmp(view->dialogChoices[1], "CANCEL") == 0,
          "confirmation offers quit and cancel");
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_BACK) ==
              M11_GAME_INPUT_REDRAW && view->csbDiskMenuActive &&
              !view->returnToMenuConfirmActive,
          "cancel returns to the disk menu");

    view->csbDiskMenuSelectedChoice = 3;
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_REDRAW && view->returnToMenuConfirmActive,
          "quit can be requested again");
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_DOWN) ==
              M11_GAME_INPUT_REDRAW && view->dialogSelectedChoice == 2 &&
              M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
                  M11_GAME_INPUT_REDRAW && view->csbDiskMenuActive,
          "keyboard selection can cancel the confirmation");
    view->csbDiskMenuSelectedChoice = 3;
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_REDRAW && view->returnToMenuConfirmActive,
          "quit can be requested after selecting cancel");
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_RETURN_TO_MENU &&
              view->lastSaveTick == 150 && !view->dialogOverlayActive,
          "confirmed quit leaves without writing a save");

    /* Both timestamps must be older than 100 ticks. */
    profile->runtime.game_time = 300;
    view->loadGameTick = 250;
    open_quit(view);
    CHECK(M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT) ==
              M11_GAME_INPUT_RETURN_TO_MENU,
          "recent load suppresses the warning");

    check_disk_icon(CSB_V1_VARIANT_ST21_EN, "IN DRIVE A:", floppy, 4);
    check_disk_icon(CSB_V1_VARIANT_AMIGA31_EN, "IN DF0:", floppy, 4);
    check_disk_icon(CSB_V1_VARIANT_FMTOWNS_EN, "IN A:", towns, 1);
    check_disk_icon(CSB_V1_VARIANT_FMTOWNS_JA, "IN A:", towns, 1);

    free(profile);
    free(view);
    return failures ? 1 : 0;
}
