/* Native PC34 Dragon Amalgam sequence. All Things, spells, inventory moves,
 * door effects and exchanges use the ordinary runtime and rendered UI. */
#ifndef DM1_PC34_DRAGON_AMALGAM_REAL_H
#define DM1_PC34_DRAGON_AMALGAM_REAL_H

static int dm1dragon_amalgam_failed(const M11_GameViewState *s,
                                   const char *function, int line)
{
    if (s) fprintf(stderr,
        "DRAGON_AMALGAM_CHECK %s:%d tick%u pose%d:%d,%d,d%d mana%d/%d gate%d runes%d panel%d caster%d ready%04x cursor%04x outcome[%s]\n",
        function, line, s->world.gameTick, s->world.party.mapIndex,
        s->world.party.mapX, s->world.party.mapY, s->world.party.direction,
        s->world.party.champions[0].mana.current, s->world.party.champions[0].mana.maximum,
        s->actionDisabledTicks[0], s->spellBuffer.runeCount, s->spellPanelOpen,
        s->dm1SpellCasting.magicCasterIndex,
        s->world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT],
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s), s->lastOutcome);
    return 0;
}

typedef struct Dm1Pc34DragonAmalgamEvidence {
    unsigned char fakewallButtonOpened;
    unsigned char ashesRecovered;
    unsigned char dragonKeyRecovered;
    unsigned char dragonDoorOpened;
    unsigned char zokathraCast;
    unsigned char plasmaConsumed;
    unsigned char originalFirestaffExchanged;
    unsigned char completeFirestaffRecovered;
} Dm1Pc34DragonAmalgamEvidence;

static int dm1dragon_amalgam_axe_owned(M11_GameViewState *s)
{
    if (!s || dm1cavern_owners(s, 0x141eu) != 1) return 0;
    if (dm1fd_inventory_has_thing(s, 0x141eu)) return 1;
    for (int map = 0; map < s->world.dungeon->header.mapCount; ++map)
        if (find_floor_thing(s, map, 0x141eu, NULL, NULL)) return 1;
    return 0;
}

static int dm1dragon_amalgam_idle_tick(M11_GameViewState *s)
{
    if (!s || M11_GameView_AdvanceIdleTick(s) == M11_GAME_INPUT_IGNORED)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    return dm1iron_party_alive(s);
}

static int dm1dragon_amalgam_open_button_fakewall_real(
    M11_GameViewState *s, unsigned char *fb)
{
    const unsigned short first = 0xccb3u;
    const unsigned short second = 0xcd10u;
    const int firstIndex = 179, secondIndex = 272;
    unsigned char *target;
    int x = 0, y = 0, w = 0, h = 0;
    if (!s || !fb || s->world.party.mapIndex != 13 ||
        s->world.things->sensorCount <= secondIndex ||
        !dm1fd_walk_with_native_route_combat(s, fb, 13, 17, 5) ||
        s->world.party.mapIndex != 13 || s->world.party.mapX != 17 ||
        s->world.party.mapY != 5 || !dm1fd_face_with_test_refill(s, 1) ||
        s->world.party.direction != 1 ||
        !chain_has(s, 13, 18, 5, first) ||
        !chain_has(s, 13, 18, 5, second))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    const struct DungeonSensor_Compat originalFirst =
        s->world.things->sensors[firstIndex];
    const struct DungeonSensor_Compat originalSecond =
        s->world.things->sensors[secondIndex];
    target = &s->world.dungeon->tiles[13].squareData[
        17 * s->world.dungeon->maps[13].height + 6];
    if (originalFirst.sensorType != 1 || originalFirst.sensorData != 0 ||
        originalFirst.effect != DM1_EFFECT_TOGGLE ||
        originalFirst.onceOnly || originalFirst.value != 1 ||
        !originalFirst.localEffect || originalFirst.targetMapX != 0 ||
        originalFirst.targetMapY != 0 || originalFirst.targetCell != 1 ||
        originalSecond.sensorType != 1 || originalSecond.sensorData != 0 ||
        originalSecond.effect != DM1_EFFECT_TOGGLE ||
        originalSecond.onceOnly || originalSecond.value != 1 ||
        originalSecond.localEffect || originalSecond.targetMapX != 17 ||
        originalSecond.targetMapY != 6 || originalSecond.targetCell != 1 ||
        (*target >> 5) != DUNGEON_ELEMENT_FAKEWALL || (*target & 4u))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
        w <= 0 || h <= 0 ||
        !click(s, x + w / 2, 33 + y + h / 2))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    for (int wait = 0; wait < 64 && !(*target & 4u); ++wait)
        if (!dm1dragon_amalgam_idle_tick(s)) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    if ((*target >> 5) != DUNGEON_ELEMENT_FAKEWALL || !(*target & 4u) ||
        !chain_has(s, 13, 18, 5, first) ||
        !chain_has(s, 13, 18, 5, second) ||
        s->world.things->sensors[firstIndex].sensorType != 1 ||
        s->world.things->sensors[secondIndex].sensorType != 1)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    fprintf(stderr,
        "DRAGON_BUTTON C001 179/272 opened fakewall17,6 byte%02x tick%u\n",
        *target, s->world.gameTick);
    return 1;
}

static unsigned short dm1dragon_amalgam_thing_ref(int type, int index)
{
    return (unsigned short)(((type & 0x0f) << 10) | (index & 0x03ff));
}

static int dm1dragon_amalgam_store_cursor(M11_GameViewState *s,
                                           unsigned char *fb)
{
    unsigned short item = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if (!s || !fb || item == THING_NONE || item == THING_ENDOFLIST) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    for (int hero = 0; hero < s->world.party.championCount; ++hero) {
        if (!s->world.party.champions[hero].present ||
            !dm1heal_open_inventory(s, fb, hero))
            continue;
        for (int slot = CHAMPION_SLOT_BACKPACK_1;
             slot <= CHAMPION_SLOT_BACKPACK_17; ++slot) {
            if (slot == CHAMPION_SLOT_HAND_LEFT ||
                slot == CHAMPION_SLOT_HAND_RIGHT)
                continue;
            if (s->world.party.champions[hero].inventory[slot] != THING_NONE)
                continue;
            if (dm1heal_click_slot(s, fb, slot) &&
                (s->world.party.champions[hero].inventory[slot] & 0x3fffu) ==
                    (item & 0x3fffu) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE) {
                if (!dm1heal_close_inventory(s, fb, hero)) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
                return dm1fd_inventory_has_thing(s, item) &&
                    dm1cavern_owners(s, item) == 1;
            }
        }
        (void)dm1heal_close_inventory(s, fb, hero);
    }
    return dm1dragon_amalgam_failed(s, __func__, __LINE__);
}

static int dm1dragon_amalgam_take_to_cursor(M11_GameViewState *s,
                                             unsigned char *fb,
                                             unsigned short wanted)
{
    int hero = -1, slot = -1;
    if (!s || !fb || dm1cavern_owners(s, wanted) != 1 ||
        !dm1fd_inventory_has_thing(s, wanted))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    unsigned short held = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if ((held & 0x3fffu) == (wanted & 0x3fffu)) return 1;
    if (held != THING_NONE && held != THING_ENDOFLIST &&
        !dm1dragon_amalgam_store_cursor(s, fb))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    for (int h = 0; h < s->world.party.championCount; ++h)
        for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i)
            if ((s->world.party.champions[h].inventory[i] & 0x3fffu) ==
                (wanted & 0x3fffu)) {
                if (hero >= 0) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
                hero = h;
                slot = i;
            }
    if (hero < 0 || slot < 0 || !dm1heal_open_inventory(s, fb, hero) ||
        !dm1heal_click_slot(s, fb, slot) ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            (wanted & 0x3fffu))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    return dm1heal_close_inventory(s, fb, hero) &&
        dm1cavern_owners(s, wanted) == 1;
}

static int dm1dragon_amalgam_pick_original_floor_pair(
    M11_GameViewState *s, unsigned char *fb)
{
    const unsigned short key = 0x285eu;
    const unsigned short ashes = 0x285au;
    unsigned char gotKey = 0, gotAshes = 0;
    if (!s || !fb || s->world.party.mapIndex != 13 ||
        !chain_has(s, 13, 18, 8, key) || !chain_has(s, 13, 18, 8, ashes) ||
        dm1cavern_owners(s, key) != 1 || dm1cavern_owners(s, ashes) != 1 ||
        s->world.things->junks[THING_GET_INDEX(key)].type != 12 ||
        s->world.things->junks[THING_GET_INDEX(ashes)].type != 4 ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, key) != 179 ||
        !dm1fd_walk_with_native_route_combat(s, fb, 13, 18, 7) ||
        s->world.party.mapX != 18 || s->world.party.mapY != 7 ||
        !dm1fd_face_with_test_refill(s, 2))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    for (int attempt = 0; attempt < 4 && (!gotKey || !gotAshes); ++attempt) {
        unsigned short visible[16];
        int count = 0, matched = 0;
        unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon, s->world.things, 13, 18, 8);
        while (thing != THING_NONE && thing != THING_ENDOFLIST) {
            if (count >= 16) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
            visible[count++] = thing;
            thing = F0512_DUNGEON_GetThingNext_Compat(s->world.things, thing);
        }
        if (count == 0 || DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) !=
                              THING_NONE)
            return dm1dragon_amalgam_failed(s, __func__, __LINE__);
        M11_Dm1FloorItemHostPresentationReceipt receipt;
        M11_GameView_Draw(s, fb, 320, 200);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
        if (!receipt.valid || !receipt.floorItemLane ||
            !receipt.destinationPixelsChanged || receipt.destinationW <= 0 ||
            receipt.destinationH <= 0 ||
            !click(s, receipt.destinationX + receipt.destinationW / 2,
                   receipt.destinationY + receipt.destinationH / 2))
            return dm1dragon_amalgam_failed(s, __func__, __LINE__);
        unsigned short picked =
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
        for (int i = 0; i < count; ++i)
            if ((visible[i] & 0x3fffu) == (picked & 0x3fffu)) ++matched;
        if (matched != 1 || dm1cavern_owners(s, picked) != 1 ||
            chain_has(s, 13, 18, 8, picked))
            return dm1dragon_amalgam_failed(s, __func__, __LINE__);
        if ((picked & 0x3fffu) == key) {
            if (gotKey || s->world.things->junks[THING_GET_INDEX(picked)].type != 12 ||
                dm1_v1_dungeon_get_object_type_pc34(s->world.things, picked) != 179)
                return dm1dragon_amalgam_failed(s, __func__, __LINE__);
            gotKey = 1;
        } else if ((picked & 0x3fffu) == ashes) {
            if (gotAshes || s->world.things->junks[THING_GET_INDEX(picked)].type != 4)
                return dm1dragon_amalgam_failed(s, __func__, __LINE__);
            gotAshes = 1;
        } else {
            return dm1dragon_amalgam_failed(s, __func__, __LINE__);
        }
        if (!dm1dragon_amalgam_store_cursor(s, fb)) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
        fprintf(stderr,
            "DRAGON_FLOOR_PICK thing%04x key%d ashes%d tick%u\n",
            picked, gotKey, gotAshes, s->world.gameTick);
    }
    return gotKey && gotAshes &&
        !chain_has(s, 13, 18, 8, key) && !chain_has(s, 13, 18, 8, ashes) &&
        dm1fd_inventory_has_thing(s, key) && dm1cavern_owners(s, key) == 1 &&
        dm1fd_inventory_has_thing(s, ashes) && dm1cavern_owners(s, ashes) == 1;
}

static int dm1dragon_amalgam_open_key_door_real(
    M11_GameViewState *s, unsigned char *fb)
{
    struct DungeonSensor_Compat *lock;
    unsigned char *tile;
    unsigned short door = THING_NONE, thing;
    int found = 0, x = 0, y = 0, w = 0, h = 0;
    const unsigned short key = 0x285eu;
    if (!s || !fb || s->world.party.mapIndex != 13 ||
        s->world.things->sensorCount <= 287 ||
        !chain_has(s, 13, 23, 8, 0x8d1fu))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    lock = &s->world.things->sensors[287];
    tile = &s->world.dungeon->tiles[13].squareData[
        24 * s->world.dungeon->maps[13].height + 8];
    thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, 13, 24, 8);
    for (int guard = 0; thing != THING_NONE && thing != THING_ENDOFLIST; ++guard) {
        if (guard >= 64) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
        if (THING_GET_TYPE(thing) == THING_TYPE_DOOR) {
            door = thing;
            ++found;
        }
        thing = F0512_DUNGEON_GetThingNext_Compat(s->world.things, thing);
    }
    if (found != 1 || *tile != 0x9cu || lock->sensorType != 4 ||
        lock->sensorData != 179 || !lock->onceOnly || lock->localEffect ||
        lock->effect != DM1_EFFECT_SET || lock->value != 1 ||
        lock->targetMapX != 24 || lock->targetMapY != 8 ||
        !dm1fd_inventory_has_thing(s, key) || dm1cavern_owners(s, key) != 1 ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, key) != 179 ||
        !dm1fd_walk_with_native_route_combat(s, fb, 13, 23, 9) ||
        s->world.party.mapX != 23 || s->world.party.mapY != 9 ||
        !dm1fd_face_with_test_refill(s, 0) ||
        !dm1dragon_amalgam_take_to_cursor(s, fb, key))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
        w <= 0 || h <= 0 || !click(s, x + w / 2, 33 + y + h / 2) ||
        dm1cavern_owners(s, key) != 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        lock->sensorType != 0)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    for (int wait = 0; wait < 64 && (*tile & 7u) != 0; ++wait)
        if (!dm1dragon_amalgam_idle_tick(s)) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    if (((*tile >> 5) & 7u) != DUNGEON_ELEMENT_DOOR || (*tile & 7u) != 0 ||
        !chain_has(s, 13, 24, 8, door) || dm1cavern_owners(s, key) != 0)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    fprintf(stderr,
        "DRAGON_KEY_LOCK sensor287 handle8D1F consumed285E opened door%04x tick%u\n",
        door, s->world.gameTick);
    return 1;
}

static int dm1dragon_amalgam_empty_chani_ready_hand(
    M11_GameViewState *s, unsigned char *fb)
{
    const int ready = CHAMPION_SLOT_HAND_LEFT;
    unsigned short item;
    if (!s || !fb || !s->world.party.champions[0].present) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    item = s->world.party.champions[0].inventory[ready];
    if (item == THING_NONE) return 1;
    if (dm1cavern_owners(s, item) != 1 ||
        !dm1heal_open_inventory(s, fb, 0) ||
        !dm1heal_click_slot(s, fb, ready) ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            (item & 0x3fffu) ||
        s->world.party.champions[0].inventory[ready] != THING_NONE ||
        !dm1heal_close_inventory(s, fb, 0) ||
        !dm1dragon_amalgam_store_cursor(s, fb) ||
        s->world.party.champions[0].inventory[ready] != THING_NONE ||
        dm1cavern_owners(s, item) != 1 ||
        !dm1fd_inventory_has_thing(s, item))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    fprintf(stderr, "AMALGAM_CHANI_READY_STOW thing%04x owner1\n", item);
    return 1;
}

static int dm1dragon_amalgam_cast_zokathra_real(
    M11_GameViewState *s, unsigned char *fb,
    unsigned short *outThing)
{
    int mana;
    unsigned int emitted = 0;
    int ownedZokathraBefore = 0;
    if (!s || !fb || !outThing || s->world.party.mapIndex != 13 ||
        s->world.party.mapX != 24 || s->world.party.mapY != 4 ||
        s->world.party.direction != 0 || !s->world.things ||
        !s->world.things->junks || s->world.things->junkCount <= 0 ||
        s->world.things->junkCount > 1024 ||
        !s->world.party.champions[0].present ||
        s->world.party.champions[0].hp.current == 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        s->spellBuffer.runeCount != 0 ||
        !dm1dragon_amalgam_empty_chani_ready_hand(s, fb))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    for (int wait = 0; wait < 64 && s->actionDisabledTicks[0] != 0; ++wait)
        if (!dm1dragon_amalgam_idle_tick(s)) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    if (s->actionDisabledTicks[0] != 0) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    for (int i = 0; i < s->world.things->junkCount; ++i) {
        unsigned short thing = dm1dragon_amalgam_thing_ref(THING_TYPE_JUNK, i);
        if (s->world.things->junks[i].type == 51 &&
            dm1cavern_owners(s, thing) != 0)
            ++ownedZokathraBefore;
    }
    if (ownedZokathraBefore != 0) return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    if (!s->spellPanelOpen && !dm1heal_click(s, fb, 319, 74)) return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    if (s->dm1SpellCasting.magicCasterIndex != 0 &&
        (!dm1heal_click(s, fb, 235, 43) ||
         s->dm1SpellCasting.magicCasterIndex != 0))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    if (s->spellBuffer.runeCount != 0 || s->actionDisabledTicks[0] != 0)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    mana = s->world.party.champions[0].mana.current;
    if (mana < 20 ||
        !dm1heal_click(s, fb, 236, 52) ||
        s->world.party.champions[0].mana.current != mana - 1 ||
        !dm1heal_click(s, fb, 306, 52) ||
        s->world.party.champions[0].mana.current != mana - 8 ||
        !dm1heal_click(s, fb, 264, 52) ||
        s->world.party.champions[0].mana.current != mana - 14 ||
        !dm1heal_click(s, fb, 292, 52) ||
        s->world.party.champions[0].mana.current != mana - 20 ||
        s->dm1SpellCasting.magicCasterIndex != 0 ||
        s->spellBuffer.runeCount != 4 || s->actionDisabledTicks[0] != 0)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    M11_GameView_Draw(s, fb, 320, 200);
    if (M11_GameView_HandlePointerButton(
            s, 250, 68, M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    (void)M11_GameView_HandlePointerButtonRelease(
        s, 250, 68, M11_DM1_MOUSE_MASK_LEFT);
    if (s->spellBuffer.runeCount != 0 ||
        s->world.party.champions[0].mana.current != mana - 20)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    for (int i = 0; i < s->lastTickResult.emissionCount; ++i) {
        const struct TickEmission_Compat *emission =
            &s->lastTickResult.emissions[i];
        if (emission->kind == EMIT_SPELL_EFFECT &&
            emission->payload[0] == 0 &&
            emission->payload[1] == C3_SPELL_KIND_OTHER_COMPAT &&
            emission->payload[2] == C7_SPELL_TYPE_OTHER_ZOKATHRA_COMPAT)
            ++emitted;
    }
    if (emitted != 1) return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    unsigned short created = THING_NONE;
    int ownedZokathraAfter = 0;
    for (int i = 0; i < s->world.things->junkCount; ++i) {
        unsigned short thing = dm1dragon_amalgam_thing_ref(THING_TYPE_JUNK, i);
        if (s->world.things->junks[i].type != 51 ||
            dm1cavern_owners(s, thing) != 1)
            continue;
        created = thing;
        ++ownedZokathraAfter;
    }
    if (ownedZokathraAfter != 1 || created == THING_NONE ||
        (s->world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] &
            0x3fffu) != (created & 0x3fffu) ||
        !dm1fd_inventory_has_thing(s, created) ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, created) != 197)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    const unsigned char *raw = s->world.things->rawThingData[THING_TYPE_JUNK] +
        THING_GET_INDEX(created) * 4;
    if ((raw[2] & 0x7fu) != 51u ||
        dm1topaz_word(raw) != THING_ENDOFLIST)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    *outThing = created;
    fprintf(stderr,
        "AMALGAM_ZOKATHRA created Thing%04x subtype51 F0032type197 owner1 ChaniReady tick%u\n",
        created, s->world.gameTick);
    return 1;
}

static int dm1dragon_amalgam_exchange_real(
    M11_GameViewState *s, unsigned char *fb,
    unsigned short plasma, Dm1Pc34DragonAmalgamEvidence *evidence)
{
    const unsigned short c000 = 0x8c93u;
    const unsigned short c016 = 0x8c92u;
    const unsigned short c017 = 0x8e17u;
    const unsigned short originalStaff = 0x1467u;
    const unsigned short completeStaff = 0x9450u;
    struct DungeonSensor_Compat *s000, *s016, *s017;
    int x = 0, y = 0, w = 0, h = 0;
    if (!s || !fb || !evidence || s->world.party.mapIndex != 13 ||
        s->world.party.mapX != 24 || s->world.party.mapY != 4 ||
        s->world.party.direction != 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != plasma ||
        dm1cavern_owners(s, plasma) != 1 ||
        dm1cavern_owners(s, originalStaff) != 1 ||
        !dm1fd_inventory_has_thing(s, originalStaff) ||
        !chain_has(s, 13, 24, 3, completeStaff) ||
        dm1cavern_owners(s, completeStaff) != 1 ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, originalStaff) != 27 ||
        dm1_v1_dungeon_get_object_type_pc34(s->world.things, completeStaff) != 28)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    s000 = &s->world.things->sensors[THING_GET_INDEX(c000)];
    s016 = &s->world.things->sensors[THING_GET_INDEX(c016)];
    s017 = &s->world.things->sensors[THING_GET_INDEX(c017)];
    unsigned short chain[4];
    unsigned short link = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, 13, 24, 3);
    for (int i = 0; i < 4; ++i) {
        chain[i] = link;
        if (i < 3) link = F0512_DUNGEON_GetThingNext_Compat(
            s->world.things, link);
    }
    if ((chain[0] & 0x3fffu) != (c000 & 0x3fffu) ||
        (chain[1] & 0x3fffu) != (c016 & 0x3fffu) ||
        (chain[2] & 0x3fffu) != (c017 & 0x3fffu) ||
        (chain[3] & 0x3fffu) != (completeStaff & 0x3fffu) ||
        F0512_DUNGEON_GetThingNext_Compat(s->world.things, chain[3]) !=
            THING_ENDOFLIST ||
        s000->sensorType != 0 || s016->sensorType != 16 ||
        s016->sensorData != 27 || !s016->onceOnly || !s016->localEffect ||
        s016->targetCell != 1 || s017->sensorType != 17 ||
        s017->sensorData != 197 || s017->onceOnly || !s017->localEffect)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    /* A real C017 input consumes the plasma and unlinks only that source
     * sensor. C000 is an inactive record; it performs no synthetic action. */
    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
        w <= 0 || h <= 0 || !click(s, x + w / 2, 33 + y + h / 2) ||
        dm1cavern_owners(s, plasma) != 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        chain_has(s, 13, 24, 3, c017) ||
        !chain_has(s, 13, 24, 3, c000) ||
        !chain_has(s, 13, 24, 3, c016) ||
        !chain_has(s, 13, 24, 3, completeStaff) ||
        s000->sensorType != 0)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    evidence->plasmaConsumed = 1;
    fprintf(stderr,
        "AMALGAM_PLASMA consumed%04x C017-unlinked C016-retained C000-inactive tick%u\n",
        plasma, s->world.gameTick);

    if (!dm1dragon_amalgam_take_to_cursor(s, fb, originalStaff) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != originalStaff ||
        !chain_has(s, 13, 24, 3, c016) || !chain_has(s, 13, 24, 3, completeStaff))
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    M11_GameView_Draw(s, fb, 320, 200);
    if (!M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
        w <= 0 || h <= 0)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    fprintf(stderr,
        "AMALGAM_EXCHANGE_INPUT screen%d,%d inventory%d leaderIcon%d staffIcon%d completeIcon%d C016type%d next%04x tick%u\n",
        x + w / 2, 33 + y + h / 2, s->inventoryPanelActive,
        DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s),
        M11_GameView_GetObjectIconIndexForThing(s, originalStaff),
        M11_GameView_GetObjectIconIndexForThing(s, completeStaff),
        s016->sensorType,
        F0512_DUNGEON_GetThingNext_Compat(s->world.things, c016),
        s->world.gameTick);
    int exchangeClick = click(s, x + w / 2, 33 + y + h / 2);
    fprintf(stderr,
        "AMALGAM_EXCHANGE_RESULT input%d cursor%04x C016type%d completeOnWall%d originalOnWall%d tick%u\n",
        exchangeClick, DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        s016->sensorType, chain_has(s, 13, 24, 3, completeStaff),
        chain_has(s, 13, 24, 3, originalStaff), s->world.gameTick);
    if (!exchangeClick ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            (completeStaff & 0x3fffu) ||
        dm1cavern_owners(s, completeStaff) != 1 ||
        chain_has(s, 13, 24, 3, completeStaff) ||
        !chain_has(s, 13, 24, 3, originalStaff) ||
        s016->sensorType != 0 ||
        dm1cavern_owners(s, originalStaff) != 1 ||
        dm1fd_inventory_has_thing(s, originalStaff) ||
        !dm1dragon_amalgam_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    evidence->originalFirestaffExchanged = 1;
    if (!dm1dragon_amalgam_store_cursor(s, fb) ||
        !dm1fd_inventory_has_thing(s, completeStaff) ||
        dm1cavern_owners(s, completeStaff) != 1 ||
        chain_has(s, 13, 24, 3, completeStaff) ||
        !chain_has(s, 13, 24, 3, originalStaff) ||
        s016->sensorType != 0 ||
        dm1cavern_owners(s, originalStaff) != 1 ||
        dm1fd_inventory_has_thing(s, originalStaff) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        !dm1dragon_amalgam_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    evidence->completeFirestaffRecovered = 1;
    return 1;
}

static int dm1_pc34_dragon_amalgam_real(
    M11_GameViewState *s, unsigned char *fb,
    Dm1Pc34DragonAmalgamEvidence *evidence)
{
    unsigned short plasma = THING_NONE;
    if (!s || !fb || !evidence || s->world.party.mapIndex != 13 ||
        !dm1fd_inventory_has_thing(s, 0x1467u) ||
        dm1cavern_owners(s, 0x1467u) != 1 ||
        !dm1dragon_amalgam_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1 ||
        dm1cavern_owners(s, 0x2884u) != 0 ||
        dm1fd_inventory_has_thing(s, 0x2884u) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    memset(evidence, 0, sizeof(*evidence));

    if (!dm1dragon_amalgam_open_button_fakewall_real(s, fb)) {
        fprintf(stderr, "DRAGON_AMALGAM fakewall-button phase failed pose%d:%d,%d,d%d tick%u\n",
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, s->world.gameTick);
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    }
    evidence->fakewallButtonOpened = 1;

    if (!dm1dragon_amalgam_pick_original_floor_pair(s, fb)) {
        fprintf(stderr, "DRAGON_AMALGAM failed collecting original Ashes/key at13:18,8 pose%d:%d,%d,d%d tick%u\n",
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, s->world.gameTick);
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    }
    evidence->ashesRecovered = 1;
    evidence->dragonKeyRecovered = 1;
    if (!dm1dragon_amalgam_open_key_door_real(s, fb)) {
        fprintf(stderr, "DRAGON_AMALGAM key-door phase failed pose%d:%d,%d,d%d tick%u\n",
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, s->world.gameTick);
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    }
    evidence->dragonDoorOpened = 1;
    if (!dm1fd_walk_with_native_route_combat(s, fb, 13, 24, 4) ||
        s->world.party.mapIndex != 13 || s->world.party.mapX != 24 ||
        s->world.party.mapY != 4 || !dm1fd_face_with_test_refill(s, 0) ||
        s->world.party.direction != 0 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);

    if (!dm1dragon_amalgam_cast_zokathra_real(s, fb, &plasma)) {
        fprintf(stderr, "DRAGON_AMALGAM Zokathra phase failed pose%d:%d,%d,d%d tick%u\n",
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, s->world.gameTick);
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    }
    evidence->zokathraCast = 1;
    if (s->world.party.mapX != 24 || s->world.party.mapY != 4 ||
        s->world.party.direction != 0 ||
        !dm1dragon_amalgam_take_to_cursor(s, fb, plasma) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != plasma ||
        !dm1dragon_amalgam_exchange_real(s, fb, plasma, evidence)) {
        fprintf(stderr, "DRAGON_AMALGAM exchange phase failed plasma%04x pose%d:%d,%d,d%d tick%u\n",
            plasma, s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction, s->world.gameTick);
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    }
    if (!evidence->fakewallButtonOpened || !evidence->ashesRecovered || !evidence->dragonKeyRecovered ||
        !evidence->dragonDoorOpened || !evidence->zokathraCast ||
        !evidence->plasmaConsumed || !evidence->originalFirestaffExchanged ||
        !evidence->completeFirestaffRecovered ||
        !dm1fd_inventory_has_thing(s, 0x9450u) ||
        dm1cavern_owners(s, 0x9450u) != 1 ||
        !chain_has(s, 13, 24, 3, 0x1467u) ||
        dm1cavern_owners(s, 0x1467u) != 1 ||
        dm1fd_inventory_has_thing(s, 0x1467u) ||
        !dm1dragon_amalgam_axe_owned(s) ||
        dm1cavern_owners(s, 0x141eu) != 1 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return dm1dragon_amalgam_failed(s, __func__, __LINE__);
    fprintf(stderr,
        "PASS DRAGON_AMALGAM complete1450 carried; original1467 on wall; Axe retained tick%u\n",
        s->world.gameTick);
    return 1;
}

#endif
