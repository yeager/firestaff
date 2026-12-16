/* Extracted F-return continuation. The caller owns and preserves live campaign state. */
#ifndef DM1_PC34_GEM_RETURN_RA_STAIR_REAL_H
#define DM1_PC34_GEM_RETURN_RA_STAIR_REAL_H

static int dm1fd_campaign_group_defeated_and_unowned(
    const M11_GameViewState *s, int groupIndex)
{
    if (!s || !s->world.things || groupIndex < 0 ||
        groupIndex >= s->world.things->groupCount) return 0;
    const struct DungeonGroup_Compat *group = &s->world.things->groups[groupIndex];
    if (group->count > 3) return 0;
    for (unsigned creature = 0; creature <= group->count; ++creature)
        if (group->health[creature] != 0) return 0;
    return locate_group(s, groupIndex, NULL, NULL, NULL) < 0;
}
static int dm1fd_campaign_nw_key_already_dropped(M11_GameViewState *s)
{
    return (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
            getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") ||
            getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) &&
        dm1fd_campaign_group_defeated_and_unowned(s, 74) &&
        find_floor_thing(s, 8, 0x284b, NULL, NULL) &&
        key_owner_count(s, 0x284b) == 1;
}

/* Read-only lifetime/drop diagnostics. Never invoke live AI visibility or
 * manufacture a source key when ordinary route combat retires its owner. */
static void dm1fd_nw_drop_diagnostic(M11_GameViewState *s,const char *phase,int pursueResult,int killResult)
{
    const struct DungeonGroup_Compat *g=&s->world.things->groups[74];
    const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+74*16;
    const struct DungeonJunk_Compat *key=&s->world.things->junks[75];
    const unsigned char *keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+75*4;
    int gx=-1,gy=-1,fx=-1,fy=-1,active=0,pending=0;unsigned cells=0;
    int groupMap=locate_group(s,74,&gx,&gy,&cells);
    int floor=find_floor_thing(s,8,0x284b,&fx,&fy);
    for(int i=0;i<s->world.creatureAICount;i++)
        active+=s->world.creatureAI[i].groupMapIndex==8&&s->world.creatureAI[i].reserved0==74;
    for(int i=0;i<s->world.timeline.count;i++) {
        const struct TimelineEvent_Compat *e=&s->world.timeline.events[i];
        if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==8&&e->aux0==74) {
            ++pending;
            fprintf(stderr,"NW_DROP actual pending phase%s kind%d due%u map%d:%d,%d cell%d aux%d/%d/%d/%d/%d T%u\n",
                phase,e->kind,e->fireAtTick,e->mapIndex,e->mapX,e->mapY,e->cell,
                e->aux0,e->aux1,e->aux2,e->aux3,e->aux4,s->world.gameTick);
        }
    }
    fprintf(stderr,"NW_DROP actual phase%s pursue%d kill%d party%d:%d,%d,d%d group74 map%d:%d,%d type%u count%u HP%u/%u/%u/%u Next%04x Slot%04x cells%02x physicalOwners%d AIowners%d reactions%d raw16",
        phase,pursueResult,killResult,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,
        s->world.party.direction,groupMap,gx,gy,(unsigned)g->creatureType,(unsigned)g->count,
        g->health[0],g->health[1],g->health[2],g->health[3],g->next,g->slot,cells,
        key_owner_count(s,0x104a),active,pending);
    for(int i=0;i<16;i++)fprintf(stderr,"%02x",raw[i]);
    fprintf(stderr," key284b raw4%02x%02x%02x%02x rawNext%04x typedNext%04x rawSubtype%u typedSubtype%u objectSubtype%d payload%04x floor8%d at%d,%d physicalOwners%d allOwners%d droppedPredicate%d T%u\n",
        keyRaw[0],keyRaw[1],keyRaw[2],keyRaw[3],dm1topaz_word(keyRaw),key->next,
        dm1topaz_word(keyRaw+2)&127u,(unsigned)key->type,
        dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,0x284b),dm1topaz_word(keyRaw+2),
        floor,fx,fy,key_owner_count(s,0x284b),dm1cavern_owners(s,0x284b),
        dm1fd_campaign_nw_key_already_dropped(s),s->world.gameTick);
}
static int dm1fd_campaign_gem_return_to_ra_stair(
    M11_GameViewState *s, unsigned char *fb, unsigned short greenGem,
    unsigned short *outRaKey)
{
    if (!s || !fb || !outRaKey) return 0;
    const int completedGemReturnAtDoor =
        (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
         getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE") ||
         getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) &&
        s->world.party.mapX == 9 && s->world.party.mapY == 9 &&
        s->world.things->sensors[253].sensorType == 0 &&
        dm1fd_inventory_has_thing(s, greenGem);
    if (
        s->world.party.mapIndex != 8 ||
        !((s->world.party.mapX == 10 && s->world.party.mapY == 5) ||
          ((getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
            getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE") ||
            getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) &&
           s->world.party.mapX == 9 && s->world.party.mapY == 9 &&
           s->world.things->sensors[253].sensorType == 0)) ||
        (!completedGemReturnAtDoor &&
         (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            (greenGem & 0x3fffu)) ||
        dm1cavern_owners(s, greenGem) != 1)
        return 0;
#define GEM_TO_RA_KILL_FIREBALL(group) \
    (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ? \
        dm1fd_kill_group_with_practiced_fireball(s, fb, 8, (group)) : \
        dm1fd_kill_group_with_native_fireball(s, fb, 8, (group)))
    const int nativeRecruitedParty =
        getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") != NULL ||
        getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") != NULL ||
        getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") != NULL;
#define GEM_TO_RA_WALK(state, map, x, y) \
    ((getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") || \
      getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) \
        ? dm1fd_walk_with_native_route_combat((state), fb, (map), (x), (y)) \
        : dm1fd_walk_to_square_with_test_refill((state), (map), (x), (y)))
#define GEM_TO_RA_REQUIRE(condition, message) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL %s tick%u hp%u\n", (message), \
                    s->world.gameTick, s->world.party.champions[0].hp.current); \
            return 0; \
        } \
    } while (0)
    unsigned char *door98 = &s->world.dungeon->tiles[8].squareData[
        9 * s->world.dungeon->maps[8].height + 8];
    if ((getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
         getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE") ||
         getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) &&
        s->world.things->sensors[253].sensorType == 0 && (*door98 & 7u) == 0) {
        GEM_TO_RA_REQUIRE(dm1fd_walk_with_native_route_combat(s, fb, 8, 9, 9) &&
                (dm1fd_inventory_has_thing(s, greenGem) || dm1gem_store(s, fb)) &&
                dm1fd_inventory_has_thing(s, greenGem),
            "ordinary movement clears the opened door and stores the original gem");
        goto campaign_after_gem_door;
    }
    fprintf(stderr,
        "LEVEL9_EF_TO_G pit after F return %02x sensors254=%d/%d sensor377=%d/%d\n",
        s->world.dungeon->tiles[8].squareData[
            9 * s->world.dungeon->maps[8].height + 7],
        s->world.things->sensors[254].sensorType,
        s->world.things->sensors[254].value,
        s->world.things->sensors[377].sensorType,
        s->world.things->sensors[377].value);
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
        getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) {
        /* The preserved campaign has different roaming positions. Fight
         * actual blockers on the stair route instead of requiring pursuit
         * of two groups that may no longer be reachable from this side. */
        int stairRoute = dm1fd_walk_with_native_route_combat(s, fb, 8, 11, 12);
        fprintf(stderr, "NATURAL_GEM stairRoute%d pose%d:%d,%d,d%d group71map%d group72map%d\n",
            stairRoute, s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction,
            locate_group(s, 71, NULL, NULL, NULL),
            locate_group(s, 72, NULL, NULL, NULL));
        GEM_TO_RA_REQUIRE(stairRoute,
            "native route combat reaches the real Gem stair with the preserved campaign");
    } else {
    /* Group 71 can roam onto the sole attack square for group 72
     * at (16,11). Clear the roaming Hellhound first so the
     * party can engage the group guarding the Gem stair. */
    GEM_TO_RA_REQUIRE((locate_group(s, 71, NULL, NULL, NULL) != 8 ||
             (dm1fd_pursue_group_with_test_refill(
                  s, 8, 71) &&
GEM_TO_RA_KILL_FIREBALL(71))) &&
            dm1fd_pursue_group_with_test_refill(
                s, 8, 72) &&
GEM_TO_RA_KILL_FIREBALL(72),
        "native Lo Ful Ir clears roaming group71 then group72 from the route to the Green Gem stair");
    }
    int walkedGemStair = GEM_TO_RA_WALK(
        s, 8, 11, 12);
    int facedGemStair = walkedGemStair &&
        dm1fd_face_with_test_refill(s, 0);
    fprintf(stderr,
        "LEVEL9_EF_TO_G stair approach walked%d faced%d pose%d:%d,%d,d%d tile%02x pit%02x\n",
        walkedGemStair, facedGemStair,
        s->world.party.mapIndex,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction,
        s->world.dungeon->tiles[8].squareData[
            11 * s->world.dungeon->maps[8].height + 11],
        s->world.dungeon->tiles[8].squareData[
            9 * s->world.dungeon->maps[8].height + 7]);
    GEM_TO_RA_REQUIRE(walkedGemStair && facedGemStair,
        "ordinary movement reaches the PC34 stair associated with the Green Gem sequence");
    for (int wait = 0; wait < 64 &&
         (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
          s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
         ++wait)
        GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
            "native stair-entry movement cooldown expires before use");
    int gemStairInput = M11_GameView_HandleInput(
        s, M12_MENU_INPUT_UP);
    fprintf(stderr,
        "LEVEL9_EF_TO_G stair input%d arrived%d:%d,%d,d%d\n",
        gemStairInput, s->world.party.mapIndex,
        s->world.party.mapX, s->world.party.mapY,
        s->world.party.direction);
    GEM_TO_RA_REQUIRE(gemStairInput != M11_GAME_INPUT_IGNORED &&
            s->world.party.mapIndex == 7 &&
            s->world.party.mapX == 3 &&
            s->world.party.mapY == 5 &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                s) & 0x3fffu) == 0x2848u,
        "ordinary stair input reaches map7 with the authentic Green Gem");
    fprintf(stderr,
        "LEVEL9_EF_TO_G destination pit after stair %02x sensors254=%d/%d sensor377=%d/%d\n",
        s->world.dungeon->tiles[8].squareData[
            9 * s->world.dungeon->maps[8].height + 7],
        s->world.things->sensors[254].sensorType,
        s->world.things->sensors[254].value,
        s->world.things->sensors[377].sensorType,
        s->world.things->sensors[377].value);
    GEM_TO_RA_REQUIRE(GEM_TO_RA_WALK(
                s, 7, 1, 2) &&
            dm1fd_face_with_test_refill(s, 0),
        "ordinary movement reaches the original open upper pit");
    GEM_TO_RA_REQUIRE(click(s, 100, 75) &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                s) == THING_NONE,
        "ordinary F0375 throws the authentic Green Gem into the upper pit");
    idle(s, 16);
    int gemMap = -1, gemX = -1, gemY = -1;
    int landed = find_floor_thing(
        s, 8, 0x2848u, &gemX, &gemY);
    gemMap = landed ? 8 : -1;
    fprintf(stderr,
        "LEVEL9_EF_TO_G campaign-result landed%d gem%04x owners%d at%d:%d,%d sensor253=%d/%d Door98=%02x\n",
        landed,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        dm1cavern_owners(s, 0x2848u),
        gemMap, gemX, gemY,
        s->world.things->sensors[253].sensorType,
        s->world.things->sensors[253].value,
        *door98);
    GEM_TO_RA_REQUIRE(landed && gemX == 9 && gemY == 7 &&
            dm1cavern_owners(s, 0x2848u) == 1 &&
            s->world.things->sensors[253].sensorType == 0 &&
            (*door98 & 7u) == 0,
        "the integrated native projectile materializes the gem on map8 and activates sensor253 and Door98");
    uint32_t fallTick = s->world.gameTick;
    int fallInput = M11_GameView_HandleInput(
        s, M12_MENU_INPUT_UP);
    fprintf(stderr,
        "LEVEL9_EF_TO_G pit fall input%d tick%u->%u pose%d:%d,%d,d%d\n",
        fallInput, fallTick, s->world.gameTick,
        s->world.party.mapIndex, s->world.party.mapX,
        s->world.party.mapY, s->world.party.direction);
    GEM_TO_RA_REQUIRE(fallInput != M11_GAME_INPUT_IGNORED &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 9 &&
            s->world.party.mapY == 7 &&
            find_floor_thing(s, 8, 0x2848u,
                             NULL, NULL),
        "ordinary movement follows the open upper pit to the gem and Door98 landing");
    GEM_TO_RA_REQUIRE(dm1fd_face_with_test_refill(s, 2),
        "ordinary turn faces the native gem-opened Door98");
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN"))
        for (int wait = 0; wait < 64 &&
             (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
              s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0); ++wait)
            GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
                "native movement cooldown expires before crossing the gem-opened door");
    int doorInput = M11_GameView_HandleInput(
        s, M12_MENU_INPUT_UP);
    GEM_TO_RA_REQUIRE(doorInput != M11_GAME_INPUT_IGNORED &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 9 &&
            s->world.party.mapY == 8,
        "ordinary movement enters Door98 after sensor253 opens it");
    idle(s, 4);
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN"))
        for (int wait = 0; wait < 64 &&
             (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
              s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0); ++wait)
            GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
                "native movement cooldown expires before crossing the gem-opened door");
    doorInput = M11_GameView_HandleInput(
        s, M12_MENU_INPUT_UP);
    GEM_TO_RA_REQUIRE(doorInput != M11_GAME_INPUT_IGNORED &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 9 &&
            s->world.party.mapY == 9 &&
            dm1cavern_owners(s, 0x2848u) == 1,
        "ordinary movement clears Door98 with the Green Gem remaining uniquely on the pit");
campaign_after_gem_door:
    ;
    int recoveredMap8Dropped = dm1fd_recover_floor_item(
        s, fb, 8, 0x2802u) && dm1fd_recover_floor_item(
        s, fb, 8, 0x1827u);
    if (!recoveredMap8Dropped) {
        fprintf(stderr, "NATURAL_GEM drops pose%d:%d,%d owners2802=%d owners1827=%d inventory=%d/%d\n",
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            dm1cavern_owners(s, 0x2802u), dm1cavern_owners(s, 0x1827u),
            dm1fd_inventory_has_thing(s, 0x2802u), dm1fd_inventory_has_thing(s, 0x1827u));
        for (int map = 0; map < s->world.dungeon->header.mapCount; ++map) {
            int x = -1, y = -1;
            if (find_floor_thing(s, map, 0x2802u, &x, &y))
                fprintf(stderr, "NATURAL_GEM floor2802 map%d:%d,%d\n", map, x, y);
            if (find_floor_thing(s, map, 0x1827u, &x, &y))
                fprintf(stderr, "NATURAL_GEM floor1827 map%d:%d,%d\n", map, x, y);
        }
    }
    GEM_TO_RA_REQUIRE(recoveredMap8Dropped,
        "ordinary route and rendered floor pickup recover both authentic objects dropped at map8 (2,16)");
    static const int fireballPlates[6][2] = {
        {18, 3}, {19, 3}, {20, 3},
        {18, 4}, {19, 4}, {20, 4}
    };
    for (int plate = 0; plate < 6; ++plate) {
        int liveRoute = dm1fd_plan_square(
            s, 8,
            fireballPlates[plate][0],
            fireballPlates[plate][1],
            NULL, 0);
        int terrainRoute = dm1fd_plan_square(
            s, 8,
            fireballPlates[plate][0],
            fireballPlates[plate][1],
            NULL, 1);
        fprintf(stderr,
            "LEVEL9_POST_GEM plate%d at%d,%d liveRoute%d terrainRoute%d\n",
            plate, fireballPlates[plate][0],
            fireballPlates[plate][1],
            liveRoute, terrainRoute);
    }
    fprintf(stderr,
        "LEVEL9_POST_GEM Door100=%02x Door74=%02x target7_0=%02x groups%d\n",
        s->world.dungeon->tiles[8].squareData[
            22 * s->world.dungeon->maps[8].height + 15],
        s->world.dungeon->tiles[8].squareData[
            13 * s->world.dungeon->maps[8].height + 19],
        s->world.dungeon->tiles[8].squareData[
            7 * s->world.dungeon->maps[8].height],
        s->world.things->groupCount);
    int walkedFireballApproach =
        GEM_TO_RA_WALK(
            s, 8, 16, 3);
    int facedFireballCorridor = walkedFireballApproach &&
        dm1fd_face_with_test_refill(s, 1);
    fprintf(stderr,
        "LEVEL9_POST_GEM fireball approach walked%d faced%d pose%d:%d,%d,d%d pit%02x Door98%02x\n",
        walkedFireballApproach,
        facedFireballCorridor,
        s->world.party.mapIndex,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction,
        s->world.dungeon->tiles[8].squareData[
            9 * s->world.dungeon->maps[8].height + 7],
        *door98);
    GEM_TO_RA_REQUIRE(walkedFireballApproach && facedFireballCorridor &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 16 &&
            s->world.party.mapY == 3 &&
            s->world.dungeon->tiles[8].squareData[
                9 * s->world.dungeon->maps[8].height + 7] == 0x50 &&
            (*door98 & 7u) == 0,
        "ordinary movement reaches the west side of the fireball corridor without toggling the gem pit or Door98");
    fprintf(stderr,
        "LEVEL9_POST_GEM hand%04x champions%d\n",
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        s->world.party.championCount);
    for (int champion = 0;
         champion < s->world.party.championCount;
         ++champion) {
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            unsigned short item = s->world.party.champions[
                champion].inventory[slot];
            if (item != THING_NONE && item != THING_ENDOFLIST)
                fprintf(stderr,
                    "LEVEL9_POST_GEM inventory%d slot%d thing%04x type%d index%d\n",
                    champion, slot, item,
                    THING_GET_TYPE(item),
                    THING_GET_INDEX(item));
        }
    }
    for (int plate = 0; plate < 6; ++plate) {
        /* Roaming occupants cannot prove a future route impossible. The
         * Tomb campaign verifies terrain here, then uses real movement and
         * combat for each throw approach below. All six original item/plate
         * owners and fresh fireball receipts remain mandatory. */
        int terrainOnly = getenv("FIRESTAFF_TEST_DM1_LEVEL13_TOMB_RETURN_ROUTE") != NULL;
        GEM_TO_RA_REQUIRE(dm1fd_plan_square(
                    s, 8,
                    fireballPlates[plate][0],
                    fireballPlates[plate][1],
                    NULL, terrainOnly),
            "original corridor terrain connects every mapped fireball plate before native approaches and throws");
    }
    unsigned short firstPlateItem = THING_NONE, secondPlateItem = THING_NONE;
    unsigned short thirdPlateItem = THING_NONE, fourthPlateItem = THING_NONE;
    unsigned short fifthPlateItem = THING_NONE, sixthPlateItem = THING_NONE;
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
        getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) {
        unsigned short placedItems[6];
        GEM_TO_RA_REQUIRE(dm1fd_place_native_six_plate_items(s, fb, placedItems),
            "ordinary floor input places six unique campaign items on the original six pressure plates");
        firstPlateItem = placedItems[0]; secondPlateItem = placedItems[1];
        thirdPlateItem = placedItems[2]; fourthPlateItem = placedItems[3];
        fifthPlateItem = placedItems[4]; sixthPlateItem = placedItems[5];
    } else {
    firstPlateItem = THING_NONE;
    GEM_TO_RA_REQUIRE(dm1fd_throw_inventory_thing(
                s, fb, 0x2802u, 100,
                &firstPlateItem) &&
            THING_GET_TYPE(firstPlateItem) ==
                THING_TYPE_JUNK,
        "normal inventory UI equips the recovered original junk item for the first pressure plate");
    GEM_TO_RA_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                s) == THING_NONE,
        "normal F0375 throws the authentic junk item onto the first fireball plate");
    int firstPlateLanded = 0;
    int firstPlateItemX = -1, firstPlateItemY = -1;
    for (int tick = 0; tick < 16 && !firstPlateLanded;
         ++tick) {
        (void)dm1fd_test_refill_idle_tick(s);
        firstPlateLanded = find_floor_thing(
            s, 8, firstPlateItem,
            &firstPlateItemX, &firstPlateItemY) &&
            firstPlateItemX >= 17 &&
            firstPlateItemX <= 20 &&
            firstPlateItemY == 3;
    }
    int firstPlateItemOnMap = find_floor_thing(
        s, 8, firstPlateItem,
        &firstPlateItemX, &firstPlateItemY);
    int sawPlateFireball = 0;
    for (int tick = 0; tick < 16 && !sawPlateFireball;
         ++tick) {
        for (int slot = 0;
             slot < PROJECTILE_LIST_CAPACITY; ++slot)
            sawPlateFireball |=
                s->world.projectiles.entries[slot].reserved3 &&
                s->world.projectiles.entries[slot].projectileSubtype ==
                    PROJECTILE_SUBTYPE_FIREBALL;
        if (!sawPlateFireball)
            (void)dm1fd_test_refill_idle_tick(s);
    }
    unsigned activeFireballs = 0;
    for (int slot = 0;
         slot < PROJECTILE_LIST_CAPACITY; ++slot)
        activeFireballs +=
            s->world.projectiles.entries[slot].reserved3 &&
            s->world.projectiles.entries[slot].projectileSubtype ==
                PROJECTILE_SUBTYPE_FIREBALL;
    fprintf(stderr,
        "LEVEL9_FIREBALL firstPlate landed%d found%d at%d,%d owners%d sensor%d/%d targetTile%02x saw%d fireballs%u HP%u/%u/%u\n",
        firstPlateLanded, firstPlateItemOnMap,
        firstPlateItemX, firstPlateItemY,
        dm1cavern_owners(s,
            firstPlateItem & 0x3fffu),
        s->world.things->sensors[261].sensorType,
        s->world.things->sensors[261].value,
        s->world.dungeon->tiles[8].squareData[
            22 * s->world.dungeon->maps[8].height + 3],
        sawPlateFireball,
        activeFireballs,
        s->world.party.champions[0].hp.current,
        s->world.party.champions[1].hp.current,
        s->world.party.champions[2].hp.current);
    GEM_TO_RA_REQUIRE(firstPlateLanded &&
            dm1cavern_owners(s,
                firstPlateItem & 0x3fffu) == 1 &&
            sawPlateFireball,
        "the authentic junk remains uniquely linked on the original first fireball plate");
    int fledFireballLane =
        GEM_TO_RA_WALK(
            s, 8, 16, 4);
    fprintf(stderr,
        "LEVEL9_FIREBALL west-lane step safe%d pose%d:%d,%d,d%d fireballs%u HP%u/%u/%u\n",
        fledFireballLane,
        s->world.party.mapIndex,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction,
        activeFireballs,
        s->world.party.champions[0].hp.current,
        s->world.party.champions[1].hp.current,
        s->world.party.champions[2].hp.current);
    GEM_TO_RA_REQUIRE(fledFireballLane &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 16 &&
            s->world.party.mapY == 4 &&
            find_floor_thing(s, 8, firstPlateItem,
                &firstPlateItemX, &firstPlateItemY) &&
            dm1cavern_owners(s,
                firstPlateItem & 0x3fffu) == 1 &&
            !s->partyDead && !s->world.partyDead,
        "ordinary movement leaves the fireball lane while the authentic item continues to hold its plate");
    int secondPlateApproach =
        GEM_TO_RA_WALK(
            s, 8, 17, 4) &&
        dm1fd_face_with_test_refill(s, 1);
    uint32_t secondThrowTick =
        s->world.gameTick;
    secondPlateItem = THING_NONE;
    GEM_TO_RA_REQUIRE(secondPlateApproach &&
            dm1fd_throw_inventory_thing(
                s, fb, 0x1827u, 100,
                &secondPlateItem),
        "normal movement and inventory inputs launch a second authentic item east along the lower plate row");
    int secondPlateX = -1, secondPlateY = -1;
    int sawSecondPlateFireball = 0;
    int secondPlateFireballReceipt = 0;
    int secondPlateLanded = 0;
    if (nativeRecruitedParty) {
        for (int tick = 0; tick < 32; ++tick) {
            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot)
                if (s->world.projectiles.entries[slot].reserved3 &&
                    s->world.projectiles.entries[slot].projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL) {
                    sawSecondPlateFireball = 1;
                    secondPlateFireballReceipt |=
                        s->world.projectiles.entries[slot].launchedAtTick >= (int)secondThrowTick;
                }
            secondPlateLanded = find_floor_thing(s, 8,
                secondPlateItem, &secondPlateX, &secondPlateY);
            if (secondPlateLanded && secondPlateFireballReceipt) break;
            GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
                "native time continues while awaiting the second plate item and its new fireball");
        }
    } else {
        for (int tick = 0; tick < 16; ++tick)
            (void)dm1fd_test_refill_idle_tick(s);
        secondPlateLanded = find_floor_thing(
            s, 8, secondPlateItem,
            &secondPlateX, &secondPlateY);
        for (int tick = 0; tick < 16 &&
             !secondPlateFireballReceipt; ++tick) {
            for (int slot = 0;
                 slot < PROJECTILE_LIST_CAPACITY; ++slot)
                if (s->world.projectiles.entries[slot].reserved3 &&
                    s->world.projectiles.entries[slot].projectileSubtype ==
                        PROJECTILE_SUBTYPE_FIREBALL) {
                    sawSecondPlateFireball = 1;
                    secondPlateFireballReceipt |=
                        s->world.projectiles.entries[slot].launchedAtTick >=
                            (int)secondThrowTick;
                }
            if (!sawSecondPlateFireball)
                (void)dm1fd_test_refill_idle_tick(s);
        }
    }
    fprintf(stderr,
        "LEVEL9_FIREBALL secondPlate found%d at%d,%d owners%d saw%d new%d pos%d,%d,d%d\n",
        secondPlateLanded, secondPlateX, secondPlateY,
        dm1cavern_owners(s,
            secondPlateItem & 0x3fffu),
        sawSecondPlateFireball,
        secondPlateFireballReceipt,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction);
    GEM_TO_RA_REQUIRE(secondPlateLanded &&
            secondPlateX >= 18 && secondPlateX <= 20 &&
            secondPlateY == 4 &&
            dm1cavern_owners(s,
                secondPlateItem & 0x3fffu) == 1 &&
            secondPlateFireballReceipt,
        "the second authentic item lands on a distinct lower PC34 plate and triggers its own fireball");
    int thirdPlateApproach =
        GEM_TO_RA_WALK(
            s, 8, nativeRecruitedParty ? 18 : 19, 3) &&
        dm1fd_face_with_test_refill(s, 1);
    uint32_t thirdThrowTick =
        s->world.gameTick;
    thirdPlateItem =
        s->world.party.champions[1].inventory[12];
    GEM_TO_RA_REQUIRE(thirdPlateApproach &&
            dm1fd_throw_inventory_thing(
                s, fb, 0x287bu, 100,
                &thirdPlateItem),
        "normal movement and champion inventory inputs throw the second authentic junk object along the upper plate row");
    int thirdPlateFireballReceipt = 0;
    int thirdPlateLanded = 0;
    int thirdPlateX = -1, thirdPlateY = -1;
    for (int tick = 0; tick < 32 &&
         (!thirdPlateFireballReceipt ||
          !thirdPlateLanded); ++tick) {
        for (int slot = 0;
             slot < PROJECTILE_LIST_CAPACITY; ++slot) {
            const struct ProjectileInstance_Compat *projectile =
                &s->world.projectiles.entries[slot];
            thirdPlateFireballReceipt |=
                projectile->reserved3 &&
                projectile->projectileSubtype ==
                    PROJECTILE_SUBTYPE_FIREBALL &&
                projectile->launchedAtTick >=
                    (int)thirdThrowTick;
        }
        thirdPlateLanded = find_floor_thing(
            s, 8, thirdPlateItem,
            &thirdPlateX, &thirdPlateY);
        if (!thirdPlateFireballReceipt ||
            !thirdPlateLanded)
            (void)dm1fd_test_refill_idle_tick(s);
    }
    thirdPlateLanded = find_floor_thing(
        s, 8, thirdPlateItem,
        &thirdPlateX, &thirdPlateY);
    fprintf(stderr,
        "LEVEL9_FIREBALL thirdPlate found%d at%d,%d owners%d newFireball%d pos%d,%d,d%d\n",
        thirdPlateLanded, thirdPlateX, thirdPlateY,
        dm1cavern_owners(s,
            thirdPlateItem & 0x3fffu),
        thirdPlateFireballReceipt,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction);
    GEM_TO_RA_REQUIRE(thirdPlateLanded &&
            thirdPlateX >= 18 && thirdPlateX <= 20 &&
            thirdPlateY == 3 && thirdPlateX != 19 &&
            dm1cavern_owners(s,
                thirdPlateItem & 0x3fffu) == 1 &&
            thirdPlateFireballReceipt,
        "the second authentic junk reaches an unoccupied upper PC34 plate and starts its own fireball");
    int fourthPlateApproach =
        GEM_TO_RA_WALK(
            s, 8, nativeRecruitedParty ? 18 : 19, 4) &&
        dm1fd_face_with_test_refill(s, 1);
    uint32_t fourthThrowTick =
        s->world.gameTick;
    fourthPlateItem = THING_NONE;
    GEM_TO_RA_REQUIRE(fourthPlateApproach &&
            dm1fd_throw_inventory_thing(
                s, fb, nativeRecruitedParty ? 0x1810u : 0x2874u, 100,
                &fourthPlateItem),
        "normal movement and inventory inputs throw an authentic carried object along the lower row toward its open west plate");
    int fourthPlateX = -1, fourthPlateY = -1;
    int fourthPlateLanded = 0;
    int fourthPlateFireballReceipt = 0;
    for (int tick = 0; tick < 32 &&
         (!fourthPlateFireballReceipt ||
          !fourthPlateLanded); ++tick) {
        for (int slot = 0;
             slot < PROJECTILE_LIST_CAPACITY; ++slot) {
            const struct ProjectileInstance_Compat *projectile =
                &s->world.projectiles.entries[slot];
            fourthPlateFireballReceipt |=
                projectile->reserved3 &&
                projectile->projectileSubtype ==
                    PROJECTILE_SUBTYPE_FIREBALL &&
                projectile->launchedAtTick >=
                    (int)fourthThrowTick;
        }
        fourthPlateLanded = find_floor_thing(
            s, 8, fourthPlateItem,
            &fourthPlateX, &fourthPlateY);
        if (!fourthPlateFireballReceipt ||
            !fourthPlateLanded)
            (void)dm1fd_test_refill_idle_tick(s);
    }
    fourthPlateLanded = find_floor_thing(
        s, 8, fourthPlateItem,
        &fourthPlateX, &fourthPlateY);
    fprintf(stderr,
        "LEVEL9_FIREBALL fourthPlate found%d at%d,%d newFireball%d pos%d,%d,d%d\n",
        fourthPlateLanded, fourthPlateX, fourthPlateY,
        fourthPlateFireballReceipt,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction);
    GEM_TO_RA_REQUIRE(fourthPlateLanded &&
            fourthPlateX >= 18 && fourthPlateX <= 20 &&
            fourthPlateY == 4 && fourthPlateX != 19 &&
            dm1cavern_owners(s,
                fourthPlateItem & 0x3fffu) == 1 &&
            fourthPlateFireballReceipt,
        "a third authentic object occupies another empty lower PC34 plate and starts a fireball");
    int fifthPlateApproach =
        GEM_TO_RA_WALK(
            s, 8, nativeRecruitedParty ? 21 : 18, 4) &&
        dm1fd_face_with_test_refill(s, nativeRecruitedParty ? 3 : 1);
    uint32_t fifthThrowTick =
        s->world.gameTick;
    fifthPlateItem = THING_NONE;
    GEM_TO_RA_REQUIRE(fifthPlateApproach &&
            dm1fd_throw_inventory_thing(
                s, fb, 0x1441u, 100,
                &fifthPlateItem),
        "ordinary movement and original inventory input throw the carried armor toward the lower plate");
    int fifthPlateX = -1, fifthPlateY = -1;
    int fifthPlateLanded = 0;
    int fifthPlateFireballReceipt = 0;
    for (int tick = 0; tick < 32 &&
         (!fifthPlateFireballReceipt ||
          !fifthPlateLanded); ++tick) {
        for (int slot = 0;
             slot < PROJECTILE_LIST_CAPACITY; ++slot) {
            const struct ProjectileInstance_Compat *projectile =
                &s->world.projectiles.entries[slot];
            fifthPlateFireballReceipt |=
                projectile->reserved3 &&
                projectile->projectileSubtype ==
                    PROJECTILE_SUBTYPE_FIREBALL &&
                projectile->launchedAtTick >=
                    (int)fifthThrowTick;
        }
        fifthPlateLanded = find_floor_thing(
            s, 8, fifthPlateItem,
            &fifthPlateX, &fifthPlateY);
        if (!fifthPlateFireballReceipt ||
            !fifthPlateLanded)
            (void)dm1fd_test_refill_idle_tick(s);
    }
    fifthPlateLanded = find_floor_thing(
        s, 8, fifthPlateItem,
        &fifthPlateX, &fifthPlateY);
    fprintf(stderr,
        "LEVEL9_FIREBALL fifthPlate found%d at%d,%d newFireball%d pos%d,%d,d%d\n",
        fifthPlateLanded, fifthPlateX, fifthPlateY,
        fifthPlateFireballReceipt,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction);
    GEM_TO_RA_REQUIRE(fifthPlateLanded && fifthPlateX ==
            (nativeRecruitedParty ? 18 : 19) &&
            fifthPlateY == 4 &&
            dm1cavern_owners(s,
                fifthPlateItem & 0x3fffu) == 1 &&
            fifthPlateFireballReceipt,
        "a fourth authentic object occupies and triggers PC34 plate (20,4)");
    int sixthPlateApproach =
        GEM_TO_RA_WALK(
            s, 8, nativeRecruitedParty ? 17 : 18, 3) &&
        dm1fd_face_with_test_refill(s, 1);
    uint32_t sixthThrowTick =
        s->world.gameTick;
    sixthPlateItem = THING_NONE;
    GEM_TO_RA_REQUIRE(sixthPlateApproach &&
            dm1fd_throw_inventory_thing(
                s, fb, 0x5455u, 100,
                &sixthPlateItem),
        "normal movement and the authentic champion inventory throw a carried item toward the final upper plate");
    int sixthPlateX = -1, sixthPlateY = -1;
    int sixthPlateLanded = 0;
    int sixthPlateFireballReceipt = 0;
    for (int tick = 0; tick < 32 &&
         (!sixthPlateFireballReceipt ||
          !sixthPlateLanded); ++tick) {
        for (int slot = 0;
             slot < PROJECTILE_LIST_CAPACITY; ++slot) {
            const struct ProjectileInstance_Compat *projectile =
                &s->world.projectiles.entries[slot];
            sixthPlateFireballReceipt |=
                projectile->reserved3 &&
                projectile->projectileSubtype ==
                    PROJECTILE_SUBTYPE_FIREBALL &&
                projectile->launchedAtTick >=
                    (int)sixthThrowTick;
        }
        sixthPlateLanded = find_floor_thing(
            s, 8, sixthPlateItem,
            &sixthPlateX, &sixthPlateY);
        if (!sixthPlateFireballReceipt ||
            !sixthPlateLanded)
            (void)dm1fd_test_refill_idle_tick(s);
    }
    sixthPlateLanded = find_floor_thing(
        s, 8, sixthPlateItem,
        &sixthPlateX, &sixthPlateY);
    fprintf(stderr,
        "LEVEL9_FIREBALL sixthPlate found%d at%d,%d newFireball%d pos%d,%d,d%d\n",
        sixthPlateLanded, sixthPlateX, sixthPlateY,
        sixthPlateFireballReceipt,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction);
    GEM_TO_RA_REQUIRE(sixthPlateLanded && sixthPlateX == 19 &&
            sixthPlateY == 3 &&
            dm1cavern_owners(s,
                sixthPlateItem & 0x3fffu) == 1 &&
            sixthPlateFireballReceipt,
        "a fifth authentic object occupies and triggers the final unoccupied PC34 plate");
    if (nativeRecruitedParty) {
        unsigned heldPlates = 0;
        unsigned short items[] = { firstPlateItem, secondPlateItem,
            thirdPlateItem, fourthPlateItem, fifthPlateItem, sixthPlateItem };
        for (int i = 0; i < 6; ++i) {
            int x = -1, y = -1;
            GEM_TO_RA_REQUIRE(find_floor_thing(s, 8, items[i], &x, &y) &&
                    x >= 18 && x <= 20 && y >= 3 && y <= 4 &&
                    dm1cavern_owners(s, items[i] & 0x3fffu) == 1,
                "each original plate item remains uniquely owned on the authentic six-plate field");
            heldPlates |= 1u << ((y - 3) * 3 + x - 18);
        }
        GEM_TO_RA_REQUIRE(heldPlates == 0x3fu,
            "the six original objects hold six distinct PC34 fireball plates");
    }
    }
    int crossedFireballCorridor =
        GEM_TO_RA_WALK(
            s, 8, 21, 3);
    fprintf(stderr,
        "LEVEL9_FIREBALL corridor crossed%d pose%d:%d,%d,d%d alive%d/%d items%d%d%d%d%d%d\n",
        crossedFireballCorridor,
        s->world.party.mapIndex,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction,
        !s->partyDead,
        !s->world.partyDead,
        find_floor_thing(s, 8, sixthPlateItem, NULL, NULL),
        find_floor_thing(s, 8, firstPlateItem, NULL, NULL),
        find_floor_thing(s, 8, thirdPlateItem, NULL, NULL),
        find_floor_thing(s, 8, fourthPlateItem, NULL, NULL),
        find_floor_thing(s, 8, secondPlateItem, NULL, NULL),
        find_floor_thing(s, 8, fifthPlateItem, NULL, NULL));
    GEM_TO_RA_REQUIRE(crossedFireballCorridor &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 21 &&
            s->world.party.mapY == 3 &&
            !s->partyDead &&
            !s->world.partyDead &&
            find_floor_thing(s, 8, sixthPlateItem,
                NULL, NULL) &&
            find_floor_thing(s, 8, firstPlateItem,
                NULL, NULL) &&
            find_floor_thing(s, 8, thirdPlateItem,
                NULL, NULL) &&
            find_floor_thing(s, 8, fourthPlateItem,
                NULL, NULL) &&
            find_floor_thing(s, 8, secondPlateItem,
                NULL, NULL) &&
            find_floor_thing(s, 8, fifthPlateItem,
                NULL, NULL),
        "ordinary movement crosses the spent fireball corridor with each authentic item still holding its own plate");
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL13_TOMB_RETURN_ROUTE")) {
        int groupX = -1, groupY = -1;
        int groupMap = locate_group(s, 75, &groupX, &groupY, NULL);
        fprintf(stderr, "ARENA_CONTINUATION northwest group75 map%d at%d,%d HP%u\n",
            groupMap, groupX, groupY, s->world.things->groups[75].health[0]);
        /* The Arena detour changes roaming positions. Fight the actual
         * blockers on the required corridor instead of pursuing a group
         * that can be unreachable from this side of the dungeon. */
        GEM_TO_RA_REQUIRE(GEM_TO_RA_WALK(s, 8, 7, 0) &&
            s->world.party.mapIndex == 8 && s->world.party.mapX == 7 &&
            s->world.party.mapY == 0 && dm1wt_poison(s),
            "native route combat reaches the actual northwest chamber approach with all heroes alive");
    } else {
    GEM_TO_RA_REQUIRE((getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") &&
            dm1fd_campaign_group_defeated_and_unowned(s, 75)) ||
            (dm1fd_pursue_group_with_test_refill(s, 8, 75) &&
             GEM_TO_RA_KILL_FIREBALL(75)),
        "native Lo Ful Ir clears the live group guarding the northwest chamber approach");
    }
    static const int nextPuzzleTargets[][2] = {
        {4, 2}, {3, 2}, {1, 1}, {0, 2},
        {7, 0}, {1, 15}, {15, 6},
        {15, 25}, {15, 26}, {23, 16}
    };
    for (int target = 0;
         target < (int)(sizeof(nextPuzzleTargets) /
             sizeof(nextPuzzleTargets[0]));
         ++target) {
        int liveRoute = dm1fd_plan_square(
            s, 8,
            nextPuzzleTargets[target][0],
            nextPuzzleTargets[target][1],
            NULL, 0);
        int terrainRoute = dm1fd_plan_square(
            s, 8,
            nextPuzzleTargets[target][0],
            nextPuzzleTargets[target][1],
            NULL, 1);
        fprintf(stderr,
            "LEVEL9_POST_FIREBALL target%d at%d,%d live%d terrain%d\n",
            target,
            nextPuzzleTargets[target][0],
            nextPuzzleTargets[target][1],
            liveRoute, terrainRoute);
    }
    int walkedToPostCorridorArea =
        GEM_TO_RA_WALK(
            s, 8, 7, 0);
    fprintf(stderr,
        "LEVEL9_POST_FIREBALL areaApproach%d pose%d:%d,%d,d%d tile%02x sensor256%d sensor257%d\n",
        walkedToPostCorridorArea,
        s->world.party.mapIndex,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction,
        s->world.dungeon->tiles[8].squareData[
            7 * s->world.dungeon->maps[8].height],
        s->world.things->sensors[256].value,
        s->world.things->sensors[257].value);
    GEM_TO_RA_REQUIRE(walkedToPostCorridorArea &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 7 &&
            s->world.party.mapY == 0,
        "ordinary movement reaches the PC34 chamber beyond the fireball corridor");
    int walkedToNwSensor =
        GEM_TO_RA_WALK(
            s, 8, 3, 2);
    fprintf(stderr,
        "LEVEL9_NW approach result%d pose%d:%d,%d,d%d sensorType%d group74map%d\n",
        walkedToNwSensor,
        s->world.party.mapIndex,
        s->world.party.mapX,
        s->world.party.mapY,
        s->world.party.direction,
        s->world.things->sensors[282].sensorType,
        locate_group(s, 74, NULL, NULL, NULL));
    if (!walkedToNwSensor) {
        fprintf(stderr,
            "LEVEL9_NW approach failed pose%d,%d,d%d live%d terrain%d tick%u\n",
            s->world.party.mapX,
            s->world.party.mapY,
            s->world.party.direction,
            dm1fd_plan_square(s, 8, 3, 2, NULL, 0),
            dm1fd_plan_square(s, 8, 3, 2, NULL, 1),
            s->world.gameTick);
        for (int gi = 70; gi <= 77; ++gi) {
            int gx = -1, gy = -1;
            int gm = locate_group(s, gi, &gx, &gy, NULL);
            if (gm == 8)
                fprintf(stderr,
                    "LEVEL9_NW blocker group%d at%d,%d type%d hp%u\n",
                    gi, gx, gy,
                    s->world.things->groups[gi].creatureType,
                    s->world.things->groups[gi].health[0]);
        }
    }
    GEM_TO_RA_REQUIRE(walkedToNwSensor &&
            s->world.party.mapX == 3 &&
            s->world.party.mapY == 2 &&
            dm1fd_face_with_test_refill(s, 1) &&
            s->world.things->sensors[282].sensorType == 1 &&
            (locate_group(s, 74, NULL, NULL, NULL) == 8 ||
             dm1fd_campaign_nw_key_already_dropped(s)),
        "ordinary movement reaches the original sensor282 face and live NW Vexirk from the fireball corridor");
    unsigned char *nwSecretWall =
        &s->world.dungeon->tiles[8].squareData[
            2 * s->world.dungeon->maps[8].height + 1];
    M11_GameView_Draw(s, fb, 320, 200);
    GEM_TO_RA_REQUIRE((*nwSecretWall >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
            (*nwSecretWall & 4u) == 0 &&
            click(s, 112, 82),
        "rendered wall input clicks the original NW secret-passage sensor from its natural floor approach");
    for (int tick = 0; tick < 32 && (*nwSecretWall & 4u) == 0; ++tick)
        GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
            "native sensor282 fakewall event advances from the natural corridor");
    fprintf(stderr,
        "LEVEL9_NW click result pose%d,%d,d%d wall%02x sensorType%d value%d hand%04x group74map%d hp%u owners%d\n",
        s->world.party.mapX, s->world.party.mapY,
        s->world.party.direction, *nwSecretWall,
        s->world.things->sensors[282].sensorType,
        s->world.things->sensors[282].value,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        locate_group(s, 74, NULL, NULL, NULL),
        s->world.things->groups[74].health[0],
        key_owner_count(s, 0x284bu));
    GEM_TO_RA_REQUIRE((*nwSecretWall & 4u) != 0 &&
            ((locate_group(s, 74, NULL, NULL, NULL) == 8 &&
              s->world.things->groups[74].slot == 0x284b &&
              key_owner_count(s, 0x284b) == 0) ||
             dm1fd_campaign_nw_key_already_dropped(s)),
        "sensor282 opens the original NW passage with the actual Vexirk or its unique native key drop");
    int reachedNwKeySquare =
        GEM_TO_RA_WALK(
            s, 8, 0, 0);
    int nwKeyDroppedDuringEntry = 0;
    if (!reachedNwKeySquare &&
        !getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") &&
        !getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") &&
        !getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
        int carrierX = -1, carrierY = -1, dropX = -1, dropY = -1;
        /* The staged control can now meet its live carrier at the doorway.
         * Fight through actual input before entering; do not broaden the
         * continuous-campaign early-death predicate or install a pose/key. */
        GEM_TO_RA_REQUIRE((*nwSecretWall & 4u) != 0 &&
            pose(s, 8, 3, 2, 1) &&
            locate_group(s, 74, &carrierX, &carrierY, NULL) == 8 &&
            carrierX == 0 && carrierY == 1 &&
            s->world.things->groups[74].health[0] > 0 &&
            s->world.things->groups[74].slot == 0x284bu &&
            key_owner_count(s, 0x284bu) == 0 &&
            !find_floor_thing(s, 8, 0x284bu, NULL, NULL),
            "staged NW entry is blocked by its observed live original Vexirk/key owner");
        GEM_TO_RA_REQUIRE(dm1fd_pursue_group_with_test_refill(s, 8, 74) &&
            dm1fd_kill_group_with_practiced_fireball(s, fb, 8, 74) &&
            dm1fd_campaign_group_defeated_and_unowned(s, 74) &&
            find_floor_thing(s, 8, 0x284bu, &dropX, &dropY) &&
            key_owner_count(s, 0x284bu) == 1,
            "native staged-entry combat retires the real carrier and drops its unique original Skeleton Key");
        nwKeyDroppedDuringEntry = 1;
        fprintf(stderr, "NW_ENTRY_NATIVE_COMBAT group74 retired key284b at%d,%d owners1 tick%u\n",
            dropX, dropY, s->world.gameTick);
        reachedNwKeySquare = GEM_TO_RA_WALK(s, 8, 0, 0);
    }
    GEM_TO_RA_REQUIRE(reachedNwKeySquare &&
            ((locate_group(s, 74, NULL, NULL, NULL) == 8 &&
              s->world.things->groups[74].health[0] > 0) ||
             nwKeyDroppedDuringEntry || dm1fd_campaign_nw_key_already_dropped(s)),
        "ordinary movement enters the NW chamber without editing the original Vexirk health or position");
    int nwNativeCombatOrDrop=nwKeyDroppedDuringEntry||dm1fd_campaign_nw_key_already_dropped(s);
    dm1fd_nw_drop_diagnostic(s,"before-pursuit",-1,-1);
    if(!nwNativeCombatOrDrop) {
        int pursued=dm1fd_pursue_group_with_test_refill(s,8,74);
        /* Pursuit can execute real route combat. Requery its original drop
         * BEFORE treating a retired target's pursuit result as failure. */
        int droppedAfterPursuit=dm1fd_campaign_nw_key_already_dropped(s);
        dm1fd_nw_drop_diagnostic(s,"after-pursuit",pursued,-1);
        if(droppedAfterPursuit)nwNativeCombatOrDrop=1;
        else {
            int killed=pursued&&GEM_TO_RA_KILL_FIREBALL(74);
            dm1fd_nw_drop_diagnostic(s,"after-kill",pursued,killed);
            nwNativeCombatOrDrop=killed;
        }
    }
    GEM_TO_RA_REQUIRE(nwNativeCombatOrDrop&&
            find_floor_thing(s, 8, 0x284b, NULL, NULL) &&
            key_owner_count(s, 0x284b) == 1,
        "native Lo Ful Ir defeats the live key-bearing NW Vexirk and drops the original Skeleton Key once");
    GEM_TO_RA_REQUIRE(dm1fd_recover_floor_item(
                s, fb, 8, 0x284b) &&
            key_owner_count(s, 0x284b) == 1,
        "ordinary rendered pickup and inventory UI recover the authentic NW Skeleton Key");
    GEM_TO_RA_REQUIRE(dm1fd_recover_floor_item(
                s, fb, 8, 0x284f) &&
            key_owner_count(s, 0x284f) == 1,
        "ordinary rendered pickup and inventory UI recover the original Corbamite");
    int corbamiteChampion = -1, corbamiteSlot = -1;
    int keyChampion = -1, keySlot = -1;
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        for (int slot = CHAMPION_SLOT_BACKPACK_1;
             slot <= CHAMPION_SLOT_BACKPACK_17; ++slot) {
            unsigned short item = s->world.party.champions[hero].inventory[slot] & 0x3fffu;
            if (item == 0x284fu) {
                corbamiteChampion = hero;
                corbamiteSlot = slot;
            } else if (item == 0x284bu) {
                keyChampion = hero;
                keySlot = slot;
            }
        }
    GEM_TO_RA_REQUIRE(corbamiteChampion >= 0 && corbamiteSlot >= 0 &&
            keyChampion >= 0 && keySlot >= 0 &&
            dm1heal_open_inventory(s, fb, corbamiteChampion) &&
            dm1heal_click_slot(s, fb, corbamiteSlot) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x284fu &&
            dm1heal_close_inventory(s, fb, corbamiteChampion),
        "ordinary inventory input equips the authentic Corbamite while retaining the Skeleton Key");
    int reachedCorbamiteAlcove = GEM_TO_RA_WALK(
        s, 8, 23, 15);
    static const int corbamiteRouteGroups[] = {75, 73, 72, 71, 76, 77, 59, 57, 70};
    for (size_t routeGroup = 0;
         routeGroup < sizeof(corbamiteRouteGroups) / sizeof(corbamiteRouteGroups[0]) &&
             !reachedCorbamiteAlcove; ++routeGroup) {
        int gi = corbamiteRouteGroups[routeGroup];
        if (gi >= s->world.things->groupCount ||
            !s->world.things->groups[gi].health[0] ||
            locate_group(s, gi, NULL, NULL, NULL) != 8)
            continue;
        if (!dm1fd_kill_group_with_practiced_fireball(s, fb, 8, gi))
            continue;
        reachedCorbamiteAlcove = GEM_TO_RA_WALK(
            s, 8, 23, 15);
    }
    GEM_TO_RA_REQUIRE(reachedCorbamiteAlcove &&
            dm1fd_face_with_test_refill(s, 2) &&
            s->world.things->sensors[283].sensorType == 2 &&
            s->world.things->sensors[283].sensorData == 138 &&
            s->world.things->sensors[283].targetMapX == 22 &&
            s->world.things->sensors[283].targetMapY == 15,
        "ordinary movement reaches the original Corbamite alcove wall sensor with the Corbamite held");
    unsigned char *door100 = &s->world.dungeon->tiles[8].squareData[
        22 * s->world.dungeon->maps[8].height + 15];
    unsigned char *keyWall = &s->world.dungeon->tiles[8].squareData[
        15 * s->world.dungeon->maps[8].height + 26];
    int ornamentX, ornamentY, ornamentW, ornamentH;
    GEM_TO_RA_REQUIRE((*door100 & 7u) != 0 &&
            M11_GameView_GetD1CWallOrnamentZone(s,
                &ornamentX, &ornamentY,
                &ornamentW, &ornamentH) &&
            click(s, ornamentX + ornamentW / 2,
                33 + ornamentY + ornamentH / 2),
        "rendered alcove input places the held Corbamite into its original C002 sensor");
    for (int tick = 0; tick < 32 && (*door100 & 7u) != 0; ++tick)
        GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
            "native Corbamite sensor event opens Door100");
    int corbamiteAlcoveX = -1, corbamiteAlcoveY = -1;
    GEM_TO_RA_REQUIRE((*door100 & 7u) == 0 &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
            find_floor_thing(s, 8, 0x284fu,
                &corbamiteAlcoveX, &corbamiteAlcoveY) &&
            corbamiteAlcoveX == 23 && corbamiteAlcoveY == 16 &&
            key_owner_count(s, 0x284fu) == 1,
        "native C002 opens Door100 and returns the original Corbamite to the alcove floor");
    GEM_TO_RA_REQUIRE(dm1heal_open_inventory(s, fb, keyChampion) &&
            dm1heal_click_slot(s, fb, keySlot) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x284bu &&
            dm1heal_close_inventory(s, fb, keyChampion),
        "ordinary inventory input re-equips the unique Skeleton Key");
    int reachedSkeletonKeyhole = GEM_TO_RA_WALK(
        s, 8, 14, 25);
    static const int keyholeGroups[] = {77, 59, 57, 70};
    for (size_t routeGroup = 0;
         routeGroup < sizeof(keyholeGroups) / sizeof(keyholeGroups[0]) &&
             !reachedSkeletonKeyhole; ++routeGroup) {
        int gi = keyholeGroups[routeGroup];
        if (gi >= s->world.things->groupCount ||
            !s->world.things->groups[gi].health[0] ||
            locate_group(s, gi, NULL, NULL, NULL) != 8)
            continue;
        if (!dm1fd_kill_group_with_practiced_fireball(s, fb, 8, gi))
            continue;
        reachedSkeletonKeyhole = GEM_TO_RA_WALK(
            s, 8, 14, 25);
    }
    GEM_TO_RA_REQUIRE(reachedSkeletonKeyhole &&
            dm1fd_face_with_test_refill(s, 1) &&
            s->world.things->sensors[267].sensorType == 4 &&
            s->world.things->sensors[267].sensorData == 183 &&
            s->world.things->sensors[267].onceOnly &&
            (*keyWall & 4u) == 0,
        "ordinary movement reaches the original Skeleton-Key lock with its fakewall closed");
    M11_GameView_Draw(s, fb, 320, 200);
    GEM_TO_RA_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,
                &ornamentX, &ornamentY,
                &ornamentW, &ornamentH) &&
            click(s, ornamentX + ornamentW / 2,
                33 + ornamentY + ornamentH / 2),
        "rendered C004 keyhole input accepts the original Skeleton Key");
    for (int tick = 0; tick < 16 && (*keyWall & 4u) == 0; ++tick)
        GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
            "native sensor267 event opens the Skeleton Stairs fakewall");
    GEM_TO_RA_REQUIRE((*keyWall & 4u) != 0 &&
            s->world.things->sensors[267].sensorType == 0 &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
            key_owner_count(s, 0x284bu) == 0 &&
            GEM_TO_RA_WALK(s, 8, 16, 26) &&
            dm1fd_face_with_test_refill(s, 0),
        "ordinary movement crosses the unlocked Skeleton Stair wall after native key consumption");
    uint32_t skeletonStairTick = s->world.gameTick;
    int skeletonStairMoved;
    if (nativeRecruitedParty)
        skeletonStairMoved = dm1fd_input_ticks_with_test_refill(
            s, M12_MENU_INPUT_UP, 5);
    else
        skeletonStairMoved = M11_GameView_HandleInput(
            s, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
            s->world.gameTick == skeletonStairTick + 1u;
    fprintf(stderr, "LEVEL9_SKELETON_STAIR result%d tick%u->%u pose%d:%d,%d,d%d\n",
        skeletonStairMoved, skeletonStairTick, s->world.gameTick,
        s->world.party.mapIndex, s->world.party.mapX,
        s->world.party.mapY, s->world.party.direction);
    GEM_TO_RA_REQUIRE(skeletonStairMoved && s->world.party.mapIndex == 7,
        "ordinary input takes the unlocked Skeleton Stairs up to Level 8");
    GEM_TO_RA_REQUIRE(GEM_TO_RA_WALK(
                s, 7, 8, 20) &&
            dm1fd_face_with_test_refill(s, 0),
        "ordinary movement reaches the north-facing approach to the paired Level 8 Skeleton return stair");
    struct StairsTransitionResult_Compat skeletonReturn;
    struct PartyState_Compat pairedStairPose =
        s->world.party;
    pairedStairPose.mapX = 8;
    pairedStairPose.mapY = 19;
    GEM_TO_RA_REQUIRE(s->world.party.mapIndex == 7 &&
            F0705_MOVEMENT_ResolveStairsTransition_Compat(
                s->world.dungeon,
                &pairedStairPose,
                &skeletonReturn) &&
            !skeletonReturn.stairUp &&
            skeletonReturn.toMapIndex == 8,
        "Greatstone PC34 map_8 confirms the Skeleton Stairs landing is the immediate Level 9 return stair");
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN"))
        for (int wait = 0; wait < 64 &&
             (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
              s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0); ++wait)
            GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
                "native movement cooldown expires before returning down the paired Skeleton stair");
    uint32_t level8ReturnTick = s->world.gameTick;
    int skeletonReturnInput = M11_GameView_HandleInput(
        s, M12_MENU_INPUT_UP);
    if (skeletonReturnInput == M11_GAME_INPUT_IGNORED ||
        s->world.gameTick != level8ReturnTick + 1u ||
        s->world.party.mapIndex != skeletonReturn.toMapIndex ||
        s->world.party.mapX != skeletonReturn.newMapX ||
        s->world.party.mapY != skeletonReturn.newMapY ||
        s->world.party.direction != skeletonReturn.newDirection)
        fprintf(stderr,
            "LEVEL9_EF_TO_G down stair tile%02x pose%d,%d,d%d result%d expected%d:%d,%d,d%d actual%d:%d,%d,d%d ticks%u/%u\n",
            s->world.dungeon->tiles[7].squareData[
                s->world.party.mapX * s->world.dungeon->maps[7].height +
                s->world.party.mapY],
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, skeletonReturnInput,
            skeletonReturn.toMapIndex, skeletonReturn.newMapX,
            skeletonReturn.newMapY, skeletonReturn.newDirection,
            s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction,
            level8ReturnTick, s->world.gameTick);
    GEM_TO_RA_REQUIRE(skeletonReturnInput != M11_GAME_INPUT_IGNORED &&
            s->world.gameTick == level8ReturnTick + 1u &&
            s->world.party.mapIndex == skeletonReturn.toMapIndex &&
            s->world.party.mapX == skeletonReturn.newMapX &&
            s->world.party.mapY == skeletonReturn.newMapY &&
            s->world.party.direction == skeletonReturn.newDirection,
        "ordinary input descends the paired Level 8 Skeleton stair back to its mapped Level 9 arrival");
    unsigned short raKey = THING_NONE;
    unsigned short raCursor = head(s, 8, 11, 16);
    for (int guard = 0;
         raCursor != THING_NONE &&
             raCursor != THING_ENDOFLIST && guard < 64;
         ++guard) {
        int type = THING_GET_TYPE(raCursor);
        if (type >= THING_TYPE_WEAPON &&
            type <= THING_TYPE_JUNK) {
            int icon = M11_GameView_GetObjectIconIndexForThing(
                s, raCursor);
            if (icon >= 0 && icon < 256 &&
                s->dm1ObjectNames[icon] &&
                strcmp(s->dm1ObjectNames[icon], "RA KEY") == 0) {
                raKey = raCursor;
                break;
            }
        }
        raCursor = F0512_DUNGEON_GetThingNext_Compat(
            s->world.things, raCursor);
    }
    unsigned char *raPortcullis =
        &s->world.dungeon->tiles[8].squareData[
            13 * s->world.dungeon->maps[8].height + 19];
    int reachedRaPortcullis =
        GEM_TO_RA_WALK(
            s, 8, 14, 19);
    if (!reachedRaPortcullis &&
        s->world.things->groups[77].health[0] &&
        locate_group(s, 77, NULL, NULL, NULL) == 8) {
        GEM_TO_RA_REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                    s, fb, 8, 77),
            "native combat clears the original group77 guarding Door74");
        reachedRaPortcullis =
            GEM_TO_RA_WALK(
                s, 8, 14, 19);
    }
    if (!reachedRaPortcullis) {
        fprintf(stderr,
            "LEVEL9_EF_TO_G Door74 approach blocked pose%d,%d,d%d live%d terrain%d groups:",
            s->world.party.mapX,
            s->world.party.mapY,
            s->world.party.direction,
            dm1fd_plan_square(s, 8, 14, 19, NULL, 0),
            dm1fd_plan_square(s, 8, 14, 19, NULL, 1));
        for (int gi = 0;
             gi < s->world.things->groupCount; ++gi) {
            int gx = -1, gy = -1;
            if (s->world.things->groups[gi].health[0] &&
                locate_group(s, gi, &gx, &gy, NULL) == 8)
                fprintf(stderr, " %d@%d,%d/hp%u", gi, gx, gy,
                    s->world.things->groups[gi].health[0]);
        }
        fputc('\n', stderr);
    }
    GEM_TO_RA_REQUIRE(reachedRaPortcullis &&
            s->world.things->doors[74].button == 1 &&
            (*raPortcullis & 7u) == 4u &&
            dm1fd_face_with_test_refill(s, 3) &&
            dm1heal_click(s, fb, 167, 81),
        "ordinary movement reaches Door74's east button face from the paired Skeleton Stair return");
    for (int tick = 0; tick < 64 &&
         (*raPortcullis & 7u) != 0; ++tick)
        GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
            "native Door74 animation opens the route to the RA Key chamber");
    GEM_TO_RA_REQUIRE((*raPortcullis & 7u) == 0,
        "the original portcullis opens through its rendered button");
    int reachedRaKeyWall =
        GEM_TO_RA_WALK(
            s, 8, 11, 17);
    GEM_TO_RA_REQUIRE(s->dm1ObjectNameTableValid &&
            raKey != THING_NONE &&
            key_owner_count(s, raKey) == 1 &&
            reachedRaKeyWall &&
            dm1fd_face_with_test_refill(s, 0),
        "ordinary movement from the Skeleton Stair return reaches the source RA Key wall");
    M11_Dm1FloorItemHostPresentationReceipt raReceipt;
    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(
        &raReceipt);
    GEM_TO_RA_REQUIRE(raReceipt.valid &&
            !raReceipt.floorItemLane &&
            dm1heal_click(s, fb,
                raReceipt.destinationX +
                    raReceipt.destinationW / 2,
                raReceipt.destinationY +
                    raReceipt.destinationH / 2) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                s) & 0x3fffu) ==
                (raKey & 0x3fffu) &&
            key_owner_count(s, raKey) == 1 &&
            !chain_has(s, 8, 11, 16, raKey),
        "ordinary rendered wall-item input picks up the original RA Key exactly once");
    int reachedDoorWestApproach =
        GEM_TO_RA_WALK(
            s, 8, 12, 19) &&
        dm1fd_face_with_test_refill(s, 1);
    if (nativeRecruitedParty) {
        fprintf(stderr, "LEVEL9_DOOR74_RETURN blocker%d tile%02x\n",
            dm1m4_group(s, 8, 13, 19),
            s->world.dungeon->tiles[8].squareData[
                13 * s->world.dungeon->maps[8].height + 19]);
        reachedDoorWestApproach = reachedDoorWestApproach &&
            dm1fd_walk_with_native_route_combat(s, fb, 8, 14, 19);
    } else
    for (int move = 0; reachedDoorWestApproach &&
         move < 2; ++move) {
        for (int wait = 0; wait < 64 &&
             (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
              s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
             ++wait)
            GEM_TO_RA_REQUIRE(dm1fd_test_refill_idle_tick(s),
                "native movement cooldown expires before returning through Door74");
        uint32_t crossingTick = s->world.gameTick;
        int crossingInput = M11_GameView_HandleInput(s, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
            s->world.gameTick == crossingTick + 1u;
        reachedDoorWestApproach = crossingInput &&
            s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 13 + move &&
            s->world.party.mapY == 19;
        refill_party_for_test(s);
    }
    GEM_TO_RA_REQUIRE(reachedDoorWestApproach &&
            GEM_TO_RA_WALK(
                s, 8, 15, 17) &&
            dm1fd_face_with_test_refill(s, 3),
        "ordinary movement reaches the adjacent original Level 10 exit stair after taking the RA Key");
    uint32_t level9ExitTick = s->world.gameTick;
    int level9ExitInput = nativeRecruitedParty ?
        dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5) :
        (M11_GameView_HandleInput(s, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
         s->world.gameTick == level9ExitTick + 1u);
    GEM_TO_RA_REQUIRE(level9ExitInput &&
            s->world.party.mapIndex == 9 &&
            s->world.party.mapX == 16 &&
            s->world.party.mapY == 12 &&
            s->world.party.direction == 3 &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                s) & 0x3fffu) ==
                (raKey & 0x3fffu),
        "ordinary stair input leaves Level 9 for Level 10 carrying the unique RA Key");
    *outRaKey = raKey;
#undef GEM_TO_RA_WALK
#undef GEM_TO_RA_REQUIRE
#undef GEM_TO_RA_KILL_FIREBALL
    return 1;
}

#endif
