/* Recorded rounds of random play in the main dungeon of Chaos Strikes Back:
 *   test_m11_csb_recorded_rounds_real <disk image> <data root> <round file>
 *   test_m11_csb_recorded_rounds_real <disk image> <data root> make <save>
 *                                     [MAP X Y DIRECTION]
 * The test takes four champions in the prison of a new game, makes them
 * strong, saves, and takes them to the main dungeon. That save is the same
 * every time ("make" writes it). It was loaded in the original Atari ST 2.1
 * program in an emulator (docs/parity/ORIGINAL_EMULATOR_COMPARISON.md), held
 * between game ticks, and played with random clicks and keys. Firestaff gets
 * the same input in the same ticks and must have the same random number, party
 * place and champion values after every tick.
 *
 * A round file holds, one per line:
 *   place MAP X Y DIRECTION       where the party stands in the save
 *   key TICK NAME | click TICK X Y BUTTON | down TICK X Y | up TICK X Y
 *   unset TICK TYPE OTHER VALUE   a byte that the original never sets, of the
 *                                 first event of that TYPE at TICK (or OTHER)
 *   tick N RANDOM MAP X Y DIRECTION HEALTH/STAMINA/MANA... */
#include "csb_v1_boot.h"
#include "csb_v1_new_adventure_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "m11_game_view.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_ROWS = 4000, LEFT = DM1_V1_MOUSE_MASK_LEFT_PC34,
       RIGHT = DM1_V1_MOUSE_MASK_RIGHT_PC34 };

static M11_GameViewState view;
static unsigned char frame[320 * 200];
static char rows[MAX_ROWS][128];
static int row_count;

static void save_to(const char *path)
{
#ifdef _WIN32
    _putenv_s("FIRESTAFF_QUICKSAVE_PATH", path);
#else
    setenv("FIRESTAFF_QUICKSAVE_PATH", path, 1);
#endif
}

static CSB_V1_RuntimeProfile *runtime(void)
{
    return &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime;
}

static int start(const char *media, const char *save)
{
    M11_GameLaunchSpec spec;
    memset(&spec, 0, sizeof(spec));
    spec.title = "CSB";
    spec.gameId = spec.sourceId = "csb";
    spec.dataDir = media;
    spec.savePath = save;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    return M11_GameView_Start(&view, &spec);
}

static void video_time(int refreshes)
{
    while (refreshes-- > 0) {
        M11_GameView_AdvanceCsbNativeGameplayVBlankMs(&view, 20);
        M11_GameView_PollDm1SourceHoldClock(&view);
        M11_GameView_AdvanceFoodClockMs(&view, 20);
        if (view.v1FoodCommandPending) {
            M11_GameView_Draw(&view, frame, 320, 200);
            M11_GameView_AcknowledgeFoodPresentation(
                &view, view.v1FoodPresentationSerial);
        }
    }
}

static int play_until(uint32_t tick)
{
    while (runtime()->game_time < tick) {
        const uint32_t before = runtime()->game_time;
        int i;
        for (i = 0; i < 20 && runtime()->game_time == before; ++i) {
            int k;
            for (k = 0; k < 200 &&
                 (view.dm1EyeDelayPending || view.v1FoodCommandPending); ++k)
                video_time(1);
            M11_GameView_AdvanceIdleTick(&view);
            M11_GameView_Draw(&view, frame, 320, 200);
        }
        if (runtime()->game_time == before) return 0;
        video_time(25);
        M11_GameView_Draw(&view, frame, 320, 200);
    }
    return 1;
}

static void click(int x, int y, int button)
{
    M11_GameView_HandlePointerMove(&view, x, y);
    M11_GameView_HandlePointerButton(&view, x, y, button);
    M11_GameView_HandlePointerButtonRelease(&view, x, y, button);
    if (x < 274 || y > 28) M11_GameView_HandlePointerMove(&view, 300, 190);
}

/* New Game, four champions from their mirrors, save, main dungeon. */
static int make_save(const char *media, const char *root, const char *save)
{
    static const int places[4][3] = {
        { 1, 8, 3 }, { 2, 3, 3 }, { 4, 11, 3 }, { 9, 9, 3 } };
    char prison[1024];
    int i, k;
    CSB_V1_RuntimeProfile *p;
    snprintf(prison, sizeof(prison), "%s.prison", save);
    save_to(prison);
    remove(prison);
    remove(save);
    if (!start(media, NULL)) return 0;
    for (i = 0; i < 3000; ++i) M11_GameView_AdvanceIdleTick(&view);
    click(250, 50, LEFT);
    for (i = 0; i < 600; ++i) M11_GameView_AdvanceIdleTick(&view);
    p = runtime();
    p->csbwin_random_seed = 20270102u;
    if (!play_until(p->game_time + 20)) return 0;
    for (i = 0; i < 4; ++i) {
        p->party_x = p->party_state.PartyMapX = places[i][0];
        p->party_y = p->party_state.PartyMapY = places[i][1];
        p->party_dir = p->party_state.PartyDirection = places[i][2];
        play_until(p->game_time + 4);
        click(112, 82, LEFT);
        play_until(p->game_time + 4);
        click(130, 130, LEFT);
        play_until(p->game_time + 4);
        if (p->party_state.ChampionCount != i + 1) {
            fprintf(stderr, "FAIL champion %d of 4\n", i + 1);
            return 0;
        }
    }
    for (i = 0; i < 4; ++i) {
        p->party_state.Champions[i].CurrentHealth =
            p->party_state.Champions[i].MaximumHealth = 900;
        p->party_state.Champions[i].CurrentStamina =
            p->party_state.Champions[i].MaximumStamina = 5000;
        p->party_state.Champions[i].CurrentMana =
            p->party_state.Champions[i].MaximumMana = 800;
        for (k = 0; k < 20; ++k)
            p->party_state.Champions[i].SkillExperience[k] = 64000;
    }
    i = M11_GameView_QuickSave(&view);
    M11_GameView_Shutdown(&view);
    k = i ? csb_v1_new_adventure_create_file_pc34(root, prison, save, 0, 7u)
          : CSB_V1_NEW_ADVENTURE_ERR_SOURCE;
    remove(prison);
    if (k != CSB_V1_NEW_ADVENTURE_OK) {
        fprintf(stderr, "FAIL the save is not made: %d\n", k);
        return 0;
    }
    return 1;
}

/* Puts the party of the save somewhere else in the main dungeon. */
static int move_party(const char *media, const char *save, const int *place)
{
    CSB_V1_RuntimeProfile *p;
    int i, ok;
    if (!start(media, save)) return 0;
    p = runtime();
    for (i = 0; i < p->party_state.ChampionCount; ++i) {
        const int turn = place[3] + 4 - p->party_dir;
        p->party_state.Champions[i].Direction =
            (uint8_t)((p->party_state.Champions[i].Direction + turn) & 3);
        p->party_state.Champions[i].Cell =
            (uint8_t)((p->party_state.Champions[i].Cell + turn) & 3);
    }
    (void)csb_v1_runtime_f0194_remove_all_active_groups_pc34(p);
    p->current_level = place[0];
    p->party_x = p->party_state.PartyMapX = place[1];
    p->party_y = p->party_state.PartyMapY = place[2];
    p->party_dir = p->party_state.PartyDirection = place[3];
    csb_v1_dungeon_set_current_level(place[0]);
    (void)csb_v1_runtime_f0195_group_add_all_active_groups(p);
    save_to(save);
    ok = M11_GameView_QuickSave(&view);
    M11_GameView_Shutdown(&view);
    return ok;
}

/* The original leaves F0207's byte of a reaction event unset. */
static void unset_bytes(uint32_t now)
{
    static unsigned char used[DM1_EVENT_MAX_COUNT], row_used[MAX_ROWS];
    struct DM1_EventQueue_V1 *queue = &runtime()->timeline_queue;
    int i, k;
    memset(used, 0, sizeof(used));
    for (i = 0; i < row_count; ++i) {
        int tick, type, other, value, best = -1;
        if (row_used[i] || sscanf(rows[i], "unset %d %d %d %i", &tick, &type,
                                  &other, &value) != 4 ||
            (tick != (int)now && other != (int)now)) continue;
        for (k = 0; k < DM1_EVENT_MAX_COUNT; ++k)
            if (!used[k] && queue->events[k].type == type &&
                (queue->events[k].map_time & 0xffffffu) == now &&
                (best < 0 ||
                 queue->events[k].priority > queue->events[best].priority))
                best = k;
        if (best < 0) continue;
        used[best] = row_used[i] = 1;
        queue->events[best].c_effect = (uint8_t)value;
    }
}

static int same(const char *expected)
{
    const CSB_V1_RuntimeProfile *p = runtime();
    char actual[128];
    int i, n = snprintf(actual, sizeof(actual), "tick %u %08x %d %d %d %d",
                        p->game_time, p->csbwin_random_seed, p->current_level,
                        p->party_x, p->party_y, p->party_dir);
    for (i = 0; i < p->party_state.ChampionCount && i < 4; ++i)
        n += snprintf(actual + n, sizeof(actual) - (size_t)n, " %d/%d/%d",
                      (int)(int16_t)p->party_state.Champions[i].CurrentHealth,
                      (int)(int16_t)p->party_state.Champions[i].CurrentStamina,
                      (int)(int16_t)p->party_state.Champions[i].CurrentMana);
    if (!strcmp(actual, expected)) return 1;
    fprintf(stderr, "FAIL the original had %s\n          Firestaff has %s\n",
            expected, actual);
    return 0;
}

static void input(const char *row)
{
    static const struct { const char *name; M12_MenuInput input; } keys[] = {
        { "Up", M12_MENU_INPUT_UP }, { "Down", M12_MENU_INPUT_DOWN },
        { "Left", M12_MENU_INPUT_STRAFE_LEFT },
        { "Right", M12_MENU_INPUT_STRAFE_RIGHT },
        { "Insert", M12_MENU_INPUT_TURN_LEFT },
        { "Home", M12_MENU_INPUT_TURN_RIGHT },
        { "F1", M12_MENU_INPUT_CHAMPION_1_INVENTORY },
        { "F2", M12_MENU_INPUT_CHAMPION_2_INVENTORY },
        { "F3", M12_MENU_INPUT_CHAMPION_3_INVENTORY },
        { "F4", M12_MENU_INPUT_CHAMPION_4_INVENTORY } };
    char name[16];
    int x, y, button;
    size_t i;
    if (sscanf(row, "key %*d %15s", name) == 1) {
        for (i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
            if (!strcmp(keys[i].name, name))
                M11_GameView_HandleInput(&view, keys[i].input);
    } else if (sscanf(row, "click %*d %d %d %d", &x, &y, &button) == 3)
        click(x, y, button == 3 ? RIGHT : LEFT);
    else if (sscanf(row, "down %*d %d %d", &x, &y) == 2) {
        M11_GameView_HandlePointerMove(&view, x, y);
        M11_GameView_HandlePointerButton(&view, x, y, LEFT);
    } else if (sscanf(row, "up %*d %d %d", &x, &y) == 2) {
        M11_GameView_HandlePointerButtonRelease(&view, x, y, LEFT);
        M11_GameView_HandlePointerMove(&view, 300, 190);
    }
}

/* LOADSAVE.C F0435 starts the copy protection's event; it draws nothing. */
static void protection_event(void)
{
    struct DM1_EventQueue_V1 *queue = &runtime()->timeline_queue;
    struct DM1_Event_V1 event;
    int i;
    for (i = 0; i < DM1_EVENT_MAX_COUNT; ++i)
        if (queue->events[i].type == 22) return;
    memset(&event, 0, sizeof(event));
    event.map_time = ((uint32_t)runtime()->current_level << 24) |
        (runtime()->game_time + 3u);
    event.type = 22;
    event.priority = 2;
    dm1v1_event_add(queue, &event);
}

static int play_round(void)
{
    int i, ticks = 0;
    protection_event();
    for (i = 0; i < row_count; ++i) {
        unsigned int tick;
        if (sscanf(rows[i], "tick %u", &tick) != 1) {
            input(rows[i]);
            continue;
        }
        while (runtime()->game_time < tick) {
            unset_bytes(runtime()->game_time);
            if (!play_until(runtime()->game_time + 1)) return 0;
        }
        if (!ticks) runtime()->party_state.MagicalLightAmount = 200;
        if (!same(rows[i])) return 0;
        ++ticks;
    }
    if (ticks < 100) return 0;
    printf("PASS %d ticks as in the original\n", ticks);
    return 1;
}

int main(int argc, char **argv)
{
    char save[1024];
    FILE *file;
    int place[4], i, ok;
    if (argc < 4) return 1;
    if (!(file = fopen(argv[1], "rb"))) {
        printf("SKIP no original media\n");
        return 77;
    }
    fclose(file);
    if (M11_Render_Init(640, 400, 0) != M11_RENDER_OK) return 1;
    if (argc > 4) {
        for (i = 0; i < 4 && argc == 9; ++i) place[i] = atoi(argv[5 + i]);
        return !(make_save(argv[1], argv[2], argv[4]) &&
                 (argc < 9 || move_party(argv[1], argv[4], place)));
    }
    if (!(file = fopen(argv[3], "r"))) return 1;
    while (row_count < MAX_ROWS && fgets(rows[row_count], sizeof(rows[0]), file)) {
        rows[row_count][strcspn(rows[row_count], "\r\n")] = 0;
        if (rows[row_count][0] && rows[row_count][0] != '#') ++row_count;
    }
    fclose(file);
    file = NULL;
    snprintf(save, sizeof(save), "%s/csb-round-start.sav",
             getenv("HOME") ? getenv("HOME") : ".");
    ok = make_save(argv[1], argv[2], save) &&
        (sscanf(rows[0], "place %d %d %d %d", &place[0], &place[1], &place[2],
                &place[3]) != 4 || move_party(argv[1], save, place)) &&
        start(argv[1], save) && play_round();
    M11_GameView_Shutdown(&view);
    remove(save);
    return !ok;
}
