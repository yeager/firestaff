/* Native PC34 return leg from the Amalgam to the Chaos entrance.  This uses
 * only ordinary movement, the original C003/C008 floor sensors and stairs. */
#ifndef DM1_PC34_COMPLETE_STAFF_CHAOS_RETURN_REAL_H
#define DM1_PC34_COMPLETE_STAFF_CHAOS_RETURN_REAL_H

static int dm1cs_return_axe_owned(M11_GameViewState *s)
{
    if (!s || dm1cavern_owners(s, 0x141eu) != 1) return 0;
    return 1; /* carried, on a floor, or with the Giggler that stole it */
}

static int dm1cs_return_failed(const M11_GameViewState *s,
                               const char *function, int line)
{
    if (s) fprintf(stderr,
        "STAFF_CHAOS_RETURN_CHECK %s:%d tick%u pose%d:%d,%d,d%d staffowners%d axeowners%d teleporter%02x sensor539type%d outcome[%s]\n",
        function, line, s->world.gameTick, s->world.party.mapIndex,
        s->world.party.mapX, s->world.party.mapY, s->world.party.direction,
        dm1cavern_owners(s, 0x9450u), dm1cavern_owners(s, 0x141eu),
        (s->world.dungeon && s->world.dungeon->tiles &&
         s->world.party.mapIndex == 13)
            ? s->world.dungeon->tiles[13].squareData[
                  23 * s->world.dungeon->maps[13].height + 1]
            : 0,
        (s->world.things && s->world.things->sensors &&
         s->world.things->sensorCount > 539)
            ? s->world.things->sensors[539].sensorType : -1,
        s->lastOutcome);
    if (s && s->world.dungeon && s->world.dungeon->maps &&
        s->world.dungeon->tiles && s->world.dungeon->header.mapCount > 13 &&
        s->world.things && s->world.things->sensors &&
        s->world.things->sensorCount > 539) {
        const int h = s->world.dungeon->maps[12].height;
        fprintf(stderr,
            "STAFF_TRAP_CHECK junk28b0owners%d C001types%d/%d fakewalls%02x/%02x\n",
            dm1cavern_owners(s, 0x28b0u),
            s->world.things->sensors[433].sensorType,
            s->world.things->sensors[432].sensorType,
            s->world.dungeon->tiles[12].squareData[3 * h + 9],
            s->world.dungeon->tiles[12].squareData[8 * h + 8]);
    }
    return 0;
}

static int dm1cs_return_trap_applied(M11_GameViewState *s)
{
    const int h = s->world.dungeon->maps[12].height;
    return !chain_has(s, 13, 23, 1, 0x28b0u) &&
        chain_has(s, 12, 5, 9, 0x28b0u) &&
        dm1cavern_owners(s, 0x28b0u) == 1 &&
        s->world.things->sensors[433].sensorType == DM1_SENSOR_DISABLED &&
        s->world.things->sensors[432].sensorType == DM1_SENSOR_DISABLED &&
        (s->world.dungeon->tiles[12].squareData[3 * h + 9] & 0xe4u) == 0xc0u &&
        (s->world.dungeon->tiles[12].squareData[8 * h + 8] & 0xe4u) == 0xc0u &&
        s->world.things->junks[176].type == 6 &&
        s->world.things->junks[176].doNotDiscard == 1;
}

static int dm1_pc34_complete_staff_chaos_return_real(
    M11_GameViewState *s, unsigned char *fb)
{
    struct DungeonSensor_Compat *doorPlate;
    struct DungeonSensor_Compat *portalPlate;
    struct DungeonTeleporter_Compat *portal;
    unsigned char *doorSquare;
    unsigned char *portalSquare;
    unsigned char doorStateBefore;
    uint32_t beforeTick;

    if (!s || !fb || !s->world.dungeon || !s->world.dungeon->maps ||
        s->world.dungeon->header.mapCount <= 13 || !s->world.dungeon->tiles ||
        !s->world.things || !s->world.things->sensors ||
        !s->world.things->teleporters || s->world.party.mapIndex != 13 ||
        s->world.party.mapX != 24 || s->world.party.mapY != 4 ||
        s->world.party.direction != 0 ||
        !dm1fd_inventory_has_thing(s, 0x9450u) ||
        dm1cavern_owners(s, 0x9450u) != 1 ||
        !dm1cs_return_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1 ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, 0x9450u) != 28 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        s->world.things->sensorCount <= 539 ||
        !s->world.things->junks || s->world.things->junkCount <= 176 ||
        s->world.things->teleporterCount <= 80)
        return dm1cs_return_failed(s, __func__, __LINE__);

    /* F0250 opens TP80; F0249/F0267 then transport its protected Junk
     * object to the isolated C001 pair on map12. Their CLEAR effects close
     * the two originally open fake walls. This is a remote puzzle mechanism,
     * not a walkable party entrance. Verify its genuine object lifetime. */
    if (!chain_has(s, 13, 23, 1, 0x28b0u) ||
        chain_has(s, 12, 5, 9, 0x28b0u) ||
        dm1cavern_owners(s, 0x28b0u) != 1 ||
        s->world.things->junks[176].type != 6 ||
        !s->world.things->junks[176].doNotDiscard ||
        (s->world.dungeon->tiles[12].squareData[
            3 * s->world.dungeon->maps[12].height + 9] & 0xe4u) != 0xc4u ||
        (s->world.dungeon->tiles[12].squareData[
            8 * s->world.dungeon->maps[12].height + 8] & 0xe4u) != 0xc4u)
        return dm1cs_return_failed(s, __func__, __LINE__);
    for (int i = 432; i <= 433; ++i) {
        const struct DungeonSensor_Compat *sensor = &s->world.things->sensors[i];
        if (!chain_has(s, 12, 5, 9,
                (unsigned short)((THING_TYPE_SENSOR << 10) | i)) ||
            sensor->sensorType != DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT ||
            sensor->sensorData != 0 || sensor->effect != DM1_EFFECT_CLEAR ||
            !sensor->onceOnly || sensor->localEffect || sensor->value != 1 ||
            sensor->targetMapX != (i == 433 ? 3 : 8) ||
            sensor->targetMapY != (i == 433 ? 9 : 8))
            return dm1cs_return_failed(s, __func__, __LINE__);
    }

    doorPlate = &s->world.things->sensors[200];
    portalPlate = &s->world.things->sensors[539];
    portal = &s->world.things->teleporters[80];
    doorSquare = &s->world.dungeon->tiles[13].squareData[
        22 * s->world.dungeon->maps[13].height + 5];
    portalSquare = &s->world.dungeon->tiles[13].squareData[
        23 * s->world.dungeon->maps[13].height + 1];

    /* PC34 DUNGEON.DAT map 13: the shared plate lists C003 sensor 200 before
     * C008 sensor 539. C003 CLEARs the Door at 22,5; C008 is the once-only
     * possession check that SETs the Teleporter at 23,1. */
    if (!chain_has(s, 13, 24, 7, 0x0cc8u) ||
        !chain_has(s, 13, 24, 7, 0x0e1bu) ||
        doorPlate->next != 0x0e1bu ||
        doorPlate->sensorType != DM1_SENSOR_FLOOR_PARTY ||
        doorPlate->effect != DM1_EFFECT_CLEAR || doorPlate->onceOnly ||
        doorPlate->targetMapX != 22 || doorPlate->targetMapY != 5 ||
        portalPlate->sensorType != DM1_SENSOR_FLOOR_PARTY_POSSESSION ||
        portalPlate->sensorData != 28 || portalPlate->effect != DM1_EFFECT_SET ||
        !portalPlate->onceOnly || portalPlate->targetMapX != 23 ||
        portalPlate->targetMapY != 1 || (*portalSquare & 0x08u) ||
        (*doorSquare >> 5) != DUNGEON_ELEMENT_DOOR ||
        THING_GET_TYPE(F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon, s->world.things, 13, 23, 1)) !=
                THING_TYPE_TELEPORTER ||
        portal->targetMapIndex != 12 || portal->targetMapX != 5 ||
        portal->targetMapY != 9 || portal->rotation != 0 ||
        portal->absoluteRotation || portal->scope != 3)
        return dm1cs_return_failed(s, __func__, __LINE__);

    doorStateBefore = (unsigned char)(*doorSquare & 0x07u);
    /* Play without help: the Red Dragon stands between this room and the
     * only way out, and it wins an open fight. Step round it. */
    const int roundDragon = getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") != NULL;
    if (roundDragon) (void)dm1retry_checkpoint(s, "beside the Red Dragon", 8, 5);
    const int reachedPlate = roundDragon ? dm1fd_evade(s, 13, 24, 7, 2) :
        dm1fd_walk_with_native_route_combat(s, fb, 13, 24, 7);
    if (!reachedPlate ||
        s->world.party.mapIndex != 13 || s->world.party.mapX != 24 ||
        s->world.party.mapY != 7 || s->partyDead || s->world.partyDead ||
        !dm1fd_inventory_has_thing(s, 0x9450u) ||
        dm1cavern_owners(s, 0x9450u) != 1 ||
        !dm1cs_return_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return dm1cs_return_failed(s, __func__, __LINE__);

    /* The original delay is one tick. C003 can already have closed its
     * door on the earlier trip to the Amalgam, so another CLEAR need not
     * change that tile. Require C008's new portal activation and retirement. */
    for (int wait = 0; wait < 64 &&
         (!(*portalSquare & 0x08u) || !dm1cs_return_trap_applied(s)); ++wait) {
        if (!dm1fd_test_refill_idle_tick(s) || s->partyDead || s->world.partyDead)
            return dm1cs_return_failed(s, __func__, __LINE__);
    }
    if (!(*portalSquare & 0x08u) ||
        !dm1cs_return_trap_applied(s) ||
        portalPlate->sensorType != DM1_SENSOR_DISABLED ||
        !dm1fd_inventory_has_thing(s, 0x9450u) ||
        dm1cavern_owners(s, 0x9450u) != 1 ||
        !dm1cs_return_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return dm1cs_return_failed(s, __func__, __LINE__);

    fprintf(stderr,
        "STAFF_CHAOS_PLATE C008539 retired TP80 enabled; Junk28b0 moved to12:5,9 owner1 C001433/432 retired fakewallsC4->C0; C003 Door22,5 state%u->%u tick%u\n",
        doorStateBefore, *doorSquare & 7u, s->world.gameTick);

    /* The isolated TP80 square has four wall neighbours. Return through
     * the original up-stair at (6,9), whose only floor neighbour is (7,9). */
    if ((roundDragon && !dm1fd_evade(s, 13, 7, 9, 2)) ||
        !dm1fd_walk_with_native_route_combat(s, fb, 13, 7, 9) ||
        s->world.party.mapIndex != 13 || s->world.party.mapX != 7 ||
        s->world.party.mapY != 9 || !dm1fd_face_with_test_refill(s, 3) ||
        s->world.party.direction != 3 || !(*portalSquare & 0x08u) ||
        portalPlate->sensorType != DM1_SENSOR_DISABLED ||
        !dm1fd_inventory_has_thing(s, 0x9450u) ||
        dm1cavern_owners(s, 0x9450u) != 1 ||
        !dm1cs_return_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return dm1cs_return_failed(s, __func__, __LINE__);

    struct PartyState_Compat predicted = s->world.party;
    struct StairsTransitionResult_Compat transition;
    predicted.mapX = 6;
    predicted.mapY = 9;
    if (!F0705_MOVEMENT_ResolveStairsTransition_Compat(
            s->world.dungeon, &predicted, &transition) ||
        !transition.transitioned || !transition.stairUp ||
        transition.toMapIndex != 12 || transition.newMapX != 6 ||
        transition.newMapY != 11 || transition.newDirection != 3)
        return dm1cs_return_failed(s, __func__, __LINE__);

    for (int wait = 0; wait < 256 &&
         (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
          s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0); ++wait) {
        if (!dm1fd_test_refill_idle_tick(s))
            return dm1cs_return_failed(s, __func__, __LINE__);
    }
    if (s->dm1V1MovementPipeline.disabledMovementTicks != 0 ||
        s->dm1V1MovementPipeline.projectileDisabledMovementTicks != 0)
        return dm1cs_return_failed(s, __func__, __LINE__);

    beforeTick = s->world.gameTick;
    if (!dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) ||
        s->world.gameTick != beforeTick + 1u ||
        s->world.party.mapIndex != 12 || s->world.party.mapX != 6 ||
        s->world.party.mapY != 11 || s->world.party.direction != 3 ||
        !dm1fd_inventory_has_thing(s, 0x9450u) ||
        dm1cavern_owners(s, 0x9450u) != 1 ||
        !dm1cs_return_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1 ||
        !chain_has(s, 13, 24, 3, 0x1467u) ||
        dm1cavern_owners(s, 0x1467u) != 1 ||
        dm1fd_inventory_has_thing(s, 0x1467u) ||
        !dm1iron_party_alive(s))
        return dm1cs_return_failed(s, __func__, __LINE__);

    fprintf(stderr,
        "PASS STAFF_CHAOS_RETURN C008539 enabled original TP80; native stair 13:6,9 -> 12:6,11,d3; staff/Axe retained tick%u\n",
        s->world.gameTick);
    return 1;
}

#endif
