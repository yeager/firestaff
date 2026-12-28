/* Full-screen references from a fresh PC34 DOSBox-X Hall entry.
 * See docs/parity/DM1_PC34_DOSBOX_HALL.md for capture and timing scope. */
#include "asset_status_m12.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "m11_game_view.h"
#include "render_sdl_m11.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState view;

enum HallClick {
    HALL_ENTRY, HALL_FORWARD, HALL_STRAFE_LEFT, HALL_STRAFE_RIGHT,
    HALL_TURN_LEFT, HALL_BACKWARD, HALL_TURN_RIGHT,
    HALL_MIRROR, HALL_RESURRECT, HALL_WAIT
};

typedef struct {
    enum HallClick click;
    int x, y, direction;
    const char *rgb;
} HallPose;

/* Repeat checksums are intentional. Different squares can show the
 * same wall, so check the party location independently of the pixels. */
static const HallPose route[] = {
    { HALL_ENTRY,        1, 3, 2, "809e98741a7182297ae7607427dea461" },
    { HALL_TURN_RIGHT,   1, 3, 3, "d3b06e660cc11a829bf8d3819f303f66" },
    { HALL_TURN_RIGHT,   1, 3, 0, "60d5cdafe8ecd270b535c4adbdb5724f" },
    { HALL_TURN_LEFT,    1, 3, 3, "d3b06e660cc11a829bf8d3819f303f66" },
    { HALL_TURN_LEFT,    1, 3, 2, "809e98741a7182297ae7607427dea461" },
    { HALL_FORWARD,      1, 4, 2, "d9e9f64e7940e13b44cc249411ced242" },
    { HALL_BACKWARD,     1, 3, 2, "809e98741a7182297ae7607427dea461" },
    { HALL_FORWARD,      1, 4, 2, "d9e9f64e7940e13b44cc249411ced242" },
    { HALL_FORWARD,      1, 5, 2, "109fac2a5e58faf399dc70eb421cc6e7" },
    { HALL_FORWARD,      1, 6, 2, "6d3324902d533a55348e7071e095fc4b" },
    { HALL_FORWARD,      1, 7, 2, "0d8915a3e6955c74bacf2e6424a0ea8c" },
    { HALL_STRAFE_LEFT,  2, 7, 2, "d3b06e660cc11a829bf8d3819f303f66" },
    { HALL_STRAFE_RIGHT, 1, 7, 2, "0d8915a3e6955c74bacf2e6424a0ea8c" },
    { HALL_TURN_LEFT,    1, 7, 1, "7740c9229e60d8b9235093cc609c7bb7" },
    { HALL_FORWARD,      2, 7, 1, "acd338153f1585772dd537cde38a1e18" },
    { HALL_FORWARD,      3, 7, 1, "6d3324902d533a55348e7071e095fc4b" },
    { HALL_FORWARD,      4, 7, 1, "0d8915a3e6955c74bacf2e6424a0ea8c" },
    { HALL_TURN_LEFT,    4, 7, 0, "132ef3ca1732e0682c80c9399397bd49" },
    { HALL_FORWARD,      4, 6, 0, "872cff118cdd9ccb97ee617df1de0043" },
    { HALL_FORWARD,      4, 5, 0, "fb46119a7aaca08c8b41e98b2f133b50" },
    { HALL_FORWARD,      4, 4, 0, "f53aef47c3e4438c47ac144cb907db8c" },
    { HALL_FORWARD,      4, 3, 0, "23826dbfb34d63af431592f66e7e5d3c" },
    { HALL_FORWARD,      4, 2, 0, "ae76bf976768f21b6d806de1d534680f" },
    { HALL_FORWARD,      4, 2, 0, "ae76bf976768f21b6d806de1d534680f" },
    { HALL_TURN_RIGHT,   4, 2, 1, "066cf379fa73139baab011134f2a6968" },
    { HALL_FORWARD,      5, 2, 1, "274595042a3585a64845b212a67a89a8" },
    { HALL_FORWARD,      6, 2, 1, "3323c152ba09cb19b8122449f3007fcc" },
    { HALL_STRAFE_RIGHT, 6, 3, 1, "047674fb90bf780c57ee5c55d10e494d" },
    { HALL_FORWARD,      7, 3, 1, "8137ad0163700985d2c75e69ce413b55" },
    { HALL_FORWARD,      8, 3, 1, "fb5c9882880bfe2c2258a66d1baf9ecf" },
    { HALL_TURN_RIGHT,   8, 3, 2, "9ef1c3d64a08514c42e21869dac87fae" },
    { HALL_FORWARD,      8, 4, 2, "0a7c45f0a5b213973c6413954cbb8089" },
    { HALL_TURN_LEFT,    8, 4, 1, "e36585f76b408d1944ac9922f9924223" },
    { HALL_FORWARD,      9, 4, 1, "695dfd1730c8f7d90251df9f58ab0cd8" },
    { HALL_FORWARD,      10, 4, 1, "b52274bbfe47dd427a5277ecb6df6e9f" },
    { HALL_TURN_LEFT,    10, 4, 0, "51f9bb5550a64b876263e9613170c105" },
    { HALL_MIRROR,       10, 4, 0, "146a4ee3913c440884b3c14110eb933d" },
    { HALL_RESURRECT,    10, 4, 0, "03df88442e82abf6b0c733c64b7d409c" },
    { HALL_TURN_RIGHT,   10, 4, 1, "0cb41c9db50a0e1e5415fb335035b8c9" },
    { HALL_FORWARD,      11, 4, 1, "b061deec02162102d13ec0ba8d235801" },
    { HALL_FORWARD,      12, 4, 1, "2470577d324adb6090cffcf108feff69" },
    { HALL_BACKWARD,     11, 4, 1, "b061deec02162102d13ec0ba8d235801" },
    { HALL_BACKWARD,     10, 4, 1, "0cb41c9db50a0e1e5415fb335035b8c9" },
    { HALL_BACKWARD,      9, 4, 1, "796fa035e62e204e483472e064ca5b00" },
    { HALL_BACKWARD,      8, 4, 1, "e1b29287402540f95faaeb14dc1e7db4" },
    { HALL_BACKWARD,      8, 4, 1, "fba80b53b6ef92f8b751440c6df6a64b" },
    { HALL_BACKWARD,      8, 4, 1, "19d300915e9028e2ce5ef43c08f8e669" },
    { HALL_BACKWARD,      8, 4, 1, "5c78bf22a9e1891e039637bf6827baa5" },
    { HALL_BACKWARD,      8, 4, 1, "8fc395c4b662fa6029e32a84d88cc7ce" },
    { HALL_BACKWARD,      8, 4, 1, "8fc395c4b662fa6029e32a84d88cc7ce" },
    { HALL_BACKWARD,      8, 4, 1, "20b1cf442e41a1f10f79259bcf1331f8" },
    { HALL_WAIT,          8, 4, 1, "6fb1b36890e6afccac565648d9cb5a24" },
};

/* G0313 samples bound the settled captures to adjacent ticks. Drive the
 * source clock into that interval and check the actual champion record. */
enum { MIRROR_STEP = 36 };
static const struct {
    unsigned beforeClick, settled;
    int stamina, health;
} iaidoTiming[] = {
    {217, 221, 650, 48}, {222, 227, 650, 48}, {228, 233, 650, 48},
    {233, 239, 649, 48}, {240, 244, 648, 48},
    {280, 284, 649, 48}, {285, 291, 648, 48}, {292, 296, 647, 48},
    {297, 303, 646, 48}, {304, 308, 645, 47}, {310, 313, 644, 46},
    /* The top stamina pixel is green again after F0331 at 320. */
    {315, 320, 650, 45}, {321, 324, 649, 44}, {326, 330, 648, 43},
    {332, 336, 647, 42}, {  0, 377, 647, 42}
};
_Static_assert(sizeof(route) / sizeof(route[0]) ==
               MIRROR_STEP + sizeof(iaidoTiming) / sizeof(iaidoTiming[0]),
               "every Iaido frame needs timing and stamina");

static int advance_to(unsigned tick)
{
    while (view.world.gameTick < tick) {
        unsigned before = view.world.gameTick;
        M11_GameView_AdvanceIdleTick(&view);
        if (view.world.gameTick <= before) break;
    }
    if (view.world.gameTick == tick) return 1;
    fprintf(stderr, "PC34 Hall expected tick %u, got %u\n", tick, view.world.gameTick);
    return 0;
}

static int check_rgb(size_t rows, const char *expected)
{
    static uint8_t indexed[320 * 200], rgba[320 * 200 * 4], rgb[320 * 200 * 3];
    uint8_t palette[256][3];
    char actual[33] = {0};

    M11_GameView_Draw(&view, indexed, 320, 200);
    if (!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(&view), &view.world.dungeon->maps[0], palette) ||
        M11_Render_SetIndexedPaletteRgb6(palette) != M11_RENDER_OK ||
        !M11_Render_ExpandIndexedRGBA(indexed, 320, 200, rgba, 320 * 4)) {
        fprintf(stderr, "PC34 palette expansion failed at tick %u\n", view.world.gameTick);
        return 0;
    }
    /* Full screen for the Hall route, top 33 rows for inventory HUD captures. */
    for (size_t i = 0; i < sizeof(indexed); ++i)
        memcpy(rgb + 3 * i, rgba + 4 * i, 3);
    if (!m12_bytes_md5_hex(rgb, rows * 320 * 3, actual) || strcmp(actual, expected)) {
        fprintf(stderr, "PC34 Hall tick %u RGB MD5 %s, expected DOSBox-X %s\n",
                view.world.gameTick, actual, expected);
        return 0;
    }
    return 1;
}

static int check_pose(size_t step)
{
    const HallPose *pose = &route[step];
    /* The candidate already occupies the provisional champion slot. */
    const int iaido = step >= MIRROR_STEP;
    const int candidate = pose->click == HALL_MIRROR;
    if (view.world.party.mapIndex != 0 || view.world.party.mapX != pose->x ||
        view.world.party.mapY != pose->y || view.world.party.direction != pose->direction ||
        view.world.party.championCount != iaido ||
        !!view.candidateMirrorPanelActive != candidate ||
        (candidate && view.candidateMirrorOrdinal != 14) ||
        (iaido && memcmp(view.world.party.champions[0].name, "IAIDO", 5))) {
        fprintf(stderr, "PC34 Hall step %zu expected (0,%d,%d,%d), got (%d,%d,%d,%d) with %d champions\n",
                step, pose->x, pose->y, pose->direction, view.world.party.mapIndex,
                view.world.party.mapX, view.world.party.mapY, view.world.party.direction,
                view.world.party.championCount);
        return 0;
    }
    if (iaido) {
        const struct ChampionState_Compat *hero = &view.world.party.champions[0];
        if (hero->hp.current != iaidoTiming[step - MIRROR_STEP].health ||
            hero->stamina.maximum != 650 ||
            hero->stamina.current != iaidoTiming[step - MIRROR_STEP].stamina) {
            fprintf(stderr, "PC34 Hall step %zu unexpected Iaido HP %d stamina %d\n",
                    step, hero->hp.current, hero->stamina.current);
            return 0;
        }
    }
    return check_rgb(200, pose->rgb);
}

static int drain_click(void)
{
    for (int i = 0; i < 64 && view.dm1V1MovementPipeline.commandQueue.count; ++i)
        M11_GameView_PollDm1SourceCommands(&view);
    return !view.dm1V1MovementPipeline.commandQueue.count;
}

static int click_at(int x, int y)
{
    M11_GameInputResult result = M11_GameView_HandlePointerButton(
        &view, x, y, M11_DM1_MOUSE_MASK_LEFT);
    if (result == M11_GAME_INPUT_IGNORED || !drain_click()) {
        fprintf(stderr, "PC34 Hall tick %u click failed at (%d,%d)\n",
                view.world.gameTick, x, y);
        return 0;
    }
    M11_GameView_HandlePointerButtonRelease(&view, x, y, M11_DM1_MOUSE_MASK_LEFT);
    return drain_click();
}

enum HallReplay { MAIN_ROUTE, INVENTORY_HUD, CONTROLLED_CLOCK, REPLAY_COUNT };

/* Third DOSBox-X session. Reconstruct the observed G0349 immediately
 * before F0280. Native startup and walking consume a different sequence. */
static int sync_mirror_rng(void)
{
    /* STARTUP1.C, IBMIO.C F8132 and BASE.C F0027. DOS DX was 23s + 30/100s.
     * Two draws at tick zero, then 24 successful steps before the mirror. */
    uint32_t seed = UINT32_C(31459) * ((23u << 8) | 30u);
    for (int i = 0; i < 2 + 24; ++i)
        seed = seed * UINT32_C(0xbb40e62d) + 11u;
    if (seed != UINT32_C(524288380)) return 0;
    view.world.masterRng.seed = seed;
    return 1;
}

static int check_clock_inventory(void)
{
    const struct ChampionState_Compat *hero = &view.world.party.champions[0];
    const char *portrait = "4fd9e6028b9c8e1031eeb868317dd4ce";
    if (hero->food != 1666 || hero->water != 1547 ||
        !check_rgb(200, portrait) || !advance_to(279) || !check_rgb(200, portrait) ||
        !advance_to(280) || !click_at(214, 40) || !advance_to(285) ||
        view.inventoryPanelActive || !check_rgb(200, "10b72a0f4e1469d2d1345d8a5434f78d"))
        return 0;
    if (!advance_to(286) || !click_at(277, 157) || hero->hp.current != 47 ||
        !click_at(55, 14) || !advance_to(288) || !view.inventoryPanelActive ||
        hero->hp.current != 46 || hero->stamina.current != 646 ||
        !check_rgb(200, "0fcb849ad6fbcd628ddf41dcc0da42a9") ||
        !advance_to(295) || !check_rgb(200, "05bb52227fa133325cadf045608ef930"))
        return 0;
    puts("PC34 controlled F0280 matched four full inventories and two Hall frames");
    return 1;
}

/* Second and third DOSBox-X sessions. No recovery wait before the first backward
 * step. Opening the inventory after F0320 replaces C015 with the portrait.
 * Opening it while damage is pending lets F0320 draw C016 instead. */
static int replay_inventory_hits(enum HallReplay branch)
{
    static const char *portrait = "6393c15e1ffabe2a0dbdada348c8b88e";
    const struct ChampionState_Compat *hero = &view.world.party.champions[0];
    for (unsigned tick = 234; tick <= 264; tick += 6)
        if (!advance_to(tick) || !click_at(277, tick < 246 ? 135 : 157)) return 0;
    if (!advance_to(269) || !check_rgb(200, "36b2f74c529e6d195cd3a98c07ea5d09"))
        return 0;

    if (!advance_to(270) || !click_at(277, 157) || !advance_to(271) ||
        hero->hp.current != 47 || !view.championDamageTimer[0] ||
        !click_at(55, 14) || !advance_to(273) || !view.inventoryPanelActive)
        return 0;
    if (branch == CONTROLLED_CLOCK) return check_clock_inventory();
    if (!check_rgb(33, portrait) || !advance_to(279) || !check_rgb(33, portrait))
        return 0;
    if (!advance_to(295) || !click_at(214, 40) || !advance_to(300) ||
        view.inventoryPanelActive || !check_rgb(200, "40db0a8d7f993f2e942a0851ac75d013"))
        return 0;

    if (!advance_to(301) || !click_at(277, 157) || hero->hp.current != 47 ||
        !click_at(55, 14) || !advance_to(303) || !view.inventoryPanelActive ||
        hero->hp.current != 46 || hero->stamina.current != 646 ||
        !check_rgb(33, "f12a518905cb0be7c64ed3fa84b69a0d") ||
        !advance_to(310) || !check_rgb(33, "3f79528ae5816d9e1e28c8ae457b5134"))
        return 0;
    puts("PC34 matched four DOSBox-X inventory HUD captures and two full Hall frames");
    return 1;
}

static int replay_clicks(enum HallReplay branch)
{
    static const int point[][2] = {
        [HALL_FORWARD] = {277,135}, [HALL_BACKWARD] = {277,157},
        [HALL_STRAFE_LEFT] = {248,157}, [HALL_STRAFE_RIGHT] = {306,157},
        [HALL_TURN_LEFT] = {248,135}, [HALL_TURN_RIGHT] = {306,135},
        [HALL_MIRROR] = {112,83}, [HALL_RESURRECT] = {130,115}
    };
    if (!check_pose(0)) return 0;
    for (size_t step = 1; step < sizeof(route) / sizeof(route[0]); ++step) {
        if (branch != MAIN_ROUTE && step == 39) return replay_inventory_hits(branch);
        if (route[step].click == HALL_WAIT) {
            if (!advance_to(iaidoTiming[step - MIRROR_STEP].settled) ||
                !check_pose(step)) return 0;
            continue;
        }
        int x = point[route[step].click][0], y = point[route[step].click][1];
        if (step >= MIRROR_STEP &&
            !advance_to(iaidoTiming[step - MIRROR_STEP].beforeClick)) return 0;
        /* F0320 at 315 remains visible in input 320. F0254 hides the
         * previous hit before the next command in input 321. */
        if (view.world.gameTick == 321 && view.championDamageTimer[0] > 0) {
            fprintf(stderr, "PC34 Hall damage persisted beyond T+5\n");
            return 0;
        }
        const int sync = branch == CONTROLLED_CLOCK && step == MIRROR_STEP;
        if (sync && !sync_mirror_rng()) return 0;
        if (!click_at(x, y)) return 0;
        if (sync && (view.world.masterRng.seed != UINT32_C(3733729750) ||
                     view.world.party.champions[0].food != 1670 ||
                     view.world.party.champions[0].water != 1549)) {
            fprintf(stderr, "PC34 F0280 food/water draws differ from DOSBox-X\n");
            return 0;
        }
        if (step >= MIRROR_STEP &&
            !advance_to(iaidoTiming[step - MIRROR_STEP].settled)) return 0;
        if (!check_pose(step)) return 0;
    }
    printf("PC34 Hall matched %zu DOSBox-X RGB frames from native entry\n",
           sizeof(route) / sizeof(route[0]));
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    if (!archive || !*archive) return 77;
    FILE *file = fopen(archive, "rb");
    if (!file) {
        if (errno == ENOENT) return 77;
        perror("PC34 archive");
        return 1;
    }
    fclose(file);

    int ok = 0;
    M11_GameView_Init(&view);
    if (!M11_GameView_StartDm1(&view, archive) || view.world.party.mapIndex != 0 ||
        M11_Render_Init(640, 400, M11_SCALE_2X) != M11_RENDER_OK) {
        fprintf(stderr, "PC34 Hall initialization failed\n");
    } else {
        view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        /* Keep the native turn command checks independent of mouse input. */
        ok = check_pose(0);
        for (size_t step = 1; ok && step <= 4; ++step) {
            M12_MenuInput turn = route[step].click == HALL_TURN_RIGHT
                                     ? M12_MENU_INPUT_TURN_RIGHT : M12_MENU_INPUT_TURN_LEFT;
            ok = M11_GameView_HandleInput(&view, turn) != M11_GAME_INPUT_IGNORED &&
                 check_pose(step);
        }
        for (enum HallReplay branch = MAIN_ROUTE; ok && branch < REPLAY_COUNT; ++branch) {
            M11_GameView_Shutdown(&view);
            M11_GameView_Init(&view);
            ok = M11_GameView_StartDm1(&view, archive);
            if (ok) {
                view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
                ok = replay_clicks(branch);
            }
        }
        M11_Render_Shutdown();
    }
    M11_GameView_Shutdown(&view);
    return ok ? 0 : 1;
}
