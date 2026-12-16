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
        "LOAD SAVED GAME", "SAVE GAME", "QUIT GAME", NULL);
    view->csbDiskMenuActive = 1;
    view->csbDiskMenuSelectedChoice = 3;
    view->csbDiskMenuStage = 1; /* M11_CSB_SAVE_DISK_MENU_MAIN */
}

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    if (!view || !profile) return 1;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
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

    free(profile);
    free(view);
    return failures ? 1 : 0;
}
