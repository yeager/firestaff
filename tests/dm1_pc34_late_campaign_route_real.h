/* Live-state PC34 late campaign route. Callers preserve the actual party,
 * inventory and entry travel; controlled starting setup remains in the caller. `level9RaKey` is the actual Thing handle discovered from the
 * map8 (11,16) chain/icon 190; it is not guessed from an item ID.
 */
#ifndef DM1_PC34_LATE_CAMPAIGN_ROUTE_REAL_H
#define DM1_PC34_LATE_CAMPAIGN_ROUTE_REAL_H

typedef struct Dm1Pc34LateRouteEvidence {
    int level10_key_b;
    int level10_east_plate;
    int level10_zoooom;
    int level11_clockwise;
    int level11_extra_skeleton_key;
    int level11_cross_key;
    int level11_cross_key_west;
    int level11_main_exit;
    int level11_ruby_key;
    int level12_topaz_switch;
    int topaz_key;
    int topaz_lock;
    int emerald_key;
    int level12_ra_key;
    int level12_green_button;
    int level12_pit_cycle;
    int master_key;
    int level13_entry;
} Dm1Pc34LateRouteEvidence;

#define DM1_LATE_REQUIRE(s, condition, message) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL %s tick%u hp%u\n", (message), \
                    (s)->world.gameTick, (s)->world.party.champions[0].hp.current); \
            goto dm1_late_route_fail; \
        } \
    } while (0)

static int dm1late_square_state_event_count(
    const M11_GameViewState *s, int map, int x, int y, int effect,
    uint32_t fireAtTick)
{
    int count = 0;
    if (!s) return -1;
    /* The menu-started game keeps its events in fixed slots with gaps. */
    int native = F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
    int slots = native ? s->world.timeline.capacity : s->world.timeline.count;
    for (int i = 0; i < slots; ++i) {
        const struct TimelineEvent_Compat *event = &s->world.timeline.events[i];
        if (native && s->world.timeline.nativePool.events[i].type == DM1_EVENT_NONE)
            continue;
        if (event->kind == TIMELINE_EVENT_SQUARE_STATE &&
            event->mapIndex == map && event->mapX == x && event->mapY == y &&
            event->aux1 == effect && event->fireAtTick == fireAtTick)
            ++count;
    }
    return count;
}

static int dm1_pc34_share_carried_load_real(
    M11_GameViewState *s, unsigned char *fb, const char *stage)
{
    if (!s || !fb || !stage) return 0;
    /* CHAMPION.C F0310:1180-1215 adds a movement tick above 5/8
     * maximum load. Share actual carried objects before the timed pads;
     * inventory input preserves both item identities and total load. */
    for (int pass = 0; pass < 3; ++pass)
        for (int source = 0; source < s->world.party.championCount; ++source)
            for (int slot = 0;
                 slot < CHAMPION_SLOT_COUNT &&
                 (unsigned)s->world.party.champions[source].load * 8u >
                     (unsigned)s->world.party.champions[source].maxLoad * 5u; ++slot) {
                int backpack = slot >= CHAMPION_SLOT_BACKPACK_1 &&
                    slot <= CHAMPION_SLOT_BACKPACK_17 &&
                    slot != CHAMPION_SLOT_HAND_LEFT && slot != CHAMPION_SLOT_HAND_RIGHT;
                if (slot == CHAMPION_SLOT_ACTION_HAND || slot == CHAMPION_SLOT_FEET ||
                    (pass == 0 ? !backpack : pass == 1 ?
                        (backpack || slot == CHAMPION_SLOT_HAND_LEFT) :
                        slot != CHAMPION_SLOT_HAND_LEFT)) continue;
                unsigned short item = s->world.party.champions[source].inventory[slot];
                if (item == THING_NONE || item == THING_ENDOFLIST) continue;
                int itemWeight = 0;
                DM1_LATE_REQUIRE(s, dm1_v1_dungeon_get_object_weight_f0140_pc34(
                        s->world.things, item, &itemWeight) && itemWeight >= 0,
                    "the genuine item's source F0140 weight is available before sharing");
                int recipient = -1, destination = -1;
                for (int hero = 0; hero < s->world.party.championCount; ++hero) {
                    if (hero == source || !s->world.party.champions[hero].hp.current ||
                        ((unsigned)s->world.party.champions[hero].load + (unsigned)itemWeight) * 8u >
                            (unsigned)s->world.party.champions[hero].maxLoad * 5u) continue;
                    for (int candidate = CHAMPION_SLOT_BACKPACK_1;
                         candidate <= CHAMPION_SLOT_BACKPACK_17; ++candidate)
                        if (candidate != CHAMPION_SLOT_HAND_LEFT && candidate != CHAMPION_SLOT_HAND_RIGHT &&
                            s->world.party.champions[hero].inventory[candidate] == THING_NONE) {
                            recipient = hero;
                            destination = candidate;
                            break;
                        }
                    if (recipient >= 0) break;
                }
                if (recipient < 0) continue;
                unsigned totalLoad = s->world.party.champions[source].load +
                    s->world.party.champions[recipient].load;
                DM1_LATE_REQUIRE(s, dm1cavern_owners(s, item) == 1 &&
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                        dm1heal_open_inventory(s, fb, source) && dm1heal_click_slot(s, fb, slot) &&
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == item &&
                        dm1heal_open_inventory(s, fb, recipient) && dm1heal_click_slot(s, fb, destination) &&
                        dm1heal_close_inventory(s, fb, recipient) &&
                        s->world.party.champions[source].inventory[slot] == THING_NONE &&
                        s->world.party.champions[recipient].inventory[destination] == item &&
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                        dm1cavern_owners(s, item) == 1 &&
                        s->world.party.champions[source].load +
                            s->world.party.champions[recipient].load == totalLoad,
                    "ordinary inventory input shares genuine carried weight before a timed crossing");
                fprintf(stderr, "NATURAL_%s_SHARE thing%04x hero%d->%d load%u/%u\n",
                    stage, item, source, recipient, s->world.party.champions[source].load,
                    s->world.party.champions[recipient].load);
            }
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        fprintf(stderr, "NATURAL_%s_HERO hero%d load%u max%u wounds%04x stamina%d/%d\n",
            stage, hero, s->world.party.champions[hero].load, s->world.party.champions[hero].maxLoad,
            s->world.party.champions[hero].wounds, s->world.party.champions[hero].stamina.current,
            s->world.party.champions[hero].stamina.maximum);
    return 1;
dm1_late_route_fail:
    return 0;
}

/* When all backpacks are full, leave surplus provisions or spare armour
 * on the safe staging square. Keys and the original Axe stay carried. */
static int dm1_pc34_lighten_bridge_load_real(M11_GameViewState *s, unsigned char *fb)
{
    for (int hero = 0; hero < s->world.party.championCount; ++hero) {
        struct ChampionState_Compat *c = &s->world.party.champions[hero];
        for (int attempt = 0; attempt < CHAMPION_SLOT_COUNT &&
             (unsigned)c->load * 8u > (unsigned)c->maxLoad * 5u; ++attempt) {
            int bestSlot = -1, bestWeight = 0;
            unsigned short item = THING_NONE;
            for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot) {
                unsigned short candidate = c->inventory[slot];
                if (slot == CHAMPION_SLOT_HAND_LEFT || slot == CHAMPION_SLOT_HAND_RIGHT ||
                    candidate == THING_NONE || candidate == THING_ENDOFLIST ||
                    (candidate & 0x3fffu) == 0x141eu ||
                    (THING_GET_TYPE(candidate) != THING_TYPE_POTION &&
                     THING_GET_TYPE(candidate) != THING_TYPE_ARMOUR &&
                     THING_GET_TYPE(candidate) != THING_TYPE_WEAPON)) continue;
                int weight = 0;
                if (dm1_v1_dungeon_get_object_weight_f0140_pc34(s->world.things, candidate, &weight) &&
                    weight > bestWeight) {
                    bestSlot = slot;
                    bestWeight = weight;
                    item = candidate;
                }
            }
            if (bestSlot < 0) return 0;
            DM1_LATE_REQUIRE(s, dm1cavern_owners(s, item) == 1 &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                    dm1heal_open_inventory(s, fb, hero) && dm1heal_click_slot(s, fb, bestSlot) &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == item &&
                    dm1heal_close_inventory(s, fb, hero) &&
                    M11_GameView_HandleInput(s, M12_MENU_INPUT_DROP_ITEM) != M11_GAME_INPUT_IGNORED &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                    chain_has(s, 11, 17, 12, item) && dm1cavern_owners(s, item) == 1,
                "ordinary floor input leaves a surplus item on the safe bridge staging square");
            fprintf(stderr, "BRIDGE_DROP hero%d item%04x weight%d load%u/%u\n",
                hero, item, bestWeight, c->load, c->maxLoad);
        }
        if ((unsigned)c->load * 8u > (unsigned)c->maxLoad * 5u) return 0;
    }
    return 1;
dm1_late_route_fail:
    return 0;
}

/* Opt-in Level 11 Ruby Key detour. Keep this helper separate from the
 * default campaign until its native run is recorded. Route references:
 * http://greatstone.free.fr/dm/d_mapfile.html and
 * http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/
 * (HTTP). ReDMCSB MOVESENS.C: F0275 C002 at 1405-07; F0276 C002 object
 * handling at 1763-85; F0272 once-only/event dispatch at 1191-1206; F0267
 * chained teleporter handling at 469-492. */
static int dm1_pc34_level11_ruby_key_detour_real(
    M11_GameViewState *s, unsigned char *fb)
{
    if (!s || !fb || s->world.party.mapIndex != 10 ||
        key_owner_count(s, 0x28a5) != 1 ||
        key_owner_count(s, 0x2912) != 1 ||
        key_owner_count(s, 0x28a7) != 1 ||
        dm1fd_inventory_has_thing(s, 0x28a7) ||
        !chain_has(s, 10, 22, 19, 0x28a7))
        return 0;

    unsigned char *lockTarget = &s->world.dungeon->tiles[10].squareData[
        19 * s->world.dungeon->maps[10].height + 25];
    unsigned char *eyeTarget = &s->world.dungeon->tiles[10].squareData[
        21 * s->world.dungeon->maps[10].height + 23];
    static const int corridorDoors[2][5] = {
        {138, 16, 28, 15, 28}, {121, 20, 27, 20, 28}
    };
    for (int doorStep = 0; doorStep < 2; ++doorStep) {
        const int *routeDoor = corridorDoors[doorStep];
        unsigned char *tile = &s->world.dungeon->tiles[10].squareData[
            routeDoor[1] * s->world.dungeon->maps[10].height + routeDoor[2]];
        DM1_LATE_REQUIRE(s,
            dm1fd_walk_with_native_route_combat(s, fb, 10, routeDoor[3], routeDoor[4]) &&
            dm1fd_face_with_test_refill(s, doorStep == 0 ? 1 : 0) &&
            s->world.things->doors[routeDoor[0]].button == 1 && (*tile & 7u) == 4u &&
            click(s, 167, 81),
            "ordinary rendered button input opens the original Ruby corridor door");
        for (int wait = 0; wait < 64 && (*tile & 7u); ++wait)
            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                "native animation opens the Ruby corridor door");
        DM1_LATE_REQUIRE(s, (*tile & 7u) == 0,
            "the original corridor door is fully open before traversal");
    }
    DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 10, 20, 24),
        "native campaign movement reaches the east face of original Skeleton lock268");

    int keyHero = -1, keySlot = -1;
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        for (int slot = CHAMPION_SLOT_BACKPACK_1;
             slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
            if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x28a5) {
                keyHero = hero;
                keySlot = slot;
            }
    int zoneX = 0, zoneY = 0, zoneW = 0, zoneH = 0;
    DM1_LATE_REQUIRE(s, keyHero >= 0 && keySlot >= 0 &&
            dm1heal_open_inventory(s, fb, keyHero) &&
            dm1heal_click_slot(s, fb, keySlot) &&
            dm1heal_close_inventory(s, fb, keyHero) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x28a5 &&
            dm1fd_face_with_test_refill(s, 3),
        "ordinary inventory input readies the carried Skeleton Key");
    M11_GameView_Draw(s, fb, 320, 200);
    DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s,
                &zoneX, &zoneY, &zoneW, &zoneH) &&
            click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
        "ordinary rendered keyhole input uses the carried Skeleton Key");
    for (int wait = 0; wait < 16 && !(*lockTarget & 4u); ++wait)
        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
            "native C004 sensor268 opens its original fake-wall target");
    DM1_LATE_REQUIRE(s, (*lockTarget & 4u) && key_owner_count(s, 0x28a5) == 0 &&
            key_owner_count(s, 0x2912) == 1,
        "the real Skeleton Key is consumed by lock268 while Magnifier remains carried");

    DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 10, 20, 24),
        "ordinary movement reaches the Eye144 approach after the Skeleton wall opens");
    int magHero = -1, magSlot = -1;
    for (int hero = 0; hero < s->world.party.championCount; ++hero)
        for (int slot = CHAMPION_SLOT_BACKPACK_1;
             slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
            if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2912) {
                magHero = hero;
                magSlot = slot;
            }
    DM1_LATE_REQUIRE(s, magHero >= 0 && magSlot >= 0 &&
            dm1heal_open_inventory(s, fb, magHero) &&
            dm1heal_click_slot(s, fb, magSlot) &&
            dm1heal_close_inventory(s, fb, magHero) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2912 &&
            dm1fd_face_with_test_refill(s, 1),
        "ordinary inventory input readies the authentic Magnifier");
    M11_GameView_Draw(s, fb, 320, 200);
    DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s,
                &zoneX, &zoneY, &zoneW, &zoneH) &&
            click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
        "the authentic Magnifier activates Eye144 from its west-face approach");
    for (int wait = 0; wait < 16 && !(*eyeTarget & 4u); ++wait)
        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
            "native Eye144 opens its fake-wall passage");
    DM1_LATE_REQUIRE(s, (*eyeTarget & 4u) && key_owner_count(s, 0x2912) == 1 &&
            dm1gem_store(s, fb) &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE,
        "ordinary inventory input stows the Magnifier before the Ruby alcove pickup");
    int rubyApproach = dm1fd_walk_with_native_route_combat(s, fb, 10, 21, 23);
    int rubyFacing = rubyApproach && dm1fd_face_with_test_refill(s, 1);
    int rubyEntry = rubyFacing && dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP);
    fprintf(stderr, "LEVEL11_RUBY entry approached%d faced%d input%d pose%d:%d,%d,d%d pads%02x/%02x/%02x/%02x\n",
        rubyApproach, rubyFacing, rubyEntry, s->world.party.mapIndex,
        s->world.party.mapX, s->world.party.mapY, s->world.party.direction,
        s->world.dungeon->tiles[10].squareData[22 * s->world.dungeon->maps[10].height + 23],
        s->world.dungeon->tiles[10].squareData[22 * s->world.dungeon->maps[10].height + 22],
        s->world.dungeon->tiles[10].squareData[22 * s->world.dungeon->maps[10].height + 21],
        s->world.dungeon->tiles[10].squareData[22 * s->world.dungeon->maps[10].height + 20]);
    for (int wait = 0; rubyEntry && wait < 16 && !pose(s, 10, 22, 20, 0); ++wait) {
        DM1_LATE_REQUIRE(s, s->world.party.mapIndex == 10 &&
                s->world.party.mapX == 22 && s->world.party.mapY >= 20 &&
                s->world.party.mapY <= 23 && dm1fd_test_refill_idle_tick(s),
            "native delayed floor-pad HOLD events advance the original Ruby approach chain");
        fprintf(stderr, "LEVEL11_RUBY approach tick%u pose%d:%d,%d,d%d\n",
            s->world.gameTick, s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction);
    }
    DM1_LATE_REQUIRE(s, rubyEntry && pose(s, 10, 22, 20, 0),
        "ordinary entry and delayed native floor-pad events reach the Ruby alcove");

    DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(s, 0) &&
            chain_has(s, 10, 22, 19, 0x28a7),
        "the original Ruby Key handle is present in its wall alcove before pickup");
    M11_Dm1FloorItemHostPresentationReceipt rubyReceipt;
    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&rubyReceipt);
    DM1_LATE_REQUIRE(s, rubyReceipt.valid && !rubyReceipt.floorItemLane &&
            rubyReceipt.destinationPixelsChanged && rubyReceipt.destinationW > 0 &&
            rubyReceipt.destinationH > 0 && dm1heal_click(s, fb,
                rubyReceipt.destinationX + rubyReceipt.destinationW / 2,
                rubyReceipt.destinationY + rubyReceipt.destinationH / 2) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x28a7 &&
            !chain_has(s, 10, 22, 19, 0x28a7) && key_owner_count(s, 0x28a7) == 1 &&
            s->world.things->sensors[647].sensorType == 0,
        "rendered alcove pickup retrieves Ruby and retires its once-only removal sensor");
    unsigned char *rubyReturnPad = &s->world.dungeon->tiles[10].squareData[
        22 * s->world.dungeon->maps[10].height + 20];
    for (int wait = 0; wait < 16 && !pose(s, 10, 20, 23, 2); ++wait) {
        DM1_LATE_REQUIRE(s, s->world.party.mapIndex == 10 &&
                s->world.party.mapX >= 20 && s->world.party.mapX <= 22 &&
                s->world.party.mapY >= 20 && s->world.party.mapY <= 23 &&
                dm1fd_test_refill_idle_tick(s),
            "native Ruby removal and delayed floor-pad events advance the return chain");
        fprintf(stderr, "LEVEL11_RUBY return tick%u pose%d:%d,%d,d%d\n",
            s->world.gameTick, s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction);
    }
    DM1_LATE_REQUIRE(s, s->world.things->sensors[647].sensorType == 0 &&
            pose(s, 10, 20, 23, 2) &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x28a7 &&
            key_owner_count(s, 0x28a7) == 1 &&
            dm1gem_store(s, fb) && dm1fd_inventory_has_thing(s, 0x28a7) &&
            key_owner_count(s, 0x2912) == 1,
        "native TP142 opening automatically returns the party with the original Ruby Key");
    fprintf(stderr, "LEVEL11_RUBY endpoint pose%d:%d,%d,d%d RubyOwners%d MagnifierOwners%d TP142sensor%d pad%02x\n",
        s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
        s->world.party.direction, key_owner_count(s, 0x28a7),
        key_owner_count(s, 0x2912), s->world.things->sensors[647].sensorType,
        *rubyReturnPad);
    puts("PASS native Level 11 Skeleton lock, Eye, Ruby alcove pickup and TP142 return");
    return 1;
dm1_late_route_fail:
    return 0;
}

static int dm1_pc34_late_snake_real(
    M11_GameViewState *s, unsigned char *fb, unsigned short level9RaKey)
{
    if (!s || s->world.party.mapIndex != 9 || s->world.party.mapX != 16 ||
        s->world.party.mapY != 12 || s->world.party.direction != 3 ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            (level9RaKey & 0x3fffu) || key_owner_count(s, level9RaKey) != 1)
        return 0;
    const int nativeRecruitedParty =
        getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") != NULL ||
        getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") != NULL ||
        getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") != NULL;
    unsigned short shieldFloorBefore[1024];
    unsigned char armourCarriedBefore[1024] = {0};
    memset(shieldFloorBefore, 0xff, sizeof(shieldFloorBefore));
    if (nativeRecruitedParty) {
        DM1_LATE_REQUIRE(s, s->world.things->armourCount <= 1024,
            "the original armour pool fits canonical Thing indices");
        for (int i = 0; i < s->world.things->armourCount; ++i) {
            unsigned short thing = (unsigned short)(0x1800u | (unsigned)i);
            int x = -1, y = -1;
            armourCarriedBefore[i] = (unsigned char)dm1fd_inventory_has_thing(s, thing);
            shieldFloorBefore[i] = 0xffffu;
            if (s->world.things->armours[i].type == 30 &&
                find_floor_thing(s, 9, thing, &x, &y))
                shieldFloorBefore[i] = (unsigned short)((x << 8) | y);
        }
    }
    int firstSnakeWest;
    if (dm1fd_live_route_play() &&
        dm1m4_group(s, 9, 15, 12) >= 0) {
        /* The longer Arena history can bring the original Skeleton to the
         * entry stair. Snapshot drop ownership above before fighting it;
         * keep its genuine death/drop and every later Snake guard live. */
        fprintf(stderr, "ARENA_CONTINUATION Snake entry blocker%d\n",
            dm1m4_group(s, 9, 15, 12));
        firstSnakeWest = dm1fd_walk_with_native_route_combat(s, fb, 9, 15, 12) &&
            dm1fd_face_with_test_refill(s, 3);
    } else if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") &&
               dm1m4_group(s, 9, 15, 12) >= 0) {
        firstSnakeWest = dm1fd_walk_with_native_route_combat(s, fb, 9, 15, 12) &&
            dm1fd_face_with_test_refill(s, 3);
    } else {
        firstSnakeWest = dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP);
    }
    if (!firstSnakeWest || s->world.party.mapX != 15 ||
        s->world.party.mapY != 12 ||
        s->world.party.mapIndex != 9) {
        fprintf(stderr,
            "LEVEL10_SNAKE first west result%d pose%d:%d,%d,d%d partyDead%d/%d hp%u tile15,12=%02x groupAt:",
            firstSnakeWest,
            s->world.party.mapIndex,
            s->world.party.mapX,
            s->world.party.mapY,
            s->world.party.direction,
            s->partyDead,
            s->world.partyDead,
            s->world.party.champions[0].hp.current,
            s->world.dungeon->tiles[9].squareData[
                15 * s->world.dungeon->maps[9].height + 12]);
        for (int gi = 0;
             gi < s->world.things->groupCount; ++gi) {
            int gx = -1, gy = -1;
            if (locate_group(s, gi, &gx, &gy, NULL) == 9 &&
                gx == 15 && gy == 12)
                fprintf(stderr, " group%d hp%u", gi,
                    s->world.things->groups[gi].health[0]);
        }
        fputc('\n', stderr);
    }
    DM1_LATE_REQUIRE(s, firstSnakeWest &&
            pose(s, 9, 15, 12, 3),
        "ordinary movement steps west from the main Level 10 stair");
    int reachedSnakeAnchor = dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
        pose(s, 9, 14, 12, 3);
    if (!reachedSnakeAnchor && nativeRecruitedParty) {
        fprintf(stderr, "SNAKE_ANCHOR native blocker%d at14,12 tick%u\n",
            dm1m4_group(s, 9, 14, 12), s->world.gameTick);
        reachedSnakeAnchor = dm1fd_walk_with_native_route_combat(s, fb, 9, 14, 12) &&
            dm1fd_face_with_test_refill(s, 3);
    }
    DM1_LATE_REQUIRE(s, reachedSnakeAnchor && pose(s, 9, 14, 12, 3),
        "native movement and combat reach Snake anchor A after the pre-combat shield census");
    DM1_LATE_REQUIRE(s, dm1fd_input_with_test_refill(s,
                M12_MENU_INPUT_TURN_RIGHT) &&
            s->world.party.direction == 0,
        "ordinary turn faces the north-facing Snake inscription");
    DM1_LATE_REQUIRE(s, dm1fd_input_with_test_refill(s,
                M12_MENU_INPUT_TURN_LEFT) &&
            s->world.party.direction == 3 &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                s) & 0x3fffu) ==
                (level9RaKey & 0x3fffu),
        "ordinary turn enters the west Snake passage retaining the RA Key");
    static const struct {
        M12_MenuInput control;
        int x, y, direction;
    } level10SnakeRoute[] = {
        {M12_MENU_INPUT_UP, 13, 12, 3},
        {M12_MENU_INPUT_TURN_LEFT, 13, 12, 2},
        {M12_MENU_INPUT_UP, 13, 13, 2},
        {M12_MENU_INPUT_UP, 13, 14, 2},
        {M12_MENU_INPUT_UP, 13, 15, 2},
        {M12_MENU_INPUT_TURN_RIGHT, 13, 15, 3},
        {M12_MENU_INPUT_UP, 12, 15, 3},
        {M12_MENU_INPUT_UP, 11, 15, 3},
        {M12_MENU_INPUT_TURN_RIGHT, 11, 15, 0},
        {M12_MENU_INPUT_UP, 11, 14, 0},
        {M12_MENU_INPUT_UP, 11, 13, 0},
        {M12_MENU_INPUT_UP, 11, 12, 0},
        {M12_MENU_INPUT_UP, 11, 11, 0},
        {M12_MENU_INPUT_UP, 11, 10, 0},
        {M12_MENU_INPUT_TURN_LEFT, 11, 10, 3},
        {M12_MENU_INPUT_UP, 10, 10, 3},
        {M12_MENU_INPUT_UP, 9, 10, 3},
        {M12_MENU_INPUT_TURN_LEFT, 9, 10, 2},
        {M12_MENU_INPUT_UP, 9, 11, 2},
        {M12_MENU_INPUT_UP, 9, 12, 2},
        {M12_MENU_INPUT_UP, 9, 13, 2},
        {M12_MENU_INPUT_UP, 9, 14, 2},
        {M12_MENU_INPUT_UP, 9, 15, 2},
        {M12_MENU_INPUT_TURN_RIGHT, 9, 15, 3},
        {M12_MENU_INPUT_UP, 8, 15, 3},
        {M12_MENU_INPUT_UP, 7, 15, 3},
        {M12_MENU_INPUT_TURN_RIGHT, 7, 15, 0},
        {M12_MENU_INPUT_UP, 7, 14, 0},
        {M12_MENU_INPUT_UP, 7, 13, 0},
        {M12_MENU_INPUT_UP, 7, 12, 0},
        {M12_MENU_INPUT_TURN_LEFT, 7, 12, 3},
        {M12_MENU_INPUT_UP, 6, 12, 3},
        {M12_MENU_INPUT_UP, 5, 12, 3},
        {M12_MENU_INPUT_TURN_RIGHT, 5, 12, 0},
        {M12_MENU_INPUT_UP, 5, 11, 0},
        {M12_MENU_INPUT_TURN_LEFT, 5, 11, 3},
        {M12_MENU_INPUT_UP, 4, 11, 3}
    };
    for (size_t step = 0;
         step < sizeof(level10SnakeRoute) /
             sizeof(level10SnakeRoute[0]); ++step) {
        if (step == 6 && nativeRecruitedParty &&
            s->world.things->groups[126].health[0]) {
            for (int encounter = 0; encounter < 16 &&
                 s->world.things->groups[126].health[0]; ++encounter) {
                int sx = -1, sy = -1;
                int skeletonMap = locate_group(s, 126, &sx, &sy, NULL);
                const struct DungeonGroup_Compat *skeleton = &s->world.things->groups[126];
                const unsigned char *skeletonRaw = s->world.things->rawThingData[THING_TYPE_GROUP] +
                    126 * s_thingDataByteCount[THING_TYPE_GROUP];
                fprintf(stderr, "LEVEL10_SKELETON_OWNER map%d at%d,%d type%d count%d HP%u next%04x slot%04x rawNext%04x rawHP%u\n",
                    skeletonMap, sx, sy, skeleton->creatureType, skeleton->count,
                    skeleton->health[0], skeleton->next, skeleton->slot,
                    dm1topaz_word(skeletonRaw), dm1topaz_word(skeletonRaw + 6));
                if (skeletonMap < 0) {
                    int deferred = 0;
                    for (int e = 0; e < s->world.timeline.count; ++e) {
                        const struct TimelineEvent_Compat *event = &s->world.timeline.events[e];
                        if ((event->kind == TIMELINE_EVENT_MOVE_GROUP_SILENT ||
                             event->kind == TIMELINE_EVENT_MOVE_GROUP_AUDIBLE) && event->aux0 == 126)
                            ++deferred;
                    }
                    DM1_LATE_REQUIRE(s, deferred == 1 &&
                            dm1fd_walk_with_native_route_combat(s, fb, 9, 13, 15),
                        "ordinary retreat vacates a deferred group arrival while its unique native C60/C61 owner remains live");
                    for (int wait = 0; wait < 32; ++wait)
                        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                            "native C60/C61 retries can insert the deferred Skeleton after the party retreats");
                    continue;
                }
                DM1_LATE_REQUIRE(s, skeletonMap == 9,
                    "the wandering original Snake Skeleton retains its physical map owner");
                fprintf(stderr, "LEVEL10_SNAKE_PURSUIT group126 at%d,%d HP%u\n",
                    sx, sy, s->world.things->groups[126].health[0]);
                DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 9, sx, sy),
                    "ordinary movement and native route combat follow the Skeleton's current square");
            }
            DM1_LATE_REQUIRE(s, !s->world.things->groups[126].health[0] &&
                    locate_group(s, 126, NULL, NULL, NULL) != 9 &&
                    dm1fd_walk_with_native_route_combat(s, fb, 9, 13, 15) &&
                    dm1fd_face_with_test_refill(s, 3),
                "native pursuit defeats the original Skeleton before returning to the Snake waypoint");
        }
        if (step == 6 &&
            s->world.things->groups[126].health[0] &&
            locate_group(s, 126,
                NULL, NULL, NULL) == 9) {
            int skeletonX = -1, skeletonY = -1;
            DM1_LATE_REQUIRE(s, locate_group(s, 126,
                        &skeletonX, &skeletonY, NULL) == 9 &&
                    abs(skeletonX - s->world.party.mapX) +
                        abs(skeletonY - s->world.party.mapY) == 1,
                "the original live Skeleton blocks the next Snake corridor step at native melee range");
            for (int shot = 0; shot < 16 &&
                 s->world.things->groups[126].health[0]; ++shot) {
                unsigned beforeShot =
                    s->world.things->groups[126].health[0];
                for (int wait = 0; wait < 256 &&
                     (s->actionDisabledTicks[0] ||
                      s->dm1V1MovementPipeline.projectileDisabledMovementTicks);
                     ++wait)
                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                        "native Skeleton fight cooldown and AI advance between spell shots");
                refill_party_for_test(s);
                M11_GameView_Draw(s, fb, 320, 200);
                DM1_LATE_REQUIRE(s, dm1stairs_fireball(s, fb, 0),
                    "source-validated Lo Ful Ir targets the live Snake Skeleton");
                for (int tick = 0; tick < 8 &&
                     s->world.things->groups[126].health[0] == beforeShot;
                     ++tick)
                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                        "native Fireball flight and Skeleton AI continue under test-only HP/mana refill");
                fprintf(stderr,
                    "LEVEL10_SNAKE Skeleton shot%d HP%u->%u\n",
                    shot + 1, beforeShot,
                    s->world.things->groups[126].health[0]);
            }
            DM1_LATE_REQUIRE(s, s->world.things->groups[126].health[0] == 0 &&
                    locate_group(s, 126,
                        NULL, NULL, NULL) < 0,
                "bounded native Lo Ful Ir sequence defeats the original Snake Skeleton");
        }
        int moved = dm1fd_input_with_test_refill(s,
            level10SnakeRoute[step].control);
        int atWaypoint = moved && pose(s, 9,
            level10SnakeRoute[step].x,
            level10SnakeRoute[step].y,
            level10SnakeRoute[step].direction);
        if (!atWaypoint && nativeRecruitedParty)
            atWaypoint = dm1fd_walk_with_native_route_combat(s, fb, 9,
                level10SnakeRoute[step].x, level10SnakeRoute[step].y) &&
                dm1fd_face_with_test_refill(s, level10SnakeRoute[step].direction);
        if (!atWaypoint) {
            fprintf(stderr,
                "LEVEL10_SNAKE blocked step%zu control%d moved%d expected%d,%d,d%d actual%d:%d,%d,d%d frontGroups:",
                step,
                (int)level10SnakeRoute[step].control,
                moved,
                level10SnakeRoute[step].x,
                level10SnakeRoute[step].y,
                level10SnakeRoute[step].direction,
                s->world.party.mapIndex,
                s->world.party.mapX,
                s->world.party.mapY,
                s->world.party.direction);
            for (int gi = 0;
                 gi < s->world.things->groupCount; ++gi) {
                int gx = -1, gy = -1;
                if (locate_group(s, gi, &gx, &gy, NULL) == 9 &&
                    abs(gx - s->world.party.mapX) +
                    abs(gy - s->world.party.mapY) <= 2)
                    fprintf(stderr, " group%d@%d,%d/hp%u",
                        gi, gx, gy,
                        s->world.things->groups[gi].health[0]);
            }
            fputc('\n', stderr);
        }
        DM1_LATE_REQUIRE(s, atWaypoint,
            "ordinary M11 input follows the DMWeb Snake corridor waypoint with original Level 10 groups active");
    }
    int shieldX = -1, shieldY = -1;
    unsigned short woodenShield = 0x1879u;
    if (nativeRecruitedParty) {
        /* DUNGEON.C G0245:518-520 mandates Armour subtype30 per Skeleton.
         * GROUP.C F0186:610-630 obtains its record through F0166; the Thing
         * index therefore depends on earlier allocation/reclamation history. */
        int newShields = 0;
        DM1_LATE_REQUIRE(s, s->world.things->armourCount <= 1024,
            "the final armour census fits canonical Thing indices");
        woodenShield = THING_NONE;
        for (int i = 0; i < s->world.things->armourCount; ++i) {
            unsigned short thing = (unsigned short)(0x1800u | (unsigned)i);
            int x = -1, y = -1;
            const unsigned char *raw = s->world.things->rawThingData[THING_TYPE_ARMOUR] + i * 4;
            if (s->world.things->armours[i].type != 30 || armourCarriedBefore[i] ||
                !find_floor_thing(s, 9, thing, &x, &y) ||
                shieldFloorBefore[i] == (unsigned short)((x << 8) | y)) continue;
            DM1_LATE_REQUIRE(s, key_owner_count(s, thing) == 1 &&
                    dm1topaz_word(raw) == s->world.things->armours[i].next &&
                    (dm1topaz_word(raw + 2) & 0x7fu) == 30 &&
                    M11_GameView_GetObjectIconIndexForThing(s, thing) == 108,
                "the native Skeleton drop has one matching raw/typed Wooden Shield floor owner");
            woodenShield = thing;
            ++newShields;
            fprintf(stderr, "NATURAL_SNAKE shield%04x at%d,%d owners%d\n",
                thing, x, y, key_owner_count(s, thing));
        }
        fprintf(stderr, "NATURAL_SNAKE endpoint hand%04x RAowners%d SkeletonHP%u map%d newShields%d fixed1879Icon%d\n",
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
            key_owner_count(s, level9RaKey), s->world.things->groups[126].health[0],
            locate_group(s, 126, NULL, NULL, NULL), newShields,
            M11_GameView_GetObjectIconIndexForThing(s, 0x1879));
        DM1_LATE_REQUIRE(s, newShields > 0 && woodenShield != THING_NONE,
            "native Skeleton combat publishes its dynamically allocated mandatory Wooden Shield");
    }
    DM1_LATE_REQUIRE(s, (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                s) & 0x3fffu) ==
                (level9RaKey & 0x3fffu) &&
            key_owner_count(s, level9RaKey) == 1 &&
            s->world.things->groups[126].health[0] == 0 &&
            find_floor_thing(s, 9, woodenShield,
                &shieldX, &shieldY) &&
            key_owner_count(s, woodenShield) == 1 &&
            M11_GameView_GetObjectIconIndexForThing(
                s, woodenShield) == 108 &&
            s->dm1ObjectNames[108] &&
            strcmp(s->dm1ObjectNames[108],
                "WOODEN SHIELD") == 0,
        "Snake corridor combat retains RA Key and the Skeleton's unique original Wooden Shield drop");
    fprintf(stderr,
        "LEVEL10_SNAKE defeated group126; Wooden Shield at%d,%d; RA Key retained\n",
        shieldX, shieldY);
    puts("PASS continuous Level 9 RA Key campaign, Level 10 Snake corridor and Skeleton combat");
    return 1;
dm1_late_route_fail:
    return 0;
}

static int dm1_pc34_late_keyb_to_level13_real(
    M11_GameViewState *s, unsigned char *fb, unsigned short level9RaKey,
    Dm1Pc34LateRouteEvidence *evidence)
{
    if (!s || !fb || !evidence || level9RaKey == THING_NONE || level9RaKey == THING_ENDOFLIST)
        return 0;
#define DM1_LATE_WALK_TO(state, map, x, y) \
    (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") || \
     getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") || \
     getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") \
        ? dm1fd_walk_with_native_route_combat((state), fb, (map), (x), (y)) \
        : dm1fd_walk_to_square_with_test_refill((state), (map), (x), (y)))
    memset(evidence, 0, sizeof(*evidence));
    if (s->world.party.mapIndex != 9 || s->world.party.mapX != 4 ||
        s->world.party.mapY != 11 ||
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) !=
            (level9RaKey & 0x3fffu) || key_owner_count(s, level9RaKey) != 1)
        return 0;
                                                    if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) {
                                                        unsigned short keyB = 0x2851;
                                                        DM1_LATE_REQUIRE(s, (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                    s) & 0x3fffu) ==
                                                                    (level9RaKey & 0x3fffu) &&
                                                                dm1gem_store(s, fb) &&
                                                                dm1fd_inventory_has_thing(s, level9RaKey) &&
                                                                key_owner_count(s, level9RaKey) == 1,
                                                            "ordinary inventory input stows the RA Key before the next floor pickup");
                                                        DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(
                                                                    s, 9, 3, 11),
                                                            "ordinary movement reaches the Key of B floor pile after Snake");
                                                        DM1_LATE_REQUIRE(s, dm1fd_recover_floor_item(
                                                                    s, fb, 9, keyB) &&
                                                                dm1fd_inventory_has_thing(s, keyB) &&
                                                                key_owner_count(s, keyB) == 1,
                                                            "rendered floor pickup and inventory input recover the authentic first Key of B");
                                                        evidence->level10_key_b = 1;
                                                        int keyChampion = -1, keySlot = -1;
                                                        for (int hero = 0; hero < s->world.party.championCount; ++hero)
                                                            for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                                                 slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                                                if ((s->world.party.champions[hero].inventory[slot] &
                                                                     0x3fffu) == keyB) {
                                                                    keyChampion = hero;
                                                                    keySlot = slot;
                                                                }
                                                        DM1_LATE_REQUIRE(s, keyChampion >= 0 && keySlot >= 0 &&
                                                                dm1heal_open_inventory(s, fb, keyChampion) &&
                                                                dm1heal_click_slot(s, fb, keySlot) &&
                                                                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                    s) & 0x3fffu) == keyB &&
                                                                dm1heal_close_inventory(s, fb, keyChampion),
                                                            "ordinary inventory input retrieves Key of B for its matching lock");
                                                        DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(
                                                                    s, 9, 3, 11) &&
                                                                dm1fd_face_with_test_refill(s, 3),
                                                            "ordinary movement returns to the north-branch Key of B lock approach");
                                                        unsigned char *branchDoor = &s->world.dungeon->tiles[9].squareData[
                                                            2 * s->world.dungeon->maps[9].height + 10];
                                                        int zoneX, zoneY, zoneW, zoneH;
                                                        DM1_LATE_REQUIRE(s, (*branchDoor & 7u) == 4u &&
                                                                M11_GameView_GetD1CWallOrnamentZone(
                                                                    s, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                click(s, zoneX + zoneW / 2,
                                                                      33 + zoneY + zoneH / 2),
                                                            "rendered keyhole input uses the authentic Key of B at its branch door");
                                                        for (int tick = 0; tick < 16 && (*branchDoor & 7u); ++tick)
                                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                                "native Key of B door event advances");
                                                        DM1_LATE_REQUIRE(s, (*branchDoor & 7u) == 0 && key_owner_count(s, keyB) == 0,
                                                            "the original Key of B is consumed and its branch door finishes opening");
                                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                            DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 9, 3, 10) &&
                                                                    dm1fd_walk_with_native_route_combat(s, fb, 9, 2, 10) &&
                                                                    dm1fd_face_with_test_refill(s, 3),
                                                                "ordinary movement and native combat enter the opened Wizard Eye branch");
                                                        } else {
                                                            DM1_LATE_REQUIRE(s, (*branchDoor & 7u) == 0 &&
                                                                    key_owner_count(s, keyB) == 0 &&
                                                                    dm1fd_input_with_test_refill(
                                                                        s, M12_MENU_INPUT_TURN_RIGHT) &&
                                                                    pose(s, 9, 3, 11, 0) &&
                                                                    dm1fd_input_with_test_refill(
                                                                        s, M12_MENU_INPUT_UP) &&
                                                                    pose(s, 9, 3, 10, 0) &&
                                                                    dm1fd_input_with_test_refill(
                                                                        s, M12_MENU_INPUT_TURN_LEFT) &&
                                                                    dm1fd_input_with_test_refill(
                                                                        s, M12_MENU_INPUT_UP) &&
                                                                    pose(s, 9, 2, 10, 3),
                                                                "native lock consumes Key of B and ordinary movement enters the Wizard Eye branch");
                                                        }
                                                        int wizardX = -1, wizardY = -1;
                                                        int wizardMap = locate_group(s, 79,
                                                            &wizardX, &wizardY, NULL);
                                                        fprintf(stderr,
                                                            "LEVEL10_KEYB branch entered at2,10; group79 map%d at%d,%d hp%u\n",
                                                            wizardMap, wizardX, wizardY,
                                                            s->world.things->groups[79].health[0]);
                                                        const int wizardApproaches[][2] = {
                                                            {wizardX - 1, wizardY}, {wizardX + 1, wizardY},
                                                            {wizardX, wizardY - 1}, {wizardX, wizardY + 1}
                                                        };
                                                        for (int side = 0; side < 4; ++side)
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB approach%d at%d,%d live%d terrain%d\n",
                                                                side, wizardApproaches[side][0],
                                                                wizardApproaches[side][1],
                                                                dm1fd_plan_square(s, 9,
                                                                    wizardApproaches[side][0],
                                                                    wizardApproaches[side][1], NULL, 0),
                                                                dm1fd_plan_square(s, 9,
                                                                    wizardApproaches[side][0],
                                                                    wizardApproaches[side][1], NULL, 1));
                                                        int wizardApproachPlanned =
                                                            dm1fd_plan_square(s, 9, 2, 7,
                                                                NULL, 0);
                                                        int wizardApproachWalked = (wizardApproachPlanned ||
                                                            getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") ||
                                                            getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
                                                            getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) &&
                                                            DM1_LATE_WALK_TO(
                                                                s, 9, 2, 7);
                                                        int wizardApproachFaced = wizardApproachWalked &&
                                                            dm1fd_face_with_test_refill(s, 1);
                                                        int wizardAlreadyDefeated = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                                                            !s->world.things->groups[79].health[0] &&
                                                            locate_group(s, 79, NULL, NULL, NULL) < 0 &&
                                                            find_floor_thing(s, 9, 0x2853, NULL, NULL);
                                                        if ((getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") ||
                                                             getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") ||
                                                             getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) &&
                                                            !wizardAlreadyDefeated) {
                                                            for (int encounter = 0; encounter < 24 &&
                                                                 s->world.things->groups[79].health[0]; ++encounter) {
                                                                int gx = -1, gy = -1;
                                                                int liveMap = locate_group(s, 79, &gx, &gy, NULL);
                                                                if (liveMap < 0) {
                                                                    int deferred = 0;
                                                                    for (int e = 0; e < s->world.timeline.count; ++e) {
                                                                        const struct TimelineEvent_Compat *event = &s->world.timeline.events[e];
                                                                        deferred += (event->kind == TIMELINE_EVENT_MOVE_GROUP_SILENT ||
                                                                            event->kind == TIMELINE_EVENT_MOVE_GROUP_AUDIBLE) && event->aux0 == 79;
                                                                    }
                                                                    DM1_LATE_REQUIRE(s, deferred == 1 &&
                                                                            DM1_LATE_WALK_TO(s, 9, 2, 10),
                                                                        "ordinary retreat preserves the live Wizard Eye's unique deferred movement owner");
                                                                    for (int wait = 0; wait < 32; ++wait)
                                                                        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                                            "native movement retries restore the deferred Wizard Eye");
                                                                    continue;
                                                                }
                                                                DM1_LATE_REQUIRE(s, liveMap == 9,
                                                                    "the original Wizard Eye remains on its real dungeon floor");
                                                                int adjacent = abs(gx - s->world.party.mapX) +
                                                                    abs(gy - s->world.party.mapY) == 1;
                                                                fprintf(stderr, "NATURAL_KEYB pursue%d group79 at%d,%d HP%u party%d,%d adjacent%d\n",
                                                                    encounter, gx, gy, s->world.things->groups[79].health[0],
                                                                    s->world.party.mapX, s->world.party.mapY, adjacent);
                                                                if (adjacent) {
                                                                    int defeated = getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") ?
                                                                        dm1fd_strike_and_step(s, fb, 9, 79) :
                                                                        dm1fd_kill_group_with_native_spell(s, fb, 9, 79, 1);
                                                                    if (!defeated && s->world.things->groups[79].health[0])
                                                                        (void)dm1fd_kill_group_with_native_melee(s, fb, 9, 79);
                                                                } else {
                                                                    static const int dx[4] = {-1, 1, 0, 0};
                                                                    static const int dy[4] = {0, 0, -1, 1};
                                                                    int reachedApproach = 0;
                                                                    for (int side = 0; side < 4 && !reachedApproach; ++side) {
                                                                        int x = gx + dx[side], y = gy + dy[side];
                                                                        if (dm1fd_plan_square(s, 9, x, y, NULL, 1))
                                                                            reachedApproach = DM1_LATE_WALK_TO(s, 9, x, y);
                                                                    }
                                                                    if (!reachedApproach)
                                                                        for (int wait = 0; wait < 8; ++wait)
                                                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                                                "native AI time allows a blocked Wizard Eye approach to change");
                                                                }
                                                            }
                                                            wizardAlreadyDefeated = !s->world.things->groups[79].health[0] &&
                                                                locate_group(s, 79, NULL, NULL, NULL) < 0 &&
                                                                find_floor_thing(s, 9, 0x2853, NULL, NULL);
                                                        }
                                                        int wizardPursued = wizardAlreadyDefeated || wizardApproachFaced ||
                                                            dm1fd_pursue_group_with_test_refill(
                                                                s, 9, 79);
                                                        if (!wizardPursued &&
                                                            s->world.party.mapIndex == 9) {
                                                            for (int tick = 0; tick < 96 &&
                                                                 !wizardPursued; ++tick) {
                                                                if (!dm1fd_test_refill_idle_tick(s)) break;
                                                                int gx = -1, gy = -1;
                                                                if (locate_group(s, 79,
                                                                        &gx, &gy, NULL) != 9) break;
                                                                if (abs(gx - s->world.party.mapX) +
                                                                    abs(gy - s->world.party.mapY) == 1) {
                                                                    wizardPursued = 1;
                                                                    fprintf(stderr,
                                                                        "LEVEL10_KEYB Wizard Eye closed to melee at tick%u party%d,%d group%d,%d\n",
                                                                        s->world.gameTick,
                                                                        s->world.party.mapX,
                                                                        s->world.party.mapY, gx, gy);
                                                                }
                                                            }
                                                        }
                                                        if (!wizardApproachFaced)
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB combat approach planned%d walked%d faced%d pursued%d pose%d:%d,%d,d%d group79=%d@%d,%d\n",
                                                                wizardApproachPlanned, wizardApproachWalked,
                                                                wizardApproachFaced, wizardPursued,
                                                                s->world.party.mapIndex,
                                                                s->world.party.mapX, s->world.party.mapY,
                                                                s->world.party.direction,
                                                                locate_group(s, 79, &wizardX,
                                                                    &wizardY, NULL), wizardX, wizardY);
                                                        DM1_LATE_REQUIRE(s, wizardPursued,
                                                            "the requested second Key of B route reaches its original live Wizard Eye");
                                                        if (wizardPursued) {
                                                            int wizardDefeated = wizardAlreadyDefeated;
                                                            if (!wizardDefeated && wizardMap == 9) {
                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                                    wizardDefeated = dm1fd_kill_group_with_native_spell(s, fb, 9, 79, 1);
                                                                    if (!wizardDefeated)
                                                                        wizardDefeated = dm1fd_kill_group_with_native_melee(s, fb, 9, 79);
                                                                } else
                                                                    wizardDefeated = dm1fd_kill_group_with_practiced_fireball(s, fb, 9, 79);
                                                            }
                                                            DM1_LATE_REQUIRE(s, wizardDefeated &&
                                                                    locate_group(s, 79, NULL,
                                                                        NULL, NULL) < 0 &&
                                                                    find_floor_thing(s, 9, 0x2853,
                                                                        NULL, NULL) &&
                                                                    key_owner_count(s, 0x2853) == 1,
                                                                "native combat defeats the original Wizard Eye and retains its unique second Key of B drop");
                                                            DM1_LATE_REQUIRE(s, dm1fd_recover_floor_item(
                                                                        s, fb, 9, 0x2853) &&
                                                                    dm1fd_inventory_has_thing(s, 0x2853) &&
                                                                    key_owner_count(s, 0x2853) == 1 &&
                                                                    dm1fd_inventory_has_thing(s, level9RaKey),
                                                                "ordinary rendered pickup and inventory input recover the second Key of B while retaining RA Key");
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB second key acquired; Door125 approach live%d terrain%d; Zoooom east tile live%d terrain%d\n",
                                                                dm1fd_plan_square(s, 9, 8, 23,
                                                                    NULL, 0),
                                                                dm1fd_plan_square(s, 9, 8, 23,
                                                                    NULL, 1),
                                                                dm1fd_plan_square(s, 9, 24, 17,
                                                                    NULL, 0),
                                                                dm1fd_plan_square(s, 9, 24, 17,
                                                                    NULL, 1));
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB north corridor goal10,7 live%d terrain%d eastLock19,12 live%d terrain%d\n",
                                                                dm1fd_plan_square(s, 9, 10, 7, NULL, 0),
                                                                dm1fd_plan_square(s, 9, 10, 7, NULL, 1),
                                                                dm1fd_plan_square(s, 9, 19, 12, NULL, 0),
                                                                dm1fd_plan_square(s, 9, 19, 12, NULL, 1));
                                                            int returnBlockerX = -1, returnBlockerY = -1;
                                                            int returnBlockerMap = locate_group(s, 71,
                                                                &returnBlockerX, &returnBlockerY, NULL);
                                                            int returnBlockerReach = returnBlockerMap == 9 &&
                                                                dm1fd_pursue_group_with_test_refill(
                                                                    s, 9, 71);
                                                            if (returnBlockerMap == 9 && !returnBlockerReach) {
                                                                for (int tick = 0; tick < 96 &&
                                                                     !returnBlockerReach; ++tick) {
                                                                    if (!dm1fd_test_refill_idle_tick(s)) break;
                                                                    int gx = -1, gy = -1;
                                                                    if (locate_group(s, 71,
                                                                            &gx, &gy, NULL) != 9) break;
                                                                    if (abs(gx - s->world.party.mapX) +
                                                                        abs(gy - s->world.party.mapY) == 1)
                                                                        returnBlockerReach = 1;
                                                                }
                                                            }
                                                            if (returnBlockerReach) {
                                                                DM1_LATE_REQUIRE(s, dm1fd_kill_group_with_practiced_fireball(
                                                                            s, fb, 9, 71) &&
                                                                        locate_group(s, 71, NULL,
                                                                            NULL, NULL) < 0,
                                                                    "native Lo Ful Ir clears original Wizard Eye group71 blocking the north-branch return");
                                                                fprintf(stderr,
                                                                    "LEVEL10_KEYB group71 defeated; return route live%d terrain%d\n",
                                                                    dm1fd_plan_square(s, 9, 2, 10,
                                                                        NULL, 0),
                                                                    dm1fd_plan_square(s, 9, 2, 10,
                                                                        NULL, 1));
                                                            } else {
                                                                fprintf(stderr,
                                                                    "LEVEL10_KEYB group71 did not become reachable at%d,%d; party%d,%d,d%d\n",
                                                                    returnBlockerX, returnBlockerY,
                                                                    s->world.party.mapX,
                                                                    s->world.party.mapY,
                                                                    s->world.party.direction);
                                                            }
                                                            /* Greatstone PC34 map_10 shows a floor actuator
                                                             * before the closed portcullis at (18,11).
                                                             * ReDMCSB MOVESENS.C F0276:1666-1689 triggers
                                                             * C003; F0272:1154 queues its delayed SET.
                                                             * A static route to the far lock cannot model
                                                             * its future effect: first visit the plate. */
                                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_EAST_PLATE_ROUTE")) {
                                                                dm1fd_report_square_route_blockers(s, 9, 18, 10);
                                                                for (int attempt = 0; attempt < 8 &&
                                                                     !getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                                                                     !dm1fd_plan_square(s, 9, 18, 10, NULL, 0); ++attempt) {
                                                                    int blocker = -1;
                                                                    for (int gi = 0; gi < s->world.things->groupCount; ++gi) {
                                                                        int gx, gy;
                                                                        if (s->world.things->groups[gi].health[0] &&
                                                                            locate_group(s, gi, &gx, &gy, NULL) == 9 &&
                                                                            dm1fd_pursue_group_with_test_refill(s, 9, gi)) {
                                                                            blocker = gi;
                                                                            break;
                                                                        }
                                                                    }
                                                                    DM1_LATE_REQUIRE(s, blocker >= 0 &&
                                                                            dm1fd_kill_group_with_practiced_fireball(
                                                                                s, fb, 9, blocker),
                                                                        "native combat clears a reachable live group before the east portcullis plate");
                                                                }
                                                                int plateReached = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                                                                    dm1fd_walk_with_native_route_combat(s, fb, 9, 18, 10) :
                                                                    DM1_LATE_WALK_TO(s, 9, 18, 10);
                                                                unsigned char *gate = &s->world.dungeon->tiles[9].squareData[
                                                                    18 * s->world.dungeon->maps[9].height + 11];
                                                                for (int wait = 0; plateReached && wait < 32 &&
                                                                     (*gate & 7u) != 0; ++wait)
                                                                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                                        "native portcullis event advances after stepping onto the original plate");
                                                                fprintf(stderr,
                                                                    "LEVEL10_EAST plateReached%d gate%02x live%d terrain%d\n",
                                                                    plateReached, *gate,
                                                                    dm1fd_plan_square(s, 9, 19, 12, NULL, 0),
                                                                    dm1fd_plan_square(s, 9, 19, 12, NULL, 1));
                                                                DM1_LATE_REQUIRE(s, plateReached && (*gate & 7u) == 0 &&
                                                                        key_owner_count(s, 0x2853) == 1 &&
                                                                        DM1_LATE_WALK_TO(s, 9, 19, 12) &&
                                                                        key_owner_count(s, 0x2853) == 1,
                                                                    "ordinary campaign movement reaches the east Key of B lock via its portcullis plate");
                                                                DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(s, 0),
                                                                    "ordinary turn faces the original sensor295 keyhole");
                                                                M11_GameView_Draw(s, fb, 320, 200);
                                                                int keyHero = -1, keySlot = -1;
                                                                for (int hero = 0;
                                                                     hero < s->world.party.championCount;
                                                                     ++hero)
                                                                    for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                                                         slot <= CHAMPION_SLOT_BACKPACK_17;
                                                                         ++slot)
                                                                        if ((s->world.party.champions[hero].inventory[slot] &
                                                                             0x3fffu) == 0x2853) {
                                                                            keyHero = hero;
                                                                            keySlot = slot;
                                                                        }
                                                                DM1_LATE_REQUIRE(s, keyHero >= 0 && keySlot >= 0 &&
                                                                        dm1heal_open_inventory(s,
                                                                            fb, keyHero) &&
                                                                        dm1heal_click_slot(s,
                                                                            fb, keySlot) &&
                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            s) & 0x3fffu) == 0x2853 &&
                                                                        dm1heal_close_inventory(s,
                                                                            fb, keyHero),
                                                                    "ordinary inventory input readies the second Key of B for the eastward lock");
                                                                unsigned char *eastKeyDoor =
                                                                    &s->world.dungeon->tiles[9].squareData[
                                                                        20 * s->world.dungeon->maps[9].height + 12];
                                                                DM1_LATE_REQUIRE(s, (*eastKeyDoor & 7u) == 4u &&
                                                                        M11_GameView_GetD1CWallOrnamentZone(
                                                                            s, &zoneX, &zoneY,
                                                                            &zoneW, &zoneH) &&
                                                                        click(s,
                                                                            zoneX + zoneW / 2,
                                                                            33 + zoneY + zoneH / 2),
                                                                    "rendered wall lock sensor295 uses the second Key of B");
                                                                for (int tick = 0; tick < 16 &&
                                                                     (*eastKeyDoor & 7u); ++tick)
                                                                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(
                                                                                s),
                                                                        "native east Key of B door event advances");
                                                                DM1_LATE_REQUIRE(s, (*eastKeyDoor & 7u) == 0u &&
                                                                        key_owner_count(s, 0x2853) == 0 &&
                                                                        dm1fd_input_with_test_refill(
                                                                            s,
                                                                            M12_MENU_INPUT_TURN_RIGHT) &&
                                                                        dm1fd_input_with_test_refill(
                                                                            s, M12_MENU_INPUT_UP) &&
                                                                        pose(s, 9, 20, 12, 1),
                                                                    "ordinary M11 movement crosses the eastward second Key of B door");
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN"))
        DM1_LATE_REQUIRE(s, dm1_pc34_share_carried_load_real(s, fb, "ZOOOOM"),
            "ordinary inventory load sharing prepares the natural Zoooom crossing");
    DM1_LATE_REQUIRE(s, dm1fd_apply_stamina_assist_for_test(s,"zoooom-crossing-boundary"),
        "explicit current-stamina assistance requires all three original heroes alive before the complete timed crossing decision");
    DM1_LATE_REQUIRE(s, dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5) && pose(s, 9, 21, 12, 1) &&
            dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5) && pose(s, 9, 22, 12, 1) &&
            dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_TURN_RIGHT, 5) &&
            pose(s, 9, 22, 12, 2) &&
            dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5) && pose(s, 9, 22, 13, 2),
            "ordinary M11 movement reaches the north side of the Zoooom pads");
    DM1_LATE_REQUIRE(s, dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5) && pose(s, 9, 23, 18, 1),
            "the first live Zoooom pressure tile teleports to its original target");
    DM1_LATE_REQUIRE(s, dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5) && pose(s, 9, 23, 14, 0),
            "the second live Zoooom pressure tile applies its original target and rotation");
    DM1_LATE_REQUIRE(s, dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_STRAFE_RIGHT, 2) &&
            pose(s, 9, 22, 16, 3) &&
            dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_DOWN, 2) &&
            pose(s, 9, 22, 18, 2),
            "ordinary timed input reaches the southern edge of Zoooom");
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_ZOOOOM_SOUTH_CAMPAIGN")) {
        DM1_LATE_REQUIRE(s, dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 0) &&
                pose(s, 9, 22, 19, 2),
                "ordinary campaign input steps off the southern Zoooom edge");
        evidence->level10_east_plate = 1;
        fprintf(stderr, "ZOOOOM_SOUTH Door125 live%d terrain%d\n",
            dm1fd_plan_square(s, 9, 8, 23, NULL, 0),
            dm1fd_plan_square(s, 9, 8, 23, NULL, 1));
        DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 9, 8, 23) &&
                dm1fd_face_with_test_refill(s, 3),
                "ordinary campaign movement reaches Door125 after leaving Zoooom south");
        unsigned char *door125 = &s->world.dungeon->tiles[9].squareData[
            7 * s->world.dungeon->maps[9].height + 23];
        DM1_LATE_REQUIRE(s, (*door125 & 7u) == 4 &&
                dm1heal_click(s, fb, 167, 81),
                "ordinary rendered pointer input activates Door125's button");
        for (int wait = 0; wait < 64 && (*door125 & 7u); ++wait)
            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                "native Door125 animation advances in the campaign");
        DM1_LATE_REQUIRE(s, (*door125 & 7u) == 0 &&
                dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                pose(s, 9, 7, 23, 3) &&
                dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                pose(s, 9, 6, 23, 3),
                "ordinary campaign movement crosses Door125");
        for (int attempt = 0; attempt < 16 &&
             !getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
             !DM1_LATE_WALK_TO(s, 9, 21, 7); ++attempt) {
            int blocker = dm1fd_report_square_route_blockers(s, 9, 21, 7);
            int adjacent = blocker >= 0 &&
                dm1fd_pursue_group_with_test_refill(s, 9, blocker);
            for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                    "native campaign ticks allow the blocking group to approach");
                /* Pursuit advances the live world. A different
                 * group can enter the route before the original
                 * blocker becomes adjacent; select from the new
                 * party position instead of chasing stale data. */
                int currentBlocker = dm1fd_report_square_route_blockers(
                    s, 9, 21, 7);
                if (currentBlocker >= 0) blocker = currentBlocker;
                adjacent = dm1fd_pursue_group_with_test_refill(s, 9, blocker);
            }
            DM1_LATE_REQUIRE(s, adjacent && dm1fd_kill_group_with_practiced_fireball(
                        s, fb, 9, blocker),
                "native campaign combat clears a reachable group on the perimeter after Door125");
        }
        int easternPassage = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
            dm1fd_walk_with_native_route_combat(s, fb, 9, 21, 7) :
            DM1_LATE_WALK_TO(s, 9, 21, 7);
        fprintf(stderr, "LEVEL10_AFTER125 easternPassage%d pose%d:%d,%d,d%d terrain%d\n",
            easternPassage, s->world.party.mapIndex,
            s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction,
            dm1fd_plan_square(s, 9, 21, 7, NULL, 1));
        if (!easternPassage)
            dm1fd_report_square_route_blockers(s, 9, 21, 7);
        DM1_LATE_REQUIRE(s, easternPassage,
            "ordinary campaign movement follows the perimeter after Door125 to the eastern generator square");
        DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 9, 22, 7) &&
                dm1fd_face_with_test_refill(s, 0),
            "ordinary campaign movement reaches sensor48's north-facing wall ornament");
        unsigned char *keyRoomWall = &s->world.dungeon->tiles[9].squareData[
            23 * s->world.dungeon->maps[9].height + 7];
        DM1_LATE_REQUIRE(s, (*keyRoomWall & 4u) == 0 &&
                M11_GameView_GetD1CWallOrnamentZone(s,
                    &zoneX, &zoneY, &zoneW, &zoneH) &&
                click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
            "ordinary rendered wall click activates original sensor48");
        for (int wait = 0; wait < 16 && !(*keyRoomWall & 4u); ++wait)
            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                "native sensor48 SET opens the Skeleton Key room");
        DM1_LATE_REQUIRE(s, (*keyRoomWall & 4u) != 0 &&
                /* The guards can block the way in and fall before this. */
                                                            ((!s->world.things->groups[101].health[0] &&
                                                              locate_group(s, 101, NULL, NULL, NULL) < 0) ||
                                                             (dm1fd_pursue_group_with_test_refill(s, 9, 101) &&
                dm1fd_kill_group_with_practiced_fireball(s, fb, 9, 101))),
            "native campaign combat defeats original Skeleton Key carrier group101");
        DM1_LATE_REQUIRE(s, dm1fd_recover_floor_item(s, fb, 9, 0x28a5) &&
                dm1fd_inventory_has_thing(s, 0x28a5) &&
                key_owner_count(s, 0x28a5) == 1,
            "ordinary campaign pickup recovers the original Skeleton Key exactly once");
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_MAIN_ROUTE")) {
            int magnifierApproach = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                dm1fd_walk_with_native_route_combat(s, fb, 9, 18, 3) :
                DM1_LATE_WALK_TO(s, 9, 18, 3);
            fprintf(stderr, "LEVEL11_MAIN magnifierApproach%d terrain%d pose%d:%d,%d,d%d\n",
                magnifierApproach, dm1fd_plan_square(s, 9, 18, 3, NULL, 1),
                s->world.party.mapIndex, s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction);
            if (!magnifierApproach)
                dm1fd_report_square_route_blockers(s, 9, 18, 3);
            DM1_LATE_REQUIRE(s, magnifierApproach,
                "ordinary campaign movement reaches the original Magnifier square before Level 11");
            DM1_LATE_REQUIRE(s, dm1fd_recover_floor_item(s, fb, 9, 0x2912) &&
                    dm1fd_inventory_has_thing(s, 0x2912) &&
                    key_owner_count(s, 0x2912) == 1,
                "ordinary floor pickup and inventory input recover the authentic Magnifier");
            for (int attempt = 0; attempt < 16 &&
                 !getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                 !DM1_LATE_WALK_TO(s, 9, 5, 0); ++attempt) {
                int blocker = dm1fd_report_square_route_blockers(s, 9, 5, 0);
                int adjacent = blocker >= 0 &&
                    dm1fd_pursue_group_with_test_refill(s, 9, blocker);
                for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                        "native campaign ticks allow the blocking group to approach");
                    /* Pursuit advances the live world. A different
                     * group can enter the route before the original
                     * blocker becomes adjacent; select from the new
                     * party position instead of chasing stale data. */
                    int currentBlocker = dm1fd_report_square_route_blockers(
                        s, 9, 5, 0);
                    if (currentBlocker >= 0) blocker = currentBlocker;
                    adjacent = dm1fd_pursue_group_with_test_refill(s, 9, blocker);
                }
                DM1_LATE_REQUIRE(s, adjacent && dm1fd_kill_group_with_practiced_fireball(
                            s, fb, 9, blocker),
                    "native campaign combat clears a reachable group on the northern main-stair route");
            }
            int mainStairApproach = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                dm1fd_walk_with_native_route_combat(s, fb, 9, 5, 0) :
                DM1_LATE_WALK_TO(s, 9, 5, 0);
            fprintf(stderr, "LEVEL11_MAIN stairApproach%d terrain%d pose%d:%d,%d,d%d\n",
                mainStairApproach, dm1fd_plan_square(s, 9, 5, 0, NULL, 1),
                s->world.party.mapIndex, s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction);
            if (!mainStairApproach)
                dm1fd_report_square_route_blockers(s, 9, 5, 0);
            DM1_LATE_REQUIRE(s, mainStairApproach &&
                    dm1fd_face_with_test_refill(s, 3) &&
                    dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                    pose(s, 10, 4, 0, 3) &&
                    dm1fd_inventory_has_thing(s, 0x2912),
                "ordinary campaign descent reaches the Clockwise entrance carrying Magnifier");
            if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_MAIN_ROUTE"))
                evidence->level10_zoooom = 1;
            dm1fd_report_frontier(s, 10);
            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 1, 0) &&
                    dm1fd_face_with_test_refill(s, 1) &&
                    dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_DOWN, 5) &&
                    s->world.party.mapIndex == 10 &&
                    s->world.party.mapX == 6 && s->world.party.mapY == 0,
                "ordinary campaign movement enters the Clockwise teleporter and reaches the Iron Key square");
            DM1_LATE_REQUIRE(s, dm1fd_recover_floor_item(s, fb, 10, 0x2846) &&
                    dm1fd_inventory_has_thing(s, 0x2846) &&
                    key_owner_count(s, 0x2846) == 1 &&
                    dm1fd_inventory_has_thing(s, 0x2912),
                "ordinary campaign pickup recovers Clockwise's Iron Key while retaining Magnifier");
            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 9, 0) &&
                    dm1fd_face_with_test_refill(s, 2) &&
                    dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5),
                "ordinary south-facing step activates the second Clockwise directional teleporter");
            fprintf(stderr, "CLOCKWISE_SECOND pose%d:%d,%d,d%d keyOwners%d\n",
                s->world.party.mapIndex, s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction,
                key_owner_count(s, 0x2846));
            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 9, 6) &&
                    dm1fd_face_with_test_refill(s, 0),
                "ordinary campaign movement reaches the Clockwise Iron Key lock");
            int ironHero = -1, ironSlot = -1;
            for (int hero = 0; hero < s->world.party.championCount; ++hero)
                for (int slot = CHAMPION_SLOT_BACKPACK_1;
                     slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                    if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2846) {
                        ironHero = hero;
                        ironSlot = slot;
                    }
            DM1_LATE_REQUIRE(s, ironHero >= 0 && ironSlot >= 0 &&
                    dm1heal_open_inventory(s, fb, ironHero) &&
                    dm1heal_click_slot(s, fb, ironSlot) &&
                    dm1heal_close_inventory(s, fb, ironHero),
                "ordinary inventory input readies the Clockwise Iron Key");
            unsigned char *clockwiseDoor = &s->world.dungeon->tiles[10].squareData[
                10 * s->world.dungeon->maps[10].height + 6];
            DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s,
                        &zoneX, &zoneY, &zoneW, &zoneH) &&
                    click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                "ordinary rendered keyhole input activates sensor221");
            for (int wait = 0; wait < 64 && (*clockwiseDoor & 7u); ++wait)
                DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                    "native delayed Iron Key door event advances");
            DM1_LATE_REQUIRE(s, (*clockwiseDoor & 7u) == 0 && key_owner_count(s, 0x2846) == 0 &&
                    DM1_LATE_WALK_TO(s, 10, 11, 6),
                "ordinary campaign movement enters the Clockwise chest room");
            puts("PASS campaign Clockwise Iron Key lock and chest room entry");
            DM1_LATE_REQUIRE(s, dm1fd_recover_floor_item(s, fb, 10, 0x2404),
                "ordinary campaign pickup recovers the original Clockwise chest");
            DM1_LATE_REQUIRE(s, dm1heal_open_inventory(s, fb, 0), "open chest carrier inventory");
            if (s->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] != THING_NONE)
                DM1_LATE_REQUIRE(s, dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND) &&
                        dm1gem_store(s, fb), "stow the action-hand item before chest access");
            int chestHero = -1, chestSlot = -1;
            for (int hero = 0; hero < s->world.party.championCount; ++hero)
                for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                    if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2404) {
                        chestHero = hero; chestSlot = slot;
                    }
            DM1_LATE_REQUIRE(s, chestHero >= 0 && dm1heal_open_inventory(s, fb, chestHero) &&
                    dm1heal_click_slot(s, fb, chestSlot) &&
                    dm1heal_close_inventory(s, fb, chestHero) &&
                    dm1heal_open_inventory(s, fb, 0) &&
                    dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND) &&
                    s->v1OpenChestSlotsValid,
                "ordinary inventory input opens the Clockwise chest panel");
            for (int slot = 0; slot < 8; ++slot)
                fprintf(stderr, "CLOCKWISE_CHEST slot%d thing%04x object%d\n", slot,
                    s->v1OpenChestSlots[slot],
                    dm1_v1_dungeon_get_object_type_pc34(s->world.things, s->v1OpenChestSlots[slot]));
            int solidX, solidY, solidW, solidH;
            DM1_LATE_REQUIRE(s, (s->v1OpenChestSlots[0] & 0x3fffu) == 0x2847 &&
                    M11_GameView_GetV1ChestSlotBoxZone(0,
                        &solidX, &solidY, &solidW, &solidH) &&
                    dm1heal_click(s, fb,
                        solidX + solidW / 2, 33 + solidY + solidH / 2) &&
                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2847 &&
                    dm1heal_close_inventory(s, fb, 0) &&
                    dm1gem_store(s, fb) &&
                    dm1fd_inventory_has_thing(s, 0x2847) &&
                    key_owner_count(s, 0x2847) == 1,
                "ordinary chest-slot input retrieves and stores Clockwise's original Solid Key exactly once");
            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 9, 9) &&
                    dm1fd_face_with_test_refill(s, 3) &&
                    dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5),
                "ordinary west-facing step activates Clockwise's third directional teleporter");
            fprintf(stderr, "CLOCKWISE_THIRD pose%d:%d,%d,d%d solidOwners%d\n",
                s->world.party.mapIndex, s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction,
                key_owner_count(s, 0x2847));
            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 0, 6) &&
                    dm1fd_face_with_test_refill(s, 0),
                "ordinary campaign movement reaches the Solid Key lock approach");
            int solidHero = -1, solidSlot = -1;
            for (int hero = 0; hero < s->world.party.championCount; ++hero)
                for (int slot = CHAMPION_SLOT_BACKPACK_1;
                     slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                    if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2847) {
                        solidHero = hero;
                        solidSlot = slot;
                    }
            DM1_LATE_REQUIRE(s, solidHero >= 0 && solidSlot >= 0 &&
                    dm1heal_open_inventory(s, fb, solidHero) &&
                    dm1heal_click_slot(s, fb, solidSlot) &&
                    dm1heal_close_inventory(s, fb, solidHero),
                "ordinary inventory input readies the Clockwise Solid Key");
            unsigned char *clockwiseWall = &s->world.dungeon->tiles[10].squareData[
                12 * s->world.dungeon->maps[10].height + 6];
            DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s,
                        &zoneX, &zoneY, &zoneW, &zoneH) &&
                    click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                "ordinary rendered keyhole input uses Clockwise's Solid Key");
            for (int wait = 0; wait < 16 && !(*clockwiseWall & 4u); ++wait)
                DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                    "native Solid Key effect opens the Clockwise continuation wall");
            DM1_LATE_REQUIRE(s, (*clockwiseWall & 4u) && key_owner_count(s, 0x2847) == 0,
                "original Solid Key is consumed and the continuation wall opens");
            puts("PASS campaign Clockwise Solid Key lock opens the continuation");
            int clockwiseBlocker = dm1m4_group(s, 10, 0, 8);
            fprintf(stderr, "CLOCKWISE_RETURN blocker%d tile%02x\n",
                clockwiseBlocker,
                s->world.dungeon->tiles[10].squareData[8]);
            if (clockwiseBlocker >= 0)
                DM1_LATE_REQUIRE(s, dm1fd_pursue_group_with_test_refill(
                            s, 10, clockwiseBlocker) &&
                        dm1fd_kill_group_with_practiced_fireball(
                            s, fb, 10, clockwiseBlocker) &&
                        DM1_LATE_WALK_TO(s, 10, 0, 6),
                    "native campaign combat clears the fourth Clockwise teleporter approach");
            /* The longer Arena-prepared history can leave a live group on
             * the approach itself, independently of the pad at0,8. Follow
             * real movement/combat to that square before facing north; the
             * directional teleporter input and exact landing remain below. */
            DM1_LATE_REQUIRE(s,
                    (dm1fd_live_route_play()
                        ? (dm1fd_walk_with_native_route_combat(s, fb, 10, 0, 7) &&
                           dm1fd_face_with_test_refill(s, 0))
                        : (dm1fd_face_with_test_refill(s, 0) &&
                           dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_DOWN, 5))) &&
                    pose(s, 10, 0, 7, 0),
                "native movement reaches the fourth Clockwise teleporter approach");
            clockwiseBlocker = dm1m4_group(s, 10, 0, 8);
            fprintf(stderr, "CLOCKWISE_RETURN_IMMEDIATE blocker%d tile%02x\n",
                clockwiseBlocker,
                s->world.dungeon->tiles[10].squareData[8]);
            if (clockwiseBlocker >= 0)
                DM1_LATE_REQUIRE(s, dm1fd_kill_group_with_practiced_fireball(
                            s, fb, 10, clockwiseBlocker) &&
                        dm1fd_face_with_test_refill(s, 0),
                    "native combat clears a creature entering the Clockwise return pad");
            int fourthTeleporterActivated = 0;
            for (int attempt = 0; attempt < 256 && !fourthTeleporterActivated; ++attempt) {
                if (!dm1fd_input_ticks_with_test_refill(
                        s, M12_MENU_INPUT_DOWN, 5)) break;
                fourthTeleporterActivated = pose(s, 10, 0, 2, 0);
                if (!fourthTeleporterActivated && attempt % 16 == 15)
                    fprintf(stderr, "CLOCKWISE_FOURTH waiting for native timer attempt%d tick%u pose%d:%d,%d,d%d\n",
                        attempt + 1, s->world.gameTick, s->world.party.mapIndex,
                        s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
            }
            DM1_LATE_REQUIRE(s, fourthTeleporterActivated,
                "ordinary north-facing backward steps activate the fourth Clockwise teleporter during its native timer window");
            fprintf(stderr, "CLOCKWISE_FOURTH pose%d:%d,%d,d%d\n",
                s->world.party.mapIndex, s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction);
            int northBlocker = dm1m4_group(s, 10, 0, 1);
            if (northBlocker >= 0)
                DM1_LATE_REQUIRE(s,
                    dm1fd_kill_group_with_practiced_fireball(
                        s, fb, 10, northBlocker) &&
                    dm1fd_face_with_test_refill(s, 0),
                    "native combat clears a creature on the first Clockwise pad");
            int northResult = dm1fd_live_route_play()
                ? (dm1fd_walk_with_native_route_combat(s, fb, 10, 0, 1) &&
                   dm1fd_face_with_test_refill(s, 0))
                : dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5);
            DM1_LATE_REQUIRE(s,
                    northResult && pose(s, 10, 0, 1, 0),
                "native campaign movement reaches the first Clockwise pad from the south");
            clockwiseBlocker = dm1m4_group(s, 10, 0, 0);
            fprintf(stderr, "CLOCKWISE_NORTH_RETURN blocker%d\n", clockwiseBlocker);
            if (clockwiseBlocker >= 0)
                DM1_LATE_REQUIRE(s, dm1fd_kill_group_with_practiced_fireball(
                            s, fb, 10, clockwiseBlocker),
                    "native combat clears the first Clockwise pad from the southern approach");
            DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(s, 1) &&
                    dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_STRAFE_LEFT, 5) &&
                    pose(s, 10, 6, 0, 1) &&
                    DM1_LATE_WALK_TO(s, 10, 9, 0) &&
                    dm1fd_face_with_test_refill(s, 2),
                "native campaign movement reaches the eastern Clockwise pad approach");
            if (dm1fd_live_route_play()) {
                /* A live group can block entry. Clearing it and taking the
                 * real step transfers immediately to9,7: the generic square
                 * walker may return0 because9,1 is not a stopping square. */
                int approachResult = dm1fd_walk_with_native_route_combat(s, fb, 10, 9, 1);
                fprintf(stderr, "CLOCKWISE_EAST nativeApproach%d landing%d:%d,%d,d%d tick%u\n",
                    approachResult, s->world.party.mapIndex, s->world.party.mapX,
                    s->world.party.mapY, s->world.party.direction, s->world.gameTick);
                DM1_LATE_REQUIRE(s, pose(s, 10, 9, 7, 2),
                    "native eastern Clockwise pad input reaches its exact teleporter landing");
            } else {
                DM1_LATE_REQUIRE(s,
                    dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 5),
                    "ordinary campaign movement returns to the eastern Clockwise room");
            }
            for (int attempt = 0; attempt < 8 &&
                 !DM1_LATE_WALK_TO(s, 10, 13, 6); ++attempt) {
                int blocker = dm1fd_report_square_route_blockers(s, 10, 13, 6);
                DM1_LATE_REQUIRE(s, blocker >= 0 &&
                        dm1fd_pursue_group_with_test_refill(s, 10, blocker) &&
                        dm1fd_kill_group_with_practiced_fireball(s, fb, 10, blocker),
                    "native campaign combat clears the opened Clockwise continuation");
            }
            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 13, 6),
                "ordinary campaign movement completes the Clockwise circuit and crosses its opened continuation wall");
            puts("PASS campaign leaves Clockwise through the Solid Key passage");
            evidence->level11_clockwise = 1;

            if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_EXTRA_SKELETON_KEY")) {
                const unsigned short extraSkeletonKey = 0x28a6u;
                struct DungeonSensor_Compat *clockwisePlate =
                    &s->world.things->sensors[142];
                struct DungeonSensor_Compat *clockwiseSwitch =
                    &s->world.things->sensors[143];
                unsigned char *plateTarget = &s->world.dungeon->tiles[10].squareData[
                    24 * s->world.dungeon->maps[10].height + 3];
                unsigned char *keyTarget = &s->world.dungeon->tiles[10].squareData[
                    24 * s->world.dungeon->maps[10].height + 4];
                DM1_LATE_REQUIRE(s,
                        s->world.party.mapIndex == 10 &&
                        s->world.party.mapX == 13 && s->world.party.mapY == 6 &&
                        chain_has(s, 10, 23, 1, 0x0c8eu) &&
                        chain_has(s, 10, 23, 3, 0x4c8fu) &&
                        clockwisePlate->sensorType == 3 &&
                        clockwisePlate->sensorData == 4 &&
                        clockwisePlate->onceOnly && clockwisePlate->effect == 0 &&
                        clockwisePlate->value == 3 &&
                        clockwisePlate->targetCell == 0 &&
                        clockwisePlate->targetMapX == 24 &&
                        clockwisePlate->targetMapY == 3 &&
                        clockwiseSwitch->sensorType == 1 &&
                        clockwiseSwitch->sensorData == 0 &&
                        clockwiseSwitch->onceOnly && clockwiseSwitch->effect == 0 &&
                        clockwiseSwitch->value == 1 &&
                        clockwiseSwitch->targetCell == 0 &&
                        clockwiseSwitch->targetMapX == 24 &&
                        clockwiseSwitch->targetMapY == 4 &&
                        (*plateTarget >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                        (*plateTarget & 4u) == 0 &&
                        (*keyTarget >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                        (*keyTarget & 4u) == 0 &&
                        key_owner_count(s, extraSkeletonKey) == 1 &&
                        find_floor_thing(s, 10, extraSkeletonKey, NULL, NULL) &&
                        dm1_v1_dungeon_get_object_subtype_pc34(
                            s->world.things, extraSkeletonKey) == 16 &&
                        M11_GameView_GetObjectIconIndexForThing(
                            s, extraSkeletonKey) == 183 &&
                        s->dm1ObjectNameTableValid &&
                        s->dm1ObjectNames[183] &&
                        strcmp(s->dm1ObjectNames[183], "SKELETON KEY") == 0,
                    "original Clockwise C003 plate, C001 switch and unique key28a6 match PC34 source records");

                /* Any non-west entry is rejected by F0276 C003: data4
                 * requires partyDirection+1==4. The live route can arrive
                 * from the north rather than the source-only eastbound plan. */
                /* On other editions the fights before it lead the party here
                 * another way, and it would come from the east: it goes to
                 * that side first, and only the westbound entry is checked. */
                const int otherEdition = getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5") != NULL;
                int nonWestPlateReached = otherEdition ||
                    DM1_LATE_WALK_TO(s, 10, 23, 1);
                fprintf(stderr, "EXTRA_SKELETON negative entry reached%d direction%d sensor%d target%02x\n",
                    nonWestPlateReached, s->world.party.direction,
                    clockwisePlate->sensorType, *plateTarget);
                DM1_LATE_REQUIRE(s,
                        nonWestPlateReached &&
                        (otherEdition || s->world.party.direction != 3) &&
                        clockwisePlate->sensorType == 3 &&
                        dm1late_square_state_event_count(s, 10, 24, 3, 0,
                            s->world.gameTick + (uint32_t)clockwisePlate->value) == 0 &&
                        ((*plateTarget & 4u) == 0),
                    "ordinary non-west plate entry remains inactive because its F0276 direction does not match data4");
                int falseDirectionReceipts = 0;
                const struct SensorEffectList_Compat *plateEffects =
                    &s->lastDm1V1MovementPipelineResult.core.enterEffects;
                for (int i = 0; i < plateEffects->count; ++i)
                    falseDirectionReceipts +=
                        plateEffects->effects[i].sourceSensorIndex == 142;
                DM1_LATE_REQUIRE(s, (otherEdition || falseDirectionReceipts == 0) &&
                        DM1_LATE_WALK_TO(s, 10, 24, 1) &&
                        clockwisePlate->sensorType == 3 && (*plateTarget & 4u) == 0,
                    "ordinary movement reaches the east side without consuming the direction-gated C003 plate");

                DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(s, 3) &&
                        pose(s, 10, 24, 1, 3),
                    "turn west at the original east approach to the data4 C003 plate");
                /* Clear the real follower without stepping onto the still
                 * unconsumed direction plate during combat. If it flees,
                 * keep the party here and recheck the actual destination. */
                for (int fight = 0, turn = 0; fight < 16 && turn < 512; ++turn) {
                    int blocker = dm1m4_group(s, 10, 23, 1);
                    if (blocker < 0) {
                        /* It may come back while the party may not move yet. */
                        if (!s->dm1V1MovementPipeline.disabledMovementTicks &&
                            !s->dm1V1MovementPipeline.projectileDisabledMovementTicks &&
                            (s->world.party.direction & 3) == 3) break;
                        DM1_LATE_REQUIRE(s,
                            (s->world.party.direction & 3) == 3 ?
                                dm1fd_test_refill_idle_tick(s) :
                                dm1fd_face_with_test_refill(s, 3),
                            "the party waits facing west until it may step");
                        continue;
                    }
                    ++fight;
                    fprintf(stderr, "EXTRA_SKELETON stationary blocker%d type%d HP%u\n",
                        blocker, s->world.things->groups[blocker].creatureType,
                        s->world.things->groups[blocker].health[0]);
                    (void)dm1fd_kill_group_with_native_melee_mode(s, fb, 10, blocker, 0);
                    DM1_LATE_REQUIRE(s, s->world.party.mapIndex == 10 &&
                            s->world.party.mapX == 24 && s->world.party.mapY == 1 &&
                            clockwisePlate->sensorType == 3 && (*plateTarget & 4u) == 0,
                        "ordinary stationary combat preserves the real untriggered plate approach");
                }
                DM1_LATE_REQUIRE(s, dm1m4_group(s, 10, 23, 1) < 0 &&
                        dm1fd_face_with_test_refill(s, 3),
                    "native melee or the follower's own movement clears the actual westbound entry");
                for (int wait = 0; wait < 64 &&
                     (s->dm1V1MovementPipeline.disabledMovementTicks ||
                      s->dm1V1MovementPipeline.projectileDisabledMovementTicks); ++wait)
                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                        "native cooldown expires before recording the westbound plate command tick");
                fprintf(stderr, "EXTRA_SKELETON west entry pending tick%u blocker%d disabled%d/%d\n",
                    s->world.gameTick, dm1m4_group(s, 10, 23, 1),
                    s->dm1V1MovementPipeline.disabledMovementTicks,
                    s->dm1V1MovementPipeline.projectileDisabledMovementTicks);
                const uint32_t plateCommandTick = s->world.gameTick;
                DM1_LATE_REQUIRE(s,
                        dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                        pose(s, 10, 23, 1, 3) &&
                        s->world.gameTick == plateCommandTick + 1u,
                    "ordinary westbound re-entry triggers original C003 sensor142");
                plateEffects = &s->lastDm1V1MovementPipelineResult.core.enterEffects;
                int plateReceiptCount = 0;
                int plateReceiptValid = 0;
                for (int i = 0; i < plateEffects->count; ++i) {
                    const struct SensorEffect_Compat *effect = &plateEffects->effects[i];
                    if (effect->sourceSensorIndex != 142) continue;
                    ++plateReceiptCount;
                    if (effect->kind == SENSOR_EFFECT_TOGGLE_REMOTE &&
                        effect->sensorType == 3 && effect->sourceOnceOnly == 1 &&
                        effect->sourceMapIndex == 10 && effect->sourceMapX == 23 &&
                        effect->sourceMapY == 1 && effect->destMapIndex == 10 &&
                        effect->destMapX == 24 && effect->destMapY == 3 &&
                        effect->destCell == 0 && effect->textIndex == 0 &&
                        effect->delayTicks == 3)
                        plateReceiptValid = 1;
                }
                DM1_LATE_REQUIRE(s, plateReceiptCount == 1 && plateReceiptValid &&
                        clockwisePlate->sensorType == 0 &&
                        dm1late_square_state_event_count(s, 10, 24, 3, 0,
                            plateCommandTick + 3u) == 1,
                    "one native F0276 receipt owns sensor142 and schedules its delay3 SET for fakewall24,3");
                for (int wait = 0; wait < 16 && (*plateTarget & 4u) == 0; ++wait)
                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                        "native timeline ticks apply the delayed C003 fakewall SET");
                DM1_LATE_REQUIRE(s, s->world.gameTick > plateCommandTick + 1u &&
                        (*plateTarget >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                        (*plateTarget & 4u) != 0 &&
                        dm1late_square_state_event_count(s, 10, 24, 3, 0,
                            plateCommandTick + 3u) == 0,
                    "the actual delay3 event opens only the original target fakewall24,3");

                DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 24, 3) &&
                        dm1fd_face_with_test_refill(s, 3) &&
                        pose(s, 10, 24, 3, 3) &&
                        clockwiseSwitch->sensorType == 1 &&
                        chain_has(s, 10, 23, 3, 0x4c8fu) &&
                        (*keyTarget & 4u) == 0 &&
                        M11_GameView_GetD1CWallOrnamentZone(s,
                            &zoneX, &zoneY, &zoneW, &zoneH),
                    "ordinary route crosses the opened plate fakewall and faces original switch0x4c8f from its east cell");
                M11_GameView_Draw(s, fb, 320, 200);
                const uint32_t switchCommandTick = s->world.gameTick;
                DM1_LATE_REQUIRE(s,
                        dm1late_square_state_event_count(s, 10, 24, 4, 0,
                            switchCommandTick + (uint32_t)clockwiseSwitch->value) == 0 &&
                        click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2) &&
                        dm1late_square_state_event_count(s, 10, 24, 4, 0,
                            switchCommandTick + (uint32_t)clockwiseSwitch->value) == 1,
                    "rendered west-facing switch click queues one native SET for fakewall24,4");
                for (int wait = 0; wait < 16 && (*keyTarget & 4u) == 0; ++wait)
                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                        "native timeline ticks apply the switch SET to the Skeleton Key alcove wall");
                DM1_LATE_REQUIRE(s, clockwiseSwitch->sensorType == 0 &&
                        (*keyTarget >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                        (*keyTarget & 4u) != 0 &&
                        dm1late_square_state_event_count(s, 10, 24, 4, 0,
                            switchCommandTick + (uint32_t)clockwiseSwitch->value) == 0 &&
                        DM1_LATE_WALK_TO(s, 10, 24, 4) &&
                        dm1fd_face_with_test_refill(s, 1) &&
                        pose(s, 10, 24, 4, 1),
                    "the authentic one-shot switch opens fakewall24,4 and exposes the floor-item approach from the west");

                int keyX = -1, keyY = -1;
                unsigned short handBeforeKey =
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
                DM1_LATE_REQUIRE(s, head(s, 10, 25, 4) == 0x68a6u &&
                        find_floor_thing(s, 10, extraSkeletonKey, &keyX, &keyY) &&
                        keyX == 25 && keyY == 4 &&
                        key_owner_count(s, extraSkeletonKey) == 1 &&
                        (handBeforeKey == THING_NONE ||
                         handBeforeKey == THING_ENDOFLIST || dm1gem_store(s, fb)),
                    "original full handle0x68a6 is the single floor owner at25,4 before visible pickup");
                M11_Dm1FloorItemHostPresentationReceipt extraKeyPresentation;
                M11_GameView_Draw(s, fb, 320, 200);
                M11_GameView_GetDm1FloorItemHostPresentationReceipt(&extraKeyPresentation);
                fprintf(stderr, "EXTRA_SKELETON floor valid%d lane%d pixels%d rect%d,%d,%d,%d hand%04x\n",
                    extraKeyPresentation.valid, extraKeyPresentation.floorItemLane,
                    extraKeyPresentation.destinationPixelsChanged,
                    extraKeyPresentation.destinationX, extraKeyPresentation.destinationY,
                    extraKeyPresentation.destinationW, extraKeyPresentation.destinationH,
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s));
                /* F0115's host receipt already includes the viewport offset;
                 * use its screen coordinates like dm1fd_recover_floor_item. */
                DM1_LATE_REQUIRE(s, pose(s, 10, 24, 4, 1) &&
                        extraKeyPresentation.valid && extraKeyPresentation.floorItemLane &&
                        extraKeyPresentation.destinationPixelsChanged &&
                        click(s, extraKeyPresentation.destinationX +
                            extraKeyPresentation.destinationW / 2,
                            extraKeyPresentation.destinationY +
                            extraKeyPresentation.destinationH / 2) &&
                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) ==
                            extraSkeletonKey &&
                        !find_floor_thing(s, 10, extraSkeletonKey, NULL, NULL) &&
                        key_owner_count(s, extraSkeletonKey) == 1,
                    "rendered floor click from24,4,d1 transfers original key28a6 from floor to leader hand");
                DM1_LATE_REQUIRE(s, dm1gem_store(s, fb) &&
                        dm1fd_inventory_has_thing(s, extraSkeletonKey) &&
                        key_owner_count(s, extraSkeletonKey) == 1 &&
                        dm1cavern_owners(s, extraSkeletonKey) == 1,
                    "ordinary inventory input stows original Skeleton Key28a6 with exactly one carried owner");
                DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 13, 6) &&
                        dm1fd_inventory_has_thing(s, extraSkeletonKey) &&
                        key_owner_count(s, extraSkeletonKey) == 1 &&
                        s->world.party.mapIndex == 10 &&
                        s->world.party.mapX == 13 && s->world.party.mapY == 6,
                    "ordinary movement returns to the Clockwise continuation endpoint carrying the unique original Skeleton Key");
                evidence->level11_extra_skeleton_key = 1;
                puts("PASS campaign recovers original Level 11 Skeleton Key through native C003/C001 sensors");
            }

            if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_CROSS_KEY_ROUTE")) {
                for (int attempt = 0; attempt < 16 &&
                     !DM1_LATE_WALK_TO(s, 10, 19, 7); ++attempt) {
                    int blocker = dm1fd_report_square_route_blockers(s, 10, 19, 7);
                    DM1_LATE_REQUIRE(s, blocker >= 0 &&
                            dm1fd_pursue_group_with_test_refill(s, 10, blocker) &&
                            dm1fd_kill_group_with_practiced_fireball(s, fb, 10, blocker),
                        "native campaign combat clears the Cross Key room approach");
                }
                DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 19, 7) &&
                        dm1fd_face_with_test_refill(s, 2),
                    "ordinary campaign movement reaches the Cross Key room door");
                unsigned char *crossDoor = &s->world.dungeon->tiles[10].squareData[
                    19 * s->world.dungeon->maps[10].height + 8];
                fprintf(stderr, "CROSS_KEY_DOOR byte%02x button%d\n", *crossDoor,
                    s->world.things->doors[111].button);
                DM1_LATE_REQUIRE(s, s->world.things->doors[111].button == 1 &&
                        click(s, 167, 81),
                    "ordinary rendered input activates the original Cross Key room door button");
                for (int wait = 0; wait < 64 && (*crossDoor & 7u); ++wait)
                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                        "native animation opens the Cross Key room door");
                DM1_LATE_REQUIRE(s, (*crossDoor & 7u) == 0 &&
                        DM1_LATE_WALK_TO(s, 10, 19, 11) &&
                        dm1fd_recover_floor_item(s, fb, 10, 0x2879) &&
                        dm1fd_inventory_has_thing(s, 0x2879) &&
                        key_owner_count(s, 0x2879) == 1,
                    "ordinary campaign movement and pickup recover the original Cross Key exactly once");
                puts("PASS campaign recovers Level 11 Cross Key through its original door");
                evidence->level11_cross_key = 1;
                if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_CROSS_KEY_WEST_ROUTE")) {
                    DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 17, 12) &&
                            dm1fd_face_with_test_refill(s, 0),
                        "ordinary movement reaches the western Cross Key lock approach");
                    int crossHero = -1, crossSlot = -1;
                    for (int hero = 0; hero < s->world.party.championCount; ++hero)
                        for (int slot = CHAMPION_SLOT_BACKPACK_1;
                             slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                            if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2879) {
                                crossHero = hero;
                                crossSlot = slot;
                            }
                    DM1_LATE_REQUIRE(s, crossHero >= 0 && crossSlot >= 0 &&
                            dm1heal_open_inventory(s, fb, crossHero) &&
                            dm1heal_click_slot(s, fb, crossSlot) &&
                            dm1heal_close_inventory(s, fb, crossHero),
                        "ordinary inventory input readies the original Cross Key");
                    unsigned char *westDoor = &s->world.dungeon->tiles[10].squareData[
                        16 * s->world.dungeon->maps[10].height + 12];
                    DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s,
                                &zoneX, &zoneY, &zoneW, &zoneH) &&
                            click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                        "ordinary rendered keyhole input uses the western Cross Key lock");
                    for (int wait = 0; wait < 64 && (*westDoor & 7u); ++wait)
                        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                            "native Cross Key effect opens the western branch door");
                    DM1_LATE_REQUIRE(s, (*westDoor & 7u) == 0 && key_owner_count(s, 0x2879) == 0,
                        "the original Cross Key is consumed and the western branch opens");
                    for (int attempt = 0; attempt < 64 &&
                         !DM1_LATE_WALK_TO(s, 10, 10, 25); ++attempt) {
                        int blocker = dm1fd_report_square_route_blockers(s, 10, 10, 25);
                        int adjacent = blocker >= 0 &&
                            dm1fd_pursue_group_with_test_refill(s, 10, blocker);
                        for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                "native ticks allow western branch blockers to approach");
                            int currentBlocker = dm1fd_report_square_route_blockers(
                                s, 10, 10, 25);
                            if (currentBlocker >= 0) blocker = currentBlocker;
                            adjacent = dm1fd_pursue_group_with_test_refill(s, 10, blocker);
                        }
                        int defeated = adjacent &&
                            dm1fd_kill_group_with_practiced_fireball(s, fb, 10, blocker);
                        fprintf(stderr, "CROSS_KEY_WEST fight%d group%d adjacent%d defeated%d pose%d,%d\n",
                            attempt, blocker, adjacent, defeated,
                            s->world.party.mapX, s->world.party.mapY);
                        DM1_LATE_REQUIRE(s, dm1wt_poison(s),
                            "western branch combat preserves runtime invariants");
                    }
                    DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 10, 25),
                        "ordinary campaign movement reaches the southern passage door approach");
                    puts("PASS campaign crosses the western Cross Key branch to the southern passage door");
                    evidence->level11_cross_key_west = 1;
                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_SOUTH_EXIT_ROUTE")) {
                        unsigned char *plateDoor = &s->world.dungeon->tiles[10].squareData[
                            11 * s->world.dungeon->maps[10].height + 25];
                        for (int wait = 0; wait < 64 && (*plateDoor & 7u); ++wait)
                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                "native party-plate event opens the southern passage door");
                        DM1_LATE_REQUIRE(s, (*plateDoor & 7u) == 0 &&
                                DM1_LATE_WALK_TO(s, 10, 11, 27) &&
                                dm1fd_face_with_test_refill(s, 3),
                            "ordinary movement crosses the party-plate door to the southern button door");
                        unsigned char *southDoor = &s->world.dungeon->tiles[10].squareData[
                            10 * s->world.dungeon->maps[10].height + 27];
                        DM1_LATE_REQUIRE(s, s->world.things->doors[136].button == 1 &&
                                click(s, 167, 81),
                            "ordinary rendered input presses the southern Door136 button");
                        for (int wait = 0; wait < 64 && (*southDoor & 7u); ++wait)
                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                "native animation opens southern Door136");
                        DM1_LATE_REQUIRE(s, (*southDoor & 7u) == 0 &&
                                DM1_LATE_WALK_TO(s, 10, 9, 27),
                            "ordinary campaign movement crosses southern Door136");
                        puts("PASS campaign crosses Level 11 southern pressure door and Door136");
                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_WATER_ROUTE")) {
                            int waterElementalMap = locate_group(s, 150, NULL, NULL, NULL);
                            if (s->world.things->groups[150].health[0] &&
                                waterElementalMap == 10) {
                                DM1_LATE_REQUIRE(s, s->world.things->groups[150].creatureType == 20,
                                    "the lower-corridor group is the original Water Elemental");
                                /* The group can be in the room behind the closed
                                 * door at (20,27). The walk below fights it if it
                                 * does block the way, so it does not have to die
                                 * here. */
                                int adjacent = dm1fd_pursue_group_with_test_refill(s, 10, 150);
                                if (adjacent && s->world.things->groups[150].health[0])
                                    (void)dm1fd_kill_nonmaterial_with_native_des_ew(s, fb, 10, 150);
                                fprintf(stderr, "LEVEL11_WATER adjacent%d hp%u\n", adjacent,
                                    s->world.things->groups[150].health[0]);
                            }
                            for (int attempt = 0; attempt < 64 &&
                                 !DM1_LATE_WALK_TO(s, 10, 15, 30); ++attempt) {
                                int blocker = dm1fd_report_square_route_blockers(s, 10, 15, 30);
                                DM1_LATE_REQUIRE(s, blocker >= 0,
                                    "the southern exit route has a live creature blocker");
                                int adjacent = dm1fd_pursue_group_with_test_refill(s, 10, blocker);
                                int defeated = adjacent &&
                                    (s->world.things->groups[blocker].creatureType == 20 ?
                                        dm1fd_kill_nonmaterial_with_native_des_ew(s, fb, 10, blocker) :
                                        dm1fd_kill_group_with_practiced_fireball(s, fb, 10, blocker));
                                fprintf(stderr, "LEVEL11_SOUTH fight%d group%d adjacent%d defeated%d\n",
                                    attempt, blocker, adjacent, defeated);
                                DM1_LATE_REQUIRE(s, dm1wt_poison(s),
                                    "southern exit combat preserves runtime invariants");
                            }
                            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 15, 30),
                                "ordinary campaign movement clears the lower corridor to Door137");
                            puts("PASS campaign reaches Door137 after native lower-corridor combat");
                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_EXIT_STAIR_ROUTE")) {
                                DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(s, 1) &&
                                        s->world.things->doors[137].button == 1 &&
                                        click(s, 167, 81),
                                    "ordinary rendered input presses the original Door137 button");
                                unsigned char *exitDoor = &s->world.dungeon->tiles[10].squareData[
                                    16 * s->world.dungeon->maps[10].height + 30];
                                for (int wait = 0; wait < 64 && (*exitDoor & 7u); ++wait)
                                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                        "native animation opens Door137");
                                DM1_LATE_REQUIRE(s, (*exitDoor & 7u) == 0,
                                    "native Door137 animation opens the main exit corridor");
                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_RUBY_KEY_DETOUR")) {
                                    DM1_LATE_REQUIRE(s,
                                        dm1_pc34_level11_ruby_key_detour_real(s, fb),
                                        "the separate Ruby detour finishes before the Level 12 stair");
                                    evidence->level11_ruby_key = 1;
                                }
                                DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 10, 24, 29) &&
                                        dm1fd_face_with_test_refill(s, 0) &&
                                        dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP),
                                    "ordinary movement crosses Door137 and enters the original Level 11 exit stair");
                                fprintf(stderr, "LEVEL11_EXIT pose%d:%d,%d,d%d\n",
                                    s->world.party.mapIndex, s->world.party.mapX,
                                    s->world.party.mapY, s->world.party.direction);
                                DM1_LATE_REQUIRE(s, s->world.party.mapIndex == 11 &&
                                        s->world.party.mapX == 14 && s->world.party.mapY == 18,
                                    "the original Level 11 exit reaches Level 12 at its authentic arrival square");
                                puts("PASS campaign descends from Clockwise through the Level 11 main exit to Level 12");
                                evidence->level11_main_exit = 1;
                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_ROUTE")) {
                                    dm1fd_report_frontier(s, 11);
                                    DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, 11, 12, 25),
                                        "ordinary campaign movement reaches the Level 12 four-pit control plate");
                                    for (int wait = 0; wait < 8; ++wait)
                                        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                            "native floor-plate events settle on Level 12");
                                    for (int y = 26; y <= 29; ++y) {
                                        unsigned char tile = s->world.dungeon->tiles[11].squareData[
                                            10 * s->world.dungeon->maps[11].height + y];
                                        fprintf(stderr, "LEVEL12_PLATE_TARGET 10,%d byte%02x\n", y, tile);
                                    }
                                    for (int attempt = 0; attempt < 32 &&
                                         !DM1_LATE_WALK_TO(s, 11, 19, 23); ++attempt) {
                                        int blocker = dm1fd_report_square_route_blockers(s, 11, 19, 23);
                                        DM1_LATE_REQUIRE(s, blocker >= 0 &&
                                                dm1fd_pursue_group_with_test_refill(s, 11, blocker),
                                            "ordinary movement reaches the Level 12 route blocker");
                                        int gx = -1, gy = -1;
                                        DM1_LATE_REQUIRE(s, locate_group(s, blocker, &gx, &gy, NULL) == 11,
                                            "the Level 12 route blocker retains its physical owner");
                                        int direction = gx > s->world.party.mapX ? 1 :
                                            gx < s->world.party.mapX ? 3 :
                                            gy > s->world.party.mapY ? 2 : 0;
                                        DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(s, direction) &&
                                                (s->world.things->groups[blocker].creatureType == CREATURE_TYPE_MATERIALIZER ?
                                                    dm1fd_kill_nonmaterial_with_native_des_ew(s, fb, 11, blocker) :
                                                    dm1fd_kill_group_with_practiced_fireball(s, fb, 11, blocker)),
                                            "native campaign combat clears the Level 12 Topaz room approach");
                                    }
                                    int topazApproach = DM1_LATE_WALK_TO(
                                        s, 11, 19, 23);
                                    if (!topazApproach)
                                        dm1fd_report_square_route_blockers(s, 11, 19, 23);
                                    DM1_LATE_REQUIRE(s, topazApproach && dm1fd_face_with_test_refill(s, 0),
                                        "ordinary movement reaches the Topaz Key room door approach");
                                    puts("PASS campaign reaches Level 12 pit plate and Topaz room door approach");
                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_SWITCH_ROUTE")) {
                                        DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 11, 12, 25),
                                            "ordinary movement revisits the Level 12 pit control plate");
                                        for (int wait = 0; wait < 8; ++wait)
                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                "native plate events settle before the western crossing");
                                        /* A fight on the plate can press it once more and open the pits
                                         * again: a player steps off and on. */
                                        for (int again = 0; again < 4; ++again) {
                                            static const int sideX[4] = {12, 13, 12, 11}, sideY[4] = {24, 25, 26, 25};
                                            int open = 0, stepped = 0;
                                            for (int y = 26; y <= 29; ++y)
                                                open |= s->world.dungeon->tiles[11].squareData[
                                                    10 * s->world.dungeon->maps[11].height + y] & 8u;
                                            if (!open) break;
                                            for (int side = 0; side < 4 && !stepped; ++side)
                                                stepped = dm1fd_plan_square(s, 11, sideX[side], sideY[side], NULL, 0) &&
                                                    dm1fd_walk_with_native_route_combat(s, fb, 11, sideX[side], sideY[side]);
                                            DM1_LATE_REQUIRE(s, stepped &&
                                                    dm1fd_walk_with_native_route_combat(s, fb, 11, 12, 25),
                                                "the party steps off the control plate and back");
                                            for (int wait = 0; wait < 8; ++wait)
                                                DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                    "native plate events settle after another step");
                                        }
                                        for (int y = 26; y <= 29; ++y) {
                                            unsigned char tile = s->world.dungeon->tiles[11].squareData[
                                                10 * s->world.dungeon->maps[11].height + y];
                                            DM1_LATE_REQUIRE(s, (tile >> 5) == DUNGEON_ELEMENT_PIT && !(tile & 8u),
                                                "the original control plate closes all four western crossing pits");
                                        }
                                        int switchApproach = dm1fd_walk_with_native_route_combat(
                                            s, fb, 11, 4, 29);
                                        if (!switchApproach)
                                            dm1fd_report_square_route_blockers(s, 11, 4, 29);
                                        DM1_LATE_REQUIRE(s, switchApproach && dm1fd_face_with_test_refill(s, 0),
                                            "ordinary movement reaches the southern face of the original Topaz-room switch");
                                        unsigned char *topazDoor = &s->world.dungeon->tiles[11].squareData[
                                            19 * s->world.dungeon->maps[11].height + 22];
                                        DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s,
                                                    &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                            "ordinary rendered wall input presses original sensor381");
                                        for (int wait = 0; wait < 64 && (*topazDoor & 7u); ++wait)
                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                "native sensor381 SET opens the Topaz room door");
                                        DM1_LATE_REQUIRE(s, (*topazDoor & 7u) == 0,
                                            "the western wall switch opens buttonless Door141 at 19,22");
                                        puts("PASS campaign closes the western crossing pits and opens Topaz room Door141");
                                        evidence->level12_topaz_switch = 1;
                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                            DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 11, 19, 23),
                                                "ordinary movement returns to the opened Topaz room");
                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN")) {
                                                for (int encounter = 0; encounter < 32 &&
                                                     s->world.things->groups[54].health[0]; ++encounter) {
                                                    int gx = -1, gy = -1;
                                                    int armourMap = locate_group(s, 54, &gx, &gy, NULL);
                                                    fprintf(stderr, "NATURAL_TOPAZ encounter%d armourMap%d at%d,%d HP%u party%d,%d\n",
                                                        encounter, armourMap, gx, gy, s->world.things->groups[54].health[0],
                                                        s->world.party.mapX, s->world.party.mapY);
                                                    if (armourMap < 0) {
                                                        int deferred = 0, arrivalX = -1, arrivalY = -1, arrivalMap = -1;
                                                        for (int e = 0; e < s->world.timeline.count; ++e) {
                                                            const struct TimelineEvent_Compat *event = &s->world.timeline.events[e];
                                                            if ((event->kind == TIMELINE_EVENT_MOVE_GROUP_SILENT ||
                                                                 event->kind == TIMELINE_EVENT_MOVE_GROUP_AUDIBLE) && event->aux0 == 54) {
                                                                ++deferred;
                                                                arrivalMap = event->mapIndex;
                                                                arrivalX = event->mapX;
                                                                arrivalY = event->mapY;
                                                                fprintf(stderr, "NATURAL_TOPAZ deferred kind%d map%d at%d,%d due%u now%u\n",
                                                                    event->kind, arrivalMap, arrivalX, arrivalY,
                                                                    event->fireAtTick, s->world.gameTick);
                                                            }
                                                        }
                                                        DM1_LATE_REQUIRE(s, deferred == 1 && arrivalMap == 11,
                                                            "the live detached Topaz Armour retains one native C60/C61 insertion owner");
                                                        int arrivalBlocker = dm1m4_group(s, arrivalMap, arrivalX, arrivalY);
                                                        fprintf(stderr, "NATURAL_TOPAZ arrivalBlocker%d type%d HP%u\n",
                                                            arrivalBlocker, arrivalBlocker >= 0 ?
                                                                s->world.things->groups[arrivalBlocker].creatureType : -1,
                                                            arrivalBlocker >= 0 ? s->world.things->groups[arrivalBlocker].health[0] : 0);
                                                        if (arrivalBlocker >= 0)
                                                            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(s, arrivalMap, arrivalX, arrivalY),
                                                                "ordinary route combat clears the actual group blocking the Topaz Armour's insertion");
                                                        if (!s->world.things->groups[54].health[0]) break;
                                                        if (s->world.party.mapX == arrivalX && s->world.party.mapY == arrivalY) {
                                                            static const int dx[4] = {-1, 1, 0, 0};
                                                            static const int dy[4] = {0, 0, -1, 1};
                                                            int vacated = 0;
                                                            for (int side = 0; side < 4 && !vacated; ++side) {
                                                                int x = arrivalX + dx[side], y = arrivalY + dy[side];
                                                                if (dm1fd_plan_square(s, arrivalMap, x, y, NULL, 1))
                                                                    vacated = DM1_LATE_WALK_TO(s, arrivalMap, x, y);
                                                            }
                                                            DM1_LATE_REQUIRE(s, vacated &&
                                                                    (s->world.party.mapX != arrivalX || s->world.party.mapY != arrivalY),
                                                                "ordinary movement vacates the event's actual arrival square after clearing its blocker");
                                                        }
                                                        for (int wait = 0; wait < 32; ++wait)
                                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                                "native C60/C61 retries restore the original Topaz Armour's physical owner");
                                                        continue;
                                                    }
                                                    if (armourMap == 11 && abs(gx - s->world.party.mapX) +
                                                            abs(gy - s->world.party.mapY) == 1) {
                                                        (void)dm1fd_kill_group_with_native_melee(s, fb, 11, 54);
                                                    } else if (armourMap == 11) {
                                                        static const int dx[4] = {-1, 1, 0, 0};
                                                        static const int dy[4] = {0, 0, -1, 1};
                                                        int reached = 0;
                                                        for (int side = 0; side < 4 && !reached &&
                                                             s->world.things->groups[54].health[0]; ++side)
                                                            if (dm1fd_plan_square(s, 11, gx + dx[side], gy + dy[side], NULL, 1))
                                                                reached = DM1_LATE_WALK_TO(s, 11, gx + dx[side], gy + dy[side]);
                                                    }
                                                    if (s->world.things->groups[54].health[0])
                                                        for (int wait = 0; wait < 8; ++wait)
                                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                                "native AI time lets the original Topaz Armour's approach change");
                                                }
                                            }
                                            if (s->world.things->groups[54].health[0]) {
                                                DM1_LATE_REQUIRE(s, s->world.things->groups[54].creatureType == CREATURE_TYPE_ANIMATED_ARMOUR &&
                                                        dm1fd_pursue_group_with_test_refill(s, 11, 54) &&
                                                        dm1fd_kill_group_with_native_melee(s, fb, 11, 54),
                                                    "ordinary movement and melee defeat the original Topaz-room Animated Armour");
                                            }
                                            DM1_LATE_REQUIRE(s, dm1fd_topaz_armour_lethal_melee_seen &&
                                                    !s->world.things->groups[54].health[0] &&
                                                    locate_group(s, 54, NULL, NULL, NULL) < 0,
                                                "a native lethal melee receipt and physical removal prove the original Topaz-room Armour defeat");
                                            DM1_LATE_REQUIRE(s, dm1fd_recover_floor_item(s, fb, 11, 0x2897) &&
                                                    dm1fd_inventory_has_thing(s, 0x2897) &&
                                                    key_owner_count(s, 0x2897) == 1,
                                                "ordinary floor pickup recovers the original Topaz Key exactly once");
                                            puts("PASS campaign defeats Topaz-room Armour54 and recovers original Topaz Key");
                                            evidence->topaz_key = 1;
                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_LOCK_ROUTE")) {
                                                DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 11, 5, 26) &&
                                                        dm1fd_face_with_test_refill(s, 0),
                                                    "ordinary movement reaches the south face of the original Topaz lock");
                                                struct DungeonSensor_Compat *topazLock = NULL;
                                                for (unsigned short t = head(s, 11, 5, 25), guard = 0;
                                                     t != THING_NONE && t != THING_ENDOFLIST && guard < 64;
                                                     t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t), ++guard) {
                                                    if (THING_GET_TYPE(t) != THING_TYPE_SENSOR || THING_GET_CELL(t) != 2) continue;
                                                    struct DungeonSensor_Compat *sensor = &s->world.things->sensors[THING_GET_INDEX(t)];
                                                    if (sensor->sensorType == 4 && sensor->sensorData == 186) {
                                                        DM1_LATE_REQUIRE(s, !topazLock, "the original south wall has exactly one Topaz keyhole");
                                                        topazLock = sensor;
                                                    }
                                                }
                                                DM1_LATE_REQUIRE(s, topazLock && topazLock->onceOnly &&
                                                        topazLock->targetMapX == 6 && topazLock->targetMapY == 25,
                                                    "original C004 Topaz keyhole targets the adjacent passage door");
                                                int keyHero = -1, keySlot = -1;
                                                for (int h = 0; h < s->world.party.championCount; ++h)
                                                    for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                                        if ((s->world.party.champions[h].inventory[slot] & 0x3fffu) == 0x2897) {
                                                            keyHero = h;
                                                            keySlot = slot;
                                                        }
                                                DM1_LATE_REQUIRE(s, keyHero >= 0 && keySlot >= 0 &&
                                                        dm1heal_open_inventory(s, fb, keyHero) &&
                                                        dm1heal_click_slot(s, fb, keySlot) &&
                                                        dm1heal_close_inventory(s, fb, keyHero),
                                                    "ordinary inventory input readies the recovered original Topaz Key");
                                                unsigned char *passageDoor = &s->world.dungeon->tiles[11].squareData[
                                                    6 * s->world.dungeon->maps[11].height + 25];
                                                DM1_LATE_REQUIRE(s, (*passageDoor >> 5) == DUNGEON_ELEMENT_DOOR &&
                                                        (*passageDoor & 7u) != 0 &&
                                                        M11_GameView_GetD1CWallOrnamentZone(s, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                        click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                    "rendered C004 keyhole input uses the original Topaz Key");
                                                for (int wait = 0; wait < 64 && (*passageDoor & 7u); ++wait)
                                                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s), "native Topaz lock effect advances the passage door");
                                                DM1_LATE_REQUIRE(s, (*passageDoor & 7u) == 0 && topazLock->sensorType == 0 &&
                                                        key_owner_count(s, 0x2897) == 0 &&
                                                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                                                        dm1fd_walk_with_native_route_combat(s, fb, 11, 6, 25),
                                                    "Topaz Key is consumed once and ordinary movement enters the opened original passage");
                                                puts("PASS campaign consumes original Topaz Key and crosses its passage door");
                                                evidence->topaz_lock = 1;
                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_EMERALD_KEY_ROUTE")) {
                                                    int emeraldAlreadyDefeated = dm1fd_emerald_armour_lethal_melee_seen &&
                                                        find_floor_thing(s, 11, 0x2898, NULL, NULL) &&
                                                        dm1cavern_owners(s, 0x2898) == 1;
                                                    if (!emeraldAlreadyDefeated) {
                                                        DM1_LATE_REQUIRE(s, s->world.things->groups[20].creatureType == CREATURE_TYPE_ANIMATED_ARMOUR &&
                                                                s->world.things->groups[20].health[0] > 0 &&
                                                                (s->world.things->groups[20].slot & 0x3fffu) == 0x2898 &&
                                                                M11_GameView_GetObjectIconIndexForThing(s, 0x2898) == 188 &&
                                                                dm1cavern_owners(s, 0x2898) == 1,
                                                            "the original live Armour20 carries the unique original Emerald Key");
                                                        /* Without help the fight itself goes on looking for it. */
                                                        DM1_LATE_REQUIRE(s, (dm1fd_pursue_group_with_test_refill(s, 11, 20) ||
                                                                 dm1fd_reports_hunt(s, 11, 20) ||
                                                                 dm1fd_emerald_armour_lethal_melee_seen) &&
                                                                /* Armour20 can block the way and fall during the pursuit. */
                                                                (dm1fd_emerald_armour_lethal_melee_seen ||
                                                                 dm1fd_kill_group_with_native_melee(s, fb, 11, 20)),
                                                            "ordinary movement and action UI defeat the Emerald Key Armour through native melee");
                                                    }
                                                    DM1_LATE_REQUIRE(s, dm1fd_emerald_armour_lethal_melee_seen &&
                                                            M11_GameView_GetObjectIconIndexForThing(s, 0x2898) == 188 &&
                                                            find_floor_thing(s, 11, 0x2898, NULL, NULL) &&
                                                            dm1cavern_owners(s, 0x2898) == 1,
                                                        "the original Emerald carrier has a real lethal melee receipt and its unique floor drop");
                                                    DM1_LATE_REQUIRE(s, find_floor_thing(s, 11, 0x2898, NULL, NULL) &&
                                                            dm1cavern_owners(s, 0x2898) == 1 &&
                                                            dm1fd_recover_floor_item(s, fb, 11, 0x2898) &&
                                                            dm1fd_inventory_has_thing(s, 0x2898) &&
                                                            dm1cavern_owners(s, 0x2898) == 1,
                                                        "original death/drop and rendered pickup transfer the unique Emerald Key into inventory");
                                                    puts("PASS campaign defeats original Armour20 and recovers its Emerald Key");
                                                    evidence->emerald_key = 1;
                                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_RA_KEY_ROUTE")) {
                                                        DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 11, 4, 22) &&
                                                                dm1fd_face_with_test_refill(s, 3),
                                                            "ordinary movement reaches the east face of the Emerald lock");
                                                        struct DungeonSensor_Compat *emeraldLock = &s->world.things->sensors[419];
                                                        unsigned char *emeraldDoor = &s->world.dungeon->tiles[11].squareData[
                                                            3 * s->world.dungeon->maps[11].height + 21];
                                                        DM1_LATE_REQUIRE(s, chain_has(s, 11, 3, 22, 0x4da3u) &&
                                                                emeraldLock->sensorType == 4 && emeraldLock->sensorData == 188 &&
                                                                emeraldLock->onceOnly && emeraldLock->effect == 0 &&
                                                                emeraldLock->targetMapX == 3 && emeraldLock->targetMapY == 21 &&
                                                                (*emeraldDoor >> 5) == DUNGEON_ELEMENT_DOOR && (*emeraldDoor & 7u) == 4,
                                                            "original Emerald sensor419 targets the closed original Door142");
                                                        int emeraldHero = -1, emeraldSlot = -1;
                                                        for (int h = 0; h < s->world.party.championCount; ++h)
                                                            for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                                                if ((s->world.party.champions[h].inventory[slot] & 0x3fffu) == 0x2898) {
                                                                    emeraldHero = h;
                                                                    emeraldSlot = slot;
                                                                }
                                                        DM1_LATE_REQUIRE(s, emeraldHero >= 0 && emeraldSlot >= 0 &&
                                                                dm1heal_open_inventory(s, fb, emeraldHero) &&
                                                                dm1heal_click_slot(s, fb, emeraldSlot) &&
                                                                dm1heal_close_inventory(s, fb, emeraldHero) &&
                                                                M11_GameView_GetD1CWallOrnamentZone(s, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                            "ordinary inventory and rendered keyhole input use the recovered Emerald Key");
                                                        for (int wait = 0; wait < 64 && (*emeraldDoor & 7u); ++wait)
                                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s), "native Emerald SET opens its passage door");
                                                        DM1_LATE_REQUIRE(s, (*emeraldDoor & 7u) == 0 && emeraldLock->sensorType == 0 &&
                                                                dm1cavern_owners(s, 0x2898) == 0 &&
                                                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                                                                dm1fd_walk_with_native_route_combat(s, fb, 11, 3, 21),
                                                            "Emerald Key is consumed once and ordinary movement crosses its opened original door");
                                                        puts("PASS campaign consumes original Emerald Key and crosses Door142");
                                                        DM1_LATE_REQUIRE(s, chain_has(s, 11, 1, 23, 0x28a8) &&
                                                                M11_GameView_GetObjectIconIndexForThing(s, 0x28a8) == 190 &&
                                                                dm1cavern_owners(s, 0x28a8) == 1 &&
                                                                dm1fd_walk_with_native_route_combat(s, fb, 11, 1, 22) &&
                                                                dm1fd_face_with_test_refill(s, 2),
                                                            "ordinary movement reaches the original RA Key on its north alcove face");
                                                        M11_Dm1FloorItemHostPresentationReceipt level12RaReceipt;
                                                        M11_GameView_Draw(s, fb, 320, 200);
                                                        M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&level12RaReceipt);
                                                        DM1_LATE_REQUIRE(s, level12RaReceipt.valid && !level12RaReceipt.floorItemLane &&
                                                                level12RaReceipt.destinationPixelsChanged &&
                                                                level12RaReceipt.destinationW > 0 && level12RaReceipt.destinationH > 0 &&
                                                                dm1heal_click(s, fb,
                                                                    level12RaReceipt.destinationX + level12RaReceipt.destinationW / 2,
                                                                    level12RaReceipt.destinationY + level12RaReceipt.destinationH / 2) &&
                                                                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x28a8 &&
                                                                !chain_has(s, 11, 1, 23, 0x28a8) &&
                                                                dm1cavern_owners(s, 0x28a8) == 1 &&
                                                                dm1gem_store(s, fb) &&
                                                                dm1fd_inventory_has_thing(s, 0x28a8) &&
                                                                dm1cavern_owners(s, 0x28a8) == 1,
                                                            "rendered original alcove pickup and inventory UI carry the unique original Level12 RA Key");
                                                        puts("PASS campaign recovers original Level12 RA Key after the Emerald lock");
                                                        evidence->level12_ra_key = 1;
                                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_GREEN_BUTTON_ROUTE")) {
                                                            DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 11, 21, 6) &&
                                                                    dm1fd_face_with_test_refill(s, 2),
                                                                "ordinary movement reaches the north face of the original green button");
                                                            struct DungeonSensor_Compat *greenButton = &s->world.things->sensors[115];
                                                            unsigned char *greenWall = &s->world.dungeon->tiles[11].squareData[
                                                                24 * s->world.dungeon->maps[11].height + 9];
                                                            fprintf(stderr, "LEVEL12_GREEN_BEFORE type%d once%d effect%d value%d target%d,%d chain%d wall%02x pose%d,%d,d%d\n",
                                                                greenButton->sensorType, greenButton->onceOnly, greenButton->effect, greenButton->value,
                                                                greenButton->targetMapX, greenButton->targetMapY,
                                                                chain_has(s, 11, 21, 7, 0x0c73u), *greenWall,
                                                                s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
                                                            DM1_LATE_REQUIRE(s, chain_has(s, 11, 21, 7, 0x0c73u) &&
                                                                    greenButton->sensorType == 1 && !greenButton->onceOnly &&
                                                                    greenButton->effect == 2 && greenButton->value == 1 &&
                                                                    greenButton->targetMapX == 24 && greenButton->targetMapY == 9 &&
                                                                    (*greenWall >> 5) == DUNGEON_ELEMENT_FAKEWALL && (*greenWall & 4u) != 0,
                                                                "original green C001 sensor115 targets the originally open trick wall at 24,9");
                                                            DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                    click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                                "ordinary rendered wall input presses the original green button once");
                                                            for (int wait = 0; wait < 16 && (*greenWall & 4u); ++wait)
                                                                DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s), "native green-button toggle closes its originally open target");
                                                            DM1_LATE_REQUIRE(s, (*greenWall >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                                                                    (*greenWall & 4u) == 0 && greenButton->sensorType == 1 &&
                                                                    !dm1fd_plan_square(s, 11, 24, 9, NULL, 1) &&
                                                                    dm1fd_walk_with_native_route_combat(s, fb, 11, 24, 8) &&
                                                                    dm1fd_inventory_has_thing(s, 0x28a8) &&
                                                                    dm1cavern_owners(s, 0x28a8) == 1,
                                                                "the closed target blocks movement while the original northern corridor remains reachable with the RA Key");
                                                            puts("PASS campaign presses green sensor115 and closes its original trick wall");
                                                            evidence->level12_green_button = 1;
                                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_PIT_CYCLE_ROUTE")) {
                                                                unsigned char *rearDoor = &s->world.dungeon->tiles[11].squareData[
                                                                    16 * s->world.dungeon->maps[11].height + 9];
                                                                unsigned char *pitDoor = &s->world.dungeon->tiles[11].squareData[
                                                                    18 * s->world.dungeon->maps[11].height + 10];
                                                                DM1_LATE_REQUIRE(s, (*rearDoor >> 5) == DUNGEON_ELEMENT_DOOR && (*rearDoor & 7u) == 0 &&
                                                                        (*pitDoor >> 5) == DUNGEON_ELEMENT_DOOR && (*pitDoor & 7u) == 4 &&
                                                                        dm1fd_walk_with_native_route_combat(s, fb, 11, 16, 9) &&
                                                                        dm1fd_walk_with_native_route_combat(s, fb, 11, 18, 9) &&
                                                                        dm1fd_face_with_test_refill(s, 1),
                                                                    "ordinary movement crosses the initially open rear door and reaches the west face of the pit controls");
                                                                struct DungeonSensor_Compat *seed = &s->world.things->sensors[332];
                                                                struct DungeonSensor_Compat *rotation = &s->world.things->sensors[341];
                                                                struct DungeonSensor_Compat *front = &s->world.things->sensors[342];
                                                                struct DungeonSensor_Compat *rear = &s->world.things->sensors[343];
                                                                DM1_LATE_REQUIRE(s, chain_has(s, 11, 19, 9, 0xcd4cu) &&
                                                                        chain_has(s, 11, 19, 9, 0xcd55u) &&
                                                                        chain_has(s, 11, 19, 9, 0xcd56u) &&
                                                                        chain_has(s, 11, 19, 9, 0xcd57u) &&
                                                                        seed->sensorType == 1 && seed->onceOnly && seed->effect == 1 && seed->value == 1 &&
                                                                        !seed->localEffect && seed->targetMapX == 19 && seed->targetMapY == 11 &&
                                                                        rotation->sensorType == 1 && rotation->onceOnly && rotation->localEffect && rotation->localMultiple == 1 &&
                                                                        front->sensorType == 1 && front->onceOnly && front->effect == 0 &&
                                                                        front->targetMapX == 18 && front->targetMapY == 10 &&
                                                                        rear->sensorType == 1 && rear->onceOnly && rear->effect == 1 &&
                                                                        rear->targetMapX == 16 && rear->targetMapY == 9,
                                                                    "four original C001 controls seed the pit bank, rotate their local chain, open the front door and close the rear door");
                                                                DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                        click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                                    "one ordinary rendered red-button click activates the four original west-face controls");
                                                                for (int wait = 0; wait < 64 &&
                                                                     ((*pitDoor & 7u) != 0 || (*rearDoor & 7u) != 4); ++wait)
                                                                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s), "native front/rear door effects advance after the pit-control click");
                                                                DM1_LATE_REQUIRE(s, (*pitDoor & 7u) == 0 && (*rearDoor & 7u) == 4 &&
                                                                        seed->sensorType == 0 && rotation->sensorType == 0 &&
                                                                        front->sensorType == 0 && rear->sensorType == 0,
                                                                    "the once-only controls retire, front Door115 opens and rear Door117 closes");
                                                                static const int movingPits[4][2] = {{15,11},{16,11},{16,12},{15,12}};
                                                                unsigned seen = 0, firstCycle[8] = {0};
                                                                for (int sample = 0; sample < 16; ++sample) {
                                                                    unsigned mask = 0;
                                                                    for (int pit = 0; pit < 4; ++pit) {
                                                                        unsigned char square = s->world.dungeon->tiles[11].squareData[
                                                                            movingPits[pit][0] * s->world.dungeon->maps[11].height + movingPits[pit][1]];
                                                                        DM1_LATE_REQUIRE(s, (square >> 5) == DUNGEON_ELEMENT_PIT, "the four original moving-pit squares retain their pit type");
                                                                        if (square & 8u) mask |= 1u << pit;
                                                                    }
                                                                    fprintf(stderr, "LEVEL12_PIT_CYCLE sample%d tick%u mask%x\n", sample, s->world.gameTick, mask);
                                                                    DM1_LATE_REQUIRE(s, mask && !(mask & (mask - 1)), "the native pit-bank output keeps exactly one of the four pits open");
                                                                    if (sample < 8) firstCycle[sample] = mask;
                                                                    else DM1_LATE_REQUIRE(s, mask == firstCycle[sample - 8], "native feedback repeats the original eight-tick pit cycle");
                                                                    seen |= mask;
                                                                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s), "native C005 feedback and delayed pit events continue normally");
                                                                }
                                                                /* ReDMCSB TIMELINE.C F0248:1268-1309 advances the
                                                                 * gate's Gray masks 0,1,3,2. Original C005 rows337-340
                                                                 * map those to NW,NE,SE,SW, each for two ticks. */
                                                                static const unsigned expectedPitCycle[8] = {1,1,2,2,4,4,8,8};
                                                                int phaseMatched = 0;
                                                                for (int offset = 0; offset < 8; ++offset) {
                                                                    int match = 1;
                                                                    for (int sample = 0; sample < 8; ++sample)
                                                                        if (firstCycle[sample] != expectedPitCycle[(offset + sample) & 7]) match = 0;
                                                                    phaseMatched |= match;
                                                                }
                                                                DM1_LATE_REQUIRE(s, phaseMatched, "the original one-open pit rotates NW, NE, SE, SW with two ticks per position");
                                                                DM1_LATE_REQUIRE(s, seen == 15u && dm1fd_inventory_has_thing(s, 0x28a8) &&
                                                                        dm1cavern_owners(s, 0x28a8) == 1,
                                                                    "all four native pit phases were observed while retaining the unique original RA Key");
                                                                puts("PASS campaign red button opens Door115, closes Door117 and starts the original moving-pit cycle");
                                                                evidence->level12_pit_cycle = 1;
                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_MASTER_KEY_ROUTE")) {
                                                                    DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 11, 18, 12) &&
                                                                            dm1fd_walk_with_native_route_combat(s, fb, 11, 17, 12) &&
                                                                            dm1fd_face_with_test_refill(s, 3),
                                                                        "ordinary movement stages on the safe eastern floor facing the lower pit row");
                                                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN")) {
                                                                        dm1fd_refill_stamina_for_bridge = 1;
                                                                        refill_party_for_test(s);
                                                                        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                                                                            "test-only stamina assistance lets the native F0309 refresh derive late carrying capacity");
                                                                        fprintf(stderr, "NATURAL_BRIDGE_ASSIST stamina refills enabled; wounds and movement timers unchanged\n");
                                                                        DM1_LATE_REQUIRE(s, dm1_pc34_share_carried_load_real(s, fb, "BRIDGE"),
                                                                            "ordinary three-champion inventory sharing prepares the natural moving-pit crossing");
                                                                    } else {
                                                                        DM1_LATE_REQUIRE(s, dm1_pc34_share_carried_load_real(s, fb, "BRIDGE"),
                                                                            "ordinary inventory input balances actual carried load across the recruited party");
                                                                    }
                                                                    DM1_LATE_REQUIRE(s, dm1_pc34_lighten_bridge_load_real(s, fb),
                                                                        "surplus carried weight is left on safe floor before the timed crossing");
                                                                    /* Measure the actual accepted-input interval on safe floor,
                                                                     * retaining F0310 load/wounds/boots and native cooldowns. */
                                                                    DM1_LATE_REQUIRE(s, dm1fd_input_with_test_refill(s, M12_MENU_INPUT_DOWN) &&
                                                                            pose(s, 11, 18, 12, 3), "native backward input measures the first safe-floor movement");
                                                                    uint32_t firstMoveTick = s->world.gameTick;
                                                                    DM1_LATE_REQUIRE(s, dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                                                                            pose(s, 11, 17, 12, 3), "native forward input returns to the real bridge staging floor");
                                                                    unsigned movementInterval = s->world.gameTick - firstMoveTick;
                                                                    fprintf(stderr, "LEVEL12_BRIDGE_SPEED interval%u gate%d tick%u\n", movementInterval,
                                                                        s->dm1V1MovementPipeline.disabledMovementTicks, s->world.gameTick);
                                                                    for (int h = 0; h < s->world.party.championCount; ++h)
                                                                        fprintf(stderr, "LEVEL12_BRIDGE_HERO hero%d load%u max%u wounds%04x stamina%d/%d\n", h,
                                                                            s->world.party.champions[h].load, s->world.party.champions[h].maxLoad,
                                                                            s->world.party.champions[h].wounds, s->world.party.champions[h].stamina.current,
                                                                            s->world.party.champions[h].stamina.maximum);
                                                                    DM1_LATE_REQUIRE(s, movementInterval >= 1 && movementInterval <= 3,
                                                                        "the genuinely carried load and wounds allow a source-timed lower-row crossing");
                                                                    unsigned launchMask = movementInterval <= 2 ? 1u : 8u;
                                                                    int ready = 0;
                                                                    unsigned previousMask = launchMask;
                                                                    for (int wait = 0; wait < 64; ++wait) {
                                                                        unsigned mask = 0;
                                                                        for (int pit = 0; pit < 4; ++pit)
                                                                            if (s->world.dungeon->tiles[11].squareData[
                                                                                    movingPits[pit][0] * s->world.dungeon->maps[11].height + movingPits[pit][1]] & 8u)
                                                                                mask |= 1u << pit;
                                                                        if (mask == launchMask && previousMask != launchMask &&
                                                                            !s->dm1V1MovementPipeline.disabledMovementTicks &&
                                                                            !s->dm1V1MovementPipeline.projectileDisabledMovementTicks) { ready = 1; break; }
                                                                        previousMask = mask;
                                                                        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s) && pose(s, 11, 17, 12, 3),
                                                                            "native feedback reaches the safe launch phase while the party waits on floor");
                                                                    }
                                                                    DM1_LATE_REQUIRE(s, ready, "the actual pit cycle and movement locks admit a safe native launch");
                                                                    static const int bridgeSteps[3][2] = {{16,12},{15,12},{14,12}};
                                                                    for (int step = 0; step < 3; ++step) {
                                                                        for (int wait = 0; wait < 64 &&
                                                                             (s->dm1V1MovementPipeline.disabledMovementTicks ||
                                                                              s->dm1V1MovementPipeline.projectileDisabledMovementTicks); ++wait)
                                                                            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s) &&
                                                                                    pose(s, 11, step ? bridgeSteps[step - 1][0] : 17, 12, 3),
                                                                                "the live cooldown expires without a pit opening beneath the party");
                                                                        unsigned char target = s->world.dungeon->tiles[11].squareData[
                                                                            bridgeSteps[step][0] * s->world.dungeon->maps[11].height + bridgeSteps[step][1]];
                                                                        if (step < 2) DM1_LATE_REQUIRE(s, (target >> 5) == DUNGEON_ELEMENT_PIT && !(target & 8u),
                                                                            "the next actual bridge pit is closed before the ordinary move");
                                                                        uint32_t before = s->world.gameTick;
                                                                        DM1_LATE_REQUIRE(s, dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                                                                                pose(s, 11, bridgeSteps[step][0], bridgeSteps[step][1], 3),
                                                                            "source-gated native steps cross the live lower pit row without a fall");
                                                                        fprintf(stderr, "LEVEL12_BRIDGE_STEP step%d tick%u->%u pose%d:%d,%d,d%d\n", step,
                                                                            before, s->world.gameTick, s->world.party.mapIndex, s->world.party.mapX,
                                                                            s->world.party.mapY, s->world.party.direction);
                                                                    }
                                                                    puts("PASS campaign crosses the live moving-pit bank with native movement timing");
                                                                    DM1_LATE_REQUIRE(s, chain_has(s, 11, 11, 12, 0x2913) &&
                                                                            M11_GameView_GetObjectIconIndexForThing(s, 0x2913) == 191 &&
                                                                            dm1cavern_owners(s, 0x2913) == 1 &&
                                                                            dm1fd_walk_with_native_route_combat(s, fb, 11, 13, 12) &&
                                                                            dm1fd_walk_with_native_route_combat(s, fb, 11, 12, 12) &&
                                                                            dm1fd_face_with_test_refill(s, 3),
                                                                        "ordinary movement reaches the east face of the original Master Key alcove");
                                                                    M11_Dm1FloorItemHostPresentationReceipt masterReceipt;
                                                                    M11_GameView_Draw(s, fb, 320, 200);
                                                                    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&masterReceipt);
                                                                    DM1_LATE_REQUIRE(s, masterReceipt.valid && !masterReceipt.floorItemLane &&
                                                                            masterReceipt.destinationPixelsChanged && masterReceipt.destinationW > 0 && masterReceipt.destinationH > 0 &&
                                                                            dm1heal_click(s, fb, masterReceipt.destinationX + masterReceipt.destinationW / 2,
                                                                                masterReceipt.destinationY + masterReceipt.destinationH / 2) &&
                                                                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2913 &&
                                                                            !chain_has(s, 11, 11, 12, 0x2913) && dm1cavern_owners(s, 0x2913) == 1 &&
                                                                            dm1gem_store(s, fb) && dm1fd_inventory_has_thing(s, 0x2913) &&
                                                                            dm1cavern_owners(s, 0x2913) == 1,
                                                                        "rendered original alcove pickup stows the unique original Master Key");
                                                                    fprintf(stderr, "LEVEL12_MASTER_RA level9Carried%d owners%d level12Carried%d owners%d\n",
                                                                        dm1fd_inventory_has_thing(s, 0x2850), dm1cavern_owners(s, 0x2850),
                                                                        dm1fd_inventory_has_thing(s, 0x28a8), dm1cavern_owners(s, 0x28a8));
                                                                    puts("PASS campaign recovers the original Master Key after the live pit crossing");
                                                                    evidence->master_key = 1;
                                                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL13_ENTRY_ROUTE")) {
                                                                        DM1_LATE_REQUIRE(s, dm1fd_walk_with_native_route_combat(s, fb, 11, 10, 11) &&
                                                                                dm1fd_face_with_test_refill(s, 2),
                                                                            "ordinary movement reaches the north approach of the original southern-facing down stair");
                                                                        unsigned char exitStair = s->world.dungeon->tiles[11].squareData[
                                                                            10 * s->world.dungeon->maps[11].height + 12];
                                                                        struct PartyState_Compat predictedExit = s->world.party;
                                                                        struct StairsTransitionResult_Compat predictedStair;
                                                                        predictedExit.mapX = 10;
                                                                        predictedExit.mapY = 12;
                                                                        DM1_LATE_REQUIRE(s, (exitStair >> 5) == DUNGEON_ELEMENT_STAIRS && !(exitStair & 4u) &&
                                                                                F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon, &predictedExit, &predictedStair) &&
                                                                                predictedStair.toMapIndex == 12 && predictedStair.newMapX == 5 &&
                                                                                predictedStair.newMapY == 2 && predictedStair.newDirection == 2,
                                                                            "original stair offsets and orientation predict the ordinary Level13 arrival");
                                                                        /* CLIKMENU.C F0364:135-139 lands on the target
                                                                         * stairs facing F0155's exit direction. Walking off
                                                                         * is a separate F0366 input, with no direction flip. */
                                                                        DM1_LATE_REQUIRE(s, dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                                                                                pose(s, 12, 5, 2, 2) &&
                                                                                dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                                                                                pose(s, 12, 5, 3, 2) &&
                                                                                dm1fd_inventory_has_thing(s, 0x2913) && dm1cavern_owners(s, 0x2913) == 1 &&
                                                                                dm1fd_inventory_has_thing(s, 0x28a8) && dm1cavern_owners(s, 0x28a8) == 1,
                                                                            "ordinary northern stair descent reaches original Level13 arrival carrying Master and Level12 RA Keys");
                                                                        puts("PASS campaign descends the ordinary Level12 northern stair to Level13 with the Master Key");
                                                                        evidence->level13_entry = 1;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            puts("PASS campaign Magnifier pickup and ordinary Level 11 Clockwise entrance");
            return 1;
        }
        for (int attempt = 0; attempt < 16 &&
             !DM1_LATE_WALK_TO(s, 9, 20, 22); ++attempt) {
            int blocker = dm1fd_report_square_route_blockers(s, 9, 20, 22);
            int adjacent = blocker >= 0 &&
                dm1fd_pursue_group_with_test_refill(s, 9, blocker);
            for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                    "native campaign ticks allow the blocking group to approach");
                /* Pursuit advances the live world. A different
                 * group can enter the route before the original
                 * blocker becomes adjacent; select from the new
                 * party position instead of chasing stale data. */
                int currentBlocker = dm1fd_report_square_route_blockers(
                    s, 9, 20, 22);
                if (currentBlocker >= 0) blocker = currentBlocker;
                adjacent = dm1fd_pursue_group_with_test_refill(s, 9, blocker);
            }
            DM1_LATE_REQUIRE(s, adjacent && dm1fd_kill_group_with_practiced_fireball(
                        s, fb, 9, blocker),
                "native campaign combat clears a reachable group on the return route carrying the Skeleton Key");
        }
        int centralApproach = DM1_LATE_WALK_TO(s, 9, 20, 22);
        if (!centralApproach)
            dm1fd_report_square_route_blockers(s, 9, 20, 22);
        DM1_LATE_REQUIRE(s, centralApproach &&
                dm1fd_face_with_test_refill(s, 3),
            "ordinary campaign movement returns to the central Skeleton Key lock");
        int skeletonHero = -1, skeletonSlot = -1;
        for (int hero = 0; hero < s->world.party.championCount; ++hero)
            for (int slot = CHAMPION_SLOT_BACKPACK_1;
                 slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                if ((s->world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x28a5) {
                    skeletonHero = hero;
                    skeletonSlot = slot;
                }
        DM1_LATE_REQUIRE(s, skeletonHero >= 0 && skeletonSlot >= 0 &&
                dm1heal_open_inventory(s, fb, skeletonHero) &&
                dm1heal_click_slot(s, fb, skeletonSlot) &&
                dm1heal_close_inventory(s, fb, skeletonHero) &&
                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x28a5,
            "ordinary inventory input readies the campaign's original Skeleton Key");
        unsigned char *centralWall = &s->world.dungeon->tiles[9].squareData[
            19 * s->world.dungeon->maps[9].height + 23];
        DM1_LATE_REQUIRE(s, M11_GameView_GetD1CWallOrnamentZone(s,
                    &zoneX, &zoneY, &zoneW, &zoneH) &&
                click(s, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
            "ordinary rendered keyhole input uses the campaign Skeleton Key");
        for (int wait = 0; wait < 16 && !(*centralWall & 4u); ++wait)
            DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                "native central keyhole SET opens the stair passage");
        DM1_LATE_REQUIRE(s, (*centralWall & 4u) && key_owner_count(s, 0x28a5) == 0 &&
                DM1_LATE_WALK_TO(s, 9, 18, 23) &&
                dm1fd_face_with_test_refill(s, 2) &&
                dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                pose(s, 10, 18, 24, 2),
            "ordinary campaign movement leaves Level 10 through its central stair to Level 11");
        evidence->level10_zoooom = 1;
        puts("PASS campaign Skeleton Key recovery, central lock and Level 11 descent");
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_ARRIVAL_CENSUS")) {
            dm1fd_report_frontier(s, 10);
            dm1fd_report_down_stair_blockers(s, 10, 11);
            DM1_LATE_REQUIRE(s, dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                    pose(s, 10, 18, 25, 2) &&
                    dm1fd_input_with_test_refill(s, M12_MENU_INPUT_UP) &&
                    pose(s, 11, 8, 16, 2),
                "ordinary campaign movement follows the central stair shaft through Level 11 to Level 12");
            puts("PASS campaign central stair shaft reaches Level 12; Level 11 main puzzles remain separate");
        }
        puts("PASS campaign leaves Zoooom through its southern exit");
        return 1;
    }
    DM1_LATE_REQUIRE(s, dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_STRAFE_LEFT, 2) &&
            pose(s, 9, 24, 17, 1),
            "tick-timed ordinary M11 movement reaches the east side of the Zoooom loop");
    DM1_LATE_REQUIRE(s, dm1fd_input_ticks_with_test_refill(s, M12_MENU_INPUT_UP, 0) &&
            pose(s, 9, 25, 17, 1),
            "ordinary M11 movement steps off beside the original Zoooom treasure");
                                                                puts("PASS campaign crosses east Key of B door and Zoooom to the treasure square");
                                                                evidence->level10_east_plate = 1;
                                                                return 1;
                                                            }
                                                            int branchReturned =
                                                                DM1_LATE_WALK_TO(
                                                                    s, 9, 2, 10);
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB return to first lock approach success%d pose%d,%d,d%d resetPadRoute%d\n",
                                                                branchReturned, s->world.party.mapX,
                                                                s->world.party.mapY,
                                                                s->world.party.direction,
                                                                dm1fd_plan_square(s, 9, 7, 13,
                                                                    NULL, 1));
                                                            DM1_LATE_REQUIRE(s, branchReturned &&
                                                                    key_owner_count(s, 0x2853) == 1 &&
                                                                    DM1_LATE_WALK_TO(
                                                                        s, 9, 7, 13),
                                                                "ordinary movement reaches the Snake reset teleporter approach while retaining the second Key of B");
                                                            DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(s, 1) &&
                                                                    dm1fd_input_with_test_refill(
                                                                        s, M12_MENU_INPUT_UP) &&
                                                                    s->world.party.mapIndex == 9 &&
                                                                    s->world.party.mapX == 14 &&
                                                                    s->world.party.mapY == 12 &&
                                                                    key_owner_count(s, 0x2853) == 1,
                                                                "ordinary movement activates the Snake reset teleporter and preserves the second Key of B");
                                                            DM1_LATE_REQUIRE(s, DM1_LATE_WALK_TO(
                                                                        s, 9, 15, 12) &&
                                                                    dm1fd_face_with_test_refill(s, 1) &&
                                                                    dm1fd_input_with_test_refill(
                                                                        s, M12_MENU_INPUT_UP) &&
                                                                    pose(s, 8, 14, 17, 1) &&
                                                                    key_owner_count(s, 0x2853) == 1,
                                                                "ordinary stair input returns from the Snake reset landing to Level 9 with the second Key of B");
                                                            puts("PASS second Key of B retained across the original Snake reset and return stair");
                                                            int door97Approach =
                                                                DM1_LATE_WALK_TO(
                                                                    s, 8, 7, 23);
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB returned Level9 Door97 approach%d terrain%d pose%d,%d,d%d\n",
                                                                door97Approach,
                                                                dm1fd_plan_square(s, 8, 7, 23,
                                                                    NULL, 1),
                                                                s->world.party.mapX,
                                                                s->world.party.mapY,
                                                                s->world.party.direction);
                                                            if (!door97Approach) {
                                                                int blockerX = -1, blockerY = -1;
                                                                int blockerMap = locate_group(s, 59,
                                                                    &blockerX, &blockerY, NULL);
                                                                fprintf(stderr,
                                                                    "LEVEL10_KEYB Door97 corridor group59 map%d at%d,%d type%d hp%u\n",
                                                                    blockerMap, blockerX, blockerY,
                                                                    s->world.things->groups[59].creatureType,
                                                                    s->world.things->groups[59].health[0]);
                                                                if (blockerMap == 8 &&
                                                                    dm1fd_pursue_group_with_test_refill(
                                                                        s, 8, 59)) {
                                                                    DM1_LATE_REQUIRE(s, dm1fd_kill_group_with_practiced_fireball(
                                                                                s, fb, 8, 59) &&
                                                                            locate_group(s, 59, NULL,
                                                                                NULL, NULL) < 0,
                                                                        "native Level 9 Lo Ful Ir combat clears live corridor group59");
                                                                    door97Approach =
                                                                        DM1_LATE_WALK_TO(
                                                                            s, 8, 7, 23);
                                                                    fprintf(stderr,
                                                                        "LEVEL10_KEYB Door97 approach after group59 combat%d pose%d,%d,d%d\n",
                                                                        door97Approach,
                                                                        s->world.party.mapX,
                                                                        s->world.party.mapY,
                                                                        s->world.party.direction);
                                                                }
                                                                if (!door97Approach) {
                                                                    int rusterX = -1, rusterY = -1;
                                                                    int rusterMap = locate_group(s, 57,
                                                                        &rusterX, &rusterY, NULL);
                                                                    fprintf(stderr,
                                                                        "LEVEL10_KEYB Door97 corridor group57 map%d at%d,%d type%d hp%u\n",
                                                                        rusterMap, rusterX, rusterY,
                                                                        s->world.things->groups[57].creatureType,
                                                                        s->world.things->groups[57].health[0]);
                                                                    if (rusterMap == 8 &&
                                                                        dm1fd_pursue_group_with_test_refill(
                                                                            s, 8, 57)) {
                                                                        DM1_LATE_REQUIRE(s, dm1fd_kill_group_with_practiced_fireball(
                                                                                    s, fb, 8, 57) &&
                                                                                locate_group(s, 57, NULL,
                                                                                    NULL, NULL) < 0,
                                                                            "native Level 9 Lo Ful Ir combat clears live corridor group57");
                                                                        door97Approach =
                                                                            DM1_LATE_WALK_TO(
                                                                                s, 8, 7, 23);
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB Door97 approach after group57 combat%d pose%d,%d,d%d\n",
                                                                            door97Approach,
                                                                            s->world.party.mapX,
                                                                            s->world.party.mapY,
                                                                            s->world.party.direction);
                                                                    }
                                                                }
                                                            }
                                                            if (door97Approach &&
                                                                dm1fd_face_with_test_refill(s, 1) &&
                                                                click(s, 167, 81)) {
                                                                unsigned char *door97 =
                                                                    &s->world.dungeon->tiles[8].squareData[
                                                                        8 * s->world.dungeon->maps[8].height + 23];
                                                                for (int tick = 0; tick < 64 &&
                                                                     (*door97 & 7u); ++tick)
                                                                    DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(
                                                                                s),
                                                                        "native Level 9 Door97 button event advances");
                                                                if ((*door97 & 7u) == 0u) {
                                                                    puts("PASS returned Level9 campaign opens original Door97 with its rendered button");
                                                                    (void)DM1_LATE_WALK_TO(
                                                                        s, 8, 10, 23);
                                                                }
                                                            }
                                                            if (!door97Approach)
                                                                dm1fd_report_square_route_blockers(
                                                                    s, 8, 7, 23);
                                                            int altStairDirection = 0;
                                                            int altStairApproach =
                                                                DM1_LATE_WALK_TO(
                                                                    s, 8, 16, 28);
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB Level9 alternate stair approach%d plans%d/%d pose%d:%d,%d,d%d\n",
                                                                altStairApproach,
                                                                dm1fd_plan_square(s, 8, 16, 28,
                                                                    NULL, 0),
                                                                dm1fd_plan_square(s, 8, 16, 28,
                                                                    NULL, 1),
                                                                s->world.party.mapIndex,
                                                                s->world.party.mapX,
                                                                s->world.party.mapY,
                                                                s->world.party.direction);
                                                            if (!altStairApproach &&
                                                                locate_group(s, 73,
                                                                    NULL, NULL, NULL) == 8) {
                                                                int pursued =
                                                                    dm1fd_pursue_group_with_test_refill(
                                                                        s, 8, 73);
                                                                fprintf(stderr,
                                                                    "LEVEL10_KEYB group73 Ruster pursuit%d pose%d,%d,d%d\n",
                                                                    pursued,
                                                                    s->world.party.mapX,
                                                                    s->world.party.mapY,
                                                                    s->world.party.direction);
                                                                if (pursued) {
                                                                    DM1_LATE_REQUIRE(s, dm1fd_kill_group_with_practiced_fireball(
                                                                                s, fb, 8, 73) &&
                                                                            locate_group(s, 73,
                                                                                NULL, NULL, NULL) < 0,
                                                                        "native Level 9 combat clears group73 guarding the alternate stair route");
                                                                    int crossedEntryWall =
                                                                        DM1_LATE_WALK_TO(
                                                                            s, 8, 8, 31);
                                                                    fprintf(stderr,
                                                                        "LEVEL10_KEYB entry fakewall route%d pose%d,%d,d%d tile%02x\n",
                                                                        crossedEntryWall,
                                                                        s->world.party.mapX,
                                                                        s->world.party.mapY,
                                                                        s->world.party.direction,
                                                                        s->world.dungeon->tiles[8].squareData[
                                                                            8 * s->world.dungeon->maps[8].height + 30]);
                                                                    static const int stairApproaches[][3] = {
                                                                        {16, 28, 0}, {16, 26, 2},
                                                                        {15, 27, 1}, {17, 27, 3}
                                                                    };
                                                                    altStairApproach = 0;
                                                                    for (size_t side = 0;
                                                                         side < sizeof(stairApproaches) /
                                                                                    sizeof(stairApproaches[0]);
                                                                         ++side) {
                                                                        int sx = stairApproaches[side][0];
                                                                        int sy = stairApproaches[side][1];
                                                                        int terrain = dm1fd_plan_square(
                                                                            s, 8, sx, sy,
                                                                            NULL, 1);
                                                                        int live = dm1fd_plan_square(
                                                                            s, 8, sx, sy,
                                                                            NULL, 0);
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB stair approach %d,%d terrain%d live%d tile%02x\n",
                                                                            sx, sy, terrain, live,
                                                                            s->world.dungeon->tiles[8].squareData[
                                                                                sx * s->world.dungeon->maps[8].height + sy]);
                                                                        if (DM1_LATE_WALK_TO(
                                                                                s, 8, sx, sy)) {
                                                                            altStairApproach = 1;
                                                                            altStairDirection = stairApproaches[side][2];
                                                                            break;
                                                                        }
                                                                    }
                                                                    fprintf(stderr,
                                                                        "LEVEL10_KEYB alternate stair after group73 approach%d pose%d,%d,d%d\n",
                                                                        altStairApproach,
                                                                        s->world.party.mapX,
                                                                        s->world.party.mapY,
                                                                        s->world.party.direction);
                                                                    DM1_LATE_REQUIRE(s, altStairApproach,
                                                                        "native group73 combat and ordinary movement reach the alternate stair approach");
                                                                }
                                                            }
                                                            if (altStairApproach) {
                                                                DM1_LATE_REQUIRE(s, dm1fd_face_with_test_refill(
                                                                            s, altStairDirection) &&
                                                                        dm1fd_input_with_test_refill(
                                                                            s, M12_MENU_INPUT_UP) &&
                                                                        pose(s, 9, 18, 22, 2) &&
                                                                        key_owner_count(s, 0x2853) == 1,
                                                                    "ordinary stair input enters Level 10 with the second Key of B retained");
                                                                puts("PASS natural Level9 alternate stair entry retains the second Key of B");
                                                                int eastLockTerrain = dm1fd_plan_square(
                                                                    s, 9, 19, 12, NULL, 1);
                                                                int eastLockLive = dm1fd_plan_square(
                                                                    s, 9, 19, 12, NULL, 0);
                                                                int eastLockApproach =
                                                                    DM1_LATE_WALK_TO(
                                                                        s, 9, 19, 12) &&
                                                                    dm1fd_face_with_test_refill(
                                                                        s, 0);
                                                                fprintf(stderr,
                                                                    "LEVEL10_KEYB natural east keyhole approach%d pose%d:%d,%d,d%d\n",
                                                                    eastLockApproach,
                                                                    s->world.party.mapIndex,
                                                                    s->world.party.mapX,
                                                                    s->world.party.mapY,
                                                                    s->world.party.direction);
                                                                if (eastLockApproach) {
                                                                    int keyHero = -1, keySlot = -1;
                                                                    for (int hero = 0;
                                                                         hero < s->world.party.championCount;
                                                                         ++hero)
                                                                        for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                                                             slot <= CHAMPION_SLOT_BACKPACK_17;
                                                                             ++slot)
                                                                            if ((s->world.party.champions[hero].inventory[slot] &
                                                                                 0x3fffu) == 0x2853) {
                                                                                keyHero = hero;
                                                                                keySlot = slot;
                                                                            }
                                                                    DM1_LATE_REQUIRE(s, keyHero >= 0 && keySlot >= 0 &&
                                                                            dm1heal_open_inventory(s,
                                                                                fb, keyHero) &&
                                                                            dm1heal_click_slot(s,
                                                                                fb, keySlot) &&
                                                                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                                s) & 0x3fffu) == 0x2853 &&
                                                                            dm1heal_close_inventory(s,
                                                                                fb, keyHero),
                                                                        "ordinary inventory input readies the second Key of B for the eastward lock");
                                                                    unsigned char *eastKeyDoor =
                                                                        &s->world.dungeon->tiles[9].squareData[
                                                                            20 * s->world.dungeon->maps[9].height + 12];
                                                                    DM1_LATE_REQUIRE(s, (*eastKeyDoor & 7u) == 4u &&
                                                                            M11_GameView_GetD1CWallOrnamentZone(
                                                                                s, &zoneX, &zoneY,
                                                                                &zoneW, &zoneH) &&
                                                                            click(s,
                                                                                zoneX + zoneW / 2,
                                                                                33 + zoneY + zoneH / 2),
                                                                        "rendered wall lock sensor295 uses the second Key of B");
                                                                    for (int tick = 0; tick < 16 &&
                                                                         (*eastKeyDoor & 7u); ++tick)
                                                                        DM1_LATE_REQUIRE(s, dm1fd_test_refill_idle_tick(
                                                                                    s),
                                                                            "native east Key of B door event advances");
                                                                    DM1_LATE_REQUIRE(s, (*eastKeyDoor & 7u) == 0u &&
                                                                            key_owner_count(s, 0x2853) == 0 &&
                                                                            dm1fd_input_with_test_refill(
                                                                                s,
                                                                                M12_MENU_INPUT_TURN_RIGHT) &&
                                                                            dm1fd_input_with_test_refill(
                                                                                s, M12_MENU_INPUT_UP) &&
                                                                            pose(s, 9, 20, 12, 1),
                                                                        "ordinary M11 movement crosses the eastward second Key of B door");
                                                                    puts("PASS natural second Key of B east door entry");
                                                                }
                                                                int door125Live =
                                                                    dm1fd_plan_square(s, 9, 8, 23,
                                                                        NULL, 0);
                                                                int door125Terrain =
                                                                    dm1fd_plan_square(s, 9, 8, 23,
                                                                        NULL, 1);
                                                                fprintf(stderr,
                                                                    "LEVEL10_KEYB Door125 approach from alternate landing live%d terrain%d group125Map%d pose%d,%d,d%d\n",
                                                                    door125Live, door125Terrain,
                                                                    locate_group(s, 125, NULL,
                                                                        NULL, NULL),
                                                                    s->world.party.mapX,
                                                                    s->world.party.mapY,
                                                                    s->world.party.direction);
                                                            }
                                                            puts("PASS natural Wizard Eye approach, native combat and second Key of B recovery");
                                                        } else {
                                                            fprintf(stderr,
                                                                "LEVEL10_KEYB live Wizard Eye remains at%d,%d; natural approach blocked at%d,%d,d%d\n",
                                                                wizardX, wizardY, s->world.party.mapX,
                                                                s->world.party.mapY,
                                                                s->world.party.direction);
                                                        }
                                                        puts("PASS continuous campaign to first Key of B, native lock and branch entry");
                                                        return 1;
                                                    }
    return 1;
dm1_late_route_fail:
    return 0;
}

#undef DM1_LATE_WALK_TO
#undef DM1_LATE_REQUIRE
#endif
