/* Plays DM2 (DOS English, Macintosh, Amiga or FM Towns; the media in
 * FIRESTAFF_DM2_DOS_ROOT decides) from New Game with the pointer and the movement keys
 * only: a champion is recruited, the ladder climbed, the key found and used,
 * the door opened and the party walks through the forest to the village shop,
 * where a torch is bought for a coin and sold again. Creatures in the way are
 * fought with SLASH from the hand's command list.
 * Every drawn frame has to be accepted for presentation. */
#include "dm1_v1_input_command_queue_pc34_compat.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_think_creature_pc34_compat.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_modern_tap.h"
#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NORTH, EAST, SOUTH, WEST };
enum { NOTHING = 0xffff };

static M11_GameViewState view;
static unsigned char frame[M11_FB_WIDTH * M11_FB_HEIGHT];
static int failed, blows;

#define EXPECT(c) do { if (!(c) && !failed) { failed = 1; \
    report(__LINE__, #c); } } while (0)

static void pose(int *map, int *x, int *y, int *dir)
{
    int unused[4];
    (void)dm2_v1_runtime_get_party_pose(map ? map : &unused[0],
        x ? x : &unused[1], y ? y : &unused[2], dir ? dir : &unused[3]);
}

static void report(int line, const char *what)
{
    int map = -1, x = -1, y = -1, dir = -1;
    pose(&map, &x, &y, &dir);
    printf("FAIL line %d: %s (map %d, %d,%d facing %d)\n", line, what, map,
           x, y, dir);
}

static void draw(void)
{
    M11_GameView_Draw(&view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
    EXPECT(view.dm2LastRuntimeFrameAccepted);
}

static void ticks(int count)
{
    while (count-- > 0) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        if (count % 8 == 0) draw();
    }
}

static void press(M12_MenuInput input)
{
    (void)M11_GameView_HandleInput(&view, input);
    ticks(4);
}

static void click(int x, int y)
{
    draw();
    (void)M11_GameView_HandlePointerMove(&view, x, y);
    (void)M11_GameView_HandlePointerButton(&view, x, y,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34);
    ticks(1);
    (void)M11_GameView_HandlePointerButtonRelease(
        &view, x, y, DM1_V1_MOUSE_MASK_LEFT_PC34);
    ticks(1);
}

static void face(int wanted)
{
    for (int turn = 0; turn < 6; ++turn) {
        int dir = 0;
        pose(NULL, NULL, NULL, &dir);
        if (dir == wanted) return;
        press(((wanted - dir) & 3) == 3 ? M12_MENU_INPUT_TURN_LEFT
                                        : M12_MENU_INPUT_TURN_RIGHT);
    }
}

static int open_tile(const DM2_V1_DungeonData *dungeon, int map, int x, int y)
{
    int raw;
    if (x < 0 || y < 0 || x >= 64 || y >= 64 ||
        x >= dungeon->level_widths[map] || y >= dungeon->level_heights[map])
        return 0;
    raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
    switch (raw >> 5) {
    case 1: case 5: return 1;
    case 2: return (raw & 8) == 0;
    case 4: return (raw & 7) <= 1 || (raw & 7) == 5;
    case 6: return (raw & 4) != 0;
    default: return 0;
    }
}

static int creature_at(int x, int y)
{
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    int map = 0;
    int16_t record;
    pose(&map, NULL, NULL, NULL);
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                      &loader)) return 0;
    record = dm2_v1_get_creature_at(pools, dungeon, map, x, y);
    return record != (int16_t)0xffff && record != (int16_t)0xfffe;
}

/* The dagger's first command, until nothing stands there any more. */
static void fight(int side)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int x = 0, y = 0;
    pose(NULL, &x, &y, NULL);
    face(side);
    for (int blow = 0; blow < 200 && creature_at(x + dx[side], y + dy[side]);
         ++blow) {
        click(236, 48);
        click(260, 55);
        ticks(3);
        ++blows;
    }
}

/* Walks the shortest way, one key press at a time. A tile that stays taken
 * is walked around. Returns 1 at the goal or when the map changes. */
static int walk(int goal_x, int goal_y)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    static const M12_MenuInput keys[4] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT};
    static int distance[64][64], queue[4096];
    char taken[64][64];
    int misses = 0;
    memset(taken, 0, sizeof(taken));
    for (int step = 0; step < 400; ++step) {
        const DM2_V1_DungeonData *dungeon;
        const DM2_V1_RecordPoolSet *pools;
        const DM2_V1_AssetLoader *loader;
        int map = 0, x = 0, y = 0, dir = 0, side, head = 0, tail = 0;
        int new_map = 0, new_x = 0, new_y = 0;
        if (failed || !dm2_v1_runtime_live_missile_selector_context(
                          &dungeon, &pools, &loader))
            return 0;
        pose(&map, &x, &y, &dir);
        if (x == goal_x && y == goal_y) return 1;
        memset(distance, -1, sizeof(distance));
        distance[goal_x][goal_y] = 0;
        queue[tail++] = goal_x * 64 + goal_y;
        while (head < tail) {
            const int at = queue[head++], ax = at / 64, ay = at % 64;
            for (side = 0; side < 4; ++side) {
                const int bx = ax + dx[side], by = ay + dy[side];
                if (bx < 0 || by < 0 || bx > 63 || by > 63 ||
                    distance[bx][by] >= 0 || taken[bx][by] ||
                    (!open_tile(dungeon, map, bx, by) &&
                     !(bx == x && by == y)))
                    continue;
                distance[bx][by] = distance[ax][ay] + 1;
                queue[tail++] = bx * 64 + by;
            }
        }
        if (distance[x][y] < 0) return 0;
        for (side = 0; side < 4; ++side) {
            const int bx = x + dx[side], by = y + dy[side];
            if (bx >= 0 && by >= 0 && bx < 64 && by < 64 &&
                distance[bx][by] == distance[x][y] - 1)
                break;
        }
        if (side == 4) return 0;
        press(keys[(side - dir) & 3]);
        pose(&new_map, &new_x, &new_y, NULL);
        if (new_map != map) return 1;
        if (new_x != x || new_y != y) {
            misses = 0;
        } else {
            if (creature_at(x + dx[side], y + dy[side])) fight(side);
            if (++misses == 3) taken[x + dx[side]][y + dy[side]] = 1;
            if (misses > 12) return 0;
            ticks(8);
        }
    }
    return 0;
}

static int at(int map, int x, int y)
{
    int m = -1, px = -1, py = -1;
    pose(&m, &px, &py, NULL);
    return m == map && px == x && py == y;
}

/* A step can still be waiting for the party's movement timer. */
static void north_to(int wanted)
{
    for (int step = 0; step < 16; ++step) {
        int map = 0;
        pose(&map, NULL, NULL, NULL);
        if (map == wanted) return;
        press(M12_MENU_INPUT_UP);
        {
            int now = 0, x = 0, y = 0;
            pose(&now, &x, &y, NULL);
            if (now != wanted && creature_at(x, y - 1)) fight(NORTH);
        }
    }
    EXPECT(!"the next map");
}

/* The kind of thing in the hand: 5 weapon, 9 container, 10 misc, -1 none. */
static int held(void)
{
    const uint16_t item = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
    return item == NOTHING ? -1 : (int)((item >> 10) & 15u);
}

/* 0 is the hand drawn on the left of the name box, 1 the other one;
 * 0 for an empty hand. */
static int hand_item(int hand)
{
    return (int)dm2_v1_runtime_get_champion_inventory_object(0,
                                                             (uint8_t)hand);
}

static int water(void)
{
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    return dm2_v1_runtime_get_source_hero_state(0, &hero) ? hero.water : -1;
}

static int mana(void)
{
    DM2_V1_RuntimeSourceHeroStateReceipt hero;
    return dm2_v1_runtime_get_source_hero_state(0, &hero) ? hero.cur_mp : -1;
}

/* The other kinds have four runes. The third (rectangle 103 of the
 * interface) costs one point, besides the one for opening the map. */
static void magic_map_rune(void)
{
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const uint32_t item = dm2_v1_runtime_get_champion_inventory_object(0, 1);
    uint8_t *map = NULL;
    const int before = mana();
    if (dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                     &loader) && pools)
        map = dm2_v1_record_pool_address_mut(
            (DM2_V1_RecordPoolSet *)(uintptr_t)pools, (int16_t)item);
    EXPECT(map != NULL);
    if (!map) return;
    map[5] &= 0x1f;
    click(251, 40);
    EXPECT(mana() == before - 1);
    click(268, 118);
    EXPECT(mana() == before - 2);
    click(311, 44);
    map[5] |= 0x60;
}

/* An open magic map takes a point of mana at once and another every 25 ticks
 * (SKULLWIN c_gui_draw.cpp:5233-5276, 5670-5690); a closed one takes none. */
static void magic_map(void)
{
    const int before = mana();
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    click(185, 65);
    EXPECT(held() == 9);
    click(70, 104);
    EXPECT(held() == -1);
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    EXPECT(before > 5);
    EXPECT(mana() == before);
    click(251, 40);
    EXPECT(mana() == before - 1);
    ticks(26);
    EXPECT(mana() == before - 2);
    ticks(25);
    EXPECT(mana() == before - 3);
    /* The map from the start of the game is the plain kind (3), without
     * runes (SkWinCore.cpp, DRAW_MAJIC_MAP): a click there costs nothing. */
    click(268, 118);
    EXPECT(mana() == before - 3);
    click(311, 44);
    ticks(26);
    EXPECT(mana() >= before - 3);
    magic_map_rune();
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    click(70, 104);
    EXPECT(held() == 9);
    click(185, 65);
    EXPECT(held() == -1);
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
}

/* A clicked button looks pressed for 4 or 6 sixtieths of a second and nothing
 * else on the screen changes (SKULLWIN c_input.cpp:26-36, table1d3efd). */
static void pressed_button(int x, int y, int left, int top, int right, int bottom,
                           int lasts)
{
    static unsigned char before[sizeof(frame)], after[sizeof(frame)];
    int changed = 0, outside = 0;
    draw();
    /* what an earlier click left */
    (void)M11_GameView_ShowDm2PressedControl(&view, frame, 500);
    M11_GameView_HideDm2PressedControl(frame);
    EXPECT(!M11_GameView_ShowDm2PressedControl(&view, frame, 1000));
    memcpy(before, frame, sizeof(frame));
    click(x, y);
    draw();
    memcpy(after, frame, sizeof(frame));
    EXPECT(M11_GameView_ShowDm2PressedControl(&view, frame, 2000));
    for (int i = 0; i < (int)sizeof(frame); ++i) {
        const int px = i % M11_FB_WIDTH, py = i / M11_FB_WIDTH;
        if (px >= left && px < right && py >= top && py < bottom)
            changed += frame[i] != before[i];
        else if (px >= 224 && py >= 40)
            outside += frame[i] != before[i];
    }
    EXPECT(changed > 10);
    EXPECT(outside == 0);
    M11_GameView_HideDm2PressedControl(frame);
    EXPECT(!memcmp(after, frame, sizeof(frame)));
    EXPECT(!M11_GameView_Dm2PressedControlDone(2000 + (uint64_t)lasts));
    EXPECT(M11_GameView_Dm2PressedControlDone(2002 + (uint64_t)lasts));
    EXPECT(!M11_GameView_ShowDm2PressedControl(&view, frame, 2002 + (uint64_t)lasts));
    EXPECT(!memcmp(after, frame, sizeof(frame)));
}

static void pressed_buttons(void)
{
    pressed_button(243, 140, 228, 128, 260, 152, 66);   /* turn left */
    pressed_button(307, 140, 290, 128, 320, 152, 66);   /* turn right */
    pressed_button(229, 40, 224, 40, 276, 64, 99);      /* a hand */
    pressed_button(311, 44, 300, 40, 320, 52, 99);      /* its close box */
    ticks(1);
    pressed_button(238, 73, 224, 60, 262, 84, 99);      /* the spell bubble */
    pressed_button(252, 81, 244, 72, 262, 92, 99);      /* the second rune */
    while (view.spellPanelOpen) click(311, 44);
}

/* PERFORM_MOVE (SKULLWIN c_move.cpp:264-300) waits half the walk delay before
 * the party leaves its square, and a step that comes too early is kept
 * (c_input.cpp:908). An unladen party walks one square every other tick. */
static void step_timing(void)
{
    int map, x, y, dir, now_y, other;
    EXPECT(dm2_v1_runtime_get_party_pose(&map, &x, &y, &dir));
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
    for (int tick = 0; tick < 4; ++tick) {
        EXPECT(dm2_v1_runtime_get_party_pose(&map, &x, &now_y, &other));
        EXPECT(now_y == y - (tick + 1) / 2);
        ticks(1);
    }
    EXPECT(dm2_v1_runtime_get_party_pose(&map, &x, &now_y, &other));
    EXPECT(now_y == y - 2);
}

static void play(void)
{
    /* The hall of champions: the ladder behind the party leads out. */
    EXPECT(at(0, 1, 8));
    face(SOUTH);
    click(112, 90);
    EXPECT(at(22, 3, 8));

    /* Torham wears and carries what he had in his cell. */
    EXPECT(hand_item(0) != 0);
    EXPECT(hand_item(1) == 0);
    {
        DM2_V1_RuntimeSourceHeroStateReceipt hero;
        EXPECT(dm2_v1_runtime_get_source_hero_state(0, &hero));
        EXPECT(hero.party_position == SOUTH);
        face(EAST);
        EXPECT(dm2_v1_runtime_get_source_hero_state(0, &hero));
        EXPECT(hero.party_position == EAST);
        EXPECT(hero.absolute_direction == EAST);
    }

    /* A sip from Torham's waterskin, given to the mouth on the open sheet with
     * no command list open (SKULLWIN c_hero.cpp:3053
     * DM2_PLAYER_CONSUME_OBJECT takes the hero from v1e0976). */
    {
        const int thirst = water();
        press(M12_MENU_INPUT_INVENTORY_TOGGLE);
        click(75, 80);
        EXPECT(held() != -1);
        click(64, 64);
        EXPECT(water() > thirst);
        click(75, 80);
        EXPECT(held() == -1);
        press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    }

    /* The money box and the key lie on the floor in front of 1,6. */
    EXPECT(walk(1, 7));
    face(NORTH);
    click(112, 135);
    click(190, 105);
    ticks(10);
    EXPECT(at(22, 1, 6));
    face(NORTH);
    click(112, 100);
    click(40, 160);
    EXPECT(held() == -1);
    for (int thing = 0; thing < 4; ++thing) {
        click(112, 125);
        EXPECT(held() == (thing == 2 ? 10 : 9));
        click(60, 20);
        EXPECT(held() == -1);
    }

    magic_map();
    pressed_buttons();

    /* The key opens the lock, the button behind it the door. */
    EXPECT(walk(3, 5));
    face(EAST);
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    click(210, 67);
    EXPECT(held() == 10);
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    click(112, 95);
    EXPECT(held() == -1);
    ticks(25);
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    click(90, 84);
    EXPECT(held() == 9);
    click(70, 104);
    EXPECT(held() == -1);
    press(M12_MENU_INPUT_INVENTORY_TOGGLE);
    face(NORTH);
    press(M12_MENU_INPUT_UP);
    EXPECT(at(22, 3, 5));
    click(172, 91);
    ticks(15);
    north_to(16);
    EXPECT(at(16, 15, 11)); /* the gate's other side */
    ticks(10);
    EXPECT(walk(15, 10));

    /* Through the forest to the village. */
    ticks(10);
    EXPECT(walk(8, 6));
    face(NORTH);
    ticks(5);
    step_timing();
    EXPECT(walk(8, 1));
    face(NORTH);
    north_to(18);
    EXPECT(walk(3, 3));
    face(SOUTH);
    ticks(5);
    EXPECT(at(18, 3, 3));

    /* Pay one copper coin; the merchant lays the torch down and turns the
     * table (rotation type 0 is a relative turn, c_creature.cpp:2407). */
    click(262, 48);
    click(302, 108);
    EXPECT(held() == 10);
    click(110, 105);
    EXPECT(held() == -1);
    ticks(160);
    click(134, 109);
    EXPECT(held() == 5);

    /* The other table is for selling. */
    EXPECT(walk(5, 3));
    face(SOUTH);
    ticks(3);
    click(110, 105);
    EXPECT(held() == -1);
    ticks(120);
    click(112, 109);
    EXPECT(held() == 10);
}

/* The gate between map 15 at (6,1) and map 14 at (25,1), whose walk goes west.
 * A step forward goes through at once, and so do a turn on the gate and a
 * sidestep onto it (SKULLWIN/c_move.cpp:561-577; SKWINSPX/src/v4
 * skgame.cpp:424-432). The party is put beside the gate, not walked there. */
static void cross_gate(void)
{
    int map = -1, x = -1, y = -1, dir = -1;
    dm2_v1_runtime_set_position(15, 6, 2, NORTH);
    ticks(40);
    press(M12_MENU_INPUT_UP);
    ticks(12);
    pose(&map, &x, &y, &dir);
    EXPECT(map == 14 && x == 25 && y == 1 && dir == WEST);
    if (failed) return;
    ticks(20);
    press(M12_MENU_INPUT_TURN_LEFT);
    pose(&map, &x, &y, &dir);
    EXPECT(map == 15 && x == 6 && y == 1);
    if (failed) return;
    dm2_v1_runtime_set_position(15, 6, 2, WEST);
    ticks(40);
    press(M12_MENU_INPUT_STRAFE_RIGHT);
    pose(&map, &x, &y, &dir);
    EXPECT(map == 14 && x == 25 && y == 1 && dir == WEST);
}

/* The lever that takes a champion out of a cell goes down for a moment
 * (SKULLWIN/c_gui_draw.cpp:414). The party is put in front of the cell. */
static void cell_lever(void)
{
    const int champions = dm2_v1_runtime_get_champion_count();
    if (champions >= 4) return;
    dm2_v1_runtime_set_position(0, 4, 3, NORTH);
    ticks(8);
    if (held() >= 0) click(40, 160);   /* a full hand opens no cell */
    EXPECT(held() < 0);
    click(111, 78);
    EXPECT(dm2_v1_runtime_get_champion_count() == champions + 1);
    EXPECT(view.inventoryPanelActive);
    if (failed) return;
    ticks(3);
    pressed_button(175, 125, 110, 90, 224, 176, 99);
    EXPECT(!view.inventoryPanelActive);
}

static int things_at(int map, int x, int y)
{
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    int count = 0;
    int16_t at;
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                      &loader)) return -1;
    at = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    while (!DM2_V1_RECORD_HANDLE_IS_NONE(at) && count < 64) {
        ++count;
        if (!dm2_v1_record_pool_next_link(pools, at, &at)) break;
    }
    return count;
}

/* The teleporter on map 8 at (8,19) leads to its own square in every edition.
 * A weapon thrown there lies there afterwards (c_moverec.cpp:545-628). */
static void throw_on_own_teleporter(void)
{
    int before;
    while (view.spellPanelOpen) click(311, 44);
    if (held() < 0) click(13, 23);
    EXPECT(held() >= 0);
    dm2_v1_runtime_set_position(8, 8, 20, NORTH);
    before = things_at(8, 8, 19);
    EXPECT(before > 0);
    click(111, 60);
    EXPECT(held() < 0);
    ticks(12);
    EXPECT(things_at(8, 8, 19) == before + 1);
}

/* A party that comes to a level where a light creature stands pushes it to a
 * free neighbour (SKULLWIN/c_moverec.cpp:1020-1110). */
static void arrive_on_creature(void)
{
    const DM2_V1_BootProfile *boot =
        (const DM2_V1_BootProfile *)view.dm2BootProfile;
    const DM2_V1_DungeonData *dungeon =
        (const DM2_V1_DungeonData *)boot->dungeon_data;
    int pushed = 0;
    for (int map = 1; map < dungeon->level_count && !pushed; ++map)
        for (int y = 1; y < dungeon->level_heights[map] - 1 && !pushed; ++y)
            for (int x = 1; x < dungeon->level_widths[map] - 1 && !pushed;
                 ++x) {
                static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
                int16_t there, now;
                uint16_t flags = 0u;
                DM2_V1_RuntimeCreatureRecordReceipt record;
                int free_side = 0;
                if (!dm2_v1_runtime_query_creature_at(map, x, y, &there) ||
                    there == DM2_V1_RECORD_HANDLE_NULL ||
                    !dm2_v1_runtime_creature_record_receipt(there, &record) ||
                    !dm2_v1_creature_ai_spec_flags(record.creature_type,
                                                   &flags) ||
                    (flags & 0x8001u) != 0u) continue;
                for (int d = 0; d < 4; ++d)
                    free_side += open_tile(dungeon, map, x + dx[d],
                                           y + dy[d]) &&
                        dm2_v1_runtime_query_creature_at(map, x + dx[d],
                                                         y + dy[d], &now) &&
                        now == DM2_V1_RECORD_HANDLE_NULL;
                if (free_side < 3) continue;
                dm2_v1_runtime_set_position(0, 1, 1, NORTH);
                dm2_v1_runtime_set_position(map, x, y, NORTH);
                EXPECT(at(map, x, y));
                EXPECT(dm2_v1_runtime_query_creature_at(map, x, y, &now));
                EXPECT(now == DM2_V1_RECORD_HANDLE_NULL);
                for (int d = 0; d < 4; ++d)
                    if (dm2_v1_runtime_query_creature_at(map, x + dx[d],
                                                         y + dy[d], &now) &&
                        now == there) pushed = 1;
                EXPECT(pushed);
            }
    EXPECT(pushed);
}

/* Pictures of things drawn in the hole of a gate. */
static int things_in_gate(void)
{
    const DM2_ModernPictures *list;
    const int mode = view.presentationMode;
    int count = 0;
    /* Modern mode keeps a list of the pictures the view is made of. */
    view.presentationMode = M12_PRESENTATION_V22_MODERN;
    draw();
    view.presentationMode = mode;
    list = dm2_modern_tap_pictures();
    for (int i = 0; list && i < list->count; ++i) {
        const DM2_ModernPicture *p = &list->pictures[i];
        count += p->kind == DM2_MODERN_FLOOR && p->category >= 16 &&
            p->category <= 21;
    }
    return count;
}

/* A thing thrown through a gate is seen on its way on the other level
 * (SKULLWIN/c_gui_vp.cpp:4712 draws that level's squares with all they hold). */
static void throw_through_gate(void)
{
    int lying, seen[6];
    while (view.spellPanelOpen) click(311, 44);
    if (held() < 0) click(13, 23);
    if (held() < 0) click(33, 23);
    EXPECT(held() >= 0);
    dm2_v1_runtime_set_position(22, 3, 2, NORTH);
    ticks(8);
    lying = things_in_gate();
    click(100, 70);
    EXPECT(held() < 0);
    for (int i = 0; i < 6; ++i) {
        seen[i] = things_in_gate() - lying;
        ticks(1);
    }
    EXPECT(seen[3] == 1);
}

/* Puts the party in front of the first still creature with these bits of the
 * words 0x1e (c_creature.cpp table, AIDefinition w30), or returns NULL. */
static uint8_t *stand_before(uint16_t mask, uint16_t bits, int surface)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    if (!dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                      &loader)) return NULL;
    for (int map = 0; map < dungeon->level_count; ++map)
        for (int x = 1; x < dungeon->level_widths[map] - 1; ++x)
            for (int y = 1; y < dungeon->level_heights[map] - 1; ++y) {
                const int16_t at_xy =
                    dm2_v1_get_creature_at(pools, dungeon, map, x, y);
                uint8_t *record = DM2_V1_RECORD_HANDLE_IS_NONE(at_xy) ? NULL
                    : dm2_v1_record_pool_address_mut(
                        (DM2_V1_RecordPoolSet *)(uintptr_t)pools, at_xy);
                const DM2_AIDefinition *ai =
                    record ? dm2_v1_creature_ai_spec(record[4]) : NULL;
                if (!ai || !(ai->w0AIFlags & DM2_AIFLAG_STATIC) ||
                    (ai->w30 & mask) != bits ||
                    ((ai->w30 & 15u) != 0u) != surface ||
                    (!surface && things_at(map, x, y) != 1)) continue;
                for (int dir = 0; dir < 4; ++dir) {
                    /* plain floor with nothing on it */
                    if (dm2_v1_dungeon_get_tile_raw(dungeon, map,
                            x - dx[dir], y - dy[dir]) != 0x20) continue;
                    dm2_v1_runtime_set_position(map, x - dx[dir], y - dy[dir],
                                                dir);
                    ticks(2);
                    return record;
                }
            }
    return NULL;
}

/* What is laid in a fountain is not seen, but a click there finds it again
 * (SKULLWIN c_gui_vp.cpp:3996-4016). */
static void fountain_gives_back(void)
{
    DM2_V1_InterfaceRect rect = { 0 };
    const uint8_t *fountain;
    int thing;
    if (held() < 0) click(13, 23);
    thing = held();
    EXPECT(thing >= 0);
    fountain = stand_before(0x4f0u, 0u, 1);
    EXPECT(fountain != NULL);
    if (failed) return;
    EXPECT(dm2_v1_boot_query_scale_rect(view.dm2BootProfile,
        dm2_v1_creature_ai_spec(fountain[4])->w32, 10000, 10000, &rect));
    rect.x = (int16_t)(rect.x + rect.w / 2);
    rect.y = (int16_t)(rect.y + rect.h / 2 + 40);
    click(rect.x, rect.y);
    EXPECT(held() < 0);
    click(rect.x, rect.y);
    EXPECT(held() == thing);
    /* and it is gone from there */
    click(rect.x, rect.y);
    EXPECT(held() < 0);
    click(rect.x, rect.y);
    EXPECT(held() == thing);
}

/* Nothing can be laid on the floor beside a statue: it stays in the hand
 * (c_events.cpp:1077-1099). Rectangles 762 and 763 are the far floor. */
static void statue_refuses(void)
{
    int map, x, y, dir, thing;
    if (held() < 0) click(13, 23);
    thing = held();
    EXPECT(thing >= 0);
    EXPECT(stand_before(0x2000u, 0u, 0) != NULL);
    EXPECT(dm2_v1_runtime_get_party_pose(&map, &x, &y, &dir));
    x += (dir == EAST) - (dir == WEST);
    y += (dir == SOUTH) - (dir == NORTH);
    for (int rect_id = 762; rect_id < 764; ++rect_id) {
        DM2_V1_BootExpandedRectReceipt rect;
        EXPECT(dm2_v1_boot_query_expanded_rect_receipt(
            view.dm2BootProfile, (uint16_t)rect_id, &rect));
        click(rect.rect.x + rect.rect.w / 2, 40 + rect.rect.y + rect.rect.h / 2);
        EXPECT(held() == thing);
        EXPECT(things_at(map, x, y) == 1);
    }
}

/* Clicks on the chest's picture, 38 x 32 points at 127,78, until it is open
 * (1) or closed (0). A click beside it would turn or push the table. */
static int chest_lid(const uint8_t *chest, int wanted, int back_x, int back_y)
{
    for (int y = 80; y < 110; y += 3)
        for (int x = 129; x < 165; x += 4) {
            click(x, y);
            if ((chest[4] & 1) == wanted) return 1;
            if (held() >= 0) click(back_x, back_y); /* lifted it */
            if (held() >= 0) return 0;
        }
    return 0;
}

/* A chest on a table opens, takes a thing, gives it back and closes again
 * (_32cb_03a6, c_events.cpp:736-960). The chest and the
 * flask are put in the hand by the test, so this comes last. */
static void chest_on_table(void)
{
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_InterfaceRect rect = { 0 };
    const uint8_t *table;
    uint8_t *chest = NULL;
    const uint32_t thing = 0x2000u; /* a flask; weapons are too big */
    int id;
    table = stand_before(0x4f0u, 0x440u, 1);
    EXPECT(table != NULL);
    EXPECT(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                        &loader));
    if (failed) return;
    for (id = 0; id < 64 && !chest; ++id) {
        chest = dm2_v1_record_pool_address_mut(
            (DM2_V1_RecordPoolSet *)(uintptr_t)pools, (int16_t)(0x2400 | id));
        /* the kind with a lid, GDAT 0x14/0 */
        if (!chest || (chest[4] & 6) != 0 || (chest[5] & 0xe0) != 0)
            chest = NULL;
        else {
            chest[2] = 0xfe;
            chest[3] = 0xff;
            chest[4] &= 0xfe;
            break;
        }
    }
    EXPECT(chest != NULL);
    if (failed) return;
    EXPECT(dm2_v1_runtime_set_leader_hand_object(0x2400u | (unsigned)id) == 0);
    EXPECT(dm2_v1_boot_query_scale_rect(view.dm2BootProfile,
        dm2_v1_creature_ai_spec(table[4])->w32, 10000, 10000, &rect));
    rect.x = (int16_t)(rect.x + rect.w / 2);
    rect.y = (int16_t)(rect.y + rect.h / 2 + 40);
    click(rect.x, rect.y);
    EXPECT(held() < 0);
    EXPECT(chest_lid(chest, 1, rect.x, rect.y));
    EXPECT(dm2_v1_runtime_set_leader_hand_object(thing & 0x3fffu) == 0);
    click(145, 86); /* its inside */
    EXPECT(held() < 0);
    EXPECT(chest[2] != 0xfe);
    click(145, 86);
    EXPECT(held() >= 0);
    EXPECT(chest[2] == 0xfe && chest[3] == 0xff);
    EXPECT(dm2_v1_runtime_set_leader_hand_object(0xffffu) == 0);
    EXPECT(chest_lid(chest, 0, rect.x, rect.y));
}

/* A game saved on any level has to load again on that level. The party is put
 * there; it has not walked. */
static void save_and_load_every_level(M11_GameLaunchSpec spec,
                                      const char *archive)
{
    char path[64];
    unsigned mark = 5381u;
    int levels = 1;
    for (const char *c = archive; *c; ++c) mark = mark * 33u + (uint8_t)*c;
    snprintf(path, sizeof(path), "dm2-level-save-%08x.dat", mark);
    spec.savePath = path;
    spec.sourceId = "dos-sksave-real";
    for (int level = 0; level < levels && !failed; ++level) {
        const DM2_V1_DungeonData *dungeon = NULL;
        const DM2_V1_RecordPoolSet *pools = NULL;
        const DM2_V1_AssetLoader *loader = NULL;
        uint8_t *bytes = NULL;
        size_t size = 0u;
        int found = -1, map = -1, x = -1, y = -1;
        FILE *file;
        EXPECT(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools,
                                                            &loader));
        if (failed || !dungeon) break;
        levels = dungeon->level_count;
        for (int at = 0; at < dungeon->level_widths[level] *
                 dungeon->level_heights[level] && found < 0; ++at)
            if (dm2_v1_dungeon_get_tile_raw(dungeon, level,
                    at / dungeon->level_heights[level],
                    at % dungeon->level_heights[level]) == 0x20) found = at;
        if (found < 0) continue;
        dm2_v1_runtime_set_position(level,
            found / dungeon->level_heights[level],
            found % dungeon->level_heights[level], EAST);
        ticks(2);
        EXPECT(dm2_v1_runtime_encode_sksave("LEVEL", &bytes, &size) && bytes);
        file = bytes ? fopen(path, "wb") : NULL;
        EXPECT(file && fwrite(bytes, 1u, size, file) == size);
        if (file) fclose(file);
        free(bytes);
        M11_GameView_Shutdown(&view);
        M11_GameView_Init(&view);
        if (!M11_GameView_Start(&view, &spec)) {
            printf("FAIL: a game saved on level %d does not load\n", level);
            failed = 1;
            break;
        }
        pose(&map, &x, &y, NULL);
        EXPECT(map == level);
    }
    (void)remove(path);
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    M11_GameLaunchSpec spec;
    FILE *file = archive ? fopen(archive, "rb") : NULL;
    if (!file) return 77;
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
        return 1;
    }
    view.bootProbeFastForward = 1;
    for (int i = 0; i < 400 && !view.dm2DosMveIntroComplete; ++i)
        M11_GameView_Draw(&view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
    M11_GameView_Draw(&view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
    view.bootProbeFastForward = 0;
    /* The Amiga plays its titles in game ticks. */
    for (int i = 0; i < 4000 && !view.dm2State.startup_menu_active; ++i)
        (void)M11_GameView_AdvanceIdleTick(&view);
    EXPECT(view.dm2State.startup_menu_active);
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT);
    (void)M11_GameView_AdvanceIdleTick(&view);
    for (int i = 0; i < 40 && view.dm2State.startup_menu_active; ++i) {
        /* The word New on the sign, for Macintosh and Amiga. */
        M11_GameView_Draw(&view, frame, M11_FB_WIDTH, M11_FB_HEIGHT);
        (void)M11_GameView_HandlePointerButton(&view, 117, 64,
                                               DM1_V1_MOUSE_MASK_LEFT_PC34);
        (void)M11_GameView_HandlePointerButtonRelease(
            &view, 117, 64, DM1_V1_MOUSE_MASK_LEFT_PC34);
        for (int tick = 0; tick < 100 && view.dm2State.startup_menu_active;
             ++tick)
            (void)M11_GameView_AdvanceIdleTick(&view);
    }
    ticks(4);
    play();
    if (!failed) cross_gate();
    if (!failed) cell_lever();
    if (!failed) fountain_gives_back();
    if (!failed) statue_refuses();
    if (!failed) throw_on_own_teleporter();
    if (!failed) throw_through_gate();
    if (!failed) arrive_on_creature();
    if (!failed) save_and_load_every_level(spec, archive);
    if (!failed) chest_on_table();
    M11_GameView_Shutdown(&view);
    if (!failed)
        printf("PASS: from New Game to a torch bought and sold in the village, "
               "%d blows; a gate crossed; a save on every level loads\n", blows);
    return failed;
}
