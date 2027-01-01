/* DOS SKSAVE1 supplies the party and the objects. Every kind of object that
 * the save holds is put in the leader's hand in memory, and the page has to
 * show its icon at the pointer, over its shadow. */
#include "m11_game_view.h"
#include "dm2_v1_runtime.h"
#include "m11_modern_item_pictures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 320, H = 200, X = 150, Y = 110 };

int main(void)
{
    static M11_GameViewState view;
    static unsigned char page[W * H], shown[W * H];
    static uint8_t lifted[W * H];
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    char save[1024];
    FILE *file;
    M11_GameLaunchSpec spec;
    uint8_t held[18 * 18], mask[18 * 18];
    int number, left, top, things = 0, pictures = 0;
    if (!archive || !(file = fopen(archive, "rb"))) return 77;
    fclose(file);
    if (snprintf(save, sizeof(save), "%s::data/sksave1.dat", archive) >= (int)sizeof(save)) return 1;
    memset(&spec, 0, sizeof(spec));
    spec.gameId = "dm2";
    spec.sourceId = "dos-sksave-real";
    spec.dataDir = archive;
    spec.savePath = save;
    spec.title = "DM2";
    spec.presentationWidth = 1280;
    spec.presentationHeight = 800;
    spec.launcherOptionsBound = 1;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fputs("the save did not start\n", stderr);
        return 1;
    }
    M11_GameView_SetBootProbeMode(&view, 1);
    (void)M11_GameView_HandlePointerMove(&view, X, Y);
    for (unsigned object = 5u << 10; object < 11u << 10; ++object) {
        DM2_V1_RuntimeInventoryIconSource icon;
        int changed = 0, shadow = 0;
        if (dm2_v1_runtime_set_leader_hand_object(object) ||
            !dm2_v1_runtime_get_leader_hand_icon_source(&icon)) continue;
        memset(page, 77, sizeof(page));
        memcpy(shown, page, sizeof(shown));
        M11_GameView_DrawLeaderHandCursor(&view, shown, W, H);
        for (int i = 0; i < W * H; ++i) {
            if (shown[i] == page[i]) continue;
            ++changed;
            shadow += shown[i] == 0;
            if (i % W < X - 8 || i % W >= X + 10 || i / W < Y - 8 || i / W >= Y + 10) {
                fprintf(stderr, "%x is drawn away from the pointer\n", object);
                return 1;
            }
        }
        /* Two things have no icon of their own in the game's files. */
        if (!changed) continue;
        ++things;
        pictures += m11_modern_dm2_item_number(icon.category, icon.item_type, icon.image_field) >= 0;
        if (!shadow || !M11_GameView_Dm2LeaderHandObjectIconAvailable(&view) ||
            M11_GameView_HandlePointerMove(&view, X, Y) != M11_GAME_INPUT_REDRAW ||
            !M11_GameView_Dm2HeldItem(&view, shown, lifted, held, mask, &number, &left, &top) ||
            left != X - 8 || top != Y - 8 || memcmp(lifted, page, sizeof(page)) ||
            /* An icon may hold the page's own color, but the first does not. */
            (things == 1 && M11_GameView_Dm2HeldItem(&view, page, lifted, held, mask, &number, &left, &top))) {
            fprintf(stderr, "%x cannot be lifted off the page\n", object);
            return 1;
        }
    }
    (void)dm2_v1_runtime_set_leader_hand_object(0u);
    memcpy(shown, page, sizeof(shown));
    M11_GameView_DrawLeaderHandCursor(&view, shown, W, H);
    if (things < 300 || pictures != things || memcmp(shown, page, sizeof(page)) ||
        M11_GameView_Dm2LeaderHandObjectIconAvailable(&view)) {
        fprintf(stderr, "%d things, %d numbered\n", things, pictures);
        return 1;
    }
    M11_GameView_Shutdown(&view);
    printf("%d things follow the pointer\n", things);
    return 0;
}
