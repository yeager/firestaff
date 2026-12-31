/* Optional original-PC34 Arena shortcut prepared during the first visit.
 * ReDMCSB CHEST.C F0333/F0334 owns opening/closing contents; CLIKVIEW.C
 * F0374 handles the chained C003 match then C004 object removal. See
 * docs/dm1/dm1_pc34_level13_tomb_route_research.md for original records.
 * All movement, chest transfers and lock effects use normal UI/runtime.
 */
#ifndef DM1_PC34_ARENA_SKELETON_SHORTCUT_REAL_H
#define DM1_PC34_ARENA_SKELETON_SHORTCUT_REAL_H

#define ARENA_SK_REQUIRE(c, m) do { \
    if (!(c)) { \
        fprintf(stderr, "FAIL ARENA_SKELETON_SHORTCUT: %s map%d:(%d,%d,d%d) tick%u HP%u/%u/%u\n", \
            (m), s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY, \
            s->world.party.direction, s->world.gameTick, \
            s->world.party.champions[0].hp.current, \
            s->world.party.champions[1].hp.current, \
            s->world.party.champions[2].hp.current); \
        return 0; \
    } \
} while (0)

static int dm1_pc34_arena_skeleton_key_real(
    M11_GameViewState *s, unsigned char *fb)
{
    if (!s || !fb) return 0;
    const int map = 7;
    const unsigned short chest = 0x2406;
    const unsigned short key = 0x28cf;


    ARENA_SK_REQUIRE(s->world.party.mapIndex == map &&
        dm1fd_inventory_has_thing(s, 0x284du) && dm1cavern_owners(s, 0x284du) == 1,
        "recover the Arena chest key before leaving the main Arena with its original Solid Key");
    int liveAction = -1, terrainAction = -1;
    fprintf(stderr, "ARENA_CHEST_ROUTE live%d terrain%d pose%d,%d,d%d\n",
        dm1fd_plan_square(s, map, 4, 2, &liveAction, 0),
        dm1fd_plan_square(s, map, 4, 2, &terrainAction, 1),
        s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
    ARENA_SK_REQUIRE(dm1fd_walk_to_square(s, map, 4, 2) && dm1cavern_face(s, 3),
        "ordinary unassisted movement reaches the original Arena chest");

    /* Check full source identity and single original content before using UI. */
    ARENA_SK_REQUIRE(chain_has(s, map, 3, 2, 0xa406) &&
        (chest & 0x3fffu) == 0x2406 &&
        s->world.things->containers[THING_GET_INDEX(chest)].slot == key &&
        F0512_DUNGEON_GetThingNext_Compat(s->world.things, key) == THING_ENDOFLIST &&
        THING_GET_TYPE(key) == THING_TYPE_JUNK &&
        s->world.things->junks[THING_GET_INDEX(key)].type == 16 &&
        M11_GameView_GetObjectIconIndexForThing(s, key) == 183 &&
        dm1cavern_owners(s, chest) == 1 && dm1cavern_owners(s, key) == 1,
        "the one original chest contains exactly the uniquely owned Skeleton Key 0x28cf");

    M11_Dm1FloorItemHostPresentationReceipt receipt;
    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
    ARENA_SK_REQUIRE(receipt.valid && receipt.floorItemLane &&
        dm1heal_click(s, fb,
            receipt.destinationX + receipt.destinationW / 2,
            receipt.destinationY + receipt.destinationH / 2) &&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == chest &&
        !chain_has(s, map, 3, 2, chest),
        "the rendered chest pickup transfers this same original container to the party");

    /*
     * Use a hero with an actually empty action hand so the chest can be
     * opened without displacing CHANI's Teowand or another original weapon.
     * If no such slot exists, this proposal fails closed; do not overwrite or
     * drop equipment. This mirrors the existing rendered chest UI protocol.
     */
    unsigned short actionHandBefore[CHAMPION_MAX_PARTY];
    ARENA_SK_REQUIRE(s->world.party.championCount <= CHAMPION_MAX_PARTY,
        "the action-hand snapshot fits the bounded live party");
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        actionHandBefore[hero] = s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND];
    int chestHero = -1;
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        if (s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE) {
            chestHero = hero;
            break;
        }
    ARENA_SK_REQUIRE(chestHero >= 0 && dm1heal_open_inventory(s, fb, chestHero),
        "ordinary inventory opens for a champion with a genuinely empty action hand");
    if (!s->v1OpenChestSlotsValid || (s->v1OpenChestThing & 0x3fffu) != chest) {
        if ((s->world.party.champions[chestHero].inventory[CHAMPION_SLOT_ACTION_HAND] & 0x3fffu) == chest &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE)
            ARENA_SK_REQUIRE(dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND),
                "ordinary pickup readies a chest automatically equipped while opening inventory");
        ARENA_SK_REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == chest &&
            s->world.party.champions[chestHero].inventory[CHAMPION_SLOT_ACTION_HAND] == THING_NONE &&
            dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND),
            "ordinary action-hand equip opens the real carried chest");
    }
    ARENA_SK_REQUIRE(s->v1OpenChestSlotsValid && (s->v1OpenChestThing & 0x3fffu) == chest &&
        (s->v1OpenChestSlots[0] & 0x3fffu) == key &&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE,
        "the original chest panel owns exactly its authentic Skeleton Key");
    for (int slot = 1; slot < 8; ++slot)
        ARENA_SK_REQUIRE(s->v1OpenChestSlots[slot] == THING_NONE,
            "every other original chest-panel slot is empty");

    int keyX, keyY, keyW, keyH;
    ARENA_SK_REQUIRE(M11_GameView_GetV1ChestSlotBoxZone(0,
            &keyX, &keyY, &keyW, &keyH) &&
        dm1heal_click(s, fb, keyX + keyW / 2, 33 + keyY + keyH / 2) &&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == key,
        "ordinary chest-slot input retrieves the authentic key into the real cursor");
    int keyStored = 0;
    for (int slot = CHAMPION_SLOT_BACKPACK_1;
         slot <= CHAMPION_SLOT_BACKPACK_17 && !keyStored; ++slot) {
        if (slot == CHAMPION_SLOT_HAND_LEFT || slot == CHAMPION_SLOT_HAND_RIGHT ||
            s->world.party.champions[chestHero].inventory[slot] != THING_NONE)
            continue;
        keyStored = dm1heal_click_slot(s, fb, slot) &&
            s->world.party.champions[chestHero].inventory[slot] == key &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE;
    }
    ARENA_SK_REQUIRE(keyStored && dm1heal_close_inventory(s, fb, chestHero) &&
        s->world.things->containers[THING_GET_INDEX(chest)].slot == THING_ENDOFLIST &&
        dm1cavern_owners(s, key) == 1 && dm1cavern_owners(s, chest) == 1,
        "ordinary backpack and close inputs commit the key transfer and preserve the emptied chest");

    ARENA_SK_REQUIRE(dm1heal_open_inventory(s, fb, chestHero) &&
        dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND) &&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == chest &&
        dm1heal_close_inventory(s, fb, chestHero) && dm1gem_store(s, fb),
        "ordinary UI restores the previously empty action hand and stores the real empty chest");
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        ARENA_SK_REQUIRE(s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND] ==
                actionHandBefore[hero], "all original action hands are restored after chest access");
    ARENA_SK_REQUIRE(dm1fd_inventory_has_thing(s, key) && dm1cavern_owners(s, key) == 1 &&
        s->world.things->containers[THING_GET_INDEX(chest)].slot == THING_ENDOFLIST,
        "the genuine Arena key is carried after native extraction and action-hand restoration");
    fprintf(stderr, "ARENA_SKELETON_KEY carried28cf emptyChest2406 tick%u\n", s->world.gameTick);
    return 1;
}

static int dm1_pc34_arena_skeleton_shortcut_real(M11_GameViewState *s, unsigned char *fb)
{
    if (!s || !fb) return 0;
    const int map = 7;
    const unsigned short chest = 0x2406;
    const unsigned short key = 0x28cf;
    const int wallX = 6, wallY = 21;
    const int targetA_X = 6, targetA_Y = 20;
    const int targetB_X = 10, targetB_Y = 18;
    const int c003 = 266, c004 = 265;

    unsigned short actionHandBefore[CHAMPION_MAX_PARTY];
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        actionHandBefore[hero] = s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND];
    ARENA_SK_REQUIRE(s->world.party.mapIndex == map &&
        (s->world.dungeon->tiles[map].squareData[2 * s->world.dungeon->maps[map].height + 12] & 7u) == 0 &&
        s->world.things->sensors[225].sensorType == 0 &&
        dm1cavern_owners(s, 0x284du) == 0 && dm1fd_inventory_has_thing(s, key) &&
        dm1cavern_owners(s, key) == 1 && dm1fd_inventory_has_thing(s, chest) &&
        dm1cavern_owners(s, chest) == 1,
        "the earlier original Arena key reaches the opened Solid passage before shortcut activation");
    unsigned char *targetA = &s->world.dungeon->tiles[map].squareData[
        targetA_X * s->world.dungeon->maps[map].height + targetA_Y];
    unsigned char *targetB = &s->world.dungeon->tiles[map].squareData[
        targetB_X * s->world.dungeon->maps[map].height + targetB_Y];
    ARENA_SK_REQUIRE((*targetA >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
        (*targetB >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
        !(*targetA & 4u) && !(*targetB & 4u), "both original shortcut fakewalls start closed");

    const struct DungeonSensor_Compat original003 = s->world.things->sensors[c003];
    const struct DungeonSensor_Compat original004 = s->world.things->sensors[c004];
    ARENA_SK_REQUIRE(original003.sensorType == 3 && original003.sensorData == 183 &&
        original003.effect == 0 && original003.onceOnly && original003.value == 1 &&
        !original003.localEffect && original003.targetCell == 2 &&
        original003.targetMapX == targetA_X && original003.targetMapY == targetA_Y &&
        original003.next == 0xcd09 &&
        original004.sensorType == 4 && original004.sensorData == 183 &&
        original004.effect == 0 && original004.onceOnly && original004.value == 1 &&
        !original004.localEffect && original004.targetCell == 2 &&
        original004.targetMapX == targetB_X && original004.targetMapY == targetB_Y &&
        original004.next == THING_ENDOFLIST &&
        chain_has(s, map, wallX, wallY, 0xcd0a) &&
        chain_has(s, map, wallX, wallY, 0xcd09) && dm1cavern_owners(s, key) == 1,
        "the original C003 then C004 records still match the two closed source fakewalls");

    /* Restore WUUF’s exhausted stamina before the exposed west approach
     * using IAIDO’s paid Ya and WUUF’s original flask. */
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
        int from=-1,to=-1;
        unsigned short moved=THING_NONE;
        for(int i=CHAMPION_SLOT_BACKPACK_1;i<=CHAMPION_SLOT_BACKPACK_17;i++){
            if(from<0&&s->world.party.champions[1].inventory[i]!=THING_NONE){
                from=i;moved=s->world.party.champions[1].inventory[i];
            }
            if(to<0&&s->world.party.champions[2].inventory[i]==THING_NONE)to=i;
        }
        ARENA_SK_REQUIRE(from>=0&&to>=0&&dm1cavern_owners(s,moved)==1&&
            dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,from)&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==moved&&
            dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,to)&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
            dm1heal_close_inventory(s,fb,2)&&dm1cavern_owners(s,moved)==1,
            "ordinary inventory transfer frees one IAIDO backpack slot for the paid cast");
        /* Three low-power Ya doses use the same nine native mana points
         * to restore both exhausted champions before the western approach. */
        static const int originalRecipients[3]={2,2,0}, map8Recipients[3]={2,0,2};
        const int *recipients=(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_ARRIVAL_ONLY")||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST"))?map8Recipients:originalRecipients;
        for(int dose=0;dose<3&&s->world.party.champions[1].mana.current>=3;dose++){
            int recipient=recipients[dose],slot=-1;
            unsigned before=s->world.party.champions[recipient].stamina.current;
            for(int i=0;i<CHAMPION_SLOT_COUNT;i++)
                if((s->world.party.champions[2].inventory[i]&0x3fff)==0x2015)slot=i;
            /* A rested champion needs no potion, and it takes an empty flask. */
            if(slot<0||s->world.things->potions[21].type!=20||
               before*2>=s->world.party.champions[recipient].stamina.maximum)continue;
            ARENA_SK_REQUIRE(slot>=0&&dm1prisoner_emergency_iaido_stamina(s,fb,UINT32_MAX)&&
                s->world.things->potions[21].type==11&&dm1heal_open_inventory(s,fb,2)&&
                dm1heal_click_slot(s,fb,slot)&&dm1heal_open_inventory(s,fb,recipient)&&
                dm1heal_click(s,fb,64,54)&&s->world.things->potions[21].type==20&&
                s->world.party.champions[recipient].stamina.current>before&&
                dm1heal_open_inventory(s,fb,2)&&dm1heal_click_slot(s,fb,slot)&&
                dm1heal_close_inventory(s,fb,2)&&dm1cavern_owners(s,0x2015)==1,
                "native paid Ya restores the selected champion's stamina");
            fprintf(stderr,"Map7 native Ya hero%d stamina%u->%u T%u\n",recipient,before,
                s->world.party.champions[recipient].stamina.current,s->world.gameTick);
        }

    }
    int reachedLock = dm1fd_walk_to_square(s, map, 5, 21);
    if (!reachedLock) {
        int terrainAction = -1;
        int terrain = dm1fd_plan_square(s, map, 5, 21, &terrainAction, 1);
        int blocker = terrain ? dm1fd_report_square_route_blockers(s, map, 5, 21) : -1;
        fprintf(stderr, "ARENA_LOCK_ROUTE terrain%d blocker%d pose%d,%d,d%d\n",
            terrain, blocker, s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
        if (terrain && blocker >= 0) {
            int previousHunt = dm1fd_tomb_return_hunt;
            fprintf(stderr, dm1fd_test_resource_assists_enabled()
                ? "ARENA_ROUTE_ASSIST legacy HP/mana refill requested before native approach combat\n"
                : "ARENA_LOCK_ROUTE native approach combat without resource refills\n");
            dm1fd_tomb_return_hunt = 1;
            refill_party_for_test(s);
            reachedLock = dm1fd_walk_with_native_route_combat(s, fb, map, 5, 21);
            dm1fd_tomb_return_hunt = previousHunt;
        }
    }
    ARENA_SK_REQUIRE(reachedLock &&
        dm1cavern_face(s, 1) && dm1gem_retrieve(s, fb, key) &&
        s->world.party.mapX == 5 && s->world.party.mapY == 21 &&
        s->world.party.direction == 1 &&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == key,
        "ordinary movement reaches the west-side approach and readies the real Skeleton Key");

    M11_GameView_Draw(s, fb, 320, 200);
    int wallZoneX, wallZoneY, wallZoneW, wallZoneH;
    ARENA_SK_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,
            &wallZoneX, &wallZoneY, &wallZoneW, &wallZoneH) &&
        wallZoneW > 0 && wallZoneH > 0 &&
        dm1heal_click(s, fb, wallZoneX + wallZoneW / 2,
            33 + wallZoneY + wallZoneH / 2),
        "rendered C003 key input followed by C004 removal uses the actual Skeleton Key");

    for (int wait = 0; wait < 32 &&
            (!(*targetA & 4u) || !(*targetB & 4u) ||
             s->world.things->sensors[c003].sensorType != 0 ||
             s->world.things->sensors[c004].sensorType != 0); ++wait)
        ARENA_SK_REQUIRE(M11_GameView_AdvanceIdleTick(s) != M11_GAME_INPUT_IGNORED &&
            dm1wt_poison(s) && dm1iron_party_alive(s),
            "native sensor events finish while normal poison and party survival continue");
    ARENA_SK_REQUIRE(((*targetA >> 5) & 7u) == DUNGEON_ELEMENT_FAKEWALL &&
        ((*targetB >> 5) & 7u) == DUNGEON_ELEMENT_FAKEWALL &&
        (*targetA & 4u) && (*targetB & 4u) &&
        s->world.things->sensors[c003].sensorType == 0 &&
        s->world.things->sensors[c004].sensorType == 0 &&
        dm1cavern_owners(s, key) == 0 && dm1cavern_owners(s, chest) == 1 &&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE,
        "native one-shot C003/C004 effects open both targets, consume only the original key, and retain the empty chest");
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        ARENA_SK_REQUIRE(s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND] ==
                    actionHandBefore[hero],
                "the chest UI preserves every original action-hand item on other champions");

    /* (8,21) is intentionally not required. The source route reconnects east. */
    ARENA_SK_REQUIRE(dm1fd_walk_to_square(s, map, 5, 20) && dm1cavern_face(s, 3) &&
        s->world.party.mapIndex == map && s->world.party.mapX == 5 &&
        s->world.party.mapY == 20 && s->world.party.direction == 3,
        "ordinary movement returns beside the original down stair4,20 before the campaign continues");
    fprintf(stderr,
        "ARENA_SKELETON_SHORTCUT PASS chest2406 key28cf consumed C003266/C004265 open6,20+10,18 endpoint7:5,20,d3 tick%u HP%u/%u/%u\n",
        s->world.gameTick, s->world.party.champions[0].hp.current,
        s->world.party.champions[1].hp.current, s->world.party.champions[2].hp.current);
    return 1;
}

#undef ARENA_SK_REQUIRE
#endif
