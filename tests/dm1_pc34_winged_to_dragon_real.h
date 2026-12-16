/* Native PC34 continuation from the carried Winged Key through the original
 * down-stairs to the Dragon-level Winged lock. No map, pose, Thing or sensor setters. */
#ifndef DM1_PC34_WINGED_TO_DRAGON_REAL_H
#define DM1_PC34_WINGED_TO_DRAGON_REAL_H

typedef struct Dm1Pc34WingedDragonEvidence {
    unsigned stairsCompleted;
    unsigned char reachedDragonMap;
    unsigned char wingedLockOpened;
} Dm1Pc34WingedDragonEvidence;

static int dm1_winged_dragon_inventory_guard(M11_GameViewState *s,
                                              int wingedKeyPresent)
{
    const unsigned short retained[] = {0x1467u};
    if (!s) return 0;
    for (size_t i = 0; i < sizeof(retained) / sizeof(retained[0]); ++i)
        if (!dm1fd_inventory_has_thing(s, retained[i]) ||
            dm1cavern_owners(s, retained[i]) != 1)
            return 0;
    if (dm1cavern_owners(s, 0x141eu) != 1) return 0;
    if (!dm1fd_inventory_has_thing(s, 0x141eu)) {
        int axeOnFloor = 0;
        for (int map = 0; map < s->world.dungeon->header.mapCount; ++map)
            axeOnFloor |= find_floor_thing(s, map, 0x141eu, NULL, NULL);
        if (!axeOnFloor) return 0;
    }
    if (wingedKeyPresent) {
        if (!dm1fd_inventory_has_thing(s, 0x2884u) ||
            dm1cavern_owners(s, 0x2884u) != 1)
            return 0;
    } else if (dm1fd_inventory_has_thing(s, 0x2884u) ||
               dm1cavern_owners(s, 0x2884u) != 0) {
        return 0;
    }
    return 1;
}

/* Predict the source destination with F0705 from an actually reachable
 * neighbouring floor square, then take one ordinary forward input. */
static int dm1_winged_dragon_take_stair(
    M11_GameViewState *s, unsigned char *fb,
    int fromMap, int stairX, int stairY,
    int toMap, int landingX, int landingY, int landingDirection)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    if (!s || !fb || !s->world.dungeon || !s->world.dungeon->maps ||
        !s->world.dungeon->tiles || fromMap < 0 ||
        fromMap >= s->world.dungeon->header.mapCount ||
        toMap < 0 || toMap >= s->world.dungeon->header.mapCount ||
        s->world.party.mapIndex != fromMap) return 0;
    for (int side = 0; side < 4; ++side) {
        const int ax = stairX + dx[side];
        const int ay = stairY + dy[side];
        const int direction = side == 0 ? 2 : side == 1 ? 3 :
                              side == 2 ? 0 : 1;
        struct PartyState_Compat predicted;
        struct StairsTransitionResult_Compat transition;
        unsigned char square;
        uint32_t beforeTick;
        if (ax < 0 || ay < 0 ||
            ax >= s->world.dungeon->maps[fromMap].width ||
            ay >= s->world.dungeon->maps[fromMap].height)
            continue;
        square = s->world.dungeon->tiles[fromMap].squareData[
            ax * s->world.dungeon->maps[fromMap].height + ay];
        if (((square & DUNGEON_SQUARE_MASK_TYPE) >> 5) == DUNGEON_ELEMENT_WALL ||
            ((square & DUNGEON_SQUARE_MASK_TYPE) >> 5) == DUNGEON_ELEMENT_STAIRS)
            continue;
        if (!dm1fd_walk_with_native_route_combat(s, fb, fromMap, ax, ay) ||
            s->world.party.mapIndex != fromMap ||
            s->world.party.mapX != ax || s->world.party.mapY != ay ||
            !dm1fd_face_with_test_refill(s, direction) ||
            s->world.party.direction != direction)
            continue;

        predicted = s->world.party;
        predicted.mapX = stairX;
        predicted.mapY = stairY;
        if (!F0705_MOVEMENT_ResolveStairsTransition_Compat(
                s->world.dungeon, &predicted, &transition) ||
            !transition.transitioned || transition.toMapIndex != toMap ||
            transition.newMapX != landingX || transition.newMapY != landingY ||
            transition.newDirection != landingDirection)
            continue;

        for (int wait = 0; wait < 64 &&
             (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
              s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
             ++wait)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        if (s->dm1V1MovementPipeline.disabledMovementTicks != 0 ||
            s->dm1V1MovementPipeline.projectileDisabledMovementTicks != 0)
            return 0;
        beforeTick = s->world.gameTick;
        if (!dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) ||
            s->world.gameTick != beforeTick + 1u ||
            s->world.party.mapIndex != toMap ||
            s->world.party.mapX != landingX ||
            s->world.party.mapY != landingY ||
            s->world.party.direction != landingDirection ||
            !dm1_winged_dragon_inventory_guard(s, 1))
            return 0;
        fprintf(stderr,
            "WINGED_DRAGON_STAIR %d:%d,%d -> %d:%d,%d,d%d tick%u\n",
            fromMap, stairX, stairY, toMap, landingX, landingY,
            landingDirection, s->world.gameTick);
        return 1;
    }
    return 0;
}

static int dm1_winged_dragon_ready_key(M11_GameViewState *s, unsigned char *fb)
{
    unsigned short held;
    int hero = -1, slot = -1;
    if (!s || !fb || dm1cavern_owners(s, 0x2884u) != 1 ||
        !dm1fd_inventory_has_thing(s, 0x2884u) ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, 0x2884u) != 185)
        return 0;
    held = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if ((held & 0x3fffu) == 0x2884u) return 1;
    if (held != THING_NONE && held != THING_ENDOFLIST && !dm1gem_store(s, fb))
        return 0;
    for (int h = 0; h < s->world.party.championCount; ++h)
        for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i)
            if ((s->world.party.champions[h].inventory[i] & 0x3fffu) == 0x2884u) {
                hero = h;
                slot = i;
            }
    return hero >= 0 && slot >= 0 && dm1heal_open_inventory(s, fb, hero) &&
        dm1heal_click_slot(s, fb, slot) && dm1heal_close_inventory(s, fb, hero) &&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) ==
            0x2884u && dm1cavern_owners(s, 0x2884u) == 1;
}

static int dm1_winged_dragon_open_original_lock_real(
    M11_GameViewState *s, unsigned char *fb)
{
    struct DungeonSensor_Compat *lock;
    unsigned char *target;
    int x = 0, y = 0, w = 0, h = 0;
    const int map = 13;
    const unsigned short handle = 0xcc74u;
    if (!s || !fb || !s->world.dungeon || !s->world.dungeon->maps ||
        !s->world.dungeon->tiles || !s->world.things ||
        map >= s->world.dungeon->header.mapCount ||
        s->world.dungeon->maps[map].width <= 2 ||
        s->world.dungeon->maps[map].height <= 9 ||
        s->world.party.mapIndex != map ||
        s->world.party.mapX != 3 || s->world.party.mapY != 9 ||
        s->world.party.direction != 1 ||
        s->world.things->sensorCount <= 116)
        return 0;
    lock = &s->world.things->sensors[116];
    target = &s->world.dungeon->tiles[map].squareData[
        2 * s->world.dungeon->maps[map].height + 9];
    if (THING_GET_TYPE(handle) != THING_TYPE_SENSOR ||
        THING_GET_INDEX(handle) != 116 ||
        !chain_has(s, map, 4, 9, handle) ||
        lock->sensorType != 4 || lock->sensorData != 185 ||
        !lock->onceOnly || lock->localEffect ||
        lock->effect != DM1_EFFECT_SET || lock->value != 1 ||
        lock->targetMapX != 2 || lock->targetMapY != 9 ||
        *target != 0xc8u ||
        !dm1_winged_dragon_inventory_guard(s, 1) ||
        !dm1_winged_dragon_ready_key(s, fb) ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            0x2884u)
        return 0;

    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
        w <= 0 || h <= 0 || !click(s, x + w / 2, 33 + y + h / 2) ||
        dm1cavern_owners(s, 0x2884u) != 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        lock->sensorType != 0)
        return 0;
    for (int wait = 0; wait < 32 && (*target & 4u) == 0; ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    if ((*target >> 5) != DUNGEON_ELEMENT_FAKEWALL ||
        (*target & 4u) == 0 || dm1cavern_owners(s, 0x2884u) != 0 ||
        !dm1_winged_dragon_inventory_guard(s, 0))
        return 0;
    fprintf(stderr,
        "WINGED_DRAGON_LOCK sensor116 handle%04x consumed2884 opensFakewall13:2,9 byte%02x tick%u\n",
        handle, *target, s->world.gameTick);
    return 1;
}

static int dm1_pc34_winged_to_dragon_real(
    M11_GameViewState *s, unsigned char *fb,
    Dm1Pc34WingedDragonEvidence *evidence)
{
    static const int stairs[6][7] = {
        {6, 27, 26, 7, 12, 20, 1},
        {7, 8, 19, 8, 16, 25, 2},
        {8, 16, 27, 9, 18, 22, 2},
        {9, 18, 24, 10, 18, 24, 2},
        {10, 18, 26, 11, 8, 16, 2},
        {11, 8, 18, 12, 3, 8, 2}
    };
    if (!s || !fb || !evidence || s->world.party.mapIndex != 6 ||
        s->world.party.mapX != 0 || s->world.party.mapY != 2 ||
        s->world.party.direction != 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        !dm1_winged_dragon_inventory_guard(s, 1))
        return 0;
    memset(evidence, 0, sizeof(*evidence));

    for (int i = 0; i < 6; ++i) {
        if (!dm1_winged_dragon_take_stair(
                s, fb, stairs[i][0], stairs[i][1], stairs[i][2],
                stairs[i][3], stairs[i][4], stairs[i][5], stairs[i][6])) {
            fprintf(stderr,
                "WINGED_DRAGON stair%d failed expected%d:%d,%d,d%d actual%d:%d,%d,d%d tick%u\n",
                i + 1, stairs[i][3], stairs[i][4], stairs[i][5], stairs[i][6],
                s->world.party.mapIndex, s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction, s->world.gameTick);
            return 0;
        }
        ++evidence->stairsCompleted;
    }

    /* PC34's stair6,11 lands at13:6,9 in a different component from
     * the Winged lock. The original stair3,10 lands beside its approach;
     * use that actual entrance rather than treating disconnected stairs
     * as interchangeable or staging a pose on the other side. */
    if (!dm1_winged_dragon_take_stair(s, fb, 12, 3, 10, 13, 3, 8, 2)) {
        fprintf(stderr,
            "WINGED_DRAGON map12->13 lock-side stair failed pose%d:%d,%d,d%d tick%u\n",
            s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction, s->world.gameTick);
        return 0;
    }
    fprintf(stderr, "WINGED_DRAGON map12-entry source stair3,10 -> map13:3,8,d2\n");
    evidence->reachedDragonMap = 1;
    if (s->world.party.mapIndex != 13 ||
        !dm1fd_walk_with_native_route_combat(s, fb, 13, 3, 9) ||
        s->world.party.mapIndex != 13 || s->world.party.mapX != 3 ||
        s->world.party.mapY != 9 || !dm1fd_face_with_test_refill(s, 1) ||
        s->world.party.direction != 1 ||
        !dm1_winged_dragon_inventory_guard(s, 1) ||
        !dm1_winged_dragon_open_original_lock_real(s, fb)) {
        fprintf(stderr,
            "WINGED_DRAGON lock endpoint failed pose%d:%d,%d,d%d tick%u\n",
            s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction, s->world.gameTick);
        return 0;
    }
    evidence->wingedLockOpened = 1;
    if (evidence->stairsCompleted != 6 || !evidence->reachedDragonMap ||
        !evidence->wingedLockOpened || s->world.party.mapIndex != 13 ||
        s->world.party.mapX != 3 || s->world.party.mapY != 9 ||
        s->world.party.direction != 1 ||
        !dm1_winged_dragon_inventory_guard(s, 0))
        return 0;
    fprintf(stderr,
        "PASS WINGED_DRAGON six stairs, map13 lock consumed key; endpoint13:3,9,d1 tick%u\n",
        s->world.gameTick);
    return 1;
}

#endif
