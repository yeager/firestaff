/* Optional natural return from the first Level 13 visit to the Tomb.
 * Include only after the actual campaign reaches map12 (5,3,d2). This checkpoint
 * stops at map6 (27,26,d1); no Ruby/RA/Master key is spent.
 * Source plan: docs/dm1/dm1_pc34_level13_tomb_route_research.md.
 *
 * The including test declares `static int dm1fd_tomb_return_hunt` before this
 * header. The combat helper predicate should be `(map >= 9 && GEM_RETURN) ||
 * (map >= 6 && dm1fd_tomb_return_hunt)`. This runtime-only C11 flag is enabled
 * only after Level13 preconditions and restored on both exits, so it leaves the
 * earlier map8 prefix alone and does not mutate process environment state.
 */
#ifndef DM1_PC34_TOMB_RETURN_REAL_H
#define DM1_PC34_TOMB_RETURN_REAL_H

typedef struct Dm1Pc34TombReturnEvidence {
    int skeleton_lock_opened;
    int upward_stairs_completed;
    int arena_return_plate_verified;
    int reached_tomb;
} Dm1Pc34TombReturnEvidence;

#define DM1_TOMB_REQUIRE(s, condition, message) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL TOMB_RETURN %s tick%u pose%d:%d,%d,d%d\n", \
                    (message), (s)->world.gameTick, (s)->world.party.mapIndex, \
                    (s)->world.party.mapX, (s)->world.party.mapY, \
                    (s)->world.party.direction); \
            goto dm1_tomb_return_fail; \
        } \
    } while (0)

static int dm1_tomb_return_inventory_guard(
    M11_GameViewState *s, unsigned short level9RaKey)
{
    const unsigned short carried[] = {
        0x28feu, level9RaKey, 0x28a8u, 0x28a7u, 0x2913u
    };
    if (!s || level9RaKey == THING_NONE || level9RaKey == THING_ENDOFLIST)
        return 0;
    for (size_t i = 0; i < sizeof(carried) / sizeof(carried[0]); ++i)
        if (!dm1fd_inventory_has_thing(s, carried[i]) ||
            dm1cavern_owners(s, carried[i]) != 1)
            return 0;
    /* The original map3 Axe may be an authentic floor owner after earlier
     * combat. Tomb traversal needs the five keys carried; it only requires
     * the Axe to remain uniquely owned, because it is not spent by the locks. */
    if (dm1cavern_owners(s, 0x141eu) != 1) return 0;
    if (dm1fd_inventory_has_thing(s, 0x141eu)) return 1;
    for (int map = 0; map < s->world.dungeon->header.mapCount; ++map)
        if (find_floor_thing(s, map, 0x141eu, NULL, NULL)) return 1;
    return 0;
}

/* F0705 prediction plus an ordinary one-step input owns each transition.
 * Approaches are chosen from the four passable neighbours of the source stair;
 * no map/pose setter or synthetic stair result is used. */
static int dm1_tomb_return_take_stair(
    M11_GameViewState *s, unsigned char *fb, unsigned short level9RaKey,
    int fromMap, int stairX, int stairY,
    int toMap, int landingX, int landingY, int landingDirection)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    if (!s || !fb || s->world.party.mapIndex != fromMap) return 0;
    for (int side = 0; side < 4; ++side) {
        int ax = stairX + dx[side], ay = stairY + dy[side];
        int direction = side == 0 ? 2 : side == 1 ? 3 : side == 2 ? 0 : 1;
        struct PartyState_Compat predicted;
        struct StairsTransitionResult_Compat transition;
        unsigned char square;
        uint32_t beforeTick;
        if (ax < 0 || ay < 0 || ax >= s->world.dungeon->maps[fromMap].width ||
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
              s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0); ++wait)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        if (s->dm1V1MovementPipeline.disabledMovementTicks != 0 ||
            s->dm1V1MovementPipeline.projectileDisabledMovementTicks != 0)
            return 0;
        beforeTick = s->world.gameTick;
        if (!dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) ||
            s->world.gameTick != beforeTick + 1u ||
            s->world.party.mapIndex != toMap || s->world.party.mapX != landingX ||
            s->world.party.mapY != landingY ||
            s->world.party.direction != landingDirection ||
            !dm1_tomb_return_inventory_guard(s, level9RaKey))
            return 0;
        fprintf(stderr,
            "TOMB_RETURN_STAIR %d:%d,%d -> %d:%d,%d,d%d tick%u\n",
            fromMap, stairX, stairY, toMap, landingX, landingY,
            landingDirection, s->world.gameTick);
        return 1;
    }
    return 0;
}

/* Original PC34 sensor231 on14,20 toggles pit13,20. MOVESENS.C
 * F0276:1674-1689/1775-1786 triggers this repeatable C003/data0 on party
 * entry, not removal. The earlier Arena visit can leave the pit open; its
 * static new-game floor is not evidence that the final stair is reachable. */
static int dm1_tomb_return_close_arena_pit(
    M11_GameViewState *s, unsigned char *fb, unsigned short level9RaKey)
{
    struct DungeonSensor_Compat *plate;
    unsigned char *pit, *shortcutWest, *shortcutNorth;
    int height;
    if (!s || !fb || s->world.party.mapIndex != 7 ||
        s->world.things->sensorCount <= 231) return 0;
    height = s->world.dungeon->maps[7].height;
    pit = &s->world.dungeon->tiles[7].squareData[13 * height + 20];
    shortcutWest = &s->world.dungeon->tiles[7].squareData[6 * height + 20];
    shortcutNorth = &s->world.dungeon->tiles[7].squareData[10 * height + 18];
    plate = &s->world.things->sensors[231];
    fprintf(stderr, "TOMB_ARENA_RETURN before pit%02x shortcut6,20=%02x 10,18=%02x pose%d,%d,d%d tick%u\n",
        *pit, *shortcutWest, *shortcutNorth, s->world.party.mapX,
        s->world.party.mapY, s->world.party.direction, s->world.gameTick);
    DM1_TOMB_REQUIRE(s, (*shortcutWest >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
        (*shortcutNorth >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
        (*shortcutWest & 4u) && (*shortcutNorth & 4u),
        "both earlier native Arena shortcut openings persist on the actual return");
    DM1_TOMB_REQUIRE(s, (*pit >> 5) == DUNGEON_ELEMENT_PIT &&
        chain_has(s, 7, 14, 20, 0x0ce7u) &&
        plate->sensorType == 3 && plate->sensorData == 0 && plate->effect == 2 &&
        !plate->onceOnly && !plate->localEffect && plate->value == 0 &&
        plate->targetMapX == 13 && plate->targetMapY == 20,
        "original repeatable party plate231 still targets the final stair pit");
    for (int pass = 0; pass < 2; ++pass) {
        DM1_TOMB_REQUIRE(s,
            dm1fd_walk_with_native_route_combat(s, fb, 7, 14, 20) &&
            s->world.party.mapIndex == 7 && s->world.party.mapX == 14 &&
            s->world.party.mapY == 20,
            "native Arena corridor movement reaches the actual party-entry plate");
        DM1_TOMB_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
            "native timeline advances after actual party entry before reading the pit");
        for (int wait = 0; wait < 8 && (*pit & 8u); ++wait)
            DM1_TOMB_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                "native timeline resolves the plate's zero-delay pit toggle");
        fprintf(stderr, "TOMB_ARENA_PLATE entry%d pit%02x tick%u\n",
            pass + 1, *pit, s->world.gameTick);
        if ((*pit & 8u) == 0) break;
        DM1_TOMB_REQUIRE(s, pass == 0 &&
            dm1fd_walk_with_native_route_combat(s, fb, 7, 14, 19),
            "ordinary step off the repeatable plate permits one real re-entry");
    }
    DM1_TOMB_REQUIRE(s, (*pit & 8u) == 0 &&
        s->world.party.mapIndex == 7 && s->world.party.mapX == 14 &&
        s->world.party.mapY == 20 && dm1_tomb_return_inventory_guard(s, level9RaKey),
        "the original pit closes before crossing to the final stair, with all five keys carried and the Axe uniquely owned");
    return 1;
dm1_tomb_return_fail:
    return 0;
}

static int dm1_pc34_tomb_return_real(
    M11_GameViewState *s, unsigned char *fb, unsigned short level9RaKey,
    unsigned short extraSkeletonThing, Dm1Pc34TombReturnEvidence *evidence)
{
    struct DungeonSensor_Compat *lock;
    unsigned char *lockTarget;
    int keyHero = -1, keySlot = -1;
    int previousTombReturnHunt;
    int zoneX = 0, zoneY = 0, zoneW = 0, zoneH = 0;
    const int stairs[6][7] = {
        {12, 3, 8, 11, 8, 18, 0},
        {11, 8, 16, 10, 18, 26, 0},
        {10, 18, 24, 9, 18, 24, 0},
        {9, 18, 22, 8, 16, 27, 0},
        {8, 16, 25, 7, 8, 19, 2},
        {7, 12, 20, 6, 27, 26, 1}
    };
    if (!s || !fb || !evidence ||
        (level9RaKey & 0x3fffu) != 0x2850u ||
        (extraSkeletonThing & 0x3fffu) != 0x28a6u)
        return 0;
    memset(evidence, 0, sizeof(*evidence));
    if (s->world.party.mapIndex != 12 || s->world.party.mapX != 5 ||
        s->world.party.mapY != 3 || s->world.party.direction != 2 ||
        !dm1_tomb_return_inventory_guard(s, level9RaKey) ||
        !dm1fd_inventory_has_thing(s, extraSkeletonThing) ||
        dm1cavern_owners(s, extraSkeletonThing) != 1)
        return 0;

    previousTombReturnHunt = dm1fd_tomb_return_hunt;
    dm1fd_tomb_return_hunt = 1;
    lock = &s->world.things->sensors[185];
    lockTarget = &s->world.dungeon->tiles[12].squareData[
        1 * s->world.dungeon->maps[12].height + 9];
    DM1_TOMB_REQUIRE(s,
        chain_has(s, 12, 1, 8, 0xccb9u) &&
        lock->sensorType == 4 && lock->sensorData == 183 && lock->onceOnly &&
        lock->targetMapX == 1 && lock->targetMapY == 9 && lock->targetCell == 0 &&
        ((*lockTarget >> 5) == DUNGEON_ELEMENT_FAKEWALL) &&
        ((*lockTarget & 4u) == 0) && dm1_tomb_return_inventory_guard(s, level9RaKey),
        "original C004 Skeleton lock, closed fakewall, five carried keys and uniquely owned Axe match PC34");

    DM1_TOMB_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 12, 0, 8) &&
        s->world.party.mapIndex == 12 && s->world.party.mapX == 0 &&
        s->world.party.mapY == 8 && dm1fd_face_with_test_refill(s, 1),
        "native route reaches the west-side C004 approach at0,8,d1");
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) ==
                (extraSkeletonThing & 0x3fffu)) {
                keyHero = hero;
                keySlot = slot;
            }
    if ((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
        (extraSkeletonThing & 0x3fffu)) {
        DM1_TOMB_REQUIRE(s, keyHero >= 0 && keySlot >= 0 &&
            ((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE ||
              DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_ENDOFLIST) ||
             dm1gem_store(s, fb)) &&
            dm1heal_open_inventory(s, fb, keyHero) &&
            dm1heal_click_slot(s, fb, keySlot) &&
            dm1heal_close_inventory(s, fb, keyHero) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) ==
                (extraSkeletonThing & 0x3fffu),
            "ordinary inventory UI readies the carried original Skeleton Key");
    }
    DM1_TOMB_REQUIRE(s,
        (M11_GameView_Draw(s, fb, 320, 200),
         M11_GameView_GetD1CWallOrnamentZone(s, &zoneX, &zoneY, &zoneW, &zoneH)) &&
        zoneW > 0 && zoneH > 0,
        "visible C004 lock has a positive rendered click zone from the source approach");
    DM1_TOMB_REQUIRE(s, click(s, zoneX + zoneW / 2,
            33 + zoneY + zoneH / 2) &&
        key_owner_count(s, extraSkeletonThing) == 0 && lock->sensorType == 0 &&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE,
        "native C004 click consumes Skeleton Key28a6 and retires the one-shot lock");
    for (int wait = 0; wait < 32 && (*lockTarget & 4u) == 0; ++wait)
        DM1_TOMB_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
            "native timeline applies the C004 fakewall-open effect");
    DM1_TOMB_REQUIRE(s, (*lockTarget >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
        (*lockTarget & 4u) != 0 && key_owner_count(s, extraSkeletonThing) == 0 &&
        dm1_tomb_return_inventory_guard(s, level9RaKey),
            "the original fakewall1,9 opens while all five keys remain carried and the Axe uniquely owned");
    evidence->skeleton_lock_opened = 1;

    for (int i = 0; i < 6; ++i) {
        if (stairs[i][0] == 7) {
            DM1_TOMB_REQUIRE(s, dm1_tomb_return_close_arena_pit(s, fb, level9RaKey),
                "the preserved Arena visit re-closes the final stair pit through its real party plate");
            evidence->arena_return_plate_verified = 1;
        }
        DM1_TOMB_REQUIRE(s, dm1_tomb_return_take_stair(s, fb, level9RaKey,
                stairs[i][0], stairs[i][1], stairs[i][2], stairs[i][3],
                stairs[i][4], stairs[i][5], stairs[i][6]) &&
            dm1_tomb_return_inventory_guard(s, level9RaKey) &&
            key_owner_count(s, extraSkeletonThing) == 0,
            "native F0705 stair handoff reaches its exact landing without losing carried keys or the Axe owner");
    }
    evidence->upward_stairs_completed = 1;
    DM1_TOMB_REQUIRE(s, s->world.party.mapIndex == 6 &&
        s->world.party.mapX == 27 && s->world.party.mapY == 26 &&
        s->world.party.direction == 1 &&
        dm1_tomb_return_inventory_guard(s, level9RaKey) &&
        key_owner_count(s, extraSkeletonThing) == 0,
        "natural upward route reaches Tomb entry map6(27,26,d1) preserving all five keys and the unique Axe owner");
    evidence->reached_tomb = 1;
    dm1fd_tomb_return_hunt = previousTombReturnHunt;
    puts("PASS natural Level13 Skeleton lock and six native upward stair transitions to Tomb");
    return 1;

dm1_tomb_return_fail:
    dm1fd_tomb_return_hunt = previousTombReturnHunt;
    return 0;
}

#undef DM1_TOMB_REQUIRE
#endif
