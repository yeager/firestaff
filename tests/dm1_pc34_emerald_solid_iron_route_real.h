/* Natural continuation from the verified Emerald-hand endpoint.
 * No pose, Thing, source-record, statistic or RNG writes.
 * MOVESENS.C F0276:1677-1695/1775-1786 owns paired C003 pads;
 * F0272:1191-1208 and F0275:1408-1414/1527-1539 own the Emerald lock. */
#ifndef DM1_PC34_EMERALD_SOLID_IRON_ROUTE_REAL_H
#define DM1_PC34_EMERALD_SOLID_IRON_ROUTE_REAL_H

#define EMERALD_REQUIRE(expression, claim)                                                        \
    do {                                                                                         \
        if (!(expression)) {                                                                     \
            fprintf(stderr, "Emerald/Solid/Iron route: %s at %d:(%d,%d,d%d)\n", claim,             \
                    s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,              \
                    s->world.party.direction);                                                    \
            return 0;                                                                            \
        }                                                                                        \
    } while (0)

static int dm1emerald_pad_effects(const struct SensorEffectList_Compat *list, int sourceIndex)
{
    int count = 0;
    for (int i = 0; i < list->count; ++i)
        count += list->effects[i].sensorType == 3 &&
                 list->effects[i].sourceSensorIndex == sourceIndex;
    return count;
}

static int dm1emerald_no_target_clear(const M11_GameViewState *s)
{
    struct Dm1ProbeEventReader reader = {0};
    struct TimelineEvent_Compat payload;
    int status;
    while ((status = dm1probe_next_event(s, &reader, &payload)) > 0) {
        const struct TimelineEvent_Compat *event = &payload;
        if (event->kind == TIMELINE_EVENT_SQUARE_STATE && event->mapIndex == 1 &&
            event->mapX == 5 && event->mapY == 15 && event->aux1 == 1)
            return 0;
    }
    if (status < 0) return 0;
    return 1;
}

static int dm1_pc34_emerald_solid_iron_route_real(M11_GameViewState *s, unsigned char *fb)
{
    unsigned char *emeraldRaw = s->world.things->rawThingData[THING_TYPE_JUNK] + 20 * 4;
    unsigned char *lockRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + 45 * 8;
    unsigned char *setRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + 31 * 8;
    unsigned char *clearRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + 32 * 8;
    unsigned char expectedLock[8], setSnapshot[8], clearSnapshot[8];
    const struct DungeonSensor_Compat setPad = s->world.things->sensors[31];
    const struct DungeonSensor_Compat clearPad = s->world.things->sensors[32];
    const struct DungeonSensor_Compat lock = s->world.things->sensors[45];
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
    EMERALD_REQUIRE(pose(s, 1, 7, 5, 1) && s->world.party.championCount == 3 &&
                        !s->inventoryPanelActive && flaskSlot >= 0 &&
                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2814 &&
                        dm1_v1_dungeon_get_object_type_pc34(s->world.things, 0x2814) == 188 &&
                        key_owner_count(s, 0x2814) == 1 &&
                        dm1topaz_word(emeraldRaw) == THING_ENDOFLIST &&
                        s->world.things->junks[20].next == THING_ENDOFLIST &&
                        key_owner_count(s, flask) == 1 && key_owner_count(s, weapon) == 1,
                    "resume the actual Emerald-hand endpoint and prior original equipment");
    EMERALD_REQUIRE(setPad.sensorType == 3 && setPad.sensorData == 0 &&
                        setPad.effect == 0 && !setPad.revertEffect && !setPad.onceOnly &&
                        setPad.audible && setPad.value == 1 && !setPad.localEffect &&
                        setPad.targetMapX == 5 && setPad.targetMapY == 15 &&
                        clearPad.sensorType == 3 && clearPad.sensorData == 0 &&
                        clearPad.effect == 1 && !clearPad.revertEffect && !clearPad.onceOnly &&
                        clearPad.audible && clearPad.value == 1 && !clearPad.localEffect &&
                        clearPad.targetMapX == 5 && clearPad.targetMapY == 15 &&
                        chain_has(s, 1, 2, 15, 0x0c1f) && chain_has(s, 1, 3, 15, 0x0c20) &&
                        dm1gold_square(s, 5, 15) == 0x94,
                    "the real adjacent C003 pads have opposed SET/CLEAR effects on the closed door");
    EMERALD_REQUIRE(lock.sensorType == 4 && lock.sensorData == 188 && lock.effect == 0 &&
                        lock.onceOnly && lock.audible && lock.value == 1 && !lock.localEffect &&
                        lock.targetMapX == 11 && lock.targetMapY == 12 &&
                        chain_has(s, 1, 12, 13, 0xcc2d) && dm1gold_square(s, 11, 12) == 0x9c &&
                        chain_has(s, 1, 14, 7, 0x6811) && key_owner_count(s, 0x2811) == 1 &&
                        chain_has(s, 1, 15, 10, 0x2810) && key_owner_count(s, 0x2810) == 1 &&
                        chain_has(s, 1, 15, 10, 0x1837) && key_owner_count(s, 0x1837) == 1 &&
                        dm1_v1_dungeon_get_object_type_pc34(s->world.things, 0x2811) == 178 &&
                        dm1_v1_dungeon_get_object_type_pc34(s->world.things, 0x2810) == 176,
                    "the original Emerald gate and Solid/Iron floor keys remain untouched");
    memcpy(expectedLock, lockRaw, sizeof(expectedLock));
    expectedLock[2] &= 0x80;
    memcpy(setSnapshot, setRaw, sizeof(setSnapshot));
    memcpy(clearSnapshot, clearRaw, sizeof(clearSnapshot));

    /* Fixed ordinary-input waypoints avoid the real CLEAR pad at (3,15).
     * dm1gold_steps checks each actual pose against F0702 before proceeding. */
    EMERALD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_DOWN, 4) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 4) &&
                        dm1gold_steps(s, M12_MENU_INPUT_DOWN, 2) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 2) &&
                        dm1gold_steps(s, M12_MENU_INPUT_DOWN, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 2) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 2) && pose(s, 1, 1, 15, 1),
                    "walk naturally to the original SET-pad approach through prior open corridors");
    struct MovementResult_Compat projected;
    EMERALD_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &s->world.party,
                                                 MOVE_FORWARD, &projected) &&
                        projected.newMapIndex == 1 && projected.newMapX == 2 &&
                        projected.newMapY == 15,
                    "the next actual forward step selects the SET pad, not its CLEAR neighbor");
    /* Observe the receipt before the usual idle/cooldown helper consumes
     * its delay1 event. The party position is changed only by normal input. */
    uint32_t padCommandTick=s->world.gameTick;
    EMERALD_REQUIRE(M11_GameView_HandleInput(s, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                        pose(s, 1, 2, 15, 1),
                    "ordinary input enters the original SET pad");
    /* F0272 uses the still-open command T. END(T) dispatches T before
     * opening post-input T+1; the Value1 event remains queued at T+1. */
    EMERALD_REQUIRE(s->world.gameTick==padCommandTick+1&&
                        dm1gold_events(s, 5, 15, 0, padCommandTick + setPad.value) == 1 &&
                        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.enterEffects, 31) == 1 &&
                        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.enterEffects, 32) == 0 &&
                        dm1emerald_no_target_clear(s) &&
                        memcmp(setRaw, setSnapshot, sizeof(setSnapshot)) == 0 &&
                        memcmp(clearRaw, clearSnapshot, sizeof(clearSnapshot)) == 0,
                    "the actual SET-pad entry queues one source delay1 SET and preserves both repeatable owners");
    for (int tick = 0; tick < 5; ++tick) (void)M11_GameView_AdvanceIdleTick(s);
    EMERALD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_TURN_LEFT, 1) &&
                        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.leaveEffects, 31) == 0 &&
                        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.enterEffects, 31) == 0 &&
                        dm1gold_steps(s, M12_MENU_INPUT_TURN_RIGHT, 1) &&
                        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.leaveEffects, 31) == 0 &&
                        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.enterEffects, 31) == 0 &&
                        pose(s, 1, 2, 15, 1),
                    "ordinary in-place turns do not retrigger a C003 data0 pad");
    for (int i = 0; i < 16 && (dm1gold_square(s, 5, 15) & 7) != 0; ++i)
        (void)M11_GameView_AdvanceIdleTick(s);
    EMERALD_REQUIRE((dm1gold_square(s, 5, 15) & 7) == 0 &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) && pose(s, 1, 2, 16, 1) &&
                        dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.leaveEffects, 31) == 0 &&
                        dm1emerald_no_target_clear(s) && (dm1gold_square(s, 5, 15) & 7) == 0,
                    "leaving the genuine non-HOLD pad preserves its opened door");
    EMERALD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_UP, 2) && pose(s, 1, 4, 16, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 1) && pose(s, 1, 4, 15, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 1) && pose(s, 1, 5, 15, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 5) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 1) && pose(s, 1, 11, 13, 1),
                    "bypass the CLEAR pad and cross the actual pad-opened door to the Emerald lock");
    EMERALD_REQUIRE(dm1emerald_no_target_clear(s) &&
                        memcmp(setRaw, setSnapshot, sizeof(setSnapshot)) == 0 &&
                        memcmp(clearRaw, clearSnapshot, sizeof(clearSnapshot)) == 0 &&
                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2814,
                    "the bypass preserves both pad records and the original held Emerald");
    M11_GameView_Draw(s, fb, 320, 200);
    int x, y, width, height;
    EMERALD_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &width, &height),
                    "the current genuine Emerald lock exposes its source wall hitbox");
    uint32_t lockTick = s->world.gameTick;
    EMERALD_REQUIRE(dm1gold_events(s, 11, 12, 0, lockTick + 1) == 0 &&
                        dm1heal_click(s, fb, x + width / 2, 33 + y + height / 2) &&
                        dm1gold_events(s, 11, 12, 0, lockTick + 1) == 1 &&
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                        key_owner_count(s, 0x2814) == 0 && dm1topaz_word(emeraldRaw) == THING_NONE &&
                        s->world.things->junks[20].next == THING_NONE &&
                        emeraldRaw[2] == 0x95 && emeraldRaw[3] == 0 &&
                        s->world.things->sensors[45].sensorType == 0 &&
                        memcmp(lockRaw, expectedLock, sizeof(expectedLock)) == 0,
                    "the real lock consumes Emerald plus its OnceOnly owner and queues one SET");
    for (int i = 0; i < 16 && (dm1gold_square(s, 11, 12) & 7) != 0; ++i)
        (void)M11_GameView_AdvanceIdleTick(s);
    EMERALD_REQUIRE((dm1gold_square(s, 11, 12) & 7) == 0 &&
                        dm1gold_steps(s, M12_MENU_INPUT_TURN_LEFT, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 1) && pose(s, 1, 11, 12, 0) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 2) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 3) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_TURN_RIGHT, 1) && pose(s, 1, 13, 7, 1),
                    "walk through the real Emerald-opened door to the original Solid Key approach");
    EMERALD_REQUIRE(dm1gold_pick_key(s, fb, 14, 7, 0x2811, 178) &&
                        key_owner_count(s, 0x2811) == 1 && dm1gold_store_hand(s, fb),
                    "pick up original Solid through real floor UI and store it in an actual empty slot");
    int solidSlot = -1;
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
        unsigned short item = s->world.party.champions[1].inventory[slot];
        if (item != THING_NONE && item != THING_ENDOFLIST && (item & 0x3fffu) == 0x2811)
            solidSlot = slot;
    }
    EMERALD_REQUIRE(solidSlot >= 0 && key_owner_count(s, 0x2811) == 1 &&
                        !chain_has(s, 1, 14, 7, 0x2811),
                    "retain the genuinely obtained Solid in its actual inventory slot");
    EMERALD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_DOWN, 1) && pose(s, 1, 12, 7, 1),
                    "walk back from the original Solid approach");
    EMERALD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 3) && pose(s, 1, 12, 10, 1),
                    "follow the source corridor toward Iron");
    /* Original (13,10) is a wall. Stay on the genuine southern corridor:
     * (12,11) -> (13,11) -> (14,11), then approach Iron from (14,10). */
    EMERALD_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) && pose(s, 1, 12, 11, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_UP, 2) && pose(s, 1, 14, 11, 1) &&
                        dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 1) && pose(s, 1, 14, 10, 1),
                    "reach Iron's actual shared floor-pile approach through the southern corridor");
    EMERALD_REQUIRE(dm1gold_pick_key(s, fb, 15, 10, 0x2810, 176) &&
                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2810 &&
                        key_owner_count(s, 0x2810) == 1 && key_owner_count(s, 0x1837) == 1 &&
                        !chain_has(s, 1, 15, 10, 0x2810) &&
                        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK] + 16 * 4) ==
                            THING_ENDOFLIST && s->world.things->junks[16].next == THING_ENDOFLIST,
                    "obtain the original Iron through ordinary pile pickup while preserving the original trousers");
    const unsigned short priorItems[] = {0x183e, 0x1415, 0x1416, 0x1410, 0x183f};
    for (size_t i = 0; i < sizeof(priorItems) / sizeof(*priorItems); ++i)
        EMERALD_REQUIRE(key_owner_count(s, priorItems[i]) == 1,
                        "every earlier genuinely picked or untouched extra item retains one owner");
    EMERALD_REQUIRE(!s->partyDead && !s->world.partyDead && pose(s, 1, 14, 10, 1) &&
                        s->world.party.champions[0].hp.current > 0 &&
                        s->world.party.champions[1].hp.current > 0 &&
                        s->world.party.champions[2].hp.current > 0 &&
                        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] == weapon &&
                        s->world.party.champions[2].inventory[flaskSlot] == flask &&
                        (s->world.party.champions[1].inventory[solidSlot] & 0x3fffu) == 0x2811 &&
                        key_owner_count(s, flask) == 1 && key_owner_count(s, weapon) == 1 &&
                        key_owner_count(s, 0x2811) == 1 && key_owner_count(s, 0x2814) == 0 &&
                        key_owner_count(s, 0x280e) == 0 && key_owner_count(s, 0x280f) == 0 &&
                        key_owner_count(s, 0xa854) == 0 &&
                        s->world.things->groups[169].health[0] == 0 &&
                        key_owner_count(s, (THING_TYPE_GROUP << 10) | 169) == 0 &&
                        !s->inventoryPanelActive,
                    "finish the continuous living route with genuine Iron and stored Solid, preserving prior play");
    return 1;
}
#undef EMERALD_REQUIRE
#endif
