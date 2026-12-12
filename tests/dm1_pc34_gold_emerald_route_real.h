/* Natural continuation from the Topaz gate to the map1 Gold/Emerald puzzle.
 * No pose, item, source-record, statistic or RNG writes.
 * ReDMCSB DEFS.H MEDIA016 Sensor.Local: Unreferenced:4, Multiple:12;
 * MOVESENS.C F0275/F0270/F0271 owns wall interaction and deferred rotation;
 * CLIKVIEW.C F0373/F0372 owns the actual floor and keyhole pointer routes. */
#ifndef DM1_PC34_GOLD_EMERALD_ROUTE_REAL_H
#define DM1_PC34_GOLD_EMERALD_ROUTE_REAL_H

#define GOLD_REQUIRE(expression, claim)                                                           \
    do {                                                                                         \
        if (!(expression)) {                                                                     \
            fprintf(stderr, "Gold/Emerald route: %s\n", claim);                                  \
            return 0;                                                                            \
        }                                                                                        \
    } while (0)

static unsigned char dm1gold_square(const M11_GameViewState *s, int x, int y)
{
    return s->world.dungeon->tiles[1].squareData[
        x * s->world.dungeon->maps[1].height + y];
}

static int dm1gold_events(const M11_GameViewState *s, int x, int y, int effect, uint32_t when)
{
    int count = 0;
    struct Dm1ProbeEventReader reader = {0};
    struct TimelineEvent_Compat payload;
    int status;
    while ((status = dm1probe_next_event(s, &reader, &payload)) > 0) {
        const struct TimelineEvent_Compat *event = &payload;
        if (event->kind == TIMELINE_EVENT_SQUARE_STATE && event->mapIndex == 1 &&
            event->mapX == x && event->mapY == y && event->aux1 == effect &&
            event->fireAtTick == when)
            ++count;
    }
    if (status < 0) return -1;
    return count;
}

/* Replay the explicit source-verified corridor steps. F0702 projects each
 * command before its normal M11 dispatch; reject unsimulated fall/teleporter
 * edges rather than assuming a pure adjacent-step result is a safe route. */
static int dm1gold_steps(M11_GameViewState *s, M12_MenuInput command, int count)
{
    int move;
    switch (command) {
    case M12_MENU_INPUT_UP: move = MOVE_FORWARD; break;
    case M12_MENU_INPUT_DOWN: move = MOVE_BACKWARD; break;
    case M12_MENU_INPUT_STRAFE_LEFT: move = MOVE_LEFT; break;
    case M12_MENU_INPUT_STRAFE_RIGHT: move = MOVE_RIGHT; break;
    case M12_MENU_INPUT_TURN_LEFT: move = MOVE_TURN_LEFT; break;
    case M12_MENU_INPUT_TURN_RIGHT: move = MOVE_TURN_RIGHT; break;
    default: return 0;
    }
    while (count-- > 0) {
        struct MovementResult_Compat projected;
        GOLD_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &s->world.party,
                                                  move, &projected) &&
                         projected.newMapIndex == 1 && projected.resultCode != MOVE_BLOCKED_DOOR,
                     "the next ordinary corridor input has a valid source step");
        unsigned char square = dm1gold_square(s, projected.newMapX, projected.newMapY);
        int element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
        GOLD_REQUIRE(!(element == DUNGEON_ELEMENT_PIT && (square & 8) && !(square & 1)) &&
                         !(element == DUNGEON_ELEMENT_TELEPORTER && (square & 8)),
                     "no source step crosses an open real pit or active teleporter");
        GOLD_REQUIRE(input(s, command) &&
                         pose(s, projected.newMapIndex, projected.newMapX,
                              projected.newMapY, projected.newDirection),
                     "ordinary input reaches the projected corridor pose");
    }
    return 1;
}

static int dm1gold_lever(M11_GameViewState *s, unsigned char *fb,
                         int wallX, int wallY, unsigned short remoteThing,
                         unsigned short localThing, int targetX, int targetY)
{
    const int remoteIndex = THING_GET_INDEX(remoteThing), localIndex = THING_GET_INDEX(localThing);
    struct DungeonSensor_Compat remote = s->world.things->sensors[remoteIndex];
    struct DungeonSensor_Compat local = s->world.things->sensors[localIndex];
    unsigned char *remoteRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + remoteIndex * 8;
    unsigned char *localRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + localIndex * 8;
    unsigned char remotePayload[6], localPayload[6];
    memcpy(remotePayload, remoteRaw + 2, sizeof(remotePayload));
    memcpy(localPayload, localRaw + 2, sizeof(localPayload));
    GOLD_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                     remote.sensorType == 1 && !remote.localEffect && !remote.onceOnly &&
                     remote.effect == 2 && remote.value == 1 &&
                     remote.targetMapX == targetX && remote.targetMapY == targetY &&
                     local.sensorType == 1 && local.localEffect && !local.onceOnly &&
                     dm1topaz_word(localRaw + 6) == 0x0010 &&
                     F0511_DUNGEON_GetSquareFirstThing_Compat(
                         s->world.dungeon, s->world.things, 1, wallX, wallY) == localThing &&
                     F0512_DUNGEON_GetThingNext_Compat(s->world.things, localThing) == remoteThing &&
                     F0512_DUNGEON_GetThingNext_Compat(s->world.things, remoteThing) == THING_ENDOFLIST,
                 "the real lever has its original local owner then delayed TOGGLE owner");
    if (local.localMultiple != 1) {
        fprintf(stderr, "Gold lever original local%d rawWord=%04x sourceMultiple=1 decodedMultiple=%u\n",
                localIndex, dm1topaz_word(localRaw + 6), local.localMultiple);
        return 0;
    }
    M11_GameView_Draw(s, fb, 320, 200);
    int x, y, width, height;
    GOLD_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &width, &height),
                 "the current source lever exposes its actual wall hitbox");
    uint32_t tick = s->world.gameTick;
    GOLD_REQUIRE(dm1gold_events(s, targetX, targetY, 2, tick + 1) == 0 &&
                     dm1heal_click(s, fb, x + width / 2, 33 + y + height / 2) &&
                     dm1gold_events(s, targetX, targetY, 2, tick + 1) == 1,
                 "the real lever queues exactly one original delay1 TOGGLE");
    if (F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon, s->world.things, 1, wallX, wallY) != remoteThing)
        fprintf(stderr, "lever wall=%d,%d head=%04x expected=%04x localNext=%04x remoteNext=%04x\n",
                wallX, wallY, F0511_DUNGEON_GetSquareFirstThing_Compat(
                    s->world.dungeon, s->world.things, 1, wallX, wallY), remoteThing,
                F0512_DUNGEON_GetThingNext_Compat(s->world.things, localThing),
                F0512_DUNGEON_GetThingNext_Compat(s->world.things, remoteThing));
    GOLD_REQUIRE(F0511_DUNGEON_GetSquareFirstThing_Compat(
                         s->world.dungeon, s->world.things, 1, wallX, wallY) == remoteThing &&
                     F0512_DUNGEON_GetThingNext_Compat(s->world.things, remoteThing) == localThing &&
                     F0512_DUNGEON_GetThingNext_Compat(s->world.things, localThing) == THING_ENDOFLIST &&
                     dm1topaz_word(remoteRaw) == localThing &&
                     dm1topaz_word(localRaw) == THING_ENDOFLIST &&
                     memcmp(remoteRaw + 2, remotePayload, sizeof(remotePayload)) == 0 &&
                     memcmp(localRaw + 2, localPayload, sizeof(localPayload)) == 0,
                 "the source local effect rotates both original owners after remote dispatch");
    return 1;
}

static int dm1gold_store_hand(M11_GameViewState *s, unsigned char *fb)
{
    unsigned short item = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    GOLD_REQUIRE(item != THING_NONE && dm1heal_open_inventory(s, fb, 1),
                 "open IAIDO inventory to preserve another genuinely picked pile item");
    for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot) {
        if (slot == CHAMPION_SLOT_HAND_LEFT || slot == CHAMPION_SLOT_HAND_RIGHT ||
            s->world.party.champions[1].inventory[slot] != THING_NONE)
            continue;
        if (dm1heal_click_slot(s, fb, slot) &&
            s->world.party.champions[1].inventory[slot] == item &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE)
            return dm1heal_close_inventory(s, fb, 1);
    }
    fprintf(stderr, "Gold/Emerald route: no ordinary empty backpack slot for actual item %04x\n", item);
    return 0;
}

/* A receipt names the last real F0115 blit, not a desired Thing. Pick what
 * the UI actually exposes, preserve other original pile objects through
 * normal inventory input, and keep trying until the required key appears.
 * No host target is installed and no Thing/pile record is edited. */
static int dm1gold_pick_key_on_map(M11_GameViewState *s, unsigned char *fb,
                            int map, int x, int y, unsigned short wanted, int sourceType)
{
    for (int attempt = 0; attempt < 8; ++attempt) {
        unsigned short members[16], first = F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon, s->world.things, map, x, y);
        int count = 0;
        for (int guard = 0; first != THING_NONE && first != THING_ENDOFLIST && guard < 64; ++guard) {
            int type = THING_GET_TYPE(first);
            if (type >= THING_TYPE_WEAPON && type <= THING_TYPE_JUNK) {
                GOLD_REQUIRE(count < 16, "the authentic visible pile fits its bounded census");
                members[count++] = first & 0x3fffu;
            }
            first = F0512_DUNGEON_GetThingNext_Compat(s->world.things, first);
        }
        M11_Dm1FloorItemHostPresentationReceipt receipt;
        M11_GameView_Draw(s, fb, 320, 200);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
        GOLD_REQUIRE(receipt.valid && receipt.floorItemLane &&
                         dm1heal_click(s, fb, receipt.destinationX + receipt.destinationW / 2,
                                       receipt.destinationY + receipt.destinationH / 2),
                     "pick through the actual rendered floor-item hitbox");
        unsigned short picked = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
        int fromOriginalSquare = 0;
        for (int i = 0; i < count; ++i)
            fromOriginalSquare |= picked != THING_NONE && (picked & 0x3fffu) == members[i];
        GOLD_REQUIRE(fromOriginalSquare && !chain_has(s, map, x, y, picked) &&
                         key_owner_count(s, picked) == 1,
                     "actual pickup transfers one object from the original target pile");
        if ((picked & 0x3fffu) == wanted) {
            GOLD_REQUIRE(dm1_v1_dungeon_get_object_type_pc34(s->world.things, picked) == sourceType,
                         "the genuinely obtained key has the canonical source F0032 type");
            return 1;
        }
        GOLD_REQUIRE(dm1gold_store_hand(s, fb), "preserve the actual other pile item through UI");
    }
    fprintf(stderr, "Gold/Emerald route: ordinary pile pickup never exposed the required key\n");
    return 0;
}

static int dm1gold_pick_key(M11_GameViewState *s, unsigned char *fb,
                            int x, int y, unsigned short wanted, int sourceType)
{
    return dm1gold_pick_key_on_map(s,fb,1,x,y,wanted,sourceType);
}

static int dm1_pc34_gold_emerald_route_real(M11_GameViewState *s, unsigned char *fb)
{
    unsigned char *goldRaw = s->world.things->rawThingData[THING_TYPE_JUNK] + 14 * 4;
    unsigned char *emeraldRaw = s->world.things->rawThingData[THING_TYPE_JUNK] + 20 * 4;
    unsigned char *lockRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + 8;
    unsigned char expectedLock[8];
    struct DungeonSensor_Compat lock = s->world.things->sensors[1];
    const unsigned short pileItems[] = {0x183e, 0x1415, 0x1416, 0x1410, 0x183f};
    unsigned short weapon = s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    unsigned short flask = THING_NONE;
    int flaskSlot = -1;
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
        unsigned short item = s->world.party.champions[2].inventory[slot];
        if (item != THING_NONE && item != THING_ENDOFLIST &&
            THING_GET_TYPE(item) == THING_TYPE_POTION &&
            s->world.things->potions[THING_GET_INDEX(item)].type == 20) {
            flask = item;
            flaskSlot = slot;
            break;
        }
    }
    GOLD_REQUIRE(pose(s, 1, 5, 5, 0) && !s->inventoryPanelActive &&
                     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                     flaskSlot >= 0 && key_owner_count(s, flask) == 1 && key_owner_count(s, weapon) == 1 &&
                     (dm1gold_square(s, 4, 5) & 7) == 0 &&
                     dm1gold_square(s, 6, 5) == 0x94 && dm1gold_square(s, 5, 9) == 0x9c &&
                     dm1gold_square(s, 7, 8) == 0x48 &&
                     chain_has(s, 1, 7, 9, 0x280e) && chain_has(s, 1, 8, 5, 0x2814) &&
                     key_owner_count(s, 0x280e) == 1 && key_owner_count(s, 0x2814) == 1 &&
                     dm1topaz_word(goldRaw) == 0xd83e && goldRaw[2] == 0x91 && goldRaw[3] == 0 &&
                     dm1topaz_word(emeraldRaw) == 0x1410 && emeraldRaw[2] == 0x95 && emeraldRaw[3] == 0,
                 "continue from Topaz with original Gold/Emerald piles and the real pit still open");
    for (size_t i = 0; i < sizeof(pileItems) / sizeof(*pileItems); ++i)
        GOLD_REQUIRE(key_owner_count(s, pileItems[i]) == 1,
                     "all original extra floor-pile items begin with one owner");
    GOLD_REQUIRE(lock.sensorType == 4 && lock.sensorData == 184 && lock.onceOnly &&
                     lock.value == 1 && lock.effect == 0 && !lock.localEffect &&
                     lock.targetMapX == 6 && lock.targetMapY == 5 &&
                     chain_has(s, 1, 5, 4, 0x8c01),
                 "the second original C004 requires Gold and selects the second passage door");
    memcpy(expectedLock, lockRaw, sizeof(expectedLock));
    expectedLock[2] &= 0x80;

    GOLD_REQUIRE(dm1heal_walk(s, 1, 3, 9, 0) && dm1heal_walk(s, 1, 1, 9, 0) &&
                     dm1heal_walk(s, 1, 1, 11, 0) && dm1heal_walk(s, 1, 4, 11, 0),
                 "walk through the already-open corridors to the first real lever");
    GOLD_REQUIRE(dm1gold_lever(s, fb, 4, 10, 0x8c02, 0x8d0e, 5, 9),
                 "use the actual first lever and both of its source owners");
    for (int i = 0; i < 16 && (dm1gold_square(s, 5, 9) & 7) != 0; ++i)
        (void)M11_GameView_AdvanceIdleTick(s);
    GOLD_REQUIRE((dm1gold_square(s, 5, 9) & 7) == 0 && dm1gold_square(s, 7, 8) == 0x48,
                 "the first lever opens its door without closing the unrelated pit");
    GOLD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 4) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_RIGHT, 2) && pose(s, 1, 6, 7, 2),
                 "walk through the actual lever-opened door to the pit lever approach");
    GOLD_REQUIRE(dm1gold_lever(s, fb, 6, 8, 0x0c00, 0x0d0f, 7, 8),
                 "use the actual second lever before attempting any pit crossing");
    for (int i = 0; i < 4 && dm1gold_square(s, 7, 8) != 0x40; ++i)
        (void)M11_GameView_AdvanceIdleTick(s);
    GOLD_REQUIRE(dm1gold_square(s, 7, 8) == 0x40 &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 1) && pose(s, 1, 7, 8, 2),
                 "the real delayed pit toggle closes the pit before the party crosses it");
    GOLD_REQUIRE(dm1gold_pick_key(s, fb, 7, 9, 0x280e, 184),
                 "obtain the original second Gold Key through the visible pile UI");
    GOLD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_DOWN, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 2) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 4) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 4) &&
                     dm1gold_steps(s, M12_MENU_INPUT_DOWN, 2) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 2) &&
                     dm1gold_steps(s, M12_MENU_INPUT_DOWN, 4) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 2) &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_RIGHT, 2) && pose(s, 1, 5, 5, 0),
                 "return naturally along the verified corridors with the actual Gold Key");
    M11_GameView_Draw(s, fb, 320, 200);
    int x, y, width, height;
    GOLD_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &width, &height),
                 "the current original Gold lock exposes its source wall hitbox");
    uint32_t tick = s->world.gameTick;
    GOLD_REQUIRE(dm1gold_events(s, 6, 5, 0, tick + 1) == 0 &&
                     dm1heal_click(s, fb, x + width / 2, 33 + y + height / 2) &&
                     dm1gold_events(s, 6, 5, 0, tick + 1) == 1 &&
                     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                     key_owner_count(s, 0x280e) == 0 && dm1topaz_word(goldRaw) == THING_NONE &&
                     s->world.things->junks[14].next == THING_NONE &&
                     goldRaw[2] == 0x91 && goldRaw[3] == 0 &&
                     s->world.things->sensors[1].sensorType == 0 &&
                     memcmp(lockRaw, expectedLock, sizeof(expectedLock)) == 0,
                 "the real Gold lock consumes only its key and OnceOnly owner and queues one SET");
    for (int i = 0; i < 16 && (dm1gold_square(s, 6, 5) & 7) != 0; ++i)
        (void)M11_GameView_AdvanceIdleTick(s);
    GOLD_REQUIRE((dm1gold_square(s, 6, 5) & 7) == 0 &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_RIGHT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 2) && pose(s, 1, 7, 5, 1),
                 "walk through the actual second unlocked door to the Emerald approach");
    GOLD_REQUIRE(dm1gold_pick_key(s, fb, 8, 5, 0x2814, 188) &&
                     (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2814 &&
                     dm1topaz_word(emeraldRaw) == THING_ENDOFLIST &&
                     s->world.things->junks[20].next == THING_ENDOFLIST &&
                     emeraldRaw[2] == 0x95 && emeraldRaw[3] == 0 &&
                     !chain_has(s, 1, 8, 5, 0x2814) && key_owner_count(s, 0x2814) == 1,
                 "ordinary pile input obtains exactly the original Emerald with one hand owner");
    for (size_t i = 0; i < sizeof(pileItems) / sizeof(*pileItems); ++i)
        GOLD_REQUIRE(key_owner_count(s, pileItems[i]) == 1,
                     "all original extra pile objects retain exactly one real owner");
    GOLD_REQUIRE(!s->partyDead && !s->world.partyDead && pose(s, 1, 7, 5, 1) &&
                     s->world.party.champions[0].hp.current > 0 &&
                     s->world.party.champions[1].hp.current > 0 &&
                     s->world.party.champions[2].hp.current > 0 &&
                     s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] == weapon &&
                     s->world.party.champions[2].inventory[flaskSlot] == flask &&
                     key_owner_count(s, weapon) == 1 && key_owner_count(s, flask) == 1 &&
                     key_owner_count(s, 0xa854) == 0 && key_owner_count(s, 0x280f) == 0 &&
                     s->world.things->groups[169].health[0] == 0 &&
                     key_owner_count(s, (THING_TYPE_GROUP << 10) | 169) == 0 &&
                     dm1gold_square(s, 7, 8) == 0x40 && !s->inventoryPanelActive,
                 "the whole living campaign retains prior keys, mummy and original equipment state");
    return 1;
}
#undef GOLD_REQUIRE
#endif
