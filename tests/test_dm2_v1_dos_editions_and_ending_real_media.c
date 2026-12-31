/* Starts a new game in each PC DOS edition of DM2, opens Torham's sheet with
 * the pointer and checks that the closing film is found.  IBMIOP.EXE plays it
 * when SKULL.EXE exits with code 1 (actuator 0x12, SKULLWIN
 * c_tim_proc.cpp:2212-2217).  Also covers the ground stacks, which
 * CUT_RECORD_FROM packs when a tile's last record leaves
 * (skdungn.cpp:1240-1268).  Exits with 77 when an archive is missing. */
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "m11_game_view.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState view;
static unsigned char frame[M11_FB_WIDTH * M11_FB_HEIGHT];
static int failed;

#define EXPECT(condition) do { if (!(condition)) { \
    printf("FAIL line %d: %s\n", __LINE__, #condition); failed = 1; } } while (0)

static void click(int x, int y)
{
    M11_GameView_Draw(&view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
    (void)M11_GameView_HandlePointerButton(&view, x, y,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)M11_GameView_HandlePointerButtonRelease(&view, x, y,
                                                  DM1_V1_MOUSE_MASK_LEFT_PC34);
    M11_GameView_AdvanceIdleTick(&view);
}

/* A tile that gains and loses its only record leaves no trace. */
static void ground_stacks(DM2_V1_DungeonData *dungeon)
{
    const size_t size = (size_t)dungeon->raw_size;
    uint8_t *before;
    int x = -1, y = 0;
    (void)dm2_v1_dungeon_release_empty_tiles(dungeon);
    before = malloc(size);
    if (!before) { failed = 1; return; }
    memcpy(before, dungeon->raw_data, size);
    for (int i = 0; x < 0 &&
             i < dungeon->level_widths[0] * dungeon->level_heights[0]; ++i) {
        const int cx = i / dungeon->level_heights[0];
        const int cy = i % dungeon->level_heights[0];
        if ((dm2_v1_dungeon_get_tile_raw(dungeon, 0, cx, cy) & 0xf0) == 0x20) {
            x = cx;
            y = cy;
        }
    }
    EXPECT(x >= 0);
    EXPECT(dm2_v1_dungeon_insert_first_thing_empty_tile(dungeon, 0, x, y,
                                                        0x2800u) == 0);
    EXPECT(dm2_v1_dungeon_release_empty_tiles(dungeon) == 0);
    EXPECT(dm2_v1_dungeon_get_first_thing(dungeon, 0, x, y) == 0x2800);
    EXPECT(dm2_v1_dungeon_set_first_thing(dungeon, 0, x, y, 0xfffeu) == 0);
    EXPECT(dm2_v1_dungeon_release_empty_tiles(dungeon) == 1);
    EXPECT(memcmp(before, dungeon->raw_data, size) == 0);
    free(before);
}

static int play_edition(const char *archive)
{
    const DM2_V1_BootProfile *profile;
    M11_GameLaunchSpec spec;
    uint8_t *film = NULL;
    size_t film_size = 0;
    FILE *file = archive ? fopen(archive, "rb") : NULL;
    if (!file) return 0;
    fclose(file);
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER II";
    spec.gameId = "dm2";
    spec.dataDir = archive;
    spec.sourceId = "dm2";
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.launcherOptionsBound = 1;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        puts("FAIL: the game does not start");
        failed = 1;
        return 1;
    }
    view.bootProbeFastForward = 1;
    for (int i = 0; i < 400 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
    M11_GameView_Draw(&view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
    view.bootProbeFastForward = 0;
    profile = (const DM2_V1_BootProfile *)view.dm2BootProfile;
    EXPECT(dm2_v1_boot_load_dos_end_mve(profile, &film, &film_size));
    EXPECT(film && film_size > 4u * 1024u * 1024u);
    free(film);
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT);
    for (int i = 0; i < 4; ++i) M11_GameView_AdvanceIdleTick(&view);
    EXPECT(!view.inventoryPanelActive);
    click(40, 5);
    EXPECT(view.inventoryPanelActive);
    click(218, 48);
    EXPECT(!view.inventoryPanelActive);
    ground_stacks((DM2_V1_DungeonData *)profile->dungeon_data);
    M11_GameView_Shutdown(&view);
    return 1;
}

int main(void)
{
    static const char *const roots[] = {
        "FIRESTAFF_DM2_DOS_ROOT", "FIRESTAFF_DM2_DOS_FR_ROOT",
        "FIRESTAFF_DM2_DOS_JEWEL_ROOT"
    };
    int played = 0;
    for (size_t i = 0; i < sizeof(roots) / sizeof(roots[0]); ++i)
        played += play_edition(getenv(roots[i]));
    if (failed) return 1;
    if (played != 3) return 77;
    puts("PASS: new game, champion sheet and closing film in three editions");
    return 0;
}
