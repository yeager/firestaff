/* The panels right of and above the dungeon view, on original media:
 *   test_m11_dm1_panels_real <GRAPHICS.DAT md5> [original save]
 * Atari ST and Amiga 1.x/2.x store these pictures with wider rows than the
 * later editions. CHAMDRAW.C F0292, CASTER.C F0394, MENUS.C F0385/F0387. */
#include <SDL3/SDL.h>
#include "dm1_v1_pc34_program_identity.h"
#include "asset_find_by_hash.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_original_save_atari_handoff.h"
#include "firestaff_po_loader.h"
#include "m11_game_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState game;
static unsigned char frame[320 * 200];

static int start(const char *archive, const char *md5)
{
    static char graphics[ASSET_PATH_MAX];
    M11_GameLaunchSpec spec;
    if (!asset_find_by_md5(archive, md5, graphics, (int)sizeof(graphics), 8))
        return 0;
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER";
    spec.gameId = spec.sourceId = "dm1";
    spec.dataDir = archive;
    spec.rendererBackend = M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.verifiedAssetMd5 = md5;
    spec.verifiedAssetPath = graphics;
    /* 2 is French and 3 German where one file holds the languages. */
    if (getenv("FIRESTAFF_DM1_PANELS_LANGUAGE"))
        spec.languageIndex = atoi(getenv("FIRESTAFF_DM1_PANELS_LANGUAGE"));
    return M11_GameView_Start(&game, &spec);
}

static void press(int x, int y, int button)
{
    int i;
    (void)M11_GameView_HandlePointerButton(&game, x, y, button);
    (void)M11_GameView_HandlePointerButtonRelease(&game, x, y, button);
    for (i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
}

static void click(int x, int y)
{
    press(x, y, M11_DM1_MOUSE_MASK_LEFT);
}

static void toggle_page(void)
{
    press(69 + 50, 15, game.assetLoader.atariStDm1
        ? M11_DM1_MOUSE_MASK_RIGHT : M11_DM1_MOUSE_MASK_LEFT);
}

/* Counts pixels that are not black. */
static int drawn(int x, int y, int width, int height)
{
    int row, column, count = 0;
    for (row = y; row < y + height; ++row)
        for (column = x; column < x + width; ++column)
            count += (frame[row * 320 + column] & 15) != 0;
    return count;
}

static int check_top_row(const char *when)
{
    int slot;
    M11_GameView_Draw(&game, frame, 320, 200);
    for (slot = 0; slot < 4; ++slot) {
        if (drawn(slot * 69, 0, 67, 29) < 900) {
            fprintf(stderr, "FAIL: %s: status box %d is missing\n", when, slot);
            return 0;
        }
        /* F0292 prints the name from one pixel inside the box. */
        if (game.world.party.championCount > slot) {
            int y, ink = 0;
            for (y = 0; y < 7; ++y)
                ink += (frame[y * 320 + slot * 69 + 1] & 15) >= 9 ||
                    (frame[y * 320 + slot * 69 + 2] & 15) >= 9;
            if (!ink) {
                fprintf(stderr, "FAIL: %s: name %d is not at the left\n", when, slot);
                return 0;
            }
        }
    }
    if (drawn(280, 0, 40, 29) < 200) {
        fprintf(stderr, "FAIL: %s: champion icons are missing\n", when);
        return 0;
    }
    return 1;
}

static int check_spell_area(const char *when)
{
    M11_GameView_Draw(&game, frame, 320, 200);
    if (drawn(233, 42, 87, 33) >= 900) return 1;
    fprintf(stderr, "FAIL: %s: the spell area is missing\n", when);
    return 0;
}

static int check_panels(void)
{
    static const struct { int damage, x, y, width, height; } hits[] = {
        {5, 251, 81, 42, 37}, {23, 242, 81, 64, 37}, {118, 224, 77, 96, 45}
    };
    const int padded = game.assetLoader.atariStDm1 ||
        (game.assetLoader.legacyDm1 && game.assetLoader.legacyBigEndian);
    int i;

    for (i = 0; game.world.party.championCount < 4 && i < 24; ++i)
        (void)M11_GameView_RecruitChampionByMirrorOrdinal(&game, i);
    if (game.world.party.championCount != 4) {
        fputs("FAIL: no four champions\n", stderr);
        return 0;
    }
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    if (!check_top_row("new party")) return 0;
    if (!game.spellPanelOpen) click(319, 74);
    if (!check_spell_area("open")) return 0;
    click(243, 100);
    M11_GameView_Draw(&game, frame, 320, 200);
    if (game.actingChampionOrdinal != 1 || drawn(233, 77, 87, 45) < 800 ||
        drawn(233, 77, 87, 45) > 1800) {
        fputs("FAIL: the action menu is missing\n", stderr);
        return 0;
    }
    M11_GameView_AdvanceIdleTick(&game);
    click(236, 52);
    click(278, 52);
    click(250, 68);
    if (!check_spell_area("cast with the action menu open")) return 0;
    for (i = 0; i < 3; ++i) {
        M11_GameView_AdvanceIdleTick(&game);
        if (!check_spell_area("ticks after the cast")) return 0;
    }
    click(300, 79);
    for (i = 0; i < 3; ++i) M11_GameView_AdvanceIdleTick(&game);
    for (i = 0; i < 3; ++i) {
        int outside;
        game.dm1ActionResultG0513 = hits[i].damage;
        game.dm1ActionIconsTick = game.world.gameTick + 1u;
        M11_GameView_Draw(&game, frame, 320, 200);
        outside = drawn(224, 77, 96, 45) -
            drawn(hits[i].x, hits[i].y, hits[i].width, hits[i].height);
        if (drawn(224, 77, 96, 45) < 150 || (padded && outside)) {
            fprintf(stderr, "FAIL: damage picture %d\n", hits[i].damage);
            return 0;
        }
    }
    game.dm1ActionResultG0513 = 0;
    return 1;
}

/* STARTND2.C F434 adds 60 spare missile records to a new game. */
static int check_fireball(void)
{
    int i, skill, missiles = 0;
    for (i = 0; i < 4; ++i) {
        game.world.party.champions[i].mana.current = 500;
        game.world.party.champions[i].mana.maximum = 500;
        for (skill = 0; skill < LIFECYCLE_SKILL_COUNT; ++skill)
            game.world.lifecycle.champions[i].skills20[skill].experience =
                500000;
    }
    (void)M11_GameView_ClearSpell(&game);
    M11_GameView_Draw(&game, frame, 320, 200);
    click(236, 52);
    click(278, 52);
    click(278, 52);
    if (game.spellBuffer.runeCount != 3) {
        fputs("FAIL: the fireball symbols were not taken\n", stderr);
        return 0;
    }
    click(250, 68);
    for (i = 0; i < PROJECTILE_LIST_CAPACITY; ++i)
        missiles += game.world.projectiles.entries[i].reserved3 != 0;
    if (missiles == 1) return 1;
    fprintf(stderr, "FAIL: %d missiles after a fireball\n", missiles);
    return 0;
}

/* F0355 opens a page with the champion's portrait in the status box, the
 * outline of every empty body slot, FOOD and WATER or the chest or scroll of
 * the action hand, and hatches the movement arrows. */
static int left_held(void *user, struct M11_Dm1CurrentMouseState *mouse)
{
    (void)user;
    mouse->buttons = M11_DM1_MOUSE_MASK_LEFT;
    return 1;
}

static int check_inventory(void)
{
    struct ChampionState_Compat *hero = &game.world.party.champions[1];
    int i, x, y, inked, arrows, shown = 0;
    unsigned healthy, look;
    for (i = 0; i < 2; ++i) hero->inventory[i] = THING_NONE;
    hero->wounds = 0;
    hero->food = hero->water = 1000;
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    M11_GameView_Draw(&game, frame, 320, 200);
    arrows = drawn(224, 124, 96, 45);
    click(69 + 50, 15);
    if (game.assetLoader.atariStDm1) {
        /* COMMAND.C:92-95: on the Atari ST only the right button opens it. */
        if (game.inventoryPanelActive) {
            fputs("FAIL: the left button opened the page\n", stderr);
            return 0;
        }
        toggle_page();
    }
    M11_GameView_Draw(&game, frame, 320, 200);
    for (y = 0; y < 29; ++y)
        for (x = 0; x < 32; ++x) {
            const int pair = hero->portraitBitmap[y * 16 + x / 2];
            shown += (frame[y * 320 + 69 + 7 + x] & 15) ==
                ((x & 1) ? (pair & 15) : (pair >> 4));
        }
    for (y = 53, healthy = 0; y < 69; ++y)
        for (x = 6; x < 22; ++x) healthy = healthy * 3 + frame[(33 + y) * 320 + x];
    for (x = 113, inked = 0; x < 160; ++x) inked += (frame[(33 + 71) * 320 + x] & 15) == 5;
    if (!game.inventoryPanelActive || shown != 32 * 29 || inked < 40 ||
        drawn(224, 124, 96, 45) * 3 > arrows * 2) {
        fprintf(stderr, "FAIL: page: portrait %d food %d arrows %d of %d\n", shown, inked,
                drawn(224, 124, 96, 45), arrows);
        return 0;
    }
    hero->wounds = 1;
    M11_GameView_Draw(&game, frame, 320, 200);
    for (y = 53, look = 0; y < 69; ++y)
        for (x = 6; x < 22; ++x) look = look * 3 + frame[(33 + y) * 320 + x];
    hero->wounds = 0;
    toggle_page();
    if (look == healthy || game.inventoryPanelActive) {
        fputs("FAIL: the wounded hand looks healthy\n", stderr);
        return 0;
    }
    hero->inventory[CHAMPION_SLOT_ACTION_HAND] = (unsigned short)(THING_TYPE_CONTAINER << 10);
    toggle_page();
    if (game.v1OpenChestThing != hero->inventory[CHAMPION_SLOT_ACTION_HAND]) {
        fputs("FAIL: the chest in the hand did not open\n", stderr);
        return 0;
    }
    /* F0349 and F0350: FOOD and WATER replace the chest only while the mouth
     * is held, also where commands do not go through the PC 3.4 queue. */
    for (i = 0; i < 2; ++i) {
        int held;
        game.presentationMode = i ? M12_PRESENTATION_V22_MODERN : M12_PRESENTATION_V1_ORIGINAL;
        game.dm1CurrentMouse.readCurrent = left_held;
        (void)M11_GameView_HandlePointerButton(&game, 64, 54, M11_DM1_MOUSE_MASK_LEFT);
        (void)M11_GameView_PollDm1SourceCommands(&game);
        game.dm1CurrentMouse.readCurrent = NULL;
        held = game.v1FoodWaterPanelActive && game.v1OpenChestThing == THING_NONE;
        (void)M11_GameView_HandlePointerButtonRelease(&game, 64, 54, M11_DM1_MOUSE_MASK_LEFT);
        for (x = 0; x < 4; ++x) (void)M11_GameView_PollDm1SourceCommands(&game);
        if (!held || game.v1FoodWaterPanelActive || game.dm1PressingMouth ||
            game.v1OpenChestThing != hero->inventory[CHAMPION_SLOT_ACTION_HAND]) {
            fprintf(stderr, "FAIL: mouth held over a chest, view %d: food %d, then food %d chest %04x\n",
                    i, held, game.v1FoodWaterPanelActive, game.v1OpenChestThing);
            return 0;
        }
    }
    game.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    toggle_page();
    hero->inventory[CHAMPION_SLOT_ACTION_HAND] = THING_NONE;
    return 1;
}

/* PANEL.C F0345: the FOOD and WATER labels, also in the other languages. */
static int check_food_labels(void)
{
    int line, x, y;
    toggle_page();
    M11_GameView_Draw(&game, frame, 320, 200);
    for (line = 0; line < 2; ++line) {
        int lit = 0;
        for (y = 0; y < 9; ++y)
            for (x = 112; x < 208; ++x) {
                const int color = frame[(93 + line * 23 + y) * 320 + x] & 15;
                lit += color != 0 && color != 12;
            }
        if (lit < 40) {
            fprintf(stderr, "FAIL: food label %d has %d pixels\n", line, lit);
            return 0;
        }
    }
    /* PANEL.C F0343/F0344 on Atari ST and Amiga 2.x: inclusive boxes. */
    if (game.assetLoader.atariStDm1 ||
        (game.assetLoader.legacyBigEndian && !game.assetLoader.dm1Amiga36)) {
        const int shown = game.dm1InventoryChampionOrdinal ? game.dm1InventoryChampionOrdinal - 1 : 0;
        const struct ChampionState_Compat *champion = &game.world.party.champions[shown];
        for (line = 0; line < 2; ++line) {
            const int amount = line ? champion->water : champion->food;
            const unsigned char *row = frame + (102 + line * 23) * 320;
            int width = 0;
            for (x = 113; x < 224 && (row[x] & 15) == (line ? 14 : 5); ++x) ++width;
            if (amount < 0 || amount >= 2048 || width != (amount + 1024) / 32 + 1) {
                fprintf(stderr, "FAIL: bar %d of %d is %d wide\n", line, amount, width);
                return 0;
            }
        }
    }
    toggle_page();
    return 1;
}

/* Bones carry the name of their champion. OBJECT.C F0034 writes no space
 * under the pointer except on Atari ST. French has the object first. */
static int check_bones(const char *md5)
{
    struct DungeonThings_Compat *things = game.world.things;
    char saved[sizeof(game.dm1ObjectNames[0])];
    const char *po[3][2] = {{NULL, NULL}, {"po/dm1.fr.po", "OS AB"},
                            {"po/dm1.de.po", "ABKNOCHEN"}};
    const int atari = !strcmp(md5, "9ce2eaf7a9e78620e3f17594437caffa") ||
        !strcmp(md5, "2bdc5f431f84c0ece738f54dbd787c3b") ||
        !strcmp(md5, "0d7af44dd14f383464288abdcec76afc");
    struct ChampionState_Compat *hero = &game.world.party.champions[0];
    struct ChampionState_Compat before = *hero;
    unsigned char *raw = things->rawThingData[THING_TYPE_JUNK];
    struct DungeonJunk_Compat junk = things->junks[0];
    const unsigned char low = raw[2], high = raw[3];
    const unsigned short thing = (unsigned short)(THING_TYPE_JUNK << 10);
    char name[64];
    int language, ok = 1;
    memcpy(saved, game.dm1ObjectNames[147], sizeof(saved));
    snprintf(game.dm1ObjectNames[147], sizeof(game.dm1ObjectNames[147]), "BONES");
    memset(hero->name, 0, sizeof(hero->name));
    memcpy(hero->name, "AB", 2);
    raw[2] = 5;
    raw[3] = 0;
    things->junks[0].type = 5;
    things->junks[0].chargeCount = 0;
    DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&game, thing);
    for (language = 0; language < 3 && ok; ++language) {
        const char *want = po[language][1];
        const char *order = language ? "KNOCHEN" : "BONES";
        char path[1024];
        if (language) {
            snprintf(path, sizeof(path), "%s/%s", FIRESTAFF_TEST_SOURCE_DIR, po[language][0]);
            if (fs_po_load(path) <= 0) ok = 0;
        }
        name[0] = 0;
        (void)DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(&game, name, sizeof(name));
        if (!language && !strcmp(md5, "0d7af44dd14f383464288abdcec76afc")) {
            want = "BONES AB";
        } else if (!want || atari) {
            static char text[32];
            if (language != 1) {
                snprintf(text, sizeof(text), "AB%s%s", atari ? " " : "", order);
                want = text;
            }
        }
        if (strcmp(name, want)) {
            fprintf(stderr, "FAIL: bones are called \"%s\", not \"%s\"\n", name, want);
            ok = 0;
        }
    }
    (void)fs_po_load(FIRESTAFF_TEST_SOURCE_DIR "/po/dm1.en.po");
    DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&game, THING_NONE);
    raw[2] = low;
    raw[3] = high;
    things->junks[0] = junk;
    *hero = before;
    memcpy(game.dm1ObjectNames[147], saved, sizeof(saved));
    return ok;
}

/* PANEL.C F0349: a meal stops the game for four mouth pictures of eight
 * VBlanks each, and the swallow follows the last one. */
/* PANEL.C F0349 and CHAMPION.C F0299 change the same statistics: the bonus of
 * a potion stays when the empty flask is put in the action hand at once. */
static int check_potion(void)
{
    const struct DungeonThings_Compat *things = game.world.things;
    static const struct { int type, attribute; } potions[] = {
        {6, CHAMPION_ATTR_DEXTERITY}, {7, CHAMPION_ATTR_STRENGTH},
        {8, CHAMPION_ATTR_WISDOM}, {9, CHAMPION_ATTR_VITALITY}};
    struct ChampionState_Compat *champion = &game.world.party.champions[0];
    const unsigned short thing = (unsigned short)(THING_TYPE_POTION << 10);
    const unsigned short hand = champion->inventory[CHAMPION_SLOT_ACTION_HAND];
    int i;
    if (things->potionCount < 1) return 0;
    if (!game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    for (i = 0; i < 4; ++i) {
        const int before = champion->attributes[potions[i].attribute];
        int drunk;
        champion->inventory[CHAMPION_SLOT_ACTION_HAND] = THING_NONE;
        things->potions[0].type = (unsigned char)potions[i].type;
        things->potions[0].power = 100;
        things->rawThingData[THING_TYPE_POTION][2] = 100;
        things->rawThingData[THING_TYPE_POTION][3] = (unsigned char)potions[i].type;
        if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&game, thing)) return 0;
        click(64, 54);
        drunk = champion->attributes[potions[i].attribute];
        click(70, 94);
        if (drunk <= before ||
            champion->inventory[CHAMPION_SLOT_ACTION_HAND] != thing ||
            champion->attributes[potions[i].attribute] != drunk) {
            fprintf(stderr, "FAIL: potion %d: statistic %d, %d after drinking, "
                    "%d with the flask %04x in the hand\n", potions[i].type, before,
                    drunk, champion->attributes[potions[i].attribute],
                    champion->inventory[CHAMPION_SLOT_ACTION_HAND]);
            return 0;
        }
    }
    champion->inventory[CHAMPION_SLOT_ACTION_HAND] = hand;
    return 1;
}

static int check_meal(void)
{
    const struct DungeonThings_Compat *things = game.world.things;
    const unsigned swallowed = game.v1FoodCompletionCount;
    unsigned tick;
    int i, ms = 0, food;
    for (i = 0; i < things->junkCount && things->junks[i].type != 29; ++i) {}
    if (i == things->junkCount) return 0;
    game.world.party.champions[0].food = 100;
    if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(
            &game, (unsigned short)(THING_TYPE_JUNK << 10 | i))) return 0;
    if (!game.inventoryPanelActive) click(20, 3);
    if (!game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    click(64, 54);
    food = game.world.party.champions[0].food;
    tick = game.world.gameTick;
    (void)M11_GameView_AdvanceIdleTick(&game);
    if (food <= 100 || !game.v1FoodCommandPending || game.world.gameTick != tick) {
        fprintf(stderr, "FAIL: eating: food %d waiting %d\n", food, game.v1FoodCommandPending);
        return 0;
    }
    while (game.v1FoodCommandPending && ms < 3000) {
        M11_GameView_Draw(&game, frame, 320, 200);
        (void)M11_GameView_AcknowledgeFoodPresentation(&game, game.v1FoodPresentationSerial);
        (void)M11_GameView_AdvanceFoodClockMs(&game, 5);
        ms += 5;
    }
    if (ms < 500 || ms > 700 || game.v1FoodCompletionCount != swallowed + 1) {
        fprintf(stderr, "FAIL: eating took %d ms\n", ms);
        return 0;
    }
    return 1;
}

static int place(int map, int x, int y, int direction)
{
    game.inventoryPanelActive = 0;
    game.world.party.mapIndex = map;
    game.world.party.mapX = x;
    game.world.party.mapY = y;
    game.world.party.direction = direction;
    game.world.newPartyMapIndex = map;
    (void)M11_GameView_AdvanceIdleTick(&game);
    M11_GameView_Draw(&game, frame, 320, 200);
    return game.world.party.mapIndex == map && game.world.party.mapX == x &&
        game.world.party.mapY == y;
}

/* CHAMPION.C F0320 covers the name, or the portrait of the open champion,
 * and hides the damage five game ticks later (C12). */
static int check_damage(void)
{
    static unsigned char clean[320 * 200];
    int pass, i, x, y;
    for (pass = 0; pass < 2; ++pass) {
        const int left = pass ? 7 : 0, right = pass ? 38 : 47;
        const int bottom = pass ? 28 : 6;
        int inside = 0, outside = 0, digit = 0;
        game.inventoryPanelActive = 0;
        if (pass) M11_GameView_ToggleInventoryPanel(&game);
        {
            /* The blow lands in a tick, and the same tick's picture without
             * the mark is the clean one. */
            int blow[CHAMPION_MAX_PARTY] = {0};
            int *timer = &game.championDamageTimer[
                game.world.party.activeChampionIndex];
            int shown;
            blow[game.world.party.activeChampionIndex] = 7;
            if (!F0325G_WORLD_StageMovementStaminaDamage_Compat(
                    &game.world, blow)) return 0;
            (void)M11_GameView_AdvanceIdleTick(&game);
            shown = *timer;
            *timer = 0;
            M11_GameView_Draw(&game, clean, 320, 200);
            *timer = shown;
        }
        /* The picture must not depend on how often the host draws. */
        for (i = 0; i < 20; ++i) M11_GameView_TickAnimation(&game);
        M11_GameView_Draw(&game, frame, 320, 200);
        for (y = 0; y < 29; ++y)
            for (x = 0; x < 67; ++x) {
                const int at = y * 320 + game.world.party.activeChampionIndex * 69 + x;
                const int hit = frame[at] != clean[at];
                if (x >= left && x <= right && y <= bottom) {
                    inside += hit;
                    digit += (frame[at] & 15) == 15 && x >= 19 && x <= 27 &&
                        y >= (pass ? 11 : 0) && y <= (pass ? 17 : 6);
                } else outside += hit;
            }
        if (inside < 150 || outside || digit < 6) {
            fprintf(stderr, "FAIL: damage picture %d: %d pixels, %d outside, "
                    "number %d\n", pass, inside, outside, digit);
            return 0;
        }
        for (i = 0; i < 6; ++i) (void)M11_GameView_AdvanceIdleTick(&game);
        if (game.championDamageTimer[game.world.party.activeChampionIndex]) {
            fputs("FAIL: the damage picture stays\n", stderr);
            return 0;
        }
    }
    game.inventoryPanelActive = 0;
    return 1;
}

/* Level 3 keeps the Ra key in an alcove at 28,30 (F0377, F0373). */
static int check_alcove(void)
{
    M11_Dm1FloorItemHostPresentationReceipt item;
    unsigned short thing;
    if (!place(2, 27, 30, 1)) return 0;
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&item);
    if (!item.valid) return 0;
    click(item.destinationX + item.destinationW / 2,
          item.destinationY + item.destinationH / 2);
    thing = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&game);
    if (thing == THING_NONE ||
        dm1_v1_dungeon_get_object_type_pc34(game.world.things, thing) != 190) {
        fprintf(stderr, "FAIL: alcove key not taken, hand %04x\n", thing);
        return 0;
    }
    DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&game);
    return 1;
}

/* A click on the front wall counts where the ornament is drawn (F0107,
 * F0377). Level 4 has a small switch on the wall at 17,31. Its closed
 * imaginary wall at 5,12 stops a held object except on PC 3.4. */
static int check_front_wall(void)
{
    int x, y, w, h, before, i;
    const struct DungeonThings_Compat *things = game.world.things;
    if (!place(3, 17, 30, 2) ||
        !M11_GameView_GetD1CWallOrnamentZone(&game, &x, &y, &w, &h)) return 0;
    if (w > 32 || h > 40 || y < 30 || x < 90 || x + w > 134) {
        fprintf(stderr, "FAIL: switch at %d,%d size %dx%d\n", x, y, w, h);
        return 0;
    }
    before = game.world.timeline.count;
    i = game.audioEventCount;
    click(x + w / 2, 33 + y - 10);
    /* CLIKVIEW.C F0664: Amiga 3.6 knocks on the bare wall, 2.0 does not. */
    if (game.assetLoader.legacyBigEndian &&
        (game.audioEventCount > i) != !!game.assetLoader.dm1Amiga36) {
        fputs("FAIL: the knock on a bare wall\n", stderr);
        return 0;
    }
    if (game.world.timeline.count != before) {
        fputs("FAIL: the bare wall above the switch works\n", stderr);
        return 0;
    }
    if (M11_GameView_HandlePointerButton(&game, x + w / 2, 33 + y + h / 2,
            M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED) {
        fputs("FAIL: the switch does not work\n", stderr);
        return 0;
    }
    (void)M11_GameView_HandlePointerButtonRelease(&game, x + w / 2,
        33 + y + h / 2, M11_DM1_MOUSE_MASK_LEFT);
    for (i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&game);
    for (i = 0; i < things->junkCount && things->junks[i].type != 29; ++i) {}
    if (!place(3, 6, 12, 3) || i == things->junkCount ||
        !DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(
            &game, (unsigned short)(THING_TYPE_JUNK << 10 | i))) return 0;
    before = game.world.projectiles.count;
    click(112, 33 + 40);
    i = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&game) == THING_NONE;
    if (strcmp(game.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e") != 0 &&
        (i || game.world.projectiles.count != before)) {
        fputs("FAIL: thrown at a closed imaginary wall\n", stderr);
        return 0;
    }
    return 1;
}

/* F0292: PC 3.4 has the leader's name in yellow and the others in gold, every
 * other edition in gold and light gray. */
static int check_name_colors(const char *md5)
{
    const int pc = !strcmp(md5, "fa6b1aa29e191418713bf2cda93d962e") ||
        !strcmp(md5, "f934d97e43e1ba6e5159839acbcd0611");
    int slot;
    M11_GameView_Draw(&game, frame, 320, 200);
    for (slot = 0; slot < 4; ++slot) {
        const int leader = slot == game.world.party.activeChampionIndex;
        const int color = pc ? (leader ? 11 : 9) : (leader ? 9 : 13);
        int x, y, ink = 0;
        for (y = 0; y < 7; ++y)
            for (x = slot * 69; x < slot * 69 + 43; ++x) {
                const int pixel = frame[y * 320 + x] & 15;
                if (pixel == color) ++ink;
                else if (pixel != 1) {
                    fprintf(stderr, "FAIL: name %d has color %d, not %d\n",
                            slot, pixel, color);
                    return 0;
                }
            }
        if (!ink) return 0;
    }
    return 1;
}

/* F0368 writes the names of the old and the new leader again, over their
 * damage marks. The marks of the others stay. */
static int check_leader_marks(void)
{
    const int leader = game.world.party.activeChampionIndex;
    int i;
    game.world.party.activeChampionIndex = 0;
    for (i = 0; i < 4; ++i) {
        game.championDamageTimer[i] = 5;
        game.championDamageAmount[i] = 7;
    }
    (void)M11_GameView_HandlePointerButton(&game, 69 + 20, 3, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(&game, 69 + 20, 3, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_PollDm1SourceCommands(&game);
    if (game.world.party.activeChampionIndex != 1 ||
        game.championDamageTimer[0] || game.championDamageTimer[1] ||
        !game.championDamageTimer[2] || !game.championDamageTimer[3]) {
        fprintf(stderr, "FAIL: leader %d, damage marks %d %d %d %d\n",
                game.world.party.activeChampionIndex, game.championDamageTimer[0],
                game.championDamageTimer[1], game.championDamageTimer[2],
                game.championDamageTimer[3]);
        return 0;
    }
    memset(game.championDamageTimer, 0, sizeof(game.championDamageTimer));
    memset(game.championDamageAmount, 0, sizeof(game.championDamageAmount));
    game.world.party.activeChampionIndex = leader;
    return 1;
}

/* The saved portraits are the pictures of graphic 26. */
static int check_save(const char *path)
{
    const M11_AssetSlot *portraits;
    int slot;
    if (!M11_GameView_LoadDm1SavePath(&game, path, 0)) {
        fputs("FAIL: the original save was refused\n", stderr);
        return 0;
    }
    if (game.world.party.championCount != 4 || !game.spellPanelOpen ||
        !check_top_row("original save") || !check_spell_area("original save"))
        return 0;
    portraits = M11_AssetLoader_Load(&game.assetLoader, 26);
    if (!portraits || portraits->width != 256) return 0;
    for (slot = 0; slot < 4; ++slot) {
        const struct ChampionState_Compat *champion =
            &game.world.party.champions[slot];
        int portrait, match = 0;
        for (portrait = 0; portrait < 24 && !match; ++portrait) {
            int x, y;
            match = 1;
            for (y = 0; y < 29 && match; ++y)
                for (x = 0; x < 32 && match; ++x) {
                    const int pair = champion->portraitBitmap[y * 16 + x / 2];
                    match = portraits->pixels[
                        (portrait / 8 * 29 + y) * 256 + portrait % 8 * 32 + x] ==
                        ((x & 1) ? (pair & 15) : (pair >> 4));
                }
        }
        if (!champion->portraitBitmapValid || !match) {
            fprintf(stderr, "FAIL: portrait %d of the original save\n", slot);
            return 0;
        }
    }
    /* The game goes on with the saved events themselves (F0435), and the
     * carried things are where CHAMPION.Slots has them: hands first. */
    if (!F0729_TIMELINE_IsNativePC34_Compat(&game.world.timeline)) {
        fputs("FAIL: the saved events were not taken over\n", stderr);
        return 0;
    }
    if (game.world.magic.scentCount != game.championScents.count) {
        fputs("FAIL: the saved trail was not taken over\n", stderr);
        return 0;
    }
    for (slot = 0; slot < 4; ++slot) {
        static const int body[3][2] = {{CHAMPION_SLOT_HEAD, 0x0002},
            {CHAMPION_SLOT_TORSO, 0x0008}, {CHAMPION_SLOT_FEET, 0x0020}};
        int part;
        for (part = 0; part < 3; ++part) {
            const unsigned short thing =
                game.world.party.champions[slot].inventory[body[part][0]];
            if (thing != THING_NONE &&
                !(dm1_v1_dungeon_get_object_allowed_slots_pc34(
                      game.world.things, thing) & body[part][1])) {
                fprintf(stderr, "FAIL: thing %04x in slot %d of champion %d\n",
                        (unsigned)thing, body[part][0], slot);
                return 0;
            }
        }
    }
    /* CHAMPRST.C F0278 chooses the leader anew, which turns him (F0368). */
    slot = game.world.party.activeChampionIndex;
    if (slot >= 0 && game.world.party.champions[slot].direction !=
                         game.world.party.direction) {
        fputs("FAIL: the leader did not turn with the party\n", stderr);
        return 0;
    }
    for (slot = 0; slot < 50; ++slot) M11_GameView_AdvanceIdleTick(&game);
    if (game.world.pc34NativeTimelineFault ||
        !F0729_TIMELINE_IsNativePC34_Compat(&game.world.timeline)) {
        fputs("FAIL: the saved events did not go on\n", stderr);
        return 0;
    }
    return 1;
}

/* LOADSAVE.C F0433 from Atari ST 1.2 on (CHANGE3_15) puts the sum of the
 * dungeon's bytes at the end of the file, which 1.0 has not. */
static int check_save_checksum(const char *path)
{
    Dm1V1AtariSaveF0435Receipt receipt;
    uint8_t *bytes = NULL, *longer;
    size_t size = 0u, i;
    unsigned int sum = 0u;
    int ok;

    if (!asset_read_virtual_path_alloc(path, &bytes, &size)) return 0;
    longer = (uint8_t *)malloc(size + 2u);
    ok = longer && dm1_v1_original_save_atari_f0435_receipt_bytes(
                       bytes, size, &receipt) == DM1_V1_ATARI_SAVE_OK;
    if (ok) {
        memcpy(longer, bytes, size);
        for (i = receipt.dungeon_offset; i < size; ++i) sum += bytes[i];
        longer[size] = (uint8_t)(sum >> 8);
        longer[size + 1u] = (uint8_t)sum;
        ok = M11_GameView_LoadDm1OriginalAtariSaveBytes(
            &game, longer, size + 2u, "1.2");
        ++longer[size + 1u];
        ok = ok && !M11_GameView_LoadDm1OriginalAtariSaveBytes(
            &game, longer, size + 2u, "1.2 damaged");
    }
    free(longer);
    free(bytes);
    if (!ok) fputs("FAIL: dungeon checksum of a 1.2 save\n", stderr);
    return ok;
}

/* MENUS.C F0385 tells why an attack did no damage, in the words of the
 * edition, centred in the action area. */
static int check_no_damage_text(const char *md5)
{
    const int german = !strcmp(md5, "2bdc5f431f84c0ece738f54dbd787c3b");
    const int french = !strcmp(md5, "0d7af44dd14f383464288abdcec76afc");
    const int cells[2] = {french ? 9 : 11, german || french ? 13 : 9};
    int kind;
    for (kind = 0; kind < 2; ++kind) {
        int x, y, first = 320, last = 0;
        game.actingChampionOrdinal = 0;
        game.dm1ActionResultG0513 = -1 - kind;
        game.dm1ActionIconsTick = game.world.gameTick + 1u;
        M11_GameView_Draw(&game, frame, 320, 200);
        for (y = 94; y < 103; ++y)
            for (x = 235; x < 316; ++x)
                if ((frame[y * 320 + x] & 15) == 4) {
                    if (x < first) first = x;
                    if (x > last) last = x;
                }
        game.dm1ActionResultG0513 = 0;
        if (last - first < cells[kind] * 6 - 4 || last - first > cells[kind] * 6 ||
            abs(first + last - 2 * 275) > 6) {
            fprintf(stderr, "FAIL: no-damage text %d spans %d..%d\n",
                    kind, first, last);
            return 0;
        }
    }
    return 1;
}

/* DUNVIEW.C F0124: the Thieves Eye looks through the wall ahead. Modern draws
 * its own wall, so the hole must be taken out of that wall. Ownership 1 is
 * wall and 0 is a picture that Modern keeps. */
static int check_thieves_eye_modern(void)
{
    static uint8_t owner[2][224 * 136];
    const struct PartyState_Compat party = game.world.party;
    const int mode = game.presentationMode, map = game.world.newPartyMapIndex;
    int eye, closed = 1, open = 0, outside, copied = 1;
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    game.presentationMode = M12_PRESENTATION_V22_MODERN;
    game.world.party.mapIndex = game.world.newPartyMapIndex = 1;
    game.world.party.mapX = 9;
    game.world.party.mapY = 10;
    game.world.party.direction = 1;
    for (eye = 0; eye < 2 && copied; ++eye) {
        game.world.lifecycle.status.thievesEyeCount = (uint16_t)eye;
        M11_GameView_Draw(&game, frame, 320, 200);
        copied = M11_GameView_CopyDm1ModernStaticOwnership(
            &game, owner[eye], sizeof(owner[eye]));
    }
    game.world.lifecycle.status.thievesEyeCount = 0;
    game.world.party = party;
    game.world.newPartyMapIndex = map;
    game.presentationMode = mode;
    if (!copied) {
        fputs("FAIL: Modern has no page of picture owners\n", stderr);
        return 0;
    }
    closed = owner[0][66 * 224 + 112];
    open = owner[1][66 * 224 + 112];
    outside = owner[1][30 * 224 + 50];
    if (closed == 1 && open == 0 && outside == 1) return 1;
    fprintf(stderr, "FAIL: Thieves Eye in Modern, wall %d hole %d outside %d\n",
            closed, open, outside);
    return 0;
}

/* ReDMCSB DUNVIEW.C F0107 writes the text of the wall ahead with M648, which
 * is G120 on Atari ST and Amiga 2.x and G258 on PC 3.4 and Amiga 3.x. The
 * text on level 2 reads THIS FOUNTAIN ACCEPTS ONE WISH. */
static int check_wall_text(const char *edition)
{
    static uint8_t owner[224 * 136], rgba[224 * 136 * 4];
    const int legacy = strcmp(edition, "fa6b1aa29e191418713bf2cda93d962e") &&
        strcmp(edition, "f934d97e43e1ba6e5159839acbcd0611") &&
        strcmp(edition, "7f9458e4a3972d06e649a6fa85a7f34b");
    const struct PartyState_Compat party = game.world.party;
    const int mode = game.presentationMode, map = game.world.newPartyMapIndex;
    M11_Dm1InscriptionHostPresentationReceipt text[2];
    M11_Dm1FloorItemHostPresentationReceipt item;
    unsigned int width = 0, height = 0;
    int modern, items, page, left, above;
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    game.world.party.mapIndex = game.world.newPartyMapIndex = 1;
    game.world.party.mapX = 18;
    game.world.party.mapY = 26;
    game.world.party.direction = 2;
    for (modern = 0; modern < 2; ++modern) {
        game.presentationMode = modern ? M12_PRESENTATION_V22_MODERN :
            M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(&game, frame, 320, 200);
        M11_GameView_GetDm1InscriptionHostPresentationReceipt(&text[modern]);
    }
    /* The key (G561) on the floor of the first level, for the same page. */
    game.world.party.mapX = 1;
    game.world.party.mapY = 2;
    game.world.party.direction = 3;
    M11_GameView_Draw(&game, frame, 320, 200);
    page = M11_GameView_CopyDm1ModernProgressiveOwnership(&game, owner, sizeof(owner));
    items = (int)M11_GameView_GetDm1FloorItemDrawCount();
    memset(&item, 0, sizeof(item));
    (void)M11_GameView_CopyDm1FloorItemDrawProjectedRgba(
        &game, 0, &item, rgba, sizeof(rgba), &width, &height);
    left = owner[60 * 224 + 4];
    above = owner[10 * 224 + 112];
    game.world.party = party;
    game.world.newPartyMapIndex = map;
    game.presentationMode = mode;
    if (text[0].valid && text[1].valid && text[0].glyphCellCount > 10 &&
        text[0].opaqueGlyphPixelCount > 100 &&
        text[0].fontGraphicIndex == (legacy ? 120 : 258) &&
        page && left == 1 && above == 3 && items == 1 &&
        item.graphicsId == 561 && width && height) return 1;
    fprintf(stderr, "FAIL: wall text %d %d cells %d pixels %d font %d, "
            "Modern page %d wall %d ceiling %d items %d graphic %d size %ux%u\n",
            text[0].valid, text[1].valid, text[0].glyphCellCount,
            text[0].opaqueGlyphPixelCount, text[0].fontGraphicIndex,
            page, left, above, items, item.graphicsId, width, height);
    return 0;
}

/* A teleporter one square ahead is drawn as sparks over the view, and not as
 * the bitmap that the other editions keep under the same number. A food item
 * has the size of the PC 3.4 bitmap in every edition, for its Modern model. */
static int check_teleporter_and_food(void)
{
    static uint8_t rgba[224 * 136 * 4];
    const struct PartyState_Compat party = game.world.party;
    const int mode = game.presentationMode, map = game.world.newPartyMapIndex;
    M11_Dm1FloorItemHostPresentationReceipt item;
    unsigned int width = 0, height = 0;
    int count[2][16] = {{0}}, modern, notes;
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    game.world.party.mapIndex = game.world.newPartyMapIndex = 7;
    game.world.party.mapX = 27;
    game.world.party.mapY = 16;
    game.world.party.direction = 2;
    for (modern = 0; modern < 2; ++modern) {
        game.presentationMode = modern ? M12_PRESENTATION_V22_MODERN :
            M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(&game, frame, 320, 200);
        for (int y = 9; y < 120; ++y)
            for (int x = 32; x < 192; ++x)
                ++count[modern][frame[(33 + y) * 320 + x] & 15];
    }
    notes = M11_GameView_CopyDm1ModernProgressiveOwnership(&game, rgba, sizeof(rgba));
    game.world.party.mapIndex = game.world.newPartyMapIndex = 0;
    game.world.party.mapX = 4;
    game.world.party.mapY = 9;
    game.world.party.direction = 3;
    M11_GameView_Draw(&game, frame, 320, 200);
    memset(&item, 0, sizeof(item));
    (void)M11_GameView_CopyDm1FloorItemDrawProjectedRgba(
        &game, 0, &item, rgba, sizeof(rgba), &width, &height);
    game.world.party = party;
    game.world.newPartyMapIndex = map;
    game.presentationMode = mode;
    if (notes && count[0][4] > 300 && count[1][4] > 300 &&
        count[0][14] > 150 && count[1][14] > 150 && count[0][0] > 2500 &&
        item.graphicsId == 526 && item.assetWidth == 19 &&
        item.assetHeight == 13 && width == 19 && height == 13) return 1;
    fprintf(stderr, "FAIL: teleporter colors %d %d, %d %d, black %d, Modern %d, "
            "food %d %dx%d %ux%u\n", count[0][4], count[1][4], count[0][14],
            count[1][14], count[0][0], notes, item.graphicsId, item.assetWidth,
            item.assetHeight, width, height);
    return 0;
}

/* Atari ST and Amiga: a click made while a step waits comes after it. */
static int check_waiting_click(const char *md5)
{
    int held;
    if (dm1_v1_pc34_program(md5)) return 1;
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    M11_GameView_SetLegacyDm1PendingMotionCount(&game, 1);
    (void)M11_GameView_HandlePointerButton(&game, 20, 10, DM1_V1_BUTTON_RIGHT);
    (void)M11_GameView_HandlePointerButtonRelease(&game, 20, 10, DM1_V1_BUTTON_RIGHT);
    (void)M11_GameView_RunDm1WaitingClicks(&game);
    held = !game.inventoryPanelActive && game.csbWaitingClickCount == 1;
    /* Two more steps fit behind the click, and they come after it. */
    M11_GameView_SetLegacyDm1PendingMotionCount(&game, 2);
    held &= M11_GameView_Dm1WaitingStepFits(&game);
    M11_GameView_SetLegacyDm1PendingMotionCount(&game, 3);
    held &= !M11_GameView_Dm1WaitingStepFits(&game);
    M11_GameView_SetLegacyDm1PendingMotionCount(&game, 2);
    held &= !M11_GameView_Dm1WaitingStepReady(&game, M12_MENU_INPUT_TURN_LEFT);
    (void)M11_GameView_RunDm1WaitingClicks(&game);
    if (held && game.inventoryPanelActive && !game.csbWaitingClickCount &&
        M11_GameView_Dm1WaitingStepReady(&game, M12_MENU_INPUT_TURN_LEFT)) {
        M11_GameView_SetLegacyDm1PendingMotionCount(&game, 0);
        M11_GameView_ToggleInventoryPanel(&game);
        return 1;
    }
    fprintf(stderr, "FAIL: click behind a step: held %d, inventory %d, left %d\n",
            held, game.inventoryPanelActive, game.csbWaitingClickCount);
    return 0;
}

/* The square below (x,y) of a map, or -1. */
static int map_below(int map, int *x, int *y)
{
    const struct DungeonMapDesc_Compat *maps = game.world.dungeon->maps;
    const int gx = maps[map].offsetMapX + *x, gy = maps[map].offsetMapY + *y;
    for (int i = 0; i < (int)game.world.dungeon->header.mapCount; ++i) {
        const struct DungeonMapDesc_Compat *m = &maps[i];
        if (m->level != maps[map].level + 1 || gx < m->offsetMapX ||
            gy < m->offsetMapY || gx >= m->offsetMapX + m->width ||
            gy >= m->offsetMapY + m->height) continue;
        *x = gx - m->offsetMapX;
        *y = gy - m->offsetMapY;
        return i;
    }
    return -1;
}

static unsigned char *bare_floor(int map, int x, int y)
{
    const struct DungeonMapDesc_Compat *m = &game.world.dungeon->maps[map];
    unsigned char *square;
    if (x < 0 || y < 0 || x >= m->width || y >= m->height) return NULL;
    square = &game.world.dungeon->tiles[map].squareData[x * m->height + y];
    /* Corridor without things. */
    return (*square >> 5) == 1 && !(*square & 0x10) ? square : NULL;
}

/* F0267: the party sees each level that it falls through. Two open pits are
 * put above each other on ordinary floor, and the party steps into them. */
static int check_fall_views(const char *archive, const char *md5)
{
    struct PartyState_Compat *party = &game.world.party;
    M11_CsbFallViewRestore place;
    int map, x = 0, y = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0, m1 = -1, m2 = -1;
    int shown = 0, good = 1;
    unsigned char *pits[2] = {NULL, NULL};
    /* The menu's event list, as a player gets it. */
    if (dm1_v1_pc34_program(md5))
        SDL_setenv_unsafe("FIRESTAFF_TEST_DM1_NATIVE_BOOT", "1", 1);
    M11_GameView_Shutdown(&game);
    M11_GameView_Init(&game);
    if (!start(archive, md5)) return 0;
    for (map = 1; map < 10 && !pits[0]; ++map)
        for (x = 0; x < 32 && !pits[0]; ++x)
            for (y = 0; y < 32 && !pits[0]; ++y) {
                unsigned char *first = bare_floor(map, x, y), *second;
                if (!first || !bare_floor(map, x, y + 1)) continue;
                x1 = x; y1 = y;
                m1 = map_below(map, &x1, &y1);
                if (m1 < 0 || !(second = bare_floor(m1, x1, y1))) continue;
                x2 = x1; y2 = y1;
                m2 = map_below(m1, &x2, &y2);
                if (m2 < 0 || !bare_floor(m2, x2, y2)) continue;
                pits[0] = first;
                pits[1] = second;
            }
    if (!pits[0]) {
        fputs("FAIL: no floor for two pits\n", stderr);
        return 0;
    }
    --map; --x; --y; /* The loops counted once more. */
    *pits[0] = *pits[1] = (2 << 5) | 8;
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    party->mapIndex = game.world.newPartyMapIndex = map;
    party->mapX = x;
    party->mapY = y + 1;
    party->direction = 0;
    for (int i = 0; i < party->championCount; ++i) {
        party->champions[i].hp.current = party->champions[i].hp.maximum = 900;
        party->champions[i].direction = 0;
    }
    (void)M11_GameView_AdvanceIdleTick(&game);
    game.csbFallViewCount = 0;
    (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_UP);
    for (int i = 0; i < 8 && party->mapIndex == map; ++i) {
        (void)M11_GameView_PollDm1SourceCommands(&game);
        (void)M11_GameView_AdvanceIdleTick(&game);
    }
    while (M11_GameView_BeginCsbFallView(&game, &place)) {
        const int wantMap = shown ? m1 : map;
        good &= shown < 2 && party->mapIndex == wantMap &&
            party->mapX == (shown ? x1 : x) && party->mapY == (shown ? y1 : y);
        M11_GameView_Draw(&game, frame, 320, 200);
        M11_GameView_EndCsbFallView(&game, &place);
        ++shown;
    }
    if (good && shown == 2 && party->mapIndex == m2 && party->mapX == x2 &&
        party->mapY == y2) return 1;
    fprintf(stderr, "FAIL: fall from map %d %d,%d showed %d views (%d), "
            "ended on %d %d,%d, wanted %d %d,%d\n", map, x, y, shown, good,
            party->mapIndex, party->mapX, party->mapY, m2, x2, y2);
    return 0;
}

static void copy_bars(unsigned char bars[28 * 24])
{
    M11_GameView_Draw(&game, frame, 320, 200);
    for (int y = 0; y < 28; y++) memcpy(bars + y * 24, frame + y * 320 + 43, 24);
}

/* COMMAND.C F0366 spends stamina on a step without a champion redraw
 * (CHAMPION.C F0325), so the bar at the top drops at the next redraw. */
static int check_tired_step(void)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    unsigned char before[28 * 24], after[28 * 24], redrawn[28 * 24];
    struct PartyState_Compat *party = &game.world.party;
    const struct PartyState_Compat kept = *party;
    const struct DungeonMapDesc_Compat *map = &game.world.dungeon->maps[party->mapIndex];
    const unsigned char *tiles = game.world.dungeon->tiles[party->mapIndex].squareData;
    struct ChampionState_Compat *tired = &party->champions[0];
    int found = 0, late, drops, stamina;
    for (int x = 1; x < map->width - 1 && !found; x++)
        for (int y = 1; y < map->height - 1 && !found; y++)
            for (int d = 0; d < 4 && !found; d++)
                if (tiles[x * map->height + y] >> 4 == 2 &&
                    tiles[(x + dx[d]) * map->height + y + dy[d]] >> 4 == 2) {
                    party->mapX = x; party->mapY = y; party->direction = d;
                    found = 1;
                }
    if (game.inventoryPanelActive) M11_GameView_ToggleInventoryPanel(&game);
    /* F0331 redraws the champions every 64 ticks. */
    while ((game.world.gameTick & 63) > 50) (void)M11_GameView_AdvanceIdleTick(&game);
    tired->stamina.maximum = tired->stamina.current = 20;
    (void)M11_GameView_ToggleInventoryPanel(&game);
    (void)M11_GameView_ToggleInventoryPanel(&game);
    copy_bars(before);
    (void)M11_GameView_HandleInput(&game, M12_MENU_INPUT_UP);
    stamina = tired->stamina.current;
    copy_bars(after);
    (void)M11_GameView_ToggleInventoryPanel(&game);
    (void)M11_GameView_ToggleInventoryPanel(&game);
    copy_bars(redrawn);
    late = !memcmp(before, after, sizeof(before));
    drops = memcmp(after, redrawn, sizeof(after)) != 0;
    *party = kept;
    if (found && stamina < 20 && late && drops) return 1;
    fprintf(stderr, "FAIL: step found %d, stamina %d, bar late %d, drops %d\n",
            found, stamina, late, drops);
    return 0;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM1_PANELS_ARCHIVE");
    FILE *media = archive ? fopen(archive, "rb") : NULL;
    int ok;
    if (!media) return 77;
    fclose(media);
    if (argc < 2) return 1;
    M11_GameView_Init(&game);
    ok = start(archive, argv[1]);
    if (!ok) fputs("FAIL: the game did not start\n", stderr);
    if (ok && argc > 2) {
        static char save[ASSET_PATH_MAX];
        if (argv[2][0] == '/') snprintf(save, sizeof(save), "%s", argv[2]);
        else snprintf(save, sizeof(save), "%s::%s", archive, argv[2]);
        ok = check_save(save) &&
            (!game.assetLoader.atariStDm1 || check_save_checksum(save));
    } else if (ok) {
        ok = check_panels() && check_name_colors(argv[1]) && check_fireball() && check_inventory() && check_food_labels() &&
            check_bones(argv[1]) &&
            check_potion() && check_meal() && check_damage() && check_leader_marks() && check_no_damage_text(argv[1]) &&
            check_alcove() && check_front_wall() && check_thieves_eye_modern() &&
            check_wall_text(argv[1]) && check_teleporter_and_food() &&
            check_waiting_click(argv[1]) && check_tired_step() && check_fall_views(archive, argv[1]);
    }
    M11_GameView_Shutdown(&game);
    if (ok) puts("PASS: DM1 panels");
    return ok ? 0 : 1;
}
