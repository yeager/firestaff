/* Verified natural continuation from the original Iron-hand endpoint.
 * Campaign replay reaches both real locks, defeats both original Screamers
 * and obtains the next original Gold through ordinary input.
 * No pose, Thing, statistic, AI, formation or RNG writes.
 * MOVESENS.C F0275/F0272 owns the original Iron/Solid locks;
 * MENU.C F0407:1265 aims using the acting champion's actual Direction;
 * F0402:1031 requires an unblocked front-row attacker. IAIDO uses his own
 * original Katana action set, SLASH28 through action icon1/menu row0. */
#ifndef DM1_PC34_IRON_SOLID_SCREAMER_ROUTE_REAL_H
#define DM1_PC34_IRON_SOLID_SCREAMER_ROUTE_REAL_H
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"

#define IRON_REQUIRE(expression, claim)                                                           \
    do {                                                                                         \
        if (!(expression)) {                                                                     \
            fprintf(stderr, "Iron/Solid/Screamer route: %s at %d:(%d,%d,d%d)\n", claim,            \
                    s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,              \
                    s->world.party.direction);                                                    \
            return 0;                                                                            \
        }                                                                                        \
    } while (0)

static int dm1iron_party_alive(const M11_GameViewState *s)
{
    if (s->partyDead || s->world.partyDead || s->world.party.championCount != 3) return 0;
    for (int i = 0; i < 3; ++i)
        if (!s->world.party.champions[i].present || s->world.party.champions[i].hp.current <= 0)
            return 0;
    return 1;
}

/* MENU.C F0402:1031-1039 uses the actor's Direction, not the party's.
 * Back-right checks the previous cell; back-left checks the next cell.
 * This read-only planning gate never moves a champion or ignores a blocker. */
static int dm1iron_actor_can_reach(const M11_GameViewState *s)
{
    const struct ChampionState_Compat *actor = &s->world.party.champions[1];
    int relativeCell = (actor->cell + 4 - actor->direction) & 3;
    if (relativeCell < 2) return 1;
    int blocker = (actor->cell + (relativeCell == 2 ? 3 : 1)) & 3;
    for (int i = 0; i < s->world.party.championCount; ++i)
        if (s->world.party.champions[i].present && s->world.party.champions[i].hp.current > 0 &&
            (s->world.party.champions[i].cell & 3) == blocker)
            return 0;
    return 1;
}

static int dm1iron_use_key(M11_GameViewState *s, unsigned char *fb,
                            unsigned short key, int type, int sensorIndex,
                            int wallX, int wallY, int targetX, int targetY)
{
    unsigned char *keyRaw = s->world.things->rawThingData[THING_TYPE_JUNK] +
                            THING_GET_INDEX(key) * 4;
    unsigned char *sensorRaw = s->world.things->rawThingData[THING_TYPE_SENSOR] + sensorIndex * 8;
    unsigned char expectedSensor[8], keyPayload[2];
    struct DungeonSensor_Compat original = s->world.things->sensors[sensorIndex];
    IRON_REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == key &&
                     key_owner_count(s, key) == 1 &&
                     dm1_v1_dungeon_get_object_type_pc34(s->world.things, key) == type &&
                     dm1topaz_word(keyRaw) == THING_ENDOFLIST &&
                     original.sensorType == 4 && original.sensorData == type && original.onceOnly &&
                     original.effect == 0 && original.audible && original.value == 1 &&
                     !original.localEffect && original.targetMapX == targetX &&
                     original.targetMapY == targetY &&
                     chain_has(s, 1, wallX, wallY, (unsigned short)(0x0c00 | sensorIndex)) &&
                     (dm1gold_square(s, targetX, targetY) & 7) == 4,
                 "the genuine held key and original OnceOnly C004 select their actual closed door");
    memcpy(expectedSensor, sensorRaw, sizeof(expectedSensor));
    expectedSensor[2] &= 0x80;
    memcpy(keyPayload, keyRaw + 2, sizeof(keyPayload));
    M11_GameView_Draw(s, fb, 320, 200);
    int x, y, width, height;
    IRON_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &width, &height),
                 "the current original keyhole exposes its actual wall hitbox");
    uint32_t tick = s->world.gameTick;
    IRON_REQUIRE(dm1gold_events(s, targetX, targetY, 0, tick + 1) == 0 &&
                     dm1heal_click(s, fb, x + width / 2, 33 + y + height / 2) &&
                     dm1gold_events(s, targetX, targetY, 0, tick + 1) == 1 &&
                     DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
                     key_owner_count(s, key) == 0 && dm1topaz_word(keyRaw) == THING_NONE &&
                     s->world.things->junks[THING_GET_INDEX(key)].next == THING_NONE &&
                     memcmp(keyRaw + 2, keyPayload, sizeof(keyPayload)) == 0 &&
                     s->world.things->sensors[sensorIndex].sensorType == 0 &&
                     memcmp(sensorRaw, expectedSensor, sizeof(expectedSensor)) == 0,
                 "ordinary keyhole input consumes only its real key and source OnceOnly owner");
    for (int i = 0; i < 16 && (dm1gold_square(s, targetX, targetY) & 7) != 0; ++i)
        (void)M11_GameView_AdvanceIdleTick(s);
    IRON_REQUIRE((dm1gold_square(s, targetX, targetY) & 7) == 0 && dm1iron_party_alive(s),
                 "the actual delayed SET opens its real door while the original party survives");
    return 1;
}

/* Collision is physical Thing-chain occupancy, not a guessed original pose
 * or HP-based permission to pass an unlinked-but-not-yet-removed creature. */
static int dm1iron_group_on_square(const M11_GameViewState *s, int x, int y)
{
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, 1, x, y);
    for (int guard = 0; t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
        if (guard >= 64) return 2; /* unknown chain: block planning, not a proven creature */
        if (THING_GET_TYPE(t) == THING_TYPE_GROUP) return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return 0;
}

/* Read-only F0702 search, taking just one normal input before re-reading AI.
 * Goal: IAIDO's actual Direction aims at the live group from an adjacent
 * unoccupied square. Block all physically occupied group squares. This
 * map1-only search rejects stairs and unprojected pit/teleporter transitions.
 * It never changes either the party or creature to fit an original pose. */
/* MOVESENS.C F0267:444/484-486: creatures-only portals do not
 * transport a corporeal party. Unknown or party-bearing owners stay blocked. */
static int dm1iron_party_safe_teleporter(const M11_GameViewState *s,int x,int y)
{
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,x,y);
    for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&guard<64;guard++) {
        if(THING_GET_TYPE(t)==THING_TYPE_TELEPORTER) {
            int i=THING_GET_INDEX(t);
            return i<s->world.things->teleporterCount&&!(s->world.things->teleporters[i].scope&2);
        }
        t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
    }
    return 0;
}

/* Optional late campaign frontier policy. -1 declines, 0 fails, 1 performs
 * a genuine route action. Earlier prefixes keep the NULL default. */
static int (*dm1iron_blocked_approach_hook)(M11_GameViewState *,int,int)=NULL;

static int dm1iron_approach_one_input(M11_GameViewState *s, int gx, int gy)
{
    /* The source input phase can still be movement-disabled after a
     * preceding door, inventory or combat action. Advance real ticks and
     * re-read the live group before planning another edge. */
    if(s->dm1V1MovementPipeline.disabledMovementTicks>0 ||
       s->dm1V1MovementPipeline.projectileDisabledMovementTicks>0) {
        for(int tick=0;tick<64 && dm1iron_party_alive(s) &&
            (s->dm1V1MovementPipeline.disabledMovementTicks>0 ||
             s->dm1V1MovementPipeline.projectileDisabledMovementTicks>0);tick++)
            (void)M11_GameView_AdvanceIdleTick(s);
        return dm1iron_party_alive(s) &&
            s->dm1V1MovementPipeline.disabledMovementTicks==0 &&
            s->dm1V1MovementPipeline.projectileDisabledMovementTicks==0;
    }
    enum { SIDE = 32, N = SIDE * SIDE * 4 };
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    static const int moves[6] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                                MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT};
    static const M12_MenuInput inputs[6] = {M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_LEFT};
    int queue[N], previous[N], via[N], head = 0, tail = 0, goal = -1;
    const int width = s->world.dungeon->maps[1].width, height = s->world.dungeon->maps[1].height;
    const int aimOffset = (s->world.party.champions[1].direction + 4 -
                           s->world.party.direction) & 3;
    IRON_REQUIRE(s->world.party.mapIndex == 1 && width > 0 && height > 0 &&
                     width <= SIDE && height <= SIDE && s->world.party.mapX >= 0 &&
                     s->world.party.mapY >= 0 && s->world.party.mapX < width &&
                     s->world.party.mapY < height,
                 "combat path search remains in the actually reached map1");
#define IRON_NODE(x, y, d) (((((y) * SIDE) + (x)) << 2) | ((d) & 3))
    int start = IRON_NODE(s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
    for (int i = 0; i < N; ++i) previous[i] = -2;
    previous[start] = -1;
    queue[tail++] = start;
    struct PartyState_Compat projectedParty = s->world.party;
    while (head < tail) {
        int node = queue[head++], d = node & 3;
        int x = (node >> 2) % SIDE, y = (node >> 7) % SIDE;
        int aim = (d + aimOffset) & 3;
        if (x + dx[aim] == gx && y + dy[aim] == gy) { goal = node; break; }
        projectedParty.mapX = x;
        projectedParty.mapY = y;
        projectedParty.direction = d;
        for (int k = 0; k < 6; ++k) {
            struct MovementResult_Compat r;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &projectedParty, moves[k], &r) ||
                r.newMapIndex != 1 || r.newMapX < 0 || r.newMapY < 0 ||
                r.newMapX >= width || r.newMapY >= height) continue;
            if (k < 4) {
                unsigned char square = dm1gold_square(s, r.newMapX, r.newMapY);
                int element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
                if (element == DUNGEON_ELEMENT_STAIRS ||
                    (element == DUNGEON_ELEMENT_PIT && (square & 8) && !(square & 1)) ||
                    (element == DUNGEON_ELEMENT_TELEPORTER && (square & 8) &&
                     !dm1iron_party_safe_teleporter(s,r.newMapX,r.newMapY)) ||
                    dm1iron_group_on_square(s, r.newMapX, r.newMapY)) continue;
            }
            int next = IRON_NODE(r.newMapX, r.newMapY, r.newDirection);
            if (previous[next] == -2) {
                previous[next] = node;
                via[next] = k;
                queue[tail++] = next;
            }
        }
    }
    if (goal < 0) {
        if (dm1iron_blocked_approach_hook) {
            int handled=dm1iron_blocked_approach_hook(s,gx,gy);
            if (handled>=0) return handled;
        }
        /* A different live group may temporarily own the only corridor.
         * Let actual F0209 events move it; never count a blocked edge as
         * passage or replace its physical owner with an original pose. */
        IRON_REQUIRE(dm1iron_party_alive(s),"party survives ordinary waiting for the real combat corridor");
        (void)M11_GameView_AdvanceIdleTick(s);
        return 1;
    }
    if (goal == start) return 1;
    while (previous[goal] != start) goal = previous[goal];
    int k = via[goal];
    struct MovementResult_Compat expected;
    IRON_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &s->world.party, moves[k], &expected),
                 "the chosen combat approach edge is still source-passable");
    int beforeX = s->world.party.mapX, beforeY = s->world.party.mapY;
    (void)M11_GameView_HandleInput(s, inputs[k]);
    int reached = s->world.party.mapIndex == expected.newMapIndex &&
                  s->world.party.mapX == expected.newMapX &&
                  s->world.party.mapY == expected.newMapY &&
                  s->world.party.direction == expected.newDirection;
    int realNewBlocker = !reached && k < 4 && s->world.party.mapIndex == 1 &&
        s->world.party.mapX == beforeX && s->world.party.mapY == beforeY &&
        s->lastDm1V1MovementPipelineResult.core.movementBlocked &&
        dm1iron_group_on_square(s, expected.newMapX, expected.newMapY) == 1;
    /* Native input can remain queued until its source movement phase.
     * Observe the real pose after each tick before rejecting the edge. */
    int ticks=0;
    for (; ticks<30 && !reached && !realNewBlocker && dm1iron_party_alive(s); ++ticks) {
        (void)M11_GameView_AdvanceIdleTick(s);
        reached = s->world.party.mapIndex == expected.newMapIndex &&
            s->world.party.mapX == expected.newMapX &&
            s->world.party.mapY == expected.newMapY &&
            s->world.party.direction == expected.newDirection;
        realNewBlocker = !reached && k < 4 && s->world.party.mapIndex == 1 &&
            s->world.party.mapX == beforeX && s->world.party.mapY == beforeY &&
            s->lastDm1V1MovementPipelineResult.core.movementBlocked &&
            dm1iron_group_on_square(s, expected.newMapX, expected.newMapY) == 1;
    }
    for (int i=ticks;i<5;i++) (void)M11_GameView_AdvanceIdleTick(s);
    if(!reached&&!realNewBlocker)
        fprintf(stderr,"combat edge input%d expected%d:%d,%d,d%d actual%d:%d,%d,d%d blocked%d tick%u\n",
            k,expected.newMapIndex,expected.newMapX,expected.newMapY,expected.newDirection,
            s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
            s->lastDm1V1MovementPipelineResult.core.movementBlocked,s->world.gameTick);
    IRON_REQUIRE(reached || realNewBlocker,
                 "ordinary combat movement either reaches its pose or observes a real new creature blocker");
    /* A real blocked edge is not accepted as passage: the outer bounded
     * loop must read the new group owner and plan or attack again. */
#undef IRON_NODE
    return 1;
}

/* GROUP.C F0186:550-644 / DUNGEON.C G0251:776-779: one guaranteed
 * C33 Screamer Slice and one random extra, subject to F0166 allocation.
 * Capture canonical free records excluding its three reserved bones slots. */
struct Dm1IronDropBefore {
    unsigned char unused[1024], onFloor[1024];
    int freeCount;
};
static int dm1iron_capture_drop_before(M11_GameViewState *s,int gx,int gy,
                                      struct Dm1IronDropBefore *before)
{
    int count=s->world.things->thingCounts[THING_TYPE_JUNK];
    IRON_REQUIRE(count>=3&&count<=1024&&s->world.things->junkCount>=count,
        "the genuine JUNK pool has bounded canonical records and reserved bones slots");
    memset(before,0,sizeof(*before));
    for(int i=0;i<count-3;i++) {
        const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;
        before->unused[i]=dm1topaz_word(raw)==THING_NONE&&s->world.things->junks[i].next==THING_NONE;
        before->freeCount+=before->unused[i];
    }
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,gx,gy);
    for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++) {
        IRON_REQUIRE(guard<64,"the actual pre-death floor chain is bounded");
        if(THING_GET_TYPE(t)==THING_TYPE_JUNK)before->onFloor[THING_GET_INDEX(t)]=1;
        t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
    }
    return 1;
}
/* Read-only receipt of the actual F0186/F0190 death floor, for later
 * ordinary pickup of source-proven rations. Never an installed pose. */
static unsigned short dm1iron_reborn_copper_food=THING_NONE;
static int dm1iron_153_food_floor_count,dm1iron_153_food_floors[4][2];
static int dm1iron_last_food_group=-1,dm1iron_last_food_x=-1,dm1iron_last_food_y=-1;
static unsigned short dm1iron_screamer_food_things[128];
static unsigned char dm1iron_screamer_food_payload[128][2];
static int dm1iron_screamer_food_count;
/* F0166 can reuse the consumed Iron's JUNK slot for a new food Thing. */
static int dm1iron_reused_iron_food_x=-1,dm1iron_reused_iron_food_y=-1;
static int dm1iron_verify_screamer_food(M11_GameViewState *s,int group,int gx,int gy,
                                       const struct Dm1IronDropBefore *before)
{
    int slices=0;unsigned short copperBirth=THING_NONE;
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,gx,gy);
    for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST;guard++) {
        IRON_REQUIRE(guard<64,"the actual post-death floor chain is bounded");
        if(THING_GET_TYPE(t)==THING_TYPE_JUNK&&!before->onFloor[THING_GET_INDEX(t)]) {
            int i=THING_GET_INDEX(t);
            const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;
            fprintf(stderr,"Screamer%d food drop Thing=%04x death=%d,%d typed=%u rawType=%u freeBefore=%u owners=%d\n",
                group,t,gx,gy,s->world.things->junks[i].type,raw[2]&0x7f,before->unused[i],key_owner_count(s,t));
            IRON_REQUIRE(before->unused[i]&&s->world.things->junks[i].type==33&&(raw[2]&0x7f)==33&&
                dm1topaz_word(raw)==s->world.things->junks[i].next&&key_owner_count(s,t)==1,
                "the newly materialized source food has matching raw/typed subtype33 and one real floor owner");
            IRON_REQUIRE(dm1iron_screamer_food_count<128,
                "the bounded campaign ledger records each genuinely created Screamer food lifetime");
            dm1iron_screamer_food_things[dm1iron_screamer_food_count]=(unsigned short)(t&0x3fff);
            memcpy(dm1iron_screamer_food_payload[dm1iron_screamer_food_count++],raw+2,2);
            if(i==16) { dm1iron_reused_iron_food_x=gx; dm1iron_reused_iron_food_y=gy; }
            if(i==10&&group==7)copperBirth=t;
            ++slices;
        }
        t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
    }
    fprintf(stderr,"Screamer%d actual death=%d,%d eligibleFreeJunk=%d slices=%d sourceRange=1..2\n",group,gx,gy,before->freeCount,slices);
    IRON_REQUIRE(before->freeCount>=2,"actual unused non-bones records admit both possible source drops");
    IRON_REQUIRE(slices>=1&&slices<=2,"genuine source RNG drops one mandatory Screamer Slice and at most one optional extra");
    if(group==153) {
        int known=0;for(int i=0;i<dm1iron_153_food_floor_count;i++)known|=dm1iron_153_food_floors[i][0]==gx&&dm1iron_153_food_floors[i][1]==gy;
        if(!known){IRON_REQUIRE(dm1iron_153_food_floor_count<4,"four actual Screamer153 deaths have at most four source-proven food floors");
            dm1iron_153_food_floors[dm1iron_153_food_floor_count][0]=gx;dm1iron_153_food_floors[dm1iron_153_food_floor_count++][1]=gy;}
    }
    if(copperBirth!=THING_NONE)dm1iron_reborn_copper_food=copperBirth;
    dm1iron_last_food_group=group;dm1iron_last_food_x=gx;dm1iron_last_food_y=gy;
    return 1;
}

static int dm1iron_fight_screamer_count(M11_GameViewState *s, unsigned char *fb,
                                  int groupIndex, unsigned short katana, int expectedCreatures)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    struct DungeonGroup_Compat *group = &s->world.things->groups[groupIndex];
    const unsigned short identity = (unsigned short)((THING_TYPE_GROUP << 10) | groupIndex);
    int attacks = 0, restWakeChecked = 0, deaths = 0;
    IRON_REQUIRE(group->creatureType == 6 && expectedCreatures >= 1 && expectedCreatures <= 4 &&
                     group->count + 1 == expectedCreatures && group->health[0] > 0 &&
                     key_owner_count(s, identity) == 1,
                 "the actual original Screamer group has its expected active count and one physical owner");
    for (int turn = 0; turn < 256 && group->health[0] > 0; ++turn) {
        IRON_REQUIRE(dm1iron_party_alive(s), "all three genuine champions remain alive during ordinary combat");
        for (int tick = 0; tick < 256 && s->actionDisabledTicks[1] > 0; ++tick) {
            (void)M11_GameView_AdvanceIdleTick(s);
            IRON_REQUIRE(dm1iron_party_alive(s), "the real source action cooldown elapses without party loss");
        }
        if (group->health[0] == 0) break;
        int gx = -1, gy = -1;
        unsigned cells = 0;
        int map = locate_group(s, groupIndex, &gx, &gy, &cells);
        struct ChampionState_Compat *actor = &s->world.party.champions[1];
        if (!dm1iron_actor_can_reach(s))
            fprintf(stderr, "combat front-row precondition: partyDir=%u IAIDOcell=%u dir=%u CHANIcell=%u WUUFcell=%u\n",
                    s->world.party.direction, actor->cell, actor->direction,
                    s->world.party.champions[0].cell, s->world.party.champions[2].cell);
        IRON_REQUIRE(map == 1 && dm1iron_actor_can_reach(s) && actor->hp.current > 0 &&
                         actor->inventory[CHAMPION_SLOT_ACTION_HAND] == katana &&
                         THING_GET_TYPE(katana) == THING_TYPE_WEAPON &&
                         dm1_v1_dungeon_get_object_subtype_pc34(s->world.things, katana) == 13 &&
                         s->actionDisabledTicks[1] == 0,
                     "IAIDO retains his real Katana, source-unblocked reach and available action");
        int aim = actor->direction & 3;
        if (s->world.party.mapX + dx[aim] != gx || s->world.party.mapY + dy[aim] != gy) {
            IRON_REQUIRE(dm1iron_approach_one_input(s, gx, gy),
                         "follow the actual creature through ordinary collision-aware input");
            continue;
        }
        if(groupIndex==170&&!restWakeChecked) {
            uint32_t lastAttack=s->world.lifecycle.lastCreatureAttackTime;
            uint64_t wakeCursor=s->world.dm1RuntimeEventSequence;
            IRON_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&
                s->resting&&s->world.partyIsResting&&s->world.lifecycle.rest.isResting,
                "ordinary REST enters the actual adjacent living Screamer encounter");
            for(int wait=0;wait<128&&s->world.partyIsResting&&dm1iron_party_alive(s);wait++)
                (void)M11_GameView_AdvanceIdleTick(s);
            fprintf(stderr,"actual Screamer REST wake tick%u attackTime%u->%u flagsM11/world/lifecycle=%d/%d/%d HP=%u/%u/%u\n",
                s->world.gameTick,lastAttack,s->world.lifecycle.lastCreatureAttackTime,
                s->resting,s->world.partyIsResting,s->world.lifecycle.rest.isResting,
                s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
            /* A boot lastAttack is uint32(-200), so unsigned '>' is not
             * a source clock oracle. Require a NEW actual F0207 receipt
             * from this native group at the phase that just ended. */
            DM1RuntimeEventReceipt_Compat wakeReceipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
            uint64_t wakeDropped=0,wakeSince=wakeCursor;
            size_t wakeCount=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&wakeSince,
                wakeReceipts,DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&wakeDropped);
            int actualWakeAttack=0;
            for(size_t wi=0;wi<wakeCount;wi++) {
                const DM1RuntimeEventReceipt_Compat *wr=&wakeReceipts[wi];
                if(wr->sequence>wakeCursor&&wr->kind==DM1_RUNTIME_EVENT_CREATURE_ATTACK&&
                   wr->groupIndex==groupIndex&&wr->creatureType==group->creatureType&&
                   wr->mapIndex==s->world.party.mapIndex&&
                   wr->toX==s->world.party.mapX&&wr->toY==s->world.party.mapY&&
                   wr->championIndex>=0&&wr->championIndex<s->world.party.championCount&&
                   wr->gameTick==s->world.lifecycle.lastCreatureAttackTime&&
                   wr->gameTick+1u==s->world.gameTick) {
                    actualWakeAttack=1;
                    fprintf(stderr,"actual REST attack receipt seq%llu>cursor%llu C04%d sourceT%u postT%u from%d,%d to%d,%d outcome%d damage%d\n",
                        (unsigned long long)wr->sequence,(unsigned long long)wakeCursor,
                        wr->groupIndex,wr->gameTick,s->world.gameTick,wr->fromX,wr->fromY,
                        wr->toX,wr->toY,wr->outcome,wr->damage);
                }
            }
            IRON_REQUIRE(dm1iron_party_alive(s)&&!wakeDropped&&actualWakeAttack&&
                !s->world.partyIsResting&&!s->world.lifecycle.rest.isResting,
                "actual M10 F0207 combat wakes the real resting party through ordinary idle");
            IRON_REQUIRE(!s->resting,"the same actual creature wake clears M11 rest along with both world owners");
            restWakeChecked=1;
            continue; /* Re-read real AI, aim and cooldown after being attacked. */
        }
        int x, y, width, height;
        unsigned char actions[3];
        IRON_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1, &x, &y, &width, &height) &&
                         dm1heal_click(s, fb, x + width / 2, y + height / 2) &&
                         M11_GameView_GetActingChampionOrdinal(s) == 2 &&
                         M11_GameView_GetActingActionIndices(s, actions) && actions[0] == DM1_ACTION_SLASH,
                     "normal action icon1 exposes IAIDO's actual SLASH28 in row0");
        /* Selecting the menu must not substitute a different aim owner. */
        map = locate_group(s, groupIndex, &gx, &gy, &cells);
        aim = actor->direction & 3;
        IRON_REQUIRE(map == 1 && dm1iron_actor_can_reach(s) &&
                         s->world.party.mapX + dx[aim] == gx &&
                         s->world.party.mapY + dy[aim] == gy && attacks++ < 120,
                     "the real acting champion still aims at this live Screamer before selecting SLASH");
        unsigned short beforeHp = group->health[0];
        int beforeCount=group->count+1;
        struct Dm1IronDropBefore dropBefore;
        IRON_REQUIRE(dm1iron_capture_drop_before(s,gx,gy,&dropBefore),"capture actual raw/typed free pool and floor before possible death");
        IRON_REQUIRE(M11_GameView_GetV1ActionMenuRowZone(0, &x, &y, &width, &height) &&
                         dm1heal_click(s, fb, x + width / 2, y + height / 2) &&
                         M11_GameView_GetActingChampionOrdinal(s) == 0 &&
                         s->actionDisabledTicks[1] > 0,
                     "ordinary row0 input dispatches IAIDO's actual source action and cooldown");
        if (getenv("FIRESTAFF_DM1_CAMPAIGN_COMBAT_TRACE"))
            fprintf(stderr, "screamer=%d attack=%d tick=%u group=%d:%d,%d cells=%02x hp=%u->%u IAIDO=%u stamina=%u cell=%u dir=%u partyDir=%u\n",
                    groupIndex, attacks, s->world.gameTick, map, gx, gy, cells,
                    beforeHp, group->health[0], actor->hp.current, actor->stamina.current,
                    actor->cell, actor->direction, s->world.party.direction);
        if (getenv("FIRESTAFF_DM1_CAMPAIGN_COMBAT_TRACE") && groupIndex==0) {
            const unsigned char *r=s->world.things->rawThingData[THING_TYPE_GROUP]+groupIndex*16;
            fprintf(stderr,"multi count=%u rawCount=%u health=%u/%u/%u/%u rawHealth=%u/%u/%u/%u cells=%02x/raw%02x action=%s\n",
                group->count,(r[14]>>5)&3,group->health[0],group->health[1],group->health[2],group->health[3],
                dm1topaz_word(r+6),dm1topaz_word(r+8),dm1topaz_word(r+10),dm1topaz_word(r+12),group->cells,r[5],s->lastAction);
        }
        int afterCount=group->health[0]?group->count+1:0;
        IRON_REQUIRE(afterCount==beforeCount||afterCount==beforeCount-1,
            "one ordinary Katana action kills at most one actual creature");
        if(afterCount<beforeCount) {
            ++deaths;
            IRON_REQUIRE(dm1iron_verify_screamer_food(s,groupIndex,gx,gy,&dropBefore),
                "each actual Screamer death leaves source-ranged real food on its death floor");
        }
        /* MISS is a legitimate result. Only real input and the resulting
         * source cooldown/timeline advance the encounter. */
        for (int i = 0; i < 5; ++i) (void)M11_GameView_AdvanceIdleTick(s);
    }
    const unsigned char *raw = s->world.things->rawThingData[THING_TYPE_GROUP] + groupIndex * 16;
    IRON_REQUIRE(deaths == expectedCreatures && group->health[0] == 0 && dm1topaz_word(raw + 6) == 0 &&
                     group->next == THING_NONE && dm1topaz_word(raw) == THING_NONE &&
                     key_owner_count(s, identity) == 0 && dm1iron_party_alive(s),
                 "this distinct Screamer dies through ordinary actions and loses raw/decoded floor ownership");
    return 1;
}

static int dm1iron_fight_screamer(M11_GameViewState *s,unsigned char *fb,
                                  int groupIndex,unsigned short katana)
{
    return dm1iron_fight_screamer_count(s,fb,groupIndex,katana,1);
}

static int dm1_pc34_iron_solid_screamer_route_real(M11_GameViewState *s, unsigned char *fb)
{
    unsigned short katana = s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    unsigned short flask = THING_NONE;
    int flaskSlot = -1, solidSlot = -1;
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
        unsigned short item = s->world.party.champions[1].inventory[slot];
        if (item != THING_NONE && item != THING_ENDOFLIST && (item & 0x3fffu) == 0x2811)
            solidSlot = slot;
        item = s->world.party.champions[2].inventory[slot];
        if (item != THING_NONE && item != THING_ENDOFLIST &&
            THING_GET_TYPE(item) == THING_TYPE_POTION &&
            s->world.things->potions[THING_GET_INDEX(item)].type == 20) {
            flask = item;
            flaskSlot = slot;
        }
    }
    IRON_REQUIRE(pose(s, 1, 14, 10, 1) && dm1iron_party_alive(s) && solidSlot >= 0 && flaskSlot >= 0 &&
                     (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2810 &&
                     key_owner_count(s, 0x2810) == 1 && key_owner_count(s, 0x2811) == 1 &&
                     key_owner_count(s, katana) == 1 && key_owner_count(s, flask) == 1,
                 "resume the actual Iron-hand endpoint with real stored Solid, Katana and WUUF flask");
    IRON_REQUIRE(chain_has(s, 1, 8, 3, 0xe813) && key_owner_count(s, 0x2813) == 1 &&
                     s->world.things->groups[170].creatureType == 6 &&
                     s->world.things->groups[2].creatureType == 6,
                 "the next Gold and two distinct original Screamer records remain genuine");
    IRON_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_DOWN, 3) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 3) &&
                     dm1gold_steps(s, M12_MENU_INPUT_DOWN, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_DOWN, 6) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_RIGHT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_DOWN, 2) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_DOWN, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_STRAFE_LEFT, 2) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_LEFT, 1) && pose(s, 1, 2, 13, 0),
                 "walk back through real opened corridors to the Iron lock without entering CLEAR-pad32");
    IRON_REQUIRE(dm1iron_use_key(s, fb, 0x2810, 176, 5, 2, 12, 3, 13) &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_RIGHT, 1),
                 "consume original Iron and face the actually opened Screamer-room door");
    IRON_REQUIRE(dm1iron_fight_screamer(s, fb, 170, katana) &&
                     dm1heal_walk(s, 1, 5, 13, 0),
                 "defeat the actual first Screamer and walk naturally to the Solid lock");
    IRON_REQUIRE(dm1heal_open_inventory(s, fb, 1) && dm1heal_click_slot(s, fb, solidSlot) &&
                     (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2811 &&
                     key_owner_count(s, 0x2811) == 1 &&
                     s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] == katana &&
                     dm1heal_close_inventory(s, fb, 1) &&
                     dm1iron_use_key(s, fb, 0x2811, 178, 6, 5, 12, 6, 13),
                 "ordinary inventory retrieves the same Solid and its real lock opens the room's east exit");
    IRON_REQUIRE(dm1iron_fight_screamer(s, fb, 2, katana) &&
                     dm1heal_walk(s, 1, 11, 5, 1),
                 "follow and defeat the distinct second Screamer before walking through its former square");
    IRON_REQUIRE(dm1gold_steps(s, M12_MENU_INPUT_TURN_LEFT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 3) &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_LEFT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 2) &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_LEFT, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_UP, 1) &&
                     dm1gold_steps(s, M12_MENU_INPUT_TURN_RIGHT, 1) && pose(s, 1, 9, 3, 3) &&
                     dm1gold_pick_key(s, fb, 8, 3, 0x2813, 184),
                 "walk the actual northern corridor and obtain the genuine next Gold through floor UI");
    /* The original Iron was proven consumed by dm1iron_use_key. Its
     * numeric slot may now belong to a source-created Screamer Slice. */
    int ironSlotReused = dm1iron_reused_iron_food_x >= 0;
    int ironSlotValid = ironSlotReused
        ? key_owner_count(s, 0x2810) == 1 &&
          chain_has(s, 1, dm1iron_reused_iron_food_x, dm1iron_reused_iron_food_y, 0x2810) &&
          s->world.things->junks[16].type == 33 &&
          (s->world.things->rawThingData[THING_TYPE_JUNK][16 * 4 + 2] & 0x7f) == 33
        : key_owner_count(s, 0x2810) == 0;
    IRON_REQUIRE(dm1iron_party_alive(s) && pose(s, 1, 9, 3, 3) &&
                     (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) == 0x2813 &&
                     key_owner_count(s, 0x2813) == 1 && !chain_has(s, 1, 8, 3, 0x2813) &&
                     ironSlotValid && key_owner_count(s, 0x2811) == 0 &&
                     key_owner_count(s, katana) == 1 && key_owner_count(s, flask) == 1 &&
                     s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] == katana &&
                     s->world.party.champions[2].inventory[flaskSlot] == flask &&
                     key_owner_count(s, (THING_TYPE_GROUP << 10) | 170) == 0 &&
                     key_owner_count(s, (THING_TYPE_GROUP << 10) | 2) == 0 &&
                     key_owner_count(s, (THING_TYPE_GROUP << 10) | 169) == 0 &&
                     !s->inventoryPanelActive,
                 "retain the living original campaign, two independently dead Screamers and the next real Gold");
    printf("Iron/Solid/Screamer endpoint map=%d pose=%d,%d,d%d tick=%u RNG=%u Gold=%04x ownersGold/Katana/flask=%d/%d/%d deadOwners169/170/2=%d/%d/%d\n",
        s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,
        s->world.gameTick,s->world.masterRng.seed,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        key_owner_count(s,0x2813),key_owner_count(s,katana),key_owner_count(s,flask),
        key_owner_count(s,(THING_TYPE_GROUP<<10)|169),key_owner_count(s,(THING_TYPE_GROUP<<10)|170),
        key_owner_count(s,(THING_TYPE_GROUP<<10)|2));
    for(int hero=0;hero<3;hero++) {
        const struct ChampionState_Compat *c=&s->world.party.champions[hero];
        printf("campaign hero%.8s HP=%u/%u stamina=%u/%u mana=%u/%u food=%d water=%d cell=%u direction=%u\n",
            c->name,c->hp.current,c->hp.maximum,c->stamina.current,c->stamina.maximum,
            c->mana.current,c->mana.maximum,c->food,c->water,c->cell,c->direction);
    }
    return 1;
}
#undef IRON_REQUIRE
#endif
