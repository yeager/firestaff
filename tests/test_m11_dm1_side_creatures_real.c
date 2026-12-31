/* Creatures beside the corridor on the original PC 3.4 maps.
 * GRAPHICS.DAT C696 zones C3200 on hold the final points of every lane; the
 * older G0224 bytes need F0115's X -= 100 and X += 100 (DUNVIEW.C). */
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int map, x, y, direction;
    unsigned thing, draws;
    unsigned covered; /* Drawn before draws; a nearer wall is painted over them. */
    int rect[2][4];
} SideCreatureCase;

int main(void)
{
    static const SideCreatureCase cases[] = {
        /* A Ghost at D2R and a rat at D1R stand at the right edge. */
        {7, 8, 12, 0, 0x1075u, 1u, 0u, {{184, 65, 40, 54}}},
        {8, 1, 13, 1, 0x1047u, 1u, 0u, {{197, 81, 27, 64}}},
        /* Two Mummies at D2R keep their own cells. */
        {1, 3, 20, 3, 0x1009u, 2u, 0u, {{156, 63, 42, 54}, {168, 70, 42, 54}}},
        /* F0128 paints the Oitu at D2L first and the D1L wall over it. The
         * one at D1C stays in sight. */
        {11, 22, 11, 2, 0x10adu, 1u, 1u, {{56, 76, 112, 77}}},
    };
    static M11_GameViewState view;
    static uint8_t frame[320 * 200], rgba[224 * 136 * 4];
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    FILE *file = archive && archive[0] ? fopen(archive, "rb") : NULL;
    int failed = 0;

    if (!file) {
        puts("SKIP: original DM1 PC 3.4 archive is unavailable");
        return 77;
    }
    fclose(file);
    M11_GameView_Init(&view);
    if (!M11_GameView_StartDm1(&view, archive)) return 1;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const SideCreatureCase *test = &cases[i];
        view.world.party.mapIndex = view.world.newPartyMapIndex =
            view.world.partyMapIndex = test->map;
        view.world.party.mapX = test->x;
        view.world.party.mapY = test->y;
        view.world.party.direction = test->direction;
        M11_GameView_Draw(&view, frame, 320, 200);
        if (M11_GameView_GetDm1CreatureDrawCount() != test->covered + test->draws) {
            printf("FAIL: case %zu has %u draws, expected %u\n", i,
                   M11_GameView_GetDm1CreatureDrawCount(),
                   test->covered + test->draws);
            ++failed;
            continue;
        }
        for (unsigned draw = 0; draw < test->draws; ++draw) {
            M11_Dm1CreatureHostPresentationReceipt receipt = {0};
            const int *rect = test->rect[draw];
            unsigned width = 0, height = 0;
            if (!M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                    &view, test->covered + draw, &receipt, rgba, sizeof(rgba), &width, &height) ||
                receipt.groupThing != test->thing ||
                receipt.destinationX != rect[0] || receipt.destinationY != rect[1] ||
                receipt.destinationW != rect[2] || receipt.destinationH != rect[3]) {
                printf("FAIL: case %zu draw %u thing %04x at %d,%d %dx%d\n", i, draw,
                       (unsigned)receipt.groupThing, receipt.destinationX,
                       receipt.destinationY, receipt.destinationW, receipt.destinationH);
                ++failed;
            }
        }
    }
    /* "VI ALTAR OF REBIRTH" shows as a scribble two squares away (F0107), which
     * Modern replaces. The same text one square away is readable. */
    for (int away = 1; away <= 2; ++away) {
        static uint8_t scribble[224 * 136];
        int pixels = 0;
        view.world.party.mapIndex = view.world.partyMapIndex = 0;
        view.world.party.mapX = 5 - away;
        view.world.party.mapY = 17;
        view.world.party.direction = 1;
        view.presentationMode = M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(&view, frame, 320, 200);
        if (M11_GameView_CopyDm1ModernFarText(&view, scribble, sizeof(scribble)))
            for (size_t i = 0; i < sizeof(scribble); ++i) pixels += scribble[i];
        if (away == 1 ? pixels != 0 : pixels < 100) {
            printf("FAIL: %d pixels of a text %d squares away\n", pixels, away);
            ++failed;
        }
    }
    /* DUNVIEW.C F0115 draws both steps of a rebirth in the altar ahead, around
     * C3000 and C3007, but not when its cell faces another way. */
    for (int away = 1; away <= 2; ++away) for (int type = 100; type <= 102; ++type) {
        static uint8_t before[320 * 200];
        const int turned = type == 102;
        struct ExplosionInstance_Compat *effect = &view.world.explosions.entries[1];
        int left = 224, right = -1, top = 136, bottom = -1;
        view.world.party.mapX = 4;
        view.world.party.mapY = 18 - away;
        view.world.party.direction = 2;
        view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        memset(&view.world.explosions, 0, sizeof(view.world.explosions));
        M11_GameView_Draw(&view, before, 320, 200);
        /* Slot 0 is free, as after an earlier explosion. */
        view.world.explosions.count = 1;
        effect->slotIndex = effect->reserved0 = 1;
        effect->explosionType = turned ? 101 : type;
        effect->mapX = 4;
        effect->mapY = 18;
        effect->cell = turned ? 1 : 0;
        effect->maxFrames = 2;
        M11_GameView_Draw(&view, frame, 320, 200);
        for (int y = 0; y < 136; ++y) for (int x = 0; x < 224; ++x) {
            const int at = (y + 33) * 320 + x;
            if (frame[at] == before[at]) continue;
            if (x < left) left = x;
            if (x > right) right = x;
            if (y < top) top = y;
            if (y > bottom) bottom = y;
        }
        if (turned ? right >= 0 : right < 0 || abs((left + right) / 2 - 112) > 4 ||
                abs((top + bottom) / 2 - (type == 100 ? (away == 1 ? 70 : 59) :
                                                       (away == 1 ? 76 : 63))) > 4) {
            printf("FAIL: rebirth %d at %d covers %d,%d to %d,%d\n", type, away,
                   left, top, right, bottom);
            ++failed;
        }
    }
    /* F0115 ends with the fluxcage of its square, in the opening of F0113.
     * ENDGAME.C F0446 hides it at the end of the game. */
    for (int away = 0; away <= 2; ++away) {
        static const int zones[3][4] = {{0, 0, 223, 135}, {32, 9, 191, 119}, {59, 19, 164, 92}};
        static uint8_t before[320 * 200];
        struct ExplosionInstance_Compat *effect = &view.world.explosions.entries[0];
        DM1_C15PoolReservationPc34 cage;
        int changed = 0, wrong = 0, hidden = 0;
        view.world.party.mapX = 1;
        view.world.party.mapY = 7;
        view.world.party.direction = 1;
        view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        memset(&view.world.explosions, 0, sizeof(view.world.explosions));
        M11_GameView_Draw(&view, before, 320, 200);
        if (!dm1_v1_c15_pool_reserve_pc34(view.world.things, &cage) ||
            !dm1_v1_c15_pool_initialize_and_link_pc34(&cage, view.world.dungeon,
                C050_EXPLOSION_FLUXCAGE, 0, 0, 0, 0, 1 + away, 7)) return 1;
        view.world.explosions.count = 1;
        effect->reserved0 = effect->maxFrames = 1;
        effect->explosionType = C050_EXPLOSION_FLUXCAGE;
        effect->mapX = 1 + away;
        effect->mapY = 7;
        M11_GameView_Draw(&view, frame, 320, 200);
        for (int y = 0; y < 136; ++y) for (int x = 0; x < 224; ++x) {
            const int at = (y + 33) * 320 + x;
            if (frame[at] == before[at]) continue;
            ++changed;
            wrong += x < zones[away][0] || y < zones[away][1] ||
                x > zones[away][2] || y > zones[away][3];
        }
        view.endgameDoNotDrawFluxcages = 1;
        M11_GameView_Draw(&view, frame, 320, 200);
        view.endgameDoNotDrawFluxcages = 0;
        for (int i = 33 * 320; i < 169 * 320; ++i) if (i % 320 < 224)
            hidden += frame[i] != before[i];
        if (changed < 1000 || wrong || hidden) {
            printf("FAIL: fluxcage at %d has %d pixels, %d outside, %d when hidden\n",
                   away, changed, wrong, hidden);
            ++failed;
        }
        if (!dm1_v1_c15_pool_rollback_pc34(&cage)) return 1;
    }
    /* Smoke on the party's own square fills the view with the poison pattern. */
    {
        static uint8_t before[320 * 200];
        struct ExplosionInstance_Compat *effect = &view.world.explosions.entries[0];
        int changed = 0;
        view.world.party.mapX = 1;
        view.world.party.mapY = 7;
        view.world.party.direction = 1;
        memset(&view.world.explosions, 0, sizeof(view.world.explosions));
        M11_GameView_Draw(&view, before, 320, 200);
        view.world.explosions.count = 1;
        effect->reserved0 = effect->centered = effect->maxFrames = 1;
        effect->explosionType = 40;
        effect->mapX = 1;
        effect->mapY = 7;
        effect->attack = 110;
        M11_GameView_Draw(&view, frame, 320, 200);
        for (int i = 0; i < 320 * 200; ++i) changed += frame[i] != before[i];
        if (changed < 5000) {
            printf("FAIL: smoke around the party changes %d pixels\n", changed);
            ++failed;
        }
    }
    /* An explosion on the square of an Oitu (1) and one behind it (2). Without
     * the explosion, Modern gets back the view that it covered. */
    for (int away = 1; away <= 2; ++away) {
        static M11_Dm1ModernEffects effects;
        static uint8_t before[320 * 200], clean[320 * 200];
        struct ExplosionInstance_Compat *effect = &view.world.explosions.entries[0];
        int wrong = 0, shown = 0, behind = 0, count;
        view.world.party.mapIndex = view.world.newPartyMapIndex =
            view.world.partyMapIndex = 11;
        view.world.party.mapX = 22;
        view.world.party.mapY = 11;
        view.world.party.direction = 2;
        view.presentationMode = M12_PRESENTATION_V22_MODERN;
        memset(&view.world.explosions, 0, sizeof(view.world.explosions));
        M11_GameView_Draw(&view, before, 320, 200);
        view.world.explosions.count = 1;
        effect->reserved0 = effect->centered = effect->maxFrames = 1;
        effect->mapIndex = 11;
        effect->mapX = 22;
        effect->mapY = 11 + away;
        effect->cell = 255;
        effect->attack = 200;
        M11_GameView_Draw(&view, frame, 320, 200);
        count = M11_GameView_LiftDm1ModernEffects(&view, frame, clean, 1, &effects);
        for (int y = 0; y < 136; ++y) for (int x = 0; x < 224; ++x) {
            wrong += clean[(y + 33) * 320 + x] != before[(y + 33) * 320 + x];
            shown += effects.owners[y * 224 + x] != 0;
            behind += effects.behind[y * 224 + x] != 0;
        }
        M11_GameView_ReturnDm1ModernEffects(&effects);
        if (count != 1 || wrong || !shown || (behind != 0) != (away == 2) ||
            M11_GameView_GetDm1CreatureEffectsBehind(0) != away - 1) {
            printf("FAIL: explosion at %d: %d effects, %d wrong, %d shown, %d behind\n",
                   away, count, wrong, shown, behind);
            ++failed;
        }
    }
    M11_GameView_Shutdown(&view);
    printf("%zu side creature views, %d failed\n",
           sizeof(cases) / sizeof(cases[0]), failed);
    return failed != 0;
}
