#include "asset_status_m12.h"
#include "menu_startup_m12.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", message); \
        ++failures; \
    } \
} while (0)

static const M12_AssetRequiredFileStatus* required_file_by_role(
    const M12_AssetStatus* status,
    const char* roleId) {
    size_t i;
    const size_t count = M12_AssetStatus_GetRequiredFileCount(status, "dm2");
    for (i = 0U; i < count; ++i) {
        const M12_AssetRequiredFileStatus* file =
            M12_AssetStatus_GetRequiredFile(status, "dm2", i);
        if (file && file->roleId && strcmp(file->roleId, roleId) == 0) {
            return file;
        }
    }
    return NULL;
}

int main(int argc, char** argv) {
    M12_AssetStatus status;
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;
    const M12_AssetRequiredFileStatus* graphics;
    const M12_AssetRequiredFileStatus* dungeon;
    const int pcEnglishIndex = M12_AssetStatus_FindVersionIndex("dm2", "pc-en");
    const char* root = argc > 1 ? argv[1] : NULL;

    if (!root || !root[0] || argc != 2 || pcEnglishIndex < 0) {
        fputs("FAIL: usage: test_dm2_v1_missing_graphics_real_media <partial-root>\n",
              stderr);
        return 2;
    }

    M12_AssetStatus_Scan(&status, root);
    graphics = required_file_by_role(&status, "graphics");
    dungeon = required_file_by_role(&status, "dungeon");
    CHECK(M12_AssetStatus_GameAvailable(&status, "dm2") == 0,
          "authentic dungeon-only media is not launchable");
    CHECK(graphics && graphics->required && !graphics->matched &&
          graphics->label &&
          strcmp(graphics->label, "GRAPHICS.DAT") == 0,
          "scanner reports authentic GRAPHICS.DAT as missing");
    CHECK(dungeon && dungeon->required && dungeon->matched && dungeon->label &&
          strcmp(dungeon->label, "DUNGEON.DAT") == 0,
          "scanner matches the authentic extracted DUNGEON.DAT");

    M12_StartupMenu_InitWithDataDir(&menu, root, "dm2");
    menu.settings.graphicsIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu.settings.rendererBackendIndex = M12_RENDERER_BACKEND_SOFTWARE;
    menu.activatedIndex = 2;
    menu.selectedIndex = 2;
    menu.gameOptions[2].architectureIndex = M12_ARCH_PC;
    menu.gameOptions[2].versionIndex = pcEnglishIndex;
    menu.gameOptions[2].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    menu.view = M12_MENU_VIEW_GAME_OPTIONS;
    menu.gameOptSelectedRow = M12_GAME_OPT_ROW_COUNT;
    CHECK(menu.entries[2].available == 0,
          "DM2 game card remains unavailable with authentic partial media");

    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    CHECK(menu.launchRequested == 0 && menu.quickResumeLaunchRequested == 0,
          "menu does not publish a launch for incomplete authentic media");
    CHECK(menu.view == M12_MENU_VIEW_MESSAGE && menu.messageIsMissingGameData,
          "menu presents the missing game-data message");
    CHECK(menu.messageLine2 && strstr(menu.messageLine2, "GRAPHICS.DAT") &&
          !strstr(menu.messageLine2, "DUNGEON.DAT"),
          "message names only the absent original GRAPHICS.DAT");
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    CHECK(!intent.valid && intent.gameId && strcmp(intent.gameId, "dm2") == 0 &&
          intent.versionId && strcmp(intent.versionId, "pc-en") == 0,
          "incomplete authentic owner cannot produce a launch intent");
    M12_StartupMenu_Destroy(&menu);

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("PASS: authentic DM2 DUNGEON.DAT without GRAPHICS.DAT is blocked by M12");
    return 0;
}
