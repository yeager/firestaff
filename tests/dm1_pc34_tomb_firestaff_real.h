/* Native Tomb/Firestaff continuation from the verified Tomb arrival.
 * Include only after the actual campaign reaches PC34 map6 (27,26,d1), and
 * only after the current entry inventory has been proved. Locks and pickups
 * require their original identities and normal UI/runtime actions.
 *
 * Dependencies provided by the campaign test: M11_GameViewState, `frame`,
 * click(), chain_has(), dm1fd_inventory_has_thing(), dm1cavern_owners(),
 * dm1gem_store(), dm1heal_open_inventory(), dm1heal_close_inventory(),
 * dm1heal_click_slot(), dm1fd_walk_with_native_route_combat(),
 * dm1fd_face_with_test_refill(), dm1fd_test_refill_idle_tick(), and the
 * normal PC34 runtime/UI headers. No helper below writes map, party pose,
 * inventory, sensor, door or timeline state directly.
 */
#ifndef DM1_PC34_TOMB_FIRESTAFF_REAL_H
#define DM1_PC34_TOMB_FIRESTAFF_REAL_H

#define DM1_TOMB_ROUTE_FIRESTAFF_RETRIEVED 2

typedef struct Dm1Pc34TombFirestaffEvidence {
    unsigned raLocksOpened;
    unsigned short raKeysSpent[4];
    unsigned char rubyDangerTriggered;
    unsigned char finalRaRecovered;
    unsigned char finalRaLockOpened;
    unsigned char masterLockOpened;
    unsigned char originalFirestaffRetrieved;
} Dm1Pc34TombFirestaffEvidence;

static int dm1_tomb_find_original_door(
    M11_GameViewState *s, int x, int y, unsigned short *outThing)
{
    unsigned short thing;
    int found = 0;
    if (!s || !outThing || s->world.party.mapIndex != 6 || x < 0 || y < 0 ||
        x >= s->world.dungeon->maps[6].width ||
        y >= s->world.dungeon->maps[6].height)
        return 0;
    if (((s->world.dungeon->tiles[6].squareData[
             x * s->world.dungeon->maps[6].height + y] >> 5) & 7u) !=
        DUNGEON_ELEMENT_DOOR)
        return 0;
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, 6, x, y);
    for (int guard = 0; thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
        if (guard >= 64) return 0;
        if (THING_GET_TYPE(thing) == THING_TYPE_DOOR) {
            *outThing = thing;
            ++found;
        }
        thing = F0512_DUNGEON_GetThingNext_Compat(s->world.things, thing);
    }
    return found == 1;
}

static int dm1_tomb_find_inventory_slot(
    M11_GameViewState *s, unsigned short identity, int *outHero, int *outSlot)
{
    if (!s || !outHero || !outSlot) return 0;
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) ==
                (identity & 0x3fffu)) {
                *outHero = hero;
                *outSlot = slot;
                return 1;
            }
    return 0;
}

static int dm1_tomb_ready_real_key(
    M11_GameViewState *s, unsigned char *fb,
    unsigned short key, int expectedIcon)
{
    unsigned short held;
    int hero = -1, slot = -1;
    if (!s || !fb || dm1cavern_owners(s, key) != 1 ||
        M11_GameView_GetObjectIconIndexForThing(s, key) != expectedIcon)
        return 0;
    held = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if ((held & 0x3fffu) == (key & 0x3fffu)) return 1;
    if (held != THING_NONE && held != THING_ENDOFLIST && !dm1gem_store(s, fb))
        return 0;
    if (!dm1_tomb_find_inventory_slot(s, key, &hero, &slot) ||
        !dm1heal_open_inventory(s, fb, hero) ||
        !dm1heal_click_slot(s, fb, slot) ||
        !dm1heal_close_inventory(s, fb, hero))
        return 0;
    return (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) ==
            (key & 0x3fffu) && dm1cavern_owners(s, key) == 1;
}

/* The sensor index, target door and wall approach are all passed explicitly
 * from the local PC34 audit. Door identity is discovered on the loaded square,
 * logged with its native typed Thing value, and required to stay attached after
 * the C004 event; no assumed door-array index is baked into this prototype. */
static int dm1_tomb_use_original_key_lock(
    M11_GameViewState *s, unsigned char *fb,
    unsigned short key, int icon, int expectedOnce, int sensorIndex,
    unsigned short sensorHandle, int wallX, int wallY,
    int approachX, int approachY, int approachDirection,
    int doorX, int doorY)
{
    struct DungeonSensor_Compat *sensor;
    unsigned short originalDoor = THING_NONE;
    unsigned char *doorTile;
    int zoneX = 0, zoneY = 0, zoneW = 0, zoneH = 0;
    if (!s || !fb || sensorIndex < 0 || sensorIndex >= s->world.things->sensorCount ||
        s->world.party.mapIndex != 6)
        return 0;
    sensor = &s->world.things->sensors[sensorIndex];
    doorTile = &s->world.dungeon->tiles[6].squareData[
        doorX * s->world.dungeon->maps[6].height + doorY];
    if (!dm1_tomb_find_original_door(s, doorX, doorY, &originalDoor) ||
        ((*doorTile & 7u) != 4u) ||
        !chain_has(s, 6, wallX, wallY, sensorHandle) ||
        sensor->sensorType != 4 || sensor->sensorData != icon ||
        !!sensor->onceOnly != !!expectedOnce || sensor->localEffect ||
        sensor->effect != DM1_EFFECT_SET ||
        sensor->value != 1 || sensor->targetMapX != doorX ||
        sensor->targetMapY != doorY ||
        !dm1fd_inventory_has_thing(s, key) || dm1cavern_owners(s, key) != 1)
        return 0;

    if (!dm1fd_walk_with_native_route_combat(s, fb, 6, approachX, approachY) ||
        s->world.party.mapIndex != 6 || s->world.party.mapX != approachX ||
        s->world.party.mapY != approachY ||
        !dm1fd_face_with_test_refill(s, approachDirection) ||
        !dm1_tomb_ready_real_key(s, fb, key, icon))
        return 0;

    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(
            s, &zoneX, &zoneY, &zoneW, &zoneH) || zoneW <= 0 || zoneH <= 0 ||
        !click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2))
        return 0;
    if (dm1cavern_owners(s, key) != 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        sensor->sensorType != (expectedOnce ? 0 : 4))
        return 0;
    for (int wait = 0; wait < 32 && (*doorTile & 7u) != 0; ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    if (((*doorTile >> 5) & 7u) != DUNGEON_ELEMENT_DOOR ||
        (*doorTile & 7u) != 0 || !chain_has(s, 6, doorX, doorY, originalDoor))
        return 0;
    fprintf(stderr,
        "TOMB_KEY_LOCK sensor%d handle%04x key%04x icon%d targetDoor%04x/index%d at6:%d,%d open tick%u\n",
        sensorIndex, sensorHandle, key, icon, originalDoor,
        THING_GET_INDEX(originalDoor), doorX, doorY,
        s->world.gameTick);
    return 1;
}

static int dm1_tomb_pickup_original_alcove_item(
    M11_GameViewState *s, unsigned char *fb,
    int wallX, int wallY, unsigned short item, int icon,
    int approachX, int approachY, int approachDirection)
{
    M11_Dm1FloorItemHostPresentationReceipt receipt;
    if (!s || !fb || s->world.party.mapIndex != 6 ||
        M11_GameView_GetObjectIconIndexForThing(s, item) != icon ||
        !dm1fd_walk_with_native_route_combat(s, fb, 6, approachX, approachY) ||
        s->world.party.mapX != approachX || s->world.party.mapY != approachY ||
        !dm1fd_face_with_test_refill(s, approachDirection) ||
        !chain_has(s, 6, wallX, wallY, item) || dm1cavern_owners(s, item) != 1)
        return 0;
    /* The original RA alcove also contains five scrolls. A presentation
     * receipt identifies pixels, not the selected Thing. Use ordinary clicks
     * and retain each actual wall scroll until the requested item is selected. */
    for (int attempt = 0; attempt < 16; ++attempt) {
        unsigned short visible[32];
        int count = 0, matched = 0;
        unsigned short link = F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon, s->world.things, 6, wallX, wallY);
        while (link != THING_NONE && link != THING_ENDOFLIST) {
            if (count >= 32) return 0;
            visible[count++] = link;
            link = F0512_DUNGEON_GetThingNext_Compat(s->world.things, link);
        }
        if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
            !chain_has(s, 6, wallX, wallY, item) || dm1cavern_owners(s, item) != 1)
            return 0;
        M11_GameView_Draw(s, fb, 320, 200);
        M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&receipt);
        if (!receipt.valid || receipt.floorItemLane ||
            !receipt.destinationPixelsChanged || receipt.destinationW <= 0 ||
            receipt.destinationH <= 0 ||
            !click(s, receipt.destinationX + receipt.destinationW / 2,
                   receipt.destinationY + receipt.destinationH / 2))
            return 0;
        unsigned short held = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
        if (held == THING_NONE || held == THING_ENDOFLIST) return 0;
        for (int i = 0; i < count; ++i)
            if ((visible[i] & 0x3fffu) == (held & 0x3fffu)) ++matched;
        if (matched != 1 || chain_has(s, 6, wallX, wallY, held) ||
            dm1cavern_owners(s, held) != 1 ||
            ((held & 0x3fffu) != (item & 0x3fffu) &&
             THING_GET_TYPE(held) != THING_TYPE_SCROLL) ||
            !dm1gem_store(s, fb) || !dm1fd_inventory_has_thing(s, held) ||
            dm1cavern_owners(s, held) != 1)
            return 0;
        fprintf(stderr,
            "TOMB_ALCOVE_PICKUP thing%04x wanted%04x wall6:%d,%d owner1 tick%u\n",
            held, item, wallX, wallY, s->world.gameTick);
        if ((held & 0x3fffu) == (item & 0x3fffu)) return 1;
    }
    return 0;
}

/* The Danger passage has an ordinary door at23,1 before the scroll-room
 * button. Use its actual typed button and the same rendered D1C input as
 * the existing PC34 Door125 probe; do not make a blocked tile walkable. */
static int dm1_tomb_open_danger_corridor_door_real(M11_GameViewState *s, unsigned char *fb)
{
    unsigned short original = THING_NONE;
    unsigned char *tile = &s->world.dungeon->tiles[6].squareData[
        23 * s->world.dungeon->maps[6].height + 1];
    if (!dm1_tomb_find_original_door(s, 23, 1, &original)) return 0;
    fprintf(stderr, "TOMB_DANGER_DOOR before%02x thing%04x button%d tick%u\n",
        *tile, original, s->world.things->doors[THING_GET_INDEX(original)].button,
        s->world.gameTick);
    if ((*tile & 7u) == 0) return 1;
    if ((*tile & 7u) != 4 ||
        !s->world.things->doors[THING_GET_INDEX(original)].button ||
        !dm1fd_walk_with_native_route_combat(s, fb, 6, 22, 1) ||
        s->world.party.mapX != 22 || s->world.party.mapY != 1 ||
        !dm1fd_face_with_test_refill(s, 1) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return 0;
    M11_GameView_Draw(s, fb, 320, 200);
    if (!dm1heal_click(s, fb, 167, 81)) return 0;
    for (int wait = 0; wait < 64 && (*tile & 7u) != 0; ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    if ((*tile & 7u) != 0 || !chain_has(s, 6, 23, 1, original)) return 0;
    fprintf(stderr, "TOMB_DANGER_DOOR open thing%04x tick%u\n", original, s->world.gameTick);
    return 1;
}

/* Original PC34 C001 sensor331 at27,5 toggles fakewall28,5. The wall
 * face is cell0: approach27,4 facing south. RA-alcove sensor538 is inactive
 * and must not be used as an invented room-opening action. */
static int dm1_tomb_open_ra_scroll_room_real(M11_GameViewState *s, unsigned char *fb)
{
    struct DungeonSensor_Compat *button = &s->world.things->sensors[331];
    unsigned char *target = &s->world.dungeon->tiles[6].squareData[
        28 * s->world.dungeon->maps[6].height + 5];
    int x = 0, y = 0, w = 0, h = 0;
    if (!chain_has(s, 6, 27, 5, 0x0d4bu) || button->sensorType != 1 ||
        button->sensorData != 0 || button->onceOnly || button->localEffect ||
        button->effect != DM1_EFFECT_TOGGLE || button->targetMapX != 28 ||
        button->targetMapY != 5 || (*target >> 5) != DUNGEON_ELEMENT_FAKEWALL ||
        (*target & 4u) ||
        !dm1fd_walk_with_native_route_combat(s, fb, 6, 27, 4) ||
        s->world.party.mapX != 27 || s->world.party.mapY != 4 ||
        !dm1fd_face_with_test_refill(s, 2) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return 0;
    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
        w <= 0 || h <= 0 || !click(s, x + w / 2, 33 + y + h / 2))
        return 0;
    for (int wait = 0; wait < 16 && !(*target & 4u); ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    if (!(*target & 4u) || button->sensorType != 1 ||
        dm1cavern_owners(s, 0x287au) != 1 ||
        !chain_has(s, 6, 28, 8, 0x287au))
        return 0;
    fprintf(stderr, "TOMB_SCROLL_ROOM button331 target28,5 open tick%u\n", s->world.gameTick);
    return 1;
}

static int dm1_pc34_tomb_three_ra_ruby_final_ra_firestaff_real(
    M11_GameViewState *s, unsigned char *fb,
    unsigned short level9RaKey, Dm1Pc34TombFirestaffEvidence *evidence)
{
    const unsigned short raKeys[3] = {0x28feu, level9RaKey, 0x28a8u};
    static const int raSensorIndex[3] = {649, 201, 276};
    static const unsigned short raSensorHandle[3] = {0x8e89u, 0x8cc9u, 0x8d14u};
    static const int wallY[3] = {22, 19, 14};
    static const int approachY[3] = {23, 20, 15};
    static const int doorY[3] = {22, 19, 14};
    int masterSide = -1;
    if (!s || !fb || !evidence ||
        (level9RaKey & 0x3fffu) != 0x2850u ||
        s->world.party.mapIndex != 6 || s->world.party.mapX != 27 ||
        s->world.party.mapY != 26 || s->world.party.direction != 1)
        return 0;
    memset(evidence, 0, sizeof(*evidence));
    const unsigned short entryKeys[5] = {
        0x28feu, level9RaKey, 0x28a8u, 0x28a7u, 0x2913u
    };
    for (int i = 0; i < 5; ++i)
        if (!dm1fd_inventory_has_thing(s, entryKeys[i]) ||
            dm1cavern_owners(s, entryKeys[i]) != 1)
            return 0;
    if (!dm1fd_inventory_has_thing(s, 0x141eu) ||
        dm1cavern_owners(s, 0x141eu) != 1 ||
        dm1cavern_owners(s, 0x287au) != 1 ||
        chain_has(s, 6, 28, 8, 0x287au) == 0 ||
        M11_GameView_GetObjectIconIndexForThing(s, 0x287au) != 190)
        return 0;

    /* Ian Clark: spend the three carried RA Keys, then the Ruby Key at
     * Danger, retrieve the additional RA Key, and use it at the fourth lock. */
    for (int i = 0; i < 3; ++i) {
        if (!dm1fd_walk_with_native_route_combat(
                s, fb, 6, 27, approachY[i])) {
            fprintf(stderr,
                "TOMB_RA_FAIL reached%d nextSensor%d current6:%d,%d,d%d\n",
                evidence->raLocksOpened, raSensorIndex[i],
                s->world.party.mapX, s->world.party.mapY,
                s->world.party.direction);
            return 0;
        }
        if (!dm1_tomb_use_original_key_lock(s, fb, raKeys[i], 190, 1,
                raSensorIndex[i], raSensorHandle[i], 27, wallY[i],
                27, approachY[i], 0, 26, doorY[i])) {
            fprintf(stderr,
                "TOMB_RA_FAIL lock%d sensor%d current6:%d,%d,d%d\n",
                i, raSensorIndex[i], s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction);
            return 0;
        }
        evidence->raKeysSpent[i] = raKeys[i];
        ++evidence->raLocksOpened;
        for (int key = i + 1; key < 5; ++key)
            if (!dm1fd_inventory_has_thing(s, entryKeys[key]) ||
                dm1cavern_owners(s, entryKeys[key]) != 1)
                return 0;
    }

    if (!dm1_tomb_use_original_key_lock(s, fb, 0x28a7u, 189, 0,
            314, 0x8d3au, 3, 4, 3, 5, 0, 4, 4)) {
        fprintf(stderr, "TOMB_RUBY_DANGER_FAIL current6:%d,%d,d%d\n",
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction);
        return 0;
    }
    evidence->rubyDangerTriggered = 1;
    if (dm1cavern_owners(s, 0x28a7u) != 0 ||
        !dm1_tomb_open_danger_corridor_door_real(s, fb) ||
        !dm1_tomb_open_ra_scroll_room_real(s, fb) ||
        !dm1_tomb_pickup_original_alcove_item(s, fb, 28, 8, 0x287au, 190,
                                               28, 7, 2)) {
        fprintf(stderr, "TOMB_FINAL_RA_PICKUP_FAIL current6:%d,%d,d%d\n",
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction);
        return 0;
    }
    evidence->finalRaRecovered = 1;
    if (!dm1_tomb_use_original_key_lock(s, fb, 0x287au, 190, 1,
            149, 0x0c95u, 3, 7, 3, 6, 2, 2, 7)) {
        fprintf(stderr, "TOMB_FINAL_RA_LOCK_FAIL current6:%d,%d,d%d\n",
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction);
        return 0;
    }
    evidence->raKeysSpent[3] = 0x287au;
    ++evidence->raLocksOpened;
    evidence->finalRaLockOpened = 1;
    if (evidence->raLocksOpened != 4 ||
        dm1cavern_owners(s, 0x28feu) != 0 ||
        dm1cavern_owners(s, level9RaKey) != 0 ||
        dm1cavern_owners(s, 0x28a8u) != 0 ||
        dm1cavern_owners(s, 0x287au) != 0 ||
        dm1fd_inventory_has_thing(s, 0x28feu) ||
        dm1fd_inventory_has_thing(s, level9RaKey) ||
        dm1fd_inventory_has_thing(s, 0x28a8u) ||
        dm1fd_inventory_has_thing(s, 0x287au) ||
        dm1fd_inventory_has_thing(s, 0x2913u) == 0 ||
        dm1cavern_owners(s, 0x2913u) != 1 ||
        dm1fd_inventory_has_thing(s, 0x141eu) == 0 ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return 0;

    /* The Master lock may be approached from either genuine side. Only use
     * a side reached by live movement, and report a blocked route without a
     * partial-success code or any staged state. */
    if (dm1fd_walk_with_native_route_combat(s, fb, 6, 16, 16))
        masterSide = 1;
    else if (dm1fd_walk_with_native_route_combat(s, fb, 6, 12, 16))
        masterSide = 0;
    if (masterSide < 0) {
        fprintf(stderr,
            "TOMB_MASTER_APPROACH_BLOCKED after4RA RubyDoor current6:%d,%d,d%d\n",
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction);
        return 0;
    }

    if (masterSide) {
        if (!dm1_tomb_use_original_key_lock(s, fb, 0x2913u, 191, 1,
                183, 0x4cb7u, 15, 16, 16, 16, 3, 15, 15))
            return 0;
    } else if (!dm1_tomb_use_original_key_lock(s, fb, 0x2913u, 191, 1,
                668, 0xce9cu, 13, 16, 12, 16, 1, 13, 15)) {
        return 0;
    }
    evidence->masterLockOpened = 1;
    if (dm1cavern_owners(s, 0x28a7u) != 0 ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return 0;

    if (!dm1fd_walk_with_native_route_combat(s, fb, 6, 14, 15) ||
        !dm1fd_face_with_test_refill(s, 2) ||
        !chain_has(s, 6, 14, 16, 0x1467u) ||
        dm1cavern_owners(s, 0x1467u) != 1)
        return 0;
    M11_Dm1FloorItemHostPresentationReceipt receipt;
    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&receipt);
    if (!receipt.valid || receipt.floorItemLane ||
        !receipt.destinationPixelsChanged || receipt.destinationW <= 0 ||
        receipt.destinationH <= 0 ||
        !click(s, receipt.destinationX + receipt.destinationW / 2,
            receipt.destinationY + receipt.destinationH / 2) ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            0x1467u || chain_has(s, 6, 14, 16, 0x1467u) ||
        dm1cavern_owners(s, 0x1467u) != 1 || !dm1gem_store(s, fb) ||
        !dm1fd_inventory_has_thing(s, 0x1467u) ||
        dm1cavern_owners(s, 0x1467u) != 1)
        return 0;
    evidence->originalFirestaffRetrieved = 1;
    if (!evidence->raLocksOpened || !evidence->rubyDangerTriggered ||
        !evidence->finalRaRecovered || !evidence->finalRaLockOpened ||
        !evidence->masterLockOpened || !evidence->originalFirestaffRetrieved ||
        dm1cavern_owners(s, 0x28feu) != 0 ||
        dm1cavern_owners(s, level9RaKey) != 0 ||
        dm1cavern_owners(s, 0x28a8u) != 0 ||
        dm1cavern_owners(s, 0x287au) != 0 ||
        dm1cavern_owners(s, 0x28a7u) != 0 ||
        dm1cavern_owners(s, 0x2913u) != 0 ||
        dm1cavern_owners(s, 0x1467u) != 1 ||
        !dm1fd_inventory_has_thing(s, 0x1467u) ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return 0;
    puts("PASS Tomb three RA locks, Ruby Danger, fourth RA lock, Master Key and original Firestaff pickup");
    return DM1_TOMB_ROUTE_FIRESTAFF_RETRIEVED;
}

#endif
