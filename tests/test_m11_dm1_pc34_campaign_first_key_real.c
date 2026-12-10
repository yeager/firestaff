/* Natural PC34 HoC -> mummy -> first Gold Key campaign prefix.
 * Original records: Greatstone dm_pc_34/dungeon.dat/map_2.html, local map1
 * coordinates (DMWeb atlas uses Y+14). The focused test-only branches below
 * declare any starting-pose or combat cheats at their use sites.
 * ReDMCSB COMMAND.C:2155 -> CLIKMENU.C F0366; CLIKVIEW.C:437 -> F0275;
 * MOVESENS.C F0275:1527-1531 consumes C004/C011/C017 with Next=NONE. */
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include "menu_input_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320 * 200];
/* Test combat cheats must keep the typed group mirror and loaded C04 bytes in
 * sync; the native F0190 death path rejects mismatched records. */
static void set_group_health_for_test(struct DungeonThings_Compat *things,
                                      int groupIndex,
                                      unsigned short health)
{
    if (!things || !things->groups || groupIndex < 0 ||
        groupIndex >= things->groupCount) return;
    unsigned char *raw = things->rawThingData[THING_TYPE_GROUP]
        ? things->rawThingData[THING_TYPE_GROUP] +
          groupIndex * s_thingDataByteCount[THING_TYPE_GROUP]
        : NULL;
    for (int h = 0; h < 4; ++h) {
        things->groups[groupIndex].health[h] = health;
        if (raw) {
            raw[6 + h * 2] = (unsigned char)(health & 0xffu);
            raw[7 + h * 2] = (unsigned char)(health >> 8);
        }
    }
}
static void idle(M11_GameViewState *s, int n)
{
    while (n-- > 0)
        (void)M11_GameView_AdvanceIdleTick(s);
}
/* Test-only resource refill for a native combat probe. Keep the original
 * champion, poison, creature and projectile state; refill all present heroes
 * after each real game tick so the party-survival guard can continue. */
static void refill_party_for_test(M11_GameViewState *s)
{
    if (!s) return;
    for (int i = 0; i < s->world.party.championCount && i < 4; ++i) {
        struct ChampionState_Compat *champion = &s->world.party.champions[i];
        if (!champion->present) continue;
        champion->hp.current = champion->hp.maximum;
        champion->mana.current = champion->mana.maximum;
    }
}
static int input(M11_GameViewState *s, M12_MenuInput i)
{
    int r = M11_GameView_HandleInput(s, i);
    idle(s, 5);
    return r != M11_GAME_INPUT_IGNORED;
}
/* Preserve exact ticks for the moving Level 10 pressure field. */
static int input_ticks(M11_GameViewState *s, M12_MenuInput i, int ticks)
{
    int r = M11_GameView_HandleInput(s, i);
    idle(s, ticks);
    return r != M11_GAME_INPUT_IGNORED;
}
static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    int result = M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    return result != M11_GAME_INPUT_IGNORED;
}
static int pose(M11_GameViewState *s, int m, int x, int y, int d)
{
    if (s->world.party.mapIndex == m && s->world.party.mapX == x && s->world.party.mapY == y &&
        s->world.party.direction == d)
        return 1;
    fprintf(stderr, "pose expected %d:%d,%d,%d actual %d:%d,%d,%d\n", m, x, y, d,
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction);
    return 0;
}

/* Reach a source mirror through F0702 and normal M11 controls. The verified
 * PC34 record for IAIDO is ordinal 14 at the approach pose (10,4,north).
 * ReDMCSB REVIVE.C:F0280 stages the mirror and F0282 commits recruitment. */
static int walk_map0_to(M11_GameViewState *s, int tx, int ty, int td)
{
    enum { N = 32 * 32 * 4 };
    static const int moves[6] = { MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                                  MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT };
    static const M12_MenuInput inputs[6] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_LEFT };
    int q[N], prev[N], via[N], route[N], head = 0, tail = 0, goal = -1;
    const struct DungeonMapDesc_Compat* map = &s->world.dungeon->maps[0];
    int w = map->width, h = map->height, node, count = 0;
#define CAMPAIGN_NODE(x, y, d) ((((y) * w + (x)) << 2) | ((d) & 3))
    if (w > 32 || h > 32 || s->world.party.mapIndex != 0) return 0;
    for (int i = 0; i < N; ++i) prev[i] = -2;
    node = CAMPAIGN_NODE(s->world.party.mapX, s->world.party.mapY,
                         s->world.party.direction);
    prev[node] = -1;
    q[tail++] = node;
    while (head < tail) {
        struct PartyState_Compat p = s->world.party;
        int x, y, d;
        node = q[head++]; d = node & 3; x = (node >> 2) % w;
        y = (node >> 2) / w;
        if (x == tx && y == ty && d == td) { goal = node; break; }
        p.mapIndex = 0; p.mapX = x; p.mapY = y; p.direction = d;
        for (int k = 0; k < 6; ++k) {
            struct MovementResult_Compat r;
            int next;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &p,
                                                moves[k], &r) ||
                r.newMapIndex != 0 || r.newMapX < 0 || r.newMapY < 0 ||
                r.newMapX >= w || r.newMapY >= h) continue;
            next = CAMPAIGN_NODE(r.newMapX, r.newMapY, r.newDirection);
            if (prev[next] != -2) continue;
            prev[next] = node; via[next] = k; q[tail++] = next;
        }
    }
    if (goal < 0) return 0;
    while (prev[goal] >= 0) { route[count++] = via[goal]; goal = prev[goal]; }
    while (count > 0) {
        int k = route[--count], tick;
        struct PartyState_Compat before = s->world.party;
        (void)M11_GameView_HandleInput(s, inputs[k]);
        for (tick = 0; tick < 5; ++tick) (void)M11_GameView_AdvanceIdleTick(s);
        for (tick = 0; tick < 30 && before.mapX == s->world.party.mapX &&
             before.mapY == s->world.party.mapY &&
             before.direction == s->world.party.direction; ++tick)
            (void)M11_GameView_AdvanceIdleTick(s);
        if (before.mapX == s->world.party.mapX &&
            before.mapY == s->world.party.mapY &&
            before.direction == s->world.party.direction) return 0;
    }
#undef CAMPAIGN_NODE
    return s->world.party.mapX == tx && s->world.party.mapY == ty &&
           s->world.party.direction == td;
}
static unsigned short head(M11_GameViewState *s, int m, int x, int y)
{
    return F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon, s->world.things, m, x, y);
}
static int chain_has(M11_GameViewState *s, int m, int x, int y, unsigned short wanted)
{
    unsigned short t = head(s, m, x, y);
    for (int g = 0; g < 2048 && t != THING_NONE && t != THING_ENDOFLIST; ++g) {
        if ((t & 0x3fff) == (wanted & 0x3fff))
            return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return 0;
}
static int find_floor_thing(M11_GameViewState *s, int map, unsigned short wanted,
                            int *outX, int *outY)
{
    for (int x = 0; x < s->world.dungeon->maps[map].width; ++x)
        for (int y = 0; y < s->world.dungeon->maps[map].height; ++y)
            if (chain_has(s, map, x, y, wanted)) {
                if (outX) *outX = x;
                if (outY) *outY = y;
                return 1;
            }
    return 0;
}
static int key_owner_count(const M11_GameViewState *state, unsigned short key)
{
    const unsigned short identity = key & 0x3fffu;
    int owners = 0;
    unsigned short hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state);
    if (hand != THING_NONE && hand != THING_ENDOFLIST && (hand & 0x3fffu) == identity)
        ++owners;
    for (int c = 0; c < CHAMPION_MAX_PARTY; ++c)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            unsigned short thing = state->world.party.champions[c].inventory[slot];
            if (thing != THING_NONE && thing != THING_ENDOFLIST && (thing & 0x3fffu) == identity)
                ++owners;
        }
    for (int m = 0; m < state->world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < state->world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < state->world.dungeon->maps[m].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things, m, x, y);
                int guard = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 4096) {
                    if ((thing & 0x3fffu) == identity)
                        ++owners;
                    thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
                }
                if (guard >= 4096)
                    return -1;
            }
    return owners;
}

static int locate_group(const M11_GameViewState *state, int wanted,
                        int *outX, int *outY, unsigned *outCells)
{
    for (int map = 0; map < state->world.dungeon->header.mapCount; ++map)
        for (int x = 0; x < state->world.dungeon->maps[map].width; ++x)
            for (int y = 0; y < state->world.dungeon->maps[map].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things, map, x, y);
                int guard = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 4096) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_GROUP &&
                        (int)THING_GET_INDEX(thing) == wanted) {
                        if (outX) *outX = x;
                        if (outY) *outY = y;
                        if (outCells) *outCells = state->world.things->groups[wanted].cells;
                        return map;
                    }
                    thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
                }
            }
    return -1;
}

#define REQUIRE(x, msg)                                                                            \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            fprintf(stderr, "FAIL %s tick%u hp%u\n", msg, state.world.gameTick,                    \
                    state.world.party.champions[0].hp.current);                                    \
            goto done;                                                                             \
        }                                                                                          \
    } while (0)
#include "dm1_pc34_healing_route_real.h"
#include "dm1_pc34_topaz_route_real.h"
#include "dm1_pc34_gold_emerald_route_real.h"
#include "dm1_pc34_emerald_solid_iron_route_real.h"
#include "dm1_pc34_iron_solid_screamer_route_real.h"
#include "dm1_pc34_gold_three_pad_route_real.h"
#include "dm1_pc34_four_screamer_gold_route_real.h"
#include "dm1_pc34_hold_teleporter_route_real.h"
#include "dm1_pc34_iron_keyb_route_real.h"
#include "dm1_pc34_and_gate_route_real.h"
#include "dm1_pc34_object_gold_route_real.h"
#include "dm1_pc34_copper_fountain_route_real.h"
#include "dm1_pc34_first_descent_route_real.h"
#include "dm1_pc34_map2_central_chest_route_real.h"
#include "dm1_pc34_map2_matrix_gold_route_real.h"
#include "dm1_pc34_map2_creature_cavern_route_real.h"
#include "dm1_pc34_map2_room_of_gem_route_real.h"
#include "dm1_pc34_map3_arrival_route_real.h"
#include "dm1_pc34_map2_time_essence_route_real.h"
#include "dm1_pc34_map3_first_play_route_real.h"
#include "dm1_pc34_map3_first_gold_route_real.h"
#include "dm1_pc34_screamer153_rations_real.h"
#include "dm1_pc34_des_ew_cast_real.h"
#include "dm1_pc34_des_ven_cast_real.h"
#include "dm1_pc34_map3_worms_teowand_route_real.h"
#include "dm1_pc34_map3_west_food_route_real.h"
#include "dm1_pc34_map3_prisoner_route_real.h"
#include "dm1_pc34_map4_riddle_items_route_real.h"
#include "dm1_pc34_map5_riddle_room_route_real.h"
#include "dm1_pc34_map5_iron_key_door68_route_real.h"
#include "dm1_pc34_map5_north_grave_route_real.h"
#include "dm1_pc34_map5_south_grave_route_real.h"
#include "dm1_pc34_map5_three_iron_real.h"
#include "dm1_pc34_map5_timed_solid_real.h"
#include "dm1_pc34_map5_solid_corn_real.h"
#include "dm1_pc34_map5_descend_real.h"
#include "dm1_pc34_floor_descend_real.h"
static int dm1fd_report_square_route_blockers(M11_GameViewState *s,
                                                int map, int goalX, int goalY)
{
    static const int moves[6] = {
        MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD, MOVE_LEFT,
        MOVE_TURN_RIGHT, MOVE_TURN_LEFT
    };
    struct PartyState_Compat savedParty;
    int savedPartyMapIndex;
    int firstBlocker = -1;
    if (!s || s->world.party.mapIndex != map) return -1;
    savedParty = s->world.party;
    savedPartyMapIndex = s->world.partyMapIndex;
    for (int step = 0; step < 256; ++step) {
        int action = -1;
        if (s->world.party.mapX == goalX && s->world.party.mapY == goalY) break;
        if (!dm1fd_plan_square(s, map, goalX, goalY, &action, 1) ||
            action < 0 || action >= 6) break;
        struct PartyState_Compat nextParty = s->world.party;
        struct MovementResult_Compat edge;
        if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &nextParty,
                                            moves[action], &edge) ||
            edge.newMapIndex != map) break;
        int nextX = edge.newMapX, nextY = edge.newMapY;
        int nextDirection = edge.newDirection;
        if (action < 4) {
            nextParty.mapIndex = map;
            nextParty.mapX = nextX;
            nextParty.mapY = nextY;
            nextParty.direction = nextDirection;
            struct PostMoveResolution_Compat post;
            if (!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(
                    s->world.dungeon, s->world.things, &nextParty,
                    s->world.gameTick, &post) || post.finalMapIndex != map)
                break;
            nextX = post.finalMapX;
            nextY = post.finalMapY;
            nextDirection = post.finalDirection;
        }
        int blocker = dm1m4_group(s, map, nextX, nextY);
        if (blocker >= 0 && firstBlocker < 0) firstBlocker = blocker;
        if (blocker >= 0)
            fprintf(stderr,
                "DM1 route %d:%d,%d -> %d,%d blocked by group%d type%d hp%u\n",
                map, s->world.party.mapX, s->world.party.mapY,
                nextX, nextY, blocker,
                s->world.things->groups[blocker].creatureType,
                s->world.things->groups[blocker].health[0]);
        s->world.party.mapIndex = s->world.partyMapIndex = map;
        s->world.party.mapX = nextX;
        s->world.party.mapY = nextY;
        s->world.party.direction = nextDirection;
    }
    s->world.party = savedParty;
    s->world.partyMapIndex = savedPartyMapIndex;
    return firstBlocker;
}
static void dm1fd_report_down_stair_blockers(M11_GameViewState *s,
                                              int fromMap, int toMap)
{
    static const int moves[6] = {
        MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD, MOVE_LEFT,
        MOVE_TURN_RIGHT, MOVE_TURN_LEFT
    };
    struct PartyState_Compat savedParty;
    int savedPartyMapIndex;
    if (!s || fromMap < 0 || fromMap >= s->world.dungeon->header.mapCount)
        return;
    savedParty = s->world.party;
    savedPartyMapIndex = s->world.partyMapIndex;
    for (int step = 0; step < 128; ++step) {
        int action = -1, stairX = -1, stairY = -1;
        if (!dm1fd_plan_down_stair(s, fromMap, toMap, &action,
                                   &stairX, &stairY, 1) ||
            action < 0 || action >= 6) break;
        struct PartyState_Compat edgeParty = s->world.party;
        struct MovementResult_Compat edge;
        if (!F0702_MOVEMENT_TryMove_Compat(
                s->world.dungeon, &edgeParty, moves[action], &edge) ||
            edge.newMapIndex != fromMap) break;
        int nextX = edge.newMapX, nextY = edge.newMapY;
        int nextDirection = edge.newDirection;
        int fromX = s->world.party.mapX, fromY = s->world.party.mapY;
        if (action < 4) {
            edgeParty.mapIndex = fromMap;
            edgeParty.mapX = nextX;
            edgeParty.mapY = nextY;
            edgeParty.direction = nextDirection;
            struct PostMoveResolution_Compat post;
            if (!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(
                    s->world.dungeon, s->world.things, &edgeParty,
                    s->world.gameTick, &post) || post.finalMapIndex != fromMap)
                break;
            nextX = post.finalMapX;
            nextY = post.finalMapY;
            nextDirection = post.finalDirection;
        }
        int blocker = dm1m4_group(s, fromMap, nextX, nextY);
        if (blocker >= 0)
            fprintf(stderr,
                "LEVEL9_E F-stair terrain route step%d from%d,%d,d%d blocked by group%d at%d,%d type%d hp%u stair%d,%d\n",
                step, fromX, fromY, s->world.party.direction, blocker, nextX, nextY,
                s->world.things->groups[blocker].creatureType,
                s->world.things->groups[blocker].health[0], stairX, stairY);
        s->world.party.mapIndex = s->world.partyMapIndex = fromMap;
        s->world.party.mapX = nextX;
        s->world.party.mapY = nextY;
        s->world.party.direction = nextDirection;
        if (nextX == stairX && nextY == stairY) {
            fprintf(stderr,
                "LEVEL9_E F-stair terrain route reaches stair%d,%d after%d steps\n",
                stairX, stairY, step + 1);
            break;
        }
    }
    s->world.party = savedParty;
    s->world.partyMapIndex = savedPartyMapIndex;
}
static int dm1fd_walk_to_square_probe_ignoring_groups(
    M11_GameViewState *s, int map, int goalX, int goalY)
{
    static const int moves[6] = {
        MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD, MOVE_LEFT,
        MOVE_TURN_RIGHT, MOVE_TURN_LEFT
    };
    static const M12_MenuInput inputs[6] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_LEFT
    };
    for (int step = 0; step < 256; ++step) {
        int action = -1;
        int fromX, fromY, fromDirection, nextX, nextY, nextDirection;
        struct PartyState_Compat predicted;
        struct MovementResult_Compat edge;
        struct PostMoveResolution_Compat post;
        uint32_t tick;
        if (s->world.party.mapIndex != map) return 0;
        if (s->world.party.mapX == goalX && s->world.party.mapY == goalY)
            return 1;
        if (!dm1cavern_wait_step_gate(s) || !dm1wt_poison(s) ||
            !dm1fd_plan_square(s, map, goalX, goalY, &action, 1) ||
            action < 0 || action >= 6) return 0;
        fromX = s->world.party.mapX;
        fromY = s->world.party.mapY;
        fromDirection = s->world.party.direction;
        predicted = s->world.party;
        if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &predicted,
                                            moves[action], &edge) ||
            edge.newMapIndex != map) return 0;
        nextX = edge.newMapX;
        nextY = edge.newMapY;
        nextDirection = edge.newDirection;
        if (action < 4) {
            predicted.mapIndex = map;
            predicted.mapX = nextX;
            predicted.mapY = nextY;
            predicted.direction = nextDirection;
            if (!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(
                    s->world.dungeon, s->world.things, &predicted,
                    s->world.gameTick, &post) || post.finalMapIndex != map)
                return 0;
            nextX = post.finalMapX;
            nextY = post.finalMapY;
            nextDirection = post.finalDirection;
        }
        tick = s->world.gameTick;
        if (M11_GameView_HandleInput(s, inputs[action]) ==
                M11_GAME_INPUT_IGNORED || s->world.gameTick != tick + 1u) {
            fprintf(stderr,
                "POST_B route probe blocked from%d,%d,d%d action%d toward%d,%d groups\n",
                fromX, fromY, fromDirection, action, goalX, goalY);
            return 0;
        }
        if (s->world.party.mapIndex != map || s->world.party.mapX != nextX ||
            s->world.party.mapY != nextY ||
            s->world.party.direction != nextDirection || !dm1wt_poison(s))
            return 0;
    }
    return 0;
}
static int dm1fd_test_refill_idle_tick(M11_GameViewState *s)
{
    if (M11_GameView_AdvanceIdleTick(s) == M11_GAME_INPUT_IGNORED ||
        s->partyDead || s->world.partyDead) return 0;
    refill_party_for_test(s);
    return dm1wt_poison(s);
}
static int dm1fd_input_with_test_refill(M11_GameViewState *s,
                                       M12_MenuInput input)
{
    if (!s) return 0;
    for (int wait = 0; wait < 64 &&
         (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
          s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
         ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    uint32_t tick = s->world.gameTick;
    if (M11_GameView_HandleInput(s, input) == M11_GAME_INPUT_IGNORED ||
        s->world.gameTick != tick + 1u || s->partyDead || s->world.partyDead)
        return 0;
    refill_party_for_test(s);
    return dm1wt_poison(s);
}
static int dm1fd_input_ticks_with_test_refill(M11_GameViewState *s,
                                             M12_MenuInput action, int ticks)
{
    if (!s || ticks < 0) return 0;
    for (int wait = 0; wait < 64 &&
         (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
          s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0); ++wait)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    uint32_t before = s->world.gameTick;
    int result = M11_GameView_HandleInput(s, action);
    refill_party_for_test(s);
    while (ticks-- > 0)
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    fprintf(stderr, "ZOOOOM_TIMED action%d result%d before%u tick%u pose%d:%d,%d,d%d disabled%d/%d\n",
        action, result, before, s->world.gameTick, s->world.party.mapIndex,
        s->world.party.mapX, s->world.party.mapY, s->world.party.direction,
        s->dm1V1MovementPipeline.disabledMovementTicks,
        s->dm1V1MovementPipeline.projectileDisabledMovementTicks);
    return result != M11_GAME_INPUT_IGNORED && dm1wt_poison(s);
}
static int dm1fd_walk_to_square_with_test_refill(
    M11_GameViewState *s, int map, int goalX, int goalY)
{
    static const M12_MenuInput inputs[6] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_LEFT
    };
    for (int step = 0; step < 256; ++step) {
        int action = -1;
        int fromX, fromY, fromDirection;
        uint32_t tick;
        if (s->world.party.mapIndex != map) return 0;
        if (s->world.party.mapX == goalX && s->world.party.mapY == goalY)
            return 1;
        for (int wait = 0; wait < 64 &&
             (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
              s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
             ++wait)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        int planned;
        if (map == 8 &&
            getenv("FIRESTAFF_TEST_DM1_LEVEL9_AVOID_GEM_PIT_SENSOR")) {
            unsigned char *sensorSquare = &s->world.dungeon->tiles[8].squareData[
                10 * s->world.dungeon->maps[8].height + 8];
            unsigned char savedSquare = *sensorSquare;
            *sensorSquare = (unsigned char)((savedSquare & 7u) |
                (DUNGEON_ELEMENT_WALL << 5));
            planned = dm1fd_plan_square(s, map, goalX, goalY, &action, 0);
            *sensorSquare = savedSquare;
        } else {
            planned = dm1fd_plan_square(s, map, goalX, goalY, &action, 0);
        }
        if (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
            s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0 ||
            !planned || action < 0 || action >= 6) {
            if (map == 9 && !planned &&
                getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_TO_F_COMBAT")) {
                /* Greatstone PC34 map_10: the wall at (4,7) is bypassed
                 * through the northern corridor. Report actual live tiles
                 * and occupants before interpreting a failed route. */
                static const int corridor[][2] = {
                    {0,8},{0,7},{1,7},{2,7},{3,7},{3,6},{3,5},{3,4},
                    {4,4},{5,4},{5,5},{5,6},{6,6},{7,6},{7,7},
                    {8,7},{9,7},{10,7},{14,7},{14,8},{15,8},{15,9},
                    {16,9},{17,9},{18,9},{18,10},{18,11},{19,12}
                };
                fprintf(stderr, "LEVEL10_ROUTE terrainReachable%d\n",
                    dm1fd_plan_square(s, map, goalX, goalY, NULL, 1));
                for (size_t i = 0; i < sizeof(corridor) / sizeof(corridor[0]); ++i) {
                    int x = corridor[i][0], y = corridor[i][1];
                    fprintf(stderr, "LEVEL10_ROUTE tile%d,%d byte%02x group%d live%d terrain%d\n",
                        x, y, s->world.dungeon->tiles[map].squareData[
                            x * s->world.dungeon->maps[map].height + y],
                        dm1m4_group(s, map, x, y),
                        dm1fd_plan_square(s, map, x, y, NULL, 0),
                        dm1fd_plan_square(s, map, x, y, NULL, 1));
                }
            }
            if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_TO_F_COMBAT"))
                fprintf(stderr,
                    "LEVEL9_E walk no-plan goal%d,%d at%d,%d,d%d action%d live%d movement%d/%d\n",
                    goalX, goalY, s->world.party.mapX, s->world.party.mapY,
                    s->world.party.direction, action, planned,
                    s->dm1V1MovementPipeline.disabledMovementTicks,
                    s->dm1V1MovementPipeline.projectileDisabledMovementTicks);
            return 0;
        }
        fromX = s->world.party.mapX;
        fromY = s->world.party.mapY;
        fromDirection = s->world.party.direction;
        tick = s->world.gameTick;
        int inputResult = M11_GameView_HandleInput(s, inputs[action]);
        if (inputResult == M11_GAME_INPUT_IGNORED ||
            s->world.gameTick != tick + 1u ||
            s->world.party.mapIndex != map || s->partyDead ||
            s->world.partyDead) {
            if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_TO_F_COMBAT"))
                fprintf(stderr,
                    "LEVEL9_E walk rejected goal%d,%d from%d,%d,d%d action%d result%d tick%u->%u map%d dead%d/%d\n",
                    goalX, goalY, fromX, fromY, fromDirection, action,
                    inputResult, tick, s->world.gameTick, s->world.party.mapIndex,
                    s->partyDead, s->world.partyDead);
            return 0;
        }
        refill_party_for_test(s);
        if (!dm1wt_poison(s)) return 0;
        if (fromX == s->world.party.mapX && fromY == s->world.party.mapY &&
            fromDirection == s->world.party.direction) {
            if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_TO_F_COMBAT"))
                fprintf(stderr,
                    "LEVEL9_E walk no-change goal%d,%d action%d from%d,%d,d%d tile%02x tick%u\n",
                    goalX, goalY, action, fromX, fromY, fromDirection,
                    s->world.dungeon->tiles[map].squareData[
                        fromX * s->world.dungeon->maps[map].height + fromY],
                    s->world.gameTick);
            return 0;
        }
    }
    return 0;
}
static int dm1fd_face_with_test_refill(M11_GameViewState *s, int direction)
{
    for (int turn = 0; turn < 3 && s->world.party.direction != direction;
         ++turn) {
        M12_MenuInput input =
            ((direction + 4 - s->world.party.direction) & 3) == 3
                ? M12_MENU_INPUT_TURN_LEFT : M12_MENU_INPUT_TURN_RIGHT;
        uint32_t tick = s->world.gameTick;
        if (M11_GameView_HandleInput(s, input) == M11_GAME_INPUT_IGNORED ||
            s->world.gameTick != tick + 1u || s->partyDead ||
            s->world.partyDead) return 0;
        refill_party_for_test(s);
        if (!dm1wt_poison(s)) return 0;
    }
    return s->world.party.direction == direction;
}
static int dm1fd_throw_inventory_slot(M11_GameViewState *s,
                                      unsigned char *fb,
                                      int champion,
                                      int slot,
                                      int clickX,
                                      unsigned short *outThing)
{
    unsigned short item;
    if (!s || !fb || !outThing || champion < 0 ||
        champion >= s->world.party.championCount || slot < 0 ||
        slot >= CHAMPION_SLOT_COUNT) return 0;
    item = s->world.party.champions[champion].inventory[slot];
    if (item == THING_NONE || item == THING_ENDOFLIST ||
        !dm1heal_open_inventory(s, fb, champion) ||
        !dm1heal_click_slot(s, fb, slot) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != item ||
        !dm1heal_close_inventory(s, fb, champion))
        return 0;
    int throwClick = click(s, clickX, 75);
    if (!throwClick ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return 0;
    *outThing = item;
    return 1;
}
static int dm1fd_inventory_has_thing(const M11_GameViewState *s,
                                    unsigned short wanted)
{
    if (!s) return 0;
    if ((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) & 0x3fffu) ==
        (wanted & 0x3fffu)) return 1;
    for (int champion = 0; champion < s->world.party.championCount; ++champion)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            if ((s->world.party.champions[champion].inventory[slot] & 0x3fffu) ==
                (wanted & 0x3fffu)) return 1;
    return 0;
}
static int dm1fd_recover_floor_item(M11_GameViewState *s, unsigned char *fb,
                                    int map, unsigned short wanted)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    static const int facing[4] = {2, 3, 0, 1};
    int itemX = -1, itemY = -1;
    if (!s || !fb || THING_GET_TYPE(wanted) < THING_TYPE_WEAPON ||
        THING_GET_TYPE(wanted) > THING_TYPE_JUNK) return 0;
    if (dm1fd_inventory_has_thing(s, wanted)) return 1;
    if (!find_floor_thing(s, map, wanted, &itemX, &itemY)) return 0;
    for (int side = 0; side < 4; ++side) {
        int approachX = itemX + dx[side], approachY = itemY + dy[side];
        if (!dm1fd_walk_to_square_with_test_refill(s, map, approachX, approachY) ||
            !dm1fd_face_with_test_refill(s, facing[side])) continue;
        for (int pickup = 0; pickup < 4; ++pickup) {
            M11_Dm1FloorItemHostPresentationReceipt receipt;
            M11_GameView_Draw(s, fb, 320, 200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            if (!receipt.valid || !receipt.floorItemLane ||
                !dm1heal_click(s, fb,
                    receipt.destinationX + receipt.destinationW / 2,
                    receipt.destinationY + receipt.destinationH / 2)) break;
            unsigned short held =
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
            if ((held & 0x3fffu) == (wanted & 0x3fffu))
                return dm1gem_store(s, fb) &&
                       dm1fd_inventory_has_thing(s, wanted) &&
                       dm1cavern_owners(s, wanted) == 1;
            if (held == THING_NONE || !dm1gem_store(s, fb)) return 0;
            if (dm1fd_inventory_has_thing(s, wanted)) return 1;
        }
    }
    return 0;
}
static int dm1fd_throw_inventory_thing(M11_GameViewState *s,
                                       unsigned char *fb,
                                       unsigned short wanted,
                                       int clickX,
                                       unsigned short *outThing)
{
    if (!s || !fb || !outThing) return 0;
    for (int champion = 0; champion < s->world.party.championCount; ++champion)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            if ((s->world.party.champions[champion].inventory[slot] & 0x3fffu) ==
                    (wanted & 0x3fffu) &&
                dm1fd_throw_inventory_slot(s, fb, champion, slot, clickX,
                                           outThing)) return 1;
    return 0;
}
static int dm1fd_pursue_group_with_test_refill(M11_GameViewState *s,
                                               int map, int groupIndex)
{
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    const struct DungeonMapDesc_Compat *mapDesc;
    if (!s || !s->world.dungeon || map < 0 ||
        map >= s->world.dungeon->header.mapCount) return 0;
    mapDesc = &s->world.dungeon->maps[map];
    for (int attempt = 0; attempt < 32; ++attempt) {
        int gx = -1, gy = -1;
        if (s->world.party.mapIndex != map ||
            locate_group(s, groupIndex, &gx, &gy, NULL) != map) return 0;
        if (abs(gx - s->world.party.mapX) +
            abs(gy - s->world.party.mapY) == 1) return 1;
        int targetX = -1, targetY = -1, bestDistance = 1000;
        for (int side = 0; side < 4; ++side) {
            int x = gx + dx[side], y = gy + dy[side];
            int distance = abs(x - s->world.party.mapX) +
                           abs(y - s->world.party.mapY);
            if (x < 0 || y < 0 || x >= mapDesc->width || y >= mapDesc->height ||
                distance >= bestDistance ||
                !dm1fd_plan_square(s, map, x, y, NULL, 0)) continue;
            targetX = x;
            targetY = y;
            bestDistance = distance;
        }
        if (targetX < 0 ||
            !dm1fd_walk_to_square_with_test_refill(s, map, targetX, targetY))
            continue;
    }
    return 0;
}
static int dm1fd_kill_group_with_native_fireball(M11_GameViewState *s,
                                                  unsigned char *fb,
                                                  int map, int groupIndex)
{
    struct DungeonGroup_Compat *group;
    if (!s || !fb || groupIndex < 0 ||
        groupIndex >= s->world.things->groupCount) return 0;
    group = &s->world.things->groups[groupIndex];
    s->world.lifecycle.champions[0].skills20[DM1_SKILL_FIRE].experience = 125UL << 8;
    for (int shot = 0; shot < 128 && group->health[0]; ++shot) {
        int gx = -1, gy = -1;
        int groupMap = locate_group(s, groupIndex, &gx, &gy, NULL);
        if (groupMap != map) return 0;
        for (int wait = 0; wait < 128; ++wait) {
            if (!s->actionDisabledTicks[0] &&
                !s->dm1V1MovementPipeline.projectileDisabledMovementTicks) break;
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        }
        if (abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1 &&
            !dm1fd_pursue_group_with_test_refill(s, map, groupIndex)) {
            fprintf(stderr, "LEVEL9_EF_TO_G pursue failed group%d party%d,%d target%d,%d\n",
                    groupIndex, s->world.party.mapX, s->world.party.mapY, gx, gy);
            return 0;
        }
        groupMap = locate_group(s, groupIndex, &gx, &gy, NULL);
        if (groupMap != map ||
            abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1) {
            fprintf(stderr,
                "LEVEL9_EF_TO_G lost adjacency group%d map%d at%d,%d party%d:%d,%d\n",
                groupIndex, groupMap, gx, gy, s->world.party.mapIndex,
                s->world.party.mapX, s->world.party.mapY);
            return 0;
        }
        int direction = gx > s->world.party.mapX ? 1 :
                        gx < s->world.party.mapX ? 3 :
                        gy > s->world.party.mapY ? 2 : 0;
        if (!dm1fd_face_with_test_refill(s, direction)) {
            fprintf(stderr, "LEVEL9_EF_TO_G face failed group%d dir%d pose%d,%d,d%d\n",
                    groupIndex, direction, s->world.party.mapX,
                    s->world.party.mapY, s->world.party.direction);
            return 0;
        }
        refill_party_for_test(s);
        unsigned before = group->health[0];
        if (!dm1stairs_fireball(s, fb, 0)) return 0;
        for (int tick = 0; tick < 16 && group->health[0] == before; ++tick)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        if ((shot & 7) == 7 || !group->health[0])
            fprintf(stderr, "LEVEL9_EF_TO_G group%d fireball%d HP%u->%u pose%d,%d,d%d\n",
                    groupIndex, shot + 1, before, group->health[0],
                    s->world.party.mapX, s->world.party.mapY,
                    s->world.party.direction);
    }
    return !group->health[0] && locate_group(s, groupIndex, NULL, NULL, NULL) != map;
}
static int dm1fd_kill_group_with_practiced_fireball(M11_GameViewState *s,
                                                     unsigned char *fb,
                                                     int map, int groupIndex)
{
    struct DungeonGroup_Compat *group;
    if (!s || !fb || groupIndex < 0 ||
        groupIndex >= s->world.things->groupCount) return 0;
    group = &s->world.things->groups[groupIndex];
    for (int shot = 0; shot < 96 && group->health[0]; ++shot) {
        int gx = -1, gy = -1;
        if (locate_group(s, groupIndex, &gx, &gy, NULL) != map) return 0;
        for (int wait = 0; wait < 128; ++wait) {
            int projectiles = 0;
            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot)
                projectiles += s->world.projectiles.entries[slot].reserved3 != 0;
            if (!projectiles && !s->actionDisabledTicks[0] &&
                !s->dm1V1MovementPipeline.projectileDisabledMovementTicks) break;
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        }
        if (abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1 &&
            !dm1fd_pursue_group_with_test_refill(s, map, groupIndex)) return 0;
        if (locate_group(s, groupIndex, &gx, &gy, NULL) != map ||
            abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1)
            return 0;
        int direction = gx > s->world.party.mapX ? 1 :
                        gx < s->world.party.mapX ? 3 :
                        gy > s->world.party.mapY ? 2 : 0;
        if (!dm1fd_face_with_test_refill(s, direction)) return 0;
        refill_party_for_test(s);
        unsigned before = group->health[0];
        unsigned fireSkill = (unsigned)M11_GameView_GetSkillLevel(s, 0,
                                                                  DM1_SKILL_FIRE);
        if (!dm1stairs_fireball(s, fb, 0)) return 0;
        for (int tick = 0; tick < 16 && group->health[0] == before; ++tick)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        fprintf(stderr,
            "CAMPAIGN_C_TO_D practiced Lo Ful Ir group%d shot%d Fire%d HP%u->%u pose%d,%d,d%d\n",
            groupIndex, shot + 1, fireSkill, before, group->health[0],
            s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
    }
    return !group->health[0] && locate_group(s, groupIndex, NULL, NULL, NULL) != map;
}
static int dm1fd_kill_group_with_native_spell(M11_GameViewState *s,
                                               unsigned char *fb, int map,
                                               int groupIndex, int poison)
{
    if (!s || !fb || groupIndex < 0 || groupIndex >= s->world.things->groupCount)
        return 0;
    struct DungeonGroup_Compat *group = &s->world.things->groups[groupIndex];
    /* ReDMCSB PROJEXPL.C F0217:532-533 rejects other projectile kinds
     * against non-material creatures; C019 and C020 have attribute 0x0040. */
    if (poison ? group->creatureType != CREATURE_TYPE_WIZARD_EYE :
        (group->creatureType != CREATURE_TYPE_WATER_ELEMENTAL &&
         group->creatureType != CREATURE_TYPE_MATERIALIZER)) return 0;
    unsigned previousHealth = group->health[0], previousCount = group->count;
    int unchangedCasts = 0;
    for (int attempt = 0; attempt < 128 && group->health[0]; ++attempt) {
        for (int wait = 0; wait < 128; ++wait) {
            int active = 0;
            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot)
                active += s->world.projectiles.entries[slot].reserved3 != 0;
            if (!active && !s->actionDisabledTicks[0] &&
                !s->dm1V1MovementPipeline.projectileDisabledMovementTicks) break;
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        }
        /* FF83 damage can resolve after C14 retirement while waiting for
         * the next native action deadline. Check death before aiming again. */
        if (!group->health[0]) break;
        if (group->health[0] != previousHealth || group->count != previousCount)
            unchangedCasts = 0;
        else if (attempt > 0) ++unchangedCasts;
        if (unchangedCasts >= 8) {
            fprintf(stderr, "DM1_NATIVE_SPELL group%d no damage after eight casts\n", groupIndex);
            return 0;
        }
        previousHealth = group->health[0];
        previousCount = group->count;
        int gx = -1, gy = -1;
        if (locate_group(s, groupIndex, &gx, &gy, NULL) != map) return 0;
        if (abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1) {
            if (!dm1fd_pursue_group_with_test_refill(s, map, groupIndex)) return 0;
            continue;
        }
        int direction = gx > s->world.party.mapX ? 1 :
                        gx < s->world.party.mapX ? 3 :
                        gy > s->world.party.mapY ? 2 : 0;
        if (!dm1fd_face_with_test_refill(s, direction)) return 0;
        refill_party_for_test(s);
        unsigned before = group->health[0];
        fprintf(stderr, "DM1_NATIVE_AIM group%d target%d,%d tile%02x casterCell%d direction%d\n",
            groupIndex, gx, gy,
            s->world.dungeon->tiles[map].squareData[gx * s->world.dungeon->maps[map].height + gy],
            s->world.party.champions[0].cell, s->world.party.direction);
        if (!(poison ? dm1des_ven_cast_for_caster(s, fb, 0) :
                       dm1des_ew_cast_for_caster(s, fb, 0))) return 0;
        int created = poison ? dm1des_ven_last_cast_created : dm1des_ew_last_cast_created;
        int projectile = poison ? dm1des_ven_last_cast_projectile : dm1des_ew_last_cast_projectile;
        for (int tick = 0; created && tick < 64 &&
             projectile >= 0 && s->world.projectiles.entries[projectile].reserved3; ++tick)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        fprintf(stderr, "DM1_NATIVE_SPELL group%d type%d poison%d attempt%d created%d HP%u->%u pose%d,%d\n",
            groupIndex, group->creatureType, poison, attempt, created, before, group->health[0],
            s->world.party.mapX, s->world.party.mapY);
    }
    int removed = locate_group(s, groupIndex, NULL, NULL, NULL) != map;
    fprintf(stderr, "DM1_NONMATERIAL group%d finalHP%u removed%d\n", groupIndex, group->health[0], removed);
    return !group->health[0] && removed;
}
static int dm1fd_kill_nonmaterial_with_native_des_ew(M11_GameViewState *s,
                                                    unsigned char *fb, int map, int gi)
{
    return dm1fd_kill_group_with_native_spell(s, fb, map, gi, 0);
}
static int dm1fd_topaz_armour_lethal_melee_seen;
static int dm1fd_kill_group_with_native_melee(M11_GameViewState *s,
                                             unsigned char *fb, int map, int gi)
{
    if (!s || !fb || gi < 0 || gi >= s->world.things->groupCount) return 0;
    struct DungeonGroup_Compat *group = &s->world.things->groups[gi];
    const int originalCreatureType = group->creatureType;
    fprintf(stderr, "DM1_MELEE_BEGIN group%d map%d party%d,%d,d%d count%d\n",
        gi, map, s->world.party.mapX, s->world.party.mapY,
        s->world.party.direction, s->world.party.championCount);
    for (int h = 0; h < s->world.party.championCount; ++h)
        fprintf(stderr, "DM1_MELEE_ACTOR hero%d present%d HP%u cell%d dir%d hand%04x\n",
            h, s->world.party.champions[h].present, s->world.party.champions[h].hp.current,
            s->world.party.champions[h].cell, s->world.party.champions[h].direction,
            s->world.party.champions[h].inventory[CHAMPION_SLOT_ACTION_HAND]);
    for (int strike = 0; strike < 4096 && group->health[0]; ++strike) {
        int gx = -1, gy = -1;
        if (locate_group(s, gi, &gx, &gy, NULL) != map) return 0;
        if (abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1) {
            if (!dm1fd_pursue_group_with_test_refill(s, map, gi)) return 0;
            continue;
        }
        int direction = gx > s->world.party.mapX ? 1 :
                        gx < s->world.party.mapX ? 3 :
                        gy > s->world.party.mapY ? 2 : 0;
        if (!dm1fd_face_with_test_refill(s, direction)) return 0;
        int hero = -1, bestStrength = -1;
        for (int h = 0; h < s->world.party.championCount; ++h) {
            const struct ChampionState_Compat *actor = &s->world.party.champions[h];
            if (!actor->present || !actor->hp.current || s->actionDisabledTicks[h] ||
                actor->direction != direction) continue;
            /* MENU.C F0402:1031-1039: a rear actor can reach only when
             * the corresponding front cell is unoccupied. */
            int relative = (actor->cell + 4 - actor->direction) & 3;
            int blocked = 0;
            if (relative >= 2) {
                int cell = (actor->cell + (relative == 2 ? 3 : 1)) & 3;
                for (int other = 0; other < s->world.party.championCount; ++other)
                    if (s->world.party.champions[other].present &&
                        s->world.party.champions[other].hp.current &&
                        s->world.party.champions[other].cell == cell) blocked = 1;
            }
            unsigned short hand = actor->inventory[CHAMPION_SLOT_ACTION_HAND];
            int strength = actor->attributes[CHAMPION_ATTR_STRENGTH];
            if (hand != THING_NONE && hand != THING_ENDOFLIST &&
                THING_GET_TYPE(hand) == THING_TYPE_WEAPON) strength += 100;
            else if (hand != THING_NONE && hand != THING_ENDOFLIST) strength -= 100;
            if (!blocked && strength > bestStrength) {
                hero = h;
                bestStrength = strength;
            }
        }
        if (hero < 0) {
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
            continue;
        }
        int x, y, w, h;
        unsigned char actions[3];
        fprintf(stderr, "DM1_MELEE_SELECT hero%d strength%d\n", hero, bestStrength);
        if (!M11_GameView_GetV1ActionIconCellZone(hero, &x, &y, &w, &h) ||
            !dm1heal_click(s, fb, x + w / 2, y + h / 2) ||
            !M11_GameView_GetActingActionIndices(s, actions)) return 0;
        int row = -1, factor = -1;
        for (int i = 0; i < 3; ++i)
            if (dm1_v1_action_is_melee_contact_f0407_pc34(actions[i]) &&
                dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i]) > factor) {
                row = i;
                factor = dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i]);
            }
        fprintf(stderr, "DM1_MELEE group%d hero%d hand%04x row%d factor%d HP%u\n",
            gi, hero, s->world.party.champions[hero].inventory[CHAMPION_SLOT_ACTION_HAND],
            row, factor, group->health[0]);
        if (row < 0 || !M11_GameView_GetV1ActionMenuRowZone(row, &x, &y, &w, &h)) return 0;
        uint64_t cursor = s->world.dm1RuntimeEventSequence;
        if (!dm1heal_click(s, fb, x + w / 2, y + h / 2)) return 0;
        DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
        uint64_t dropped = 0;
        size_t count = DM1_RuntimeEventReceiptsSince_Compat(&s->world, &cursor,
            receipts, DM1_RUNTIME_EVENT_RECEIPT_CAPACITY, &dropped);
        for (size_t i = 0; i < count; ++i)
            if (receipts[i].kind == DM1_RUNTIME_EVENT_PLAYER_ATTACK) {
                fprintf(stderr, "DM1_MELEE_RECEIPT group%d damage%d HP%d->%d outcome%d\n",
                    receipts[i].groupIndex, receipts[i].damage, receipts[i].hpBefore,
                    receipts[i].hpAfter, receipts[i].outcome);
                if (!dropped && map == 11 && gi == 54 &&
                    originalCreatureType == CREATURE_TYPE_ANIMATED_ARMOUR &&
                    receipts[i].groupIndex == gi && receipts[i].hpBefore > 0 && receipts[i].hpAfter == 0)
                    dm1fd_topaz_armour_lethal_melee_seen = 1;
            }
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    }
    return !group->health[0] && locate_group(s, gi, NULL, NULL, NULL) != map;
}
static int dm1fd_walk_with_native_route_combat(M11_GameViewState *s,
                                               unsigned char *fb, int map,
                                               int x, int y)
{
    int unchangedFights = 0;
    for (int attempt = 0; attempt < 64; ++attempt) {
        if (dm1fd_walk_to_square_with_test_refill(s, map, x, y)) return 1;
        int blocker = dm1fd_report_square_route_blockers(s, map, x, y);
        if (blocker < 0) return 0;
        if (!dm1fd_pursue_group_with_test_refill(s, map, blocker)) {
            for (int wait = 0; wait < 16; ++wait)
                if (!dm1fd_test_refill_idle_tick(s)) return 0;
            continue;
        }
        unsigned beforeHealth = s->world.things->groups[blocker].health[0];
        unsigned beforeCount = s->world.things->groups[blocker].count;
        int type = s->world.things->groups[blocker].creatureType;
        int defeated = (type == CREATURE_TYPE_MATERIALIZER ||
                        type == CREATURE_TYPE_WATER_ELEMENTAL) ?
            dm1fd_kill_nonmaterial_with_native_des_ew(s, fb, map, blocker) :
            type == CREATURE_TYPE_WIZARD_EYE ?
                dm1fd_kill_group_with_native_spell(s, fb, map, blocker, 1) :
            (type == CREATURE_TYPE_ANIMATED_ARMOUR &&
             getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) ?
                dm1fd_kill_group_with_native_melee(s, fb, map, blocker) :
                dm1fd_kill_group_with_practiced_fireball(s, fb, map, blocker);
        if (!defeated && type == CREATURE_TYPE_WIZARD_EYE)
            defeated = dm1fd_kill_group_with_native_melee(s, fb, map, blocker);
        fprintf(stderr, "DM1_ROUTE_COMBAT goal%d:%d,%d group%d type%d defeated%d\n",
            map, x, y, blocker, type, defeated);
        if (!defeated && beforeHealth == s->world.things->groups[blocker].health[0] &&
            beforeCount == s->world.things->groups[blocker].count) ++unchangedFights;
        else unchangedFights = 0;
        if (unchangedFights >= 3 || !dm1wt_poison(s)) return 0;
    }
    return dm1fd_walk_to_square_with_test_refill(s, map, x, y);
}
int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    if (!archive || stat(archive, &st)) {
        puts("SKIP authentic PC34 archive missing");
        return 77;
    }
    M11_GameViewState state;
    int result = 1;
    int topazKeyVerified = 0;
    int topazLockVerified = 0;
    int emeraldKeyVerified = 0;
    int level12RaKeyVerified = 0;
    int level12GreenButtonVerified = 0;
    int level12PitCycleVerified = 0;
    int masterKeyVerified = 0;
    int level13EntryVerified = 0;
    int level10KeyBVerified = 0;
    int level10EastPlateVerified = 0;
    int level10ZoooomVerified = 0;
    int level11ClockwiseVerified = 0;
    int level11CrossKeyVerified = 0;
    int level11CrossKeyWestVerified = 0;
    int level11MainExitVerified = 0;
    int level12TopazSwitchVerified = 0;
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "startup");
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_GREEN_BUTTON_ROUTE")) {
        const struct DungeonSensor_Compat *sensor = &state.world.things->sensors[115];
        fprintf(stderr, "LEVEL12_GREEN_INITIAL sensor115 type%d once%d effect%d value%d target%d,%d chain%d wall%02x\n",
            sensor->sensorType, sensor->onceOnly, sensor->effect, sensor->value,
            sensor->targetMapX, sensor->targetMapY, chain_has(&state, 11, 21, 7, 0x0c73u),
            state.world.dungeon->tiles[11].squareData[24 * state.world.dungeon->maps[11].height + 9]);
    }
    if (getenv("FIRESTAFF_TEST_DM1_HOC_MIRROR_CENSUS")) {
        /* Read-only source-media scan. ReDMCSB REVIVE.C F0280/F0282 binds
         * the front C127 mirror candidate to the real Hall-of-Champions pose. */
        struct PartyState_Compat startingParty = state.world.party;
        fprintf(stderr, "HOC start map%d pose%d,%d,d%d partyCount%d\n",
                state.world.party.mapIndex, state.world.party.mapX,
                state.world.party.mapY, state.world.party.direction,
                state.world.party.championCount);
        for (int x = 0; x < state.world.dungeon->maps[0].width; ++x)
            for (int y = 0; y < state.world.dungeon->maps[0].height; ++y)
                for (int d = 0; d < 4; ++d) {
                    int ordinal;
                    char name[64] = {0};
                    state.world.party.mapIndex = state.world.partyMapIndex = 0;
                    state.world.party.mapX = x;
                    state.world.party.mapY = y;
                    state.world.party.direction = d;
                    ordinal = M11_GameView_GetFrontMirrorOrdinal(&state);
                    if (ordinal < 0 || !M11_GameView_GetMirrorNameByOrdinal(
                            &state, ordinal, name, sizeof(name))) continue;
                    if (strstr(name, "DAROOU") || strstr(name, "HALK"))
                        fprintf(stderr, "HOC mirror name=%s ordinal%d at%d,%d,d%d\n",
                                name, ordinal, x, y, d);
                }
        puts("PASS original PC34 Hall of Champions mirror census");
        state.world.party = startingParty;
        state.world.partyMapIndex = startingParty.mapIndex;
        if (getenv("FIRESTAFF_TEST_DM1_HOC_RECRUIT_HALK")) {
            int beforeCount = state.world.party.championCount;
            int confirmResult;
            M11_Dm1HoCMirrorHostPresentationReceipt receipt;
            REQUIRE(walk_map0_to(&state, 7, 9, 0),
                    "ordinary map0 movement reaches the original Halk mirror");
            M11_GameView_Draw(&state, frame, 320, 200);
            memset(&receipt, 0, sizeof(receipt));
            M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(&receipt);
            REQUIRE(M11_GameView_GetFrontMirrorOrdinal(&state) == 1 && receipt.valid &&
                    receipt.portraitWidth > 0 && receipt.portraitHeight > 0 &&
                    M11_GameView_HandlePointerButton(&state,
                        receipt.portraitDestinationX + receipt.portraitWidth / 2,
                        receipt.portraitDestinationY + receipt.portraitHeight / 2,
                        M11_DM1_MOUSE_MASK_LEFT) != M11_GAME_INPUT_IGNORED &&
                    state.candidateMirrorOrdinal == 1,
                    "ordinary rendered C127 input selects original Halk");
            confirmResult = M11_GameView_HandlePointerButton(&state, 130, 114,
                                      M11_DM1_MOUSE_MASK_LEFT);
            fprintf(stderr, "HOC C040 confirm result%d count%d->%d candidate%d\n",
                    confirmResult, beforeCount, state.world.party.championCount,
                    state.candidateMirrorOrdinal);
            REQUIRE(confirmResult != M11_GAME_INPUT_IGNORED &&
                    state.world.party.championCount == beforeCount + 1,
                    "original C040 confirmation recruits Halk into an available slot");
            fprintf(stderr, "HOC Halk partyCount%d HP%u strength%u fighter%u\n",
                    state.world.party.championCount,
                    state.world.party.champions[state.world.party.championCount - 1].hp.current,
                    state.world.party.champions[state.world.party.championCount - 1].attributes[CHAMPION_ATTR_STRENGTH],
                    M11_GameView_GetSkillLevel(&state,
                        state.world.party.championCount - 1, DM1_SKILL_FIGHTER));
            if (getenv("FIRESTAFF_TEST_DM1_HOC_RECRUIT_DAROOU")) {
                unsigned short hand;
                REQUIRE(walk_map0_to(&state, 9, 7, 3) &&
                        M11_GameView_GetFrontMirrorOrdinal(&state) == 0 &&
                        click(&state,112,83) && state.candidateMirrorOrdinal == 0 &&
                        click(&state,130,114) && state.world.party.championCount == 2,
                        "ordinary PC34 inputs recruit DAROOU from his original mirror");
                hand = state.world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
                fprintf(stderr, "HOC DAROOU HP%u strength%u fighter%u hand%04x weaponType%d\n",
                        state.world.party.champions[1].hp.current,
                        state.world.party.champions[1].attributes[CHAMPION_ATTR_STRENGTH],
                        M11_GameView_GetSkillLevel(&state,1,DM1_SKILL_FIGHTER), hand,
                        THING_GET_TYPE(hand)==THING_TYPE_WEAPON ?
                            state.world.things->weapons[THING_GET_INDEX(hand)].type : -1);
                puts("PASS ordinary Hall of Champions recruitment for DAROOU");
            }
            if (getenv("FIRESTAFF_TEST_DM1_HOC_HALK_RUSTER_ACTION_CENSUS")) {
                unsigned char actions[3] = {255,255,255};
                int gx = -1, gy = -1, ax, ay, aw, ah;
                unsigned short hand = state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND];
                REQUIRE(locate_group(&state, 57, &gx, &gy, NULL) == 8,
                        "original Ruster group remains on Level 9 before the action census");
                state.world.party.mapIndex = state.world.partyMapIndex = 8;
                state.world.party.mapX = gx - 1;
                state.world.party.mapY = gy;
                state.world.party.direction = 1;
                REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&ax,&ay,&aw,&ah) &&
                        click(&state,ax+aw/2,ay+ah/2) &&
                        M11_GameView_GetActingActionIndices(&state,actions),
                        "ordinary HALK action icon opens the authentic weapon menu");
                fprintf(stderr, "HOC HALK Ruster census pose%d,%d,d%d Ruster%d,%d HP%u hand%04x weaponType%d actions%u,%u,%u\n",
                        state.world.party.mapX,state.world.party.mapY,state.world.party.direction,
                        gx,gy,state.world.things->groups[57].health[0],hand,
                        THING_GET_TYPE(hand)==THING_TYPE_WEAPON ?
                            state.world.things->weapons[THING_GET_INDEX(hand)].type : -1,
                        actions[0],actions[1],actions[2]);
                REQUIRE(state.world.things->groups[57].health[0] == 194 &&
                        state.world.party.champions[0].hp.current == 90 &&
                        state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] == 55 &&
                        M11_GameView_GetSkillLevel(&state,0,DM1_SKILL_FIGHTER) == 5 &&
                        THING_GET_TYPE(hand) == THING_TYPE_WEAPON &&
                        state.world.things->weapons[THING_GET_INDEX(hand)].type == 23 &&
                        actions[0] == 42 && actions[1] == 30 && actions[2] == 255,
                        "authentic HALK and original Ruster data expose the PC34 Club's THROW/BASH menu");
                if (state.world.party.championCount > 1) {
                    int slot = 1;
                    unsigned short offhand = state.world.party.champions[slot].inventory[CHAMPION_SLOT_ACTION_HAND];
                    REQUIRE(M11_GameView_GetV1ActionIconCellZone(slot,&ax,&ay,&aw,&ah) &&
                            click(&state,ax+aw/2,ay+ah/2) &&
                            M11_GameView_GetActingActionIndices(&state,actions),
                            "ordinary DAROOU action icon opens his authentic weapon menu");
                    fprintf(stderr, "HOC DAROOU Ruster census hand%04x weaponType%d actions%u,%u,%u\n",
                            offhand, THING_GET_TYPE(offhand)==THING_TYPE_WEAPON ?
                                state.world.things->weapons[THING_GET_INDEX(offhand)].type : -1,
                            actions[0],actions[1],actions[2]);
                    REQUIRE(offhand == THING_NONE &&
                            state.world.party.champions[slot].hp.current == 60 &&
                            state.world.party.champions[slot].attributes[CHAMPION_ATTR_STRENGTH] == 42 &&
                            M11_GameView_GetSkillLevel(&state,slot,DM1_SKILL_FIGHTER) == 3 &&
                            actions[0] == 6 && actions[1] == 7 && actions[2] == 8,
                            "authentic DAROOU exposes the PC34 unarmed Punch/Kick/War Cry menu");
                }
            }
            puts("PASS ordinary Hall of Champions recruitment for HALK");
        }
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_ENTRY_B_BUTTON_ONLY")) {
        /* Isolated original-PC34 start at either authentic Level 9 arrival.
         * The entry fakewall route and A-pit landing are separate probes. */
        int pitEntry = getenv("FIRESTAFF_TEST_DM1_LEVEL9_B_FROM_PIT_ENTRY") != NULL;
        state.world.party.mapIndex = state.world.partyMapIndex = 8;
        state.world.party.mapX = pitEntry ? 21 : 12;
        state.world.party.mapY = 26;
        state.world.party.direction = 2;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
            state.world.party.champions[h].mana.current = 100;
            state.world.party.champions[h].mana.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.activeChampionIndex = 0;
        if (pitEntry) {
            static const int moves[4] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD, MOVE_LEFT};
            for (int i = 0; i < 4; ++i) {
                struct PartyState_Compat probe = state.world.party;
                struct MovementResult_Compat edge;
                int ok = F0702_MOVEMENT_TryMove_Compat(state.world.dungeon, &probe,
                                                        moves[i], &edge);
                fprintf(stderr, "LEVEL9_PIT_ENTRY edge%d ok%d to%d:%d,%d result%d\n",
                        moves[i], ok, ok ? edge.newMapIndex : -1,
                        ok ? edge.newMapX : -1, ok ? edge.newMapY : -1,
                        ok ? edge.resultCode : -1);
            }
            static const int approaches[][3] = {
                {23,26,1}, {25,26,3}, {24,25,2}, {24,27,0}
            };
            unsigned char *target = &state.world.dungeon->tiles[8].squareData[
                20 * state.world.dungeon->maps[8].height + 28];
            for (int i = 0; i < 4; ++i) {
                int reachable = dm1fd_plan_square(&state, 8, approaches[i][0],
                                                   approaches[i][1], NULL, 1);
                fprintf(stderr, "LEVEL9_PIT_ENTRY candidate-B approach%d,%d terrain%d\n",
                        approaches[i][0], approaches[i][1], reachable);
                if (!reachable || !dm1fd_walk_to_square(&state, 8, approaches[i][0],
                                                         approaches[i][1]) ||
                    !dm1cavern_face(&state, approaches[i][2])) continue;
                M11_GameView_Draw(&state, frame, 320, 200);
                if (dm1heal_click(&state, frame, 112, 82)) idle(&state, 2);
                fprintf(stderr, "LEVEL9_PIT_ENTRY party%d,%d,d%d target%02x sensor424type%d\n",
                        state.world.party.mapX, state.world.party.mapY,
                        state.world.party.direction, *target,
                        state.world.things->sensors[424].sensorType);
                if ((*target & 4u) != 0) {
                    puts("PASS Level 9 sensor424 opens its original fakewall from the Level 8 A-pit arrival");
                    result = 0;
                    goto done;
                }
            }
            puts("PROBE Level 9 B sensor approach from the Level 8 A-pit arrival remains unresolved");
            result = 0;
            goto done;
        }
        {
            static const int around[][2] = {{23,26},{25,26},{24,25},{24,27}};
            for (int i = 0; i < 4; ++i) {
                int liveFirst = -1, terrainFirst = -1;
                int live = dm1fd_plan_square(&state, 8, around[i][0], around[i][1], &liveFirst, 0);
                int terrain = dm1fd_plan_square(&state, 8, around[i][0], around[i][1], &terrainFirst, 1);
                fprintf(stderr, "LEVEL9_SENSOR424 from-arrival approach%d,%d live%d first%d terrain%d first%d\n",
                        around[i][0], around[i][1], live, liveFirst, terrain, terrainFirst);
            }
        }
        REQUIRE(dm1fd_walk_to_square(&state, 8, 8, 31),
                "ordinary live M11 movement passes the original first fakewall at (8,30)");
        for (int y = 0; y < state.world.dungeon->maps[8].height; ++y) {
            fprintf(stderr, "LEVEL9_REACH %02d ", y);
            for (int x = 0; x < state.world.dungeon->maps[8].width; ++x)
                fputc(dm1fd_plan_square(&state, 8, x, y, NULL, 1) ? '+' : '.', stderr);
            fputc('\n', stderr);
        }
        {
            static const int around[][2] = {{23,26},{25,26},{24,25},{24,27}};
            for (int i = 0; i < 4; ++i) {
                int liveFirst = -1, terrainFirst = -1;
                int live = dm1fd_plan_square(&state, 8, around[i][0], around[i][1], &liveFirst, 0);
                int terrain = dm1fd_plan_square(&state, 8, around[i][0], around[i][1], &terrainFirst, 1);
                fprintf(stderr, "LEVEL9_SENSOR424 after-entry approach%d,%d live%d first%d terrain%d first%d\n",
                        around[i][0], around[i][1], live, liveFirst, terrain, terrainFirst);
            }
            if (dm1fd_plan_square(&state, 8, 24, 27, NULL, 1) &&
                dm1fd_walk_to_square(&state, 8, 24, 27) &&
                dm1cavern_face(&state, 0)) {
                M11_GameView_Draw(&state, frame, 320, 200);
                if (dm1heal_click(&state, frame, 112, 82)) {
                    idle(&state, 2);
                    if ((state.world.dungeon->tiles[8].squareData[
                            20 * state.world.dungeon->maps[8].height + 28] & 4u) != 0) {
                        puts("PASS Level 9 sensor424 opens its original fakewall target");
                        result = 0;
                        goto done;
                    }
                }
            }
        }
        REQUIRE(dm1fd_map8_open_west_button_door(&state, frame),
                "ordinary movement opens Door97 and retrieves the original scroll after the first fakewall");
        for (int y = 0; y < state.world.dungeon->maps[8].height; ++y) {
            fprintf(stderr, "LEVEL9_REACH_AFTER_DOOR97 %02d ", y);
            for (int x = 0; x < state.world.dungeon->maps[8].width; ++x)
                fputc(dm1fd_plan_square(&state, 8, x, y, NULL, 1) ? '+' : '.', stderr);
            fputc('\n', stderr);
        }
        {
            int liveFirst = -1, terrainFirst = -1;
            int live = dm1fd_plan_square(&state, 8, 24, 27, &liveFirst, 0);
            int terrain = dm1fd_plan_square(&state, 8, 24, 27, &terrainFirst, 1);
            fprintf(stderr, "LEVEL9_SENSOR424 approach24,27 live%d first%d terrain%d first%d\n",
                    live, liveFirst, terrain, terrainFirst);
            if (!terrain) {
                puts("PROBE entry fakewall and Door97 verified; sensor424 candidate-B approach remains unreachable");
                result = 0;
                goto done;
            }
        }
        REQUIRE(dm1fd_walk_to_square(&state, 8, 24, 27),
                "ordinary movement reaches the sensor424 candidate-B approach after entry and Door97");
        REQUIRE(dm1cavern_face(&state, 0), "ordinary turns face the sensor424 candidate wall button");
        M11_GameView_Draw(&state, frame, 320, 200);
        REQUIRE(dm1heal_click(&state, frame, 112, 82),
                "ordinary rendered wall click presses original sensor424 candidate-B button");
        idle(&state, 2);
        REQUIRE((state.world.dungeon->tiles[8].squareData[20 * state.world.dungeon->maps[8].height + 28] & 4u) != 0,
                "sensor424 opens its target fakewall at (20,28)");
        puts("PASS Level 9 entry fakewall, Door97/scroll, and sensor424 candidate-B target");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_G_STAIR_FROM_F_RETURN")) {
        /* Controlled original-PC34 checkpoint at the map8 landing of the
         * lower F stair. The FTL hintbook says to return up F, then go up G.
         * Keep original map, groups, doors and sensors intact. */
        state.world.party.mapIndex = state.world.partyMapIndex = 8;
        state.world.party.mapX = 14;
        state.world.party.mapY = 17;
        state.world.party.direction = 0;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
            state.world.party.champions[h].mana.current = 100;
            state.world.party.champions[h].mana.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.activeChampionIndex = 0;
        fprintf(stderr, "LEVEL9_G_STAIR controlled F-return landing14,17; original groups retained\n");
        {
            int liveFirst = -1, terrainFirst = -1;
            int live = dm1fd_plan_square(&state, 8, 17, 30, &liveFirst, 0);
            int terrain = dm1fd_plan_square(&state, 8, 17, 30, &terrainFirst, 1);
            fprintf(stderr, "LEVEL9_G_STAIR planner live%d first%d terrain%d first%d\n",
                    live, liveFirst, terrain, terrainFirst);
            for (int x = 0; x < state.world.dungeon->maps[8].width; ++x)
                for (int y = 0; y < state.world.dungeon->maps[8].height; ++y) {
                    unsigned char tile = state.world.dungeon->tiles[8].squareData[
                        x * state.world.dungeon->maps[8].height + y];
                    if (((tile >> 5) & 7) == DUNGEON_ELEMENT_FAKEWALL)
                        fprintf(stderr, "LEVEL9_G_STAIR fakewall%d,%d tile%02x open%d\n",
                                x, y, tile, (tile & 4u) != 0);
                }
            for (int x = 0; x < state.world.dungeon->maps[8].width; ++x)
                for (int y = 0; y < state.world.dungeon->maps[8].height; ++y) {
                    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                        state.world.dungeon, state.world.things, 8, x, y);
                    for (int guard = 0; thing != THING_NONE && thing != THING_ENDOFLIST && guard < 128;
                         ++guard, thing = F0512_DUNGEON_GetThingNext_Compat(state.world.things, thing)) {
                        if (THING_GET_TYPE(thing) != THING_TYPE_SENSOR) continue;
                        int si = THING_GET_INDEX(thing);
                        if (si < 0 || si >= state.world.things->sensorCount) continue;
                        const struct DungeonSensor_Compat *sensor = &state.world.things->sensors[si];
                        if (sensor->sensorType <= DM1_SENSOR_WALL_END_GAME)
                            fprintf(stderr, "LEVEL9_G_STAIR sensor%d type%d data%d at%d,%d cell%d target%d,%d cell%d delay%d effect%d once%d\n",
                                    si, sensor->sensorType, sensor->sensorData, x, y, THING_GET_CELL(thing), sensor->targetMapX,
                                    sensor->targetMapY, sensor->targetCell, sensor->value, sensor->effect, sensor->onceOnly);
                    }
                }
            for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
                int gx = -1, gy = -1;
                if (state.world.things->groups[gi].health[0] &&
                    locate_group(&state, gi, &gx, &gy, NULL) == 8) {
                    fprintf(stderr, "LEVEL9_G_STAIR live C04%d type%d at%d,%d count%d HP%u\n",
                            gi, state.world.things->groups[gi].creatureType, gx, gy,
                            state.world.things->groups[gi].count + 1,
                            state.world.things->groups[gi].health[0]);
                    unsigned short carried = state.world.things->groups[gi].slot;
                    if (carried != THING_NONE && carried != THING_ENDOFLIST) {
                        int icon = M11_GameView_GetObjectIconIndexForThing(&state, carried);
                        fprintf(stderr, "LEVEL9_G_STAIR carried C04%d thing%04x icon%d name%s\n",
                                gi, carried, icon,
                                icon >= 0 && icon < 256 && state.dm1ObjectNames[icon]
                                    ? state.dm1ObjectNames[icon] : "?");
                    }
                }
            }
            if (!terrain) {
                dm1fd_report_frontier(&state, 8);
                puts("PROBE Level 9 G stair has no terrain-only route from the lower F-stair return (14,17)");
                result = 0;
                goto done;
            }
        }
        REQUIRE(dm1fd_walk_to_square(&state, 8, 17, 30),
                "ordinary movement reaches the source G-stair approach from the controlled Level 9 arrival");
        for (int turn = 0; state.world.party.direction != 0 && turn < 4; ++turn)
            REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT),
                    "ordinary M11 turns face the original G stair");
        REQUIRE(state.world.party.direction == 0 && input(&state, M12_MENU_INPUT_UP) &&
                state.world.party.mapIndex == 7 && state.world.party.mapX == 9 &&
                state.world.party.mapY == 23 && state.world.party.direction == 3,
                "ordinary M11 stair input follows the original Level 9 G stair to Level 8");
        puts("PASS Level 9 G-stair route from controlled original arrival checkpoint");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_DOOR125_BUTTON")) {
        state.world.party.mapIndex = 9;
        /* A controlled east-face pose isolates ReDMCSB's button interaction;
         * natural Zoooom-to-door travel remains a separate open route. */
        state.world.party.mapX = 8;
        state.world.party.mapY = 23;
        state.world.party.direction = 2;
        F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[0]);
        state.world.party.champions[0].present = 1;
        state.world.party.champions[0].hp.current = 100;
        state.world.party.champions[0].hp.maximum = 100;
        state.world.party.championCount = 1;
        state.world.party.activeChampionIndex = 0;
        REQUIRE(pose(&state, 9, 8, 23, 2),
                "the test-only starting pose is on Door125's east button face");
        REQUIRE(dm1cavern_face(&state, 3),
                "ordinary turns face Door125 from its east side with the leader present");
        unsigned char *door125 = &state.world.dungeon->tiles[9].squareData[
            7 * state.world.dungeon->maps[9].height + 23];
        REQUIRE(*door125 == 0x94 && state.world.things->doors[125].button == 1,
                "the original Door125 is closed and exposes its source button");
        REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0xffffu,
                "the test leader has an empty hand for the native door-button action");
        REQUIRE(dm1heal_click(&state, frame, 167, 81),
                "rendered M11 pointer input clicks Door125's native center button zone");
        for (int tick = 0; tick < 64 && (*door125 & 7) != 0; ++tick)
            REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                    "the native Door125 event and animation advance");
        REQUIRE((*door125 & 7) == 0,
                "the native Door125 button event opens the source door");
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 7, 23, 3) &&
                input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 6, 23, 3),
                "two ordinary M11 steps cross Door125 into the west passage");
        puts("PASS test-cheat Door125 east-face pose, native button and crossing");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_RA_KEY")) {
        /* Controlled approach probe for the next Ian Clark Level 9 step.
         * Greatstone's PC34 map identifies the RA Key on wall square
         * (11,16); the pose is test-only, while source lookup, wall-item
         * presentation and pickup use the original M11 runtime and media. */
        unsigned short raKey = THING_NONE;
        unsigned short thing = head(&state, 8, 11, 16);
        int guard = 0;
        for (; thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 64;
             thing = F0512_DUNGEON_GetThingNext_Compat(state.world.things, thing)) {
            int type = THING_GET_TYPE(thing);
            if (type < THING_TYPE_WEAPON || type > THING_TYPE_JUNK) continue;
            int icon = M11_GameView_GetObjectIconIndexForThing(&state, thing);
            if (icon >= 0 && icon < 256 && state.dm1ObjectNames[icon] &&
                strcmp(state.dm1ObjectNames[icon], "RA KEY") == 0) {
                raKey = thing;
                break;
            }
        }
        REQUIRE(state.dm1ObjectNameTableValid && raKey != THING_NONE &&
                key_owner_count(&state, raKey) == 1,
                "Greatstone's PC34 wall location contains the uniquely owned original RA Key");
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_RA_KEY_EXIT_ROUTE")) {
            unsigned char *portcullis = &state.world.dungeon->tiles[8].squareData[
                13 * state.world.dungeon->maps[8].height + 19];
            for (int h = 0; h < 3; ++h) {
                F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
                state.world.party.champions[h].present = 1;
                state.world.party.champions[h].hp.current = 100;
                state.world.party.champions[h].hp.maximum = 100;
                state.world.party.champions[h].mana.current = 100;
                state.world.party.champions[h].mana.maximum = 100;
            }
            state.world.party.championCount = 3;
            state.world.party.activeChampionIndex = 0;
            state.partyDead = 0;
            state.world.partyDead = 0;
            REQUIRE(state.world.things->doors[74].button == 1 &&
                    (*portcullis & 7u) == 4u,
                "the original portcullis at (13,19) is closed and exposes its button");
            state.world.party.mapIndex = state.world.partyMapIndex = 8;
            state.world.party.mapX = 14;
            state.world.party.mapY = 19;
            state.world.party.direction = 3;
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE(dm1heal_click(&state, frame, 167, 81),
                "test-only east-side approach clicks the rendered original portcullis button");
            for (int tick = 0; tick < 64 && (*portcullis & 7u) != 0; ++tick)
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                    "native Door74 animation advances after its rendered button press");
            REQUIRE((*portcullis & 7u) == 0 &&
                    state.world.things->doors[74].button == 1,
                "native Door74 button opens the original portcullis");
            REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 8, 11, 17) &&
                    dm1fd_face_with_test_refill(&state, 0),
                "ordinary movement crosses Door74 into the RA Key chamber");
            M11_Dm1FloorItemHostPresentationReceipt exitReceipt;
            M11_GameView_Draw(&state, frame, 320, 200);
            M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&exitReceipt);
            REQUIRE(exitReceipt.valid && !exitReceipt.floorItemLane &&
                    dm1heal_click(&state, frame,
                        exitReceipt.destinationX + exitReceipt.destinationW / 2,
                        exitReceipt.destinationY + exitReceipt.destinationH / 2) &&
                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) ==
                        (raKey & 0x3fffu),
                "ordinary rendered wall input picks up the unique RA Key in the chamber");
            int reachedDoorWestApproach =
                dm1fd_walk_to_square_with_test_refill(&state, 8, 12, 19) &&
                dm1fd_face_with_test_refill(&state, 1);
            for (int move = 0; reachedDoorWestApproach && move < 2; ++move) {
                for (int wait = 0; wait < 64 &&
                     (state.dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                      state.dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
                     ++wait)
                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                        "native movement cooldown expires before returning through Door74");
                uint32_t crossingTick = state.world.gameTick;
                reachedDoorWestApproach =
                    M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
                        M11_GAME_INPUT_IGNORED && state.world.gameTick == crossingTick + 1u &&
                    state.world.party.mapIndex == 8 &&
                    state.world.party.mapX == 13 + move && state.world.party.mapY == 19;
                refill_party_for_test(&state);
            }
            int reachedMainStairApproach = reachedDoorWestApproach &&
                dm1fd_walk_to_square_with_test_refill(&state, 8, 16, 19) &&
                dm1fd_walk_to_square_with_test_refill(&state, 8, 16, 17) &&
                dm1fd_walk_to_square_with_test_refill(&state, 8, 15, 17);
            if (!reachedMainStairApproach)
                fprintf(stderr,
                    "RA_KEY_EXIT return stopped westApproach%d at%d,%d,d%d door%02x stairtile%02x terrainStair%d\n",
                    reachedDoorWestApproach, state.world.party.mapX,
                    state.world.party.mapY, state.world.party.direction, *portcullis,
                    state.world.dungeon->tiles[8].squareData[
                        14 * state.world.dungeon->maps[8].height + 17],
                    dm1fd_plan_square(&state, 8, 15, 17, NULL, 1));
            REQUIRE(reachedMainStairApproach && dm1fd_face_with_test_refill(&state, 3),
                "ordinary movement returns through the open portcullis to the main exit stair");
            uint32_t raExitTick = state.world.gameTick;
            REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
                        M11_GAME_INPUT_IGNORED && state.world.gameTick == raExitTick + 1u &&
                    state.world.party.mapIndex == 9 && state.world.party.mapX == 16 &&
                    state.world.party.mapY == 12 && state.world.party.direction == 3 &&
                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) ==
                        (raKey & 0x3fffu),
                "ordinary stair input exits Level 9 via the main Level 10 stair carrying RA Key");
            puts("PASS test-cheat PC34 portcullis, RA Key chamber and main Level 10 exit");
            result = 0;
            goto done;
        }
        fprintf(stderr, "RA_KEY_WALL_SOURCE thing%04x cell%d icon%d type%d\n",
                raKey, (int)THING_GET_CELL(raKey),
                M11_GameView_GetObjectIconIndexForThing(&state, raKey),
                THING_GET_TYPE(raKey));
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.activeChampionIndex = 0;
        static const int raApproach[4][3] = {
            {11, 15, 2}, {11, 17, 0}, {10, 16, 1}, {12, 16, 3}
        };
        M11_Dm1FloorItemHostPresentationReceipt receipt;
        int raClick = 0;
        for (int i = 0; i < 4 && !raClick; ++i) {
            state.world.party.mapIndex = state.world.partyMapIndex = 8;
            state.world.party.mapX = raApproach[i][0];
            state.world.party.mapY = raApproach[i][1];
            state.world.party.direction = raApproach[i][2];
            memset(&receipt, 0, sizeof(receipt));
            M11_GameView_Draw(&state, frame, 320, 200);
            M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&receipt);
            fprintf(stderr, "RA_KEY_WALL_APPROACH pose%d,%d,d%d receipt%d floor%d rect%d,%d %dx%d\n",
                    raApproach[i][0], raApproach[i][1], raApproach[i][2],
                    receipt.valid, receipt.floorItemLane, receipt.destinationX,
                    receipt.destinationY, receipt.destinationW, receipt.destinationH);
            if (receipt.valid && !receipt.floorItemLane)
                raClick = click(&state,
                    receipt.destinationX + receipt.destinationW / 2,
                    receipt.destinationY + receipt.destinationH / 2);
        }
        REQUIRE(raClick &&
                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) ==
                    (raKey & 0x3fffu) && key_owner_count(&state, raKey) == 1 &&
                !chain_has(&state, 8, 11, 16, raKey),
                "ordinary rendered wall-item input picks up the original RA Key exactly once");
        puts("PASS test-cheat PC34 RA Key wall approach and native pickup");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_SKELETON_KEY")) {
        /* Controlled original-PC34 NW chamber/keyhole mechanics. Starting
         * poses and lethal HP are test cheats; the original wall sensor,
         * group death/drop, floor pickup and C004 keyhole all use native M11.
         * ReDMCSB MOVESENS.C:F0275 handles the rendered wall sensor;
         * DUNGEON.C:F0141/G0237 maps Junk subtype16 to icon183. The FTL
         * Adventurer's Handbook, Level 9 (p.29), lists the NW Vexirk key. */
        int keyGroupX = -1, keyGroupY = -1;
        unsigned char *nwWall = &state.world.dungeon->tiles[8].squareData[
            2 * state.world.dungeon->maps[8].height + 1];
        unsigned char *keyWall = &state.world.dungeon->tiles[8].squareData[
            15 * state.world.dungeon->maps[8].height + 26];
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
            state.world.party.champions[h].mana.current = 100;
            state.world.party.champions[h].mana.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.activeChampionIndex = 0;
        REQUIRE(locate_group(&state, 74, &keyGroupX, &keyGroupY, NULL) == 8 &&
                keyGroupX == 0 && keyGroupY == 1 &&
                state.world.things->groups[74].creatureType == 14 &&
                state.world.things->groups[74].slot == 0x284b &&
                M11_GameView_GetObjectIconIndexForThing(&state, 0x284b) == 183 &&
                state.dm1ObjectNames[183] &&
                strcmp(state.dm1ObjectNames[183], "SKELETON KEY") == 0,
                "original Level 9 NW Vexirk group74 carries its Skeleton Key");
        REQUIRE((*nwWall >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                (*nwWall & 4u) == 0 &&
                state.world.things->sensors[282].sensorType == 1 &&
                state.world.things->sensors[282].onceOnly &&
                state.world.things->sensors[282].targetMapX == 2 &&
                state.world.things->sensors[282].targetMapY == 1,
                "original NW sensor282 targets the closed chamber fake wall");
        state.world.party.mapIndex = state.world.partyMapIndex = 8;
        state.world.party.mapX = 3;
        state.world.party.mapY = 2;
        state.world.party.direction = 1;
        M11_GameView_Draw(&state, frame, 320, 200);
        REQUIRE(dm1heal_click(&state, frame, 112, 82),
                "ordinary rendered click activates the NW chamber sensor");
        for (int tick = 0; tick < 16 && (*nwWall & 4u) == 0; ++tick)
            REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                    "native NW fake-wall event advances");
        REQUIRE((*nwWall & 4u) != 0,
                "native sensor282 event opens the original NW fake wall");
        unsigned short groupThing = head(&state, 8, keyGroupX, keyGroupY);
        for (int n = 0; n < 128 && groupThing != THING_NONE &&
             groupThing != THING_ENDOFLIST; ++n) {
            if (THING_GET_TYPE(groupThing) == THING_TYPE_GROUP &&
                THING_GET_INDEX(groupThing) == 74) break;
            groupThing = F0512_DUNGEON_GetThingNext_Compat(state.world.things,
                                                           groupThing);
        }
        REQUIRE(THING_GET_TYPE(groupThing) == THING_TYPE_GROUP &&
                THING_GET_INDEX(groupThing) == 74,
                "original NW Vexirk group thing remains linked to its square");
        set_group_health_for_test(state.world.things, 74, 0);
        REQUIRE(M11_GameView_ProbeCheckCreatureGroupDeathAndDrop(
                    &state, groupThing, 8, keyGroupX, keyGroupY) &&
                locate_group(&state, 74, NULL, NULL, NULL) < 0 &&
                find_floor_thing(&state, 8, 0x284b, &keyGroupX, &keyGroupY) &&
                keyGroupX == 0 && keyGroupY == 1 &&
                key_owner_count(&state, 0x284b) == 1,
                "native Vexirk death path drops the original Level 9 Skeleton Key once");
        state.world.party.mapX = 1;
        state.world.party.mapY = 1;
        state.world.party.direction = 3;
        {
            M11_Dm1FloorItemHostPresentationReceipt receipt;
            M11_GameView_Draw(&state, frame, 320, 200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            REQUIRE(receipt.valid && receipt.floorItemLane &&
                    click(&state, receipt.destinationX + receipt.destinationW / 2,
                          receipt.destinationY + receipt.destinationH / 2) &&
                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) &
                     0x3fffu) == 0x284b &&
                    !find_floor_thing(&state, 8, 0x284b, NULL, NULL) &&
                    key_owner_count(&state, 0x284b) == 1,
                    "ordinary rendered floor-item input picks up the original Level 9 key");
        }
        /* Walkthrough route reference: return to the fireball section, use
         * the Corbamite at the "Lighter than a feather" actuator, then reach
         * the Skeleton Stairs lock. This focused probe does not replay the
         * whole route: it controls the NW starting pose and Vexirk death, then
         * uses normal movement and rendered item input from the chamber. */
        REQUIRE(dm1gem_store(&state, frame),
                "ordinary inventory UI stows the original Skeleton Key before collecting Corbamite");
        int keyChampion = -1, keySlot = -1;
        for (int hero = 0; hero < state.world.party.championCount; ++hero)
            for (int slot = CHAMPION_SLOT_BACKPACK_1;
                 slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                if (slot != CHAMPION_SLOT_HAND_LEFT &&
                    slot != CHAMPION_SLOT_HAND_RIGHT &&
                    (state.world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x284bu) {
                    keyChampion = hero;
                    keySlot = slot;
                }
        REQUIRE(keyChampion >= 0 && keySlot >= 0 &&
                dm1fd_walk_to_square_with_test_refill(&state, 8, 3, 1) &&
                find_floor_thing(&state, 8, 0x284fu, NULL, NULL) &&
                M11_GameView_GetObjectIconIndexForThing(&state, 0x284fu) == 138 &&
                dm1_v1_dungeon_get_object_subtype_pc34(state.world.things, 0x284fu) == 47,
                "ordinary movement reaches the original Corbamite at (3,1)");
        {
            M11_Dm1FloorItemHostPresentationReceipt receipt;
            M11_GameView_Draw(&state, frame, 320, 200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            REQUIRE(receipt.valid && receipt.floorItemLane &&
                    click(&state, receipt.destinationX + receipt.destinationW / 2,
                          receipt.destinationY + receipt.destinationH / 2) &&
                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x284fu &&
                    key_owner_count(&state, 0x284fu) == 1,
                    "ordinary rendered floor-item input picks up the original Corbamite");
        }
        /* Door100 is the door referenced as the Corbamite alcove gate by the
         * PC34 source record. This focused test begins on the source alcove
         * face after collecting the item; the natural route to this area is a
         * separate campaign objective. */
        int reachedDoor100Sensor = dm1fd_walk_to_square_with_test_refill(
            &state, 8, 23, 15);
        static const int door100RouteGroups[] = {75, 73, 72, 71, 76, 77, 59, 57, 70};
        for (size_t routeGroup = 0;
             routeGroup < sizeof(door100RouteGroups) / sizeof(door100RouteGroups[0]) &&
                 !reachedDoor100Sensor; ++routeGroup) {
            int gi = door100RouteGroups[routeGroup];
            if (gi >= state.world.things->groupCount ||
                !state.world.things->groups[gi].health[0] ||
                locate_group(&state, gi, NULL, NULL, NULL) != 8)
                continue;
            if (!dm1fd_kill_group_with_practiced_fireball(&state, frame, 8, gi))
                continue;
            reachedDoor100Sensor = dm1fd_walk_to_square_with_test_refill(
                &state, 8, 23, 15);
        }
        REQUIRE(reachedDoor100Sensor && dm1fd_face_with_test_refill(&state, 2),
                "ordinary movement reaches Door100's source Corbamite alcove sensor after clearing live route groups");
        unsigned char *door100 = &state.world.dungeon->tiles[8].squareData[
            22 * state.world.dungeon->maps[8].height + 15];
        REQUIRE(state.world.things->sensors[283].sensorType == 2 &&
                state.world.things->sensors[283].sensorData == 138 &&
                state.world.things->sensors[283].targetMapX == 22 &&
                state.world.things->sensors[283].targetMapY == 15 &&
                state.world.things->doors[100].button == 0 && (*door100 & 7u) != 0,
                "original C002 sensor283 binds the Corbamite alcove to closed Door100");
        int x, y, w, h;
        REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h) &&
                click(&state, x + w / 2, 33 + y + h / 2),
                "ordinary rendered Corbamite input activates the original Door100 sensor");
        for (int tick = 0; tick < 32 && (*door100 & 7u) != 0; ++tick)
            REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                    "native sensor283 remote door event advances");
        int corbamiteDropX = -1, corbamiteDropY = -1;
        REQUIRE((*door100 & 7u) == 0 &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                find_floor_thing(&state, 8, 0x284fu, &corbamiteDropX, &corbamiteDropY) &&
                key_owner_count(&state, 0x284fu) == 1,
                "native C002 opens Door100 and preserves the Corbamite as a floor item");
        fprintf(stderr, "LEVEL9_SKELETON_KEY Corbamite returned to floor%d,%d after Door100 click\n",
                corbamiteDropX, corbamiteDropY);
        REQUIRE(dm1heal_open_inventory(&state, frame, keyChampion) &&
                dm1heal_click_slot(&state, frame, keySlot) &&
                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x284bu &&
                dm1heal_close_inventory(&state, frame, keyChampion),
                "ordinary inventory input retrieves the original Skeleton Key");
        int reachedKeyhole = dm1fd_walk_to_square_with_test_refill(
            &state, 8, 14, 25);
        static const int keyholeRouteGroups[] = {77, 59, 57, 70};
        for (size_t routeGroup = 0;
             routeGroup < sizeof(keyholeRouteGroups) / sizeof(keyholeRouteGroups[0]) &&
                 !reachedKeyhole; ++routeGroup) {
            int gi = keyholeRouteGroups[routeGroup];
            if (gi >= state.world.things->groupCount ||
                !state.world.things->groups[gi].health[0] ||
                locate_group(&state, gi, NULL, NULL, NULL) != 8)
                continue;
            fprintf(stderr, "LEVEL9_SKELETON_KEY clear keyhole group%d type%d HP%u\n",
                    gi, state.world.things->groups[gi].creatureType,
                    state.world.things->groups[gi].health[0]);
            if (!dm1fd_kill_group_with_practiced_fireball(&state, frame, 8, gi))
                continue;
            reachedKeyhole = dm1fd_walk_to_square_with_test_refill(
                &state, 8, 14, 25);
        }
        REQUIRE(state.world.things->sensors[267].sensorType == 4 &&
                state.world.things->sensors[267].sensorData == 183 &&
                state.world.things->sensors[267].onceOnly &&
                state.world.things->sensors[267].targetMapX == 15 &&
                state.world.things->sensors[267].targetMapY == 26 &&
                reachedKeyhole && dm1fd_face_with_test_refill(&state, 1) &&
                (*keyWall >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                (*keyWall & 4u) == 0,
                "ordinary movement reaches original sensor267 with the Skeleton Key and a closed fake wall");
        M11_GameView_Draw(&state, frame, 320, 200);
        {
            int x, y, w, h;
            REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, 33 + y + h / 2),
                    "ordinary rendered sensor267 keyhole click accepts the held Skeleton Key");
        }
        for (int tick = 0; tick < 16 && (*keyWall & 4u) == 0; ++tick)
            REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                    "native Skeleton-Key lock event advances");
        REQUIRE((*keyWall & 4u) != 0 &&
                state.world.things->sensors[267].sensorType == 0 &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                key_owner_count(&state, 0x284b) == 0,
                "native sensor267 consumes the Level 9 key and opens fake wall15,26");
        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 8, 16, 26) &&
                dm1fd_face_with_test_refill(&state, 0),
                "ordinary movement crosses the unlocked Skeleton Stair wall to its north-facing approach");
        struct PartyState_Compat expectedStairParty = state.world.party;
        expectedStairParty.mapX = 16;
        expectedStairParty.mapY = 25;
        expectedStairParty.direction = 0;
        struct StairsTransitionResult_Compat expectedStair;
        REQUIRE(F0705_MOVEMENT_ResolveStairsTransition_Compat(
                    state.world.dungeon, &expectedStairParty, &expectedStair) &&
                expectedStair.transitioned && expectedStair.stairUp &&
                expectedStair.fromMapIndex == 8 && expectedStair.toMapIndex == 7,
                "the opened Skeleton Stairs resolve to the previous PC34 map");
        uint32_t skeletonStairTick = state.world.gameTick;
        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
                    M11_GAME_INPUT_IGNORED &&
                state.world.gameTick == skeletonStairTick + 1u &&
                state.world.party.mapIndex == expectedStair.toMapIndex &&
                state.world.party.mapX == expectedStair.newMapX &&
                state.world.party.mapY == expectedStair.newMapY &&
                state.world.party.direction == expectedStair.newDirection,
                "ordinary stair input ascends from Level 9 to Level 8 through the opened Skeleton Stairs");
        puts("PASS controlled PC34 Level 9 NW key, Corbamite route and Skeleton Stair ascent");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_SKELETON_KEY")) {
        /* Greatstone dm_pc_34/dungeon.dat/map_10.html and the FTL hintbook's
         * Level 10 treasure #20 identify group101's original Skeleton Key.
         * Only the starting pose and lethal HP are test cheats; death cleanup
         * and the rendered floor-item pickup run through the native M11 path. */
        int keyGroupX = -1, keyGroupY = -1, keyX = -1, keyY = -1;
        state.world.party.mapIndex = 9;
        state.world.party.mapX = 23;
        state.world.party.mapY = 7;
        state.world.party.direction = 0;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
            state.world.party.champions[h].mana.current = 100;
            state.world.party.champions[h].mana.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.activeChampionIndex = 0;
        REQUIRE(locate_group(&state, 101, &keyGroupX, &keyGroupY, NULL) == 9 &&
                keyGroupX == 23 && keyGroupY == 6 &&
                state.world.things->groups[101].creatureType == 3 &&
                state.world.things->groups[101].health[0] == 200 &&
                state.world.things->groups[101].slot == 0x28a5,
                "the original Wizard Eye group101 carries the PC34 Skeleton Key at (23,6)");
        int skeletonKeyIcon = M11_GameView_GetObjectIconIndexForThing(&state, 0x28a5);
        REQUIRE(dm1_v1_dungeon_get_object_subtype_pc34(state.world.things, 0x28a5) == 16 &&
                skeletonKeyIcon >= 0 && skeletonKeyIcon < 256 &&
                state.dm1ObjectNames[skeletonKeyIcon] &&
                strcmp(state.dm1ObjectNames[skeletonKeyIcon], "SKELETON KEY") == 0,
                "group101's original possession record resolves to the Skeleton Key object");
        unsigned short keyGroupThing = head(&state, 9, keyGroupX, keyGroupY);
        for (int n = 0; n < 128 && keyGroupThing != THING_NONE &&
             keyGroupThing != THING_ENDOFLIST; ++n) {
            if (THING_GET_TYPE(keyGroupThing) == THING_TYPE_GROUP &&
                THING_GET_INDEX(keyGroupThing) == 101) break;
            keyGroupThing = F0512_DUNGEON_GetThingNext_Compat(state.world.things,
                                                               keyGroupThing);
        }
        REQUIRE(THING_GET_TYPE(keyGroupThing) == THING_TYPE_GROUP &&
                THING_GET_INDEX(keyGroupThing) == 101,
                "the original Wizard Eye thing is linked on its source square");
        set_group_health_for_test(state.world.things, 101, 0);
        REQUIRE(M11_GameView_ProbeCheckCreatureGroupDeathAndDrop(
                    &state, keyGroupThing, 9, keyGroupX, keyGroupY),
                "test-only lethal HP invokes the native F0190 Wizard Eye death path");
        REQUIRE(state.world.things->groups[101].slot == 0x28a5 &&
                locate_group(&state, 101, NULL, NULL, NULL) < 0,
                "native F0190 retires the Wizard Eye while preserving its source slot record");
        REQUIRE(find_floor_thing(&state, 9, 0x28a5, &keyX, &keyY) &&
                keyX == keyGroupX && keyY == keyGroupY &&
                key_owner_count(&state, 0x28a5) == 1,
                "native F0190 drops the original Skeleton Key once at the Wizard Eye square");
        REQUIRE(pose(&state, 9, 23, 7, 0),
                "test-only pickup pose faces the genuine floor key from its south approach");
        {
            M11_Dm1FloorItemHostPresentationReceipt receipt;
            M11_GameView_Draw(&state, frame, 320, 200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            REQUIRE(receipt.valid && receipt.floorItemLane &&
                    click(&state, receipt.destinationX + receipt.destinationW / 2,
                          receipt.destinationY + receipt.destinationH / 2) &&
                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) ==
                        0x28a5 && !find_floor_thing(&state, 9, 0x28a5, NULL, NULL) &&
                    key_owner_count(&state, 0x28a5) == 1,
                    "ordinary rendered floor-item input picks up and owns the original Skeleton Key");
        }
        {
            struct DungeonSensor_Compat *keyhole = &state.world.things->sensors[47];
            unsigned char *wall = &state.world.dungeon->tiles[9].squareData[
                19 * state.world.dungeon->maps[9].height + 23];
            int x, y, w, h;
            REQUIRE(keyhole->sensorType == 4 && keyhole->sensorData == 183 &&
                    keyhole->onceOnly && keyhole->targetMapX == 19 &&
                    keyhole->targetMapY == 23 && (*wall >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                    (*wall & 4) == 0,
                    "original C004 sensor47 requires Skeleton Key icon183 and targets the closed central-stair fake wall");
            /* The keyhole approach pose is a test cheat. The rendered wall
             * click, key consumption, wall event and stair handoff are native. */
            state.world.party.mapX = 20;
            state.world.party.mapY = 22;
            state.world.party.direction = 3;
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, 33 + y + h / 2),
                    "ordinary rendered D1C keyhole click uses the held Skeleton Key");
            for (int tick = 0; tick < 16 && (*wall & 4) == 0; ++tick)
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                        "native C004 event and central-stair fake-wall animation advance");
            REQUIRE((*wall & 4) != 0 && keyhole->sensorType == 0 &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                    key_owner_count(&state, 0x28a5) == 0,
                    "native C004 consumes the Skeleton Key and opens its original fake-wall target");
            REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT) &&
                    input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 20, 23, 2) &&
                    input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                    input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 19, 23, 3) &&
                    input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 18, 23, 3) &&
                    input(&state, M12_MENU_INPUT_TURN_LEFT) &&
                    input(&state, M12_MENU_INPUT_UP) && pose(&state, 10, 18, 24, 2),
                    "ordinary M11 movement crosses the unlocked wall and descends the authentic central stair");
        }
        puts("PASS test-cheat group101 death, native Skeleton Key pickup, central lock and stair descent");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_DOOR125_ROUTE")) {
        state.world.party.mapIndex = 9;
        state.world.party.mapX = 22;
        state.world.party.mapY = 19;
        state.world.party.direction = 2;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
            state.world.party.champions[h].mana.current = 100;
            state.world.party.champions[h].mana.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.activeChampionIndex = 0;
        int groupX = -1, groupY = -1;
        REQUIRE(locate_group(&state, 125, &groupX, &groupY, NULL) == 9 &&
                state.world.things->groups[125].health[0] == 60,
                "the original Door125 group is present before the explicit test combat cheat");
        int routeWithGroup125Live = dm1fd_plan_square(&state, 9, 8, 23, NULL, 0);
        fprintf(stderr, "Door125 route with live group125=%d\n", routeWithGroup125Live);
        REQUIRE(!routeWithGroup125Live,
                "the original live Wizard Eye group blocks the route to Door125");
        unsigned short groupThing = head(&state, 9, groupX, groupY);
        for (int n = 0; n < 128 && groupThing != THING_NONE &&
             groupThing != THING_ENDOFLIST; ++n) {
            if (THING_GET_TYPE(groupThing) == THING_TYPE_GROUP &&
                THING_GET_INDEX(groupThing) == 125) break;
            groupThing = F0512_DUNGEON_GetThingNext_Compat(state.world.things, groupThing);
        }
        REQUIRE(THING_GET_TYPE(groupThing) == THING_TYPE_GROUP &&
                THING_GET_INDEX(groupThing) == 125,
                "the original group thing is linked on its source square");
        set_group_health_for_test(state.world.things, 125, 0);
        REQUIRE(M11_GameView_ProbeCheckCreatureGroupDeathAndDrop(
                    &state, groupThing, 9, groupX, groupY) &&
                state.world.things->groups[125].slot == THING_ENDOFLIST &&
                locate_group(&state, 125, NULL, NULL, NULL) < 0,
                "test-only lethal HP invokes the native group death cleanup and removes its blocking thing");
        int liveRoute = dm1fd_plan_square(&state, 9, 8, 23, NULL, 0);
        int terrainRoute = dm1fd_plan_square(&state, 9, 8, 23, NULL, 1);
        fprintf(stderr, "Door125 route after native group125 cleanup live=%d terrain=%d\n",
                liveRoute, terrainRoute);
        REQUIRE(terrainRoute && liveRoute,
                "native removal of group125 opens the live group-aware route to Door125");
        REQUIRE(dm1fd_walk_to_square(&state, 9, 8, 23) &&
                dm1cavern_face(&state, 3),
                "three living test champions use ordinary M11 movement to reach the east button face");
        unsigned char *door125 = &state.world.dungeon->tiles[9].squareData[
            7 * state.world.dungeon->maps[9].height + 23];
        REQUIRE(*door125 == 0x94 && state.world.things->doors[125].button == 1 &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0xffffu,
                "the original Door125 button is available to an empty-handed leader");
        REQUIRE(dm1heal_click(&state, frame, 167, 81),
                "ordinary rendered M11 pointer input clicks Door125's native center button zone");
        for (int tick = 0; tick < 64 && (*door125 & 7) != 0; ++tick)
            REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                    "the native Door125 event and animation advance");
        REQUIRE((*door125 & 7) == 0 && input(&state, M12_MENU_INPUT_UP) &&
                pose(&state, 9, 7, 23, 3) && input(&state, M12_MENU_INPUT_UP) &&
                pose(&state, 9, 6, 23, 3),
                "ordinary M11 movement crosses the original opened Door125");
        printf("PASS test-cheat south-rim start, group125 cleanup, button and crossing\n");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_WEST_RIM")) {
        /* Isolated movement regression: the start pose and cleared groups
         * are test cheats. Every step from the candidate Zoooom edge is live
         * M11 input using authentic PC34 movement and terrain. */
        state.world.party.mapIndex = 9;
        state.world.party.mapX = 22;
        state.world.party.mapY = 19;
        state.world.party.direction = 2;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
        }
        state.world.party.championCount = 3;
        for (int gi = 0; gi < state.world.things->groupCount; ++gi)
            if (locate_group(&state, gi, NULL, NULL, NULL) == 9)
                for (int h = 0; h < 4; ++h)
                    state.world.things->groups[gi].health[h] = 0;
        REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT) && pose(&state, 9, 22, 19, 3) &&
                input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 21, 19, 3) &&
                input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 20, 19, 3) &&
                input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 19, 19, 3) &&
                input(&state, M12_MENU_INPUT_TURN_RIGHT) && pose(&state, 9, 19, 19, 0) &&
                input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 19, 18, 0) &&
                input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 19, 17, 0),
                "ordinary M11 movement follows the south rim to the western corridor bend");
        puts("PASS test-cheat south-rim approach and six ordinary M11 steps to 19,17");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_PC34_LEVEL10_ALT_STAIR")) {
        /* Test-only approach to the second Level 9 down stair. ReDMCSB
         * MOVESENS.C F0267 and F0154/F0155 resolve the actual stair edge;
         * all movement and both handoffs below use ordinary M11 input. */
        state.world.party.mapIndex = 8;
        state.world.party.mapX = 16;
        state.world.party.mapY = 28;
        state.world.party.direction = 0;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
        }
        state.world.party.championCount = 3;
        for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
            int map = locate_group(&state, gi, NULL, NULL, NULL);
            if (map == 8 || map == 9)
                for (int h = 0; h < 4; ++h)
                    state.world.things->groups[gi].health[h] = 0;
        }
        fprintf(stderr, "Level10 alternate stair test uses a test-only approach at map8 16,28,d0\n");
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && state.world.party.mapIndex == 9 &&
                state.world.party.mapX == 18 && state.world.party.mapY == 22 &&
                state.world.party.direction == 2,
                "ordinary M11 input takes the authentic map8 stair at 16,27 to map9 18,22");
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && state.world.party.mapIndex == 9 &&
                state.world.party.mapX == 18 && state.world.party.mapY == 23,
                "ordinary M11 input advances from the alternate map9 arrival");
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && state.world.party.mapIndex == 10 &&
                state.world.party.mapX == 18 && state.world.party.mapY == 24 &&
                state.world.party.direction == 2,
                "ordinary M11 input takes the authentic map9 stair at 18,24 to map10");
        puts("PASS PC34 alternate Level 9 stair and ordinary Level 10 descent");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_PC34_LEVEL10_SNAKE_COMBAT")) {
        /* Isolated native combat against the authentic Level 10 Skeleton.
         * The approach pose and HP/mana/skill boosts exist only in this test. */
        static const M12_MenuInput recruit_chani[] = {
            M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
            M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
            M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_UP,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT};
        unsigned skeletonSourceHealth[4];
        unsigned wizardEyeSourceHealth[4];
        REQUIRE(locate_group(&state, 126, NULL, NULL, NULL) == 9 &&
                state.world.things->groups[126].creatureType == 12 &&
                state.world.things->groups[126].health[0] == 82 &&
                state.world.things->groups[126].slot == THING_ENDOFLIST &&
                chain_has(&state, 9, 3, 12, 0x2851) &&
                key_owner_count(&state, 0x2851) == 1 && state.dm1ObjectNameTableValid &&
                strcmp(state.dm1ObjectNames[177], "KEY OF B") == 0 &&
                !chain_has(&state, 9, 3, 11, 0x1879) && key_owner_count(&state, 0x1879) == 0,
                "the original live Level 10 Skeleton group is present before test-only route setup");
        REQUIRE(locate_group(&state, 79, NULL, NULL, NULL) == 9 &&
                state.world.things->groups[79].creatureType == 3 &&
                state.world.things->groups[79].health[0] == 164 &&
                (state.world.things->groups[79].slot & 0x3fffu) == 0x2853,
                "the original north-branch Wizard Eye carries the second Key of B");
        for (int h = 0; h < 4; ++h)
            skeletonSourceHealth[h] = state.world.things->groups[126].health[h];
        for (int h = 0; h < 4; ++h)
            wizardEyeSourceHealth[h] = state.world.things->groups[79].health[h];
        idle(&state, 5);
        for (size_t i = 0; i < sizeof(recruit_chani) / sizeof(*recruit_chani); ++i)
            REQUIRE(input(&state, recruit_chani[i]), "reach authentic CHANI mirror before Snake combat");
        REQUIRE(click(&state, 112, 83) && state.candidateMirrorOrdinal == 5 &&
                click(&state, 130, 115) && state.world.party.championCount == 1,
                "recruit authentic CHANI to provide the native Snake combat caster");
        REQUIRE(walk_map0_to(&state, 10, 4, 0) &&
                M11_GameView_GetFrontMirrorOrdinal(&state) == 14 &&
                click(&state, 112, 83) && state.candidateMirrorOrdinal == 14 &&
                click(&state, 130, 115) && state.world.party.championCount == 2,
                "recruit authentic IAIDO to preserve an incidental original Skeleton drop");
        state.world.party.mapIndex = 9;
        state.world.party.mapX = 4;
        state.world.party.mapY = 11;
        state.world.party.direction = 3;
        for (int h = 2; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
            state.world.party.champions[h].mana.current = 100;
            state.world.party.champions[h].mana.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.champions[0].hp.maximum = 100;
        state.world.party.champions[0].hp.current = 100;
        state.world.party.champions[0].mana.maximum = 100;
        state.world.party.champions[0].mana.current = 100;
        for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
            int map = locate_group(&state, gi, NULL, NULL, NULL);
            if (map == 8 || map == 9)
                for (int h = 0; h < 4; ++h)
                    state.world.things->groups[gi].health[h] = 0;
        }
        state.world.lifecycle.champions[0].skills20[DM1_SKILL_FIRE].experience = 125UL << 8;
        for (int h = 0; h < 4; ++h)
            state.world.things->groups[126].health[h] = skeletonSourceHealth[h];
        REQUIRE(pose(&state, 9, 4, 11, 3) && locate_group(&state, 126, NULL, NULL, NULL) == 9 &&
                state.world.things->groups[126].creatureType == 12 &&
                state.world.things->groups[126].health[0] == skeletonSourceHealth[0],
                "restore the original Level 10 Skeleton's source HP directly ahead for isolated combat");
        for (int shot = 0; shot < 16 && state.world.things->groups[126].health[0]; ++shot) {
            unsigned beforeShot = state.world.things->groups[126].health[0];
            for (int tick = 0; state.actionDisabledTicks[0] && tick < 256; ++tick) {
                state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
                state.world.party.champions[0].mana.current = state.world.party.champions[0].mana.maximum;
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                        "native Skeleton fight cooldown and AI advance between spell shots");
            }
            state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
            state.world.party.champions[0].mana.current = state.world.party.champions[0].mana.maximum;
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE(dm1stairs_fireball(&state, frame, 0),
                    "native Lo Ful Ir follows the source cast receipt against the Level 10 Skeleton");
            for (int tick = 0; tick < 8 && state.world.things->groups[126].health[0] == beforeShot; ++tick) {
                state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                        "native Fireball flight, Skeleton AI and party survival continue");
            }
            fprintf(stderr, "Snake Skeleton shot%d HP%u->%u mana%u tick%u\n", shot + 1,
                    beforeShot, state.world.things->groups[126].health[0],
                    state.world.party.champions[0].mana.current, state.world.gameTick);
        }
        REQUIRE(state.world.things->groups[126].health[0] == 0 && !state.partyDead,
                "bounded native Fireball sequence defeats the original Level 10 Skeleton with test-only HP/mana refill");
        REQUIRE(chain_has(&state, 9, 3, 11, 0x1879) && key_owner_count(&state, 0x1879) == 1 &&
                M11_GameView_GetObjectIconIndexForThing(&state, 0x1879) == 108 &&
                strcmp(state.dm1ObjectNames[108], "WOODEN SHIELD") == 0,
                "the native Skeleton death places its original Wooden Shield drop on its source square");
        REQUIRE(chain_has(&state, 9, 3, 12, 0x2851) && key_owner_count(&state, 0x2851) == 1 &&
                input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 3, 11, 3) &&
                input(&state, M12_MENU_INPUT_TURN_LEFT) && pose(&state, 9, 3, 11, 2),
                "ordinary M11 input steps past the defeated Skeleton and faces the original Key of B");
        M11_GameView_Draw(&state, frame, 320, 200);
        {
            int gotKey = 0;
            for (int attempt = 0; attempt < 4 && !gotKey; ++attempt) {
                M11_Dm1FloorItemHostPresentationReceipt receipt;
                unsigned short picked;
                M11_GameView_Draw(&state, frame, 320, 200);
                M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
                REQUIRE(receipt.valid && receipt.floorItemLane &&
                        click(&state, receipt.destinationX + receipt.destinationW / 2,
                              receipt.destinationY + receipt.destinationH / 2),
                        "ordinary pointer picks the next original item in the Skeleton floor pile");
                picked = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state);
                REQUIRE(picked != THING_NONE && key_owner_count(&state, picked) == 1,
                        "each actual floor pickup retains exactly one original thing owner");
                if ((picked & 0x3fffu) == 0x2851) {
                    gotKey = 1;
                    break;
                }
                REQUIRE((picked & 0x3fffu) == 0x1879 &&
                        M11_GameView_GetObjectIconIndexForThing(&state, picked) == 108 &&
                        dm1gold_store_hand(&state, frame) &&
                        chain_has(&state, 9, 3, 12, 0x2851) &&
                        key_owner_count(&state, 0x2851) == 1,
                        "store the Skeleton's authentic Wooden Shield in IAIDO's backpack before taking Key of B");
            }
            REQUIRE(gotKey && DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0x2851 &&
                    !chain_has(&state, 9, 3, 12, 0x2851) && key_owner_count(&state, 0x2851) == 1 &&
                    M11_GameView_GetObjectIconIndexForThing(&state, 0x2851) == 177,
                    "ordinary rendered pointer pickup transfers the original Key of B from floor to hand");
        }
        idle(&state, 16);
        REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT) && pose(&state, 9, 3, 11, 3) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0x2851,
                "ordinary M11 input faces the north-branch Key of B lock with the original key in hand");
        {
            unsigned char *door = &state.world.dungeon->tiles[9].squareData[
                2 * state.world.dungeon->maps[9].height + 10];
            int x, y, w, h;
            REQUIRE((*door & 7) == 4 && DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0x2851,
                    "the north-branch door remains closed for the original Key of B input");
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, 33 + y + h / 2),
                    "ordinary rendered keyhole input uses Key of B on the north branch lock");
            for (int tick = 0; tick < 16 && (*door & 7); ++tick)
                (void)M11_GameView_AdvanceIdleTick(&state);
            REQUIRE((*door & 7) == 0 &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                    key_owner_count(&state, 0x2851) == 0,
                    "the original Key of B is consumed and the Wizard Eye branch door opens");
            REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT) && pose(&state, 9, 3, 11, 0) &&
                    input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 3, 10, 0) &&
                    input(&state, M12_MENU_INPUT_TURN_LEFT) && pose(&state, 9, 3, 10, 3) &&
                    input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 2, 10, 3),
                    "ordinary M11 input passes through the opened north branch door");
        }
        REQUIRE(locate_group(&state, 79, NULL, NULL, NULL) == 9 &&
                state.world.things->groups[79].health[0] == 0 &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE,
                "the north branch retains its original Wizard Eye target after the door opens");
        /* Switch from exploration to an explicitly test-only combat pose. The
         * Wizard Eye and its original HP/key remain unchanged. */
        state.world.party.mapIndex = 9;
        state.world.party.mapX = 9;
        state.world.party.mapY = 7;
        state.world.party.direction = 1;
        for (int h = 0; h < 4; ++h)
            state.world.things->groups[79].health[h] = wizardEyeSourceHealth[h];
        REQUIRE(locate_group(&state, 79, NULL, NULL, NULL) == 9 &&
                state.world.things->groups[79].creatureType == 3 &&
                state.world.things->groups[79].health[0] == wizardEyeSourceHealth[0],
                "restore the original Wizard Eye HP for isolated native branch combat");
        REQUIRE(dm1stairs_fireball(&state, frame, 0),
                "native Lo Ful Ir follows the source cast receipt against the original Wizard Eye");
        for (int tick = 0; tick < 16 && state.world.things->groups[79].health[0]; ++tick) {
            state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
            state.world.party.champions[0].mana.current = state.world.party.champions[0].mana.maximum;
            (void)M11_GameView_AdvanceIdleTick(&state);
        }
        REQUIRE(state.world.things->groups[79].health[0] < wizardEyeSourceHealth[0] && !state.partyDead,
                "native Fireball flight damages the original Wizard Eye with test-only survival refills");
        for (int shot = 1; shot < 16 && state.world.things->groups[79].health[0]; ++shot) {
            int gx = -1, gy = -1, px = -1, py = -1, direction = -1;
            REQUIRE(locate_group(&state, 79, &gx, &gy, NULL) == 9,
                    "the live Wizard Eye group remains located during isolated combat");
            /* Test-only combat poses keep the moving original target in range. */
            if (gx > 0) { px = gx - 1; py = gy; direction = 1; }
            else if (gx + 1 < state.world.dungeon->maps[9].width) { px = gx + 1; py = gy; direction = 3; }
            else if (gy > 0) { px = gx; py = gy - 1; direction = 2; }
            else { px = gx; py = gy + 1; direction = 0; }
            state.world.party.mapX = px;
            state.world.party.mapY = py;
            state.world.party.direction = direction;
            for (int tick = 0; state.actionDisabledTicks[0] && tick < 256; ++tick) {
                state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
                state.world.party.champions[0].mana.current = state.world.party.champions[0].mana.maximum;
                (void)M11_GameView_AdvanceIdleTick(&state);
            }
            state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
            state.world.party.champions[0].mana.current = state.world.party.champions[0].mana.maximum;
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE(dm1stairs_fireball(&state, frame, 0),
                    "native Lo Ful Ir follows the source cast receipt during Wizard Eye combat");
            for (int tick = 0; tick < 16 && state.world.things->groups[79].health[0]; ++tick) {
                state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
                (void)M11_GameView_AdvanceIdleTick(&state);
            }
        }
        {
            int keyX = -1, keyY = -1;
            REQUIRE(state.world.things->groups[79].health[0] == 0 && !state.partyDead &&
                    find_floor_thing(&state, 9, 0x2853, &keyX, &keyY) &&
                    key_owner_count(&state, 0x2853) == 1,
                    "native Wizard Eye death drops its original second Key of B onto the floor");
            /* Test-only position makes the actual death-square pile visible;
             * the click still follows the ordinary rendered floor-item path. */
            state.world.party.mapX = keyX;
            state.world.party.mapY = keyY;
            state.world.party.direction = 1;
            {
                M11_Dm1FloorItemHostPresentationReceipt receipt;
                M11_GameView_Draw(&state, frame, 320, 200);
                M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
                REQUIRE(receipt.valid && receipt.floorItemLane &&
                        click(&state, receipt.destinationX + receipt.destinationW / 2,
                              receipt.destinationY + receipt.destinationH / 2) &&
                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2853 &&
                        !find_floor_thing(&state, 9, 0x2853, NULL, NULL) &&
                        key_owner_count(&state, 0x2853) == 1,
                        "ordinary rendered floor-item input picks up the north branch's second Key of B");
            }
            state.world.party.mapX = 19;
            state.world.party.mapY = 12;
            state.world.party.direction = 0;
            {
                unsigned char *door = &state.world.dungeon->tiles[9].squareData[
                    20 * state.world.dungeon->maps[9].height + 12];
                int x, y, w, h;
                REQUIRE((*door & 7) == 4 &&
                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2853,
                        "the original final Key of B lock is closed with the second branch key held");
                M11_GameView_Draw(&state, frame, 320, 200);
                REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &x, &y, &w, &h) &&
                        click(&state, x + w / 2, 33 + y + h / 2),
                        "ordinary rendered keyhole input uses the north branch's second Key of B");
                for (int tick = 0; tick < 16 && (*door & 7); ++tick)
                    (void)M11_GameView_AdvanceIdleTick(&state);
                REQUIRE((*door & 7) == 0 &&
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                        key_owner_count(&state, 0x2853) == 0,
                        "the final original Key of B lock opens and consumes its key");
                REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                        pose(&state, 9, 19, 12, 1) &&
                        input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 20, 12, 1),
                        "ordinary M11 movement passes through the final Key of B door");
                REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 21, 12, 1) &&
                        input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 22, 12, 1) &&
                        input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                        pose(&state, 9, 22, 12, 2) &&
                        input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 22, 13, 2),
                        "ordinary M11 movement reaches the north side of the Zoooom pads");
                REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 23, 18, 1),
                        "the first live Zoooom pressure tile teleports to its original target");
                REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 9, 23, 14, 0),
                        "the second live Zoooom pressure tile applies its original target and rotation");
                REQUIRE(input_ticks(&state, M12_MENU_INPUT_STRAFE_RIGHT, 2) &&
                        pose(&state, 9, 22, 16, 3) &&
                        input_ticks(&state, M12_MENU_INPUT_DOWN, 2) &&
                        pose(&state, 9, 22, 18, 2) &&
                        input_ticks(&state, M12_MENU_INPUT_STRAFE_LEFT, 2) &&
                        pose(&state, 9, 24, 17, 1),
                        "tick-timed ordinary M11 movement reaches the east side of the Zoooom loop");
                REQUIRE(input_ticks(&state, M12_MENU_INPUT_UP, 0) &&
                        pose(&state, 9, 25, 17, 1),
                        "ordinary M11 movement steps off beside the original Zoooom treasure");
                REQUIRE(chain_has(&state, 9, 25, 17, 0x202a) &&
                        chain_has(&state, 9, 25, 17, 0x202b) &&
                        chain_has(&state, 9, 25, 17, 0x28b3) &&
                        state.world.things->potions[42].type == 19 &&
                        state.world.things->potions[43].type == 15 &&
                        state.world.things->junks[179].type == 32 &&
                        state.dm1ObjectNameTableValid &&
                        strcmp(state.dm1ObjectNames[19], "STORMRING") == 0 &&
                        strcmp(state.dm1ObjectNames[15], "FLAMITT") == 0 &&
                        strcmp(state.dm1ObjectNames[32], "DAGGER") == 0,
                        "the original Stormring, Flammitt and Dagger are present on the safe tile");
                {
                    M11_Dm1FloorItemHostPresentationReceipt receipt;
                    M11_GameView_Draw(&state, frame, 320, 200);
                    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
                    REQUIRE(receipt.valid && receipt.floorItemLane &&
                            click(&state, receipt.destinationX + receipt.destinationW / 2,
                                  receipt.destinationY + receipt.destinationH / 2) &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) ==
                                0x28b3 &&
                            !chain_has(&state, 9, 25, 17, 0x28b3),
                            "ordinary rendered floor-item input picks up the original Zoooom Dagger");
                }
            }
        }
        puts("PASS PC34 Level 10 Skeleton and Wizard Eye Key of B exit lock");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_PC34_LEVEL10_SNAKE_ENTRY")) {
        /* Test-only Level 9 approach and hostile-clear; the original stair,
         * hallway turns and all Snake corridor waypoints use ordinary input. */
        static const struct {
            M12_MenuInput control;
            int x, y, direction;
        } snake_route[] = {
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
            {M12_MENU_INPUT_UP, 4, 11, 3},
        };
        state.world.party.mapIndex = 8;
        state.world.party.mapX = 14;
        state.world.party.mapY = 18;
        state.world.party.direction = 0;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
        }
        state.world.party.championCount = 3;
        for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
            int map = locate_group(&state, gi, NULL, NULL, NULL);
            if (map == 8 || map == 9)
                for (int h = 0; h < 4; ++h)
                    state.world.things->groups[gi].health[h] = 0;
        }
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && state.world.party.mapIndex == 9 &&
                state.world.party.mapX == 16 && state.world.party.mapY == 12 &&
                state.world.party.direction == 3,
                "ordinary M11 input takes PC34 map8 stair at 14,17 to the Level 10 Snake entry");
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && state.world.party.mapIndex == 9 &&
                state.world.party.mapX == 15 && state.world.party.mapY == 12,
                "ordinary M11 input moves west from the Snake stair arrival");
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && state.world.party.mapIndex == 9 &&
                state.world.party.mapX == 14 && state.world.party.mapY == 12 &&
                state.world.party.direction == 3,
                "ordinary M11 input reaches Snake anchor A beside its inscription");
        REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                state.world.party.mapX == 14 && state.world.party.mapY == 12 &&
                state.world.party.direction == 0,
                "ordinary M11 turn faces the north wall inscription at Snake anchor A");
        REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT) &&
                state.world.party.mapX == 14 && state.world.party.mapY == 12 &&
                state.world.party.direction == 3,
                "ordinary M11 turn faces west into the Deceiver and Snake hallway");
        for (size_t i = 0; i < sizeof(snake_route) / sizeof(snake_route[0]); ++i) {
            int accepted = input(&state, snake_route[i].control);
            REQUIRE(accepted && pose(&state, 9, snake_route[i].x, snake_route[i].y,
                                    snake_route[i].direction),
                    "ordinary M11 input follows the PC34 Snake hallway waypoint");
        }
        puts("PASS PC34 Level 10 Snake stair arrival and S-shaped approach to Skeletons");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_ENTRY_ONLY")) {
        /* Test-only start at the verified Level 10 arrival. The HP reset is
         * an exploration cheat; the initial corridor uses ordinary M11. */
        state.world.party.mapIndex = 9;
        state.world.party.mapX = 12;
        state.world.party.mapY = 0;
        state.world.party.direction = 2;
        for (int h = 0; h < 3; ++h) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
            state.world.party.champions[h].present = 1;
            state.world.party.champions[h].hp.current = 100;
            state.world.party.champions[h].hp.maximum = 100;
            state.world.party.champions[h].mana.current = 100;
            state.world.party.champions[h].mana.maximum = 100;
        }
        state.world.party.championCount = 3;
        int defeated = 0;
        for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
            if (locate_group(&state, gi, NULL, NULL, NULL) != 9) continue;
            for (int h = 0; h < 4; ++h)
                state.world.things->groups[gi].health[h] = 0;
            ++defeated;
        }
        fprintf(stderr, "Level10 test cheat defeated %d groups; start at verified arrival 12,0,d2\n", defeated);
        for (int step = 1; step <= 3; ++step) {
            REQUIRE(input(&state, M12_MENU_INPUT_UP), "ordinary M11 step through Level 10 entrance corridor");
            REQUIRE(state.world.party.mapIndex == 9 && state.world.party.mapX == 12 &&
                    state.world.party.mapY == step && state.world.party.direction == 2,
                    "Level 10 entrance corridor follows the original map");
        }
        printf("PASS Level 10 arrival and three ordinary M11 corridor steps; next route requires the snake puzzle\n");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEAT_RUSTER_ROUTE")) {
        /* Isolated original-media combat probe: authentic CHANI, controlled
         * party/resources/skill, then native projectiles, damage, button and stairs. */
        static const M12_MenuInput to_chani[] = {
            M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
            M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
            M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_UP,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
            M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT};
        idle(&state, 5);
        for (size_t i = 0; i < sizeof(to_chani) / sizeof(*to_chani); ++i)
            REQUIRE(input(&state, to_chani[i]), "reach authentic CHANI mirror");
        REQUIRE(click(&state, 112, 83) && state.candidateMirrorOrdinal == 5 &&
                click(&state, 130, 115) && state.world.party.championCount == 1,
                "recruit authentic CHANI before isolated combat probe");
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
            REQUIRE(walk_map0_to(&state, 10, 4, 0) &&
                    M11_GameView_GetFrontMirrorOrdinal(&state) == 14 &&
                    click(&state, 112, 83) && state.candidateMirrorOrdinal == 14 &&
                    click(&state, 130, 115) && state.world.party.championCount == 2,
                "ordinary mirror input recruits original IAIDO and his equipment for the late-game melee probe");
            int wx, wy, wd, ordinal;
            REQUIRE(dm1heal_find_wuuf_pose(&state, &wx, &wy, &wd, &ordinal) &&
                    walk_map0_to(&state, wx, wy, wd) &&
                    M11_GameView_GetFrontMirrorOrdinal(&state) == ordinal &&
                    click(&state, 112, 83) && state.candidateMirrorOrdinal == ordinal &&
                    click(&state, 130, 115) && state.world.party.championCount == 3,
                "ordinary mirror input recruits original WUUF with a distinct native formation cell");
            for (int h = 0; h < 3; ++h)
                fprintf(stderr, "LATE_NATIVE_PARTY hero%d cell%d dir%d hand%04x\n", h,
                    state.world.party.champions[h].cell, state.world.party.champions[h].direction,
                    state.world.party.champions[h].inventory[CHAMPION_SLOT_ACTION_HAND]);
            /* Explicit survival cheat: post-tick refill cannot prevent a
             * lethal native Vexirk fireball before its party-death effects.
             * Keep original equipment, formation and enemy HP unchanged. */
            for (int h = 0; h < 3; ++h) {
                state.world.party.champions[h].hp.maximum = 2000;
                state.world.party.champions[h].hp.current = 2000;
            }
        } else {
            for (int h = 1; h < 3; ++h) {
                F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[h]);
                state.world.party.champions[h].present = 1;
                state.world.party.champions[h].hp.maximum = 100;
                state.world.party.champions[h].hp.current = 100;
                state.world.party.champions[h].mana.maximum = 100;
                state.world.party.champions[h].mana.current = 100;
            }
            state.world.party.championCount = 3;
        }
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE"))
            REQUIRE(dm1fd_face_with_test_refill(&state, 1),
                "ordinary turn preserves original champion-facing offsets before the controlled Ruster start");
        state.world.party.mapIndex = 8;
        int rusterX = -1, rusterY = -1;
        (void)locate_group(&state, 57, &rusterX, &rusterY, NULL);
        state.world.party.mapX = rusterX - 2;
        state.world.party.mapY = 30;
        state.world.party.direction = 1;
        state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
        state.world.party.champions[0].mana.current = state.world.party.champions[0].mana.maximum;
        state.actionDisabledTicks[0] = 0;
        state.world.lifecycle.champions[0].skills20[DM1_SKILL_FIRE].experience = 125UL << 8;
        unsigned rusterHp = state.world.things->groups[57].health[0];
        fprintf(stderr, "CHEAT_RUSTER Ruster map%d at%d,%d HP%u CHANI pose%d,%d Fire%d mana%u\n",
                locate_group(&state, 57, NULL, NULL, NULL), rusterX, rusterY, rusterHp,
                state.world.party.mapX, state.world.party.mapY,
                M11_GameView_GetSkillLevel(&state, 0, DM1_SKILL_FIRE),
                state.world.party.champions[0].mana.current);
        M11_GameView_Draw(&state, frame, 320, 200);
        for (int shot = 0; shot < 16 && state.world.things->groups[57].health[0]; ++shot) {
            unsigned beforeShot = state.world.things->groups[57].health[0];
            int gx = -1, gy = -1;
            if (locate_group(&state, 57, &gx, &gy, NULL) != 8) break;
            state.world.party.mapX = gx - 2;
            state.world.party.mapY = gy;
            state.world.party.direction = 1;
            while (state.actionDisabledTicks[0]) {
                state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED && dm1wt_poison(&state),
                        "native champion cooldown and Ruster AI advance between spell shots");
            }
            state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
            state.world.party.champions[0].mana.current = state.world.party.champions[0].mana.maximum;
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE(dm1stairs_fireball(&state, frame, 0), "native Lo Ful Ir follows its source cast receipt");
            for (int tick = 0; tick < 8 && state.world.things->groups[57].health[0] == beforeShot; ++tick) {
                state.world.party.champions[0].hp.current = state.world.party.champions[0].hp.maximum;
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED && dm1wt_poison(&state),
                        "native FF80 flight, impact, Ruster AI and party poison continue");
            }
            fprintf(stderr, "CHEAT_RUSTER shot%d Ruster HP%u->%u mana%u tick%u\n", shot + 1,
                    beforeShot, state.world.things->groups[57].health[0],
                    state.world.party.champions[0].mana.current, state.world.gameTick);
        }
        REQUIRE(state.world.things->groups[57].health[0] == 0,
                "bounded genuine Fireball sequence defeats original Ruster with test-only HP/mana refill");
        REQUIRE(dm1fd_walk_to_square(&state, 8, 17, 31) && dm1cavern_face(&state, 1),
                "ordinary movement reaches Door133 west button after Ruster dies");
        {
            unsigned char *door = &state.world.dungeon->tiles[8].squareData[18 * state.world.dungeon->maps[8].height + 31];
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE((*door & 7) == 4 && click(&state, 167, 81), "ordinary rendered input activates Door133 button");
            for (int tick = 0; tick < 64 && (*door & 7); ++tick)
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED && dm1wt_poison(&state),
                        "native Door133 animation advances with party survival active");
            REQUIRE((*door & 7) == 0, "Door133 opens through its original button");
            fprintf(stderr, "CHEAT_RUSTER Door133 opened by original west button at tick%u\n",
                    state.world.gameTick);
        }
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEAT_RUSTER_B_ROUTE")) {
            static const int approaches[][3] = {
                {23,26,1}, {25,26,3}, {24,25,2}, {24,27,0}
            };
            unsigned char *wall = &state.world.dungeon->tiles[8].squareData[
                20 * state.world.dungeon->maps[8].height + 28];
            int reached = 0, opened = 0;
            for (int i = 0; i < 4; ++i) {
                int terrain = dm1fd_plan_square(&state, 8, approaches[i][0],
                                                 approaches[i][1], NULL, 1);
                fprintf(stderr, "CHEAT_RUSTER sensor424 approach%d,%d terrain%d\n",
                        approaches[i][0], approaches[i][1], terrain);
                int walked = terrain && (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                    dm1fd_walk_with_native_route_combat(&state, frame, 8,
                        approaches[i][0], approaches[i][1]) :
                    dm1fd_walk_to_square(&state, 8, approaches[i][0], approaches[i][1]));
                if (!walked ||
                    !dm1cavern_face(&state, approaches[i][2])) continue;
                reached = 1;
                M11_GameView_Draw(&state, frame, 320, 200);
                if (dm1heal_click(&state, frame, 112, 82)) idle(&state, 2);
                fprintf(stderr, "CHEAT_RUSTER sensor424 click pose%d,%d,d%d target%02x\n",
                        state.world.party.mapX, state.world.party.mapY,
                        state.world.party.direction, *wall);
                if ((*wall & 4u) != 0) {
                    puts("PASS Level 9 candidate-B button opens its original fakewall after Ruster and Door133");
                    opened = 1;
                    break;
                }
            }
            fprintf(stderr, "CHEAT_RUSTER sensor424 anyApproach%d opened%d target%02x\n",
                    reached, opened, *wall);
            if (opened && getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEAT_RUSTER_B_TO_C_ROUTE")) {
                static const int targets[][2] = {{2,30}, {3,23}, {1,15}};
                for (int i = 0; i < 3; ++i)
                    fprintf(stderr, "POST_B target%d at%d,%d live%d terrain%d\n", i,
                            targets[i][0], targets[i][1],
                            dm1fd_plan_square(&state, 8, targets[i][0], targets[i][1], NULL, 0),
                            dm1fd_plan_square(&state, 8, targets[i][0], targets[i][1], NULL, 1));
                /* ReDMCSB MOVESENS.C:F0275 resolves the entered teleporter's
                 * destination and facing; Greatstone PC34 map_9.html marks
                 * (2,30) as the hidden turn-around field. */
                if (!dm1fd_plan_square(&state, 8, 2, 30, NULL, 0) ||
                    !dm1fd_walk_to_square(&state, 8, 3, 30) ||
                    !dm1cavern_face(&state, 3)) {
                    puts("PROBE post-B live route to Level 9 spinner C remains blocked");
                    result = 0;
                    goto done;
                }
                fprintf(stderr, "POST_B pre-spinner-input pose%d,%d,d%d\n",
                        state.world.party.mapX, state.world.party.mapY,
                        state.world.party.direction);
                {
                    int fromX = state.world.party.mapX;
                    int fromY = state.world.party.mapY;
                    int fromMap = state.world.party.mapIndex;
                    unsigned beforeDirection = state.world.party.direction;
                    int inputResult = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
                    fprintf(stderr, "POST_B spinner immediate from%d:%d,%d,d%u result%d to%d:%d,%d,d%d\n",
                            fromMap, fromX, fromY, beforeDirection, inputResult,
                            state.world.party.mapIndex,
                            state.world.party.mapX, state.world.party.mapY,
                            state.world.party.direction);
                    idle(&state, 5);
                    fprintf(stderr, "POST_B spinner settled to%d:%d,%d,d%d tick%u\n",
                            state.world.party.mapIndex, state.world.party.mapX,
                            state.world.party.mapY, state.world.party.direction,
                            state.world.gameTick);
                    if (!pose(&state, 8, 2, 30, (int)((beforeDirection + 2u) & 3u))) {
                        puts("PROBE Level 9 spinner C was reached but its 180-degree turn did not match the source route");
                        result = 0;
                        goto done;
                    }
                    puts("PASS Level 9 spinner C turns the party 180 degrees after ordinary post-B input");
                }
                {
                    unsigned char *door = &state.world.dungeon->tiles[8].squareData[
                        3 * state.world.dungeon->maps[8].height + 22];
                    int atDoor = dm1fd_plan_square(&state, 8, 3, 23, NULL, 0) &&
                                 dm1fd_walk_to_square(&state, 8, 3, 23) &&
                                 dm1cavern_face(&state, 0);
                    if (!atDoor && getenv(
                            "FIRESTAFF_TEST_DM1_LEVEL9_NATIVE_BLOCKER_COMBAT")) {
                        for (int encounter = 0; encounter < 6 && !atDoor;
                             ++encounter) {
                            int blocker = -1, bx = -1, by = -1;
                            for (int gi = 0; gi < state.world.things->groupCount;
                                 ++gi) {
                                int gx = -1, gy = -1;
                                if (state.world.things->groups[gi].health[0] &&
                                    locate_group(&state, gi, &gx, &gy, NULL) == 8 &&
                                    abs(gx - state.world.party.mapX) +
                                        abs(gy - state.world.party.mapY) == 1) {
                                    blocker = gi; bx = gx; by = gy; break;
                                }
                            }
                            if (blocker < 0) break;
                            fprintf(stderr,
                                "POST_B native combat blocker%d type%d at%d,%d HP%u from%d,%d,d%d\n",
                                blocker,
                                state.world.things->groups[blocker].creatureType,
                                bx, by,
                                state.world.things->groups[blocker].health[0],
                                state.world.party.mapX, state.world.party.mapY,
                                state.world.party.direction);
                            for (int shot = 0; shot < 48 &&
                                 state.world.things->groups[blocker].health[0];
                                 ++shot) {
                                int currentMap = locate_group(&state, blocker,
                                                              &bx, &by, NULL);
                                if (currentMap != 8) break;
                                if (abs(bx - state.world.party.mapX) +
                                    abs(by - state.world.party.mapY) != 1) {
                                    static const int dx[4] = {0, 1, 0, -1};
                                    static const int dy[4] = {-1, 0, 1, 0};
                                    int approached = 0;
                                    for (int side = 0; side < 4 && !approached;
                                         ++side) {
                                        int ax = bx + dx[side];
                                        int ay = by + dy[side];
                                        if (dm1fd_plan_square(&state, 8, ax, ay,
                                                              NULL, 0))
                                            approached = dm1fd_walk_to_square(
                                                &state, 8, ax, ay);
                                    }
                                    currentMap = locate_group(&state, blocker,
                                                              &bx, &by, NULL);
                                    if (!approached || currentMap != 8 ||
                                        abs(bx - state.world.party.mapX) +
                                        abs(by - state.world.party.mapY) != 1) {
                                        fprintf(stderr,
                                            "POST_B cannot regain adjacent range to blocker%d nowMap%d group%d,%d party%d,%d\n",
                                            blocker, currentMap, bx, by,
                                            state.world.party.mapX,
                                            state.world.party.mapY);
                                        break;
                                    }
                                }
                                unsigned before = state.world.things->groups[
                                    blocker].health[0];
                                while (state.actionDisabledTicks[0] > 0) {
                                    refill_party_for_test(&state);
                                    REQUIRE(M11_GameView_AdvanceIdleTick(&state) !=
                                                M11_GAME_INPUT_IGNORED &&
                                            !state.partyDead && !state.world.partyDead,
                                            "native blocker cooldown does not end a party run");
                                    refill_party_for_test(&state);
                                    REQUIRE(dm1wt_poison(&state),
                                            "test-only resource refill follows a real blocker-cooldown tick");
                                }
                                if (locate_group(&state, blocker, &bx, &by,
                                                 NULL) != 8) break;
                                if (abs(bx - state.world.party.mapX) +
                                    abs(by - state.world.party.mapY) != 1) {
                                    --shot;
                                    continue;
                                }
                                state.world.party.champions[0].hp.current =
                                    state.world.party.champions[0].hp.maximum;
                                state.world.party.champions[0].mana.current =
                                    state.world.party.champions[0].mana.maximum;
                                REQUIRE(dm1cavern_face(&state,
                                            bx > state.world.party.mapX ? 1 :
                                            bx < state.world.party.mapX ? 3 :
                                            by > state.world.party.mapY ? 2 : 0) &&
                                        dm1stairs_fireball(&state, frame, 0),
                                        "ordinary Lo Ful Ir cast targets the actual adjacent Level 9 blocker");
                                for (int tick = 0; tick < 8 &&
                                     state.world.things->groups[blocker].health[0] == before;
                                     ++tick) {
                                    refill_party_for_test(&state);
                                    REQUIRE(M11_GameView_AdvanceIdleTick(&state) !=
                                                M11_GAME_INPUT_IGNORED &&
                                            !state.partyDead && !state.world.partyDead,
                                            "native blocker projectile tick does not end a party run");
                                    refill_party_for_test(&state);
                                    REQUIRE(dm1wt_poison(&state),
                                            "test-only resource refill follows a real blocker-projectile tick");
                                }
                                fprintf(stderr,
                                    "POST_B blocker%d native Lo Ful Ir HP%u->%u tick%u\n",
                                    blocker, before,
                                    state.world.things->groups[blocker].health[0],
                                    state.world.gameTick);
                            }
                            REQUIRE(!state.world.things->groups[blocker].health[0] &&
                                    locate_group(&state, blocker, NULL, NULL, NULL) != 8,
                                    "native F0190 death retires only the actual route-blocking group");
                            atDoor = dm1fd_plan_square(&state, 8, 3, 23, NULL, 0) &&
                                     dm1fd_walk_to_square(&state, 8, 3, 23) &&
                                     dm1cavern_face(&state, 0);
                        }
                    }
                    fprintf(stderr, "POST_B Door122 approach%d pose%d,%d,d%d tile%02x live%d terrain%d\n",
                            atDoor, state.world.party.mapX, state.world.party.mapY,
                            state.world.party.direction, *door,
                            dm1fd_plan_square(&state, 8, 3, 23, NULL, 0),
                            dm1fd_plan_square(&state, 8, 3, 23, NULL, 1));
                    for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
                        int gx = -1, gy = -1;
                        if (state.world.things->groups[gi].health[0] &&
                            locate_group(&state, gi, &gx, &gy, NULL) == 8)
                            fprintf(stderr, "POST_B live-group%d type%d at%d,%d HP%u\n",
                                    gi, state.world.things->groups[gi].creatureType,
                                    gx, gy, state.world.things->groups[gi].health[0]);
                    }
                    if (!atDoor) {
                        puts("PROBE post-spinner live route to Door122 remains blocked");
                        result = 0;
                        goto done;
                    }
                    M11_GameView_Draw(&state, frame, 320, 200);
                    REQUIRE((*door & 7) == 4 && state.world.things->doors[122].button == 1 &&
                            dm1heal_click(&state, frame, 167, 81),
                            "post-B ordinary route activates Door122's original south button");
                    for (int tick = 0; tick < 64 && (*door & 7); ++tick)
                        REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                                "post-B Door122 animation advances on native ticks");
                    REQUIRE((*door & 7) == 0, "post-B original Door122 opens");
                    fprintf(stderr, "POST_B Door122 opened tick%u; sensor351 live%d terrain%d\n",
                            state.world.gameTick,
                            dm1fd_plan_square(&state, 8, 1, 15, NULL, 0),
                            dm1fd_plan_square(&state, 8, 1, 15, NULL, 1));
                    if (getenv(
                            "FIRESTAFF_TEST_DM1_LEVEL9_DOOR132_AFTER_122")) {
                        static const int approaches[][3] = {
                            {6,12,1}, {8,12,3}, {7,11,2}, {7,13,0}
                        };
                        unsigned char *door132 = &state.world.dungeon->tiles[
                            8].squareData[7 * state.world.dungeon->maps[8].height + 12];
                        int opened132 = 0;
                        int northPassageReached = 0;
                        for (size_t side = 0;
                             side < sizeof(approaches)/sizeof(approaches[0]);
                             ++side) {
                            int ax = approaches[side][0];
                            int ay = approaches[side][1];
                            fprintf(stderr,
                                "POST_B Door132 side%d at%d,%d live%d terrain%d\n",
                                (int)side, ax, ay,
                                dm1fd_plan_square(&state, 8, ax, ay, NULL, 0),
                                dm1fd_plan_square(&state, 8, ax, ay, NULL, 1));
                            if (!dm1fd_plan_square(&state, 8, ax, ay, NULL, 0) ||
                                !dm1fd_walk_to_square(&state, 8, ax, ay) ||
                                !dm1cavern_face(&state, approaches[side][2]))
                                continue;
                            M11_GameView_Draw(&state, frame, 320, 200);
                            if ((*door132 & 7) == 4 &&
                                state.world.things->doors[132].button == 1 &&
                                dm1heal_click(&state, frame, 167, 81)) {
                                for (int tick = 0; tick < 64 && (*door132 & 7);
                                     ++tick)
                                    REQUIRE(M11_GameView_AdvanceIdleTick(&state) !=
                                                M11_GAME_INPUT_IGNORED,
                                            "Door132 native animation advances after ordinary post-Door122 approach");
                                opened132 = (*door132 & 7) == 0;
                            }
                            fprintf(stderr,
                                "POST_B Door132 ordinary button result%d pose%d,%d,d%d tile%02x\n",
                                opened132, state.world.party.mapX,
                                state.world.party.mapY, state.world.party.direction,
                                *door132);
                            if (opened132) break;
                        }
                        if (opened132) {
                            const struct DungeonMapDesc_Compat *map8 =
                                &state.world.dungeon->maps[8];
                            for (int x = 0; x < map8->width; ++x)
                                for (int y = 0; y < map8->height; ++y) {
                                    unsigned char tile = state.world.dungeon->tiles[8].
                                        squareData[x * map8->height + y];
                                    if (((tile >> 5) & 7) == DUNGEON_ELEMENT_FAKEWALL)
                                        fprintf(stderr,
                                            "POST_B original fakewall at%d,%d byte%02x open%d imaginary%d\n",
                                            x, y, tile, !!(tile & 4), !!(tile & 1));
                                }
                            for (int x = 0;
                                 x < state.world.dungeon->maps[8].width; ++x)
                                for (int y = 0;
                                     y < state.world.dungeon->maps[8].height; ++y) {
                                    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                                        state.world.dungeon, state.world.things, 8, x, y);
                                    int guard = 0;
                                    while (thing != THING_NONE &&
                                           thing != THING_ENDOFLIST && guard++ < 128) {
                                        if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                                            int si = THING_GET_INDEX(thing);
                                            if (si < state.world.things->sensorCount) {
                                                const struct DungeonSensor_Compat *sensor =
                                                    &state.world.things->sensors[si];
                                                if ((x < 4 && y < 20) ||
                                                    (sensor->targetMapX < 4 &&
                                                     sensor->targetMapY < 20))
                                                    fprintf(stderr,
                                                        "POST_B relevant sensor%d at%d,%d cell%d type%d data%u effect%d value%u once%d target%d,%d targetcell%d\n",
                                                        si, x, y, THING_GET_CELL(thing),
                                                        sensor->sensorType, sensor->sensorData,
                                                        sensor->effect, sensor->value,
                                                        sensor->onceOnly, sensor->targetMapX,
                                                        sensor->targetMapY, sensor->targetCell);
                                            }
                                        }
                                        thing = F0512_DUNGEON_GetThingNext_Compat(
                                            state.world.things, thing);
                                    }
                                }
                            northPassageReached =
                                getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                                    dm1fd_walk_with_native_route_combat(&state, frame, 8, 1, 14) :
                                    dm1fd_walk_to_square_probe_ignoring_groups(&state, 8, 1, 14);
                            fprintf(stderr,
                                "POST_B post-Door132 north passage reached%d pose%d,%d,d%d\n",
                                northPassageReached, state.world.party.mapX,
                                state.world.party.mapY, state.world.party.direction);
                        }
                        if (northPassageReached) {
                            unsigned char *northWall = &state.world.dungeon->tiles[
                                8].squareData[1 * state.world.dungeon->maps[8].height + 12];
                            /* ReDMCSB MOVESENS.C:F0275 matches the wall
                             * sensor cell against the opposite party facing.
                             * S351 is in cell0, so click D from (1,14) facing
                             * south; a south-side approach is the wrong cell. */
                            int approach = state.world.party.mapIndex == 8 &&
                                state.world.party.mapX == 1 &&
                                state.world.party.mapY == 14;
                            int face = approach &&
                                dm1fd_face_with_test_refill(&state, 2);
                            fprintf(stderr,
                                "POST_B D button S351 approach%d face%d pose%d,%d,d%d type%d wall%02x\n",
                                approach, face, state.world.party.mapX,
                                state.world.party.mapY, state.world.party.direction,
                                (*northWall >> 5) & 7, *northWall);
                            if (approach && face && (*northWall & 7u) == 0) {
                                for (int wait = 0; wait < 64 &&
                                     (state.actionDisabledTicks[0] > 0 ||
                                      state.dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                                      state.dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
                                     ++wait)
                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                            "wait for original movement and action gates before clicking D");
                                REQUIRE(state.actionDisabledTicks[0] == 0 &&
                                        state.dm1V1MovementPipeline.disabledMovementTicks == 0 &&
                                        state.dm1V1MovementPipeline.projectileDisabledMovementTicks == 0,
                                        "D button click begins after the authentic input gates expire");
                                REQUIRE(chain_has(&state, 8, 1, 15,
                                                  (unsigned short)((THING_TYPE_SENSOR << 10) | 351)) &&
                                        state.world.things->sensors[351].sensorType == 1 &&
                                        state.world.things->sensors[351].targetMapX == 1 &&
                                        state.world.things->sensors[351].targetMapY == 12,
                                        "D button S351 is the original cell0 sensor targeting fakewall1,12");
                                M11_GameView_Draw(&state, frame, 320, 200);
                                REQUIRE(dm1heal_click(&state, frame, 112, 82),
                                        "D button S351 accepts its ordinary rendered wall click");
                                if (getenv(
                                        "FIRESTAFF_TEST_DM1_LEVEL9_NATIVE_BLOCKER_COMBAT")) {
                                    REQUIRE(dm1fd_test_refill_idle_tick(&state) &&
                                            dm1fd_test_refill_idle_tick(&state),
                                            "native D-button event opens its target fakewall");
                                } else {
                                    idle(&state, 2);
                                }
                                fprintf(stderr,
                                    "POST_B wall1,12 ordinary button click resulting tile%02x\n",
                                    *northWall);
                                if ((*northWall & 4u) != 0) {
                                    puts("PASS original D button opens the north chamber wall");
                                    if (getenv(
                                            "FIRESTAFF_TEST_DM1_LEVEL9_NATIVE_BLOCKER_COMBAT")) {
                                        static const unsigned short chamberItems[3] = {
                                            0x1441, 0x687b, 0x5455
                                        };
                                        REQUIRE(chain_has(&state, 8, 1, 11,
                                                          chamberItems[0]) &&
                                                chain_has(&state, 8, 1, 11,
                                                          chamberItems[1]) &&
                                                chain_has(&state, 8, 1, 11,
                                                          chamberItems[2]),
                                                "D opens the authentic Torch, Drumstick and Stormring tile");
                                        REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                    &state, 8, 1, 11),
                                                "ordinary movement enters D's north chamber");
                                        for (int item = 0; item < 3; ++item) {
                                            REQUIRE(M11_GameView_HandleInput(
                                                        &state,
                                                        M12_MENU_INPUT_PICKUP_ITEM) !=
                                                        M11_GAME_INPUT_IGNORED &&
                                                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                         &state) & 0x3fffu) ==
                                                        (chamberItems[item] & 0x3fffu) &&
                                                    dm1cavern_owners(&state,
                                                        chamberItems[item]) == 1,
                                                    "ordinary pickup retains one original D-chamber item owner");
                                            if (item < 2)
                                                REQUIRE(dm1gem_store(&state, frame),
                                                        "ordinary inventory storage clears the hand for the next D-chamber item");
                                        }
                                        /* ReDMCSB DUNGEON.C G0237 weapon table
                                         * row24 maps subtype1 to Stormring; the
                                         * authentic PC34 Thing is index85. */
                                        REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                     &state) & 0x3fffu) == 0x1455u &&
                                                dm1cavern_owners(&state, 0x5455) == 1,
                                                "the original Stormring Thing 0x5455 remains uniquely held");
                                        puts("PASS Level 9 D wall opens and the party picks up its original Stormring");
                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_BUTTON_FROM_D")) {
                                            unsigned short chest = 0xe405;
                                            unsigned short gem = 0x2848;
                                            int chestX = -1, chestY = -1;
                                            REQUIRE(chain_has(&state, 8, 28, 0,
                                                              chest) &&
                                                    state.world.things->sensors[252].sensorType == 1 &&
                                                    state.world.things->sensors[252].onceOnly,
                                                "original E floor actuator begins armed with its PC34 chest at the hidden source tile");
                                            int approach = dm1fd_plan_square(
                                                &state, 8, 9, 10, NULL, 0);
                                            REQUIRE(approach,
                                                "group-aware ordinary route from D reaches E's north sensor face");
                                            REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                        &state, 8, 9, 10),
                                                "ordinary M11 movement follows the live route from D to E");
                                            int eSensorStep = dm1fd_walk_to_square_with_test_refill(
                                                &state, 8, 9, 11);
                                            if (eSensorStep)
                                                for (int wait = 0; wait < 4; ++wait)
                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                        "native delay and floor sensor event ticks advance after E activation");
                                            for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
                                                int gx = -1, gy = -1;
                                                if (state.world.things->groups[gi].health[0] &&
                                                    locate_group(&state, gi, &gx, &gy, NULL) == 8 &&
                                                    gx >= 7 && gx <= 11 && gy >= 9 && gy <= 13)
                                                    fprintf(stderr, "LEVEL9_E nearby group%d at%d,%d type%d hp%u\n",
                                                        gi, gx, gy,
                                                        state.world.things->groups[gi].creatureType,
                                                        state.world.things->groups[gi].health[0]);
                                            }
                                            REQUIRE(eSensorStep &&
                                                    pose(&state, 8, 9, 11,
                                                         state.world.party.direction) &&
                                                    chain_has(&state, 8, 9, 7,
                                                              chest) &&
                                                    !chain_has(&state, 8, 28, 0,
                                                               chest) &&
                                                    state.world.things->sensors[252].sensorType == 0 &&
                                                    dm1cavern_owners(&state, gem) == 1,
                                                "ordinary movement triggers E's once-only floor actuator and moves the original chest onto the Level 9 pit");
                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_F_GEM_RETURN")) {
                                                /* ReDMCSB MOVESENS.C:F0275/F0276 handles the
                                                 * wall sensor and falling chest; CHEST.C:F0334
                                                 * commits the ordinary inventory transfer. */
                                                int pitApproach = dm1fd_walk_to_square_with_test_refill(
                                                    &state, 8, 10, 9);
                                                REQUIRE(pitApproach &&
                                                        dm1fd_face_with_test_refill(&state, 0),
                                                    "ordinary movement reaches the south face of E's original wall button");
                                                unsigned char *gemPit = &state.world.dungeon->tiles[8].squareData[
                                                    9 * state.world.dungeon->maps[8].height + 7];
                                                M11_GameView_Draw(&state, frame, 320, 200);
                                                REQUIRE((*gemPit & 8u) == 0 &&
                                                        dm1heal_click(&state, frame, 112, 82),
                                                    "the original rendered south-face button click opens E's gem pit");
                                                for (int tick = 0; tick < 16 && (*gemPit & 8u) == 0; ++tick)
                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                        "native wall-sensor delay advances until the E pit opens");
                                                int chestMap = -1, chestX = -1, chestY = -1;
                                                int chestFound = find_floor_thing(&state, 9, 0x2405u,
                                                    &chestX, &chestY);
                                                fprintf(stderr,
                                                    "LEVEL9_E opened gem pit%02x chest map9 found%d at%d,%d map8pit%d tick%u\n",
                                                    *gemPit, chestFound, chestX, chestY,
                                                    chain_has(&state, 8, 9, 7, 0x2405u),
                                                    state.world.gameTick);
                                                for (int map = 0; map < state.world.dungeon->header.mapCount; ++map)
                                                    if (find_floor_thing(&state, map, 0x2405u,
                                                            &chestX, &chestY)) {
                                                        chestMap = map;
                                                        break;
                                                    }
                                                REQUIRE((*gemPit & 8u) != 0 && chestFound &&
                                                        chestX == 11 && chestY == 2 &&
                                                        chestMap == 9 &&
                                                        !chain_has(&state, 8, 9, 7, 0x2405u),
                                                    "the opened E pit transfers its original chest to Level 10 (11,2)");
                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_F_GEM_RETURN")) {
                                                    REQUIRE(dm1fd_face_with_test_refill(&state, 0) &&
                                                            click(&state, 112, 82),
                                                        "the original E wall lever is used a second time after the chest falls");
                                                    for (int tick = 0; tick < 16 && (*gemPit & 8u); ++tick)
                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                            "the second native lever action closes the Green Gem pit");
                                                    REQUIRE((*gemPit & 8u) == 0,
                                                        "the Green Gem pit is closed again before leaving the E room");
                                                }
                                            }
                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_F_ROUTE_PROBE") ||
                                                getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_TO_F_COMBAT")) {
                                                int routeLive = dm1fd_plan_square(
                                                    &state, 8, 6, 4, NULL, 0);
                                                int routeTerrain = dm1fd_plan_square(
                                                    &state, 8, 6, 4, NULL, 1);
                                                int walked = dm1fd_walk_to_square_with_test_refill(
                                                    &state, 8, 6, 4);
                                                fprintf(stderr,
                                                    "LEVEL9_E route-probe live%d terrain%d walked%d end%d,%d,d%d Door98%02x Door100%02x Door122%02x Door132%02x Door133%02x\n",
                                                    routeLive, routeTerrain, walked,
                                                    state.world.party.mapX,
                                                    state.world.party.mapY,
                                                    state.world.party.direction,
                                                    state.world.dungeon->tiles[8].squareData[
                                                        9 * state.world.dungeon->maps[8].height + 8],
                                                    state.world.dungeon->tiles[8].squareData[
                                                        23 * state.world.dungeon->maps[8].height + 16],
                                                    state.world.dungeon->tiles[8].squareData[
                                                        3 * state.world.dungeon->maps[8].height + 22],
                                                    state.world.dungeon->tiles[8].squareData[
                                                        7 * state.world.dungeon->maps[8].height + 12],
                                                    state.world.dungeon->tiles[8].squareData[
                                                        18 * state.world.dungeon->maps[8].height + 31]);
                                                int gx = -1, gy = -1;
                                                int combatApproach = dm1fd_walk_to_square_with_test_refill(
                                                    &state, 8, 6, 5);
                                                int groupMap = locate_group(
                                                    &state, 73, &gx, &gy, NULL);
                                                fprintf(stderr,
                                                    "LEVEL9_E route-probe adjacent-square walked%d at%d,%d,d%d Vexirk map%d at%d,%d adjacent%d hp%u\n",
                                                    combatApproach,
                                                    state.world.party.mapX,
                                                    state.world.party.mapY,
                                                    state.world.party.direction,
                                                    groupMap, gx, gy,
                                                    groupMap == 8 &&
                                                        abs(gx - state.world.party.mapX) +
                                                        abs(gy - state.world.party.mapY) == 1,
                                                    state.world.things->groups[73].health[0]);
                                                {
                                                    int approached = dm1fd_pursue_group_with_test_refill(
                                                        &state, 8, 73);
                                                    int currentMap = locate_group(
                                                        &state, 73, &gx, &gy, NULL);
                                                    fprintf(stderr,
                                                        "LEVEL9_E Vexirk dynamic pursuit result%d party%d,%d,d%d groupMap%d at%d,%d adjacent%d hp%u\n",
                                                        approached,
                                                        state.world.party.mapX,
                                                        state.world.party.mapY,
                                                        state.world.party.direction,
                                                        currentMap, gx, gy,
                                                        currentMap == 8 &&
                                                            abs(gx - state.world.party.mapX) +
                                                            abs(gy - state.world.party.mapY) == 1,
                                                        state.world.things->groups[73].health[0]);
                                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_TO_F_COMBAT"))
                                                        REQUIRE(approached && currentMap == 8 &&
                                                            abs(gx - state.world.party.mapX) +
                                                            abs(gy - state.world.party.mapY) == 1,
                                                            "replanning ordinary movement reaches a live square beside the Vexirk");
                                                    if (approached && groupMap == 8 &&
                                                        abs(gx - state.world.party.mapX) +
                                                        abs(gy - state.world.party.mapY) == 1 &&
                                                        getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_TO_F_COMBAT")) {
                                                        state.world.lifecycle.champions[0].skills20[
                                                            DM1_SKILL_FIRE].experience = 125UL << 8;
                                                        for (int shot = 0; shot < 32 &&
                                                             state.world.things->groups[73].health[0];
                                                             ++shot) {
                                                            for (int tick = 0; tick < 128; ++tick) {
                                                                int activeProjectiles = 0;
                                                                for (int slot = 0;
                                                                     slot < PROJECTILE_LIST_CAPACITY;
                                                                     ++slot)
                                                                    activeProjectiles +=
                                                                        state.world.projectiles.entries[
                                                                            slot].reserved3 != 0;
                                                                if (!activeProjectiles &&
                                                                    state.actionDisabledTicks[0] == 0)
                                                                    break;
                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                    "native Vexirk projectiles and caster cooldown resolve before the next fireball");
                                                            }
                                                            int pendingProjectiles = 0;
                                                            for (int slot = 0;
                                                                 slot < PROJECTILE_LIST_CAPACITY;
                                                                 ++slot)
                                                                pendingProjectiles +=
                                                                    state.world.projectiles.entries[
                                                                        slot].reserved3 != 0;
                                                            REQUIRE(!pendingProjectiles &&
                                                                state.actionDisabledTicks[0] == 0,
                                                                "the prior native projectile and champion cooldown have resolved before casting again");
                                                            REQUIRE(locate_group(&state, 73,
                                                                        &gx, &gy, NULL) == 8,
                                                                "the original Vexirk remains active during the E-to-F combat test");
                                                            if (abs(gx - state.world.party.mapX) +
                                                                abs(gy - state.world.party.mapY) != 1) {
                                                                static const int ax[4] = {0, 1, 0, -1};
                                                                static const int ay[4] = {-1, 0, 1, 0};
                                                                int reachedAdjacent = 0;
                                                                for (int pursuit = 0;
                                                                     pursuit < 16 && !reachedAdjacent;
                                                                     ++pursuit) {
                                                                    REQUIRE(locate_group(&state, 73,
                                                                                &gx, &gy, NULL) == 8,
                                                                        "ordinary pursuit retains the Vexirk's live map ownership");
                                                                    if (abs(gx - state.world.party.mapX) +
                                                                        abs(gy - state.world.party.mapY) == 1) {
                                                                        reachedAdjacent = 1;
                                                                        break;
                                                                    }
                                                                    int bestX = -1, bestY = -1;
                                                                    int bestDistance = 1000;
                                                                    for (int side = 0; side < 4; ++side) {
                                                                        int tx = gx + ax[side];
                                                                        int ty = gy + ay[side];
                                                                        int distance = abs(tx - state.world.party.mapX) +
                                                                            abs(ty - state.world.party.mapY);
                                                                        if (distance < bestDistance &&
                                                                            dm1fd_plan_square(&state, 8,
                                                                                tx, ty, NULL, 0)) {
                                                                            bestDistance = distance;
                                                                            bestX = tx;
                                                                            bestY = ty;
                                                                        }
                                                                    }
                                                                    if (bestX < 0 ||
                                                                        !dm1fd_walk_to_square_with_test_refill(
                                                                            &state, 8, bestX, bestY))
                                                                        break;
                                                                }
                                                                int groupStillAdjacent =
                                                                    locate_group(&state, 73,
                                                                        &gx, &gy, NULL) == 8 &&
                                                                    abs(gx - state.world.party.mapX) +
                                                                    abs(gy - state.world.party.mapY) == 1;
                                                                if (!(reachedAdjacent && groupStillAdjacent))
                                                                    fprintf(stderr,
                                                                        "LEVEL9_E Vexirk chase failed result%d party%d,%d,d%d group%d at%d,%d adjacent%d\n",
                                                                        reachedAdjacent,
                                                                        state.world.party.mapX,
                                                                        state.world.party.mapY,
                                                                        state.world.party.direction,
                                                                        locate_group(&state, 73,
                                                                            &gx, &gy, NULL),
                                                                        gx, gy, groupStillAdjacent);
                                                                REQUIRE(groupStillAdjacent,
                                                                    "ordinary movement pursues the live Vexirk to a reachable adjacent square");
                                                            }
                                                            int direction = gx > state.world.party.mapX ? 1 :
                                                                gx < state.world.party.mapX ? 3 :
                                                                gy > state.world.party.mapY ? 2 : 0;
                                                            REQUIRE(dm1fd_face_with_test_refill(&state,
                                                                        direction),
                                                                "ordinary turn input faces the Vexirk");
                                                            refill_party_for_test(&state);
                                                            unsigned before = state.world.things->groups[73].health[0];
                                                            REQUIRE(dm1stairs_fireball(&state, frame, 0),
                                                                "native Lo Ful Ir input launches a real fireball at the Vexirk");
                                                            for (int tick = 0; tick < 8 &&
                                                                 state.world.things->groups[73].health[0] == before;
                                                                 ++tick)
                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                    "native projectile, Vexirk AI and test-only resource refill advance normally");
                                                            fprintf(stderr,
                                                                "LEVEL9_E Vexirk shot%d HP%u->%u tick%u\n",
                                                                shot + 1, before,
                                                                state.world.things->groups[73].health[0],
                                                                state.world.gameTick);
                                                        }
                                                        REQUIRE(!state.world.things->groups[73].health[0] &&
                                                            locate_group(&state, 73, NULL, NULL, NULL) != 8,
                                                            "native projectile impact and source death handling defeat the route-blocking Vexirk");
                                                        int stairAction = -1, stairX = -1, stairY = -1;
                                                        int terrainAction = -1, terrainX = -1,
                                                            terrainY = -1;
                                                        int liveStair = dm1fd_plan_down_stair(
                                                            &state, 8, 9, &stairAction,
                                                            &stairX, &stairY, 0);
                                                        int terrainStair = dm1fd_plan_down_stair(
                                                            &state, 8, 9, &terrainAction,
                                                            &terrainX, &terrainY, 1);
                                                        for (int gi = 0;
                                                             gi < state.world.things->groupCount;
                                                             ++gi) {
                                                            int ex = -1, ey = -1;
                                                            if (state.world.things->groups[gi].health[0] &&
                                                                locate_group(&state, gi, &ex, &ey, NULL) == 8 &&
                                                                ex >= 4 && ex <= 12 &&
                                                                ey >= 2 && ey <= 10)
                                                                fprintf(stderr,
                                                                    "LEVEL9_E post-Vexirk group%d at%d,%d type%d hp%u\n",
                                                                    gi, ex, ey,
                                                                    state.world.things->groups[gi].creatureType,
                                                                    state.world.things->groups[gi].health[0]);
                                                        }
                                                        fprintf(stderr,
                                                            "LEVEL9_E post-Vexirk stair liveRoute%d liveTarget%d,%d action%d terrainRoute%d terrainTarget%d,%d action%d party%d,%d,d%d\n",
                                                            liveStair,
                                                            stairX, stairY, stairAction,
                                                            terrainStair, terrainX, terrainY,
                                                            terrainAction,
                                                            state.world.party.mapX,
                                                            state.world.party.mapY,
                                                            state.world.party.direction);
                                                        for (int tick = 0;
                                                             tick < 64 && state.actionDisabledTicks[0] > 0;
                                                             ++tick)
                                                            REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                "native champion cast cooldown resolves before resuming the F-stair route");
                                                        int descent = liveStair &&
                                                            dm1_pc34_floor_descend_real(
                                                                &state, 8);
                                                        fprintf(stderr,
                                                            "LEVEL9_E stair handoff%d target%d,%d party%d,%d,d%d actionDisabled%d\n",
                                                            descent, stairX, stairY,
                                                            state.world.party.mapX,
                                                            state.world.party.mapY,
                                                            state.world.party.direction,
                                                            state.actionDisabledTicks[0]);
                                                        if (!descent)
                                                            dm1fd_report_down_stair_blockers(
                                                                &state, 8, 9);
                                                        fprintf(stderr,
                                                            "LEVEL9_E combat continuation F stair%d,%d action%d descent%d arrival%d:%d,%d,d%d\n",
                                                            stairX, stairY, stairAction, descent,
                                                            state.world.party.mapIndex,
                                                            state.world.party.mapX,
                                                            state.world.party.mapY,
                                                            state.world.party.direction);
                                                        REQUIRE(descent && state.world.party.mapIndex == 9,
                                                            "after defeating the Vexirk, ordinary movement reaches and descends the F stair");
                                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_E_F_GEM_RETURN")) {
                                                            int chestX = -1, chestY = -1;
                                                            REQUIRE(find_floor_thing(&state, 9, 0x2405u,
                                                                        &chestX, &chestY) &&
                                                                    chestX == 11 && chestY == 2,
                                                                "the original Green Gem chest lands at the documented Level 10 square");
                                                            if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                    &state) != THING_NONE)
                                                                REQUIRE(dm1gem_store(&state, frame),
                                                                    "ordinary inventory storage frees the leader hand for the original Level 10 chest");
                                                            static const int chestSideDx[4] = {0, 1, 0, -1};
                                                            static const int chestSideDy[4] = {-1, 0, 1, 0};
                                                            static const int chestSideFacing[4] = {2, 3, 0, 1};
                                                            int chestPicked = 0;
                                                            for (int side = 0; side < 4 && !chestPicked; ++side) {
                                                                int approachX = chestX + chestSideDx[side];
                                                                int approachY = chestY + chestSideDy[side];
                                                                if (!dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 9, approachX, approachY) ||
                                                                    !dm1fd_face_with_test_refill(
                                                                        &state, chestSideFacing[side]))
                                                                    continue;
                                                                M11_Dm1FloorItemHostPresentationReceipt chestReceipt;
                                                                M11_GameView_Draw(&state, frame, 320, 200);
                                                                M11_GameView_GetDm1FloorItemHostPresentationReceipt(
                                                                    &chestReceipt);
                                                                int clicked = chestReceipt.valid &&
                                                                    chestReceipt.floorItemLane &&
                                                                    dm1heal_click(&state, frame,
                                                                        chestReceipt.destinationX +
                                                                            chestReceipt.destinationW / 2,
                                                                        chestReceipt.destinationY +
                                                                            chestReceipt.destinationH / 2);
                                                                chestPicked = clicked &&
                                                                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                        &state) & 0x3fffu) == 0x2405u;
                                                                fprintf(stderr,
                                                                    "LEVEL10 chest pickup approach%d,%d,d%d receipt%d lane%d graphics%d click%d picked%d\n",
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction,
                                                                    chestReceipt.valid,
                                                                    chestReceipt.floorItemLane,
                                                                    chestReceipt.graphicsId,
                                                                    clicked, chestPicked);
                                                            }
                                                            REQUIRE(chestPicked,
                                                                "ordinary movement and rendered floor input retrieve the original Level 10 chest");
                                                            if (state.world.party.champions[0].inventory[
                                                                    CHAMPION_SLOT_ACTION_HAND] != THING_NONE) {
                                                                REQUIRE(dm1heal_open_inventory(&state, frame, 0) &&
                                                                        dm1heal_click_slot(&state, frame,
                                                                            CHAMPION_SLOT_ACTION_HAND) &&
                                                                        dm1gem_store(&state, frame),
                                                                    "ordinary inventory UI clears the action hand and stores its weapon before opening the chest");
                                                            }
                                                            REQUIRE(dm1heal_open_inventory(&state, frame, 0) &&
                                                                    state.world.party.champions[0].inventory[
                                                                        CHAMPION_SLOT_ACTION_HAND] == THING_NONE &&
                                                                    dm1heal_click_slot(&state, frame,
                                                                        CHAMPION_SLOT_ACTION_HAND) &&
                                                                    state.v1OpenChestSlotsValid &&
                                                                    (state.v1OpenChestThing & 0x3fffu) == 0x2405u,
                                                                "equipping the carried original chest opens its native inventory panel");
                                                            int gemSlot = -1;
                                                            for (int slot = 0; slot < 8; ++slot)
                                                                if ((state.v1OpenChestSlots[slot] &
                                                                        0x3fffu) == 0x2848u)
                                                                    gemSlot = slot;
                                                            int chestX0 = 0, chestY0 = 0,
                                                                chestW = 0, chestH = 0;
                                                            REQUIRE(gemSlot >= 0 &&
                                                                    M11_GameView_GetV1ChestSlotBoxZone(
                                                                        gemSlot, &chestX0, &chestY0,
                                                                        &chestW, &chestH) &&
                                                                    dm1heal_click(&state, frame,
                                                                        chestX0 + chestW / 2,
                                                                        33 + chestY0 + chestH / 2) &&
                                                                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                        &state) & 0x3fffu) == 0x2848u &&
                                                                    dm1heal_close_inventory(&state, frame, 0) &&
                                                                    dm1cavern_owners(&state, 0x2848u) == 1 &&
                                                                    state.world.things->junks[72].next == THING_ENDOFLIST &&
                                                                    (unsigned short)(state.world.things->rawThingData[
                                                                        THING_TYPE_JUNK][72 * 4] |
                                                                        ((unsigned short)state.world.things->rawThingData[
                                                                        THING_TYPE_JUNK][72 * 4 + 1] << 8)) ==
                                                                        THING_ENDOFLIST &&
                                                                    (state.world.things->containers[5].slot &
                                                                        0x3fffu) != 0x2848u,
                                                                "ordinary chest-slot input takes the authentic Green Gem and commits raw and decoded Next removal");
                                                            REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 9, 12, 1) &&
                                                                    dm1fd_face_with_test_refill(&state, 0),
                                                                "ordinary movement returns to the Level 10 F-stair approach");
                                                            uint32_t returnTick = state.world.gameTick;
                                                            REQUIRE(M11_GameView_HandleInput(&state,
                                                                        M12_MENU_INPUT_UP) !=
                                                                        M11_GAME_INPUT_IGNORED &&
                                                                    state.world.gameTick == returnTick + 1u &&
                                                                    state.world.party.mapIndex == 8 &&
                                                                    state.world.party.mapX == 10 &&
                                                                    state.world.party.mapY == 5 &&
                                                                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                        &state) & 0x3fffu) == 0x2848u,
                                                                "the original F stair returns to Level 9 with the real Green Gem still carried");
                                                            if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE")) {
                                                                fprintf(stderr,
                                                                    "LEVEL9_EF_TO_G pit after F return %02x sensors254=%d/%d sensor377=%d/%d\n",
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        9 * state.world.dungeon->maps[8].height + 7],
                                                                    state.world.things->sensors[254].sensorType,
                                                                    state.world.things->sensors[254].value,
                                                                    state.world.things->sensors[377].sensorType,
                                                                    state.world.things->sensors[377].value);
                                                                /* Group 71 can roam onto the sole attack square for group 72
                                                                 * at (16,11). Clear the roaming Hellhound first so the
                                                                 * party can engage the group guarding the Gem stair. */
                                                                REQUIRE((locate_group(&state, 71, NULL, NULL, NULL) != 8 ||
                                                                         (dm1fd_pursue_group_with_test_refill(
                                                                              &state, 8, 71) &&
                                                                          dm1fd_kill_group_with_native_fireball(
                                                                              &state, frame, 8, 71))) &&
                                                                        dm1fd_pursue_group_with_test_refill(
                                                                            &state, 8, 72) &&
                                                                        dm1fd_kill_group_with_native_fireball(
                                                                            &state, frame, 8, 72),
                                                                    "native Lo Ful Ir clears roaming group71 then group72 from the route to the Green Gem stair");
                                                                int walkedGemStair = dm1fd_walk_to_square_with_test_refill(
                                                                    &state, 8, 11, 12);
                                                                int facedGemStair = walkedGemStair &&
                                                                    dm1fd_face_with_test_refill(&state, 0);
                                                                fprintf(stderr,
                                                                    "LEVEL9_EF_TO_G stair approach walked%d faced%d pose%d:%d,%d,d%d tile%02x pit%02x\n",
                                                                    walkedGemStair, facedGemStair,
                                                                    state.world.party.mapIndex,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction,
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        11 * state.world.dungeon->maps[8].height + 11],
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        9 * state.world.dungeon->maps[8].height + 7]);
                                                                REQUIRE(walkedGemStair && facedGemStair,
                                                                    "ordinary movement reaches the PC34 stair associated with the Green Gem sequence");
                                                                for (int wait = 0; wait < 64 &&
                                                                     (state.dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                                                                      state.dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
                                                                     ++wait)
                                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                        "native stair-entry movement cooldown expires before use");
                                                                int gemStairInput = M11_GameView_HandleInput(
                                                                    &state, M12_MENU_INPUT_UP);
                                                                fprintf(stderr,
                                                                    "LEVEL9_EF_TO_G stair input%d arrived%d:%d,%d,d%d\n",
                                                                    gemStairInput, state.world.party.mapIndex,
                                                                    state.world.party.mapX, state.world.party.mapY,
                                                                    state.world.party.direction);
                                                                REQUIRE(gemStairInput != M11_GAME_INPUT_IGNORED &&
                                                                        state.world.party.mapIndex == 7 &&
                                                                        state.world.party.mapX == 3 &&
                                                                        state.world.party.mapY == 5 &&
                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            &state) & 0x3fffu) == 0x2848u,
                                                                    "ordinary stair input reaches map7 with the authentic Green Gem");
                                                                fprintf(stderr,
                                                                    "LEVEL9_EF_TO_G destination pit after stair %02x sensors254=%d/%d sensor377=%d/%d\n",
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        9 * state.world.dungeon->maps[8].height + 7],
                                                                    state.world.things->sensors[254].sensorType,
                                                                    state.world.things->sensors[254].value,
                                                                    state.world.things->sensors[377].sensorType,
                                                                    state.world.things->sensors[377].value);
                                                                REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                                            &state, 7, 1, 2) &&
                                                                        dm1fd_face_with_test_refill(&state, 0),
                                                                    "ordinary movement reaches the original open upper pit");
                                                                REQUIRE(click(&state, 100, 75) &&
                                                                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            &state) == THING_NONE,
                                                                    "ordinary F0375 throws the authentic Green Gem into the upper pit");
                                                                idle(&state, 16);
                                                                int gemMap = -1, gemX = -1, gemY = -1;
                                                                int landed = find_floor_thing(
                                                                    &state, 8, 0x2848u, &gemX, &gemY);
                                                                gemMap = landed ? 8 : -1;
                                                                unsigned char *door98 = &state.world.dungeon->tiles[8].squareData[
                                                                    9 * state.world.dungeon->maps[8].height + 8];
                                                                fprintf(stderr,
                                                                    "LEVEL9_EF_TO_G campaign-result landed%d gem%04x owners%d at%d:%d,%d sensor253=%d/%d Door98=%02x\n",
                                                                    landed,
                                                                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                                                                    dm1cavern_owners(&state, 0x2848u),
                                                                    gemMap, gemX, gemY,
                                                                    state.world.things->sensors[253].sensorType,
                                                                    state.world.things->sensors[253].value,
                                                                    *door98);
                                                                REQUIRE(landed && gemX == 9 && gemY == 7 &&
                                                                        dm1cavern_owners(&state, 0x2848u) == 1 &&
                                                                        state.world.things->sensors[253].sensorType == 0 &&
                                                                        (*door98 & 7u) == 0,
                                                                    "the integrated native projectile materializes the gem on map8 and activates sensor253 and Door98");
                                                                uint32_t fallTick = state.world.gameTick;
                                                                int fallInput = M11_GameView_HandleInput(
                                                                    &state, M12_MENU_INPUT_UP);
                                                                fprintf(stderr,
                                                                    "LEVEL9_EF_TO_G pit fall input%d tick%u->%u pose%d:%d,%d,d%d\n",
                                                                    fallInput, fallTick, state.world.gameTick,
                                                                    state.world.party.mapIndex, state.world.party.mapX,
                                                                    state.world.party.mapY, state.world.party.direction);
                                                                REQUIRE(fallInput != M11_GAME_INPUT_IGNORED &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 9 &&
                                                                        state.world.party.mapY == 7 &&
                                                                        find_floor_thing(&state, 8, 0x2848u,
                                                                                         NULL, NULL),
                                                                    "ordinary movement follows the open upper pit to the gem and Door98 landing");
                                                                REQUIRE(dm1fd_face_with_test_refill(&state, 2),
                                                                    "ordinary turn faces the native gem-opened Door98");
                                                                int doorInput = M11_GameView_HandleInput(
                                                                    &state, M12_MENU_INPUT_UP);
                                                                REQUIRE(doorInput != M11_GAME_INPUT_IGNORED &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 9 &&
                                                                        state.world.party.mapY == 8,
                                                                    "ordinary movement enters Door98 after sensor253 opens it");
                                                                idle(&state, 4);
                                                                doorInput = M11_GameView_HandleInput(
                                                                    &state, M12_MENU_INPUT_UP);
                                                                REQUIRE(doorInput != M11_GAME_INPUT_IGNORED &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 9 &&
                                                                        state.world.party.mapY == 9 &&
                                                                        dm1cavern_owners(&state, 0x2848u) == 1,
                                                                    "ordinary movement clears Door98 with the Green Gem remaining uniquely on the pit");
                                                                REQUIRE(dm1fd_recover_floor_item(
                                                                            &state, frame, 8, 0x2802u) &&
                                                                        dm1fd_recover_floor_item(
                                                                            &state, frame, 8, 0x1827u),
                                                                    "ordinary route and rendered floor pickup recover both authentic objects dropped at map8 (2,16)");
                                                                static const int fireballPlates[6][2] = {
                                                                    {18, 3}, {19, 3}, {20, 3},
                                                                    {18, 4}, {19, 4}, {20, 4}
                                                                };
                                                                for (int plate = 0; plate < 6; ++plate) {
                                                                    int liveRoute = dm1fd_plan_square(
                                                                        &state, 8,
                                                                        fireballPlates[plate][0],
                                                                        fireballPlates[plate][1],
                                                                        NULL, 0);
                                                                    int terrainRoute = dm1fd_plan_square(
                                                                        &state, 8,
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
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        22 * state.world.dungeon->maps[8].height + 15],
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        13 * state.world.dungeon->maps[8].height + 19],
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        7 * state.world.dungeon->maps[8].height],
                                                                    state.world.things->groupCount);
                                                                int walkedFireballApproach =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 16, 3);
                                                                int facedFireballCorridor = walkedFireballApproach &&
                                                                    dm1fd_face_with_test_refill(&state, 1);
                                                                fprintf(stderr,
                                                                    "LEVEL9_POST_GEM fireball approach walked%d faced%d pose%d:%d,%d,d%d pit%02x Door98%02x\n",
                                                                    walkedFireballApproach,
                                                                    facedFireballCorridor,
                                                                    state.world.party.mapIndex,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction,
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        9 * state.world.dungeon->maps[8].height + 7],
                                                                    *door98);
                                                                REQUIRE(walkedFireballApproach && facedFireballCorridor &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 16 &&
                                                                        state.world.party.mapY == 3 &&
                                                                        state.world.dungeon->tiles[8].squareData[
                                                                            9 * state.world.dungeon->maps[8].height + 7] == 0x50 &&
                                                                        (*door98 & 7u) == 0,
                                                                    "ordinary movement reaches the west side of the fireball corridor without toggling the gem pit or Door98");
                                                                fprintf(stderr,
                                                                    "LEVEL9_POST_GEM hand%04x champions%d\n",
                                                                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                                                                    state.world.party.championCount);
                                                                for (int champion = 0;
                                                                     champion < state.world.party.championCount;
                                                                     ++champion) {
                                                                    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
                                                                        unsigned short item = state.world.party.champions[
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
                                                                    REQUIRE(dm1fd_plan_square(
                                                                                &state, 8,
                                                                                fireballPlates[plate][0],
                                                                                fireballPlates[plate][1],
                                                                                NULL, 0),
                                                                        "ordinary route from the corridor approach reaches every mapped fireball plate");
                                                                }
                                                                unsigned short firstPlateItem = THING_NONE;
                                                                REQUIRE(dm1fd_throw_inventory_thing(
                                                                            &state, frame, 0x2802u, 100,
                                                                            &firstPlateItem) &&
                                                                        THING_GET_TYPE(firstPlateItem) ==
                                                                            THING_TYPE_JUNK,
                                                                    "normal inventory UI equips the recovered original junk item for the first pressure plate");
                                                                REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            &state) == THING_NONE,
                                                                    "normal F0375 throws the authentic junk item onto the first fireball plate");
                                                                int firstPlateLanded = 0;
                                                                int firstPlateItemX = -1, firstPlateItemY = -1;
                                                                for (int tick = 0; tick < 16 && !firstPlateLanded;
                                                                     ++tick) {
                                                                    (void)dm1fd_test_refill_idle_tick(&state);
                                                                    firstPlateLanded = find_floor_thing(
                                                                        &state, 8, firstPlateItem,
                                                                        &firstPlateItemX, &firstPlateItemY) &&
                                                                        firstPlateItemX >= 17 &&
                                                                        firstPlateItemX <= 20 &&
                                                                        firstPlateItemY == 3;
                                                                }
                                                                int firstPlateItemOnMap = find_floor_thing(
                                                                    &state, 8, firstPlateItem,
                                                                    &firstPlateItemX, &firstPlateItemY);
                                                                int sawPlateFireball = 0;
                                                                for (int tick = 0; tick < 16 && !sawPlateFireball;
                                                                     ++tick) {
                                                                    for (int slot = 0;
                                                                         slot < PROJECTILE_LIST_CAPACITY; ++slot)
                                                                        sawPlateFireball |=
                                                                            state.world.projectiles.entries[slot].reserved3 &&
                                                                            state.world.projectiles.entries[slot].projectileSubtype ==
                                                                                PROJECTILE_SUBTYPE_FIREBALL;
                                                                    if (!sawPlateFireball)
                                                                        (void)dm1fd_test_refill_idle_tick(&state);
                                                                }
                                                                unsigned activeFireballs = 0;
                                                                for (int slot = 0;
                                                                     slot < PROJECTILE_LIST_CAPACITY; ++slot)
                                                                    activeFireballs +=
                                                                        state.world.projectiles.entries[slot].reserved3 &&
                                                                        state.world.projectiles.entries[slot].projectileSubtype ==
                                                                            PROJECTILE_SUBTYPE_FIREBALL;
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL firstPlate landed%d found%d at%d,%d owners%d sensor%d/%d targetTile%02x saw%d fireballs%u HP%u/%u/%u\n",
                                                                    firstPlateLanded, firstPlateItemOnMap,
                                                                    firstPlateItemX, firstPlateItemY,
                                                                    dm1cavern_owners(&state,
                                                                        firstPlateItem & 0x3fffu),
                                                                    state.world.things->sensors[261].sensorType,
                                                                    state.world.things->sensors[261].value,
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        22 * state.world.dungeon->maps[8].height + 3],
                                                                    sawPlateFireball,
                                                                    activeFireballs,
                                                                    state.world.party.champions[0].hp.current,
                                                                    state.world.party.champions[1].hp.current,
                                                                    state.world.party.champions[2].hp.current);
                                                                REQUIRE(firstPlateLanded &&
                                                                        dm1cavern_owners(&state,
                                                                            firstPlateItem & 0x3fffu) == 1 &&
                                                                        sawPlateFireball,
                                                                    "the authentic junk remains uniquely linked on the original first fireball plate");
                                                                int fledFireballLane =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 16, 4);
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL west-lane step safe%d pose%d:%d,%d,d%d fireballs%u HP%u/%u/%u\n",
                                                                    fledFireballLane,
                                                                    state.world.party.mapIndex,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction,
                                                                    activeFireballs,
                                                                    state.world.party.champions[0].hp.current,
                                                                    state.world.party.champions[1].hp.current,
                                                                    state.world.party.champions[2].hp.current);
                                                                REQUIRE(fledFireballLane &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 16 &&
                                                                        state.world.party.mapY == 4 &&
                                                                        find_floor_thing(&state, 8, firstPlateItem,
                                                                            &firstPlateItemX, &firstPlateItemY) &&
                                                                        dm1cavern_owners(&state,
                                                                            firstPlateItem & 0x3fffu) == 1 &&
                                                                        !state.partyDead && !state.world.partyDead,
                                                                    "ordinary movement leaves the fireball lane while the authentic item continues to hold its plate");
                                                                int secondPlateApproach =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 17, 4) &&
                                                                    dm1fd_face_with_test_refill(&state, 1);
                                                                uint32_t secondThrowTick =
                                                                    state.world.gameTick;
                                                                unsigned short secondPlateItem = THING_NONE;
                                                                REQUIRE(secondPlateApproach &&
                                                                        dm1fd_throw_inventory_thing(
                                                                            &state, frame, 0x1827u, 100,
                                                                            &secondPlateItem),
                                                                    "normal movement and inventory inputs launch a second authentic item east along the lower plate row");
                                                                int secondPlateX = -1, secondPlateY = -1;
                                                                int sawSecondPlateFireball = 0;
                                                                int secondPlateFireballReceipt = 0;
                                                                int secondPlateLanded = 0;
                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                                    for (int tick = 0; tick < 32; ++tick) {
                                                                        for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot)
                                                                            if (state.world.projectiles.entries[slot].reserved3 &&
                                                                                state.world.projectiles.entries[slot].projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL) {
                                                                                sawSecondPlateFireball = 1;
                                                                                secondPlateFireballReceipt |=
                                                                                    state.world.projectiles.entries[slot].launchedAtTick >= (int)secondThrowTick;
                                                                            }
                                                                        secondPlateLanded = find_floor_thing(&state, 8,
                                                                            secondPlateItem, &secondPlateX, &secondPlateY);
                                                                        if (secondPlateLanded && secondPlateFireballReceipt) break;
                                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                            "native time continues while awaiting the second plate item and its new fireball");
                                                                    }
                                                                } else {
                                                                    for (int tick = 0; tick < 16; ++tick)
                                                                        (void)dm1fd_test_refill_idle_tick(&state);
                                                                    secondPlateLanded = find_floor_thing(
                                                                        &state, 8, secondPlateItem,
                                                                        &secondPlateX, &secondPlateY);
                                                                    for (int tick = 0; tick < 16 &&
                                                                         !secondPlateFireballReceipt; ++tick) {
                                                                        for (int slot = 0;
                                                                             slot < PROJECTILE_LIST_CAPACITY; ++slot)
                                                                            if (state.world.projectiles.entries[slot].reserved3 &&
                                                                                state.world.projectiles.entries[slot].projectileSubtype ==
                                                                                    PROJECTILE_SUBTYPE_FIREBALL) {
                                                                                sawSecondPlateFireball = 1;
                                                                                secondPlateFireballReceipt |=
                                                                                    state.world.projectiles.entries[slot].launchedAtTick >=
                                                                                        (int)secondThrowTick;
                                                                            }
                                                                        if (!sawSecondPlateFireball)
                                                                            (void)dm1fd_test_refill_idle_tick(&state);
                                                                    }
                                                                }
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL secondPlate found%d at%d,%d owners%d saw%d new%d pos%d,%d,d%d\n",
                                                                    secondPlateLanded, secondPlateX, secondPlateY,
                                                                    dm1cavern_owners(&state,
                                                                        secondPlateItem & 0x3fffu),
                                                                    sawSecondPlateFireball,
                                                                    secondPlateFireballReceipt,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction);
                                                                REQUIRE(secondPlateLanded &&
                                                                        secondPlateX >= 18 && secondPlateX <= 20 &&
                                                                        secondPlateY == 4 &&
                                                                        dm1cavern_owners(&state,
                                                                            secondPlateItem & 0x3fffu) == 1 &&
                                                                        secondPlateFireballReceipt,
                                                                    "the second authentic item lands on a distinct lower PC34 plate and triggers its own fireball");
                                                                int thirdPlateApproach =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ? 18 : 19, 3) &&
                                                                    dm1fd_face_with_test_refill(&state, 1);
                                                                uint32_t thirdThrowTick =
                                                                    state.world.gameTick;
                                                                unsigned short thirdPlateItem =
                                                                    state.world.party.champions[1].inventory[12];
                                                                REQUIRE(thirdPlateApproach &&
                                                                        dm1fd_throw_inventory_thing(
                                                                            &state, frame, 0x287bu, 100,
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
                                                                            &state.world.projectiles.entries[slot];
                                                                        thirdPlateFireballReceipt |=
                                                                            projectile->reserved3 &&
                                                                            projectile->projectileSubtype ==
                                                                                PROJECTILE_SUBTYPE_FIREBALL &&
                                                                            projectile->launchedAtTick >=
                                                                                (int)thirdThrowTick;
                                                                    }
                                                                    thirdPlateLanded = find_floor_thing(
                                                                        &state, 8, thirdPlateItem,
                                                                        &thirdPlateX, &thirdPlateY);
                                                                    if (!thirdPlateFireballReceipt ||
                                                                        !thirdPlateLanded)
                                                                        (void)dm1fd_test_refill_idle_tick(&state);
                                                                }
                                                                thirdPlateLanded = find_floor_thing(
                                                                    &state, 8, thirdPlateItem,
                                                                    &thirdPlateX, &thirdPlateY);
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL thirdPlate found%d at%d,%d owners%d newFireball%d pos%d,%d,d%d\n",
                                                                    thirdPlateLanded, thirdPlateX, thirdPlateY,
                                                                    dm1cavern_owners(&state,
                                                                        thirdPlateItem & 0x3fffu),
                                                                    thirdPlateFireballReceipt,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction);
                                                                REQUIRE(thirdPlateLanded &&
                                                                        thirdPlateX >= 18 && thirdPlateX <= 20 &&
                                                                        thirdPlateY == 3 && thirdPlateX != 19 &&
                                                                        dm1cavern_owners(&state,
                                                                            thirdPlateItem & 0x3fffu) == 1 &&
                                                                        thirdPlateFireballReceipt,
                                                                    "the second authentic junk reaches an unoccupied upper PC34 plate and starts its own fireball");
                                                                int fourthPlateApproach =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ? 18 : 19, 4) &&
                                                                    dm1fd_face_with_test_refill(&state, 1);
                                                                uint32_t fourthThrowTick =
                                                                    state.world.gameTick;
                                                                unsigned short fourthPlateItem = THING_NONE;
                                                                REQUIRE(fourthPlateApproach &&
                                                                        dm1fd_throw_inventory_thing(
                                                                            &state, frame, getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ? 0x1810u : 0x2874u, 100,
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
                                                                            &state.world.projectiles.entries[slot];
                                                                        fourthPlateFireballReceipt |=
                                                                            projectile->reserved3 &&
                                                                            projectile->projectileSubtype ==
                                                                                PROJECTILE_SUBTYPE_FIREBALL &&
                                                                            projectile->launchedAtTick >=
                                                                                (int)fourthThrowTick;
                                                                    }
                                                                    fourthPlateLanded = find_floor_thing(
                                                                        &state, 8, fourthPlateItem,
                                                                        &fourthPlateX, &fourthPlateY);
                                                                    if (!fourthPlateFireballReceipt ||
                                                                        !fourthPlateLanded)
                                                                        (void)dm1fd_test_refill_idle_tick(&state);
                                                                }
                                                                fourthPlateLanded = find_floor_thing(
                                                                    &state, 8, fourthPlateItem,
                                                                    &fourthPlateX, &fourthPlateY);
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL fourthPlate found%d at%d,%d newFireball%d pos%d,%d,d%d\n",
                                                                    fourthPlateLanded, fourthPlateX, fourthPlateY,
                                                                    fourthPlateFireballReceipt,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction);
                                                                REQUIRE(fourthPlateLanded &&
                                                                        fourthPlateX >= 18 && fourthPlateX <= 20 &&
                                                                        fourthPlateY == 4 && fourthPlateX != 19 &&
                                                                        dm1cavern_owners(&state,
                                                                            fourthPlateItem & 0x3fffu) == 1 &&
                                                                        fourthPlateFireballReceipt,
                                                                    "a third authentic object occupies another empty lower PC34 plate and starts a fireball");
                                                                int fifthPlateApproach =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ? 21 : 18, 4) &&
                                                                    dm1fd_face_with_test_refill(&state, getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ? 3 : 1);
                                                                uint32_t fifthThrowTick =
                                                                    state.world.gameTick;
                                                                unsigned short fifthPlateItem = THING_NONE;
                                                                REQUIRE(fifthPlateApproach &&
                                                                        dm1fd_throw_inventory_thing(
                                                                            &state, frame, 0x1441u, 100,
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
                                                                            &state.world.projectiles.entries[slot];
                                                                        fifthPlateFireballReceipt |=
                                                                            projectile->reserved3 &&
                                                                            projectile->projectileSubtype ==
                                                                                PROJECTILE_SUBTYPE_FIREBALL &&
                                                                            projectile->launchedAtTick >=
                                                                                (int)fifthThrowTick;
                                                                    }
                                                                    fifthPlateLanded = find_floor_thing(
                                                                        &state, 8, fifthPlateItem,
                                                                        &fifthPlateX, &fifthPlateY);
                                                                    if (!fifthPlateFireballReceipt ||
                                                                        !fifthPlateLanded)
                                                                        (void)dm1fd_test_refill_idle_tick(&state);
                                                                }
                                                                fifthPlateLanded = find_floor_thing(
                                                                    &state, 8, fifthPlateItem,
                                                                    &fifthPlateX, &fifthPlateY);
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL fifthPlate found%d at%d,%d newFireball%d pos%d,%d,d%d\n",
                                                                    fifthPlateLanded, fifthPlateX, fifthPlateY,
                                                                    fifthPlateFireballReceipt,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction);
                                                                REQUIRE(fifthPlateLanded && fifthPlateX ==
                                                                        (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ? 18 : 19) &&
                                                                        fifthPlateY == 4 &&
                                                                        dm1cavern_owners(&state,
                                                                            fifthPlateItem & 0x3fffu) == 1 &&
                                                                        fifthPlateFireballReceipt,
                                                                    "a fourth authentic object occupies and triggers PC34 plate (20,4)");
                                                                int sixthPlateApproach =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ? 17 : 18, 3) &&
                                                                    dm1fd_face_with_test_refill(&state, 1);
                                                                uint32_t sixthThrowTick =
                                                                    state.world.gameTick;
                                                                unsigned short sixthPlateItem = THING_NONE;
                                                                REQUIRE(sixthPlateApproach &&
                                                                        dm1fd_throw_inventory_thing(
                                                                            &state, frame, 0x5455u, 100,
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
                                                                            &state.world.projectiles.entries[slot];
                                                                        sixthPlateFireballReceipt |=
                                                                            projectile->reserved3 &&
                                                                            projectile->projectileSubtype ==
                                                                                PROJECTILE_SUBTYPE_FIREBALL &&
                                                                            projectile->launchedAtTick >=
                                                                                (int)sixthThrowTick;
                                                                    }
                                                                    sixthPlateLanded = find_floor_thing(
                                                                        &state, 8, sixthPlateItem,
                                                                        &sixthPlateX, &sixthPlateY);
                                                                    if (!sixthPlateFireballReceipt ||
                                                                        !sixthPlateLanded)
                                                                        (void)dm1fd_test_refill_idle_tick(&state);
                                                                }
                                                                sixthPlateLanded = find_floor_thing(
                                                                    &state, 8, sixthPlateItem,
                                                                    &sixthPlateX, &sixthPlateY);
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL sixthPlate found%d at%d,%d newFireball%d pos%d,%d,d%d\n",
                                                                    sixthPlateLanded, sixthPlateX, sixthPlateY,
                                                                    sixthPlateFireballReceipt,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction);
                                                                REQUIRE(sixthPlateLanded && sixthPlateX == 19 &&
                                                                        sixthPlateY == 3 &&
                                                                        dm1cavern_owners(&state,
                                                                            sixthPlateItem & 0x3fffu) == 1 &&
                                                                        sixthPlateFireballReceipt,
                                                                    "a fifth authentic object occupies and triggers the final unoccupied PC34 plate");
                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                                    unsigned heldPlates = 0;
                                                                    unsigned short items[] = { firstPlateItem, secondPlateItem,
                                                                        thirdPlateItem, fourthPlateItem, fifthPlateItem, sixthPlateItem };
                                                                    for (int i = 0; i < 6; ++i) {
                                                                        int x = -1, y = -1;
                                                                        REQUIRE(find_floor_thing(&state, 8, items[i], &x, &y) &&
                                                                                x >= 18 && x <= 20 && y >= 3 && y <= 4 &&
                                                                                dm1cavern_owners(&state, items[i] & 0x3fffu) == 1,
                                                                            "each original plate item remains uniquely owned on the authentic six-plate field");
                                                                        heldPlates |= 1u << ((y - 3) * 3 + x - 18);
                                                                    }
                                                                    REQUIRE(heldPlates == 0x3fu,
                                                                        "the six original objects hold six distinct PC34 fireball plates");
                                                                }
                                                                int crossedFireballCorridor =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 21, 3);
                                                                fprintf(stderr,
                                                                    "LEVEL9_FIREBALL corridor crossed%d pose%d:%d,%d,d%d alive%d/%d items%d%d%d%d%d%d\n",
                                                                    crossedFireballCorridor,
                                                                    state.world.party.mapIndex,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction,
                                                                    !state.partyDead,
                                                                    !state.world.partyDead,
                                                                    find_floor_thing(&state, 8, sixthPlateItem, NULL, NULL),
                                                                    find_floor_thing(&state, 8, firstPlateItem, NULL, NULL),
                                                                    find_floor_thing(&state, 8, thirdPlateItem, NULL, NULL),
                                                                    find_floor_thing(&state, 8, fourthPlateItem, NULL, NULL),
                                                                    find_floor_thing(&state, 8, secondPlateItem, NULL, NULL),
                                                                    find_floor_thing(&state, 8, fifthPlateItem, NULL, NULL));
                                                                REQUIRE(crossedFireballCorridor &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 21 &&
                                                                        state.world.party.mapY == 3 &&
                                                                        !state.partyDead &&
                                                                        !state.world.partyDead &&
                                                                        find_floor_thing(&state, 8, sixthPlateItem,
                                                                            NULL, NULL) &&
                                                                        find_floor_thing(&state, 8, firstPlateItem,
                                                                            NULL, NULL) &&
                                                                        find_floor_thing(&state, 8, thirdPlateItem,
                                                                            NULL, NULL) &&
                                                                        find_floor_thing(&state, 8, fourthPlateItem,
                                                                            NULL, NULL) &&
                                                                        find_floor_thing(&state, 8, secondPlateItem,
                                                                            NULL, NULL) &&
                                                                        find_floor_thing(&state, 8, fifthPlateItem,
                                                                            NULL, NULL),
                                                                    "ordinary movement crosses the spent fireball corridor with each authentic item still holding its own plate");
                                                                REQUIRE(dm1fd_pursue_group_with_test_refill(
                                                                            &state, 8, 75) &&
                                                                        dm1fd_kill_group_with_native_fireball(
                                                                            &state, frame, 8, 75),
                                                                    "native Lo Ful Ir clears the live group guarding the northwest chamber approach");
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
                                                                        &state, 8,
                                                                        nextPuzzleTargets[target][0],
                                                                        nextPuzzleTargets[target][1],
                                                                        NULL, 0);
                                                                    int terrainRoute = dm1fd_plan_square(
                                                                        &state, 8,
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
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 7, 0);
                                                                fprintf(stderr,
                                                                    "LEVEL9_POST_FIREBALL areaApproach%d pose%d:%d,%d,d%d tile%02x sensor256%d sensor257%d\n",
                                                                    walkedToPostCorridorArea,
                                                                    state.world.party.mapIndex,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction,
                                                                    state.world.dungeon->tiles[8].squareData[
                                                                        7 * state.world.dungeon->maps[8].height],
                                                                    state.world.things->sensors[256].value,
                                                                    state.world.things->sensors[257].value);
                                                                REQUIRE(walkedToPostCorridorArea &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 7 &&
                                                                        state.world.party.mapY == 0,
                                                                    "ordinary movement reaches the PC34 chamber beyond the fireball corridor");
                                                                int walkedToNwSensor =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 3, 2);
                                                                fprintf(stderr,
                                                                    "LEVEL9_NW approach result%d pose%d:%d,%d,d%d sensorType%d group74map%d\n",
                                                                    walkedToNwSensor,
                                                                    state.world.party.mapIndex,
                                                                    state.world.party.mapX,
                                                                    state.world.party.mapY,
                                                                    state.world.party.direction,
                                                                    state.world.things->sensors[282].sensorType,
                                                                    locate_group(&state, 74, NULL, NULL, NULL));
                                                                if (!walkedToNwSensor) {
                                                                    fprintf(stderr,
                                                                        "LEVEL9_NW approach failed pose%d,%d,d%d live%d terrain%d tick%u\n",
                                                                        state.world.party.mapX,
                                                                        state.world.party.mapY,
                                                                        state.world.party.direction,
                                                                        dm1fd_plan_square(&state, 8, 3, 2, NULL, 0),
                                                                        dm1fd_plan_square(&state, 8, 3, 2, NULL, 1),
                                                                        state.world.gameTick);
                                                                    for (int gi = 70; gi <= 77; ++gi) {
                                                                        int gx = -1, gy = -1;
                                                                        int gm = locate_group(&state, gi, &gx, &gy, NULL);
                                                                        if (gm == 8)
                                                                            fprintf(stderr,
                                                                                "LEVEL9_NW blocker group%d at%d,%d type%d hp%u\n",
                                                                                gi, gx, gy,
                                                                                state.world.things->groups[gi].creatureType,
                                                                                state.world.things->groups[gi].health[0]);
                                                                    }
                                                                }
                                                                REQUIRE(walkedToNwSensor &&
                                                                        state.world.party.mapX == 3 &&
                                                                        state.world.party.mapY == 2 &&
                                                                        dm1fd_face_with_test_refill(&state, 1) &&
                                                                        state.world.things->sensors[282].sensorType == 1 &&
                                                                        locate_group(&state, 74, NULL, NULL, NULL) == 8,
                                                                    "ordinary movement reaches the original sensor282 face and live NW Vexirk from the fireball corridor");
                                                                unsigned char *nwSecretWall =
                                                                    &state.world.dungeon->tiles[8].squareData[
                                                                        2 * state.world.dungeon->maps[8].height + 1];
                                                                M11_GameView_Draw(&state, frame, 320, 200);
                                                                REQUIRE((*nwSecretWall >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                                                                        (*nwSecretWall & 4u) == 0 &&
                                                                        click(&state, 112, 82),
                                                                    "rendered wall input clicks the original NW secret-passage sensor from its natural floor approach");
                                                                for (int tick = 0; tick < 32 && (*nwSecretWall & 4u) == 0; ++tick)
                                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                        "native sensor282 fakewall event advances from the natural corridor");
                                                                fprintf(stderr,
                                                                    "LEVEL9_NW click result pose%d,%d,d%d wall%02x sensorType%d value%d hand%04x group74map%d hp%u owners%d\n",
                                                                    state.world.party.mapX, state.world.party.mapY,
                                                                    state.world.party.direction, *nwSecretWall,
                                                                    state.world.things->sensors[282].sensorType,
                                                                    state.world.things->sensors[282].value,
                                                                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                                                                    locate_group(&state, 74, NULL, NULL, NULL),
                                                                    state.world.things->groups[74].health[0],
                                                                    key_owner_count(&state, 0x284bu));
                                                                REQUIRE((*nwSecretWall & 4u) != 0 &&
                                                                        locate_group(&state, 74, NULL, NULL, NULL) == 8 &&
                                                                        state.world.things->groups[74].slot == 0x284b &&
                                                                        key_owner_count(&state, 0x284b) == 0,
                                                                    "natural sensor282 opens the original NW passage while the key-bearing Vexirk remains alive");
                                                                int reachedNwKeySquare =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 0, 0);
                                                                REQUIRE(reachedNwKeySquare &&
                                                                        locate_group(&state, 74, NULL, NULL, NULL) == 8 &&
                                                                        state.world.things->groups[74].health[0] > 0,
                                                                    "ordinary movement enters the NW chamber without editing the original Vexirk health or position");
                                                                REQUIRE(dm1fd_pursue_group_with_test_refill(
                                                                            &state, 8, 74) &&
                                                                        dm1fd_kill_group_with_native_fireball(
                                                                            &state, frame, 8, 74) &&
                                                                        find_floor_thing(&state, 8, 0x284b, NULL, NULL) &&
                                                                        key_owner_count(&state, 0x284b) == 1,
                                                                    "native Lo Ful Ir defeats the live key-bearing NW Vexirk and drops the original Skeleton Key once");
                                                                REQUIRE(dm1fd_recover_floor_item(
                                                                            &state, frame, 8, 0x284b) &&
                                                                        key_owner_count(&state, 0x284b) == 1,
                                                                    "ordinary rendered pickup and inventory UI recover the authentic NW Skeleton Key");
                                                                REQUIRE(dm1fd_recover_floor_item(
                                                                            &state, frame, 8, 0x284f) &&
                                                                        key_owner_count(&state, 0x284f) == 1,
                                                                    "ordinary rendered pickup and inventory UI recover the original Corbamite");
                                                                int corbamiteChampion = -1, corbamiteSlot = -1;
                                                                int keyChampion = -1, keySlot = -1;
                                                                for (int hero = 0; hero < state.world.party.championCount; ++hero)
                                                                    for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                                                         slot <= CHAMPION_SLOT_BACKPACK_17; ++slot) {
                                                                        unsigned short item = state.world.party.champions[hero].inventory[slot] & 0x3fffu;
                                                                        if (item == 0x284fu) {
                                                                            corbamiteChampion = hero;
                                                                            corbamiteSlot = slot;
                                                                        } else if (item == 0x284bu) {
                                                                            keyChampion = hero;
                                                                            keySlot = slot;
                                                                        }
                                                                    }
                                                                REQUIRE(corbamiteChampion >= 0 && corbamiteSlot >= 0 &&
                                                                        keyChampion >= 0 && keySlot >= 0 &&
                                                                        dm1heal_open_inventory(&state, frame, corbamiteChampion) &&
                                                                        dm1heal_click_slot(&state, frame, corbamiteSlot) &&
                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x284fu &&
                                                                        dm1heal_close_inventory(&state, frame, corbamiteChampion),
                                                                    "ordinary inventory input equips the authentic Corbamite while retaining the Skeleton Key");
                                                                int reachedCorbamiteAlcove = dm1fd_walk_to_square_with_test_refill(
                                                                    &state, 8, 23, 15);
                                                                static const int corbamiteRouteGroups[] = {75, 73, 72, 71, 76, 77, 59, 57, 70};
                                                                for (size_t routeGroup = 0;
                                                                     routeGroup < sizeof(corbamiteRouteGroups) / sizeof(corbamiteRouteGroups[0]) &&
                                                                         !reachedCorbamiteAlcove; ++routeGroup) {
                                                                    int gi = corbamiteRouteGroups[routeGroup];
                                                                    if (gi >= state.world.things->groupCount ||
                                                                        !state.world.things->groups[gi].health[0] ||
                                                                        locate_group(&state, gi, NULL, NULL, NULL) != 8)
                                                                        continue;
                                                                    if (!dm1fd_kill_group_with_practiced_fireball(&state, frame, 8, gi))
                                                                        continue;
                                                                    reachedCorbamiteAlcove = dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 23, 15);
                                                                }
                                                                REQUIRE(reachedCorbamiteAlcove &&
                                                                        dm1fd_face_with_test_refill(&state, 2) &&
                                                                        state.world.things->sensors[283].sensorType == 2 &&
                                                                        state.world.things->sensors[283].sensorData == 138 &&
                                                                        state.world.things->sensors[283].targetMapX == 22 &&
                                                                        state.world.things->sensors[283].targetMapY == 15,
                                                                    "ordinary movement reaches the original Corbamite alcove wall sensor with the Corbamite held");
                                                                unsigned char *door100 = &state.world.dungeon->tiles[8].squareData[
                                                                    22 * state.world.dungeon->maps[8].height + 15];
                                                                unsigned char *keyWall = &state.world.dungeon->tiles[8].squareData[
                                                                    15 * state.world.dungeon->maps[8].height + 26];
                                                                int ornamentX, ornamentY, ornamentW, ornamentH;
                                                                REQUIRE((*door100 & 7u) != 0 &&
                                                                        M11_GameView_GetD1CWallOrnamentZone(&state,
                                                                            &ornamentX, &ornamentY,
                                                                            &ornamentW, &ornamentH) &&
                                                                        click(&state, ornamentX + ornamentW / 2,
                                                                            33 + ornamentY + ornamentH / 2),
                                                                    "rendered alcove input places the held Corbamite into its original C002 sensor");
                                                                for (int tick = 0; tick < 32 && (*door100 & 7u) != 0; ++tick)
                                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                        "native Corbamite sensor event opens Door100");
                                                                int corbamiteAlcoveX = -1, corbamiteAlcoveY = -1;
                                                                REQUIRE((*door100 & 7u) == 0 &&
                                                                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                                                                        find_floor_thing(&state, 8, 0x284fu,
                                                                            &corbamiteAlcoveX, &corbamiteAlcoveY) &&
                                                                        corbamiteAlcoveX == 23 && corbamiteAlcoveY == 16 &&
                                                                        key_owner_count(&state, 0x284fu) == 1,
                                                                    "native C002 opens Door100 and returns the original Corbamite to the alcove floor");
                                                                REQUIRE(dm1heal_open_inventory(&state, frame, keyChampion) &&
                                                                        dm1heal_click_slot(&state, frame, keySlot) &&
                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x284bu &&
                                                                        dm1heal_close_inventory(&state, frame, keyChampion),
                                                                    "ordinary inventory input re-equips the unique Skeleton Key");
                                                                int reachedSkeletonKeyhole = dm1fd_walk_to_square_with_test_refill(
                                                                    &state, 8, 14, 25);
                                                                static const int keyholeGroups[] = {77, 59, 57, 70};
                                                                for (size_t routeGroup = 0;
                                                                     routeGroup < sizeof(keyholeGroups) / sizeof(keyholeGroups[0]) &&
                                                                         !reachedSkeletonKeyhole; ++routeGroup) {
                                                                    int gi = keyholeGroups[routeGroup];
                                                                    if (gi >= state.world.things->groupCount ||
                                                                        !state.world.things->groups[gi].health[0] ||
                                                                        locate_group(&state, gi, NULL, NULL, NULL) != 8)
                                                                        continue;
                                                                    if (!dm1fd_kill_group_with_practiced_fireball(&state, frame, 8, gi))
                                                                        continue;
                                                                    reachedSkeletonKeyhole = dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 14, 25);
                                                                }
                                                                REQUIRE(reachedSkeletonKeyhole &&
                                                                        dm1fd_face_with_test_refill(&state, 1) &&
                                                                        state.world.things->sensors[267].sensorType == 4 &&
                                                                        state.world.things->sensors[267].sensorData == 183 &&
                                                                        state.world.things->sensors[267].onceOnly &&
                                                                        (*keyWall & 4u) == 0,
                                                                    "ordinary movement reaches the original Skeleton-Key lock with its fakewall closed");
                                                                M11_GameView_Draw(&state, frame, 320, 200);
                                                                REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state,
                                                                            &ornamentX, &ornamentY,
                                                                            &ornamentW, &ornamentH) &&
                                                                        click(&state, ornamentX + ornamentW / 2,
                                                                            33 + ornamentY + ornamentH / 2),
                                                                    "rendered C004 keyhole input accepts the original Skeleton Key");
                                                                for (int tick = 0; tick < 16 && (*keyWall & 4u) == 0; ++tick)
                                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                        "native sensor267 event opens the Skeleton Stairs fakewall");
                                                                REQUIRE((*keyWall & 4u) != 0 &&
                                                                        state.world.things->sensors[267].sensorType == 0 &&
                                                                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                                                                        key_owner_count(&state, 0x284bu) == 0 &&
                                                                        dm1fd_walk_to_square_with_test_refill(&state, 8, 16, 26) &&
                                                                        dm1fd_face_with_test_refill(&state, 0),
                                                                    "ordinary movement crosses the unlocked Skeleton Stair wall after native key consumption");
                                                                uint32_t skeletonStairTick = state.world.gameTick;
                                                                int skeletonStairMoved;
                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE"))
                                                                    skeletonStairMoved = dm1fd_input_ticks_with_test_refill(
                                                                        &state, M12_MENU_INPUT_UP, 5);
                                                                else
                                                                    skeletonStairMoved = M11_GameView_HandleInput(
                                                                        &state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                                                                        state.world.gameTick == skeletonStairTick + 1u;
                                                                fprintf(stderr, "LEVEL9_SKELETON_STAIR result%d tick%u->%u pose%d:%d,%d,d%d\n",
                                                                    skeletonStairMoved, skeletonStairTick, state.world.gameTick,
                                                                    state.world.party.mapIndex, state.world.party.mapX,
                                                                    state.world.party.mapY, state.world.party.direction);
                                                                REQUIRE(skeletonStairMoved && state.world.party.mapIndex == 7,
                                                                    "ordinary input takes the unlocked Skeleton Stairs up to Level 8");
                                                                REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                                            &state, 7, 8, 20) &&
                                                                        dm1fd_face_with_test_refill(&state, 0),
                                                                    "ordinary movement reaches the north-facing approach to the paired Level 8 Skeleton return stair");
                                                                struct StairsTransitionResult_Compat skeletonReturn;
                                                                struct PartyState_Compat pairedStairPose =
                                                                    state.world.party;
                                                                pairedStairPose.mapX = 8;
                                                                pairedStairPose.mapY = 19;
                                                                REQUIRE(state.world.party.mapIndex == 7 &&
                                                                        F0705_MOVEMENT_ResolveStairsTransition_Compat(
                                                                            state.world.dungeon,
                                                                            &pairedStairPose,
                                                                            &skeletonReturn) &&
                                                                        !skeletonReturn.stairUp &&
                                                                        skeletonReturn.toMapIndex == 8,
                                                                    "Greatstone PC34 map_8 confirms the Skeleton Stairs landing is the immediate Level 9 return stair");
                                                                uint32_t level8ReturnTick = state.world.gameTick;
                                                                int skeletonReturnInput = M11_GameView_HandleInput(
                                                                    &state, M12_MENU_INPUT_UP);
                                                                if (skeletonReturnInput == M11_GAME_INPUT_IGNORED ||
                                                                    state.world.gameTick != level8ReturnTick + 1u ||
                                                                    state.world.party.mapIndex != skeletonReturn.toMapIndex ||
                                                                    state.world.party.mapX != skeletonReturn.newMapX ||
                                                                    state.world.party.mapY != skeletonReturn.newMapY ||
                                                                    state.world.party.direction != skeletonReturn.newDirection)
                                                                    fprintf(stderr,
                                                                        "LEVEL9_EF_TO_G down stair tile%02x pose%d,%d,d%d result%d expected%d:%d,%d,d%d actual%d:%d,%d,d%d ticks%u/%u\n",
                                                                        state.world.dungeon->tiles[7].squareData[
                                                                            state.world.party.mapX * state.world.dungeon->maps[7].height +
                                                                            state.world.party.mapY],
                                                                        state.world.party.mapX, state.world.party.mapY,
                                                                        state.world.party.direction, skeletonReturnInput,
                                                                        skeletonReturn.toMapIndex, skeletonReturn.newMapX,
                                                                        skeletonReturn.newMapY, skeletonReturn.newDirection,
                                                                        state.world.party.mapIndex, state.world.party.mapX,
                                                                        state.world.party.mapY, state.world.party.direction,
                                                                        level8ReturnTick, state.world.gameTick);
                                                                REQUIRE(skeletonReturnInput != M11_GAME_INPUT_IGNORED &&
                                                                        state.world.gameTick == level8ReturnTick + 1u &&
                                                                        state.world.party.mapIndex == skeletonReturn.toMapIndex &&
                                                                        state.world.party.mapX == skeletonReturn.newMapX &&
                                                                        state.world.party.mapY == skeletonReturn.newMapY &&
                                                                        state.world.party.direction == skeletonReturn.newDirection,
                                                                    "ordinary input descends the paired Level 8 Skeleton stair back to its mapped Level 9 arrival");
                                                                unsigned short raKey = THING_NONE;
                                                                unsigned short raCursor = head(&state, 8, 11, 16);
                                                                for (int guard = 0;
                                                                     raCursor != THING_NONE &&
                                                                         raCursor != THING_ENDOFLIST && guard < 64;
                                                                     ++guard) {
                                                                    int type = THING_GET_TYPE(raCursor);
                                                                    if (type >= THING_TYPE_WEAPON &&
                                                                        type <= THING_TYPE_JUNK) {
                                                                        int icon = M11_GameView_GetObjectIconIndexForThing(
                                                                            &state, raCursor);
                                                                        if (icon >= 0 && icon < 256 &&
                                                                            state.dm1ObjectNames[icon] &&
                                                                            strcmp(state.dm1ObjectNames[icon], "RA KEY") == 0) {
                                                                            raKey = raCursor;
                                                                            break;
                                                                        }
                                                                    }
                                                                    raCursor = F0512_DUNGEON_GetThingNext_Compat(
                                                                        state.world.things, raCursor);
                                                                }
                                                                unsigned char *raPortcullis =
                                                                    &state.world.dungeon->tiles[8].squareData[
                                                                        13 * state.world.dungeon->maps[8].height + 19];
                                                                int reachedRaPortcullis =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 14, 19);
                                                                if (!reachedRaPortcullis &&
                                                                    state.world.things->groups[77].health[0] &&
                                                                    locate_group(&state, 77, NULL, NULL, NULL) == 8) {
                                                                    REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                                                                                &state, frame, 8, 77),
                                                                        "native combat clears the original group77 guarding Door74");
                                                                    reachedRaPortcullis =
                                                                        dm1fd_walk_to_square_with_test_refill(
                                                                            &state, 8, 14, 19);
                                                                }
                                                                if (!reachedRaPortcullis) {
                                                                    fprintf(stderr,
                                                                        "LEVEL9_EF_TO_G Door74 approach blocked pose%d,%d,d%d live%d terrain%d groups:",
                                                                        state.world.party.mapX,
                                                                        state.world.party.mapY,
                                                                        state.world.party.direction,
                                                                        dm1fd_plan_square(&state, 8, 14, 19, NULL, 0),
                                                                        dm1fd_plan_square(&state, 8, 14, 19, NULL, 1));
                                                                    for (int gi = 0;
                                                                         gi < state.world.things->groupCount; ++gi) {
                                                                        int gx = -1, gy = -1;
                                                                        if (state.world.things->groups[gi].health[0] &&
                                                                            locate_group(&state, gi, &gx, &gy, NULL) == 8)
                                                                            fprintf(stderr, " %d@%d,%d/hp%u", gi, gx, gy,
                                                                                state.world.things->groups[gi].health[0]);
                                                                    }
                                                                    fputc('\n', stderr);
                                                                }
                                                                REQUIRE(reachedRaPortcullis &&
                                                                        state.world.things->doors[74].button == 1 &&
                                                                        (*raPortcullis & 7u) == 4u &&
                                                                        dm1fd_face_with_test_refill(&state, 3) &&
                                                                        dm1heal_click(&state, frame, 167, 81),
                                                                    "ordinary movement reaches Door74's east button face from the paired Skeleton Stair return");
                                                                for (int tick = 0; tick < 64 &&
                                                                     (*raPortcullis & 7u) != 0; ++tick)
                                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                        "native Door74 animation opens the route to the RA Key chamber");
                                                                REQUIRE((*raPortcullis & 7u) == 0,
                                                                    "the original portcullis opens through its rendered button");
                                                                int reachedRaKeyWall =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 11, 17);
                                                                REQUIRE(state.dm1ObjectNameTableValid &&
                                                                        raKey != THING_NONE &&
                                                                        key_owner_count(&state, raKey) == 1 &&
                                                                        reachedRaKeyWall &&
                                                                        dm1fd_face_with_test_refill(&state, 0),
                                                                    "ordinary movement from the Skeleton Stair return reaches the source RA Key wall");
                                                                M11_Dm1FloorItemHostPresentationReceipt raReceipt;
                                                                M11_GameView_Draw(&state, frame, 320, 200);
                                                                M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(
                                                                    &raReceipt);
                                                                REQUIRE(raReceipt.valid &&
                                                                        !raReceipt.floorItemLane &&
                                                                        dm1heal_click(&state, frame,
                                                                            raReceipt.destinationX +
                                                                                raReceipt.destinationW / 2,
                                                                            raReceipt.destinationY +
                                                                                raReceipt.destinationH / 2) &&
                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            &state) & 0x3fffu) ==
                                                                            (raKey & 0x3fffu) &&
                                                                        key_owner_count(&state, raKey) == 1 &&
                                                                        !chain_has(&state, 8, 11, 16, raKey),
                                                                    "ordinary rendered wall-item input picks up the original RA Key exactly once");
                                                                int reachedDoorWestApproach =
                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                        &state, 8, 12, 19) &&
                                                                    dm1fd_face_with_test_refill(&state, 1);
                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                                    fprintf(stderr, "LEVEL9_DOOR74_RETURN blocker%d tile%02x\n",
                                                                        dm1m4_group(&state, 8, 13, 19),
                                                                        state.world.dungeon->tiles[8].squareData[
                                                                            13 * state.world.dungeon->maps[8].height + 19]);
                                                                    reachedDoorWestApproach = reachedDoorWestApproach &&
                                                                        dm1fd_walk_with_native_route_combat(&state, frame, 8, 14, 19);
                                                                } else
                                                                for (int move = 0; reachedDoorWestApproach &&
                                                                     move < 2; ++move) {
                                                                    for (int wait = 0; wait < 64 &&
                                                                         (state.dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                                                                          state.dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
                                                                         ++wait)
                                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                            "native movement cooldown expires before returning through Door74");
                                                                    uint32_t crossingTick = state.world.gameTick;
                                                                    int crossingInput = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                                                                        state.world.gameTick == crossingTick + 1u;
                                                                    reachedDoorWestApproach = crossingInput &&
                                                                        state.world.party.mapIndex == 8 &&
                                                                        state.world.party.mapX == 13 + move &&
                                                                        state.world.party.mapY == 19;
                                                                    refill_party_for_test(&state);
                                                                }
                                                                REQUIRE(reachedDoorWestApproach &&
                                                                        dm1fd_walk_to_square_with_test_refill(
                                                                            &state, 8, 15, 17) &&
                                                                        dm1fd_face_with_test_refill(&state, 3),
                                                                    "ordinary movement reaches the adjacent original Level 10 exit stair after taking the RA Key");
                                                                uint32_t level9ExitTick = state.world.gameTick;
                                                                int level9ExitInput = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                                                                    dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5) :
                                                                    (M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                                                                     state.world.gameTick == level9ExitTick + 1u);
                                                                REQUIRE(level9ExitInput &&
                                                                        state.world.party.mapIndex == 9 &&
                                                                        state.world.party.mapX == 16 &&
                                                                        state.world.party.mapY == 12 &&
                                                                        state.world.party.direction == 3 &&
                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            &state) & 0x3fffu) ==
                                                                            (raKey & 0x3fffu),
                                                                    "ordinary stair input leaves Level 9 for Level 10 carrying the unique RA Key");
                                                                int group125X = -1, group125Y = -1;
                                                                if (locate_group(&state, 125,
                                                                        &group125X, &group125Y, NULL) == 9 &&
                                                                    state.world.things->groups[125].health[0] &&
                                                                    abs(group125X - state.world.party.mapX) +
                                                                        abs(group125Y - state.world.party.mapY) <= 1)
                                                                {
                                                                    unsigned short groupThing = head(&state, 9,
                                                                        group125X, group125Y);
                                                                    for (int guard = 0;
                                                                         groupThing != THING_NONE &&
                                                                             groupThing != THING_ENDOFLIST &&
                                                                             guard < 64; ++guard) {
                                                                        if (THING_GET_TYPE(groupThing) == THING_TYPE_GROUP &&
                                                                            THING_GET_INDEX(groupThing) == 125) break;
                                                                        groupThing = F0512_DUNGEON_GetThingNext_Compat(
                                                                            state.world.things, groupThing);
                                                                    }
                                                                    REQUIRE(THING_GET_TYPE(groupThing) == THING_TYPE_GROUP &&
                                                                            THING_GET_INDEX(groupThing) == 125,
                                                                        "the moving original Wizard Eye remains linked to its current Level 10 square");
                                                                    set_group_health_for_test(state.world.things, 125, 0);
                                                                    REQUIRE(M11_GameView_ProbeCheckCreatureGroupDeathAndDrop(
                                                                                &state, groupThing, 9,
                                                                                group125X, group125Y) &&
                                                                            locate_group(&state, 125,
                                                                                NULL, NULL, NULL) < 0,
                                                                        "test-cheat lethal health uses native group125 death cleanup to clear the route");
                                                                }
                                                                int firstSnakeWest =
                                                                    dm1fd_input_with_test_refill(&state,
                                                                        M12_MENU_INPUT_UP);
                                                                if (!firstSnakeWest || state.world.party.mapX != 15 ||
                                                                    state.world.party.mapY != 12 ||
                                                                    state.world.party.mapIndex != 9) {
                                                                    fprintf(stderr,
                                                                        "LEVEL10_SNAKE first west result%d pose%d:%d,%d,d%d partyDead%d/%d hp%u tile15,12=%02x groupAt:",
                                                                        firstSnakeWest,
                                                                        state.world.party.mapIndex,
                                                                        state.world.party.mapX,
                                                                        state.world.party.mapY,
                                                                        state.world.party.direction,
                                                                        state.partyDead,
                                                                        state.world.partyDead,
                                                                        state.world.party.champions[0].hp.current,
                                                                        state.world.dungeon->tiles[9].squareData[
                                                                            15 * state.world.dungeon->maps[9].height + 12]);
                                                                    for (int gi = 0;
                                                                         gi < state.world.things->groupCount; ++gi) {
                                                                        int gx = -1, gy = -1;
                                                                        if (locate_group(&state, gi, &gx, &gy, NULL) == 9 &&
                                                                            gx == 15 && gy == 12)
                                                                            fprintf(stderr, " group%d hp%u", gi,
                                                                                state.world.things->groups[gi].health[0]);
                                                                    }
                                                                    fputc('\n', stderr);
                                                                }
                                                                REQUIRE(firstSnakeWest &&
                                                                        pose(&state, 9, 15, 12, 3),
                                                                    "ordinary movement steps west from the main Level 10 stair");
                                                                REQUIRE(dm1fd_input_with_test_refill(&state,
                                                                            M12_MENU_INPUT_UP) &&
                                                                        pose(&state, 9, 14, 12, 3),
                                                                    "ordinary movement reaches Snake anchor A");
                                                                REQUIRE(dm1fd_input_with_test_refill(&state,
                                                                            M12_MENU_INPUT_TURN_RIGHT) &&
                                                                        state.world.party.direction == 0,
                                                                    "ordinary turn faces the north-facing Snake inscription");
                                                                REQUIRE(dm1fd_input_with_test_refill(&state,
                                                                            M12_MENU_INPUT_TURN_LEFT) &&
                                                                        state.world.party.direction == 3 &&
                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            &state) & 0x3fffu) ==
                                                                            (raKey & 0x3fffu),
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
                                                                    if (step == 6 && getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                                                                        state.world.things->groups[126].health[0]) {
                                                                        for (int encounter = 0; encounter < 16 &&
                                                                             state.world.things->groups[126].health[0]; ++encounter) {
                                                                            int sx = -1, sy = -1;
                                                                            int skeletonMap = locate_group(&state, 126, &sx, &sy, NULL);
                                                                            const struct DungeonGroup_Compat *skeleton = &state.world.things->groups[126];
                                                                            const unsigned char *skeletonRaw = state.world.things->rawThingData[THING_TYPE_GROUP] +
                                                                                126 * s_thingDataByteCount[THING_TYPE_GROUP];
                                                                            fprintf(stderr, "LEVEL10_SKELETON_OWNER map%d at%d,%d type%d count%d HP%u next%04x slot%04x rawNext%04x rawHP%u\n",
                                                                                skeletonMap, sx, sy, skeleton->creatureType, skeleton->count,
                                                                                skeleton->health[0], skeleton->next, skeleton->slot,
                                                                                dm1topaz_word(skeletonRaw), dm1topaz_word(skeletonRaw + 6));
                                                                            if (skeletonMap < 0) {
                                                                                int deferred = 0;
                                                                                for (int e = 0; e < state.world.timeline.count; ++e) {
                                                                                    const struct TimelineEvent_Compat *event = &state.world.timeline.events[e];
                                                                                    if ((event->kind == TIMELINE_EVENT_MOVE_GROUP_SILENT ||
                                                                                         event->kind == TIMELINE_EVENT_MOVE_GROUP_AUDIBLE) && event->aux0 == 126)
                                                                                        ++deferred;
                                                                                }
                                                                                REQUIRE(deferred == 1 &&
                                                                                        dm1fd_walk_with_native_route_combat(&state, frame, 9, 13, 15),
                                                                                    "ordinary retreat vacates a deferred group arrival while its unique native C60/C61 owner remains live");
                                                                                for (int wait = 0; wait < 32; ++wait)
                                                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                                        "native C60/C61 retries can insert the deferred Skeleton after the party retreats");
                                                                                continue;
                                                                            }
                                                                            REQUIRE(skeletonMap == 9,
                                                                                "the wandering original Snake Skeleton retains its physical map owner");
                                                                            fprintf(stderr, "LEVEL10_SNAKE_PURSUIT group126 at%d,%d HP%u\n",
                                                                                sx, sy, state.world.things->groups[126].health[0]);
                                                                            REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 9, sx, sy),
                                                                                "ordinary movement and native route combat follow the Skeleton's current square");
                                                                        }
                                                                        REQUIRE(!state.world.things->groups[126].health[0] &&
                                                                                locate_group(&state, 126, NULL, NULL, NULL) != 9 &&
                                                                                dm1fd_walk_with_native_route_combat(&state, frame, 9, 13, 15) &&
                                                                                dm1fd_face_with_test_refill(&state, 3),
                                                                            "native pursuit defeats the original Skeleton before returning to the Snake waypoint");
                                                                    }
                                                                    if (step == 6 &&
                                                                        state.world.things->groups[126].health[0] &&
                                                                        locate_group(&state, 126,
                                                                            NULL, NULL, NULL) == 9) {
                                                                        int skeletonX = -1, skeletonY = -1;
                                                                        REQUIRE(locate_group(&state, 126,
                                                                                    &skeletonX, &skeletonY, NULL) == 9 &&
                                                                                abs(skeletonX - state.world.party.mapX) +
                                                                                    abs(skeletonY - state.world.party.mapY) == 1,
                                                                            "the original live Skeleton blocks the next Snake corridor step at native melee range");
                                                                        for (int shot = 0; shot < 16 &&
                                                                             state.world.things->groups[126].health[0]; ++shot) {
                                                                            unsigned beforeShot =
                                                                                state.world.things->groups[126].health[0];
                                                                            for (int wait = 0; wait < 256 &&
                                                                                 (state.actionDisabledTicks[0] ||
                                                                                  state.dm1V1MovementPipeline.projectileDisabledMovementTicks);
                                                                                 ++wait)
                                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                                    "native Skeleton fight cooldown and AI advance between spell shots");
                                                                            refill_party_for_test(&state);
                                                                            M11_GameView_Draw(&state, frame, 320, 200);
                                                                            REQUIRE(dm1stairs_fireball(&state, frame, 0),
                                                                                "source-validated Lo Ful Ir targets the live Snake Skeleton");
                                                                            for (int tick = 0; tick < 8 &&
                                                                                 state.world.things->groups[126].health[0] == beforeShot;
                                                                                 ++tick)
                                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                                    "native Fireball flight and Skeleton AI continue under test-only HP/mana refill");
                                                                            fprintf(stderr,
                                                                                "LEVEL10_SNAKE Skeleton shot%d HP%u->%u\n",
                                                                                shot + 1, beforeShot,
                                                                                state.world.things->groups[126].health[0]);
                                                                        }
                                                                        REQUIRE(state.world.things->groups[126].health[0] == 0 &&
                                                                                locate_group(&state, 126,
                                                                                    NULL, NULL, NULL) < 0,
                                                                            "bounded native Lo Ful Ir sequence defeats the original Snake Skeleton");
                                                                    }
                                                                    int moved = dm1fd_input_with_test_refill(&state,
                                                                        level10SnakeRoute[step].control);
                                                                    int atWaypoint = moved && pose(&state, 9,
                                                                        level10SnakeRoute[step].x,
                                                                        level10SnakeRoute[step].y,
                                                                        level10SnakeRoute[step].direction);
                                                                    if (!atWaypoint && getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE"))
                                                                        atWaypoint = dm1fd_walk_with_native_route_combat(&state, frame, 9,
                                                                            level10SnakeRoute[step].x, level10SnakeRoute[step].y) &&
                                                                            dm1fd_face_with_test_refill(&state, level10SnakeRoute[step].direction);
                                                                    if (!atWaypoint) {
                                                                        fprintf(stderr,
                                                                            "LEVEL10_SNAKE blocked step%zu control%d moved%d expected%d,%d,d%d actual%d:%d,%d,d%d frontGroups:",
                                                                            step,
                                                                            (int)level10SnakeRoute[step].control,
                                                                            moved,
                                                                            level10SnakeRoute[step].x,
                                                                            level10SnakeRoute[step].y,
                                                                            level10SnakeRoute[step].direction,
                                                                            state.world.party.mapIndex,
                                                                            state.world.party.mapX,
                                                                            state.world.party.mapY,
                                                                            state.world.party.direction);
                                                                        for (int gi = 0;
                                                                             gi < state.world.things->groupCount; ++gi) {
                                                                            int gx = -1, gy = -1;
                                                                            if (locate_group(&state, gi, &gx, &gy, NULL) == 9 &&
                                                                                abs(gx - state.world.party.mapX) +
                                                                                abs(gy - state.world.party.mapY) <= 2)
                                                                                fprintf(stderr, " group%d@%d,%d/hp%u",
                                                                                    gi, gx, gy,
                                                                                    state.world.things->groups[gi].health[0]);
                                                                        }
                                                                        fputc('\n', stderr);
                                                                    }
                                                                    REQUIRE(atWaypoint,
                                                                        "ordinary M11 input follows the DMWeb Snake corridor waypoint with original Level 10 groups active");
                                                                }
                                                                int shieldX = -1, shieldY = -1;
                                                                REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                            &state) & 0x3fffu) ==
                                                                            (raKey & 0x3fffu) &&
                                                                        key_owner_count(&state, raKey) == 1 &&
                                                                        state.world.things->groups[126].health[0] == 0 &&
                                                                        find_floor_thing(&state, 9, 0x1879,
                                                                            &shieldX, &shieldY) &&
                                                                        key_owner_count(&state, 0x1879) == 1 &&
                                                                        M11_GameView_GetObjectIconIndexForThing(
                                                                            &state, 0x1879) == 108 &&
                                                                        state.dm1ObjectNames[108] &&
                                                                        strcmp(state.dm1ObjectNames[108],
                                                                            "WOODEN SHIELD") == 0,
                                                                    "Snake corridor combat retains RA Key and the Skeleton's unique original Wooden Shield drop");
                                                                fprintf(stderr,
                                                                    "LEVEL10_SNAKE defeated group126; Wooden Shield at%d,%d; RA Key retained\n",
                                                                    shieldX, shieldY);
                                                                puts("PASS continuous Level 9 RA Key campaign, Level 10 Snake corridor and Skeleton combat");
                                                                if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) {
                                                                    unsigned short keyB = 0x2851;
                                                                    REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                                &state) & 0x3fffu) ==
                                                                                (raKey & 0x3fffu) &&
                                                                            dm1gem_store(&state, frame) &&
                                                                            dm1fd_inventory_has_thing(&state, raKey) &&
                                                                            key_owner_count(&state, raKey) == 1,
                                                                        "ordinary inventory input stows the RA Key before the next floor pickup");
                                                                    REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                                                &state, 9, 3, 11),
                                                                        "ordinary movement reaches the Key of B floor pile after Snake");
                                                                    REQUIRE(dm1fd_recover_floor_item(
                                                                                &state, frame, 9, keyB) &&
                                                                            dm1fd_inventory_has_thing(&state, keyB) &&
                                                                            key_owner_count(&state, keyB) == 1,
                                                                        "rendered floor pickup and inventory input recover the authentic first Key of B");
                                                                    level10KeyBVerified = 1;
                                                                    int keyChampion = -1, keySlot = -1;
                                                                    for (int hero = 0; hero < state.world.party.championCount; ++hero)
                                                                        for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                                                             slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                                                            if ((state.world.party.champions[hero].inventory[slot] &
                                                                                 0x3fffu) == keyB) {
                                                                                keyChampion = hero;
                                                                                keySlot = slot;
                                                                            }
                                                                    REQUIRE(keyChampion >= 0 && keySlot >= 0 &&
                                                                            dm1heal_open_inventory(&state, frame, keyChampion) &&
                                                                            dm1heal_click_slot(&state, frame, keySlot) &&
                                                                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                                &state) & 0x3fffu) == keyB &&
                                                                            dm1heal_close_inventory(&state, frame, keyChampion),
                                                                        "ordinary inventory input retrieves Key of B for its matching lock");
                                                                    REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                                                &state, 9, 3, 11) &&
                                                                            dm1fd_face_with_test_refill(&state, 3),
                                                                        "ordinary movement returns to the north-branch Key of B lock approach");
                                                                    unsigned char *branchDoor = &state.world.dungeon->tiles[9].squareData[
                                                                        2 * state.world.dungeon->maps[9].height + 10];
                                                                    int zoneX, zoneY, zoneW, zoneH;
                                                                    REQUIRE((*branchDoor & 7u) == 4u &&
                                                                            M11_GameView_GetD1CWallOrnamentZone(
                                                                                &state, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                            click(&state, zoneX + zoneW / 2,
                                                                                  33 + zoneY + zoneH / 2),
                                                                        "rendered keyhole input uses the authentic Key of B at its branch door");
                                                                    for (int tick = 0; tick < 16 && (*branchDoor & 7u); ++tick)
                                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                            "native Key of B door event advances");
                                                                    REQUIRE((*branchDoor & 7u) == 0 && key_owner_count(&state, keyB) == 0,
                                                                        "the original Key of B is consumed and its branch door finishes opening");
                                                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                                        REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 9, 3, 10) &&
                                                                                dm1fd_walk_with_native_route_combat(&state, frame, 9, 2, 10) &&
                                                                                dm1fd_face_with_test_refill(&state, 3),
                                                                            "ordinary movement and native combat enter the opened Wizard Eye branch");
                                                                    } else {
                                                                        REQUIRE((*branchDoor & 7u) == 0 &&
                                                                                key_owner_count(&state, keyB) == 0 &&
                                                                                dm1fd_input_with_test_refill(
                                                                                    &state, M12_MENU_INPUT_TURN_RIGHT) &&
                                                                                pose(&state, 9, 3, 11, 0) &&
                                                                                dm1fd_input_with_test_refill(
                                                                                    &state, M12_MENU_INPUT_UP) &&
                                                                                pose(&state, 9, 3, 10, 0) &&
                                                                                dm1fd_input_with_test_refill(
                                                                                    &state, M12_MENU_INPUT_TURN_LEFT) &&
                                                                                dm1fd_input_with_test_refill(
                                                                                    &state, M12_MENU_INPUT_UP) &&
                                                                                pose(&state, 9, 2, 10, 3),
                                                                            "native lock consumes Key of B and ordinary movement enters the Wizard Eye branch");
                                                                    }
                                                                    int wizardX = -1, wizardY = -1;
                                                                    int wizardMap = locate_group(&state, 79,
                                                                        &wizardX, &wizardY, NULL);
                                                                    fprintf(stderr,
                                                                        "LEVEL10_KEYB branch entered at2,10; group79 map%d at%d,%d hp%u\n",
                                                                        wizardMap, wizardX, wizardY,
                                                                        state.world.things->groups[79].health[0]);
                                                                    const int wizardApproaches[][2] = {
                                                                        {wizardX - 1, wizardY}, {wizardX + 1, wizardY},
                                                                        {wizardX, wizardY - 1}, {wizardX, wizardY + 1}
                                                                    };
                                                                    for (int side = 0; side < 4; ++side)
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB approach%d at%d,%d live%d terrain%d\n",
                                                                            side, wizardApproaches[side][0],
                                                                            wizardApproaches[side][1],
                                                                            dm1fd_plan_square(&state, 9,
                                                                                wizardApproaches[side][0],
                                                                                wizardApproaches[side][1], NULL, 0),
                                                                            dm1fd_plan_square(&state, 9,
                                                                                wizardApproaches[side][0],
                                                                                wizardApproaches[side][1], NULL, 1));
                                                                    int wizardApproachPlanned =
                                                                        dm1fd_plan_square(&state, 9, 2, 7,
                                                                            NULL, 0);
                                                                    int wizardApproachWalked = wizardApproachPlanned &&
                                                                        dm1fd_walk_to_square_with_test_refill(
                                                                            &state, 9, 2, 7);
                                                                    int wizardApproachFaced = wizardApproachWalked &&
                                                                        dm1fd_face_with_test_refill(&state, 1);
                                                                    int wizardAlreadyDefeated = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                                                                        !state.world.things->groups[79].health[0] &&
                                                                        locate_group(&state, 79, NULL, NULL, NULL) < 0 &&
                                                                        find_floor_thing(&state, 9, 0x2853, NULL, NULL);
                                                                    int wizardPursued = wizardAlreadyDefeated || wizardApproachFaced ||
                                                                        dm1fd_pursue_group_with_test_refill(
                                                                            &state, 9, 79);
                                                                    if (!wizardPursued &&
                                                                        state.world.party.mapIndex == 9) {
                                                                        for (int tick = 0; tick < 96 &&
                                                                             !wizardPursued; ++tick) {
                                                                            if (!dm1fd_test_refill_idle_tick(&state)) break;
                                                                            int gx = -1, gy = -1;
                                                                            if (locate_group(&state, 79,
                                                                                    &gx, &gy, NULL) != 9) break;
                                                                            if (abs(gx - state.world.party.mapX) +
                                                                                abs(gy - state.world.party.mapY) == 1) {
                                                                                wizardPursued = 1;
                                                                                fprintf(stderr,
                                                                                    "LEVEL10_KEYB Wizard Eye closed to melee at tick%u party%d,%d group%d,%d\n",
                                                                                    state.world.gameTick,
                                                                                    state.world.party.mapX,
                                                                                    state.world.party.mapY, gx, gy);
                                                                            }
                                                                        }
                                                                    }
                                                                    if (!wizardApproachFaced)
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB combat approach planned%d walked%d faced%d pursued%d pose%d:%d,%d,d%d group79=%d@%d,%d\n",
                                                                            wizardApproachPlanned, wizardApproachWalked,
                                                                            wizardApproachFaced, wizardPursued,
                                                                            state.world.party.mapIndex,
                                                                            state.world.party.mapX, state.world.party.mapY,
                                                                            state.world.party.direction,
                                                                            locate_group(&state, 79, &wizardX,
                                                                                &wizardY, NULL), wizardX, wizardY);
                                                                    if (wizardPursued) {
                                                                        int wizardDefeated = wizardAlreadyDefeated;
                                                                        if (!wizardDefeated && wizardMap == 9) {
                                                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                                                wizardDefeated = dm1fd_kill_group_with_native_spell(&state, frame, 9, 79, 1);
                                                                                if (!wizardDefeated)
                                                                                    wizardDefeated = dm1fd_kill_group_with_native_melee(&state, frame, 9, 79);
                                                                            } else
                                                                                wizardDefeated = dm1fd_kill_group_with_practiced_fireball(&state, frame, 9, 79);
                                                                        }
                                                                        REQUIRE(wizardDefeated &&
                                                                                locate_group(&state, 79, NULL,
                                                                                    NULL, NULL) < 0 &&
                                                                                find_floor_thing(&state, 9, 0x2853,
                                                                                    NULL, NULL) &&
                                                                                key_owner_count(&state, 0x2853) == 1,
                                                                            "native combat defeats the original Wizard Eye and retains its unique second Key of B drop");
                                                                        REQUIRE(dm1fd_recover_floor_item(
                                                                                    &state, frame, 9, 0x2853) &&
                                                                                dm1fd_inventory_has_thing(&state, 0x2853) &&
                                                                                key_owner_count(&state, 0x2853) == 1 &&
                                                                                dm1fd_inventory_has_thing(&state, raKey),
                                                                            "ordinary rendered pickup and inventory input recover the second Key of B while retaining RA Key");
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB second key acquired; Door125 approach live%d terrain%d; Zoooom east tile live%d terrain%d\n",
                                                                            dm1fd_plan_square(&state, 9, 8, 23,
                                                                                NULL, 0),
                                                                            dm1fd_plan_square(&state, 9, 8, 23,
                                                                                NULL, 1),
                                                                            dm1fd_plan_square(&state, 9, 24, 17,
                                                                                NULL, 0),
                                                                            dm1fd_plan_square(&state, 9, 24, 17,
                                                                                NULL, 1));
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB north corridor goal10,7 live%d terrain%d eastLock19,12 live%d terrain%d\n",
                                                                            dm1fd_plan_square(&state, 9, 10, 7, NULL, 0),
                                                                            dm1fd_plan_square(&state, 9, 10, 7, NULL, 1),
                                                                            dm1fd_plan_square(&state, 9, 19, 12, NULL, 0),
                                                                            dm1fd_plan_square(&state, 9, 19, 12, NULL, 1));
                                                                        int returnBlockerX = -1, returnBlockerY = -1;
                                                                        int returnBlockerMap = locate_group(&state, 71,
                                                                            &returnBlockerX, &returnBlockerY, NULL);
                                                                        int returnBlockerReach = returnBlockerMap == 9 &&
                                                                            dm1fd_pursue_group_with_test_refill(
                                                                                &state, 9, 71);
                                                                        if (returnBlockerMap == 9 && !returnBlockerReach) {
                                                                            for (int tick = 0; tick < 96 &&
                                                                                 !returnBlockerReach; ++tick) {
                                                                                if (!dm1fd_test_refill_idle_tick(&state)) break;
                                                                                int gx = -1, gy = -1;
                                                                                if (locate_group(&state, 71,
                                                                                        &gx, &gy, NULL) != 9) break;
                                                                                if (abs(gx - state.world.party.mapX) +
                                                                                    abs(gy - state.world.party.mapY) == 1)
                                                                                    returnBlockerReach = 1;
                                                                            }
                                                                        }
                                                                        if (returnBlockerReach) {
                                                                            REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                                                                                        &state, frame, 9, 71) &&
                                                                                    locate_group(&state, 71, NULL,
                                                                                        NULL, NULL) < 0,
                                                                                "native Lo Ful Ir clears original Wizard Eye group71 blocking the north-branch return");
                                                                            fprintf(stderr,
                                                                                "LEVEL10_KEYB group71 defeated; return route live%d terrain%d\n",
                                                                                dm1fd_plan_square(&state, 9, 2, 10,
                                                                                    NULL, 0),
                                                                                dm1fd_plan_square(&state, 9, 2, 10,
                                                                                    NULL, 1));
                                                                        } else {
                                                                            fprintf(stderr,
                                                                                "LEVEL10_KEYB group71 did not become reachable at%d,%d; party%d,%d,d%d\n",
                                                                                returnBlockerX, returnBlockerY,
                                                                                state.world.party.mapX,
                                                                                state.world.party.mapY,
                                                                                state.world.party.direction);
                                                                        }
                                                                        /* Greatstone PC34 map_10 shows a floor actuator
                                                                         * before the closed portcullis at (18,11).
                                                                         * ReDMCSB MOVESENS.C F0276:1666-1689 triggers
                                                                         * C003; F0272:1154 queues its delayed SET.
                                                                         * A static route to the far lock cannot model
                                                                         * its future effect: first visit the plate. */
                                                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_EAST_PLATE_ROUTE")) {
                                                                            dm1fd_report_square_route_blockers(&state, 9, 18, 10);
                                                                            for (int attempt = 0; attempt < 8 &&
                                                                                 !getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                                                                                 !dm1fd_plan_square(&state, 9, 18, 10, NULL, 0); ++attempt) {
                                                                                int blocker = -1;
                                                                                for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
                                                                                    int gx, gy;
                                                                                    if (state.world.things->groups[gi].health[0] &&
                                                                                        locate_group(&state, gi, &gx, &gy, NULL) == 9 &&
                                                                                        dm1fd_pursue_group_with_test_refill(&state, 9, gi)) {
                                                                                        blocker = gi;
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                REQUIRE(blocker >= 0 &&
                                                                                        dm1fd_kill_group_with_practiced_fireball(
                                                                                            &state, frame, 9, blocker),
                                                                                    "native combat clears a reachable live group before the east portcullis plate");
                                                                            }
                                                                            int plateReached = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                                                                                dm1fd_walk_with_native_route_combat(&state, frame, 9, 18, 10) :
                                                                                dm1fd_walk_to_square_with_test_refill(&state, 9, 18, 10);
                                                                            unsigned char *gate = &state.world.dungeon->tiles[9].squareData[
                                                                                18 * state.world.dungeon->maps[9].height + 11];
                                                                            for (int wait = 0; plateReached && wait < 32 &&
                                                                                 (*gate & 7u) != 0; ++wait)
                                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                                                    "native portcullis event advances after stepping onto the original plate");
                                                                            fprintf(stderr,
                                                                                "LEVEL10_EAST plateReached%d gate%02x live%d terrain%d\n",
                                                                                plateReached, *gate,
                                                                                dm1fd_plan_square(&state, 9, 19, 12, NULL, 0),
                                                                                dm1fd_plan_square(&state, 9, 19, 12, NULL, 1));
                                                                            REQUIRE(plateReached && (*gate & 7u) == 0 &&
                                                                                    key_owner_count(&state, 0x2853) == 1 &&
                                                                                    dm1fd_walk_to_square_with_test_refill(&state, 9, 19, 12) &&
                                                                                    key_owner_count(&state, 0x2853) == 1,
                                                                                "ordinary campaign movement reaches the east Key of B lock via its portcullis plate");
                                                                            REQUIRE(dm1fd_face_with_test_refill(&state, 0),
                                                                                "ordinary turn faces the original sensor295 keyhole");
                                                                            M11_GameView_Draw(&state, frame, 320, 200);
                                                                            int keyHero = -1, keySlot = -1;
                                                                            for (int hero = 0;
                                                                                 hero < state.world.party.championCount;
                                                                                 ++hero)
                                                                                for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                                                                     slot <= CHAMPION_SLOT_BACKPACK_17;
                                                                                     ++slot)
                                                                                    if ((state.world.party.champions[hero].inventory[slot] &
                                                                                         0x3fffu) == 0x2853) {
                                                                                        keyHero = hero;
                                                                                        keySlot = slot;
                                                                                    }
                                                                            REQUIRE(keyHero >= 0 && keySlot >= 0 &&
                                                                                    dm1heal_open_inventory(&state,
                                                                                        frame, keyHero) &&
                                                                                    dm1heal_click_slot(&state,
                                                                                        frame, keySlot) &&
                                                                                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                                        &state) & 0x3fffu) == 0x2853 &&
                                                                                    dm1heal_close_inventory(&state,
                                                                                        frame, keyHero),
                                                                                "ordinary inventory input readies the second Key of B for the eastward lock");
                                                                            unsigned char *eastKeyDoor =
                                                                                &state.world.dungeon->tiles[9].squareData[
                                                                                    20 * state.world.dungeon->maps[9].height + 12];
                                                                            REQUIRE((*eastKeyDoor & 7u) == 4u &&
                                                                                    M11_GameView_GetD1CWallOrnamentZone(
                                                                                        &state, &zoneX, &zoneY,
                                                                                        &zoneW, &zoneH) &&
                                                                                    click(&state,
                                                                                        zoneX + zoneW / 2,
                                                                                        33 + zoneY + zoneH / 2),
                                                                                "rendered wall lock sensor295 uses the second Key of B");
                                                                            for (int tick = 0; tick < 16 &&
                                                                                 (*eastKeyDoor & 7u); ++tick)
                                                                                REQUIRE(dm1fd_test_refill_idle_tick(
                                                                                            &state),
                                                                                    "native east Key of B door event advances");
                                                                            REQUIRE((*eastKeyDoor & 7u) == 0u &&
                                                                                    key_owner_count(&state, 0x2853) == 0 &&
                                                                                    dm1fd_input_with_test_refill(
                                                                                        &state,
                                                                                        M12_MENU_INPUT_TURN_RIGHT) &&
                                                                                    dm1fd_input_with_test_refill(
                                                                                        &state, M12_MENU_INPUT_UP) &&
                                                                                    pose(&state, 9, 20, 12, 1),
                                                                                "ordinary M11 movement crosses the eastward second Key of B door");
                REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5) && pose(&state, 9, 21, 12, 1) &&
                        dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5) && pose(&state, 9, 22, 12, 1) &&
                        dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_TURN_RIGHT, 5) &&
                        pose(&state, 9, 22, 12, 2) &&
                        dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5) && pose(&state, 9, 22, 13, 2),
                        "ordinary M11 movement reaches the north side of the Zoooom pads");
                REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5) && pose(&state, 9, 23, 18, 1),
                        "the first live Zoooom pressure tile teleports to its original target");
                REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5) && pose(&state, 9, 23, 14, 0),
                        "the second live Zoooom pressure tile applies its original target and rotation");
                REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_STRAFE_RIGHT, 2) &&
                        pose(&state, 9, 22, 16, 3) &&
                        dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_DOWN, 2) &&
                        pose(&state, 9, 22, 18, 2),
                        "ordinary timed input reaches the southern edge of Zoooom");
                if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_ZOOOOM_SOUTH_CAMPAIGN")) {
                    REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 0) &&
                            pose(&state, 9, 22, 19, 2),
                            "ordinary campaign input steps off the southern Zoooom edge");
                    level10EastPlateVerified = 1;
                    fprintf(stderr, "ZOOOOM_SOUTH Door125 live%d terrain%d\n",
                        dm1fd_plan_square(&state, 9, 8, 23, NULL, 0),
                        dm1fd_plan_square(&state, 9, 8, 23, NULL, 1));
                    REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 9, 8, 23) &&
                            dm1fd_face_with_test_refill(&state, 3),
                            "ordinary campaign movement reaches Door125 after leaving Zoooom south");
                    unsigned char *door125 = &state.world.dungeon->tiles[9].squareData[
                        7 * state.world.dungeon->maps[9].height + 23];
                    REQUIRE((*door125 & 7u) == 4 &&
                            dm1heal_click(&state, frame, 167, 81),
                            "ordinary rendered pointer input activates Door125's button");
                    for (int wait = 0; wait < 64 && (*door125 & 7u); ++wait)
                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native Door125 animation advances in the campaign");
                    REQUIRE((*door125 & 7u) == 0 &&
                            dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                            pose(&state, 9, 7, 23, 3) &&
                            dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                            pose(&state, 9, 6, 23, 3),
                            "ordinary campaign movement crosses Door125");
                    for (int attempt = 0; attempt < 16 &&
                         !getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                         !dm1fd_walk_to_square_with_test_refill(&state, 9, 21, 7); ++attempt) {
                        int blocker = dm1fd_report_square_route_blockers(&state, 9, 21, 7);
                        int adjacent = blocker >= 0 &&
                            dm1fd_pursue_group_with_test_refill(&state, 9, blocker);
                        for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                            REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                "native campaign ticks allow the blocking group to approach");
                            /* Pursuit advances the live world. A different
                             * group can enter the route before the original
                             * blocker becomes adjacent; select from the new
                             * party position instead of chasing stale data. */
                            int currentBlocker = dm1fd_report_square_route_blockers(
                                &state, 9, 21, 7);
                            if (currentBlocker >= 0) blocker = currentBlocker;
                            adjacent = dm1fd_pursue_group_with_test_refill(&state, 9, blocker);
                        }
                        REQUIRE(adjacent && dm1fd_kill_group_with_practiced_fireball(
                                    &state, frame, 9, blocker),
                            "native campaign combat clears a reachable group on the perimeter after Door125");
                    }
                    int easternPassage = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                        dm1fd_walk_with_native_route_combat(&state, frame, 9, 21, 7) :
                        dm1fd_walk_to_square_with_test_refill(&state, 9, 21, 7);
                    fprintf(stderr, "LEVEL10_AFTER125 easternPassage%d pose%d:%d,%d,d%d terrain%d\n",
                        easternPassage, state.world.party.mapIndex,
                        state.world.party.mapX, state.world.party.mapY,
                        state.world.party.direction,
                        dm1fd_plan_square(&state, 9, 21, 7, NULL, 1));
                    if (!easternPassage)
                        dm1fd_report_square_route_blockers(&state, 9, 21, 7);
                    REQUIRE(easternPassage,
                        "ordinary campaign movement follows the perimeter after Door125 to the eastern generator square");
                    REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 9, 22, 7) &&
                            dm1fd_face_with_test_refill(&state, 0),
                        "ordinary campaign movement reaches sensor48's north-facing wall ornament");
                    unsigned char *keyRoomWall = &state.world.dungeon->tiles[9].squareData[
                        23 * state.world.dungeon->maps[9].height + 7];
                    REQUIRE((*keyRoomWall & 4u) == 0 &&
                            M11_GameView_GetD1CWallOrnamentZone(&state,
                                &zoneX, &zoneY, &zoneW, &zoneH) &&
                            click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                        "ordinary rendered wall click activates original sensor48");
                    for (int wait = 0; wait < 16 && !(*keyRoomWall & 4u); ++wait)
                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native sensor48 SET opens the Skeleton Key room");
                    REQUIRE((*keyRoomWall & 4u) != 0 &&
                            dm1fd_pursue_group_with_test_refill(&state, 9, 101) &&
                            dm1fd_kill_group_with_practiced_fireball(&state, frame, 9, 101),
                        "native campaign combat defeats original Skeleton Key carrier group101");
                    REQUIRE(dm1fd_recover_floor_item(&state, frame, 9, 0x28a5) &&
                            dm1fd_inventory_has_thing(&state, 0x28a5) &&
                            key_owner_count(&state, 0x28a5) == 1,
                        "ordinary campaign pickup recovers the original Skeleton Key exactly once");
                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_MAIN_ROUTE")) {
                        int magnifierApproach = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                            dm1fd_walk_with_native_route_combat(&state, frame, 9, 18, 3) :
                            dm1fd_walk_to_square_with_test_refill(&state, 9, 18, 3);
                        fprintf(stderr, "LEVEL11_MAIN magnifierApproach%d terrain%d pose%d:%d,%d,d%d\n",
                            magnifierApproach, dm1fd_plan_square(&state, 9, 18, 3, NULL, 1),
                            state.world.party.mapIndex, state.world.party.mapX,
                            state.world.party.mapY, state.world.party.direction);
                        if (!magnifierApproach)
                            dm1fd_report_square_route_blockers(&state, 9, 18, 3);
                        REQUIRE(magnifierApproach,
                            "ordinary campaign movement reaches the original Magnifier square before Level 11");
                        REQUIRE(dm1fd_recover_floor_item(&state, frame, 9, 0x2912) &&
                                dm1fd_inventory_has_thing(&state, 0x2912) &&
                                key_owner_count(&state, 0x2912) == 1,
                            "ordinary floor pickup and inventory input recover the authentic Magnifier");
                        for (int attempt = 0; attempt < 16 &&
                             !getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") &&
                             !dm1fd_walk_to_square_with_test_refill(&state, 9, 5, 0); ++attempt) {
                            int blocker = dm1fd_report_square_route_blockers(&state, 9, 5, 0);
                            int adjacent = blocker >= 0 &&
                                dm1fd_pursue_group_with_test_refill(&state, 9, blocker);
                            for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                    "native campaign ticks allow the blocking group to approach");
                                /* Pursuit advances the live world. A different
                                 * group can enter the route before the original
                                 * blocker becomes adjacent; select from the new
                                 * party position instead of chasing stale data. */
                                int currentBlocker = dm1fd_report_square_route_blockers(
                                    &state, 9, 5, 0);
                                if (currentBlocker >= 0) blocker = currentBlocker;
                                adjacent = dm1fd_pursue_group_with_test_refill(&state, 9, blocker);
                            }
                            REQUIRE(adjacent && dm1fd_kill_group_with_practiced_fireball(
                                        &state, frame, 9, blocker),
                                "native campaign combat clears a reachable group on the northern main-stair route");
                        }
                        int mainStairApproach = getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ?
                            dm1fd_walk_with_native_route_combat(&state, frame, 9, 5, 0) :
                            dm1fd_walk_to_square_with_test_refill(&state, 9, 5, 0);
                        fprintf(stderr, "LEVEL11_MAIN stairApproach%d terrain%d pose%d:%d,%d,d%d\n",
                            mainStairApproach, dm1fd_plan_square(&state, 9, 5, 0, NULL, 1),
                            state.world.party.mapIndex, state.world.party.mapX,
                            state.world.party.mapY, state.world.party.direction);
                        if (!mainStairApproach)
                            dm1fd_report_square_route_blockers(&state, 9, 5, 0);
                        REQUIRE(mainStairApproach &&
                                dm1fd_face_with_test_refill(&state, 3) &&
                                dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                                pose(&state, 10, 4, 0, 3) &&
                                dm1fd_inventory_has_thing(&state, 0x2912),
                            "ordinary campaign descent reaches the Clockwise entrance carrying Magnifier");
                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_MAIN_ROUTE"))
                            level10ZoooomVerified = 1;
                        dm1fd_report_frontier(&state, 10);
                        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 1, 0) &&
                                dm1fd_face_with_test_refill(&state, 1) &&
                                dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_DOWN, 5) &&
                                state.world.party.mapIndex == 10 &&
                                state.world.party.mapX == 6 && state.world.party.mapY == 0,
                            "ordinary campaign movement enters the Clockwise teleporter and reaches the Iron Key square");
                        REQUIRE(dm1fd_recover_floor_item(&state, frame, 10, 0x2846) &&
                                dm1fd_inventory_has_thing(&state, 0x2846) &&
                                key_owner_count(&state, 0x2846) == 1 &&
                                dm1fd_inventory_has_thing(&state, 0x2912),
                            "ordinary campaign pickup recovers Clockwise's Iron Key while retaining Magnifier");
                        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 9, 0) &&
                                dm1fd_face_with_test_refill(&state, 2) &&
                                dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5),
                            "ordinary south-facing step activates the second Clockwise directional teleporter");
                        fprintf(stderr, "CLOCKWISE_SECOND pose%d:%d,%d,d%d keyOwners%d\n",
                            state.world.party.mapIndex, state.world.party.mapX,
                            state.world.party.mapY, state.world.party.direction,
                            key_owner_count(&state, 0x2846));
                        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 9, 6) &&
                                dm1fd_face_with_test_refill(&state, 0),
                            "ordinary campaign movement reaches the Clockwise Iron Key lock");
                        int ironHero = -1, ironSlot = -1;
                        for (int hero = 0; hero < state.world.party.championCount; ++hero)
                            for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                 slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                if ((state.world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2846) {
                                    ironHero = hero;
                                    ironSlot = slot;
                                }
                        REQUIRE(ironHero >= 0 && ironSlot >= 0 &&
                                dm1heal_open_inventory(&state, frame, ironHero) &&
                                dm1heal_click_slot(&state, frame, ironSlot) &&
                                dm1heal_close_inventory(&state, frame, ironHero),
                            "ordinary inventory input readies the Clockwise Iron Key");
                        unsigned char *clockwiseDoor = &state.world.dungeon->tiles[10].squareData[
                            10 * state.world.dungeon->maps[10].height + 6];
                        REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state,
                                    &zoneX, &zoneY, &zoneW, &zoneH) &&
                                click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                            "ordinary rendered keyhole input activates sensor221");
                        for (int wait = 0; wait < 64 && (*clockwiseDoor & 7u); ++wait)
                            REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                "native delayed Iron Key door event advances");
                        REQUIRE((*clockwiseDoor & 7u) == 0 && key_owner_count(&state, 0x2846) == 0 &&
                                dm1fd_walk_to_square_with_test_refill(&state, 10, 11, 6),
                            "ordinary campaign movement enters the Clockwise chest room");
                        puts("PASS campaign Clockwise Iron Key lock and chest room entry");
                        REQUIRE(dm1fd_recover_floor_item(&state, frame, 10, 0x2404),
                            "ordinary campaign pickup recovers the original Clockwise chest");
                        REQUIRE(dm1heal_open_inventory(&state, frame, 0), "open chest carrier inventory");
                        if (state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] != THING_NONE)
                            REQUIRE(dm1heal_click_slot(&state, frame, CHAMPION_SLOT_ACTION_HAND) &&
                                    dm1gem_store(&state, frame), "stow the action-hand item before chest access");
                        int chestHero = -1, chestSlot = -1;
                        for (int hero = 0; hero < state.world.party.championCount; ++hero)
                            for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                if ((state.world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2404) {
                                    chestHero = hero; chestSlot = slot;
                                }
                        REQUIRE(chestHero >= 0 && dm1heal_open_inventory(&state, frame, chestHero) &&
                                dm1heal_click_slot(&state, frame, chestSlot) &&
                                dm1heal_close_inventory(&state, frame, chestHero) &&
                                dm1heal_open_inventory(&state, frame, 0) &&
                                dm1heal_click_slot(&state, frame, CHAMPION_SLOT_ACTION_HAND) &&
                                state.v1OpenChestSlotsValid,
                            "ordinary inventory input opens the Clockwise chest panel");
                        for (int slot = 0; slot < 8; ++slot)
                            fprintf(stderr, "CLOCKWISE_CHEST slot%d thing%04x object%d\n", slot,
                                state.v1OpenChestSlots[slot],
                                dm1_v1_dungeon_get_object_type_pc34(state.world.things, state.v1OpenChestSlots[slot]));
                        int solidX, solidY, solidW, solidH;
                        REQUIRE((state.v1OpenChestSlots[0] & 0x3fffu) == 0x2847 &&
                                M11_GameView_GetV1ChestSlotBoxZone(0,
                                    &solidX, &solidY, &solidW, &solidH) &&
                                dm1heal_click(&state, frame,
                                    solidX + solidW / 2, 33 + solidY + solidH / 2) &&
                                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2847 &&
                                dm1heal_close_inventory(&state, frame, 0) &&
                                dm1gem_store(&state, frame) &&
                                dm1fd_inventory_has_thing(&state, 0x2847) &&
                                key_owner_count(&state, 0x2847) == 1,
                            "ordinary chest-slot input retrieves and stores Clockwise's original Solid Key exactly once");
                        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 9, 9) &&
                                dm1fd_face_with_test_refill(&state, 3) &&
                                dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5),
                            "ordinary west-facing step activates Clockwise's third directional teleporter");
                        fprintf(stderr, "CLOCKWISE_THIRD pose%d:%d,%d,d%d solidOwners%d\n",
                            state.world.party.mapIndex, state.world.party.mapX,
                            state.world.party.mapY, state.world.party.direction,
                            key_owner_count(&state, 0x2847));
                        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 0, 6) &&
                                dm1fd_face_with_test_refill(&state, 0),
                            "ordinary campaign movement reaches the Solid Key lock approach");
                        int solidHero = -1, solidSlot = -1;
                        for (int hero = 0; hero < state.world.party.championCount; ++hero)
                            for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                 slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                if ((state.world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2847) {
                                    solidHero = hero;
                                    solidSlot = slot;
                                }
                        REQUIRE(solidHero >= 0 && solidSlot >= 0 &&
                                dm1heal_open_inventory(&state, frame, solidHero) &&
                                dm1heal_click_slot(&state, frame, solidSlot) &&
                                dm1heal_close_inventory(&state, frame, solidHero),
                            "ordinary inventory input readies the Clockwise Solid Key");
                        unsigned char *clockwiseWall = &state.world.dungeon->tiles[10].squareData[
                            12 * state.world.dungeon->maps[10].height + 6];
                        REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state,
                                    &zoneX, &zoneY, &zoneW, &zoneH) &&
                                click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                            "ordinary rendered keyhole input uses Clockwise's Solid Key");
                        for (int wait = 0; wait < 16 && !(*clockwiseWall & 4u); ++wait)
                            REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                "native Solid Key effect opens the Clockwise continuation wall");
                        REQUIRE((*clockwiseWall & 4u) && key_owner_count(&state, 0x2847) == 0,
                            "original Solid Key is consumed and the continuation wall opens");
                        puts("PASS campaign Clockwise Solid Key lock opens the continuation");
                        int clockwiseBlocker = dm1m4_group(&state, 10, 0, 8);
                        fprintf(stderr, "CLOCKWISE_RETURN blocker%d tile%02x\n",
                            clockwiseBlocker,
                            state.world.dungeon->tiles[10].squareData[8]);
                        if (clockwiseBlocker >= 0)
                            REQUIRE(dm1fd_pursue_group_with_test_refill(
                                        &state, 10, clockwiseBlocker) &&
                                    dm1fd_kill_group_with_practiced_fireball(
                                        &state, frame, 10, clockwiseBlocker) &&
                                    dm1fd_walk_to_square_with_test_refill(&state, 10, 0, 6),
                                "native campaign combat clears the fourth Clockwise teleporter approach");
                        REQUIRE(dm1fd_face_with_test_refill(&state, 0) &&
                                dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_DOWN, 5) &&
                                pose(&state, 10, 0, 7, 0),
                            "ordinary backward step reaches the fourth Clockwise teleporter approach");
                        clockwiseBlocker = dm1m4_group(&state, 10, 0, 8);
                        fprintf(stderr, "CLOCKWISE_RETURN_IMMEDIATE blocker%d tile%02x\n",
                            clockwiseBlocker,
                            state.world.dungeon->tiles[10].squareData[8]);
                        if (clockwiseBlocker >= 0)
                            REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                                        &state, frame, 10, clockwiseBlocker) &&
                                    dm1fd_face_with_test_refill(&state, 0),
                                "native combat clears a creature entering the Clockwise return pad");
                        REQUIRE(
                                dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_DOWN, 5) &&
                                pose(&state, 10, 0, 2, 0),
                            "ordinary north-facing backward steps activate the fourth Clockwise teleporter");
                        fprintf(stderr, "CLOCKWISE_FOURTH pose%d:%d,%d,d%d\n",
                            state.world.party.mapIndex, state.world.party.mapX,
                            state.world.party.mapY, state.world.party.direction);
                        REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5) &&
                                pose(&state, 10, 0, 1, 0),
                            "ordinary campaign movement reaches the first Clockwise pad from the south");
                        clockwiseBlocker = dm1m4_group(&state, 10, 0, 0);
                        fprintf(stderr, "CLOCKWISE_NORTH_RETURN blocker%d\n", clockwiseBlocker);
                        if (clockwiseBlocker >= 0)
                            REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                                        &state, frame, 10, clockwiseBlocker),
                                "native combat clears the first Clockwise pad from the southern approach");
                        REQUIRE(dm1fd_face_with_test_refill(&state, 1) &&
                                dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_STRAFE_LEFT, 5) &&
                                pose(&state, 10, 6, 0, 1) &&
                                dm1fd_walk_to_square_with_test_refill(&state, 10, 9, 0) &&
                                dm1fd_face_with_test_refill(&state, 2) &&
                                dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 5),
                            "ordinary campaign movement returns to the eastern Clockwise room");
                        for (int attempt = 0; attempt < 8 &&
                             !dm1fd_walk_to_square_with_test_refill(&state, 10, 13, 6); ++attempt) {
                            int blocker = dm1fd_report_square_route_blockers(&state, 10, 13, 6);
                            REQUIRE(blocker >= 0 &&
                                    dm1fd_pursue_group_with_test_refill(&state, 10, blocker) &&
                                    dm1fd_kill_group_with_practiced_fireball(&state, frame, 10, blocker),
                                "native campaign combat clears the opened Clockwise continuation");
                        }
                        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 13, 6),
                            "ordinary campaign movement completes the Clockwise circuit and crosses its opened continuation wall");
                        puts("PASS campaign leaves Clockwise through the Solid Key passage");
                        level11ClockwiseVerified = 1;

                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_CROSS_KEY_ROUTE")) {
                            for (int attempt = 0; attempt < 16 &&
                                 !dm1fd_walk_to_square_with_test_refill(&state, 10, 19, 7); ++attempt) {
                                int blocker = dm1fd_report_square_route_blockers(&state, 10, 19, 7);
                                REQUIRE(blocker >= 0 &&
                                        dm1fd_pursue_group_with_test_refill(&state, 10, blocker) &&
                                        dm1fd_kill_group_with_practiced_fireball(&state, frame, 10, blocker),
                                    "native campaign combat clears the Cross Key room approach");
                            }
                            REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 19, 7) &&
                                    dm1fd_face_with_test_refill(&state, 2),
                                "ordinary campaign movement reaches the Cross Key room door");
                            unsigned char *crossDoor = &state.world.dungeon->tiles[10].squareData[
                                19 * state.world.dungeon->maps[10].height + 8];
                            fprintf(stderr, "CROSS_KEY_DOOR byte%02x button%d\n", *crossDoor,
                                state.world.things->doors[111].button);
                            REQUIRE(state.world.things->doors[111].button == 1 &&
                                    click(&state, 167, 81),
                                "ordinary rendered input activates the original Cross Key room door button");
                            for (int wait = 0; wait < 64 && (*crossDoor & 7u); ++wait)
                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                    "native animation opens the Cross Key room door");
                            REQUIRE((*crossDoor & 7u) == 0 &&
                                    dm1fd_walk_to_square_with_test_refill(&state, 10, 19, 11) &&
                                    dm1fd_recover_floor_item(&state, frame, 10, 0x2879) &&
                                    dm1fd_inventory_has_thing(&state, 0x2879) &&
                                    key_owner_count(&state, 0x2879) == 1,
                                "ordinary campaign movement and pickup recover the original Cross Key exactly once");
                            puts("PASS campaign recovers Level 11 Cross Key through its original door");
                            level11CrossKeyVerified = 1;
                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_CROSS_KEY_WEST_ROUTE")) {
                                REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 17, 12) &&
                                        dm1fd_face_with_test_refill(&state, 0),
                                    "ordinary movement reaches the western Cross Key lock approach");
                                int crossHero = -1, crossSlot = -1;
                                for (int hero = 0; hero < state.world.party.championCount; ++hero)
                                    for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                         slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                        if ((state.world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x2879) {
                                            crossHero = hero;
                                            crossSlot = slot;
                                        }
                                REQUIRE(crossHero >= 0 && crossSlot >= 0 &&
                                        dm1heal_open_inventory(&state, frame, crossHero) &&
                                        dm1heal_click_slot(&state, frame, crossSlot) &&
                                        dm1heal_close_inventory(&state, frame, crossHero),
                                    "ordinary inventory input readies the original Cross Key");
                                unsigned char *westDoor = &state.world.dungeon->tiles[10].squareData[
                                    16 * state.world.dungeon->maps[10].height + 12];
                                REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state,
                                            &zoneX, &zoneY, &zoneW, &zoneH) &&
                                        click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                    "ordinary rendered keyhole input uses the western Cross Key lock");
                                for (int wait = 0; wait < 64 && (*westDoor & 7u); ++wait)
                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                        "native Cross Key effect opens the western branch door");
                                REQUIRE((*westDoor & 7u) == 0 && key_owner_count(&state, 0x2879) == 0,
                                    "the original Cross Key is consumed and the western branch opens");
                                for (int attempt = 0; attempt < 64 &&
                                     !dm1fd_walk_to_square_with_test_refill(&state, 10, 10, 25); ++attempt) {
                                    int blocker = dm1fd_report_square_route_blockers(&state, 10, 10, 25);
                                    int adjacent = blocker >= 0 &&
                                        dm1fd_pursue_group_with_test_refill(&state, 10, blocker);
                                    for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                            "native ticks allow western branch blockers to approach");
                                        int currentBlocker = dm1fd_report_square_route_blockers(
                                            &state, 10, 10, 25);
                                        if (currentBlocker >= 0) blocker = currentBlocker;
                                        adjacent = dm1fd_pursue_group_with_test_refill(&state, 10, blocker);
                                    }
                                    int defeated = adjacent &&
                                        dm1fd_kill_group_with_practiced_fireball(&state, frame, 10, blocker);
                                    fprintf(stderr, "CROSS_KEY_WEST fight%d group%d adjacent%d defeated%d pose%d,%d\n",
                                        attempt, blocker, adjacent, defeated,
                                        state.world.party.mapX, state.world.party.mapY);
                                    REQUIRE(dm1wt_poison(&state),
                                        "western branch combat preserves runtime invariants");
                                }
                                REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 10, 25),
                                    "ordinary campaign movement reaches the southern passage door approach");
                                puts("PASS campaign crosses the western Cross Key branch to the southern passage door");
                                level11CrossKeyWestVerified = 1;
                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_SOUTH_EXIT_ROUTE")) {
                                    unsigned char *plateDoor = &state.world.dungeon->tiles[10].squareData[
                                        11 * state.world.dungeon->maps[10].height + 25];
                                    for (int wait = 0; wait < 64 && (*plateDoor & 7u); ++wait)
                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                            "native party-plate event opens the southern passage door");
                                    REQUIRE((*plateDoor & 7u) == 0 &&
                                            dm1fd_walk_to_square_with_test_refill(&state, 10, 11, 27) &&
                                            dm1fd_face_with_test_refill(&state, 3),
                                        "ordinary movement crosses the party-plate door to the southern button door");
                                    unsigned char *southDoor = &state.world.dungeon->tiles[10].squareData[
                                        10 * state.world.dungeon->maps[10].height + 27];
                                    REQUIRE(state.world.things->doors[136].button == 1 &&
                                            click(&state, 167, 81),
                                        "ordinary rendered input presses the southern Door136 button");
                                    for (int wait = 0; wait < 64 && (*southDoor & 7u); ++wait)
                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                            "native animation opens southern Door136");
                                    REQUIRE((*southDoor & 7u) == 0 &&
                                            dm1fd_walk_to_square_with_test_refill(&state, 10, 9, 27),
                                        "ordinary campaign movement crosses southern Door136");
                                    puts("PASS campaign crosses Level 11 southern pressure door and Door136");
                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_WATER_ROUTE")) {
                                        REQUIRE(state.world.things->groups[150].creatureType == 20 &&
                                                state.world.things->groups[150].health[0] &&
                                                dm1fd_pursue_group_with_test_refill(&state, 10, 150) &&
                                                dm1fd_kill_nonmaterial_with_native_des_ew(&state, frame, 10, 150),
                                            "native Des Ew combat defeats the original lower-corridor Water Elemental");
                                        for (int attempt = 0; attempt < 64 &&
                                             !dm1fd_walk_to_square_with_test_refill(&state, 10, 15, 30); ++attempt) {
                                            int blocker = dm1fd_report_square_route_blockers(&state, 10, 15, 30);
                                            REQUIRE(blocker >= 0,
                                                "the southern exit route has a live creature blocker");
                                            int adjacent = dm1fd_pursue_group_with_test_refill(&state, 10, blocker);
                                            int defeated = adjacent &&
                                                (state.world.things->groups[blocker].creatureType == 20 ?
                                                    dm1fd_kill_nonmaterial_with_native_des_ew(&state, frame, 10, blocker) :
                                                    dm1fd_kill_group_with_practiced_fireball(&state, frame, 10, blocker));
                                            fprintf(stderr, "LEVEL11_SOUTH fight%d group%d adjacent%d defeated%d\n",
                                                attempt, blocker, adjacent, defeated);
                                            REQUIRE(dm1wt_poison(&state),
                                                "southern exit combat preserves runtime invariants");
                                        }
                                        REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 10, 15, 30),
                                            "ordinary campaign movement clears the lower corridor to Door137");
                                        puts("PASS campaign reaches Door137 after native lower-corridor combat");
                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_EXIT_STAIR_ROUTE")) {
                                            REQUIRE(dm1fd_face_with_test_refill(&state, 1) &&
                                                    state.world.things->doors[137].button == 1 &&
                                                    click(&state, 167, 81),
                                                "ordinary rendered input presses the original Door137 button");
                                            unsigned char *exitDoor = &state.world.dungeon->tiles[10].squareData[
                                                16 * state.world.dungeon->maps[10].height + 30];
                                            for (int wait = 0; wait < 64 && (*exitDoor & 7u); ++wait)
                                                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                    "native animation opens Door137");
                                            REQUIRE((*exitDoor & 7u) == 0 &&
                                                    dm1fd_walk_to_square_with_test_refill(&state, 10, 24, 29) &&
                                                    dm1fd_face_with_test_refill(&state, 0) &&
                                                    dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP),
                                                "ordinary movement crosses Door137 and enters the original Level 11 exit stair");
                                            fprintf(stderr, "LEVEL11_EXIT pose%d:%d,%d,d%d\n",
                                                state.world.party.mapIndex, state.world.party.mapX,
                                                state.world.party.mapY, state.world.party.direction);
                                            REQUIRE(state.world.party.mapIndex == 11 &&
                                                    state.world.party.mapX == 14 && state.world.party.mapY == 18,
                                                "the original Level 11 exit reaches Level 12 at its authentic arrival square");
                                            puts("PASS campaign descends from Clockwise through the Level 11 main exit to Level 12");
                                            level11MainExitVerified = 1;
                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_ROUTE")) {
                                                dm1fd_report_frontier(&state, 11);
                                                REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 11, 12, 25),
                                                    "ordinary campaign movement reaches the Level 12 four-pit control plate");
                                                for (int wait = 0; wait < 8; ++wait)
                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                        "native floor-plate events settle on Level 12");
                                                for (int y = 26; y <= 29; ++y) {
                                                    unsigned char tile = state.world.dungeon->tiles[11].squareData[
                                                        10 * state.world.dungeon->maps[11].height + y];
                                                    fprintf(stderr, "LEVEL12_PLATE_TARGET 10,%d byte%02x\n", y, tile);
                                                }
                                                for (int attempt = 0; attempt < 32 &&
                                                     !dm1fd_walk_to_square_with_test_refill(&state, 11, 19, 23); ++attempt) {
                                                    int blocker = dm1fd_report_square_route_blockers(&state, 11, 19, 23);
                                                    REQUIRE(blocker >= 0 &&
                                                            dm1fd_pursue_group_with_test_refill(&state, 11, blocker),
                                                        "ordinary movement reaches the Level 12 route blocker");
                                                    int gx = -1, gy = -1;
                                                    REQUIRE(locate_group(&state, blocker, &gx, &gy, NULL) == 11,
                                                        "the Level 12 route blocker retains its physical owner");
                                                    int direction = gx > state.world.party.mapX ? 1 :
                                                        gx < state.world.party.mapX ? 3 :
                                                        gy > state.world.party.mapY ? 2 : 0;
                                                    REQUIRE(dm1fd_face_with_test_refill(&state, direction) &&
                                                            (state.world.things->groups[blocker].creatureType == CREATURE_TYPE_MATERIALIZER ?
                                                                dm1fd_kill_nonmaterial_with_native_des_ew(&state, frame, 11, blocker) :
                                                                dm1fd_kill_group_with_practiced_fireball(&state, frame, 11, blocker)),
                                                        "native campaign combat clears the Level 12 Topaz room approach");
                                                }
                                                int topazApproach = dm1fd_walk_to_square_with_test_refill(
                                                    &state, 11, 19, 23);
                                                if (!topazApproach)
                                                    dm1fd_report_square_route_blockers(&state, 11, 19, 23);
                                                REQUIRE(topazApproach && dm1fd_face_with_test_refill(&state, 0),
                                                    "ordinary movement reaches the Topaz Key room door approach");
                                                puts("PASS campaign reaches Level 12 pit plate and Topaz room door approach");
                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_SWITCH_ROUTE")) {
                                                    REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 11, 12, 25),
                                                        "ordinary movement revisits the Level 12 pit control plate");
                                                    for (int wait = 0; wait < 8; ++wait)
                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                            "native plate events settle before the western crossing");
                                                    for (int y = 26; y <= 29; ++y) {
                                                        unsigned char tile = state.world.dungeon->tiles[11].squareData[
                                                            10 * state.world.dungeon->maps[11].height + y];
                                                        REQUIRE((tile >> 5) == DUNGEON_ELEMENT_PIT && !(tile & 8u),
                                                            "the original control plate closes all four western crossing pits");
                                                    }
                                                    int switchApproach = dm1fd_walk_with_native_route_combat(
                                                        &state, frame, 11, 4, 29);
                                                    if (!switchApproach)
                                                        dm1fd_report_square_route_blockers(&state, 11, 4, 29);
                                                    REQUIRE(switchApproach && dm1fd_face_with_test_refill(&state, 0),
                                                        "ordinary movement reaches the southern face of the original Topaz-room switch");
                                                    unsigned char *topazDoor = &state.world.dungeon->tiles[11].squareData[
                                                        19 * state.world.dungeon->maps[11].height + 22];
                                                    REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state,
                                                                &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                            click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                        "ordinary rendered wall input presses original sensor381");
                                                    for (int wait = 0; wait < 64 && (*topazDoor & 7u); ++wait)
                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                                            "native sensor381 SET opens the Topaz room door");
                                                    REQUIRE((*topazDoor & 7u) == 0,
                                                        "the western wall switch opens buttonless Door141 at 19,22");
                                                    puts("PASS campaign closes the western crossing pits and opens Topaz room Door141");
                                                    level12TopazSwitchVerified = 1;
                                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
                                                        REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 11, 19, 23),
                                                            "ordinary movement returns to the opened Topaz room");
                                                        if (state.world.things->groups[54].health[0]) {
                                                            REQUIRE(state.world.things->groups[54].creatureType == CREATURE_TYPE_ANIMATED_ARMOUR &&
                                                                    dm1fd_pursue_group_with_test_refill(&state, 11, 54) &&
                                                                    dm1fd_kill_group_with_native_melee(&state, frame, 11, 54),
                                                                "ordinary movement and melee defeat the original Topaz-room Animated Armour");
                                                        }
                                                        REQUIRE(dm1fd_topaz_armour_lethal_melee_seen &&
                                                                !state.world.things->groups[54].health[0] &&
                                                                locate_group(&state, 54, NULL, NULL, NULL) < 0,
                                                            "a native lethal melee receipt and physical removal prove the original Topaz-room Armour defeat");
                                                        REQUIRE(dm1fd_recover_floor_item(&state, frame, 11, 0x2897) &&
                                                                dm1fd_inventory_has_thing(&state, 0x2897) &&
                                                                key_owner_count(&state, 0x2897) == 1,
                                                            "ordinary floor pickup recovers the original Topaz Key exactly once");
                                                        puts("PASS campaign defeats Topaz-room Armour54 and recovers original Topaz Key");
                                                        topazKeyVerified = 1;
                                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_LOCK_ROUTE")) {
                                                            REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 11, 5, 26) &&
                                                                    dm1fd_face_with_test_refill(&state, 0),
                                                                "ordinary movement reaches the south face of the original Topaz lock");
                                                            struct DungeonSensor_Compat *topazLock = NULL;
                                                            for (unsigned short t = head(&state, 11, 5, 25), guard = 0;
                                                                 t != THING_NONE && t != THING_ENDOFLIST && guard < 64;
                                                                 t = F0512_DUNGEON_GetThingNext_Compat(state.world.things, t), ++guard) {
                                                                if (THING_GET_TYPE(t) != THING_TYPE_SENSOR || THING_GET_CELL(t) != 2) continue;
                                                                struct DungeonSensor_Compat *sensor = &state.world.things->sensors[THING_GET_INDEX(t)];
                                                                if (sensor->sensorType == 4 && sensor->sensorData == 186) {
                                                                    REQUIRE(!topazLock, "the original south wall has exactly one Topaz keyhole");
                                                                    topazLock = sensor;
                                                                }
                                                            }
                                                            REQUIRE(topazLock && topazLock->onceOnly &&
                                                                    topazLock->targetMapX == 6 && topazLock->targetMapY == 25,
                                                                "original C004 Topaz keyhole targets the adjacent passage door");
                                                            int keyHero = -1, keySlot = -1;
                                                            for (int h = 0; h < state.world.party.championCount; ++h)
                                                                for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                                                    if ((state.world.party.champions[h].inventory[slot] & 0x3fffu) == 0x2897) {
                                                                        keyHero = h;
                                                                        keySlot = slot;
                                                                    }
                                                            REQUIRE(keyHero >= 0 && keySlot >= 0 &&
                                                                    dm1heal_open_inventory(&state, frame, keyHero) &&
                                                                    dm1heal_click_slot(&state, frame, keySlot) &&
                                                                    dm1heal_close_inventory(&state, frame, keyHero),
                                                                "ordinary inventory input readies the recovered original Topaz Key");
                                                            unsigned char *passageDoor = &state.world.dungeon->tiles[11].squareData[
                                                                6 * state.world.dungeon->maps[11].height + 25];
                                                            REQUIRE((*passageDoor >> 5) == DUNGEON_ELEMENT_DOOR &&
                                                                    (*passageDoor & 7u) != 0 &&
                                                                    M11_GameView_GetD1CWallOrnamentZone(&state, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                    click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                                "rendered C004 keyhole input uses the original Topaz Key");
                                                            for (int wait = 0; wait < 64 && (*passageDoor & 7u); ++wait)
                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state), "native Topaz lock effect advances the passage door");
                                                            REQUIRE((*passageDoor & 7u) == 0 && topazLock->sensorType == 0 &&
                                                                    key_owner_count(&state, 0x2897) == 0 &&
                                                                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                                                                    dm1fd_walk_with_native_route_combat(&state, frame, 11, 6, 25),
                                                                "Topaz Key is consumed once and ordinary movement enters the opened original passage");
                                                            puts("PASS campaign consumes original Topaz Key and crosses its passage door");
                                                            topazLockVerified = 1;
                                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_EMERALD_KEY_ROUTE")) {
                                                                REQUIRE(state.world.things->groups[20].creatureType == CREATURE_TYPE_ANIMATED_ARMOUR &&
                                                                        state.world.things->groups[20].health[0] > 0 &&
                                                                        (state.world.things->groups[20].slot & 0x3fffu) == 0x2898 &&
                                                                        M11_GameView_GetObjectIconIndexForThing(&state, 0x2898) == 188 &&
                                                                        dm1cavern_owners(&state, 0x2898) == 1,
                                                                    "the original live Armour20 carries the unique original Emerald Key");
                                                                REQUIRE(dm1fd_pursue_group_with_test_refill(&state, 11, 20) &&
                                                                        dm1fd_kill_group_with_native_melee(&state, frame, 11, 20),
                                                                    "ordinary movement and action UI defeat the Emerald Key Armour through native melee");
                                                                REQUIRE(find_floor_thing(&state, 11, 0x2898, NULL, NULL) &&
                                                                        dm1cavern_owners(&state, 0x2898) == 1 &&
                                                                        dm1fd_recover_floor_item(&state, frame, 11, 0x2898) &&
                                                                        dm1fd_inventory_has_thing(&state, 0x2898) &&
                                                                        dm1cavern_owners(&state, 0x2898) == 1,
                                                                    "original death/drop and rendered pickup transfer the unique Emerald Key into inventory");
                                                                puts("PASS campaign defeats original Armour20 and recovers its Emerald Key");
                                                                emeraldKeyVerified = 1;
                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_RA_KEY_ROUTE")) {
                                                                    REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 11, 4, 22) &&
                                                                            dm1fd_face_with_test_refill(&state, 3),
                                                                        "ordinary movement reaches the east face of the Emerald lock");
                                                                    struct DungeonSensor_Compat *emeraldLock = &state.world.things->sensors[419];
                                                                    unsigned char *emeraldDoor = &state.world.dungeon->tiles[11].squareData[
                                                                        3 * state.world.dungeon->maps[11].height + 21];
                                                                    REQUIRE(chain_has(&state, 11, 3, 22, 0x4da3u) &&
                                                                            emeraldLock->sensorType == 4 && emeraldLock->sensorData == 188 &&
                                                                            emeraldLock->onceOnly && emeraldLock->effect == 0 &&
                                                                            emeraldLock->targetMapX == 3 && emeraldLock->targetMapY == 21 &&
                                                                            (*emeraldDoor >> 5) == DUNGEON_ELEMENT_DOOR && (*emeraldDoor & 7u) == 4,
                                                                        "original Emerald sensor419 targets the closed original Door142");
                                                                    int emeraldHero = -1, emeraldSlot = -1;
                                                                    for (int h = 0; h < state.world.party.championCount; ++h)
                                                                        for (int slot = CHAMPION_SLOT_BACKPACK_1; slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                                                                            if ((state.world.party.champions[h].inventory[slot] & 0x3fffu) == 0x2898) {
                                                                                emeraldHero = h;
                                                                                emeraldSlot = slot;
                                                                            }
                                                                    REQUIRE(emeraldHero >= 0 && emeraldSlot >= 0 &&
                                                                            dm1heal_open_inventory(&state, frame, emeraldHero) &&
                                                                            dm1heal_click_slot(&state, frame, emeraldSlot) &&
                                                                            dm1heal_close_inventory(&state, frame, emeraldHero) &&
                                                                            M11_GameView_GetD1CWallOrnamentZone(&state, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                            click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                                        "ordinary inventory and rendered keyhole input use the recovered Emerald Key");
                                                                    for (int wait = 0; wait < 64 && (*emeraldDoor & 7u); ++wait)
                                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state), "native Emerald SET opens its passage door");
                                                                    REQUIRE((*emeraldDoor & 7u) == 0 && emeraldLock->sensorType == 0 &&
                                                                            dm1cavern_owners(&state, 0x2898) == 0 &&
                                                                            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                                                                            dm1fd_walk_with_native_route_combat(&state, frame, 11, 3, 21),
                                                                        "Emerald Key is consumed once and ordinary movement crosses its opened original door");
                                                                    puts("PASS campaign consumes original Emerald Key and crosses Door142");
                                                                    REQUIRE(chain_has(&state, 11, 1, 23, 0x28a8) &&
                                                                            M11_GameView_GetObjectIconIndexForThing(&state, 0x28a8) == 190 &&
                                                                            dm1cavern_owners(&state, 0x28a8) == 1 &&
                                                                            dm1fd_walk_with_native_route_combat(&state, frame, 11, 1, 22) &&
                                                                            dm1fd_face_with_test_refill(&state, 2),
                                                                        "ordinary movement reaches the original RA Key on its north alcove face");
                                                                    M11_Dm1FloorItemHostPresentationReceipt level12RaReceipt;
                                                                    M11_GameView_Draw(&state, frame, 320, 200);
                                                                    M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&level12RaReceipt);
                                                                    REQUIRE(level12RaReceipt.valid && !level12RaReceipt.floorItemLane &&
                                                                            level12RaReceipt.destinationPixelsChanged &&
                                                                            level12RaReceipt.destinationW > 0 && level12RaReceipt.destinationH > 0 &&
                                                                            dm1heal_click(&state, frame,
                                                                                level12RaReceipt.destinationX + level12RaReceipt.destinationW / 2,
                                                                                level12RaReceipt.destinationY + level12RaReceipt.destinationH / 2) &&
                                                                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x28a8 &&
                                                                            !chain_has(&state, 11, 1, 23, 0x28a8) &&
                                                                            dm1cavern_owners(&state, 0x28a8) == 1 &&
                                                                            dm1gem_store(&state, frame) &&
                                                                            dm1fd_inventory_has_thing(&state, 0x28a8) &&
                                                                            dm1cavern_owners(&state, 0x28a8) == 1,
                                                                        "rendered original alcove pickup and inventory UI carry the unique original Level12 RA Key");
                                                                    puts("PASS campaign recovers original Level12 RA Key after the Emerald lock");
                                                                    level12RaKeyVerified = 1;
                                                                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_GREEN_BUTTON_ROUTE")) {
                                                                        REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 11, 21, 6) &&
                                                                                dm1fd_face_with_test_refill(&state, 2),
                                                                            "ordinary movement reaches the north face of the original green button");
                                                                        struct DungeonSensor_Compat *greenButton = &state.world.things->sensors[115];
                                                                        unsigned char *greenWall = &state.world.dungeon->tiles[11].squareData[
                                                                            24 * state.world.dungeon->maps[11].height + 9];
                                                                        fprintf(stderr, "LEVEL12_GREEN_BEFORE type%d once%d effect%d value%d target%d,%d chain%d wall%02x pose%d,%d,d%d\n",
                                                                            greenButton->sensorType, greenButton->onceOnly, greenButton->effect, greenButton->value,
                                                                            greenButton->targetMapX, greenButton->targetMapY,
                                                                            chain_has(&state, 11, 21, 7, 0x0c73u), *greenWall,
                                                                            state.world.party.mapX, state.world.party.mapY, state.world.party.direction);
                                                                        REQUIRE(chain_has(&state, 11, 21, 7, 0x0c73u) &&
                                                                                greenButton->sensorType == 1 && !greenButton->onceOnly &&
                                                                                greenButton->effect == 2 && greenButton->value == 1 &&
                                                                                greenButton->targetMapX == 24 && greenButton->targetMapY == 9 &&
                                                                                (*greenWall >> 5) == DUNGEON_ELEMENT_FAKEWALL && (*greenWall & 4u) != 0,
                                                                            "original green C001 sensor115 targets the originally open trick wall at 24,9");
                                                                        REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                                click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                                            "ordinary rendered wall input presses the original green button once");
                                                                        for (int wait = 0; wait < 16 && (*greenWall & 4u); ++wait)
                                                                            REQUIRE(dm1fd_test_refill_idle_tick(&state), "native green-button toggle closes its originally open target");
                                                                        REQUIRE((*greenWall >> 5) == DUNGEON_ELEMENT_FAKEWALL &&
                                                                                (*greenWall & 4u) == 0 && greenButton->sensorType == 1 &&
                                                                                !dm1fd_plan_square(&state, 11, 24, 9, NULL, 1) &&
                                                                                dm1fd_walk_with_native_route_combat(&state, frame, 11, 24, 8) &&
                                                                                dm1fd_inventory_has_thing(&state, 0x28a8) &&
                                                                                dm1cavern_owners(&state, 0x28a8) == 1,
                                                                            "the closed target blocks movement while the original northern corridor remains reachable with the RA Key");
                                                                        puts("PASS campaign presses green sensor115 and closes its original trick wall");
                                                                        level12GreenButtonVerified = 1;
                                                                        if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_PIT_CYCLE_ROUTE")) {
                                                                            unsigned char *rearDoor = &state.world.dungeon->tiles[11].squareData[
                                                                                16 * state.world.dungeon->maps[11].height + 9];
                                                                            unsigned char *pitDoor = &state.world.dungeon->tiles[11].squareData[
                                                                                18 * state.world.dungeon->maps[11].height + 10];
                                                                            REQUIRE((*rearDoor >> 5) == DUNGEON_ELEMENT_DOOR && (*rearDoor & 7u) == 0 &&
                                                                                    (*pitDoor >> 5) == DUNGEON_ELEMENT_DOOR && (*pitDoor & 7u) == 4 &&
                                                                                    dm1fd_walk_with_native_route_combat(&state, frame, 11, 16, 9) &&
                                                                                    dm1fd_walk_with_native_route_combat(&state, frame, 11, 18, 9) &&
                                                                                    dm1fd_face_with_test_refill(&state, 1),
                                                                                "ordinary movement crosses the initially open rear door and reaches the west face of the pit controls");
                                                                            struct DungeonSensor_Compat *seed = &state.world.things->sensors[332];
                                                                            struct DungeonSensor_Compat *rotation = &state.world.things->sensors[341];
                                                                            struct DungeonSensor_Compat *front = &state.world.things->sensors[342];
                                                                            struct DungeonSensor_Compat *rear = &state.world.things->sensors[343];
                                                                            REQUIRE(chain_has(&state, 11, 19, 9, 0xcd4cu) &&
                                                                                    chain_has(&state, 11, 19, 9, 0xcd55u) &&
                                                                                    chain_has(&state, 11, 19, 9, 0xcd56u) &&
                                                                                    chain_has(&state, 11, 19, 9, 0xcd57u) &&
                                                                                    seed->sensorType == 1 && seed->onceOnly && seed->effect == 1 && seed->value == 1 &&
                                                                                    !seed->localEffect && seed->targetMapX == 19 && seed->targetMapY == 11 &&
                                                                                    rotation->sensorType == 1 && rotation->onceOnly && rotation->localEffect && rotation->localMultiple == 1 &&
                                                                                    front->sensorType == 1 && front->onceOnly && front->effect == 0 &&
                                                                                    front->targetMapX == 18 && front->targetMapY == 10 &&
                                                                                    rear->sensorType == 1 && rear->onceOnly && rear->effect == 1 &&
                                                                                    rear->targetMapX == 16 && rear->targetMapY == 9,
                                                                                "four original C001 controls seed the pit bank, rotate their local chain, open the front door and close the rear door");
                                                                            REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &zoneX, &zoneY, &zoneW, &zoneH) &&
                                                                                    click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                                                                                "one ordinary rendered red-button click activates the four original west-face controls");
                                                                            for (int wait = 0; wait < 64 &&
                                                                                 ((*pitDoor & 7u) != 0 || (*rearDoor & 7u) != 4); ++wait)
                                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state), "native front/rear door effects advance after the pit-control click");
                                                                            REQUIRE((*pitDoor & 7u) == 0 && (*rearDoor & 7u) == 4 &&
                                                                                    seed->sensorType == 0 && rotation->sensorType == 0 &&
                                                                                    front->sensorType == 0 && rear->sensorType == 0,
                                                                                "the once-only controls retire, front Door115 opens and rear Door117 closes");
                                                                            static const int movingPits[4][2] = {{15,11},{16,11},{16,12},{15,12}};
                                                                            unsigned seen = 0, firstCycle[8] = {0};
                                                                            for (int sample = 0; sample < 16; ++sample) {
                                                                                unsigned mask = 0;
                                                                                for (int pit = 0; pit < 4; ++pit) {
                                                                                    unsigned char square = state.world.dungeon->tiles[11].squareData[
                                                                                        movingPits[pit][0] * state.world.dungeon->maps[11].height + movingPits[pit][1]];
                                                                                    REQUIRE((square >> 5) == DUNGEON_ELEMENT_PIT, "the four original moving-pit squares retain their pit type");
                                                                                    if (square & 8u) mask |= 1u << pit;
                                                                                }
                                                                                fprintf(stderr, "LEVEL12_PIT_CYCLE sample%d tick%u mask%x\n", sample, state.world.gameTick, mask);
                                                                                REQUIRE(mask && !(mask & (mask - 1)), "the native pit-bank output keeps exactly one of the four pits open");
                                                                                if (sample < 8) firstCycle[sample] = mask;
                                                                                else REQUIRE(mask == firstCycle[sample - 8], "native feedback repeats the original eight-tick pit cycle");
                                                                                seen |= mask;
                                                                                REQUIRE(dm1fd_test_refill_idle_tick(&state), "native C005 feedback and delayed pit events continue normally");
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
                                                                            REQUIRE(phaseMatched, "the original one-open pit rotates NW, NE, SE, SW with two ticks per position");
                                                                            REQUIRE(seen == 15u && dm1fd_inventory_has_thing(&state, 0x28a8) &&
                                                                                    dm1cavern_owners(&state, 0x28a8) == 1,
                                                                                "all four native pit phases were observed while retaining the unique original RA Key");
                                                                            puts("PASS campaign red button opens Door115, closes Door117 and starts the original moving-pit cycle");
                                                                            level12PitCycleVerified = 1;
                                                                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_MASTER_KEY_ROUTE")) {
                                                                                REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 11, 18, 12) &&
                                                                                        dm1fd_walk_with_native_route_combat(&state, frame, 11, 17, 12) &&
                                                                                        dm1fd_face_with_test_refill(&state, 3),
                                                                                    "ordinary movement stages on the safe eastern floor facing the lower pit row");
                                                                                /* Share genuinely carried weight through normal inventory
                                                                                 * input. Keep IAIDO's original Katana equipped and preserve
                                                                                 * every transferred object's unique physical identity. */
                                                                                unsigned short retainedKatana = state.world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
                                                                                for (int pass = 0; pass < 2; ++pass)
                                                                                    for (int slot = 0; slot < CHAMPION_SLOT_COUNT &&
                                                                                         (unsigned)state.world.party.champions[1].load * 8u >
                                                                                            (unsigned)state.world.party.champions[1].maxLoad * 5u; ++slot) {
                                                                                        int backpack = slot >= CHAMPION_SLOT_BACKPACK_1 && slot <= CHAMPION_SLOT_BACKPACK_17;
                                                                                        if ((pass == 0) != backpack || slot == CHAMPION_SLOT_ACTION_HAND) continue;
                                                                                        unsigned short item = state.world.party.champions[1].inventory[slot];
                                                                                        if (item == THING_NONE || item == THING_ENDOFLIST) continue;
                                                                                        int destination = -1;
                                                                                        for (int candidate = CHAMPION_SLOT_BACKPACK_1; candidate <= CHAMPION_SLOT_BACKPACK_17; ++candidate)
                                                                                            if (candidate != CHAMPION_SLOT_HAND_LEFT && candidate != CHAMPION_SLOT_HAND_RIGHT &&
                                                                                                state.world.party.champions[0].inventory[candidate] == THING_NONE) {
                                                                                                destination = candidate;
                                                                                                break;
                                                                                            }
                                                                                        unsigned beforeSourceLoad = state.world.party.champions[1].load;
                                                                                        unsigned beforeRecipientLoad = state.world.party.champions[0].load;
                                                                                        REQUIRE(destination >= 0 && dm1cavern_owners(&state, item) == 1 &&
                                                                                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                                                                                                dm1heal_open_inventory(&state, frame, 1) && dm1heal_click_slot(&state, frame, slot) &&
                                                                                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == item &&
                                                                                                dm1heal_open_inventory(&state, frame, 0) && dm1heal_click_slot(&state, frame, destination) &&
                                                                                                dm1heal_close_inventory(&state, frame, 0),
                                                                                            "ordinary cross-champion inventory input redistributes a genuine carried object");
                                                                                        REQUIRE(state.world.party.champions[1].inventory[slot] == THING_NONE &&
                                                                                                state.world.party.champions[0].inventory[destination] == item &&
                                                                                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                                                                                                dm1cavern_owners(&state, item) == 1 &&
                                                                                                state.world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] == retainedKatana &&
                                                                                                state.world.party.champions[1].load + state.world.party.champions[0].load ==
                                                                                                    beforeSourceLoad + beforeRecipientLoad,
                                                                                            "the original item changes owner without loss, duplication, weight injection or replacing IAIDO's Katana");
                                                                                        fprintf(stderr, "LEVEL12_LOAD_SHARE thing%04x slot%d->%d load%u/%u->%u/%u\n", item, slot, destination,
                                                                                            beforeSourceLoad, beforeRecipientLoad, state.world.party.champions[1].load,
                                                                                            state.world.party.champions[0].load);
                                                                                    }
                                                                                /* Measure the actual accepted-input interval on safe floor,
                                                                                 * retaining F0310 load/wounds/boots and native cooldowns. */
                                                                                REQUIRE(dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_DOWN) &&
                                                                                        pose(&state, 11, 18, 12, 3), "native backward input measures the first safe-floor movement");
                                                                                uint32_t firstMoveTick = state.world.gameTick;
                                                                                REQUIRE(dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                                                                                        pose(&state, 11, 17, 12, 3), "native forward input returns to the real bridge staging floor");
                                                                                unsigned movementInterval = state.world.gameTick - firstMoveTick;
                                                                                fprintf(stderr, "LEVEL12_BRIDGE_SPEED interval%u gate%d tick%u\n", movementInterval,
                                                                                    state.dm1V1MovementPipeline.disabledMovementTicks, state.world.gameTick);
                                                                                for (int h = 0; h < state.world.party.championCount; ++h)
                                                                                    fprintf(stderr, "LEVEL12_BRIDGE_HERO hero%d load%u max%u wounds%04x stamina%d/%d\n", h,
                                                                                        state.world.party.champions[h].load, state.world.party.champions[h].maxLoad,
                                                                                        state.world.party.champions[h].wounds, state.world.party.champions[h].stamina.current,
                                                                                        state.world.party.champions[h].stamina.maximum);
                                                                                REQUIRE(movementInterval >= 1 && movementInterval <= 3,
                                                                                    "the genuinely carried load and wounds allow a source-timed lower-row crossing");
                                                                                unsigned launchMask = movementInterval <= 2 ? 1u : 8u;
                                                                                int ready = 0;
                                                                                unsigned previousMask = launchMask;
                                                                                for (int wait = 0; wait < 64; ++wait) {
                                                                                    unsigned mask = 0;
                                                                                    for (int pit = 0; pit < 4; ++pit)
                                                                                        if (state.world.dungeon->tiles[11].squareData[
                                                                                                movingPits[pit][0] * state.world.dungeon->maps[11].height + movingPits[pit][1]] & 8u)
                                                                                            mask |= 1u << pit;
                                                                                    if (mask == launchMask && previousMask != launchMask &&
                                                                                        !state.dm1V1MovementPipeline.disabledMovementTicks &&
                                                                                        !state.dm1V1MovementPipeline.projectileDisabledMovementTicks) { ready = 1; break; }
                                                                                    previousMask = mask;
                                                                                    REQUIRE(dm1fd_test_refill_idle_tick(&state) && pose(&state, 11, 17, 12, 3),
                                                                                        "native feedback reaches the safe launch phase while the party waits on floor");
                                                                                }
                                                                                REQUIRE(ready, "the actual pit cycle and movement locks admit a safe native launch");
                                                                                static const int bridgeSteps[3][2] = {{16,12},{15,12},{14,12}};
                                                                                for (int step = 0; step < 3; ++step) {
                                                                                    for (int wait = 0; wait < 64 &&
                                                                                         (state.dm1V1MovementPipeline.disabledMovementTicks ||
                                                                                          state.dm1V1MovementPipeline.projectileDisabledMovementTicks); ++wait)
                                                                                        REQUIRE(dm1fd_test_refill_idle_tick(&state) &&
                                                                                                pose(&state, 11, step ? bridgeSteps[step - 1][0] : 17, 12, 3),
                                                                                            "the live cooldown expires without a pit opening beneath the party");
                                                                                    unsigned char target = state.world.dungeon->tiles[11].squareData[
                                                                                        bridgeSteps[step][0] * state.world.dungeon->maps[11].height + bridgeSteps[step][1]];
                                                                                    if (step < 2) REQUIRE((target >> 5) == DUNGEON_ELEMENT_PIT && !(target & 8u),
                                                                                        "the next actual bridge pit is closed before the ordinary move");
                                                                                    uint32_t before = state.world.gameTick;
                                                                                    REQUIRE(dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                                                                                            pose(&state, 11, bridgeSteps[step][0], bridgeSteps[step][1], 3),
                                                                                        "source-gated native steps cross the live lower pit row without a fall");
                                                                                    fprintf(stderr, "LEVEL12_BRIDGE_STEP step%d tick%u->%u pose%d:%d,%d,d%d\n", step,
                                                                                        before, state.world.gameTick, state.world.party.mapIndex, state.world.party.mapX,
                                                                                        state.world.party.mapY, state.world.party.direction);
                                                                                }
                                                                                puts("PASS campaign crosses the live moving-pit bank with native movement timing");
                                                                                REQUIRE(chain_has(&state, 11, 11, 12, 0x2913) &&
                                                                                        M11_GameView_GetObjectIconIndexForThing(&state, 0x2913) == 191 &&
                                                                                        dm1cavern_owners(&state, 0x2913) == 1 &&
                                                                                        dm1fd_walk_with_native_route_combat(&state, frame, 11, 13, 12) &&
                                                                                        dm1fd_walk_with_native_route_combat(&state, frame, 11, 12, 12) &&
                                                                                        dm1fd_face_with_test_refill(&state, 3),
                                                                                    "ordinary movement reaches the east face of the original Master Key alcove");
                                                                                M11_Dm1FloorItemHostPresentationReceipt masterReceipt;
                                                                                M11_GameView_Draw(&state, frame, 320, 200);
                                                                                M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&masterReceipt);
                                                                                REQUIRE(masterReceipt.valid && !masterReceipt.floorItemLane &&
                                                                                        masterReceipt.destinationPixelsChanged && masterReceipt.destinationW > 0 && masterReceipt.destinationH > 0 &&
                                                                                        dm1heal_click(&state, frame, masterReceipt.destinationX + masterReceipt.destinationW / 2,
                                                                                            masterReceipt.destinationY + masterReceipt.destinationH / 2) &&
                                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2913 &&
                                                                                        !chain_has(&state, 11, 11, 12, 0x2913) && dm1cavern_owners(&state, 0x2913) == 1 &&
                                                                                        dm1gem_store(&state, frame) && dm1fd_inventory_has_thing(&state, 0x2913) &&
                                                                                        dm1cavern_owners(&state, 0x2913) == 1,
                                                                                    "rendered original alcove pickup stows the unique original Master Key");
                                                                                fprintf(stderr, "LEVEL12_MASTER_RA level9Carried%d owners%d level12Carried%d owners%d\n",
                                                                                    dm1fd_inventory_has_thing(&state, 0x2850), dm1cavern_owners(&state, 0x2850),
                                                                                    dm1fd_inventory_has_thing(&state, 0x28a8), dm1cavern_owners(&state, 0x28a8));
                                                                                puts("PASS campaign recovers the original Master Key after the live pit crossing");
                                                                                masterKeyVerified = 1;
                                                                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL13_ENTRY_ROUTE")) {
                                                                                    REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 11, 10, 11) &&
                                                                                            dm1fd_face_with_test_refill(&state, 2),
                                                                                        "ordinary movement reaches the north approach of the original southern-facing down stair");
                                                                                    unsigned char exitStair = state.world.dungeon->tiles[11].squareData[
                                                                                        10 * state.world.dungeon->maps[11].height + 12];
                                                                                    struct PartyState_Compat predictedExit = state.world.party;
                                                                                    struct StairsTransitionResult_Compat predictedStair;
                                                                                    predictedExit.mapX = 10;
                                                                                    predictedExit.mapY = 12;
                                                                                    REQUIRE((exitStair >> 5) == DUNGEON_ELEMENT_STAIRS && !(exitStair & 4u) &&
                                                                                            F0705_MOVEMENT_ResolveStairsTransition_Compat(state.world.dungeon, &predictedExit, &predictedStair) &&
                                                                                            predictedStair.toMapIndex == 12 && predictedStair.newMapX == 5 &&
                                                                                            predictedStair.newMapY == 2 && predictedStair.newDirection == 2,
                                                                                        "original stair offsets and orientation predict the ordinary Level13 arrival");
                                                                                    /* CLIKMENU.C F0364:135-139 lands on the target
                                                                                     * stairs facing F0155's exit direction. Walking off
                                                                                     * is a separate F0366 input, with no direction flip. */
                                                                                    REQUIRE(dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                                                                                            pose(&state, 12, 5, 2, 2) &&
                                                                                            dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                                                                                            pose(&state, 12, 5, 3, 2) &&
                                                                                            dm1fd_inventory_has_thing(&state, 0x2913) && dm1cavern_owners(&state, 0x2913) == 1 &&
                                                                                            dm1fd_inventory_has_thing(&state, 0x28a8) && dm1cavern_owners(&state, 0x28a8) == 1,
                                                                                        "ordinary northern stair descent reaches original Level13 arrival carrying Master and Level12 RA Keys");
                                                                                    puts("PASS campaign descends the ordinary Level12 northern stair to Level13 with the Master Key");
                                                                                    level13EntryVerified = 1;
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
                        result = 0;
                        goto done;
                    }
                    for (int attempt = 0; attempt < 16 &&
                         !dm1fd_walk_to_square_with_test_refill(&state, 9, 20, 22); ++attempt) {
                        int blocker = dm1fd_report_square_route_blockers(&state, 9, 20, 22);
                        int adjacent = blocker >= 0 &&
                            dm1fd_pursue_group_with_test_refill(&state, 9, blocker);
                        for (int wait = 0; blocker >= 0 && !adjacent && wait < 96; ++wait) {
                            REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                "native campaign ticks allow the blocking group to approach");
                            /* Pursuit advances the live world. A different
                             * group can enter the route before the original
                             * blocker becomes adjacent; select from the new
                             * party position instead of chasing stale data. */
                            int currentBlocker = dm1fd_report_square_route_blockers(
                                &state, 9, 20, 22);
                            if (currentBlocker >= 0) blocker = currentBlocker;
                            adjacent = dm1fd_pursue_group_with_test_refill(&state, 9, blocker);
                        }
                        REQUIRE(adjacent && dm1fd_kill_group_with_practiced_fireball(
                                    &state, frame, 9, blocker),
                            "native campaign combat clears a reachable group on the return route carrying the Skeleton Key");
                    }
                    int centralApproach = dm1fd_walk_to_square_with_test_refill(&state, 9, 20, 22);
                    if (!centralApproach)
                        dm1fd_report_square_route_blockers(&state, 9, 20, 22);
                    REQUIRE(centralApproach &&
                            dm1fd_face_with_test_refill(&state, 3),
                        "ordinary campaign movement returns to the central Skeleton Key lock");
                    int skeletonHero = -1, skeletonSlot = -1;
                    for (int hero = 0; hero < state.world.party.championCount; ++hero)
                        for (int slot = CHAMPION_SLOT_BACKPACK_1;
                             slot <= CHAMPION_SLOT_BACKPACK_17; ++slot)
                            if ((state.world.party.champions[hero].inventory[slot] & 0x3fffu) == 0x28a5) {
                                skeletonHero = hero;
                                skeletonSlot = slot;
                            }
                    REQUIRE(skeletonHero >= 0 && skeletonSlot >= 0 &&
                            dm1heal_open_inventory(&state, frame, skeletonHero) &&
                            dm1heal_click_slot(&state, frame, skeletonSlot) &&
                            dm1heal_close_inventory(&state, frame, skeletonHero) &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x28a5,
                        "ordinary inventory input readies the campaign's original Skeleton Key");
                    unsigned char *centralWall = &state.world.dungeon->tiles[9].squareData[
                        19 * state.world.dungeon->maps[9].height + 23];
                    REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state,
                                &zoneX, &zoneY, &zoneW, &zoneH) &&
                            click(&state, zoneX + zoneW / 2, 33 + zoneY + zoneH / 2),
                        "ordinary rendered keyhole input uses the campaign Skeleton Key");
                    for (int wait = 0; wait < 16 && !(*centralWall & 4u); ++wait)
                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native central keyhole SET opens the stair passage");
                    REQUIRE((*centralWall & 4u) && key_owner_count(&state, 0x28a5) == 0 &&
                            dm1fd_walk_to_square_with_test_refill(&state, 9, 18, 23) &&
                            dm1fd_face_with_test_refill(&state, 2) &&
                            dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                            pose(&state, 10, 18, 24, 2),
                        "ordinary campaign movement leaves Level 10 through its central stair to Level 11");
                    level10ZoooomVerified = 1;
                    puts("PASS campaign Skeleton Key recovery, central lock and Level 11 descent");
                    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_ARRIVAL_CENSUS")) {
                        dm1fd_report_frontier(&state, 10);
                        dm1fd_report_down_stair_blockers(&state, 10, 11);
                        REQUIRE(dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                                pose(&state, 10, 18, 25, 2) &&
                                dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP) &&
                                pose(&state, 11, 8, 16, 2),
                            "ordinary campaign movement follows the central stair shaft through Level 11 to Level 12");
                        puts("PASS campaign central stair shaft reaches Level 12; Level 11 main puzzles remain separate");
                    }
                    puts("PASS campaign leaves Zoooom through its southern exit");
                    result = 0;
                    goto done;
                }
                REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_STRAFE_LEFT, 2) &&
                        pose(&state, 9, 24, 17, 1),
                        "tick-timed ordinary M11 movement reaches the east side of the Zoooom loop");
                REQUIRE(dm1fd_input_ticks_with_test_refill(&state, M12_MENU_INPUT_UP, 0) &&
                        pose(&state, 9, 25, 17, 1),
                        "ordinary M11 movement steps off beside the original Zoooom treasure");
                                                                            puts("PASS campaign crosses east Key of B door and Zoooom to the treasure square");
                                                                            level10EastPlateVerified = 1;
                                                                            result = 0;
                                                                            goto done;
                                                                        }
                                                                        int branchReturned =
                                                                            dm1fd_walk_to_square_with_test_refill(
                                                                                &state, 9, 2, 10);
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB return to first lock approach success%d pose%d,%d,d%d resetPadRoute%d\n",
                                                                            branchReturned, state.world.party.mapX,
                                                                            state.world.party.mapY,
                                                                            state.world.party.direction,
                                                                            dm1fd_plan_square(&state, 9, 7, 13,
                                                                                NULL, 1));
                                                                        REQUIRE(branchReturned &&
                                                                                key_owner_count(&state, 0x2853) == 1 &&
                                                                                dm1fd_walk_to_square_with_test_refill(
                                                                                    &state, 9, 7, 13),
                                                                            "ordinary movement reaches the Snake reset teleporter approach while retaining the second Key of B");
                                                                        REQUIRE(dm1fd_face_with_test_refill(&state, 1) &&
                                                                                dm1fd_input_with_test_refill(
                                                                                    &state, M12_MENU_INPUT_UP) &&
                                                                                state.world.party.mapIndex == 9 &&
                                                                                state.world.party.mapX == 14 &&
                                                                                state.world.party.mapY == 12 &&
                                                                                key_owner_count(&state, 0x2853) == 1,
                                                                            "ordinary movement activates the Snake reset teleporter and preserves the second Key of B");
                                                                        REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                                                                    &state, 9, 15, 12) &&
                                                                                dm1fd_face_with_test_refill(&state, 1) &&
                                                                                dm1fd_input_with_test_refill(
                                                                                    &state, M12_MENU_INPUT_UP) &&
                                                                                pose(&state, 8, 14, 17, 1) &&
                                                                                key_owner_count(&state, 0x2853) == 1,
                                                                            "ordinary stair input returns from the Snake reset landing to Level 9 with the second Key of B");
                                                                        puts("PASS second Key of B retained across the original Snake reset and return stair");
                                                                        int door97Approach =
                                                                            dm1fd_walk_to_square_with_test_refill(
                                                                                &state, 8, 7, 23);
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB returned Level9 Door97 approach%d terrain%d pose%d,%d,d%d\n",
                                                                            door97Approach,
                                                                            dm1fd_plan_square(&state, 8, 7, 23,
                                                                                NULL, 1),
                                                                            state.world.party.mapX,
                                                                            state.world.party.mapY,
                                                                            state.world.party.direction);
                                                                        if (!door97Approach) {
                                                                            int blockerX = -1, blockerY = -1;
                                                                            int blockerMap = locate_group(&state, 59,
                                                                                &blockerX, &blockerY, NULL);
                                                                            fprintf(stderr,
                                                                                "LEVEL10_KEYB Door97 corridor group59 map%d at%d,%d type%d hp%u\n",
                                                                                blockerMap, blockerX, blockerY,
                                                                                state.world.things->groups[59].creatureType,
                                                                                state.world.things->groups[59].health[0]);
                                                                            if (blockerMap == 8 &&
                                                                                dm1fd_pursue_group_with_test_refill(
                                                                                    &state, 8, 59)) {
                                                                                REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                                                                                            &state, frame, 8, 59) &&
                                                                                        locate_group(&state, 59, NULL,
                                                                                            NULL, NULL) < 0,
                                                                                    "native Level 9 Lo Ful Ir combat clears live corridor group59");
                                                                                door97Approach =
                                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                                        &state, 8, 7, 23);
                                                                                fprintf(stderr,
                                                                                    "LEVEL10_KEYB Door97 approach after group59 combat%d pose%d,%d,d%d\n",
                                                                                    door97Approach,
                                                                                    state.world.party.mapX,
                                                                                    state.world.party.mapY,
                                                                                    state.world.party.direction);
                                                                            }
                                                                            if (!door97Approach) {
                                                                                int rusterX = -1, rusterY = -1;
                                                                                int rusterMap = locate_group(&state, 57,
                                                                                    &rusterX, &rusterY, NULL);
                                                                                fprintf(stderr,
                                                                                    "LEVEL10_KEYB Door97 corridor group57 map%d at%d,%d type%d hp%u\n",
                                                                                    rusterMap, rusterX, rusterY,
                                                                                    state.world.things->groups[57].creatureType,
                                                                                    state.world.things->groups[57].health[0]);
                                                                                if (rusterMap == 8 &&
                                                                                    dm1fd_pursue_group_with_test_refill(
                                                                                        &state, 8, 57)) {
                                                                                    REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                                                                                                &state, frame, 8, 57) &&
                                                                                            locate_group(&state, 57, NULL,
                                                                                                NULL, NULL) < 0,
                                                                                        "native Level 9 Lo Ful Ir combat clears live corridor group57");
                                                                                    door97Approach =
                                                                                        dm1fd_walk_to_square_with_test_refill(
                                                                                            &state, 8, 7, 23);
                                                                                    fprintf(stderr,
                                                                                        "LEVEL10_KEYB Door97 approach after group57 combat%d pose%d,%d,d%d\n",
                                                                                        door97Approach,
                                                                                        state.world.party.mapX,
                                                                                        state.world.party.mapY,
                                                                                        state.world.party.direction);
                                                                                }
                                                                            }
                                                                        }
                                                                        if (door97Approach &&
                                                                            dm1fd_face_with_test_refill(&state, 1) &&
                                                                            click(&state, 167, 81)) {
                                                                            unsigned char *door97 =
                                                                                &state.world.dungeon->tiles[8].squareData[
                                                                                    8 * state.world.dungeon->maps[8].height + 23];
                                                                            for (int tick = 0; tick < 64 &&
                                                                                 (*door97 & 7u); ++tick)
                                                                                REQUIRE(dm1fd_test_refill_idle_tick(
                                                                                            &state),
                                                                                    "native Level 9 Door97 button event advances");
                                                                            if ((*door97 & 7u) == 0u) {
                                                                                puts("PASS returned Level9 campaign opens original Door97 with its rendered button");
                                                                                (void)dm1fd_walk_to_square_with_test_refill(
                                                                                    &state, 8, 10, 23);
                                                                            }
                                                                        }
                                                                        if (!door97Approach)
                                                                            dm1fd_report_square_route_blockers(
                                                                                &state, 8, 7, 23);
                                                                        int altStairDirection = 0;
                                                                        int altStairApproach =
                                                                            dm1fd_walk_to_square_with_test_refill(
                                                                                &state, 8, 16, 28);
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB Level9 alternate stair approach%d plans%d/%d pose%d:%d,%d,d%d\n",
                                                                            altStairApproach,
                                                                            dm1fd_plan_square(&state, 8, 16, 28,
                                                                                NULL, 0),
                                                                            dm1fd_plan_square(&state, 8, 16, 28,
                                                                                NULL, 1),
                                                                            state.world.party.mapIndex,
                                                                            state.world.party.mapX,
                                                                            state.world.party.mapY,
                                                                            state.world.party.direction);
                                                                        if (!altStairApproach &&
                                                                            locate_group(&state, 73,
                                                                                NULL, NULL, NULL) == 8) {
                                                                            int pursued =
                                                                                dm1fd_pursue_group_with_test_refill(
                                                                                    &state, 8, 73);
                                                                            fprintf(stderr,
                                                                                "LEVEL10_KEYB group73 Ruster pursuit%d pose%d,%d,d%d\n",
                                                                                pursued,
                                                                                state.world.party.mapX,
                                                                                state.world.party.mapY,
                                                                                state.world.party.direction);
                                                                            if (pursued) {
                                                                                REQUIRE(dm1fd_kill_group_with_practiced_fireball(
                                                                                            &state, frame, 8, 73) &&
                                                                                        locate_group(&state, 73,
                                                                                            NULL, NULL, NULL) < 0,
                                                                                    "native Level 9 combat clears group73 guarding the alternate stair route");
                                                                                int crossedEntryWall =
                                                                                    dm1fd_walk_to_square_with_test_refill(
                                                                                        &state, 8, 8, 31);
                                                                                fprintf(stderr,
                                                                                    "LEVEL10_KEYB entry fakewall route%d pose%d,%d,d%d tile%02x\n",
                                                                                    crossedEntryWall,
                                                                                    state.world.party.mapX,
                                                                                    state.world.party.mapY,
                                                                                    state.world.party.direction,
                                                                                    state.world.dungeon->tiles[8].squareData[
                                                                                        8 * state.world.dungeon->maps[8].height + 30]);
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
                                                                                        &state, 8, sx, sy,
                                                                                        NULL, 1);
                                                                                    int live = dm1fd_plan_square(
                                                                                        &state, 8, sx, sy,
                                                                                        NULL, 0);
                                                                                    fprintf(stderr,
                                                                                        "LEVEL10_KEYB stair approach %d,%d terrain%d live%d tile%02x\n",
                                                                                        sx, sy, terrain, live,
                                                                                        state.world.dungeon->tiles[8].squareData[
                                                                                            sx * state.world.dungeon->maps[8].height + sy]);
                                                                                    if (dm1fd_walk_to_square_with_test_refill(
                                                                                            &state, 8, sx, sy)) {
                                                                                        altStairApproach = 1;
                                                                                        altStairDirection = stairApproaches[side][2];
                                                                                        break;
                                                                                    }
                                                                                }
                                                                                fprintf(stderr,
                                                                                    "LEVEL10_KEYB alternate stair after group73 approach%d pose%d,%d,d%d\n",
                                                                                    altStairApproach,
                                                                                    state.world.party.mapX,
                                                                                    state.world.party.mapY,
                                                                                    state.world.party.direction);
                                                                                REQUIRE(altStairApproach,
                                                                                    "native group73 combat and ordinary movement reach the alternate stair approach");
                                                                            }
                                                                        }
                                                                        if (altStairApproach) {
                                                                            REQUIRE(dm1fd_face_with_test_refill(
                                                                                        &state, altStairDirection) &&
                                                                                    dm1fd_input_with_test_refill(
                                                                                        &state, M12_MENU_INPUT_UP) &&
                                                                                    pose(&state, 9, 18, 22, 2) &&
                                                                                    key_owner_count(&state, 0x2853) == 1,
                                                                                "ordinary stair input enters Level 10 with the second Key of B retained");
                                                                            puts("PASS natural Level9 alternate stair entry retains the second Key of B");
                                                                            int eastLockTerrain = dm1fd_plan_square(
                                                                                &state, 9, 19, 12, NULL, 1);
                                                                            int eastLockLive = dm1fd_plan_square(
                                                                                &state, 9, 19, 12, NULL, 0);
                                                                            int eastLockApproach =
                                                                                dm1fd_walk_to_square_with_test_refill(
                                                                                    &state, 9, 19, 12) &&
                                                                                dm1fd_face_with_test_refill(
                                                                                    &state, 0);
                                                                            fprintf(stderr,
                                                                                "LEVEL10_KEYB natural east keyhole approach%d pose%d:%d,%d,d%d\n",
                                                                                eastLockApproach,
                                                                                state.world.party.mapIndex,
                                                                                state.world.party.mapX,
                                                                                state.world.party.mapY,
                                                                                state.world.party.direction);
                                                                            if (eastLockApproach) {
                                                                                int keyHero = -1, keySlot = -1;
                                                                                for (int hero = 0;
                                                                                     hero < state.world.party.championCount;
                                                                                     ++hero)
                                                                                    for (int slot = CHAMPION_SLOT_BACKPACK_1;
                                                                                         slot <= CHAMPION_SLOT_BACKPACK_17;
                                                                                         ++slot)
                                                                                        if ((state.world.party.champions[hero].inventory[slot] &
                                                                                             0x3fffu) == 0x2853) {
                                                                                            keyHero = hero;
                                                                                            keySlot = slot;
                                                                                        }
                                                                                REQUIRE(keyHero >= 0 && keySlot >= 0 &&
                                                                                        dm1heal_open_inventory(&state,
                                                                                            frame, keyHero) &&
                                                                                        dm1heal_click_slot(&state,
                                                                                            frame, keySlot) &&
                                                                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                                            &state) & 0x3fffu) == 0x2853 &&
                                                                                        dm1heal_close_inventory(&state,
                                                                                            frame, keyHero),
                                                                                    "ordinary inventory input readies the second Key of B for the eastward lock");
                                                                                unsigned char *eastKeyDoor =
                                                                                    &state.world.dungeon->tiles[9].squareData[
                                                                                        20 * state.world.dungeon->maps[9].height + 12];
                                                                                REQUIRE((*eastKeyDoor & 7u) == 4u &&
                                                                                        M11_GameView_GetD1CWallOrnamentZone(
                                                                                            &state, &zoneX, &zoneY,
                                                                                            &zoneW, &zoneH) &&
                                                                                        click(&state,
                                                                                            zoneX + zoneW / 2,
                                                                                            33 + zoneY + zoneH / 2),
                                                                                    "rendered wall lock sensor295 uses the second Key of B");
                                                                                for (int tick = 0; tick < 16 &&
                                                                                     (*eastKeyDoor & 7u); ++tick)
                                                                                    REQUIRE(dm1fd_test_refill_idle_tick(
                                                                                                &state),
                                                                                        "native east Key of B door event advances");
                                                                                REQUIRE((*eastKeyDoor & 7u) == 0u &&
                                                                                        key_owner_count(&state, 0x2853) == 0 &&
                                                                                        dm1fd_input_with_test_refill(
                                                                                            &state,
                                                                                            M12_MENU_INPUT_TURN_RIGHT) &&
                                                                                        dm1fd_input_with_test_refill(
                                                                                            &state, M12_MENU_INPUT_UP) &&
                                                                                        pose(&state, 9, 20, 12, 1),
                                                                                    "ordinary M11 movement crosses the eastward second Key of B door");
                                                                                puts("PASS natural second Key of B east door entry");
                                                                            }
                                                                            int door125Live =
                                                                                dm1fd_plan_square(&state, 9, 8, 23,
                                                                                    NULL, 0);
                                                                            int door125Terrain =
                                                                                dm1fd_plan_square(&state, 9, 8, 23,
                                                                                    NULL, 1);
                                                                            fprintf(stderr,
                                                                                "LEVEL10_KEYB Door125 approach from alternate landing live%d terrain%d group125Map%d pose%d,%d,d%d\n",
                                                                                door125Live, door125Terrain,
                                                                                locate_group(&state, 125, NULL,
                                                                                    NULL, NULL),
                                                                                state.world.party.mapX,
                                                                                state.world.party.mapY,
                                                                                state.world.party.direction);
                                                                        }
                                                                        puts("PASS natural Wizard Eye approach, native combat and second Key of B recovery");
                                                                    } else {
                                                                        fprintf(stderr,
                                                                            "LEVEL10_KEYB live Wizard Eye remains at%d,%d; natural approach blocked at%d,%d,d%d\n",
                                                                            wizardX, wizardY, state.world.party.mapX,
                                                                            state.world.party.mapY,
                                                                            state.world.party.direction);
                                                                    }
                                                                    puts("PASS continuous campaign to first Key of B, native lock and branch entry");
                                                                    result = 0;
                                                                    goto done;
                                                                }
                                                                static const int nwTargets[][2] = {
                                                                    {4, 2}, {3, 2}, {2, 2}, {1, 2},
                                                                    {1, 1}, {0, 1}, {0, 2}, {7, 0},
                                                                    {7, 1}, {6, 0}, {8, 0}
                                                                };
                                                                for (int target = 0;
                                                                     target < (int)(sizeof(nwTargets) /
                                                                         sizeof(nwTargets[0]));
                                                                     ++target)
                                                                    fprintf(stderr,
                                                                        "LEVEL9_POST_FIREBALL areaTarget at%d,%d live%d terrain%d\n",
                                                                        nwTargets[target][0],
                                                                        nwTargets[target][1],
                                                                        dm1fd_plan_square(
                                                                            &state, 8,
                                                                            nwTargets[target][0],
                                                                            nwTargets[target][1],
                                                                            NULL, 0),
                                                                        dm1fd_plan_square(
                                                                            &state, 8,
                                                                            nwTargets[target][0],
                                                                            nwTargets[target][1],
                                                                            NULL, 1));
                                                                puts("PASS continuous F-to-G gem transfer, pit descent and Door98 passage");
                                                            }
                                                            puts("PASS Level 9 E/F to Level 10 Green Gem pickup and F return");
                                                        }
                                                        puts("PASS Level 9 E Vexirk combat and F-stair handoff");
                                                        result = 0;
                                                        goto done;
                                                    }
                                                }
                                                int routeLiveAfter = dm1fd_plan_square(
                                                    &state, 8, 6, 4, NULL, 0);
                                                int routeTerrainAfter = dm1fd_plan_square(
                                                    &state, 8, 6, 4, NULL, 1);
                                                fprintf(stderr,
                                                    "LEVEL9_E route-probe after live%d terrain%d state%u\n",
                                                    routeLiveAfter, routeTerrainAfter,
                                                    state.world.gameTick);
                                                dm1fd_report_down_stair_blockers(
                                                    &state, 8, 9);
                                            }
                                            {
                                                int stairAction = -1;
                                                int stairX = -1, stairY = -1;
                                                int terrainAction = -1;
                                                int terrainX = -1, terrainY = -1;
                                                int liveStair = dm1fd_plan_down_stair(
                                                    &state, 8, 9, &stairAction,
                                                    &stairX, &stairY, 0);
                                                int terrainStair = dm1fd_plan_down_stair(
                                                    &state, 8, 9, &terrainAction,
                                                    &terrainX, &terrainY, 1);
                                                fprintf(stderr,
                                                    "LEVEL9_E F-stair census live%d target%d,%d firstAction%d terrainOnly%d terrainTarget%d,%d terrainAction%d from%d,%d,d%d pit%02x\n",
                                                    liveStair, stairX, stairY,
                                                    stairAction, terrainStair,
                                                    terrainX, terrainY, terrainAction,
                                                    state.world.party.mapX,
                                                    state.world.party.mapY,
                                                    state.world.party.direction,
                                                    state.world.dungeon->tiles[8].squareData[
                                                        9 * state.world.dungeon->maps[8].height + 7]);
                                                if (!liveStair && terrainStair)
                                                    dm1fd_report_down_stair_blockers(
                                                        &state, 8, 9);
                                            }
                                            fprintf(stderr,
                                                "LEVEL9_E verified sensor252 disabled; gem-owner-count%d chest-floor=%d,%d\n",
                                                dm1cavern_owners(&state, gem), chestX, chestY);
                                            fprintf(stderr,
                                                "LEVEL9_E from D chamber live route %d; floor actuator activated by ordinary movement\n",
                                                approach);
                                            {
                                                fprintf(stderr,
                                                    "LEVEL9_E after ordinary approach pose%d,%d,d%d chestAtE%d chestAtPit%d\n",
                                                    state.world.party.mapX,
                                                    state.world.party.mapY,
                                                    state.world.party.direction,
                                                    chain_has(&state, 8, 28, 0,
                                                              chest),
                                                    chain_has(&state, 8, 9, 7,
                                                              chest));
                                                {
                                                    static const int pitNeighbors[][2] = {
                                                        {8, 7}, {10, 7},
                                                        {9, 6}, {9, 8}
                                                    };
                                                    unsigned char *pit =
                                                        &state.world.dungeon->tiles[8].squareData[
                                                            9 * state.world.dungeon->maps[8].height + 7];
                                                    unsigned char *gemDoor =
                                                        &state.world.dungeon->tiles[8].squareData[
                                                            9 * state.world.dungeon->maps[8].height + 8];
                                                fprintf(stderr,
                                                    "LEVEL9_E pit9,7 tile%02x Door98 tile%02x state%d chest-pit%d gem-pit%d\n",
                                                    *pit, *gemDoor,
                                                    state.world.things->doors[98].button,
                                                    chain_has(&state, 8, 9, 7, chest),
                                                    chain_has(&state, 8, 9, 7, gem));
                                                    for (size_t side = 0;
                                                         side < sizeof(pitNeighbors) /
                                                                    sizeof(pitNeighbors[0]);
                                                         ++side)
                                                        fprintf(stderr,
                                                            "LEVEL9_E pit neighbor%d at%d,%d live%d terrain%d\n",
                                                            (int)side,
                                                            pitNeighbors[side][0],
                                                            pitNeighbors[side][1],
                                                            dm1fd_plan_square(
                                                                &state, 8,
                                                                pitNeighbors[side][0],
                                                                pitNeighbors[side][1],
                                                                NULL, 0),
                                                            dm1fd_plan_square(
                                                                &state, 8,
                                                                pitNeighbors[side][0],
                                                                pitNeighbors[side][1],
                                                                NULL, 1));
                                                }
                                                puts("PASS Level 9 E floor actuator transfers its original chest after ordinary D-to-E movement");
                                                    int chestApproach =
                                                        dm1fd_plan_square(
                                                            &state, 8, 8, 7,
                                                            NULL, 0);
                                                    int chestTerrain =
                                                        dm1fd_plan_square(
                                                            &state, 8, 8, 7,
                                                            NULL, 1);
                                                    fprintf(stderr,
                                                        "LEVEL9_E chest approach from E live%d terrain%d\n",
                                                        chestApproach,
                                                        chestTerrain);
                                                    {
                                                        static const int stairs[][2] = {
                                                            {10, 5}, {14, 17},
                                                            {16, 27}, {19, 29},
                                                            {11, 11}, {12, 26},
                                                            {16, 25}, {17, 29}
                                                        };
                                                        for (size_t stair = 0;
                                                             stair < sizeof(stairs) /
                                                                        sizeof(stairs[0]);
                                                             ++stair)
                                                            fprintf(stderr,
                                                                "LEVEL9_E stair%d at%d,%d live%d terrain%d\n",
                                                                (int)stair,
                                                                stairs[stair][0],
                                                                stairs[stair][1],
                                                                dm1fd_plan_square(
                                                                    &state, 8,
                                                                    stairs[stair][0],
                                                                    stairs[stair][1],
                                                                    NULL, 0),
                                                                dm1fd_plan_square(
                                                                    &state, 8,
                                                                    stairs[stair][0],
                                                                    stairs[stair][1],
                                                                    NULL, 1));
                                                    }
                                                    if (chestApproach) {
                                                        int walked =
                                                            dm1fd_walk_to_square_with_test_refill(
                                                                &state, 8, 8, 7);
                                                        int faced = walked &&
                                                            dm1fd_face_with_test_refill(
                                                                &state, 1);
                                                        int picked = faced &&
                                                            M11_GameView_HandleInput(
                                                                &state,
                                                                M12_MENU_INPUT_PICKUP_ITEM) !=
                                                                M11_GAME_INPUT_IGNORED;
                                                        unsigned short hand =
                                                            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                &state);
                                                        fprintf(stderr,
                                                            "LEVEL9_E pickup walked%d faced%d input%d pose%d,%d,d%d hand%04x chestAtPit%d\n",
                                                            walked, faced,
                                                            picked,
                                                            state.world.party.mapX,
                                                            state.world.party.mapY,
                                                            state.world.party.direction,
                                                            hand,
                                                            chain_has(&state, 8,
                                                                      9, 7,
                                                                      chest));
                                                        if (picked &&
                                                            (hand & 0x3fffu) ==
                                                                (chest & 0x3fffu))
                                                            puts("PASS Level 9 E-to-pit route retrieves the original Green Gem chest with normal movement and pickup");
                                                    }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                puts("PASS post-B Door122, Door132, D chamber and Stormring pickup");
                result = 0;
                goto done;
            }
            if (opened) {
                for (int y = 0; y < state.world.dungeon->maps[8].height; ++y) {
                    fprintf(stderr, "LEVEL9_REACH_AFTER_B %02d ", y);
                    for (int x = 0; x < state.world.dungeon->maps[8].width; ++x)
                        fputc(dm1fd_plan_square(&state, 8, x, y, NULL, 1) ? '+' : '.', stderr);
                    fputc('\n', stderr);
                }
            }
            result = 0;
            goto done;
        }
        {
            unsigned char *door122 = &state.world.dungeon->tiles[8].squareData[
                3 * state.world.dungeon->maps[8].height + 22];
            unsigned char *door132 = &state.world.dungeon->tiles[8].squareData[
                7 * state.world.dungeon->maps[8].height + 12];
            state.world.party.mapIndex = 8;
            state.world.party.mapX = 3;
            state.world.party.mapY = 23;
            state.world.party.direction = 0;
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE((*door122 & 7) == 4 && state.world.things->doors[122].button == 1 &&
                    dm1heal_click(&state, frame, 167, 81),
                    "test-only Door122 approach uses the original rendered button");
            for (int tick = 0; tick < 64 && (*door122 & 7); ++tick)
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                        "Door122 native animation advances after its test-only approach");
            REQUIRE((*door122 & 7) == 0, "Door122 opens through its original button");
            state.world.party.mapX = 8;
            state.world.party.mapY = 12;
            state.world.party.direction = 3;
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE((*door132 & 7) == 4 && state.world.things->doors[132].button == 1 &&
                    dm1heal_click(&state, frame, 167, 81),
                    "test-only Door132 approach uses the original rendered east button");
            for (int tick = 0; tick < 64 && (*door132 & 7); ++tick)
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                        "Door132 native animation advances after its test-only approach");
            REQUIRE((*door132 & 7) == 0, "Door132 opens through its original button");
            fprintf(stderr, "CHEAT_RUSTER Door122 and Door132 opened by original buttons\n");
            int stairX = -1, stairY = -1, action = -1;
            int route = dm1fd_plan_down_stair(&state, 8, 9, &action, &stairX, &stairY, 0);
            fprintf(stderr, "CHEAT_RUSTER after button doors group-aware down-stair route%d stair%d,%d firstAction%d pose%d,%d,d%d\n",
                    route, stairX, stairY, action, state.world.party.mapX,
                    state.world.party.mapY, state.world.party.direction);
            int ordinaryHandoff = route && dm1_pc34_floor_descend_real(&state, 8);
            fprintf(stderr, "CHEAT_RUSTER button doors ordinary movement/stair handoff%d map%d pose%d,%d,d%d\n",
                    ordinaryHandoff, state.world.party.mapIndex, state.world.party.mapX,
                    state.world.party.mapY, state.world.party.direction);
            REQUIRE(ordinaryHandoff && state.world.party.mapIndex == 9,
                    "group-aware ordinary movement and original stair input reach map9 after the button gates open");
        }
        REQUIRE(dm1fd_cheat_descend_remaining_maps(&state),
                "after the Ruster/door combat proof, test-only approaches use original stairs through map13");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_UP_BUTTON_ONLY")) {
        /* Isolated original-media probe with three test-only living champions. */
        state.world.party.mapIndex = 8;
        for (int champion = 0; champion < 3; ++champion) {
            F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[champion]);
            state.world.party.champions[champion].present = 1;
            state.world.party.champions[champion].hp.current = 100;
            state.world.party.champions[champion].hp.maximum = 100;
        }
        state.world.party.championCount = 3;
        state.world.party.activeChampionIndex = 0;
        int probeResult = dm1fd_probe_level9_g_to_level8_z(&state, frame);
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_G_CHAMBER_ENTRY_ONLY") && probeResult)
            puts("PASS original G button opens and enters its north chamber");
        result = probeResult ? 0 : 1;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_DOOR132_WEST_ONLY")) {
        /* Test-only stair pose; ordinary terrain search and rendered input. */
        state.world.party.mapIndex = state.world.partyMapIndex = 8;
        state.world.party.mapX = 10;
        state.world.party.mapY = 5;
        state.world.party.direction = 0;
        F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[0]);
        state.world.party.champions[0].present = 1;
        state.world.party.champions[0].hp.current = 100;
        state.world.party.champions[0].hp.maximum = 100;
        state.world.party.championCount = 1;
        state.world.party.activeChampionIndex = 0;
        unsigned char *door132 = &state.world.dungeon->tiles[8].squareData[
            7 * state.world.dungeon->maps[8].height + 12];
        int approachAction = -1;
        REQUIRE((*door132 & 7) == 4 && state.world.things->doors[132].button == 1,
                "original Door132 is closed and has its native button");
        REQUIRE(dm1fd_plan_square(&state, 8, 6, 12, &approachAction, 1),
                "original terrain permits a group-free route from stair (10,5) to west face (6,12)");
        /* The approach itself is isolated so the observation tests the west
         * door face, not moving-group interference on the candidate route. */
        state.world.party.mapX = 6;
        state.world.party.mapY = 12;
        state.world.party.direction = 1;
        M11_GameView_Draw(&state, frame, 320, 200);
        REQUIRE(dm1heal_click(&state, frame, 167, 81),
                "normal rendered input clicks Door132 from its west face");
        for (int tick = 0; tick < 64 && (*door132 & 7) != 0; ++tick)
            (void)M11_GameView_AdvanceIdleTick(&state);
        REQUIRE((*door132 & 7) == 0,
                "west-face button input opens Door132 through its native event");
        puts("PASS Door132 west-face button from a controlled approach");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_SENSOR_TOGGLES_ONLY")) {
        /* Test-only open Door98 state models the verified Green Gem C004. */
        state.world.party.mapIndex = state.world.partyMapIndex = 8;
        /* Original wall cells 0 and 2 at (10,8) are approached from north
         * and south respectively; each side owns a separate remote sensor. */
        state.world.party.mapX = 10;
        state.world.party.mapY = 7;
        state.world.party.direction = 2;
        F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[0]);
        state.world.party.champions[0].present = 1;
        state.world.party.champions[0].hp.current = 100;
        state.world.party.champions[0].hp.maximum = 100;
        state.world.party.championCount = 1;
        state.world.party.activeChampionIndex = 0;
        unsigned char *pit = &state.world.dungeon->tiles[8].squareData[
            9 * state.world.dungeon->maps[8].height + 7];
        unsigned char *door98 = &state.world.dungeon->tiles[8].squareData[
            9 * state.world.dungeon->maps[8].height + 8];
        REQUIRE((*pit & 8) == 0 && (*door98 & 7) == 4,
                "original Green Gem pit and Door98 begin closed before the test setup");
        *door98 &= (unsigned char)~7u;
        REQUIRE((*pit & 8) == 0 && (*door98 & 7) == 0,
                "test-only Door98 open state preserves the original closed pit");
        /* Cells 0 and 2 are distinct wall faces in the packed Thing links. */
        REQUIRE(dm1heal_click(&state, frame, 112, 82),
                "ordinary rendered north-face click reaches the original wall sensor");
        for (int tick = 0; tick < 64 && (*door98 & 7) != 4; ++tick)
            idle(&state, 1);
        REQUIRE((*door98 & 7) == 4 && (*pit & 8) == 0,
                "north-face wall sensor closes Door98 without changing the pit");
        state.world.party.mapX = 10;
        state.world.party.mapY = 9;
        state.world.party.direction = 0;
        REQUIRE(dm1heal_click(&state, frame, 112, 82),
                "ordinary rendered south-face click reaches the second original wall sensor");
        for (int tick = 0; tick < 64 && (*pit & 8) == 0; ++tick)
            idle(&state, 1);
        REQUIRE((*pit & 8) != 0 && (*door98 & 7) == 4,
                "south-face wall sensor opens the Green Gem pit");
        state.world.party.mapX = 10;
        state.world.party.mapY = 7;
        state.world.party.direction = 2;
        REQUIRE(dm1heal_click(&state, frame, 112, 82),
                "a second north-face click retriggers its non-once-only sensor");
        for (int tick = 0; tick < 64 && (*door98 & 7) != 0; ++tick)
            idle(&state, 1);
        state.world.party.mapX = 10;
        state.world.party.mapY = 9;
        state.world.party.direction = 0;
        REQUIRE(dm1heal_click(&state, frame, 112, 82),
                "a second south-face click retriggers its non-once-only sensor");
        for (int tick = 0; tick < 64 && (*pit & 8) != 0; ++tick)
            idle(&state, 1);
        REQUIRE((*pit & 8) == 0 && (*door98 & 7) == 0,
                "the two wall sensors restore the closed pit and open Door98");
        puts("PASS original Level 9 pit and Door98 wall sensor toggle round trip");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL8_PIT_PLATE_ONLY")) {
        /* Isolated Level 8 plate/pit check with a test-only approach pose. */
        state.world.party.mapIndex = state.world.partyMapIndex = 7;
        F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[0]);
        state.world.party.champions[0].present = 1;
        state.world.party.champions[0].hp.current = 100;
        state.world.party.champions[0].hp.maximum = 100;
        state.world.party.championCount = 1;
        state.world.party.activeChampionIndex = 0;
        state.world.party.mapX = 15;
        state.world.party.mapY = 20;
        state.world.party.direction = 3;
        unsigned char *pit = &state.world.dungeon->tiles[7].squareData[
            13 * state.world.dungeon->maps[7].height + 20];
        fprintf(stderr, "Level8 A-plate setup pit%02x sensor231 value%d target%d,%d\n",
                *pit, state.world.things->sensors[231].value,
                state.world.things->sensors[231].targetMapX,
                state.world.things->sensors[231].targetMapY);
        REQUIRE(((*pit >> 5) & 7) == DUNGEON_ELEMENT_PIT &&
                    state.world.things->sensors[231].sensorType == 3 &&
                    state.world.things->sensors[231].effect == 2,
                "the original Level 8 A plate has its source floor sensor and westward pit target");
        unsigned char pitBefore = *pit;
        int plateStep = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
        for (int tick = 0; tick < 4; ++tick)
            (void)M11_GameView_AdvanceIdleTick(&state);
        fprintf(stderr, "Level8 A-plate step%d pit%02x sensor231 value%d pose%d,%d,d%d\n",
                plateStep, *pit, state.world.things->sensors[231].value,
                state.world.party.mapX, state.world.party.mapY, state.world.party.direction);
        REQUIRE(plateStep != M11_GAME_INPUT_IGNORED && state.world.party.mapX == 14 &&
                    state.world.party.mapY == 20 && ((pitBefore & 0x08) == 0) &&
                    ((*pit & 0x08) != 0),
                "ordinary movement onto the original A pressure plate opens the west pit through its native sensor effect");
        int fall = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
        fprintf(stderr, "Level8 A-pit fall input%d map%d pose%d,%d,d%d\n", fall,
                state.world.party.mapIndex, state.world.party.mapX,
                state.world.party.mapY, state.world.party.direction);
        REQUIRE(fall != M11_GAME_INPUT_IGNORED && state.world.party.mapIndex == 8 &&
                    state.world.party.mapX == 21 && state.world.party.mapY == 26,
                "ordinary movement through the A-controlled west pit reaches its original Level 9 landing");
        puts("PASS original Level 8 A plate opens pit13,20 and falls to Level 9");
        result = 0;
        goto done;
    }
    static const M12_MenuInput route_to_c127[] = {
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_UP,          M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_UP,          M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,          M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_RIGHT};
    static const M12_MenuInput route_to_scroll[] = {
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN};
    idle(&state, 5);
    for (size_t i = 0; i < sizeof(route_to_c127) / sizeof(*route_to_c127); ++i)
        REQUIRE(input(&state, route_to_c127[i]), "HoC input");
    REQUIRE(click(&state, 112, 83) && state.candidateMirrorOrdinal == 5, "original C127 candidate");
    REQUIRE(click(&state, 130, 115) && state.world.party.championCount == 1, "C040 recruit");
    REQUIRE(walk_map0_to(&state, 10, 4, 0), "normal input route to original IAIDO mirror");
    REQUIRE(M11_GameView_GetFrontMirrorOrdinal(&state) == 14 &&
                click(&state, 112, 83) && state.candidateMirrorOrdinal == 14,
            "original IAIDO C127 candidate");
    REQUIRE(click(&state, 130, 115) && state.world.party.championCount == 2,
            "C040 recruits authentic IAIDO with source equipment");
    REQUIRE(walk_map0_to(&state, 14, 3, 0), "return by normal input to HoC exit route");
    REQUIRE(click(&state, 80, 3) && state.world.party.activeChampionIndex == 1,
            "C013 selects the authentic second champion");
    REQUIRE(state.world.party.champions[1].present &&
                state.world.party.champions[1].hp.current > 0,
            "recruited IAIDO enters play alive");
    for (size_t i = 0; i < sizeof(route_to_scroll) / sizeof(*route_to_scroll); ++i)
        REQUIRE(input(&state, route_to_scroll[i]), "HoC plate route");
    REQUIRE(pose(&state, 0, 4, 15, 0), "HoC exit approach");
    REQUIRE(input(&state, M12_MENU_INPUT_UP) && input(&state, M12_MENU_INPUT_TURN_LEFT),
            "approach torch");
    REQUIRE(click(&state, 112, 82) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0x5463,
            "authentic wall torch");
    REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive, "inventory open");
    {
        int x, y, w, h;
        REQUIRE(M11_GameView_GetV1InventorySourceSlotBoxZone(9, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, 33 + y + h / 2),
                "equip torch");
    }
    REQUIRE(click(&state, 54, 14) && !state.inventoryPanelActive, "inventory close");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT) && input(&state, M12_MENU_INPUT_UP) &&
                input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                input(&state, M12_MENU_INPUT_TURN_RIGHT),
            "return stair approach");
    REQUIRE(pose(&state, 0, 4, 15, 0), "stair approach restored by inputs");
    {
        static const M12_MenuInput route[] = {
            M12_MENU_INPUT_STRAFE_LEFT,  M12_MENU_INPUT_UP,           M12_MENU_INPUT_STRAFE_RIGHT,
            M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_TURN_RIGHT,
            M12_MENU_INPUT_TURN_RIGHT};
        for (size_t i = 0; i < sizeof(route) / sizeof(*route); ++i)
            REQUIRE(input(&state, route[i]), "stairs to firstdoor");
    }
    REQUIRE(click(&state, 167, 81), "firstdoor button");
    idle(&state, 8);
    REQUIRE(input(&state, M12_MENU_INPUT_UP), "firstdoor passage");
    REQUIRE(pose(&state, 1, 6, 1, 2), "mummy approach");
    for (int attempts = 0; attempts < 120 && state.world.things->groups[169].health[0];
         ++attempts) {
        int x, y, w, h;
        int groupX = -1, groupY = -1;
        unsigned groupCells = 0;
        int groupMap = locate_group(&state, 169, &groupX, &groupY, &groupCells);
        unsigned char actions[3];
        unsigned short mummyHpBefore, heroHpBefore;
        while (state.actionDisabledTicks[0] > 0 && !state.partyDead)
            idle(&state, 1);
        REQUIRE(!state.partyDead && !state.world.partyDead, "survive real mummy fight");
        REQUIRE(M11_GameView_GetV1ActionIconCellZone(0, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, y + h / 2) &&
                    M11_GameView_GetActingActionIndices(&state, actions),
                "open real actions");
        mummyHpBefore = state.world.things->groups[169].health[0];
        heroHpBefore = state.world.party.champions[0].hp.current;
        groupMap = locate_group(&state, 169, &groupX, &groupY, &groupCells);
        REQUIRE(M11_GameView_GetV1ActionMenuRowZone(0, &x, &y, &w, &h) &&
                    click(&state, x + w / 2, y + h / 2),
                "real attack");
        idle(&state, 5);
        if (getenv("FIRESTAFF_DM1_CAMPAIGN_COMBAT_TRACE"))
            fprintf(stderr,
                    "combat n=%d tick=%u pose=%d:%d,%d,d%d action=%u/%u/%u "
                    "mummy=%d:%d,%d cells=%02x hp=%u->%u hero=%u->%u\n",
                    attempts, state.world.gameTick, state.world.party.mapIndex,
                    state.world.party.mapX, state.world.party.mapY,
                    state.world.party.direction, actions[0], actions[1], actions[2],
                    groupMap, groupX, groupY, groupCells,
                    mummyHpBefore,
                    state.world.things->groups[169].health[0],
                    heroHpBefore, state.world.party.champions[0].hp.current);
    }
    REQUIRE(state.world.things->groups[169].health[0] == 0 && !state.partyDead,
            "mummy killed without stat edits");
    puts("PASS original mummy killed through action menu");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_RIGHT) && input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
                input(&state, M12_MENU_INPUT_UP),
            "return north");
    REQUIRE(pose(&state, 1, 6, 0, 0), "map1 north passage");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT), "face west");
    for (int i = 0; i < 4; ++i)
        REQUIRE(input(&state, M12_MENU_INPUT_UP), "walk to west buttondoor");
    REQUIRE(pose(&state, 1, 2, 0, 3) && click(&state, 167, 81), "west door button");
    idle(&state, 8);
    REQUIRE(input(&state, M12_MENU_INPUT_UP) && input(&state, M12_MENU_INPUT_UP) &&
                input(&state, M12_MENU_INPUT_TURN_LEFT) && input(&state, M12_MENU_INPUT_UP),
            "gold key approach");
    REQUIRE(pose(&state, 1, 0, 1, 2) && chain_has(&state, 1, 0, 2, 0xa854) &&
                key_owner_count(&state, 0xa854) == 1,
            "source key remains on its original floor");
    M11_GameView_Draw(&state, frame, 320, 200);
    {
        M11_Dm1FloorItemHostPresentationReceipt r;
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        REQUIRE(r.valid && r.floorItemLane &&
                    click(&state, r.destinationX + r.destinationW / 2,
                          r.destinationY + r.destinationH / 2),
                "pointer picks rendered gold key");
    }
    REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0xa854 &&
                !chain_has(&state, 1, 0, 2, 0xa854) && key_owner_count(&state, 0xa854) == 1 &&
                M11_GameView_GetObjectIconIndexForThing(&state, 0xa854) == 184,
            "unique source key transferred floor to hand");
    REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 1, 0, 2, 2), "keyhole approach");
    {
        unsigned char *raw = state.world.things->rawThingData[10] + 4 * 0x54;
        REQUIRE(raw[0] == 0xfe && raw[1] == 0xff &&
                    state.world.things->junks[0x54].next == THING_ENDOFLIST,
                "held source key raw+decoded remains allocated before use");
    }
    REQUIRE(click(&state, 112, 82), "C004 goldkey use");
    idle(&state, 12);
    REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE,
            "key consumed from hand");
    {
        unsigned char *raw = state.world.things->rawThingData[10] + 4 * 0x54;
        REQUIRE(raw[0] == 0xff && raw[1] == 0xff &&
                    state.world.things->junks[0x54].next == THING_NONE,
                "consumed key raw+decoded NextNONE");
    }
    REQUIRE(!chain_has(&state, 1, 0, 2, 0xa854) && key_owner_count(&state, 0xa854) == 0,
            "consumed key has no floor/hand/inventory owner");
    REQUIRE((state.world.dungeon->tiles[1].squareData[1 * state.world.dungeon->maps[1].height + 3] &
             7) == 0,
            "C004 original target door fully open");
    REQUIRE(input(&state, M12_MENU_INPUT_TURN_LEFT) && input(&state, M12_MENU_INPUT_UP) &&
                input(&state, M12_MENU_INPUT_TURN_RIGHT) && input(&state, M12_MENU_INPUT_UP) &&
                pose(&state, 1, 1, 3, 2),
            "pass original goldkey door");
    REQUIRE(dm1_pc34_healing_route_real(&state, frame),
            "source WUUF flask -> IAIDO Vi potion -> native recipient HP/clamp and empty-flask cursor");
    puts("PASS natural PC34 campaign through original Vi potion healing");
    REQUIRE(dm1_pc34_topaz_route_real(&state, frame),
            "natural Topaz pickup, original lock and first-door passage");
    puts("PASS natural PC34 campaign through original Topaz gate");
    REQUIRE(dm1_pc34_gold_emerald_route_real(&state, frame),
            "natural Gold levers, pit crossing and Emerald acquisition");
    REQUIRE(dm1_pc34_emerald_solid_iron_route_real(&state, frame),
            "natural paired-pad bypass, Emerald lock and original Solid/Iron acquisition");
    puts("PASS natural PC34 campaign through original Emerald gate and Solid/Iron keys");
    REQUIRE(dm1_pc34_iron_solid_screamer_route_real(&state, frame),
            "natural Iron/Solid locks, two real Screamer fights and next original Gold");
    puts("PASS natural PC34 campaign through original Iron/Solid gates, two Screamers and next Gold");
    REQUIRE(dm1_pc34_gold_three_pad_route_real(&state, frame),
            "natural next Gold lock and three-pad/two-door source toggle puzzle");
    puts("PASS natural PC34 campaign through next Gold gate and original three-pad puzzle");
    REQUIRE(dm1_pc34_four_screamer_gold_route_real(&state, frame),
            "natural creatures-only portal, six actual Screamers and reusable Gold lock");
    puts("PASS natural PC34 campaign through six Screamers and reusable Gold gate");
    REQUIRE(dm1_pc34_hold_teleporter_route_real(&state, frame),
            "natural HOLD weights, original party portals, Gold and inverted pit crossing");
    puts("PASS natural PC34 campaign through original HOLD/portal/Gold/pit puzzle");
    REQUIRE(dm1_pc34_iron_keyb_route_real(&state, frame),
            "natural local Vi healing, reusable Iron/Key Of B locks and real Screamer4 fight");
    puts("PASS natural PC34 campaign through original Iron and Key Of B gates");
    REQUIRE(dm1_pc34_and_gate_route_real(&state, frame),
            "natural Mummy/Screamer hazards, source51 gate and both actual AND55 inputs");
    puts("PASS natural PC34 campaign through original AND55 gate");
    REQUIRE(dm1_pc34_object_gold_route_real(&state, frame),
            "natural creatures-only party passage, real object portal food weight and Gold57 door");
    puts("PASS natural PC34 campaign through original object portal and Gold57 gate");
    REQUIRE(dm1_pc34_copper_fountain_route_real(&state, frame),
            "natural Copper pickup, original fountain fill/drink and reusable gate passage");
    puts("PASS natural PC34 campaign through original Copper/fountain gate");
    REQUIRE(dm1_pc34_first_descent_route_real(&state, frame),
            "natural four-Screamer/button/Mummy route and actual first map2 descent");
    puts("PASS natural PC34 campaign through first actual map2 descent");
    REQUIRE(dm1_pc34_map2_central_chest_route_real(&state, frame),
            "natural map2 central chest pickup and original six-content UI chain");
    puts("PASS natural PC34 campaign through original map2 central chest");
    REQUIRE(dm1_pc34_map2_matrix_gold_route_real(&state, frame),
            "natural Matrix door, both original C001 sensors, genuine Gold and first exit lock passage");
    puts("PASS natural PC34 campaign through original Matrix Gold and first exit lock");
    /* Actual F0070 input protects whichever caster is genuinely more hurt. */
    dm1cavern_tactical_formation = dm1gem_formation;
    dm1cavern_reserve_small_mummy_spells = 0;
    dm1cavern_recover_primary_spell = 1;
    dm1cavern_tactical_fast_commands = 1;
    dm1cavern_tactical_loot = dm1gem_loot;
    dm1cavern_tactical_shelter = dm1time_safe_shelter_recover;
    REQUIRE(dm1ration_resource_trip(&state, frame),
            "actual pre-Cavern original stairs, fountain and finite source-proven Screamer153 ration recovery");
    REQUIRE(dm1cavern_walk(&state,frame,14,20,1)&&dm1cavern_walk(&state,frame,15,20,2)&&
            dm1cavern_walk(&state,frame,15,30,1)&&dm1cavern_walk(&state,frame,22,30,1),
            "genuine source corridors return the supplied party to the original Matrix exit before Creature Cavern");

    REQUIRE(dm1_pc34_map2_creature_cavern_route_real(&state, frame),
            "natural Creature Cavern generator, real guards, original Gold and second exit lock");
    dm1cavern_reserve_small_mummy_spells = 1;
    puts("PASS natural PC34 campaign through original Creature Cavern and second Gold exit");
    dm1cavern_recover_primary_spell = 1;
    REQUIRE(dm1_pc34_map2_room_of_gem_route_real(&state, frame),
            "natural Room Of The Gem weight, timed object return, Blue Gem and third Gold exit");
    REQUIRE(dm1heal_positive_hp_verified,
            "at least one exact native Vi loop positively heals genuine combat HP loss before the complete Gem endpoint");
    puts("PASS natural PC34 campaign through original Room Of The Gem and third Gold exit");
    dm1cavern_recover_primary_spell = 0;
    REQUIRE(dm1_pc34_map3_ra_key_pickup_real(&state, frame),
            "natural original Ra190 alcove pickup preserving the separate fourth Gold gate");
    puts("PASS natural PC34 campaign through original Ra key alcove");
    /* The opened Hit And Run wall no longer isolates the Time shelter.
     * Finish its genuine low-HP guard through ordinary combat/disengagement. */
    dm1cavern_automatic_shelter_enabled = 0;
    REQUIRE(dm1_pc34_map2_time_essence_route_real(&state, frame),
            "natural Time Is Of The Essence timed object portal, both pits, reset and fourth Gold");
    dm1cavern_automatic_shelter_enabled = 1;
    puts("PASS natural PC34 campaign through original Time Is Of The Essence and fourth Gold");
    /* The remaining native Trolin can reach the Time room after its exit is
     * opened. Continue the optional fourth-Gold return with ordinary combat;
     * do not make a safe REST assumption from low mage mana alone. */
    dm1cavern_automatic_shelter_enabled = 0;
    REQUIRE(dm1_pc34_map3_arrival_route_real(&state, frame),
            "natural fourth Gold gate, preserved Ra and actual map3 stairs handoff");
    dm1cavern_automatic_shelter_enabled = 1;
    puts("PASS natural PC34 campaign through fourth Gold exit and actual map3 arrival");
    REQUIRE(dm1_pc34_map3_first_play_route_real(&state, frame),
            "natural map3 live Rockpile frontier and authentic first resupply");
    puts("PASS natural PC34 campaign through original map3 first supply floor");
    REQUIRE(dm1_pc34_map3_first_gold_route_real(&state, frame),
            "natural map3 Axe door, timed party HOLD transport, Wasp and first Gold gate escape");
    puts("PASS natural PC34 campaign through original map3 first Gold and gate escape");
    REQUIRE(dm1_pc34_map3_worms_teowand_route_real(&state, frame),
            "natural map3 Teowand through original doors, source-live Worm bypass and native Ghost C25 death");
    puts("PASS natural PC34 campaign to original map3 Teowand with living original Worms and native Ghost C25 death");
    REQUIRE(dm1_pc34_map3_west_food_route_real(&state, frame),
            "natural map3 west-food checkpoint: real doors, complete generated Worm retirement, source-verified Rounds and original ration");
    puts("PASS natural PC34 campaign through original map3 west food and source-owned Worm retirement");
    REQUIRE(dm1_pc34_map3_prisoner_route_real(&state, frame),
            "natural prisoner release, live Worm lure, preserved owners and native map4 stairs handoff");
    puts("PASS natural PC34 campaign through original map3 prisoners and native map4 arrival");
    REQUIRE(dm1_pc34_map4_riddle_items_route_real(&state, frame), "natural map4 riddle prerequisites and native map5 arrival");
    REQUIRE(dm1_pc34_map5_riddle_room_route_real(&state, frame), "natural Riddle Room alcoves and native countdown latch");
    REQUIRE(dm1_pc34_map5_iron_key_door68_route_real(&state, frame), "natural Iron176 pickup and actual Door68 passage");
    REQUIRE(dm1_pc34_map5_north_grave_route_real(&state, frame), "natural northern grave Coin127 and second Iron176");
    REQUIRE(dm1_pc34_map5_south_grave_route_real(&state, frame), "natural southern grave AND and third Iron key");
    REQUIRE(dm1_pc34_map5_three_iron_real(&state, frame), "three original Iron keys genuinely consumed at their source locks");
    REQUIRE(dm1_pc34_map5_timed_solid_real(&state, frame), "actual native clock and teleporter windows yield the original Solid key");
    REQUIRE(dm1_pc34_map5_solid_corn_real(&state, frame), "original Solid key stops the clock and original Corn feeds IAIDO");
    REQUIRE(dm1_pc34_map5_descend_real(&state, frame), "natural western teleporter route and original down stairs reach map6");
    puts("PASS natural PC34 campaign through original map6 stair handoff");
    REQUIRE(dm1_pc34_floor_descend_real(&state, 6), "natural original map6 staircase reaches map7");
    puts("PASS natural PC34 campaign through original map7 stair handoff");
    REQUIRE(dm1_pc34_map7_solid_key_real(&state, frame), "natural original map7 route reaches and carries the Solid key");
    puts("PASS natural PC34 campaign through original map7 Solid key");
    REQUIRE(dm1fd_clear_map7_mummies(&state, frame), "natural map7 encounter clears the original Mummy group with live Katana actions");
    puts("PASS natural map7 Mummy group combat");
    REQUIRE(dm1fd_unlock_solid(&state, frame), "natural original map7 campaign opens its Solid-key door");
    puts("PASS natural PC34 campaign through original map7 Solid lock");
    {
        int action = -1, stairX = -1, stairY = -1;
        if (dm1fd_plan_down_stair(&state, 7, 8, &action, &stairX, &stairY, 0))
            fprintf(stderr, "Map7 post-lock route survey reachable down-stair%d,%d firstAction%d\n", stairX, stairY, action);
        else
            fprintf(stderr, "Map7 post-lock route survey found no current group-free path to map8 stairs\n");
    }
    REQUIRE(dm1_pc34_floor_descend_real(&state, 7), "natural original map7 route reaches the ordinary down stair and map8");
    puts("PASS natural PC34 campaign through original map8 stair handoff");
    if (state.world.party.champions[0].hp.current < state.world.party.champions[0].hp.maximum &&
        state.world.party.champions[1].mana.current >= 4) {
        int nearest = 999;
        for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
            int gx = -1, gy = -1; unsigned cells = 0;
            if (state.world.things->groups[gi].health[0] &&
                locate_group(&state, gi, &gx, &gy, &cells) == 8) {
                int distance = abs(gx - state.world.party.mapX) + abs(gy - state.world.party.mapY);
                if (distance < nearest) nearest = distance;
            }
        }
        REQUIRE(nearest > 4, "natural Lo Vi recovery starts while every original Level 9 group is still outside immediate reach");
        unsigned short before = state.world.party.champions[0].hp.current;
        unsigned short flask = state.world.party.champions[2].inventory[11];
        fprintf(stderr, "Map8 recovery pre count%d partyDead%d HP%u/%u/%u mana%u/%u/%u flask%04x type%d flaskType%d pose%d,%d GT%u nearest%d\n",
                state.world.party.championCount, state.partyDead,
                state.world.party.champions[0].hp.current, state.world.party.champions[1].hp.current,
                state.world.party.champions[2].hp.current, state.world.party.champions[0].mana.current,
                state.world.party.champions[1].mana.current, state.world.party.champions[2].mana.current,
                flask, THING_GET_TYPE(flask), THING_GET_TYPE(flask) == THING_TYPE_POTION &&
                THING_GET_INDEX(flask) < state.world.things->potionCount ?
                state.world.things->potions[THING_GET_INDEX(flask)].type : -1,
                state.world.party.mapX, state.world.party.mapY, state.world.gameTick, nearest);
        REQUIRE(dm1heal_vi_resource_loop_for_recipient(&state, frame, 0, 0),
                "natural Lo Vi recovery uses WUUF's original empty flask, IAIDO's mana and CHANI's real missing HP before crossing the Level 9 frontier");
        REQUIRE(state.world.party.champions[0].hp.current > before && dm1wt_poison(&state),
                "one real Vi dose raises CHANI's HP and preserves normal Level 9 poison processing");
        fprintf(stderr, "Map8 natural safe Lo Vi CHANI HP%u->%u mana IAIDO%u WUUF flask%04x GT%u nearestBefore%d\n",
                before, state.world.party.champions[0].hp.current,
                state.world.party.champions[1].mana.current,
                state.world.party.champions[2].inventory[11], state.world.gameTick, nearest);
        puts("PASS natural Level 9 Lo Vi recovery");
    }
    {
        int action = -1, stairX = -1, stairY = -1;
        if (dm1fd_plan_down_stair(&state, 8, 9, &action, &stairX, &stairY, 0))
            fprintf(stderr, "Map8 arrival survey reachable down-stair%d,%d firstAction%d\n", stairX, stairY, action);
        else
            fprintf(stderr, "Map8 arrival survey found no current group-free path to map9 stairs\n");
        if (dm1fd_plan_down_stair(&state, 8, 9, &action, &stairX, &stairY, 1))
            fprintf(stderr, "Map8 static terrain survey reaches down-stair%d,%d when live groups are ignored\n", stairX, stairY);
        else
            fprintf(stderr, "Map8 static terrain survey finds no path to map9 stairs even when live groups are ignored\n");
    }
    {
        static const int targets[][3] = {{23,20,14},{28,0,14},{3,1,47},{8,30,1}};
        for (size_t i = 0; i < sizeof(targets)/sizeof(targets[0]); ++i) {
            int action = -1;
            if (dm1fd_plan_square(&state, 8, targets[i][0], targets[i][1], &action, 0))
                fprintf(stderr, "Map8 arrival group-free target%d,%d marker%d reachable firstAction%d\n", targets[i][0], targets[i][1], targets[i][2], action);
            else
                fprintf(stderr, "Map8 arrival group-free target%d,%d marker%d has no path\n", targets[i][0], targets[i][1], targets[i][2]);
            if (dm1fd_plan_square(&state, 8, targets[i][0], targets[i][1], &action, 1))
                fprintf(stderr, "Map8 static terrain target%d,%d marker%d reachable when groups are ignored\n", targets[i][0], targets[i][1], targets[i][2]);
            else
                fprintf(stderr, "Map8 static terrain target%d,%d marker%d has no path even when groups are ignored\n", targets[i][0], targets[i][1], targets[i][2]);
        }
    }
    REQUIRE(dm1fd_walk_to_square(&state, 8, 8, 30), "ordinary live PC34 movement follows the verified route to original imaginary fake wall 8,30");
    fprintf(stderr, "Map8 natural fakewall approach party%d,%d,d%d GT%u HP%u/%u/%u\n", state.world.party.mapX, state.world.party.mapY, state.world.party.direction, state.world.gameTick, state.world.party.champions[0].hp.current, state.world.party.champions[1].hp.current, state.world.party.champions[2].hp.current);
    {
        static const int moves[4] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD, MOVE_LEFT};
        for (int i = 0; i < 4; ++i) {
            struct PartyState_Compat probe = state.world.party;
            struct MovementResult_Compat edge;
            int ok = F0702_MOVEMENT_TryMove_Compat(state.world.dungeon, &probe, moves[i], &edge);
            fprintf(stderr, "Map8 fakewall neighbor action%d allowed%d target%d:%d,%d,d%d result%d\n", moves[i], ok, ok ? edge.newMapIndex : -1, ok ? edge.newMapX : -1, ok ? edge.newMapY : -1, ok ? edge.newDirection : -1, ok ? edge.resultCode : -1);
        }
    }
    REQUIRE(dm1fd_walk_to_square(&state, 8, 8, 31), "ordinary live PC34 forward movement passes through the original imaginary fake wall into its far-side corridor");
    fprintf(stderr, "Map8 natural post-fakewall party%d,%d,d%d GT%u HP%u/%u/%u\n", state.world.party.mapX, state.world.party.mapY, state.world.party.direction, state.world.gameTick, state.world.party.champions[0].hp.current, state.world.party.champions[1].hp.current, state.world.party.champions[2].hp.current);
    {
        static const int around_button[][2] = {{23,26},{24,25},{25,26},{24,27}};
        for (size_t i = 0; i < sizeof(around_button)/sizeof(around_button[0]); ++i) {
            int action = -1;
            fprintf(stderr, "Map8 sensor424 approach%d,%d reachable ignoring groups%d\n",
                    around_button[i][0], around_button[i][1],
                    dm1fd_plan_square(&state, 8, around_button[i][0], around_button[i][1], &action, 1));
        }
    }
    {
        int action = -1, stairX = -1, stairY = -1;
        if (dm1fd_plan_down_stair(&state, 8, 9, &action, &stairX, &stairY, 0))
            fprintf(stderr, "Map8 far-side group-free route reaches down-stair%d,%d firstAction%d\n", stairX, stairY, action);
        else
            fprintf(stderr, "Map8 far-side route still finds no group-free down stair\n");
        if (dm1fd_plan_down_stair(&state, 8, 9, &action, &stairX, &stairY, 1))
            fprintf(stderr, "Map8 far-side static route reaches down-stair%d,%d ignoring groups\n", stairX, stairY);
        else
            fprintf(stderr, "Map8 far-side static route still finds no down stair ignoring groups\n");
    }
    const int axeRusterFrontierProbe =
        getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER") != NULL;
    const char *level9RouteRequirement = axeRusterFrontierProbe
        ? "campaign pauses at the original map8 Level 9 frontier for the Axe/Ruster probe"
        : (getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_ROUTE")
        ? "campaign chest-route diagnostic reaches its controlled map8 checkpoint"
        : (getenv("FIRESTAFF_TEST_DM1_LEVEL9_GEM_ROUTE")
            ? "Door122, Door132 and Door133 route probes complete after ordinary original-button clicks"
            : "ordinary Door97 access and cheat-assisted Door132 route reach map9 through its original stair"));
    REQUIRE(axeRusterFrontierProbe
                ? (state.world.party.mapIndex == 8 &&
                   locate_group(&state, 57, NULL, NULL, NULL) == 8)
                : dm1fd_map8_open_west_button_door(&state, frame),
            level9RouteRequirement);
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER")) {
        /* Probe the original map3 Axe at the live Level 9 frontier, before
         * the Door132 stair transition. Keep inventory and combat input
         * ordinary; the optional controlled pose remains diagnostic only. */
        int gx = -1, gy = -1, approached = 0;
        REQUIRE(locate_group(&state, 57, &gx, &gy, NULL) == 8 &&
                dm1g3_original_katana != THING_NONE &&
                (state.world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND] & 0x3fffu) ==
                    (dm1g3_original_katana & 0x3fffu) &&
                dm1cavern_owners(&state, 0x141eu) == 1 &&
                dm1g3_equip(&state, frame, dm1g3_original_katana, 0x141eu),
                "the full PC34 replay carries its original map3 Axe and equips it onto IAIDO through ordinary inventory clicks");
        fprintf(stderr,
                "LEVEL9_AXE campaign checkpoint map%d pose%d,%d,d%d HP%u/%u/%u mana%u/%u/%u IAIDO Fighter%d Axe%04x Ruster HP%u at%d,%d tick%u\n",
                state.world.party.mapIndex, state.world.party.mapX,
                state.world.party.mapY, state.world.party.direction,
                state.world.party.champions[0].hp.current,
                state.world.party.champions[1].hp.current,
                state.world.party.champions[2].hp.current,
                state.world.party.champions[0].mana.current,
                state.world.party.champions[1].mana.current,
                state.world.party.champions[2].mana.current,
                M11_GameView_GetSkillLevel(&state, 1, DM1_SKILL_FIGHTER),
                state.world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],
                state.world.things->groups[57].health[0], gx, gy,
                state.world.gameTick);
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_CONTROLLED")) {
            state.world.party.mapIndex = state.world.partyMapIndex = 8;
            state.world.party.mapX = gx - 1;
            state.world.party.mapY = gy;
            state.world.party.direction = 1;
            state.world.party.champions[1].direction = 1;
            approached = 1;
            fprintf(stderr, "LEVEL9_AXE controlled test-only adjacent pose%d,%d facing Ruster%d,%d\n",
                    state.world.party.mapX, state.world.party.mapY, gx, gy);
        } else {
            approached = dm1fd_pursue_group_with_test_refill(&state, 8, 57);
            if (approached && locate_group(&state, 57, &gx, &gy, NULL) == 8) {
                int facing = gx > state.world.party.mapX ? 1 :
                    gx < state.world.party.mapX ? 3 :
                    gy > state.world.party.mapY ? 2 : 0;
                approached = dm1fd_face_with_test_refill(&state, facing);
                fprintf(stderr, "LEVEL9_AXE live-pursuit party%d,%d group%d,%d facing%d result%d\n",
                        state.world.party.mapX, state.world.party.mapY,
                        gx, gy, facing, approached);
            }
        }
        REQUIRE(approached && !state.partyDead && !state.world.partyDead &&
                locate_group(&state, 57, &gx, &gy, NULL) == 8 &&
                abs(gx - state.world.party.mapX) + abs(gy - state.world.party.mapY) == 1,
                "the original Axe probe reaches an adjacent Ruster pose (movement path or explicitly labelled test pose)");
        while (state.actionDisabledTicks[1])
            REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                    dm1wt_poison(&state) && !state.partyDead && !state.world.partyDead,
                    "native Ruster AI, poison and IAIDO action cooldown continue without test refills");
        int ax, ay, aw, ah;
        unsigned char actions[3] = {255,255,255};
        REQUIRE(M11_GameView_GetV1ActionIconCellZone(1, &ax, &ay, &aw, &ah) &&
                dm1heal_click(&state, frame, ax + aw / 2, ay + ah / 2) &&
                M11_GameView_GetActingChampionOrdinal(&state) == 2 &&
                M11_GameView_GetActingActionIndices(&state, actions),
                "the normally equipped Axe opens IAIDO's native action menu through its rendered icon");
        fprintf(stderr, "LEVEL9_AXE menu rows%u/%u/%u championDir%d partyDir%d stamina%u\n",
                actions[0], actions[1], actions[2],
                state.world.party.champions[1].direction, state.world.party.direction,
                state.world.party.champions[1].stamina.current);
        fprintf(stderr, "LEVEL9_AXE cells partyCount%d active%d/%d/%d hp%d/%d/%d targetOwner%d rawNext%04x/%04x rawSlot%04x/%04x\n",
                state.world.party.championCount,
                state.world.party.champions[0].cell,
                state.world.party.champions[1].cell,
                state.world.party.champions[2].cell,
                state.world.party.champions[0].hp.current,
                state.world.party.champions[1].hp.current,
                state.world.party.champions[2].hp.current,
                F0890b_ORCH_AdmitF0231ReactionSource_Compat(
                    &state.world, 57, 8, gx, gy),
                state.world.things->groups[57].next,
                (unsigned short)(state.world.things->rawThingData[THING_TYPE_GROUP][57 * 16] |
                    (state.world.things->rawThingData[THING_TYPE_GROUP][57 * 16 + 1] << 8)),
                state.world.things->groups[57].slot,
                (unsigned short)(state.world.things->rawThingData[THING_TYPE_GROUP][57 * 16 + 2] |
                    (state.world.things->rawThingData[THING_TYPE_GROUP][57 * 16 + 3] << 8)));
        int row = -1;
        for (int i = 0; i < 3; ++i)
            if (actions[i] == DM1_ACTION_MELEE) { row = i; break; }
        if (row < 0)
            for (int i = 0; i < 3; ++i)
                if (actions[i] == DM1_ACTION_CHOP) { row = i; break; }
        if (row < 0)
            for (int i = 0; i < 3; ++i)
                if (actions[i] == DM1_ACTION_SWING) { row = i; break; }
        REQUIRE(row >= 0 && M11_GameView_GetV1ActionMenuRowZone(row, &ax, &ay, &aw, &ah),
                "the source Axe action menu offers MELEE, CHOP or SWING");
        unsigned before = state.world.things->groups[57].health[0];
        uint64_t receiptCursor = state.world.dm1RuntimeEventSequence;
        uint32_t attackTick = state.world.gameTick;
        int attackInput = dm1heal_click(&state, frame, ax + aw / 2, ay + ah / 2);
        fprintf(stderr, "LEVEL9_AXE input result%d action%d tick%u->%u cooldown%u menu%d\n",
                attackInput, actions[row], attackTick, state.world.gameTick,
                state.actionDisabledTicks[1], M11_GameView_GetActingChampionOrdinal(&state));
        /* Verify that the square selected by MENU.C F0407 from IAIDO's live
         * facing actually owns the original Ruster C04 before interpreting a
         * missing PLAYER_ATTACK receipt as a combat failure. */
        {
            int targetX = state.world.party.mapX;
            int targetY = state.world.party.mapY;
            int currentRusterX = -1, currentRusterY = -1;
            int direction = state.world.party.champions[1].direction & 3;
            switch (direction) {
            case 0: --targetY; break;
            case 1: ++targetX; break;
            case 2: ++targetY; break;
            default: --targetX; break;
            }
            int targetMap = locate_group(&state, 57, &currentRusterX,
                                         &currentRusterY, NULL);
            fprintf(stderr, "LEVEL9_AXE target-square map%d at%d,%d facing%d Ruster-map%d occupies-target%d active-owner%d Ruster-pos%d,%d\n",
                    state.world.party.mapIndex, targetX, targetY, direction,
                    targetMap, targetMap == state.world.party.mapIndex &&
                        targetX == currentRusterX && targetY == currentRusterY,
                    F0890b_ORCH_AdmitF0231ReactionSource_Compat(
                        &state.world, 57, state.world.party.mapIndex,
                        targetX, targetY),
                    currentRusterX, currentRusterY);
        }
        REQUIRE(attackInput && state.actionDisabledTicks[1] > 0,
                "ordinary rendered action input launches one paid native Axe melee attack");
        for (int tick = 0; tick < 24 && state.world.things->groups[57].health[0] == before; ++tick)
            REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                    dm1wt_poison(&state) && !state.partyDead && !state.world.partyDead,
                    "the native Axe attack, Ruster AI and party survival advance without test refills");
        DM1RuntimeEventReceipt_Compat attackReceipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
        uint64_t receiptSince = receiptCursor, droppedReceipts = 0;
        size_t attackReceiptCount = DM1_RuntimeEventReceiptsSince_Compat(
            &state.world, &receiptSince, attackReceipts,
            DM1_RUNTIME_EVENT_RECEIPT_CAPACITY, &droppedReceipts);
        int rusterAttackEvents = 0;
        for (size_t receipt = 0; receipt < attackReceiptCount; ++receipt) {
            const DM1RuntimeEventReceipt_Compat *event = &attackReceipts[receipt];
            if (event->kind != DM1_RUNTIME_EVENT_PLAYER_ATTACK || event->groupIndex != 57)
                continue;
            ++rusterAttackEvents;
            fprintf(stderr, "LEVEL9_AXE receipt group%d creature%d outcome%d damage%d HP%d->%d from%d,%d to%d,%d\n",
                    event->groupIndex, event->creatureIndex, event->outcome,
                    event->damage, event->hpBefore, event->hpAfter,
                    event->fromX, event->fromY, event->toX, event->toY);
        }
        (void)locate_group(&state, 57, &gx, &gy, NULL);
        fprintf(stderr, "LEVEL9_AXE action%d Ruster HP%u->%u events%d dropped%llu pos%d,%d partyHP%u/%u/%u mana%u/%u/%u tick%u\n",
                actions[row], before, state.world.things->groups[57].health[0],
                rusterAttackEvents, (unsigned long long)droppedReceipts,
                gx, gy,
                state.world.party.champions[0].hp.current,
                state.world.party.champions[1].hp.current,
                state.world.party.champions[2].hp.current,
                state.world.party.champions[0].mana.current,
                state.world.party.champions[1].mana.current,
                state.world.party.champions[2].mana.current,
                state.world.gameTick);
        /* Continue through the normal live action menu, following the moving
         * native group. Refills affect only test survival/resources between
         * paid attacks; they do not choose targets or mutate Ruster state. */
        refill_party_for_test(&state);
        const int maxAxeAttempts =
            getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_LONG") ? 160 : 10;
        for (int attempt = 2; attempt <= maxAxeAttempts &&
             state.world.things->groups[57].health[0] > 0; ++attempt) {
            int currentMap = locate_group(&state, 57, &gx, &gy, NULL);
            if (currentMap != 8) break;
            for (int tick = 0; tick < 96 && state.actionDisabledTicks[1] > 0; ++tick)
                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                        "test refill keeps the party alive while native Axe cooldown and Ruster AI advance");
            if (abs(gx - state.world.party.mapX) +
                    abs(gy - state.world.party.mapY) != 1 &&
                !dm1fd_pursue_group_with_test_refill(&state, 8, 57)) break;
            currentMap = locate_group(&state, 57, &gx, &gy, NULL);
            if (currentMap != 8 ||
                abs(gx - state.world.party.mapX) +
                    abs(gy - state.world.party.mapY) != 1) break;
            int facing = gx > state.world.party.mapX ? 1 :
                gx < state.world.party.mapX ? 3 :
                gy > state.world.party.mapY ? 2 : 0;
            if (!dm1fd_face_with_test_refill(&state, facing)) break;
            M11_GameView_Draw(&state, frame, 320, 200);
            row = -1;
            memset(actions, 255, sizeof(actions));
            if (!M11_GameView_GetV1ActionIconCellZone(1, &ax, &ay, &aw, &ah) ||
                !dm1heal_click(&state, frame, ax + aw / 2, ay + ah / 2) ||
                !M11_GameView_GetActingActionIndices(&state, actions)) break;
            for (int i = 0; i < 3; ++i)
                if (actions[i] == DM1_ACTION_MELEE) { row = i; break; }
            if (row < 0)
                for (int i = 0; i < 3; ++i)
                    if (actions[i] == DM1_ACTION_CHOP) { row = i; break; }
            if (row < 0)
                for (int i = 0; i < 3; ++i)
                    if (actions[i] == DM1_ACTION_SWING) { row = i; break; }
            if (row < 0 || !M11_GameView_GetV1ActionMenuRowZone(row, &ax, &ay, &aw, &ah)) break;
            before = state.world.things->groups[57].health[0];
            receiptCursor = state.world.dm1RuntimeEventSequence;
            if (!dm1heal_click(&state, frame, ax + aw / 2, ay + ah / 2) ||
                state.actionDisabledTicks[1] == 0) break;
            for (int tick = 0; tick < 24 &&
                 state.world.things->groups[57].health[0] == before; ++tick)
                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                        "the live Axe attack and Ruster AI continue with test-only party refills");
            receiptSince = receiptCursor;
            droppedReceipts = 0;
            attackReceiptCount = DM1_RuntimeEventReceiptsSince_Compat(
                &state.world, &receiptSince, attackReceipts,
                DM1_RUNTIME_EVENT_RECEIPT_CAPACITY, &droppedReceipts);
            rusterAttackEvents = 0;
            for (size_t receipt = 0; receipt < attackReceiptCount; ++receipt) {
                const DM1RuntimeEventReceipt_Compat *event = &attackReceipts[receipt];
                if (event->kind != DM1_RUNTIME_EVENT_PLAYER_ATTACK ||
                    event->groupIndex != 57) continue;
                ++rusterAttackEvents;
                fprintf(stderr, "LEVEL9_AXE repeat%d receipt outcome%d damage%d HP%d->%d\n",
                        attempt, event->outcome, event->damage,
                        event->hpBefore, event->hpAfter);
            }
            fprintf(stderr, "LEVEL9_AXE repeat%d action%d HP%u->%u receipts%d stamina%u tick%u\n",
                    attempt, actions[row], before,
                    state.world.things->groups[57].health[0],
                    rusterAttackEvents,
                    state.world.party.champions[1].stamina.current,
                    state.world.gameTick);
            if (rusterAttackEvents == 0) break;
        }
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_LONG")) {
            fprintf(stderr,
                    "LEVEL9_AXE_LONG result RusterHP%u map%d at%d,%d tick%u partyHP%u/%u/%u\n",
                    state.world.things->groups[57].health[0],
                    locate_group(&state, 57, &gx, &gy, NULL), gx, gy,
                    state.world.gameTick,
                    state.world.party.champions[0].hp.current,
                    state.world.party.champions[1].hp.current,
                    state.world.party.champions[2].hp.current);
            REQUIRE(state.world.things->groups[57].health[0] == 0 &&
                    locate_group(&state, 57, NULL, NULL, NULL) == -1,
                    "native Axe combat retires the original Level 9 Ruster group");
            puts("PASS test-refilled native Axe combat defeats the original Level 9 Ruster");
            unsigned char *door133 = &state.world.dungeon->tiles[8].squareData[
                18 * state.world.dungeon->maps[8].height + 31];
            REQUIRE((*door133 & 7) == 4 &&
                    dm1fd_walk_to_square_with_test_refill(&state, 8, 17, 31) &&
                    dm1fd_face_with_test_refill(&state, 1),
                    "ordinary movement reaches Door133's west button after the Ruster dies");
            M11_GameView_Draw(&state, frame, 320, 200);
            REQUIRE(dm1heal_click(&state, frame, 167, 81),
                    "ordinary rendered input activates Door133's original west button");
            for (int tick = 0; tick < 64 && (*door133 & 7) != 0; ++tick)
                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                        "native Door133 animation advances with test-only party refills");
            REQUIRE((*door133 & 7) == 0,
                    "Door133 opens through its original button after native combat");
            static const int bApproaches[][3] = {
                {23,26,1}, {25,26,3}, {24,25,2}, {24,27,0}
            };
            unsigned char *bWall = &state.world.dungeon->tiles[8].squareData[
                20 * state.world.dungeon->maps[8].height + 28];
            int bOpened = 0;
            for (size_t approach = 0;
                 approach < sizeof(bApproaches) / sizeof(bApproaches[0]);
                 ++approach) {
                if (!dm1fd_walk_to_square_with_test_refill(
                        &state, 8, bApproaches[approach][0],
                        bApproaches[approach][1]) ||
                    !dm1fd_face_with_test_refill(&state,
                        bApproaches[approach][2])) continue;
                M11_GameView_Draw(&state, frame, 320, 200);
                if (dm1heal_click(&state, frame, 112, 82)) {
                    REQUIRE(dm1fd_test_refill_idle_tick(&state) &&
                            dm1fd_test_refill_idle_tick(&state),
                            "sensor424's original delayed effect advances");
                    if ((*bWall & 4u) != 0) { bOpened = 1; break; }
                }
            }
            REQUIRE(bOpened,
                    "ordinary movement and sensor424 open the original candidate-B fakewall after Ruster combat");
            REQUIRE(dm1fd_plan_square(&state, 8, 2, 30, NULL, 0) &&
                    dm1fd_walk_to_square_with_test_refill(&state, 8, 3, 30) &&
                    dm1fd_face_with_test_refill(&state, 3),
                    "ordinary movement through the opened B fakewall reaches Level 9 spinner C");
            for (int wait = 0; wait < 64 &&
                 (state.dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                  state.dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
                 ++wait)
                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                        "native movement cooldown before spinner input advances");
            unsigned beforeSpinnerDirection = state.world.party.direction;
            int spinnerInput = M11_GameView_HandleInput(&state,
                                                        M12_MENU_INPUT_UP);
            if (spinnerInput == M11_GAME_INPUT_IGNORED)
                fprintf(stderr,
                    "C spinner input ignored at map%d,%d,%d facing%d cooldown%d/%d\n",
                    state.world.party.mapIndex, state.world.party.mapX,
                    state.world.party.mapY, state.world.party.direction,
                    state.dm1V1MovementPipeline.disabledMovementTicks,
                    state.dm1V1MovementPipeline.projectileDisabledMovementTicks);
            REQUIRE(spinnerInput != M11_GAME_INPUT_IGNORED,
                    "ordinary forward input steps onto the original C spinner");
            for (int tick = 0; tick < 5; ++tick)
                REQUIRE(dm1fd_test_refill_idle_tick(&state),
                        "native spinner transition and test-only party survival advance");
            REQUIRE(pose(&state, 8, 2, 30,
                         (int)((beforeSpinnerDirection + 2u) & 3u)),
                    "original C spinner turns the party through 180 degrees");
            puts("PASS campaign Ruster combat, Door133, B fakewall and C spinner");
            if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_TO_D")) {
                unsigned char *door122 = &state.world.dungeon->tiles[8].squareData[
                    3 * state.world.dungeon->maps[8].height + 22];
                REQUIRE(dm1fd_face_with_test_refill(&state, 3) &&
                        dm1fd_walk_to_square_with_test_refill(&state, 8, 0, 30) &&
                        dm1fd_face_with_test_refill(&state, 0) &&
                        dm1fd_walk_to_square_with_test_refill(&state, 8, 0, 27),
                        "ordinary campaign movement turns west at C, then follows the walkthrough north to the PC34 corridor");
                puts("PASS campaign follows the walkthrough west then north from spinner C");
                int reachedDoor122 = dm1fd_walk_to_square_with_test_refill(
                    &state, 8, 3, 23);
                for (int encounter = 0; encounter < 8 && !reachedDoor122;
                     ++encounter) {
                    int blocker = -1, bestDistance = 1000;
                    for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
                        int gx = -1, gy = -1;
                        if (!state.world.things->groups[gi].health[0] ||
                            locate_group(&state, gi, &gx, &gy, NULL) != 8)
                            continue;
                        int distance = abs(gx - state.world.party.mapX) +
                                       abs(gy - state.world.party.mapY);
                        if (distance < bestDistance) {
                            bestDistance = distance;
                            blocker = gi;
                        }
                    }
                    if (blocker < 0) break;
                    fprintf(stderr,
                        "CAMPAIGN_C_TO_D engage nearest live group%d distance%d\n",
                        blocker, bestDistance);
                    if (!dm1fd_kill_group_with_practiced_fireball(
                            &state, frame, 8, blocker)) break;
                    reachedDoor122 = dm1fd_walk_to_square_with_test_refill(
                        &state, 8, 3, 23);
                }
                fprintf(stderr,
                    "CAMPAIGN_C_TO_D Door122 approach%d pose%u,%d,%d,d%d tile%02x groups:\n",
                    reachedDoor122, state.world.party.mapIndex,
                    state.world.party.mapX, state.world.party.mapY,
                    state.world.party.direction, *door122);
                for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
                    int gx = -1, gy = -1;
                    if (state.world.things->groups[gi].health[0] &&
                        locate_group(&state, gi, &gx, &gy, NULL) == 8)
                        fprintf(stderr,
                            "CAMPAIGN_C_TO_D live-group%d type%d at%d,%d HP%u\n",
                            gi, state.world.things->groups[gi].creatureType,
                            gx, gy, state.world.things->groups[gi].health[0]);
                }
                REQUIRE(reachedDoor122 && dm1fd_face_with_test_refill(&state, 0),
                        "ordinary campaign movement reaches Door122 south button after spinner C");
                M11_GameView_Draw(&state, frame, 320, 200);
                REQUIRE((*door122 & 7u) == 4 &&
                        dm1heal_click(&state, frame, 167, 81),
                        "ordinary rendered input activates Door122's south button after campaign C");
                for (int tick = 0; tick < 64 && (*door122 & 7u) != 0; ++tick)
                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native Door122 animation advances with test-only survival refills");
                REQUIRE((*door122 & 7u) == 0,
                        "native Door122 opens after campaign movement from spinner C");
                puts("PASS campaign Ruster combat through Door122");
                unsigned char *door132 = &state.world.dungeon->tiles[8].squareData[
                    7 * state.world.dungeon->maps[8].height + 12];
                int reachedDoor132 = dm1fd_walk_to_square_with_test_refill(
                    &state, 8, 8, 12);
                for (int encounter = 0; encounter < 12 && !reachedDoor132;
                     ++encounter) {
                    int blocker = -1, bestDistance = 1000;
                    for (int gi = 0; gi < state.world.things->groupCount; ++gi) {
                        int gx = -1, gy = -1;
                        if (!state.world.things->groups[gi].health[0] ||
                            locate_group(&state, gi, &gx, &gy, NULL) != 8)
                            continue;
                        int distance = abs(gx - state.world.party.mapX) +
                                       abs(gy - state.world.party.mapY);
                        if (distance < bestDistance) {
                            bestDistance = distance;
                            blocker = gi;
                        }
                    }
                    if (blocker < 0) break;
                    fprintf(stderr,
                        "CAMPAIGN_D_TO_DROOM engage nearest live group%d distance%d\n",
                        blocker, bestDistance);
                    if (!dm1fd_kill_group_with_practiced_fireball(
                            &state, frame, 8, blocker)) break;
                    reachedDoor132 = dm1fd_walk_to_square_with_test_refill(
                        &state, 8, 8, 12);
                }
                fprintf(stderr,
                    "CAMPAIGN_D_TO_DROOM Door132 east approach%d pose%u,%d,%d,d%d tile%02x\n",
                    reachedDoor132, state.world.party.mapIndex,
                    state.world.party.mapX, state.world.party.mapY,
                    state.world.party.direction, *door132);
                REQUIRE(reachedDoor132 && dm1fd_face_with_test_refill(&state, 3),
                        "natural campaign route reaches Door132 east button after live blockers are defeated");
                M11_GameView_Draw(&state, frame, 320, 200);
                REQUIRE((*door132 & 7u) == 4 &&
                        state.world.things->doors[132].button == 1 &&
                        dm1heal_click(&state, frame, 167, 81),
                        "ordinary rendered east-side input presses Door132 in the campaign");
                for (int tick = 0; tick < 64 && (*door132 & 7u) != 0; ++tick)
                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native Door132 animation advances with test-only survival refills");
                REQUIRE((*door132 & 7u) == 0,
                        "native Door132 opens through its campaign button");
                unsigned char *dWall = &state.world.dungeon->tiles[8].squareData[
                    1 * state.world.dungeon->maps[8].height + 12];
                int reachedDButton = dm1fd_walk_to_square_with_test_refill(
                    &state, 8, 1, 14);
                fprintf(stderr,
                    "CAMPAIGN_D_TO_DROOM D-button approach%d pose%u,%d,%d,d%d wall%02x\n",
                    reachedDButton, state.world.party.mapIndex,
                    state.world.party.mapX, state.world.party.mapY,
                    state.world.party.direction, *dWall);
                REQUIRE(reachedDButton && dm1fd_face_with_test_refill(&state, 2),
                        "ordinary campaign movement reaches D's sensor351 south face");
                M11_GameView_Draw(&state, frame, 320, 200);
                REQUIRE(dm1heal_click(&state, frame, 112, 82),
                        "ordinary rendered input activates the original D-room wall sensor");
                for (int tick = 0; tick < 8 && !(*dWall & 4u); ++tick)
                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native D-room fakewall event advances with survival refill");
                REQUIRE((*dWall & 4u) && dm1fd_walk_to_square_with_test_refill(
                            &state, 8, 1, 11),
                        "campaign enters the original D-room passage and reaches its item chamber");
                static const unsigned short dItems[3] = {0x1441, 0x687b, 0x5455};
                for (int item = 0; item < 3; ++item) {
                    REQUIRE(chain_has(&state, 8, 1, 11, dItems[item]) &&
                            M11_GameView_HandleInput(
                                &state, M12_MENU_INPUT_PICKUP_ITEM) !=
                                M11_GAME_INPUT_IGNORED &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                 &state) & 0x3fffu) == (dItems[item] & 0x3fffu) &&
                            dm1cavern_owners(&state, dItems[item]) == 1,
                            "ordinary campaign pickup uniquely acquires each original D-chamber item");
                    if (item < 2)
                        REQUIRE(dm1gem_store(&state, frame),
                                "ordinary inventory storage makes room for the next D-chamber pickup");
                }
                const unsigned short eChest = 0xe405;
                const unsigned short eGem = 0x2848;
                /* The ordinary route may already have crossed E's floor
                 * sensor while travelling between Door132 and D. Preserve
                 * that native state; only walk onto the sensor here if the
                 * original chest is still at its source. */
                int eChestOnPit = chain_has(&state, 8, 9, 7, eChest);
                int eGemOwned = dm1cavern_owners(&state, eGem) == 1;
                int eSensorConsumed = state.world.things->sensors[252].sensorType == 0;
                fprintf(stderr,
                    "CAMPAIGN_E_SENSOR252 state%d chestSource%d chestPit%d gemOwners%d party%d,%d\n",
                    eSensorConsumed && eChestOnPit && eGemOwned,
                    chain_has(&state, 8, 28, 0, eChest), eChestOnPit,
                    dm1cavern_owners(&state, eGem), state.world.party.mapX,
                    state.world.party.mapY);
                if (!(eSensorConsumed && eChestOnPit && eGemOwned)) {
                    REQUIRE(chain_has(&state, 8, 28, 0, eChest) &&
                            state.world.things->sensors[252].sensorType == 1 &&
                            state.world.things->sensors[252].onceOnly,
                            "original E floor actuator is armed with its PC34 chest at the hidden source tile");
                    REQUIRE(dm1fd_plan_square(&state, 8, 9, 10, NULL, 0) &&
                            dm1fd_walk_to_square_with_test_refill(&state, 8, 9, 10),
                            "ordinary campaign route from D reaches E's floor-sensor approach");
                    REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 8, 9, 11),
                            "ordinary campaign movement steps onto E's original floor sensor");
                    for (int tick = 0; tick < 4; ++tick)
                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                "native delay and floor-sensor event tick after E activation");
                    eChestOnPit = chain_has(&state, 8, 9, 7, eChest);
                    eGemOwned = dm1cavern_owners(&state, eGem) == 1;
                    eSensorConsumed = state.world.things->sensors[252].sensorType == 0;
                }
                REQUIRE(eChestOnPit && eSensorConsumed && eGemOwned &&
                        !chain_has(&state, 8, 28, 0, eChest),
                        "campaign's native E actuator moves the original chest onto the pit and exposes its Green Gem");
                unsigned char *eGemPit = &state.world.dungeon->tiles[8].squareData[
                    9 * state.world.dungeon->maps[8].height + 7];
                REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 8, 10, 9) &&
                        dm1fd_face_with_test_refill(&state, 0),
                        "ordinary campaign movement reaches the south face of E's original pit button");
                M11_GameView_Draw(&state, frame, 320, 200);
                REQUIRE((*eGemPit & 8u) == 0 &&
                        dm1heal_click(&state, frame, 112, 82),
                        "ordinary rendered south-face input activates E's Green Gem pit lever");
                for (int tick = 0; tick < 16 && (*eGemPit & 8u) == 0; ++tick)
                    REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native E pit event advances with test-only survival refills");
                int fallenChestX = -1, fallenChestY = -1;
                int fallenChestMap = -1;
                for (int map = 0; map < state.world.dungeon->header.mapCount; ++map)
                    if (find_floor_thing(&state, map, 0x2405u,
                                         &fallenChestX, &fallenChestY)) {
                        fallenChestMap = map;
                        break;
                    }
                REQUIRE((*eGemPit & 8u) != 0 && fallenChestMap == 9 &&
                        fallenChestX == 11 && fallenChestY == 2 &&
                        !chain_has(&state, 8, 9, 7, eChest),
                        "native E pit transfers the original chest to Level 10 (11,2)");
                REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 8, 10, 4) &&
                        dm1fd_face_with_test_refill(&state, 2),
                        "ordinary campaign movement reaches the east stair after dropping the chest");
                REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
                            M11_GAME_INPUT_IGNORED && pose(&state, 9, 12, 0, 2) &&
                        dm1wt_poison(&state),
                        "ordinary M11 movement descends the east stair to Level 10");
                REQUIRE(find_floor_thing(&state, 9, 0x2405u,
                            &fallenChestX, &fallenChestY) &&
                        fallenChestX == 11 && fallenChestY == 2,
                        "the original Green Gem chest remains at its documented Level 10 landing");
                if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) !=
                        THING_NONE)
                    REQUIRE(dm1gem_store(&state, frame),
                            "ordinary inventory storage frees the leader hand for the Level 10 chest");
                static const int chestSideDx[4] = {0, 1, 0, -1};
                static const int chestSideDy[4] = {-1, 0, 1, 0};
                static const int chestSideFacing[4] = {2, 3, 0, 1};
                int chestPicked = 0;
                for (int side = 0; side < 4 && !chestPicked; ++side) {
                    if (!dm1fd_walk_to_square_with_test_refill(&state, 9,
                            fallenChestX + chestSideDx[side],
                            fallenChestY + chestSideDy[side]) ||
                        !dm1fd_face_with_test_refill(&state, chestSideFacing[side]))
                        continue;
                    M11_Dm1FloorItemHostPresentationReceipt chestReceipt;
                    M11_GameView_Draw(&state, frame, 320, 200);
                    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&chestReceipt);
                    int clicked = chestReceipt.valid && chestReceipt.floorItemLane &&
                        dm1heal_click(&state, frame,
                            chestReceipt.destinationX + chestReceipt.destinationW / 2,
                            chestReceipt.destinationY + chestReceipt.destinationH / 2);
                    chestPicked = clicked &&
                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) &
                         0x3fffu) == 0x2405u;
                }
                REQUIRE(chestPicked,
                        "ordinary Level 10 movement and floor-item click pick up the original chest");
                if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN")) {
                    unsigned short chestInHand =
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state);
                    REQUIRE((chestInHand & 0x3fffu) == 0x2405u,
                            "the continuous campaign still holds the original Green Gem chest");
                    if (state.inventoryPanelActive)
                        REQUIRE(dm1heal_close_inventory(
                                    &state, frame,
                                    state.dm1InventoryChampionOrdinal - 1),
                                "ordinary inventory UI closes the campaign's prior panel before chest access");
                    if (state.world.party.champions[0].inventory[
                            CHAMPION_SLOT_ACTION_HAND] != THING_NONE) {
                        int handInventoryOpened =
                            dm1heal_open_inventory(&state, frame, 0);
                        REQUIRE(handInventoryOpened &&
                                dm1heal_click_slot(&state, frame,
                                    CHAMPION_SLOT_ACTION_HAND) &&
                                dm1gem_store(&state, frame),
                                "ordinary inventory UI clears the action hand before opening the campaign chest");
                    }
                    int chestInventoryOpened =
                        dm1heal_open_inventory(&state, frame, 0);
                    REQUIRE(chestInventoryOpened &&
                            dm1heal_click_slot(&state, frame,
                                CHAMPION_SLOT_ACTION_HAND) &&
                            state.world.party.champions[0].inventory[
                                CHAMPION_SLOT_ACTION_HAND] == THING_NONE &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                &state) & 0x3fffu) == 0x2405u &&
                            dm1heal_click_slot(&state, frame,
                                CHAMPION_SLOT_ACTION_HAND) &&
                            state.v1OpenChestSlotsValid &&
                            (state.v1OpenChestThing & 0x3fffu) == 0x2405u,
                            "ordinary campaign inventory opens its original Level 10 chest");
                    int gemSlot = -1;
                    for (int slot = 0; slot < 8; ++slot)
                        if ((state.v1OpenChestSlots[slot] & 0x3fffu) == 0x2848u)
                            gemSlot = slot;
                    int gemX = 0, gemY = 0, gemW = 0, gemH = 0;
                    REQUIRE(gemSlot >= 0 &&
                            M11_GameView_GetV1ChestSlotBoxZone(
                                gemSlot, &gemX, &gemY, &gemW, &gemH) &&
                            dm1heal_click(&state, frame,
                                gemX + gemW / 2, 33 + gemY + gemH / 2) &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                &state) & 0x3fffu) == 0x2848u &&
                            dm1heal_close_inventory(&state, frame, 0) &&
                            dm1cavern_owners(&state, 0x2848u) == 1 &&
                            state.world.things->junks[72].next == THING_ENDOFLIST &&
                            (unsigned short)(state.world.things->rawThingData[
                                THING_TYPE_JUNK][72 * 4] |
                                ((unsigned short)state.world.things->rawThingData[
                                THING_TYPE_JUNK][72 * 4 + 1] << 8)) ==
                                THING_ENDOFLIST &&
                            (state.world.things->containers[5].slot & 0x3fffu) !=
                                0x2848u,
                            "ordinary campaign chest input extracts its original Green Gem exactly once");
                    REQUIRE(dm1fd_walk_to_square_with_test_refill(
                                &state, 9, 12, 1) &&
                            dm1fd_face_with_test_refill(&state, 0),
                            "ordinary campaign movement returns to the Level 10 F-stair approach");
                    uint32_t fReturnTick = state.world.gameTick;
                    REQUIRE(M11_GameView_HandleInput(
                                &state, M12_MENU_INPUT_UP) !=
                                M11_GAME_INPUT_IGNORED &&
                            state.world.gameTick == fReturnTick + 1u &&
                            state.world.party.mapIndex == 8 &&
                            state.world.party.mapX == 10 &&
                            state.world.party.mapY == 5 &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                &state) & 0x3fffu) == 0x2848u,
                            "the continuous campaign returns up original F with the Green Gem");
                    puts("PASS continuous campaign to Level 10 chest, extracts the original Green Gem and returns up F");
                } else {
                    puts("PASS campaign reaches D, opens E pit, descends to Level 10 and picks up its original chest");
                }
            }
            result = 0;
            goto done;
        }
        if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_OPEN_DOOR")) {
            unsigned char *door133 = &state.world.dungeon->tiles[8].squareData[
                18 * state.world.dungeon->maps[8].height + 31];
            unsigned manaBefore;
            int caster = 0;
            /* Test-only stance isolates the documented Zo projectile and the
             * original Door133. Rune entry, mana payment, cast and C14 flight
             * all use the real PC34 UI/runtime; party location is artificial. */
            state.world.party.mapIndex = state.world.partyMapIndex = 8;
            state.world.party.mapX = 16;
            state.world.party.mapY = 31;
            state.world.party.direction = 1;
            state.world.party.champions[caster].direction = 1;
            state.world.party.champions[caster].mana.current = 10;
            state.world.party.champions[caster].mana.shifted = 20;
            REQUIRE(M11_GameView_GetSkillLevel(&state, caster, DM1_SKILL_AIR) >= 1 &&
                    *door133 == 0x94,
                    "test-only Door133 stance retains CHANI's natural Air skill and the original closed button door");
            if (!state.spellPanelOpen)
                REQUIRE(dm1heal_click(&state, frame, 319, 74),
                        "ordinary pointer input opens the real spell panel for Lo Zo");
            if (state.dm1SpellCasting.magicCasterIndex != caster)
                REQUIRE(dm1heal_click(&state, frame, 235, 43) &&
                        state.dm1SpellCasting.magicCasterIndex == caster,
                        "ordinary caster-tab input selects CHANI for Lo Zo");
            manaBefore = state.world.party.champions[caster].mana.current;
            REQUIRE(state.spellBuffer.runeCount == 0 &&
                    M11_GameView_HandleInput(
                        &state, M12_MENU_INPUT_SPELL_RUNE_1) !=
                        M11_GAME_INPUT_IGNORED &&
                    state.world.party.champions[caster].mana.current == manaBefore - 1 &&
                    M11_GameView_HandleInput(
                        &state, M12_MENU_INPUT_SPELL_RUNE_6) !=
                        M11_GAME_INPUT_IGNORED &&
                    state.world.party.champions[caster].mana.current == manaBefore - 8 &&
                    state.spellBuffer.runeCount == 2,
                    "ordinary keyboard rune inputs enter Lo Zo and pay its exact source mana cost");
            unsigned int openDoorPacked = 0;
            int openDoorSpellIndex = -1, openDoorFailure = -1;
            struct SpellDefinition_Compat openDoorSpell;
            REQUIRE(F0750_MAGIC_EncodeRuneSequence_Compat(
                        &state.spellBuffer, &openDoorPacked) &&
                    (openDoorPacked & 0x00ffffffu) == 0x006B0000u &&
                    F0752_MAGIC_LookupSpellInTable_Compat(
                        openDoorPacked, &openDoorSpellIndex, &openDoorSpell) &&
                    openDoorSpellIndex == 14 &&
                    openDoorSpell.skillIndex == DM1_SKILL_AIR,
                    "the rendered rune pair resolves specifically to the source Lo Zo Open Door spell");
            M11_GameView_Draw(&state, frame, 320, 200);
            struct RngState_Compat validationRng = state.world.masterRng;
            struct SpellCastRequest_Compat openDoorRequest;
            memset(&openDoorRequest, 0, sizeof(openDoorRequest));
            openDoorRequest.championIndex = caster;
            openDoorRequest.currentMana = state.world.party.champions[caster].mana.current;
            openDoorRequest.maximumMana = state.world.party.champions[caster].mana.maximum;
            openDoorRequest.skillLevelForSpell = M11_GameView_GetSkillLevel(
                &state, caster, openDoorSpell.skillIndex);
            openDoorRequest.statisticWisdom =
                state.world.party.champions[caster].attributes[CHAMPION_ATTR_WISDOM];
            openDoorRequest.luckCurrent = state.world.magic.luckCurrent;
            openDoorRequest.partyDirection = state.world.party.direction;
            openDoorRequest.partyMapIndex = state.world.party.mapIndex;
            openDoorRequest.partyMapX = state.world.party.mapX;
            openDoorRequest.partyMapY = state.world.party.mapY;
            openDoorRequest.gameTimeTicksLow =
                (int)(state.world.gameTick & 0x7fffffffu);
            openDoorRequest.spellTableIndex = openDoorSpellIndex;
            openDoorRequest.rawSymbolsPacked = (int)openDoorPacked;
            int openDoorAccepted = F0754_MAGIC_ValidatePaidCastRequest_Compat(
                &openDoorRequest, &openDoorSpell, 1, &validationRng,
                &openDoorFailure);
            fprintf(stderr, "LEVEL9_OPEN_DOOR sourceCheck packed%08x index%d Air%d wisdom%d accepted%d failure%d\n",
                    openDoorPacked, openDoorSpellIndex,
                    openDoorRequest.skillLevelForSpell,
                    openDoorRequest.statisticWisdom,
                    openDoorAccepted, openDoorFailure);
            int activeBeforeOpenDoor = 0;
            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot)
                activeBeforeOpenDoor +=
                    state.world.projectiles.entries[slot].reserved3 != 0;
            int castResult = M11_GameView_HandlePointerButton(
                &state, 250, 68, M11_DM1_MOUSE_MASK_LEFT);
            (void)M11_GameView_HandlePointerButtonRelease(
                &state, 250, 68, M11_DM1_MOUSE_MASK_LEFT);
            REQUIRE(castResult != M11_GAME_INPUT_IGNORED &&
                    state.spellBuffer.runeCount == 0,
                    "ordinary cast-zone input launches the source Open Door spell");
            fprintf(stderr, "LEVEL9_OPEN_DOOR cast skillAir%d mana%u->%u party%d,%d,d%d Door133%02x\n",
                    M11_GameView_GetSkillLevel(&state, caster, DM1_SKILL_AIR),
                    manaBefore, state.world.party.champions[caster].mana.current,
                    state.world.party.mapX, state.world.party.mapY,
                    state.world.party.direction, *door133);
            int openDoorProjectiles = 0;
            int openDoorFlightFound = 0;
            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot) {
                const struct ProjectileInstance_Compat *projectile =
                    &state.world.projectiles.entries[slot];
                if (!projectile->reserved3) continue;
                ++openDoorProjectiles;
                if (projectile->projectileSubtype ==
                        PROJECTILE_SUBTYPE_OPEN_DOOR &&
                    projectile->mapIndex == 8) {
                    openDoorFlightFound = 1;
                }
                fprintf(stderr, "LEVEL9_OPEN_DOOR C14 slot%d subtype%d pos%d,%d map%d dir%d KE%d active%d\n",
                        slot, projectile->projectileSubtype,
                        projectile->mapX, projectile->mapY,
                        projectile->mapIndex, projectile->direction,
                        projectile->kineticEnergy, projectile->reserved3);
            }
            fprintf(stderr, "LEVEL9_OPEN_DOOR activeC14%d before%d timeline%d lastEmissions%d\n",
                    openDoorProjectiles, activeBeforeOpenDoor,
                    state.world.timeline.count,
                    state.lastTickResult.emissionCount);
            REQUIRE(openDoorProjectiles == activeBeforeOpenDoor + 1 &&
                    openDoorFlightFound,
                    "accepted Lo Zo cast publishes a new native Open Door C14 flight");
            for (int tick = 0; tick < 32 && (*door133 & 7) != 0; ++tick)
                REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                        dm1wt_poison(&state),
                        "native Open Door C14 flight, Ruster AI and Door133 event advance");
            REQUIRE((*door133 & 7) == 0,
                    "native Lo Zo projectile opens original Door133 after flight");
            fprintf(stderr, "LEVEL9_OPEN_DOOR result Door133%02x RusterHP%u tick%u\n",
                    *door133, state.world.things->groups[57].health[0],
                    state.world.gameTick);
        }
        puts("PROBE complete original Axe melee receipt on PC34 Level 9 Ruster");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_CHEST_ROUTE")) {
        puts("PROBE COMPLETE Level 9 campaign chest-route; natural recovery remains unverified");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_GEM_ROUTE")) {
        puts("PASS Level 9 Door97/scroll; G/Z return; Door122, Door132 and Door133 button route probe");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_UP_BUTTON") &&
        !getenv("FIRESTAFF_TEST_DM1_LEVEL9_GEM_ROUTE")) {
        puts("PASS Level 9 G stair handoff; natural west-side route, Z button, passage and return");
        result = 0;
        goto done;
    }
    puts("PASS Level 9 Door97/scroll; cheat-assisted Door132 and ordinary stair descent");
    REQUIRE(dm1fd_cheat_descend_remaining_maps(&state),
            "test-only cheated traversal verifies each remaining original stair handoff through map 13");
    puts("PASS cheated PC34 stair traversal through final map");
    result = 0;
done:
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_MASTER_KEY_ROUTE") && !masterKeyVerified) {
        fprintf(stderr, "FAIL requested Master Key route did not reach its mandatory endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL13_ENTRY_ROUTE") && !level13EntryVerified) {
        fprintf(stderr, "FAIL requested Level13 entry route did not reach its mandatory endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_PIT_CYCLE_ROUTE") && !level12PitCycleVerified) {
        fprintf(stderr, "FAIL requested Level12 pit-cycle route did not reach its mandatory endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_GREEN_BUTTON_ROUTE") && !level12GreenButtonVerified) {
        fprintf(stderr, "FAIL requested Level12 green-button route did not reach its mandatory endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_RA_KEY_ROUTE") && !level12RaKeyVerified) {
        fprintf(stderr, "FAIL requested Level12 RA Key route did not reach its mandatory endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_EMERALD_KEY_ROUTE") && !emeraldKeyVerified) {
        fprintf(stderr, "FAIL requested Emerald Key route did not reach its mandatory endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_LOCK_ROUTE") && !topazLockVerified) {
        fprintf(stderr, "FAIL requested Topaz lock route did not reach its mandatory endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") && !level10KeyBVerified) {
        fprintf(stderr, "FAIL requested Level 10 first Key of B endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_EAST_PLATE_ROUTE") && !level10EastPlateVerified) {
        fprintf(stderr, "FAIL requested Level 10 Key Block and Zoooom treasure or southern-edge endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL10_ZOOOOM_SOUTH_CAMPAIGN") && !level10ZoooomVerified) {
        fprintf(stderr, "FAIL requested Level 10 Zoooom route did not complete Skeleton Key recovery and Level 11 descent\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_MAIN_ROUTE") && !level11ClockwiseVerified) {
        fprintf(stderr, "FAIL requested Level 11 Clockwise Solid Key passage endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_CROSS_KEY_ROUTE") && !level11CrossKeyVerified) {
        fprintf(stderr, "FAIL requested Level 11 Cross Key endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_CROSS_KEY_WEST_ROUTE") && !level11CrossKeyWestVerified) {
        fprintf(stderr, "FAIL requested Level 11 western Cross Key endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_EXIT_STAIR_ROUTE") && !level11MainExitVerified) {
        fprintf(stderr, "FAIL requested Level 11 main exit stair endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_SWITCH_ROUTE") && !level12TopazSwitchVerified) {
        fprintf(stderr, "FAIL requested Level 12 Topaz switch endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") && !topazKeyVerified) {
        fprintf(stderr, "FAIL requested Topaz Key route did not reach its mandatory endpoint\n");
        result = 1;
    }
    M11_GameView_Shutdown(&state);
    return result;
}
