/* Native PC34 Tomb continuation: open the recorded passages and retrieve
 * the original Winged Key from its floor square. No world-state setters. */
#ifndef DM1_PC34_TOMB_WINGED_KEY_REAL_H
#define DM1_PC34_TOMB_WINGED_KEY_REAL_H

typedef struct Dm1Pc34TombWingedKeyEvidence {
    unsigned char westPassageOpen;
    unsigned char wingedAlcoveOpen;
    unsigned char originalWingedKeyRetrieved;
} Dm1Pc34TombWingedKeyEvidence;

static int dm1_tomb_winged_open_c001_real(
    M11_GameViewState *s, unsigned char *fb,
    int sensorIndex, unsigned short sensorHandle,
    int wallX, int wallY, int targetX, int targetY,
    int approachX, int approachY, int approachDirection,
    const char *label)
{
    struct DungeonSensor_Compat *sensor;
    unsigned char *target;
    int zoneX = 0, zoneY = 0, zoneW = 0, zoneH = 0;

    if (!s || !fb || !label || s->world.party.mapIndex != 6 ||
        sensorIndex < 0 || sensorIndex >= s->world.things->sensorCount ||
        THING_GET_TYPE(sensorHandle) != THING_TYPE_SENSOR ||
        THING_GET_INDEX(sensorHandle) != sensorIndex ||
        targetX < 0 || targetY < 0 ||
        targetX >= s->world.dungeon->maps[6].width ||
        targetY >= s->world.dungeon->maps[6].height)
        return 0;
    sensor = &s->world.things->sensors[sensorIndex];
    target = &s->world.dungeon->tiles[6].squareData[
        targetX * s->world.dungeon->maps[6].height + targetY];
    if (!chain_has(s, 6, wallX, wallY, sensorHandle) ||
        sensor->sensorData != 0 || !sensor->onceOnly || sensor->localEffect ||
        sensor->effect != DM1_EFFECT_SET || sensor->value != 1 ||
        sensor->targetMapX != targetX || sensor->targetMapY != targetY ||
        (*target >> 5) != DUNGEON_ELEMENT_FAKEWALL)
        return 0;

    /* Ian's west passage can already be open on arrival. Accept that only
     * when the original one-shot has retired as well as the fake wall opening. */
    if ((*target & 4u) != 0) {
        if (sensor->sensorType != 0) return 0;
        fprintf(stderr,
            "TOMB_WINGED %s already-open retired sensor%d target6:%d,%d byte%02x tick%u\n",
            label, sensorIndex, targetX, targetY, *target, s->world.gameTick);
        return 1;
    }
    if (sensor->sensorType != 1 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        !dm1fd_walk_with_native_route_combat(
            s, fb, 6, approachX, approachY) ||
        s->world.party.mapIndex != 6 || s->world.party.mapX != approachX ||
        s->world.party.mapY != approachY ||
        !dm1fd_face_with_test_refill(s, approachDirection) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return 0;

    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(
            s, &zoneX, &zoneY, &zoneW, &zoneH) || zoneW <= 0 || zoneH <= 0 ||
        !click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2))
        return 0;
    for (int wait = 0; wait < 32 &&
            (sensor->sensorType != 0 || (*target & 4u) == 0); ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    if (sensor->sensorType != 0 || (*target >> 5) != DUNGEON_ELEMENT_FAKEWALL ||
        (*target & 4u) == 0)
        return 0;
    fprintf(stderr,
        "TOMB_WINGED %s button%d handle%04x target6:%d,%d opened+retired tick%u\n",
        label, sensorIndex, sensorHandle, targetX, targetY, s->world.gameTick);
    return 1;
}

static int dm1_pc34_tomb_winged_key_real(
    M11_GameViewState *s, unsigned char *fb,
    Dm1Pc34TombWingedKeyEvidence *evidence)
{
    const unsigned short firestaff = 0x1467u;
    const unsigned short axe = 0x141eu;
    const unsigned short wingedKey = 0x2884u;
    M11_Dm1FloorItemHostPresentationReceipt receipt;

    if (!s || !fb || !evidence || s->world.party.mapIndex != 6 ||
        s->world.party.mapX != 14 || s->world.party.mapY != 15 ||
        s->world.party.direction != 2 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        !dm1fd_inventory_has_thing(s, firestaff) ||
        dm1cavern_owners(s, firestaff) != 1 ||
        !dm1fd_inventory_has_thing(s, axe) || dm1cavern_owners(s, axe) != 1)
        return 0;
    memset(evidence, 0, sizeof(*evidence));

    if (!dm1_tomb_winged_open_c001_real(
            s, fb, 316, 0x8d3cu, 19, 0, 3, 1, 19, 1, 0,
            "west-passage")) {
        fprintf(stderr,
            "TOMB_WINGED west-passage failed pose6:%d,%d,d%d tick%u\n",
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, s->world.gameTick);
        return 0;
    }
    evidence->westPassageOpen = 1;

    if (!dm1_tomb_winged_open_c001_real(
            s, fb, 396, 0xcd8cu, 1, 10, 0, 2, 0, 10, 1,
            "Winged-Key-alcove")) {
        fprintf(stderr,
            "TOMB_WINGED alcove-button failed pose6:%d,%d,d%d tick%u\n",
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, s->world.gameTick);
        return 0;
    }
    evidence->wingedAlcoveOpen = 1;

    if (!chain_has(s, 6, 0, 1, wingedKey) ||
        dm1cavern_owners(s, wingedKey) != 1 ||
        !dm1fd_walk_with_native_route_combat(s, fb, 6, 0, 2) ||
        s->world.party.mapIndex != 6 || s->world.party.mapX != 0 ||
        s->world.party.mapY != 2 ||
        !dm1fd_face_with_test_refill(s, 0) ||
        !chain_has(s, 6, 0, 1, wingedKey) ||
        dm1cavern_owners(s, wingedKey) != 1 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return 0;

    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
    if (!receipt.valid || !receipt.floorItemLane ||
        !receipt.destinationPixelsChanged || receipt.destinationW <= 0 ||
        receipt.destinationH <= 0 ||
        !click(s, receipt.destinationX + receipt.destinationW / 2,
               receipt.destinationY + receipt.destinationH / 2) ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            wingedKey || chain_has(s, 6, 0, 1, wingedKey) ||
        dm1cavern_owners(s, wingedKey) != 1 || !dm1gem_store(s, fb) ||
        !dm1fd_inventory_has_thing(s, wingedKey) ||
        dm1cavern_owners(s, wingedKey) != 1)
        return 0;

    evidence->originalWingedKeyRetrieved = 1;
    if (!evidence->westPassageOpen || !evidence->wingedAlcoveOpen ||
        !evidence->originalWingedKeyRetrieved ||
        dm1cavern_owners(s, wingedKey) != 1 ||
        !dm1fd_inventory_has_thing(s, wingedKey) ||
        dm1cavern_owners(s, firestaff) != 1 ||
        !dm1fd_inventory_has_thing(s, firestaff) ||
        dm1cavern_owners(s, axe) != 1 ||
        !dm1fd_inventory_has_thing(s, axe) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return 0;
    fprintf(stderr,
        "PASS TOMB_WINGED key%04x original owner1 buttons316/396 verified pose6:%d,%d,d%d tick%u\n",
        wingedKey, s->world.party.mapX, s->world.party.mapY,
        s->world.party.direction, s->world.gameTick);
    return 1;
}

#endif
