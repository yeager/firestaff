/* Original Atari ST1.2 EN fountain containers. Controlled authentic mirror,
 * HoC item and fountain approaches only; this is not a natural route proof.
 * CLIKVIEW.C F0377:419-423 gates bare-hand drinking to MEDIA720, while
 * F0377:480-496 fills held containers; PANEL.C F0349 consumes their raw
 * records. Native G0193 is the selected MEDIA009 C558 BE16 at offset3206. */
#include "m11_game_view.h"
#include "memory_combat_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "menu_startup_m12.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_atari_st_graphics_dat.h"
#include "dm1_v1_fountain_interaction_pc34_compat.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320 * 200];
static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    int result = M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    return result != M11_GAME_INPUT_IGNORED;
}
static int start(M11_GameViewState *s, const char *archive, const char *version)
{
    M12_StartupMenuState menu;
    M12_StartupMenuInitOptions options = {0};
    options.skipScreenshotGalleryScan = 1;
    M12_StartupMenu_InitWithOptions(&menu, archive, "dm1", &options);
    int v = M12_AssetStatus_FindVersionIndex("dm1", version), ok = 0;
    if (v >= 0 && M12_AssetStatus_GetVersion(&menu.assetStatus, "dm1", v)->matched) {
        menu.selectedIndex = menu.activatedIndex = 0;
        menu.launchRequested = 1;
        menu.gameOptions[0].architectureIndex = M12_ARCH_ATARI_ST;
        menu.gameOptions[0].versionIndex = v;
        menu.gameOptions[0].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
        ok = M11_GameView_OpenSelectedMenuEntry(s, &menu) &&
             strcmp(s->bootAssetMd5, M12_AssetStatus_GetVersionSourceMd5("dm1", v)) == 0;
    }
    M12_StartupMenu_Destroy(&menu);
    return ok;
}
static int source(M11_GameViewState *s, const char *name, struct ChampionState_Compat *out,
                  int *ordinal)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    for (int x = 0; x < s->world.dungeon->maps[0].width; ++x)
        for (int y = 0; y < s->world.dungeon->maps[0].height; ++y) {
            unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,
                                                                        s->world.things, 0, x, y);
            for (int g = 0; g < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++g) {
                if (THING_GET_TYPE(t) == 3 &&
                    s->world.things->sensors[THING_GET_INDEX(t)].sensorType == 127) {
                    int c = THING_GET_CELL(t), X = x + dx[c], Y = y + dy[c];
                    if (X >= 0 && Y >= 0 && X < s->world.dungeon->maps[0].width &&
                        Y < s->world.dungeon->maps[0].height) {
                        unsigned short q = F0511_DUNGEON_GetSquareFirstThing_Compat(
                            s->world.dungeon, s->world.things, 0, X, Y);
                        for (int h = 0; h < 4096 && q != THING_NONE && q != THING_ENDOFLIST; ++h) {
                            if (THING_GET_TYPE(q) == 2 &&
                                F0607_CHAMPION_ParseMirrorTextString_Compat(
                                    s->world.things, THING_GET_INDEX(q), out) &&
                                memcmp(out->name, name, strlen(name)) == 0 &&
                                out->name[strlen(name)] == ' ') {
                                s->world.party.mapIndex = 0;
                                s->world.party.mapX = X;
                                s->world.party.mapY = Y;
                                s->world.party.direction = (c + 2) & 3;
                                s->world.partyMapIndex = 0;
                                s->world.newPartyMapIndex = 0;
                                *ordinal = s->world.things->sensors[THING_GET_INDEX(t)].sensorData;
                                return 1;
                            }
                            q = F0512_DUNGEON_GetThingNext_Compat(s->world.things, q);
                        }
                    }
                }
                t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
            }
        }
    return 0;
}
static void pose(M11_GameViewState *s, int map, int x, int y, int direction)
{
    s->world.party.mapIndex = s->world.partyMapIndex = s->world.newPartyMapIndex = map;
    s->world.party.mapX = x;
    s->world.party.mapY = y;
    s->world.party.direction = direction;
}
static unsigned short hand(const M11_GameViewState *s)
{
    return DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
}
static int item_is(unsigned short thing, unsigned short identity)
{
    return thing != THING_NONE && thing != THING_ENDOFLIST &&
           (thing & 0x3fffu) == (identity & 0x3fffu);
}
static int owners(const M11_GameViewState *s, unsigned short identity)
{
    int count = item_is(hand(s), identity);
    for (int c = 0; c < s->world.party.championCount; ++c)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            count += item_is(s->world.party.champions[c].inventory[slot], identity);
    for (int m = 0; m < s->world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < s->world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < s->world.dungeon->maps[m].height; ++y) {
                unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    s->world.dungeon, s->world.things, m, x, y);
                for (int guard = 0; t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
                    if (guard >= 4096) return -1;
                    count += item_is(t, identity);
                    t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
                }
            }
    return count;
}
static int click_slot(M11_GameViewState *s, int slot)
{
    int box = M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot);
    int x, y, w, h;
    return box >= 8 && M11_GameView_GetV1InventorySourceSlotBoxZone(box, &x, &y, &w, &h) &&
           click(s, x + w / 2, 33 + y + h / 2);
}
static int store_hand(M11_GameViewState *s)
{
    unsigned short item = hand(s);
    for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot) {
        if (slot == CHAMPION_SLOT_HAND_LEFT || slot == CHAMPION_SLOT_HAND_RIGHT ||
            s->world.party.champions[0].inventory[slot] != THING_NONE) continue;
        if (click_slot(s, slot) && hand(s) == THING_NONE &&
            s->world.party.champions[0].inventory[slot] == item) return 1;
    }
    return 0;
}
static int fountain_zone(M11_GameViewState *s, int *x, int *y, int *w, int *h)
{
    pose(s, 1, 18, 26, 0);
    M11_GameView_Draw(s, frame, 320, 200);
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, 1, 18, 25);
    int found = 0;
    for (int guard = 0; guard < 64 && t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
        if (t == 0x8c0a) {
            const struct DungeonSensor_Compat *sensor = &s->world.things->sensors[10];
            const unsigned char *raw = s->world.things->rawThingData[THING_TYPE_SENSOR] + 10 * 8;
            found = sensor->sensorType == 4 && sensor->sensorData == 125 &&
                    sensor->ornamentOrdinal == 3 && raw[2] == 0x84 && raw[3] == 0x3e &&
                    s->ornamentCacheSourceValid[1] && s->wallOrnamentIndices[1][2] == 35;
        }
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return found && M11_GameView_GetD1CWallOrnamentZone(s, x, y, w, h);
}
#define REQUIRE(expression, claim)                                                               \
    do {                                                                                        \
        if (!(expression)) {                                                                    \
            fprintf(stderr, "FAIL %s\n", claim);                                               \
            goto done;                                                                          \
        }                                                                                       \
    } while (0)

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_ATARI_ST_ARCHIVE");
    struct stat status;
    if (!archive || stat(archive, &status)) {
        puts("SKIP authentic Atari ST1.2 EN archive missing");
        return 77;
    }
    M11_GameViewState s;
    M11_GameView_Init(&s);
    int result = 1, ordinal, flaskSlot = -1, x, y, w, h, weightBefore, weightAfter;
    struct ChampionState_Compat original;
    unsigned short flask = THING_NONE;
    REQUIRE(start(&s, archive, "st12-en") &&
                strcmp(s.bootAssetMd5, "9ce2eaf7a9e78620e3f17594437caffa") == 0 &&
                s.assetLoader.atariStDm1,
            "M12 pins the selected original ST1.2 EN graphics owner");
    unsigned char metadata[4720];
    DM1_V1_AtariStGraphicsDat graphics;
    REQUIRE(dm1_v1_atari_st_graphics_open(s.assetLoader.atariStData,
                (size_t)s.assetLoader.atariStDataSize, &graphics) &&
                dm1_v1_atari_st_graphics_read(&graphics, 558, metadata, sizeof(metadata)) ==
                    (int)sizeof(metadata) && metadata[3206] == 0 && metadata[3207] == 35,
            "selected native C558 owns its actual BE16 G0193 fountain35");
    REQUIRE(source(&s, "WUUF", &original, &ordinal) &&
                M11_GameView_GetFrontMirrorOrdinal(&s) == ordinal &&
                click(&s, 112, 83) && s.candidateMirrorPanelActive &&
                click(&s, 130, 115) && s.world.party.championCount == 1,
            "ordinary C127/C040 recruits the real WUUF from the selected native dungeon");
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
        unsigned short item = s.world.party.champions[0].inventory[slot];
        if (item != THING_NONE && item != THING_ENDOFLIST &&
            THING_GET_TYPE(item) == THING_TYPE_POTION &&
            s.world.things->potions[THING_GET_INDEX(item)].type == 20) {
            flask = item;
            flaskSlot = slot;
            break;
        }
    }
    REQUIRE(flaskSlot >= 0 && owners(&s, flask) == 1 && hand(&s) == THING_NONE,
            "accepted WUUF owns his original empty flask without a fabricated object");
    int waterBefore = s.world.party.champions[0].water;
    int foodBefore = s.world.party.champions[0].food;
    unsigned short hpBefore = s.world.party.champions[0].hp.current;
    unsigned short loadBefore = s.world.party.champions[0].load;
    REQUIRE(waterBefore < 2048 && fountain_zone(&s, &x, &y, &w, &h),
            "actual early leader is not full and the unchanged native fountain has a source hitbox");
    (void)click(&s, x + w / 2, 33 + y + h / 2);
    REQUIRE(s.world.party.champions[0].water == waterBefore &&
                s.world.party.champions[0].food == foodBefore &&
                s.world.party.champions[0].hp.current == hpBefore &&
                s.world.party.champions[0].load == loadBefore && hand(&s) == THING_NONE,
            "early Atari bare-hand fountain input cannot use the late MEDIA720 direct drink");

    pose(&s, 0, 4, 15, 0);
    unsigned short skin = F0513_DUNGEON_GetSquareFirstObject_Compat(
        s.world.dungeon, s.world.things, 0, 4, 15);
    REQUIRE(skin != THING_NONE && skin != THING_ENDOFLIST &&
                THING_GET_TYPE(skin) == THING_TYPE_JUNK &&
                s.world.things->junks[THING_GET_INDEX(skin)].chargeCount == 3 &&
                M11_GameView_HandleInput(&s, M12_MENU_INPUT_PICKUP_ITEM) == M11_GAME_INPUT_REDRAW &&
                hand(&s) == skin && owners(&s, skin) == 1 &&
                click(&s, 54, 14) && s.inventoryPanelActive,
            "ordinary pickup and inventory input expose the original charged HoC waterskin");
    unsigned char *skinRaw = s.world.things->rawThingData[THING_TYPE_JUNK] + THING_GET_INDEX(skin) * 4;
    unsigned char skinPayload = skinRaw[2], skinLowBits = skinRaw[3] & 0x3f;
    for (int remaining = 2; remaining >= 0; --remaining) {
        REQUIRE(click(&s, 64, 54) && hand(&s) == skin &&
                    s.world.things->junks[THING_GET_INDEX(skin)].chargeCount == remaining &&
                    (skinRaw[3] >> 6) == remaining &&
                    DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&s) ==
                        M11_GameView_GetObjectIconIndexForThing(&s, skin) &&
                    DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&s) ==
                        (remaining ? DM1_V1_ICON_JUNK_WATERSKIN : DM1_V1_ICON_JUNK_WATER),
                "ordinary mouth input drains one real canonical waterskin charge at a time");
    }
    REQUIRE(click(&s, 54, 14) && !s.inventoryPanelActive && fountain_zone(&s, &x, &y, &w, &h) &&
                dm1_v1_dungeon_get_object_weight_f0140_pc34(s.world.things, skin, &weightBefore),
            "genuine drained waterskin reaches the actual source fountain");
    loadBefore = s.world.party.champions[0].load;
    (void)click(&s, x + w / 2, 33 + y + h / 2);
    /* OBJECT.C F0033:189-196 adds one to C008_WATER while charged:
     * the source full waterskin cursor is C009, not the empty C008. */
    REQUIRE(s.world.things->junks[THING_GET_INDEX(skin)].chargeCount == 3 &&
                (skinRaw[3] >> 6) == 3 && skinRaw[2] == skinPayload &&
                (skinRaw[3] & 0x3f) == skinLowBits && hand(&s) == skin && owners(&s, skin) == 1 &&
                dm1_v1_dungeon_get_object_weight_f0140_pc34(s.world.things, skin, &weightAfter) &&
                weightAfter == weightBefore + 6 && s.world.party.champions[0].load == loadBefore + 6 &&
                DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&s) ==
                    DM1_V1_ICON_JUNK_WATERSKIN,
            "native fountain fills decoded/raw waterskin and real weight/load/cursor without changing identity");
    REQUIRE(click(&s, 54, 14) && s.inventoryPanelActive && click(&s, 64, 54) &&
                hand(&s) == skin && s.world.things->junks[THING_GET_INDEX(skin)].chargeCount == 2 &&
                (skinRaw[3] >> 6) == 2 && owners(&s, skin) == 1,
            "the original fountain-filled waterskin is actually drinkable through the normal mouth");
    REQUIRE(store_hand(&s) && click_slot(&s, flaskSlot) && hand(&s) == flask &&
                click(&s, 54, 14) && !s.inventoryPanelActive && fountain_zone(&s, &x, &y, &w, &h),
            "ordinary inventory preserves waterskin and retrieves WUUF's same original empty flask");
    unsigned char *flaskRaw = s.world.things->rawThingData[THING_TYPE_POTION] + THING_GET_INDEX(flask) * 4;
    unsigned char power = flaskRaw[2], flags = flaskRaw[3] & 0x80;
    REQUIRE((flaskRaw[3] & 0x7f) == 20 &&
                dm1_v1_dungeon_get_object_weight_f0140_pc34(s.world.things, flask, &weightBefore),
            "original flask remains canonically empty before the real fountain fill");
    loadBefore = s.world.party.champions[0].load;
    (void)click(&s, x + w / 2, 33 + y + h / 2);
    REQUIRE(s.world.things->potions[THING_GET_INDEX(flask)].type == 15 &&
                (flaskRaw[3] & 0x7f) == 15 && flaskRaw[2] == power && (flaskRaw[3] & 0x80) == flags &&
                hand(&s) == flask && owners(&s, flask) == 1 &&
                dm1_v1_dungeon_get_object_weight_f0140_pc34(s.world.things, flask, &weightAfter) &&
                weightAfter == weightBefore + 2 && s.world.party.champions[0].load == loadBefore + 2 &&
                DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&s) == 163,
            "native fountain fills the original raw/decoded water flask and its real load/cursor");
    REQUIRE(click(&s, 54, 14) && s.inventoryPanelActive && click(&s, 64, 54) &&
                s.world.things->potions[THING_GET_INDEX(flask)].type == 20 &&
                (flaskRaw[3] & 0x7f) == 20 && flaskRaw[2] == power && (flaskRaw[3] & 0x80) == flags &&
                hand(&s) == flask && owners(&s, flask) == 1 &&
                DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&s) == 195 &&
                owners(&s, skin) == 1,
            "ordinary mouth drinks actual fountain water and retains the same canonical empty flask");
    puts("PASS original Atari ST1.2 EN fountain waterskin/flask fill and drink, early bare-hand policy");
    result = 0;
done:
    M11_GameView_Shutdown(&s);
    return result;
}
