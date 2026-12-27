/* Authentic PC34 C004 gate with its original chest, scroll and Green Gem.
 * Only approach poses are controlled. Item creation, source-record edits,
 * statistic/RNG edits and a natural map0-to-map8 route are not part of this test.
 * MOVESENS.C F0276:1618-1660/1690-1693 owns the object census and F0032
 * comparison; F0272:1191-1208 owns OnceOnly and the delayed remote effect.
 * CLIKVIEW.C F0373/F0374 and CHEST.C F0334:79-114 own the actual UI transfers. */
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define ORIGINAL_CHEST 0x2405u
#define ORIGINAL_GEM 0x2848u
#define ORIGINAL_SCROLL 0x1c0cu
#define ORIGINAL_SENSOR 253

static unsigned char frame[320 * 200];

static void pose(M11_GameViewState *s, int map, int x, int y, int direction)
{
    s->world.party.mapIndex = s->world.partyMapIndex = s->world.newPartyMapIndex = map;
    s->world.party.mapX = x;
    s->world.party.mapY = y;
    s->world.party.direction = direction;
}

static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    int result = M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 &&
             s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    (void)M11_GameView_HandlePointerButtonRelease(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 &&
             s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    return result != M11_GAME_INPUT_IGNORED;
}

static unsigned short hand(const M11_GameViewState *s)
{
    return DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
}

static int same_item(unsigned short thing, unsigned short identity)
{
    return thing != THING_NONE && thing != THING_ENDOFLIST &&
           (thing & 0x3fffu) == identity;
}

static int chain_count(const M11_GameViewState *s, unsigned short first,
                       unsigned short identity)
{
    int count = 0;
    for (int guard = 0; first != THING_NONE && first != THING_ENDOFLIST; ++guard) {
        if (guard >= 4096) return -1;
        count += same_item(first, identity);
        first = F0512_DUNGEON_GetThingNext_Compat(s->world.things, first);
    }
    return count;
}

static int square_count(const M11_GameViewState *s, int map, int x, int y,
                        unsigned short identity)
{
    return chain_count(s, F0511_DUNGEON_GetSquareFirstThing_Compat(
                             s->world.dungeon, s->world.things, map, x, y), identity);
}

/* Call only after F0334 closes the chest: its live UI cache and canonical
 * container chain are two views of one owner, not two independent owners. */
static int owners(const M11_GameViewState *s, unsigned short identity)
{
    int count = same_item(hand(s), identity);
    for (int champion = 0; champion < s->world.party.championCount; ++champion)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            count += same_item(s->world.party.champions[champion].inventory[slot], identity);
    for (int map = 0; map < s->world.dungeon->header.mapCount; ++map)
        for (int x = 0; x < s->world.dungeon->maps[map].width; ++x)
            for (int y = 0; y < s->world.dungeon->maps[map].height; ++y) {
                int matches = square_count(s, map, x, y, identity);
                if (matches < 0) return -1;
                count += matches;
            }
    for (int container = 0; container < s->world.things->containerCount; ++container) {
        if (s->world.things->containers[container].next == THING_NONE) continue;
        int matches = chain_count(s, s->world.things->containers[container].slot, identity);
        if (matches < 0) return -1;
        count += matches;
    }
    return count;
}

static int slot_click(M11_GameViewState *s, int sourceBox)
{
    int x, y, width, height;
    int valid = sourceBox >= 38
        ? M11_GameView_GetV1ChestSlotBoxZone(sourceBox - 38, &x, &y, &width, &height)
        : M11_GameView_GetV1InventorySourceSlotBoxZone(sourceBox, &x, &y, &width, &height);
    return valid && click(s, x + width / 2, 33 + y + height / 2);
}

static int store_hand_in_backpack(M11_GameViewState *s)
{
    unsigned short item = hand(s);
    if (item == THING_NONE || !s->inventoryPanelActive) return 0;
    for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot) {
        if (slot == CHAMPION_SLOT_HAND_LEFT || slot == CHAMPION_SLOT_HAND_RIGHT ||
            s->world.party.champions[0].inventory[slot] != THING_NONE)
            continue;
        int box = M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot);
        if (box >= 8 && slot_click(s, box) && hand(s) == THING_NONE &&
            same_item(s->world.party.champions[0].inventory[slot], item & 0x3fffu))
            return 1;
    }
    return 0;
}

static int take_chest_item(M11_GameViewState *s, unsigned short identity)
{
    if (!s->inventoryPanelActive || !s->v1OpenChestSlotsValid ||
        !same_item(s->v1OpenChestThing, ORIGINAL_CHEST) || hand(s) != THING_NONE)
        return 0;
    for (int slot = 0; slot < 8; ++slot)
        if (same_item(s->v1OpenChestSlots[slot], identity))
            return slot_click(s, 38 + slot) && same_item(hand(s), identity);
    return 0;
}

static int pickup_rendered_floor_item(M11_GameViewState *s, unsigned short identity)
{
    M11_Dm1FloorItemHostPresentationReceipt receipt;
    M11_GameView_Draw(s, frame, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
    return receipt.valid && receipt.floorItemLane &&
           click(s, receipt.destinationX + receipt.destinationW / 2,
                 receipt.destinationY + receipt.destinationH / 2) &&
           same_item(hand(s), identity);
}

static unsigned char square(const M11_GameViewState *s, int x, int y)
{
    return s->world.dungeon->tiles[8].squareData[
        x * s->world.dungeon->maps[8].height + y];
}

static unsigned short raw_word(const unsigned char *p)
{
    return (unsigned short)(p[0] | ((unsigned short)p[1] << 8));
}

static int door_events(const M11_GameViewState *s)
{
    int count = 0;
    for (int i = 0; i < s->world.timeline.count; ++i) {
        const struct TimelineEvent_Compat *event = &s->world.timeline.events[i];
        count += event->kind == TIMELINE_EVENT_SQUARE_STATE && event->mapIndex == 8 &&
                 event->mapX == 9 && event->mapY == 8;
    }
    return count;
}

static int exact_source_event(const M11_GameViewState *s, uint32_t when)
{
    int count = 0;
    for (int i = 0; i < s->world.timeline.count; ++i) {
        const struct TimelineEvent_Compat *event = &s->world.timeline.events[i];
        count += event->kind == TIMELINE_EVENT_SQUARE_STATE && event->mapIndex == 8 &&
                 event->mapX == 9 && event->mapY == 8 && event->aux1 == 0 &&
                 event->fireAtTick == when;
    }
    return count;
}

#define REQUIRE(expression, claim)                                                               \
    do {                                                                                         \
        if (!(expression)) {                                                                     \
            fprintf(stderr, "FAIL %s\n", claim);                                                 \
            goto done;                                                                           \
        }                                                                                        \
    } while (0)

static int run(const char *archive, int wrongCase)
{
    M11_GameViewState state;
    int result = 1;
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive) &&
                strcmp(state.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e") == 0,
            "authenticated original PC34 startup");
    {
        unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            state.world.dungeon, state.world.things, 8, 28, 0);
        const struct DungeonTeleporter_Compat *chestTeleporter = NULL;
        for (int guard = 0; thing != THING_NONE && thing != THING_ENDOFLIST && guard < 64;
             ++guard, thing = F0512_DUNGEON_GetThingNext_Compat(state.world.things, thing)) {
            if (THING_GET_TYPE(thing) == THING_TYPE_TELEPORTER &&
                THING_GET_INDEX(thing) < state.world.things->teleporterCount)
                chestTeleporter = &state.world.things->teleporters[THING_GET_INDEX(thing)];
        }
        REQUIRE(square(&state, 28, 0) == 0xb0 && chestTeleporter &&
                    chestTeleporter->scope == 3 && chestTeleporter->targetMapIndex == 8 &&
                    chestTeleporter->targetMapX == 9 && chestTeleporter->targetMapY == 7 &&
                    square(&state, 9, 7) == 0x50,
                "the original object-only teleporter carries the chest to the closed Green Gem pit");
    }
    pose(&state, 0, 10, 4, 0);
    REQUIRE(click(&state, 112, 83) && click(&state, 130, 115) &&
                state.world.party.championCount == 1,
            "ordinary IAIDO mirror recruitment");
    REQUIRE(square(&state, 28, 0) == 0xb0 &&
                square_count(&state, 8, 28, 0, ORIGINAL_CHEST) == 1 &&
                state.world.things->containers[5].slot == ORIGINAL_GEM &&
                F0512_DUNGEON_GetThingNext_Compat(state.world.things, ORIGINAL_GEM) ==
                    ORIGINAL_SCROLL &&
                F0512_DUNGEON_GetThingNext_Compat(state.world.things, ORIGINAL_SCROLL) ==
                    THING_ENDOFLIST,
            "unaltered original teleporter chest and its gem-to-scroll content chain");
    REQUIRE(owners(&state, ORIGINAL_GEM) == 1 && owners(&state, ORIGINAL_SCROLL) == 1,
            "original chest contents begin with one owner each");

    /* Walk over the original floor sensor. It activates the object-only
     * teleporter beneath the chest; the later pickup approach is controlled. */
    pose(&state, 8, 9, 10, 2);
    REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED,
            "ordinary movement activates the original Level 9 chest teleporter sensor");
    for (int wait = 0; wait < 4; ++wait)
        if (M11_GameView_AdvanceIdleTick(&state) == M11_GAME_INPUT_IGNORED) break;
    REQUIRE(state.world.things->sensors[252].value == 1 && square(&state, 28, 0) == 0xb8 &&
                square_count(&state, 8, 28, 0, ORIGINAL_CHEST) == 0 &&
                square_count(&state, 8, 9, 7, ORIGINAL_CHEST) == 1,
            "the original object-only teleporter carries the chest from (28,0) to the C004 pit at (9,7)");
    pose(&state, 8, 9, 7, 3);
    REQUIRE(pickup_rendered_floor_item(&state, ORIGINAL_CHEST) &&
                square_count(&state, 8, 9, 7, ORIGINAL_CHEST) == 0,
            "ordinary pointer pickup retrieves the original chest after its teleporter move");
    REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive && slot_click(&state, 9) &&
                same_item(state.v1OpenChestThing, ORIGINAL_CHEST) &&
                state.v1OpenChestSlotsValid,
            "ordinary action-hand equip opens the original chest");
    REQUIRE(store_hand_in_backpack(&state),
            "ordinary backpack transfer preserves the outgoing original action-hand weapon");
    REQUIRE(take_chest_item(&state, ORIGINAL_SCROLL) && click(&state, 54, 14) &&
                !state.inventoryPanelActive,
            "original chest scroll reaches the mouse hand and F0334 commits its removal");
    REQUIRE(owners(&state, ORIGINAL_SCROLL) == 1 && owners(&state, ORIGINAL_GEM) == 1 &&
                state.world.things->containers[5].slot == ORIGINAL_GEM &&
                F0512_DUNGEON_GetThingNext_Compat(state.world.things, ORIGINAL_GEM) ==
                    THING_ENDOFLIST,
            "closing the chest preserves the remaining gem and unique scroll ownership");

    const struct DungeonSensor_Compat original = state.world.things->sensors[ORIGINAL_SENSOR];
    unsigned char sensorRaw[8], gemPayload[2];
    memcpy(sensorRaw, state.world.things->rawThingData[THING_TYPE_SENSOR] +
                          ORIGINAL_SENSOR * 8, sizeof(sensorRaw));
    memcpy(gemPayload, state.world.things->rawThingData[THING_TYPE_JUNK] + 72 * 4 + 2,
           sizeof(gemPayload));
    REQUIRE(square(&state, 9, 7) == 0x50 && square(&state, 10, 7) == 0x28 &&
                square(&state, 9, 8) == 0x9c &&
                square_count(&state, 8, 9, 7, 0x0cfdu) == 1 &&
                original.sensorType == 4 && original.sensorData == 131 &&
                original.onceOnly == 1 && original.effect == 0 &&
                original.revertEffect == 0 && original.localEffect == 0 &&
                original.value == 1 && original.targetMapX == 9 && original.targetMapY == 8,
            "unaltered original closed-pit C004 and its delayed SET-to-door source record");
    REQUIRE(dm1_v1_dungeon_get_object_type_pc34(state.world.things, ORIGINAL_GEM) == 131 &&
                dm1_v1_dungeon_get_object_type_pc34(state.world.things, ORIGINAL_SCROLL) != 131,
            "canonical F0032 distinguishes the actual Green Gem from the actual scroll");
    pose(&state, 8, 10, 7, 3);
    if (wrongCase) {
        REQUIRE(door_events(&state) == 0 && click(&state, 120, 133) && hand(&state) == THING_NONE &&
                    square_count(&state, 8, 9, 7, ORIGINAL_SCROLL) == 1,
                "ordinary C02 pointer drop places the real wrong object on the front closed pit");
        if (state.world.things->sensors[ORIGINAL_SENSOR].sensorType != 4 ||
            door_events(&state) != 0 || square(&state, 9, 8) != 0x9c)
            fprintf(stderr, "wrong-scroll canonicalType=%d decodedTextIndex=%u sensorType=%u events=%d door=%02x\n",
                    dm1_v1_dungeon_get_object_type_pc34(state.world.things, ORIGINAL_SCROLL),
                    state.world.things->scrolls[12].textStringThingIndex,
                    state.world.things->sensors[ORIGINAL_SENSOR].sensorType,
                    door_events(&state), square(&state, 9, 8));
        REQUIRE(state.world.things->sensors[ORIGINAL_SENSOR].sensorType == 4 &&
                    memcmp(sensorRaw + 2, state.world.things->rawThingData[THING_TYPE_SENSOR] +
                                              ORIGINAL_SENSOR * 8 + 2, sizeof(sensorRaw) - 2) == 0 &&
                    door_events(&state) == 0 && square(&state, 9, 8) == 0x9c,
                "wrong original object leaves C004 enabled and creates no door effect");
        REQUIRE(pickup_rendered_floor_item(&state, ORIGINAL_SCROLL) &&
                    square_count(&state, 8, 9, 7, ORIGINAL_SCROLL) == 0 &&
                    owners(&state, ORIGINAL_SCROLL) == 1,
                "ordinary pointer pickup retrieves the same original scroll");
        result = 0;
        goto done;
    }
    REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive &&
                store_hand_in_backpack(&state) &&
                (state.v1OpenChestSlotsValid ||
                 (slot_click(&state, 9) && slot_click(&state, 9) && state.v1OpenChestSlotsValid)) &&
                take_chest_item(&state, ORIGINAL_GEM) &&
                click(&state, 54, 14) && !state.inventoryPanelActive,
            "ordinary chest UI exchanges the stored scroll for its original Green Gem");
    REQUIRE(state.world.things->containers[5].slot == THING_ENDOFLIST &&
                raw_word(state.world.things->rawThingData[THING_TYPE_CONTAINER] + 5 * 8 + 2) ==
                    THING_ENDOFLIST &&
                owners(&state, ORIGINAL_GEM) == 1 && owners(&state, ORIGINAL_SCROLL) == 1,
            "F0334 commits the emptied original chest without duplicating either content");

    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_CROSS_FLOOR_GEM")) {
        pose(&state, 7, 1, 2, 0);
        REQUIRE(state.world.dungeon->tiles[7].squareData[
                    1 * state.world.dungeon->maps[7].height + 1] == 0x48 &&
                    square(&state, 9, 7) == 0x50 &&
                    state.world.things->sensors[ORIGINAL_SENSOR].sensorType == 4,
                "the original map7 open pit falls onto the closed Green Gem sensor pit");
        uint32_t throwTick = state.world.gameTick;
        REQUIRE(click(&state, 100, 75) && state.world.gameTick == throwTick + 1 &&
                    hand(&state) == THING_NONE,
                "ordinary F0375 throw sends the original Green Gem into the upper-floor pit");
        int landed = 0;
        for (int wait = 0; wait < 64 && !landed; ++wait) {
            (void)M11_GameView_AdvanceIdleTick(&state);
            landed = square_count(&state, 8, 9, 7, ORIGINAL_GEM) == 1;
        }
        REQUIRE(landed && state.world.things->sensors[ORIGINAL_SENSOR].value == 1 &&
                    state.world.things->sensors[ORIGINAL_SENSOR].sensorType == 0 &&
                    owners(&state, ORIGINAL_GEM) == 1,
                "the thrown original gem crosses map7 (1,1) to map8 (9,7) and fires sensor253 once");
        for (int wait = 0; wait < 16 && (square(&state, 9, 8) & 7) != 0; ++wait)
            (void)M11_GameView_AdvanceIdleTick(&state);
        REQUIRE((square(&state, 9, 8) & 7) == 0,
                "the cross-floor Green Gem throw opens the original Door98");
        uint32_t fallTick = state.world.gameTick;
        int fallInput = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
        fprintf(stderr, "cross-floor gem party pit fall input%d tick%u->%u map%d pose%d,%d,d%d\n",
                fallInput, fallTick, state.world.gameTick, state.world.party.mapIndex,
                state.world.party.mapX, state.world.party.mapY, state.world.party.direction);
        REQUIRE(fallInput != M11_GAME_INPUT_IGNORED && state.world.party.mapIndex == 8 &&
                    state.world.party.mapX == 9 && state.world.party.mapY == 7 &&
                    square_count(&state, 8, 9, 7, ORIGINAL_GEM) == 1,
                "ordinary movement through the same original upper-floor pit lands beside the original Gem on Level 9");
        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_TURN_RIGHT) != M11_GAME_INPUT_IGNORED &&
                    M11_GameView_HandleInput(&state, M12_MENU_INPUT_TURN_RIGHT) != M11_GAME_INPUT_IGNORED &&
                    state.world.party.direction == 2,
                "ordinary turns face the opened Door98 south of the Green Gem landing");
        int doorEntry = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
        fprintf(stderr, "cross-floor gem Door98 entry input%d map%d pose%d,%d,d%d tile%02x\n",
                doorEntry, state.world.party.mapIndex, state.world.party.mapX,
                state.world.party.mapY, state.world.party.direction, square(&state, 9, 8));
        REQUIRE(doorEntry != M11_GAME_INPUT_IGNORED && state.world.party.mapIndex == 8 &&
                    state.world.party.mapX == 9 && state.world.party.mapY == 8,
                "ordinary movement enters the original gem-opened Door98");
        for (int wait = 0; wait < 4; ++wait)
            (void)M11_GameView_AdvanceIdleTick(&state);
        int doorPassage = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
        fprintf(stderr, "cross-floor gem Door98 passage input%d map%d pose%d,%d,d%d nextTile%02x tick%u\n",
                doorPassage, state.world.party.mapIndex, state.world.party.mapX,
                state.world.party.mapY, state.world.party.direction,
                state.world.dungeon->tiles[8].squareData[
                    9 * state.world.dungeon->maps[8].height + 9], state.world.gameTick);
        REQUIRE(doorPassage != M11_GAME_INPUT_IGNORED && state.world.party.mapIndex == 8 &&
                    state.world.party.mapX == 9 && state.world.party.mapY == 9,
                "ordinary movement clears the Door98 threshold onto Level 9's north side");
        REQUIRE(square_count(&state, 8, 9, 7, ORIGINAL_GEM) == 1 &&
                    owners(&state, ORIGINAL_GEM) == 1 &&
                    square(&state, 9, 8) % 8 == 0,
                "the original gem remains uniquely on the lower pit while the party completes Door98 passage");
        puts("PASS original PC34 Green Gem throw, pit return and Door98 passage");
        result = 0;
        goto done;
    }

    uint32_t tick = state.world.gameTick;
    REQUIRE(click(&state, 120, 133) && hand(&state) == THING_NONE &&
                state.world.gameTick == tick + 1 &&
                square_count(&state, 8, 9, 7, ORIGINAL_GEM) == 1 &&
                owners(&state, ORIGINAL_GEM) == 1,
            "ordinary pointer drop places exactly the real Green Gem on C004");
    if (door_events(&state) != 1 || exact_source_event(&state, tick + 1) != 1)
        fprintf(stderr, "gem canonicalType=%d decodedSubtype=%u sensorType=%u doorEvents=%d exactEvents=%d\n",
                dm1_v1_dungeon_get_object_type_pc34(state.world.things, ORIGINAL_GEM),
                state.world.things->junks[72].type,
                state.world.things->sensors[ORIGINAL_SENSOR].sensorType,
                door_events(&state), exact_source_event(&state, tick + 1));
    REQUIRE(door_events(&state) == 1 && exact_source_event(&state, tick + 1) == 1,
            "correct original object schedules exactly one source-delay SET for the real door");
    unsigned char expectedSensorRaw[8];
    memcpy(expectedSensorRaw, sensorRaw, sizeof(expectedSensorRaw));
    expectedSensorRaw[2] &= 0x80;
    REQUIRE(state.world.things->sensors[ORIGINAL_SENSOR].sensorType == 0 &&
                memcmp(expectedSensorRaw + 2,
                       state.world.things->rawThingData[THING_TYPE_SENSOR] + ORIGINAL_SENSOR * 8 + 2,
                       sizeof(expectedSensorRaw) - 2) == 0 &&
                raw_word(state.world.things->rawThingData[THING_TYPE_SENSOR] + ORIGINAL_SENSOR * 8) ==
                    state.world.things->sensors[ORIGINAL_SENSOR].next,
            "C004 OnceOnly disables decoded and canonical type while preserving all other bits");
    REQUIRE(memcmp(gemPayload, state.world.things->rawThingData[THING_TYPE_JUNK] + 72 * 4 + 2,
                   sizeof(gemPayload)) == 0 &&
                raw_word(state.world.things->rawThingData[THING_TYPE_JUNK] + 72 * 4) ==
                    state.world.things->junks[72].next,
            "drop preserves original gem payload and synchronizes its actual floor linkage");
    REQUIRE(pickup_rendered_floor_item(&state, ORIGINAL_GEM) &&
                state.world.gameTick == tick + 2 &&
                square_count(&state, 8, 9, 7, ORIGINAL_GEM) == 0 &&
                owners(&state, ORIGINAL_GEM) == 1 && door_events(&state) == 0 &&
                exact_source_event(&state, tick + 1) == 0,
            "pickup End(T+1) consumes the sole due SET without retriggering the OnceOnly sensor");
    {
        int animations = 0;
        for (int i = 0; i < state.world.timeline.count; ++i) {
            const struct TimelineEvent_Compat* event = &state.world.timeline.events[i];
            animations += event->kind == TIMELINE_EVENT_DOOR_ANIMATE &&
                event->mapIndex == 8 && event->mapX == 9 && event->mapY == 8 &&
                event->aux1 == 0 && event->fireAtTick == tick + 2;
        }
        REQUIRE(animations == 1 && (square(&state, 9, 8) & 7) == 3,
                "the one due F0244 SET becomes one F0241 opening continuation after pickup");
    }
    REQUIRE(raw_word(state.world.things->rawThingData[THING_TYPE_JUNK] + 72 * 4) ==
                    THING_ENDOFLIST && state.world.things->junks[72].next == THING_ENDOFLIST &&
                memcmp(gemPayload, state.world.things->rawThingData[THING_TYPE_JUNK] + 72 * 4 + 2,
                       sizeof(gemPayload)) == 0,
            "retrieved gem has one hand owner, detached canonical linkage and original payload");
    for (int i = 0; i < 16 && (square(&state, 9, 8) & 7) != 0; ++i)
        (void)M11_GameView_AdvanceIdleTick(&state);
    REQUIRE((square(&state, 9, 8) & 7) == 0,
            "the original delayed SET actually opens the original door");
    result = 0;
done:
    M11_GameView_Shutdown(&state);
    return result;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat status;
    if (!archive || stat(archive, &status)) {
        puts("SKIP authentic PC34 archive missing");
        return 77;
    }
    if (getenv("FIRESTAFF_TEST_DM1_CREATURE_DRAW_LIST")) {
        M11_GameViewState state;
        unsigned char rgba[M11_DM1_CREATURE_PROJECTED_MAX_W *
                           M11_DM1_CREATURE_PROJECTED_MAX_H * 4u];
        static const unsigned short things[5] = {
            0x1008u, 0x1008u, 0x1008u, 0x1009u, 0x1009u};
        static const int ordinals[5] = {0, 1, 2, 0, 1};
        M11_GameView_Init(&state);
        if (!M11_GameView_StartDm1(&state, archive)) return 1;
        state.world.party.mapIndex = 1;
        state.world.party.mapX = 7;
        state.world.party.mapY = 5;
        state.world.party.direction = 1;
        state.world.newPartyMapIndex = 1;
        if (M11_GameView_AdvanceIdleTick(&state) == M11_GAME_INPUT_IGNORED ||
            state.world.partyMapIndex != 1) return 1;
        /* Controlled camera only: F0003 has activated the real map1 groups.
         * F0115 draws three members of 0x1008, then two of 0x1009. */
        state.world.party.mapX = 0;
        state.world.party.mapY = 19;
        state.world.party.direction = 1;
        M11_GameView_Draw(&state, frame, 320, 200);
        if (M11_GameView_GetDm1CreatureDrawOverflow() ||
            M11_GameView_GetDm1CreatureDrawCount() != 5u) return 1;
        for (unsigned int i = 0; i < 5u; ++i) {
            M11_Dm1CreatureHostPresentationReceipt receipt = {0};
            unsigned int width = 0, height = 0, opaque = 0;
            if (!M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                    &state, i, &receipt, rgba, sizeof(rgba), &width, &height) ||
                !receipt.valid || receipt.groupThing != things[i] ||
                receipt.creatureOrdinal != ordinals[i] ||
                receipt.sourceMapIndex != 1 || !width || !height ||
                width != (unsigned int)receipt.destinationW ||
                height != (unsigned int)receipt.destinationH ||
                M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                    &state, i, &receipt, rgba, 1u, &width, &height)) return 1;
            for (unsigned int pixel = 0; pixel < width * height; ++pixel)
                opaque += rgba[pixel * 4u + 3u] != 0u;
            if (!opaque) return 1;
        }
        state.world.party.direction = 2;
        {
            M11_Dm1CreatureHostPresentationReceipt receipt = {0};
            unsigned int width = 0, height = 0;
            if (M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                    &state, 0, &receipt, rgba, sizeof(rgba), &width, &height))
                return 1;
        }
        M11_GameView_Shutdown(&state);
        puts("PASS original PC34 five-creature F0115 draw order and RGBA");
        return 0;
    }
    if (getenv("FIRESTAFF_TEST_DM1_GENERAL_STATIC_OWNER")) {
        M11_GameViewState state;
        unsigned char frame[320u * 200u];
        uint8_t owner[224u * 136u], previous[224u * 136u];
        unsigned changed = 0;
        M11_GameView_Init(&state);
        if (!M11_GameView_StartDm1(&state, archive)) return 1;
        for (int pose = 0; pose < 3; ++pose) {
            unsigned counts[4] = {0};
            M11_GameView_Draw(&state, frame, 320, 200);
            if (pose == 2) {
                M11_Dm1WallSensorDrawFrameReceipt sensor;
                M11_Dm1WallOrnamentHostPresentationReceipt ornament;
                unsigned excluded = 0;
                M11_GameView_GetDm1WallSensorDrawFrameReceipt(&sensor);
                M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&ornament);
                if (!sensor.valid || !sensor.count || sensor.overflow ||
                    !ornament.valid || !M11_GameView_CopyDm1ModernStaticOwnership(
                        &state, owner, sizeof(owner))) return 1;
                for (int y = ornament.destinationY; y < ornament.destinationY + ornament.height; ++y)
                    for (int x = ornament.destinationX; x < ornament.destinationX + ornament.width; ++x)
                        if (x >= 0 && x < 224 && y >= 33 && y < 169 &&
                            owner[(size_t)(y - 33) * 224u + (size_t)x] == 0u)
                            ++excluded;
                for (size_t pixel = 0; pixel < sizeof(owner); ++pixel) {
                    if (owner[pixel] > 3u) return 1;
                    ++counts[owner[pixel]];
                }
                if (!excluded || !counts[1] || !counts[2] || !counts[3]) return 1;
                break;
            }
            if (!M11_GameView_CopyDm1ModernStaticOwnership(
                    &state, owner, sizeof(owner))) {
                return 1;
            }
            for (size_t pixel = 0; pixel < sizeof(owner); ++pixel) {
                if (owner[pixel] > 3u) return 1;
                ++counts[owner[pixel]];
            }
            if (!counts[1] || !counts[2] || !counts[3]) return 1;
            if (pose) changed += memcmp(owner, previous, sizeof(owner)) != 0;
            memcpy(previous, owner, sizeof(owner));
            if (pose < 2) {
                if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_TURN_RIGHT) ==
                        M11_GAME_INPUT_IGNORED) return 1;
                for (int tick = 0; tick < 5; ++tick)
                    (void)M11_GameView_AdvanceIdleTick(&state);
            }
        }
        M11_GameView_Shutdown(&state);
        if (!changed) return 1;
        puts("PASS original PC34 static ownership across two turns and wall sensor raster");
        return 0;
    }
    /* Independent original worlds prevent a wrong-object false positive
     * from consuming OnceOnly and masking the correct-object regression. */
    int wrongResult = run(archive, 1);
    int correctResult = run(archive, 0);
    if (wrongResult || correctResult) return 1;
    puts("PASS original PC34 C004 chest/scroll/gem transfers, OnceOnly and delayed door");
    return 0;
}
