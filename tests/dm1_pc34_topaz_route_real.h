/* Natural continuation after the WUUF/Vi-potion loop. Original PC34 map1
 * Topaz Key -> C004 lock -> first door of the two-key passage.
 * No pose, item, source-record, statistic or RNG writes.
 * ReDMCSB CLIKVIEW.C F0373/F0372, MOVESENS.C F0275:1527-1531 and
 * F0272:1191-1208 own pickup, key consumption, OnceOnly and the delayed SET. */
#ifndef DM1_PC34_TOPAZ_ROUTE_REAL_H
#define DM1_PC34_TOPAZ_ROUTE_REAL_H

static unsigned short dm1topaz_word(const unsigned char *p)
{
    return (unsigned short)(p[0] | ((unsigned short)p[1] << 8));
}

static int dm1topaz_event_count(const M11_GameViewState *s, uint32_t when)
{
    int count = 0;
    struct Dm1ProbeEventReader reader = {0};
    struct TimelineEvent_Compat payload;
    int status;
    while ((status = dm1probe_next_event(s, &reader, &payload)) > 0) {
        const struct TimelineEvent_Compat *event = &payload;
        if (event->kind == TIMELINE_EVENT_SQUARE_STATE && event->mapIndex == 1 &&
            event->mapX == 4 && event->mapY == 5 && event->aux1 == 0 &&
            event->fireAtTick == when)
            ++count;
    }
    if (status < 0) return -1;
    return count;
}

static int dm1_pc34_topaz_route_real(M11_GameViewState *s, unsigned char *fb)
{
    const unsigned short key = 0x280f;
    unsigned char *keyRaw = s->world.things->rawThingData[THING_TYPE_JUNK] + 15 * 4;
    unsigned char *sensorRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + 3 * 8;
    unsigned char expectedSensor[8];
    struct DungeonSensor_Compat original = s->world.things->sensors[3];
    const int height = s->world.dungeon->maps[1].height;
    unsigned char *tiles = s->world.dungeon->tiles[1].squareData;
    unsigned short actionHand = s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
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
#define TOPAZ_REQUIRE(expression, claim)                                                          \
    do {                                                                                         \
        if (!(expression)) {                                                                     \
            fprintf(stderr, "Topaz route: %s\n", claim);                                         \
            return 0;                                                                            \
        }                                                                                        \
    } while (0)
    TOPAZ_REQUIRE(s->world.party.mapIndex == 1 && s->world.party.mapX == 1 &&
                      s->world.party.mapY == 3 && s->world.party.direction == 2 &&
                      s->world.party.championCount == 3 && !s->inventoryPanelActive &&
                      DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                      flaskSlot >= 0 && key_owner_count(s, flask) == 1 &&
                      actionHand != THING_NONE && key_owner_count(s, actionHand) == 1,
                  "resume the actual healing-loop pose with original equipment and empty hand");
    TOPAZ_REQUIRE(tiles[1 * height + 9] == 0x38 && chain_has(s, 1, 1, 9, key) &&
                      key_owner_count(s, key) == 1 &&
                      keyRaw[0] == 0xfe && keyRaw[1] == 0xff &&
                      keyRaw[2] == 0x93 && keyRaw[3] == 0 &&
                      dm1_v1_dungeon_get_object_type_pc34(s->world.things, key) == 186,
                  "Topaz remains on its original corridor floor with canonical type186");
    TOPAZ_REQUIRE(tiles[3 * height + 4] == 0x10 && chain_has(s, 1, 3, 4, 0x8c03) &&
                      original.sensorType == 4 && original.sensorData == 186 &&
                      original.onceOnly == 1 && original.value == 1 && original.effect == 0 &&
                      original.revertEffect == 0 && original.localEffect == 0 &&
                      original.ornamentOrdinal == 12 && original.targetMapX == 4 &&
                      original.targetMapY == 5 && original.targetCell == 0 &&
                      (dm1topaz_word(sensorRaw + 2) & 127) == 4 &&
                      tiles[4 * height + 5] == 0x94 && tiles[6 * height + 5] == 0x94 &&
                      chain_has(s, 1, 4, 5, 0x0004) && chain_has(s, 1, 6, 5, 0x0002),
                  "original Topaz lock selects the first of two closed original doors");
    memcpy(expectedSensor, sensorRaw, sizeof(expectedSensor));
    expectedSensor[2] &= 0x80;

    /* F0702 chooses legal edges; every edge is replayed through ordinary M11
     * input. This free corridor requires no newly opened door or pit crossing. */
    TOPAZ_REQUIRE(dm1heal_walk(s, 1, 2, 9, 3), "walk naturally to the original Topaz approach");
    M11_Dm1FloorItemHostPresentationReceipt receipt;
    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
    TOPAZ_REQUIRE(receipt.valid && receipt.floorItemLane &&
                      dm1heal_click(s, fb, receipt.destinationX + receipt.destinationW / 2,
                                    receipt.destinationY + receipt.destinationH / 2),
                  "pick up the original Topaz through its actual floor-material hitbox");
    TOPAZ_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == key &&
                      !chain_has(s, 1, 1, 9, key) && key_owner_count(s, key) == 1 &&
                      dm1topaz_word(keyRaw) == THING_ENDOFLIST &&
                      s->world.things->junks[15].next == THING_ENDOFLIST &&
                      M11_GameView_GetObjectIconIndexForThing(s, key) == 186,
                  "Topaz moves once from floor to hand with its actual icon and detached Next");
    TOPAZ_REQUIRE(dm1heal_walk(s, 1, 3, 5, 0), "walk naturally to the south-facing Topaz lock");
    M11_GameView_Draw(s, fb, 320, 200);
    int x, y, width, boxHeight;
    TOPAZ_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &width, &boxHeight),
                  "the original lock exposes its source wall hitbox");
    const uint32_t tick = s->world.gameTick;
    TOPAZ_REQUIRE(dm1topaz_event_count(s, tick + 1) == 0 &&
                      dm1heal_click(s, fb, x + width / 2, 33 + y + boxHeight / 2),
                  "touch the real Topaz lock with its original key");
    TOPAZ_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                      key_owner_count(s, key) == 0 && dm1topaz_word(keyRaw) == THING_NONE &&
                      s->world.things->junks[15].next == THING_NONE &&
                      keyRaw[2] == 0x93 && keyRaw[3] == 0,
                  "the original lock consumes Topaz and frees canonical plus decoded Next");
    TOPAZ_REQUIRE(s->world.things->sensors[3].sensorType == 0 &&
                      memcmp(sensorRaw, expectedSensor, sizeof(expectedSensor)) == 0 &&
                      dm1topaz_event_count(s, tick + 1) == 1,
                  "OnceOnly disables the exact original lock and queues one delay1 SET");
    for (int i = 0; i < 16 && (tiles[4 * height + 5] & 7) != 0; ++i)
        (void)M11_GameView_AdvanceIdleTick(s);
    TOPAZ_REQUIRE((tiles[4 * height + 5] & 7) == 0 && (tiles[6 * height + 5] & 7) == 4,
                  "Topaz opens only the first door; the following Gold door stays closed");
    TOPAZ_REQUIRE(dm1heal_walk(s, 1, 3, 5, 1) && input(s, M12_MENU_INPUT_UP) &&
                      pose(s, 1, 4, 5, 1) && input(s, M12_MENU_INPUT_UP) &&
                      pose(s, 1, 5, 5, 1) && input(s, M12_MENU_INPUT_TURN_LEFT) &&
                      pose(s, 1, 5, 5, 0),
                  "walk through the actual unlocked door and face the next lock");
    TOPAZ_REQUIRE(!s->partyDead && !s->world.partyDead &&
                      s->world.party.champions[0].hp.current > 0 &&
                      s->world.party.champions[1].hp.current > 0 &&
                      s->world.party.champions[2].hp.current > 0 &&
                      s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] ==
                          actionHand &&
                      s->world.party.champions[2].inventory[flaskSlot] == flask &&
                      key_owner_count(s, actionHand) == 1 && key_owner_count(s, flask) == 1 &&
                      DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                      (tiles[6 * height + 5] & 7) == 4,
                  "living original party and equipment remain playable before the Gold gate");
#undef TOPAZ_REQUIRE
    return 1;
}
#endif
