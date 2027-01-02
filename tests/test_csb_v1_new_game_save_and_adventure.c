/* Saving a new CSB game on Atari ST and Amiga, and taking its party to the
 * main dungeon.
 *
 * Without arguments: the empty save container for a synthetic dungeon.
 * <st|amiga> <media> <data root>: the whole route with the user's originals:
 * New Game, recruit, save, load, save again, "make new adventure" from the
 * launcher, play, save and load in the main dungeon. Input goes through the
 * same M11/M12 calls as a real click or key.
 * ReDMCSB LOADSAVE.C F0433/F0435; CEDTINCI.C F7090. */
#include "csb_v1_atari_save_decode_pc34_compat.h"
#include "csb_v1_boot.h"
#include "csb_v1_new_adventure_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "dm1_v1_save_path_pc34_compat.h"
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static M11_GameViewState view;
static M12_StartupMenuState menu;
static unsigned char frame[320 * 200];

#define CHECK(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\n", (message)); ++failures; } \
    else printf("PASS: %s\n", (message)); } while (0)

static void set_home(const char *directory)
{
#ifdef _WIN32
    _putenv_s("APPDATA", directory);
#else
    setenv("HOME", directory, 1);
    setenv("XDG_DATA_HOME", directory, 1);
#endif
}

/* Each platform refuses the other's saves (F0435), so a slot that holds the
 * other platform's game is left alone. */
static void save_slots(int amiga, const uint8_t *bytes, size_t size)
{
    static M11_GameViewState host;
    static CSB_V1_BootProfile profile;
    char common[M11_GAME_VIEW_PATH_CAPACITY], path[M11_GAME_VIEW_PATH_CAPACITY];
    FILE *file;

    set_home("csb-save-slots-home");
    memset(&host, 0, sizeof(host));
    memset(&profile, 0, sizeof(profile));
    host.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    snprintf(host.sourceId, sizeof(host.sourceId), "csb");
    host.csbBootProfile = &profile;
    profile.variant_id = amiga ? CSB_V1_VARIANT_AMIGA31_EN
                               : CSB_V1_VARIANT_ST21_EN;
    CHECK(M11_GameView_GetQuickSavePath(&host, common, sizeof(common)) &&
              strstr(common, "firestaff-csb-save.sav"),
          "an empty slot is used by either platform");
    if (!dm1_v1_save_prepare_parent_directory_pc34(common) ||
        !(file = fopen(common, "wb"))) { CHECK(0, "the slot opens"); return; }
    CHECK(fwrite(bytes, 1u, size, file) == size, "the slot is written");
    fclose(file);
    CHECK(M11_GameView_GetQuickSavePath(&host, path, sizeof(path)) &&
              strcmp(path, common) == 0, "a platform keeps its own save");
    profile.variant_id = amiga ? CSB_V1_VARIANT_ST21_EN
                               : CSB_V1_VARIANT_AMIGA31_EN;
    CHECK(M11_GameView_GetQuickSavePath(&host, path, sizeof(path)) &&
              strstr(path, amiga ? "firestaff-csb-save-atari-st.sav"
                                 : "firestaff-csb-save-amiga.sav"),
          "the other platform gets a slot of its own");
    remove(common);
}

static void container(int amiga)
{
    enum { HEADER = 44, SIZE = HEADER + 16 + 2 + 2 };
    uint8_t source[SIZE] = { 0 }, *bytes = NULL, *copy = NULL;
    CSB_V1_DungeonData dungeon;
    CSB_V1_AtariSaveInfo info;
    size_t size = 0u, copy_size = 0u;

    memset(&dungeon, 0, sizeof(dungeon));
    source[1] = 1u;            /* Ornament seed. */
    source[3] = 1u;            /* One raw map byte. */
    source[4] = 1u;            /* One map. */
    source[HEADER + 18] = 0x20u;
    CHECK(csb_v1_dungeon_normalize_big_endian_save_pc34_compat(source, SIZE) &&
              csb_v1_dungeon_load_source_bytes(&dungeon, source, SIZE) == 0,
          "synthetic one-map dungeon loads");
    CHECK(csb_v1_atari_save_create_pc34_compat(&dungeon, amiga, 12u, 60u, 110u,
              0x12345678u, &bytes, &size) == CSB_V1_ATARI_SAVE_OK && bytes,
          "empty native save is built");
    if (!bytes) { csb_v1_dungeon_free(&dungeon); return; }
    CHECK(csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) ==
              CSB_V1_ATARI_SAVE_OK && info.champion_count == 0 &&
              info.platform == (amiga ? 3u : 1u) && info.dungeon_id == 12u &&
              info.item16_capacity == 60 && info.timer_capacity == 110 &&
              info.character_data_bytes == (amiga ? 1408u : 3328u) &&
              (info.portrait_data_bytes != 0u) == (amiga != 0) &&
              info.dungeon_size == SIZE + 2u,
          "the decoder accepts it with its platform, capacities and dungeon");
    {
        /* F0234: of two events of one kind at the same time the one with the
         * higher priority comes first on both platforms, wherever they lie in
         * the array. Only I34E and I34M (MEDIA707) let a lower address win. */
        static struct DM1_EventQueue_V1 queue;
        struct DM1_Event_V1 event;
        int low, high;
        memset(&queue, 0, sizeof(queue));
        CHECK(csb_v1_atari_save_decode_timeline_pc34_compat(
                  bytes, size, &queue) == CSB_V1_ATARI_SAVE_OK,
              "the timeline of the save is read");
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
        event.map_time = 100u;
        event.priority = 10u;
        low = dm1v1_event_add(&queue, &event);
        event.priority = 200u;
        high = dm1v1_event_add(&queue, &event);
        event.priority = 10u;
        CHECK(low >= 0 && high > low && dm1v1_event_delete(&queue, low) &&
                  dm1v1_event_add(&queue, &event) == low &&
                  queue.timeline[0] == (uint16_t)high,
              "simultaneous events go by priority");
    }
    CHECK(csb_v1_atari_save_create_pc34_compat(&dungeon, amiga, 13u, 60u, 110u,
              7u, &copy, &copy_size) == CSB_V1_ATARI_SAVE_OK && copy &&
              csb_v1_atari_save_adopt_identity_pc34_compat(
                  copy, copy_size, bytes, size) == CSB_V1_ATARI_SAVE_OK &&
              csb_v1_atari_save_decode_pc34_compat(copy, copy_size, &info) ==
                  CSB_V1_ATARI_SAVE_OK && info.dungeon_id == 13u,
          "a new adventure keeps a valid save after taking the old identity");
    save_slots(amiga, bytes, size);
    bytes[size - 3u] ^= 1u;
    csb_v1_dungeon_free(&dungeon);
    CHECK(csb_v1_atari_save_load_dungeon_pc34_compat(
              bytes, size, &dungeon, &info) != CSB_V1_ATARI_SAVE_OK,
          "a damaged dungeon is refused");
    free(copy);
    free(bytes);
    csb_v1_dungeon_free(&dungeon);
}

static CSB_V1_RuntimeProfile *runtime(void)
{
    return &((CSB_V1_BootProfile *)view.csbBootProfile)->runtime;
}

static void idle(int count)
{
    while (count-- > 0) {
        M11_GameView_AdvanceIdleTick(&view);
        M11_GameView_Draw(&view, frame, 320, 200);
    }
}

static void play(int ticks)
{
    while (ticks-- > 0) {
        int vblank;
        for (vblank = 0; vblank < 9; ++vblank) {
            M11_GameView_AdvanceCsbNativeGameplayVBlankMs(&view, 20);
            M11_GameView_PollDm1SourceHoldClock(&view);
            M11_GameView_AdvanceFoodClockMs(&view, 20);
        }
        idle(1);
    }
}

static void click(int x, int y)
{
    M11_GameView_HandlePointerButton(&view, x, y, 2);
    play(1);
    M11_GameView_HandlePointerButtonRelease(&view, x, y, 2);
    play(1);
}

/* F0351 and F0345 replace C040 while the eye or the mouth of a candidate is
 * held, and F0347 draws it again. 1 when the panel changed and came back. */
static int panel_while_held(int x, int y)
{
    static unsigned char before[320 * 200], held[320 * 200];
    int row, changed = 0, back = 1;
    M11_GameView_Draw(&view, before, 320, 200);
    M11_GameView_HandlePointerButton(&view, x, y, 2);
    play(3);
    memcpy(held, frame, sizeof(held));
    M11_GameView_HandlePointerButtonRelease(&view, x, y, 2);
    play(3);
    for (row = 85; row < 158; ++row) {
        changed |= memcmp(before + row * 320 + 80, held + row * 320 + 80, 144) != 0;
        back &= memcmp(before + row * 320 + 80, frame + row * 320 + 80, 144) == 0;
    }
    return changed && back && view.candidateMirrorPanelActive;
}

static void click_icon(int champion)
{
    const int icon = (runtime()->party_state.Champions[champion].Cell + 4 -
                      runtime()->party_state.PartyDirection) & 3;
    click(icon == 0 || icon == 3 ? 290 : 310, icon < 2 ? 7 : 22);
}

/* C125..C128: two clicks swap two champions, but BASE.C F0071 and IO.C F0703
 * put the icon back when the pointer leaves the four icons, and CHAMPION.C
 * F0285 does not find a dead champion. */
static void check_champion_icons(void)
{
    const int first = runtime()->party_state.Champions[0].Cell;
    const int second = runtime()->party_state.Champions[1].Cell;
    const unsigned int health = runtime()->party_state.Champions[1].CurrentHealth;
    click_icon(0);
    M11_GameView_HandlePointerMove(&view, 100, 100);
    click_icon(1);
    M11_GameView_HandlePointerMove(&view, 100, 100);
    CHECK(runtime()->party_state.Champions[0].Cell == first &&
          runtime()->party_state.Champions[1].Cell == second,
          "a champion icon goes back when the pointer leaves the icons");
    click_icon(0);
    click_icon(1);
    CHECK(runtime()->party_state.Champions[0].Cell == second &&
          runtime()->party_state.Champions[1].Cell == first,
          "two clicks swap two champions");
    runtime()->party_state.Champions[1].CurrentHealth = 0;
    click_icon(1);
    CHECK(!view.csbAtariStHeldChampionIconOrdinal &&
          !view.csbAmigaHeldChampionIconOrdinal,
          "a dead champion's icon is not picked up");
    runtime()->party_state.Champions[1].CurrentHealth = (uint16_t)health;
}

/* F0040 and F0644 clear only five columns under each figure, so C016 shows
 * in the column behind the last one. */
static void check_damage_number(void)
{
    const M11_AssetSlot *burst;
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
    play(1);
    runtime()->champion_display_damage[0] = 262;
    M11_GameView_Draw(&view, frame, 320, 200);
    burst = M11_AssetLoader_Load(&view.assetLoader, 16u);
    CHECK(burst && burst->width == 32 && frame[14 * 320 + 27] == 8 &&
          frame[17 * 320 + 32] == burst->pixels[17 * 32 + 25] &&
          frame[17 * 320 + 32] != 8,
          "the red behind a damage number is five columns wide");
    runtime()->champion_display_damage[0] = 0;
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_CHAMPION_1_INVENTORY);
    play(1);
}

/* The G0450 of the Atari ST 2.1 and Amiga programs wakes the party from the
 * view only, with either button. */
static void check_right_click_while_asleep(void)
{
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_REST_TOGGLE);
    play(2);
    CHECK(view.resting, "the party sleeps");
    (void)M11_GameView_HandlePointerButton(&view, 30, 20,
                                           DM1_V1_MOUSE_MASK_RIGHT_PC34);
    play(1);
    CHECK(view.resting, "a right click on a champion's box wakes nobody");
    (void)M11_GameView_HandlePointerButton(&view, 100, 100,
                                           DM1_V1_MOUSE_MASK_RIGHT_PC34);
    play(2);
    CHECK(!view.resting, "a right click in the view wakes the party");
}

static void key(M12_MenuInput input)
{
    M11_GameView_HandleInput(&view, input);
    play(4);
}

static int select_entry(const char *path)
{
    int i;
    for (i = 0; i < menu.saveBrowser.entryCount; ++i)
        if (!strcmp(menu.saveBrowser.entries[i].fullPath, path)) {
            menu.saveBrowser.selectedIndex = i;
            return 1;
        }
    return 0;
}

static void place(int level, int x, int y, int direction)
{
    CSB_V1_RuntimeProfile *p = runtime();
    (void)csb_v1_runtime_f0194_remove_all_active_groups_pc34(p);
    p->current_level = level;
    p->party_x = p->party_state.PartyMapX = x;
    p->party_y = p->party_state.PartyMapY = y;
    p->party_dir = p->party_state.PartyDirection = direction;
    csb_v1_dungeon_set_current_level(level);
    (void)csb_v1_runtime_f0195_group_add_all_active_groups(p);
}

/* Controls in the loaded main dungeon. The party is put beside the Corbum
 * alcove at map 1 (24,16); everything else goes through real input calls. */
static void controls(void)
{
    static const M12_MenuInput burst[2] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_DOWN };
    CSB_V1_RuntimeProfile *p = runtime();
    CSB_V1_DungeonData *dungeon = p->dungeon_handle;
    uint8_t *square;
    int i, direction;
    uint16_t held;

    p->party_state.Champions[0].CurrentMana = 100;
    p->party_state.Champions[0].MaximumMana = 100;
    click(242, 57);
    CHECK(p->party_state.Champions[0].SymbolStep == 1,
          "the first rune click after loading enters a rune");

    /* Keys faster than the movement cooldown fill F0361's queue. */
    for (direction = 0; direction < 4 &&
             p->input_command_queue.count < 2u; ++direction) {
        /* A blocked step discards the queue, so find an open side. */
        place(4, 22, 18, direction);
        play(3);
        for (i = 0; i < 12; ++i) M11_GameView_HandleInput(&view, burst[i & 1]);
    }
    CHECK(p->input_command_queue.count > 1u, "quick keys are queued");
    play(80);
    CHECK(p->input_command_queue.count == 0u, "the queue runs without new keys");
    direction = p->party_dir;
    key(M12_MENU_INPUT_TURN_LEFT);
    CHECK(p->party_dir == ((direction + 3) & 3), "the party still turns");

    square = (uint8_t *)dungeon->raw_data + dungeon->level_offsets[1] +
        24 * dungeon->level_heights[1] + 15;
    *square &= (uint8_t)~8u;  /* Close the pit; the game's switch does this. */
    place(1, 24, 15, 2);
    play(3);
    click(112, 114);  /* The piece lies at the bottom of the alcove. */
    held = M11_GameView_GetV1LeaderHandThing(&view);
    if (((held >> 10) & 15u) != 10u)
        fprintf(stderr, "at %d (%d,%d) facing %d, square %02x, hand %04x\n",
                p->current_level, p->party_x, p->party_y, p->party_dir,
                csb_v1_dungeon_get_raw_square(dungeon, 1, 24, 15), held);
    CHECK(((held >> 10) & 15u) == 10u, "a Corbum is taken from its alcove");
    click(112, 90);
    CHECK(M11_GameView_GetV1LeaderHandThing(&view) == 0xffffu,
          "and put back into the alcove");
}

static void main_adventure(const char *save, const char *root)
{
    CSB_V1_AtariSaveInfo info;
    char champion[sizeof(runtime()->party_state.Champions[0].Name)];
    int x, y, direction;
    uint32_t time;
    memset(&info, 0, sizeof(info));
    memcpy(champion, runtime()->party_state.Champions[0].Name, sizeof(champion));
    M11_GameView_Shutdown(&view);

    CHECK(csb_v1_new_adventure_source_ready_pc34(save),
          "the prison save can start the main adventure");
    M12_StartupMenu_InitWithDataDir(&menu, root, NULL);
    menu.settings.languageIndex = 0;
    menu.languageExplicit = 1;
    CHECK(M12_StartupMenu_OpenSaveBrowser(&menu) == 0 && select_entry(save),
          "the launcher lists the prison save");
    CHECK(strstr(M12_StartupMenu_SaveBrowserFooterText(&menu),
                 "ACTION STARTS MAIN ADVENTURE") != NULL,
          "the save list offers the main adventure");
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACTION);
    CHECK(menu.view == M12_MENU_VIEW_MESSAGE && !menu.launchRequested &&
              menu.csbNewAdventureConfirmActive, "the launcher asks first");
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_BACK);
    CHECK(menu.view == M12_MENU_VIEW_SAVE_BROWSER && !menu.launchRequested &&
              !menu.csbNewAdventureConfirmActive, "Back cancels");
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACTION);
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    CHECK(menu.launchRequested && menu.quickResumeLaunchRequested &&
              strcmp(menu.quickResumeSavePath, save) != 0,
          "Enter makes a new save and launches it");
    if (!menu.launchRequested) {
        fprintf(stderr, "menu: %s / %s / %s\n", menu.messageLine1,
                menu.messageLine2, menu.messageLine3);
        return;
    }
    CHECK(csb_v1_new_adventure_source_ready_pc34(save),
          "the prison save is untouched");

    memset(&view, 0, sizeof(view));
    M11_GameView_Init(&view);
    if (!M11_GameView_OpenSelectedMenuEntry(&view, &menu)) {
        CHECK(0, "the main adventure starts");
        return;
    }
    play(3);
    CHECK(runtime()->level_count == 11 && runtime()->current_level == 4 &&
              runtime()->party_x == 22 && runtime()->party_y == 18 &&
              runtime()->party_state.ChampionCount == 2 &&
              !strcmp(runtime()->party_state.Champions[0].Name, champion),
          "the party stands at the start of the main dungeon");
    key(M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_GameView_QuickSave(&view), "the main adventure can be saved");
    x = runtime()->party_x; y = runtime()->party_y;
    direction = runtime()->party_dir; time = runtime()->game_time;
    key(M12_MENU_INPUT_TURN_LEFT);
    CHECK(M11_GameView_QuickLoad(&view) && runtime()->party_x == x &&
              runtime()->party_y == y && runtime()->party_dir == direction &&
              runtime()->game_time == time && runtime()->level_count == 11,
          "the main adventure can be loaded");
    controls();
}

static int original(const char *platform, const char *media, const char *root)
{
    M11_GameLaunchSpec spec;
    char save[1024];
    FILE *file = fopen(media, "rb");
    uint32_t seed;
    int i, x, y, direction;
    if (!file) return 77;
    fclose(file);
    memset(&spec, 0, sizeof(spec));
    spec.title = "CSB";
    spec.gameId = spec.sourceId = "csb";
    spec.dataDir = media;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_Render_Init(640, 400, 0);
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        CHECK(0, "New Game starts");
        return 1;
    }
    idle(3000);
    if (platform[0] == 'a') { click(100, 100); idle(3000); }
    click(250, 50);
    idle(600);
    play(20);
    /* MOVESENS.C F0266 calls F0228 for a step, champions or not. */
    seed = runtime()->csbwin_random_seed;
    play(4);
    CHECK(runtime()->csbwin_random_seed == seed,
          "a party that stands still uses no random number");
    y = runtime()->party_y;
    key(M12_MENU_INPUT_UP);
    CHECK(runtime()->party_y != y &&
              runtime()->csbwin_random_seed ==
                  (uint32_t)(seed * 0xBB40E62Du + 11u),
          "a step without champions uses one random number");
    for (i = 1; i < 8; ++i) key(M12_MENU_INPUT_UP);
    key(M12_MENU_INPUT_STRAFE_LEFT);
    key(M12_MENU_INPUT_TURN_RIGHT);
    key(M12_MENU_INPUT_TURN_RIGHT);
    click(112, 82);
    CHECK(panel_while_held(20, 54), "a candidate's eye shows the statistics");
    CHECK(panel_while_held(65, 54), "a candidate's mouth shows food and water");
    click(130, 130);
    CHECK(runtime()->party_state.ChampionCount == 1, "a champion is recruited");
    if (failures) return 1;
    if (!M11_GameView_GetQuickSavePath(&view, save, sizeof(save))) return 1;
    remove(save);
    CHECK(M11_GameView_QuickSave(&view), "a new game can be saved");
    x = runtime()->party_x; y = runtime()->party_y;
    direction = runtime()->party_dir;
    for (i = 0; i < 4; ++i)
        key(i & 1 ? M12_MENU_INPUT_TURN_RIGHT : M12_MENU_INPUT_UP);
    CHECK(M11_GameView_QuickLoad(&view) && runtime()->party_x == x &&
              runtime()->party_y == y && runtime()->party_dir == direction &&
              runtime()->party_state.ChampionCount == 1,
          "the saved new game can be loaded");
    /* MOVESENS.C F0275: behind the mirror in wall (0,8) of MINI.DAT a second
     * sensor closes the door at (1,14) as soon as the click has added the
     * candidate. The party is placed there; the click is real. */
    runtime()->party_x = 1; runtime()->party_y = 8; runtime()->party_dir = 3;
    play(4);
    CHECK((csb_v1_dungeon_get_raw_square(
               runtime()->dungeon_handle, 0, 1, 14) & 7) == 0,
          "the prison door starts open");
    /* DUNVIEW.C F0107 gives the click the rectangle of the whole mirror,
     * 80..143 by 62..104 (Amiga 88..135), not only the portrait in it. */
    click(76, 82);
    CHECK(runtime()->party_state.ChampionCount == 1,
          "the wall beside the mirror is not the mirror");
    click(90, 82);
    CHECK(runtime()->party_state.ChampionCount == 2,
          "the frame of the second mirror opens it");
    click(130, 130);
    play(20);
    CHECK((csb_v1_dungeon_get_raw_square(
               runtime()->dungeon_handle, 0, 1, 14) & 7) == 4,
          "taking the champion closes the prison door");
    check_champion_icons();
    check_damage_number();
    check_right_click_while_asleep();
    CHECK(M11_GameView_QuickSave(&view), "the loaded game can be saved again");
    main_adventure(save, root);
    M11_GameView_Shutdown(&view);
    return failures ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc == 4) return original(argv[1], argv[2], argv[3]);
    container(0);
    container(1);
    return failures ? 1 : 0;
}
