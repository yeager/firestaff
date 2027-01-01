/* A DM2 game saved on disk is listed by the launcher's save browser with the
 * player's own name, level and champions, and starts in the edition whose
 * folder holds it.  The save is the original game's own SKSAVE1.DAT, read from
 * the user's DOS archive; it is written only to the build tree's scratch.
 *
 * Source: SKWINSPX/src/v4/skfileop.cpp READ_SAVEGAMES_FILENAMES (SKSAVE<0..9>),
 * SKWINSPX/src/v5/sksvgame.cpp DM2_GAME_LOAD 1429-1525. */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "asset_find_by_hash.h"
#include "fs_portable_compat.h"
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source, *G2160_puc_Bitmap_Destination;

static M11_GameViewState view;
static M12_StartupMenuState menu;
static int failures;
#define CHECK(c, m) do { const int ok_ = (c); \
    printf("%s %s\n", ok_ ? "PASS" : "FAIL", m); \
    if (!ok_) ++failures; } while (0)

static void set_env(const char *name, const char *value)
{
#if defined(_WIN32)
    (void)_putenv_s(name, value);
#else
    (void)setenv(name, value, 1);
#endif
}

static int write_save(const char *root, const char *edition,
                      const unsigned char *data, size_t size)
{
    char path[512];
    FILE *file;
    int ok;
    snprintf(path, sizeof(path), "%s/saves/dm2/%s", root, edition);
    if (!FSP_CreateDirectoryRecursive(path)) return 0;
    snprintf(path, sizeof(path), "%s/saves/dm2/%s/SKSAVE1.DAT", root, edition);
    file = fopen(path, "wb");
    if (!file) return 0;
    ok = fwrite(data, 1u, size, file) == size;
    return fclose(file) == 0 && ok;
}

/* Select the entry whose path holds the folder and press Enter on it. */
static const M12_SaveBrowserEntry *choose(const char *folder)
{
    int i;
    if (menu.view == M12_MENU_VIEW_MESSAGE)
        M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    (void)M12_StartupMenu_OpenSaveBrowser(&menu);
    for (i = 0; i < menu.saveBrowser.entryCount; ++i) {
        if (!strstr(menu.saveBrowser.entries[i].fullPath, folder)) continue;
        while (menu.saveBrowser.selectedIndex != i)
            M12_StartupMenu_HandleInput(&menu,
                menu.saveBrowser.selectedIndex < i ? M12_MENU_INPUT_DOWN
                                                   : M12_MENU_INPUT_UP);
        return &menu.saveBrowser.entries[i];
    }
    return NULL;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    const char *scratch = getenv("FIRESTAFF_TEST_SCRATCH");
    const M12_SaveBrowserEntry *entry;
    char member[1024];
    char home[512];
    char config[600];
    unsigned char *data = NULL;
    size_t size = 0u;
    int game = -1;
    int i;

    if (!archive || !scratch) { puts("SKIP no archive or scratch"); return 77; }
    snprintf(member, sizeof(member), "%s::data/sksave1.dat", archive);
    if (!asset_read_path_alloc(member, &data, &size)) {
        puts("SKIP authentic DOS archive missing");
        return 77;
    }
    snprintf(home, sizeof(home), "%s/dm2-launcher-save", scratch);
    snprintf(config, sizeof(config), "%s/config.toml", home);
    set_env("XDG_DATA_HOME", home);
    set_env("APPDATA", home);
    set_env("HOME", home);
    set_env("FIRESTAFF_CONFIG_PATH", config);
#if defined(_WIN32)
    snprintf(member, sizeof(member), "%s/Firestaff", home);
#else
    if (!FSP_GetUserDataDir(member, sizeof(member))) return 1;
#endif
    CHECK(write_save(member, "pc-en", data, size) &&
              write_save(member, "fmtowns-ja", data, size),
          "the original's own saved game is staged in two edition folders");
    free(data);

    M11_GameView_Init(&view);
    M12_StartupMenu_InitWithDataDir(&menu, archive, "dm2");

    entry = choose("/pc-en/");
    CHECK(entry && entry->valid, "the saved game is listed as loadable");
    if (entry) {
        printf("LABEL %s\n", entry->label);
        CHECK(entry->mapLevel == 11 && entry->championCount == 4 &&
                  entry->champions[0] != '\0' &&
                  strncmp(entry->champions, "CHAMPION", 8) != 0,
              "its level and its champions are read from the file");
    }

    /* A game from an edition that is not installed must not start in another. */
    entry = choose("/fmtowns-ja/");
    CHECK(entry != NULL, "the other edition's game is listed too");
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    CHECK(!menu.quickResumeLaunchRequested && !menu.launchRequested,
          "a game whose edition is missing does not start");

    for (i = 0; i < (int)M12_AssetStatus_GetVersionCount("dm2"); ++i)
        if (!strcmp(M12_AssetStatus_GetVersionId("dm2", (size_t)i), "pc-fr"))
            game = i;
    menu.gameOptions[2].architectureIndex = M12_ARCH_PC;
    menu.gameOptions[2].versionIndex = game;
    menu.gameOptions[2].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    entry = choose("/pc-en/");
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    CHECK(entry && menu.quickResumeLaunchRequested &&
              !strcmp(M12_AssetStatus_GetVersionId(
                          "dm2", (size_t)menu.gameOptions[2].versionIndex),
                      "pc-en"),
          "Enter asks for the edition that the game was saved in");
    CHECK(M11_GameView_OpenSelectedMenuEntry(&view, &menu),
          "the chosen saved game starts");
    printf("PARTY %d %d,%d d%d champions %d\n", view.world.party.mapIndex,
           view.world.party.mapX, view.world.party.mapY,
           view.world.party.direction, view.world.party.championCount);
    CHECK(view.active && view.world.party.mapIndex == 11 &&
              view.world.party.mapX == 15 && view.world.party.mapY == 10 &&
              view.world.party.direction == 2 &&
              view.world.party.championCount == 4,
          "the party stands where the original saved it");

    M11_GameView_Shutdown(&view);
    M12_StartupMenu_Destroy(&menu);
    return failures != 0;
}
