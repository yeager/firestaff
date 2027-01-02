/* Natural PC34 HoC -> mummy -> first Gold Key campaign prefix.
 * Original records: Greatstone dm_pc_34/dungeon.dat/map_2.html, local map1
 * coordinates (DMWeb atlas uses Y+14). The focused test-only branches below
 * declare any starting-pose or combat cheats at their use sites.
 * ReDMCSB COMMAND.C:2155 -> CLIKMENU.C F0366; CLIKVIEW.C:437 -> F0275;
 * MOVESENS.C F0275:1527-1531 consumes C004/C011/C017 with Next=NONE. */
#include "dm1_v1_stairs_exit_direction_f0155_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "m11_game_view.h"
#include "asset_find_by_hash.h"
#include "dm1_pc34_physical_group_census_real.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include "firestaff/dm1/v1/G0491_pc34_compat.h"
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
/* Additional stamina refills start at the natural campaign's late moving-pit
 * approach and remain enabled through test exit. Survival assistance must not
 * change wounds, inventory or movement timers. */
static int dm1fd_refill_stamina_for_bridge;
static int dm1fd_tomb_return_hunt;
static int dm1fd_test_resource_assists_enabled(void)
{
    return getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") == NULL;
}
/* Monsters move freely in a menu-started game, so every campaign on that
 * event list fights and waits its way past them like the long tomb route. */
static int dm1fd_live_route_play(void)
{
    return getenv("FIRESTAFF_TEST_DM1_LEVEL13_TOMB_RETURN_ROUTE") != NULL ||
        getenv("FIRESTAFF_TEST_DM1_NATIVE_BOOT") != NULL;
}
/* Observe the legacy death-history limit without changing refill behavior. */
static void dm1fd_zero_hp_before_assist_for_test(
    const M11_GameViewState *s,const char *phase,int hero)
{
    const struct ChampionState_Compat *champ=&s->world.party.champions[hero];
    if(champ->present&&!champ->hp.current)
        fprintf(stderr,"ZERO_HP_BEFORE_ASSIST phase%s hero%d HP%u/%u partyDead%d worldPartyDead%d pose%d:%d,%d,d%d T%u\n",
            phase,hero,(unsigned)champ->hp.current,(unsigned)champ->hp.maximum,
            s->partyDead,s->world.partyDead,s->world.party.mapIndex,
            s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
}
#include "dm1_pc34_retry_real.h"
/* Without help the long deep maps save like a careful player: at most once
 * in 60 ticks, and only while everybody is on their feet. */
static void dm1retry_save_now_and_then(M11_GameViewState *s)
{
    static uint32_t last;
    if (s->world.party.mapIndex < 8 || s->world.gameTick < last + 60u) return;
    for (int i = 0; i < s->world.party.championCount && i < 4; ++i) {
        const struct ChampionState_Compat *hero = &s->world.party.champions[i];
        if (hero->present && hero->hp.current * 3 < hero->hp.maximum) return;
    }
    last = s->world.gameTick;
    (void)dm1retry_checkpoint(s, "on the way", 4, 5);
}
static void refill_party_for_test(M11_GameViewState *s)
{
    static int policyLogged;
    if (!s) return;
    if (!policyLogged) {
        fprintf(stderr, "NATURAL_RESOURCE_POLICY assists%d firstRefillAttempt%d:%d,%d tick%u\n",
            dm1fd_test_resource_assists_enabled(), s->world.party.mapIndex,
            s->world.party.mapX, s->world.party.mapY, s->world.gameTick);
        policyLogged = 1;
    }
    if (!dm1fd_test_resource_assists_enabled()) {
        dm1retry_save_now_and_then(s);
        return;
    }
    for (int i = 0; i < s->world.party.championCount && i < 4; ++i) {
        struct ChampionState_Compat *champion = &s->world.party.champions[i];
        if (!champion->present) continue;
        dm1fd_zero_hp_before_assist_for_test(s,"legacy-refill",i);
        champion->hp.current = champion->hp.maximum;
        champion->mana.current = champion->mana.maximum;
        if (dm1fd_refill_stamina_for_bridge)
            champion->stamina.current = champion->stamina.maximum;
    }
}
/* Explicit test-only survival assistance at a complete controller decision
 * boundary. It leaves every earlier campaign action unchanged and never runs
 * inside paid rune input, attack receipts or source timeline dispatch. */
int dm1fd_early_combat_assist_runtime_enabled = 1;
static int dm1fd_apply_early_combat_assist_for_test(
    M11_GameViewState *s, const char *boundary)
{
    static int activationLogged;
    if (!dm1fd_early_combat_assist_runtime_enabled ||
        !getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST") ||
        !dm1fd_test_resource_assists_enabled()) return 1;
    if (!s || s->partyDead || s->world.partyDead ||
        s->world.party.championCount != 3) return 0;
    /* Validate the whole original party before writing any assisted value.
     * A hero killed by an actual preceding source action remains a failure. */
    for (int h = 0; h < 3; ++h) {
        const struct ChampionState_Compat *hero = &s->world.party.champions[h];
        dm1fd_zero_hp_before_assist_for_test(s,"early-combat-admission",h);
        if (!hero->present || !hero->hp.current || !hero->hp.maximum ||
            !hero->stamina.maximum) return 0;
    }
    if (!activationLogged) {
        fprintf(stderr, "EARLY_COMBAT_ASSIST enabled boundary%s pose%d:%d,%d,d%d T%u policyHPcurrentToNormalMax(except first-descent entry)/staminaCurrentToExistingMax/manaUnchanged\n",
            boundary, s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction, s->world.gameTick);
        activationLogged = 1;
    }
    for (int h = 0; h < 3; ++h) {
        struct ChampionState_Compat *hero = &s->world.party.champions[h];
        unsigned hpBefore = hero->hp.current, maximumBefore = hero->hp.maximum;
        unsigned staminaBefore = hero->stamina.current;
        hero->hp.current = (strcmp(boundary,"pre-first-descent")==0 ||
                            strcmp(boundary,"prisoner-door55-crush")==0 ||
                            strcmp(boundary,"prisoner-resident-combat")==0 ||
                            strcmp(boundary,"map4-campaign-route")==0 ||
                            strcmp(boundary,"route-decision")==0 ||
                            strcmp(boundary,"map4-closed-grate-cast")==0 ||
                            strcmp(boundary,"pre-copper-mummy")==0)?2000:hero->hp.maximum;
        hero->stamina.current = hero->stamina.maximum;
        if(strcmp(boundary,"map4-closed-grate-cast")==0)
            hero->mana.current=hero->mana.maximum;
        /* A route decision happens every step; its policy is logged once. */
        if (strcmp(boundary,"route-decision") != 0 &&
            (hpBefore != hero->hp.current || maximumBefore != hero->hp.maximum ||
             staminaBefore != hero->stamina.current)) {
            fprintf(stderr, "EARLY_COMBAT_ASSIST boundary%s hero%d HP%u/%u->%u/%u stamina%u->%u existingStaminaMax%u mana%u/%u unchanged T%u\n",
                boundary, h, hpBefore, maximumBefore, (unsigned)hero->hp.current,
                (unsigned)hero->hp.maximum, staminaBefore,
                (unsigned)hero->stamina.current, (unsigned)hero->stamina.maximum,
                (unsigned)hero->mana.current, (unsigned)hero->mana.maximum,
                s->world.gameTick);
        }
    }
    return 1;
}
/* Explicit traversal assistance only at named complete decision boundaries.
 * Actual paid rune sequences never call this helper between their inputs. */
static int dm1fd_apply_mana_assist_for_test(M11_GameViewState *s,const char *phase)
{
    static int activationLogged;
    if (!getenv("FIRESTAFF_TEST_DM1_MANA_ASSIST") ||
        !dm1fd_test_resource_assists_enabled()) return 1;
    if (!s || s->partyDead || s->world.partyDead ||
        s->world.party.championCount != 3) return 0;
    /* Validate every original hero before any assisted current-mana write.
     * A native maximum of zero is valid and grants no assisted mana. */
    for (int h = 0; h < 3; ++h) {
        const struct ChampionState_Compat *hero = &s->world.party.champions[h];
        if (!hero->present || !hero->hp.current) return 0;
    }
    if (!activationLogged) {
        fprintf(stderr, "MANA_ASSIST enabled phase%s currentToUnchangedMax only pose%d:%d,%d,d%d T%u\n",
            phase, s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction, s->world.gameTick);
        activationLogged = 1;
    }
    for (int h = 0; h < 3; ++h) {
        struct ChampionState_Compat *hero = &s->world.party.champions[h];
        if (hero->mana.current < hero->mana.maximum) {
            unsigned before = hero->mana.current;
            hero->mana.current = hero->mana.maximum;
            fprintf(stderr, "MANA_ASSIST phase%s hero%d mana%u->%u unchangedMax%u pose%d:%d,%d,d%d T%u\n",
                phase, h, before, (unsigned)hero->mana.current,
                (unsigned)hero->mana.maximum, s->world.party.mapIndex,
                s->world.party.mapX, s->world.party.mapY,
                s->world.party.direction, s->world.gameTick);
        }
    }
    return 1;
}
/* Read-only CHAMPION.C F0306/F0309:1078-1103/1157-1177 capacity,
 * then exact F0310:1180-1215 step timing. Never refresh the live cache. */
static unsigned dm1fd_stamina_assist_movement_snapshot_for_test(
    M11_GameViewState *s,int hero,unsigned *derivedMax)
{
    const struct ChampionState_Compat *champ=&s->world.party.champions[hero];
    int feetIcon=M11_GameView_GetObjectIconIndexForThing(s,champ->inventory[CHAMPION_SLOT_FEET]);
    unsigned maximum=F0309_CHAMPION_GetMaximumLoadForSource_Compat(
        champ,feetIcon,s->world.pc34F0306FirstOperandFirst);
    *derivedMax=maximum;
    if(!maximum)return 0; /* Report unavailable rather than invent capacity. */
    unsigned ticks,woundTicks;
    if(maximum>champ->load) {
        ticks=2;
        if((unsigned long long)champ->load*8u>(unsigned long long)maximum*5u)++ticks;
        woundTicks=1;
    }else {
        ticks=4+((unsigned)champ->load-maximum)*4u/maximum;
        woundTicks=2;
    }
    if(champ->wounds&0x0020u)ticks+=woundTicks;
    if(feetIcon==194&&ticks)--ticks;
    return ticks;
}
/* Explicit one-boundary traversal aid, never an intra-action refill. */
static int dm1fd_apply_stamina_assist_for_test(M11_GameViewState *s,const char *phase)
{
    static int activationLogged;
    if(!getenv("FIRESTAFF_TEST_DM1_STAMINA_ASSIST")||
       !dm1fd_test_resource_assists_enabled())return 1;
    if(!s||s->partyDead||s->world.partyDead||s->world.party.championCount!=3)return 0;
    for(int h=0;h<3;h++) {
        const struct ChampionState_Compat *hero=&s->world.party.champions[h];
        if(!hero->present||!hero->hp.current||!hero->stamina.maximum)return 0;
    }
    if(!activationLogged) {
        fprintf(stderr,"STAMINA_ASSIST enabled phase%s currentToUnchangedMax only pose%d:%d,%d,d%d T%u\n",
            phase,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,
            s->world.party.direction,s->world.gameTick);
        activationLogged=1;
    }
    unsigned partyAfterTicks=0,unavailable=0;
    for(int h=0;h<3;h++) {
        struct ChampionState_Compat *hero=&s->world.party.champions[h];
        unsigned before=hero->stamina.current,maxBefore=0,maxAfter=0;
        unsigned ticksBefore=dm1fd_stamina_assist_movement_snapshot_for_test(s,h,&maxBefore);
        if(hero->stamina.current<hero->stamina.maximum) {
            hero->stamina.current=hero->stamina.maximum;
            fprintf(stderr,"STAMINA_ASSIST phase%s hero%d stamina%u->%u unchangedMax%u wounds%04x pose%d:%d,%d,d%d T%u\n",
                phase,h,before,(unsigned)hero->stamina.current,(unsigned)hero->stamina.maximum,
                hero->wounds,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,
                s->world.party.direction,s->world.gameTick);
        }
        unsigned ticksAfter=dm1fd_stamina_assist_movement_snapshot_for_test(s,h,&maxAfter);
        if(!ticksAfter)++unavailable;
        if(ticksAfter>partyAfterTicks)partyAfterTicks=ticksAfter;
        fprintf(stderr,"STAMINA_ASSIST movement phase%s hero%d load%u cachedMax%u derivedMax%u->%u sourceF0306FirstOperand%d wounds%04x nativeTicks%u->%u T%u\n",
            phase,h,hero->load,hero->maxLoad,maxBefore,maxAfter,s->world.pc34F0306FirstOperandFirst,
            hero->wounds,ticksBefore,ticksAfter,s->world.gameTick);
    }
    fprintf(stderr,"STAMINA_ASSIST movement summary phase%s partyNativeTicks%u above3%d unavailable%u fixedRouteUnchanged1 T%u\n",
        phase,partyAfterTicks,partyAfterTicks>3,unavailable,s->world.gameTick);
    return 1;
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
/* The receipt of one floor item among all that the frame draws. */
static void floor_item_receipt(M11_GameViewState *s, unsigned short thing,
                               M11_Dm1FloorItemHostPresentationReceipt *out)
{
    static unsigned char rgba[224 * 136 * 4];
    unsigned count, i, w, h;
    memset(out, 0, sizeof(*out));
    M11_GameView_Draw(s, frame, 320, 200);
    count = M11_GameView_GetDm1FloorItemDrawCount();
    for (i = 0; i < count; ++i) {
        M11_Dm1FloorItemHostPresentationReceipt one;
        if (M11_GameView_CopyDm1FloorItemDrawProjectedRgba(
                s, i, &one, rgba, sizeof(rgba), &w, &h) &&
            (one.sourceThing & 0x3fff) == thing) *out = one;
    }
}

static int dm1heal_button(const M11_GameViewState *s, int x, int y);
#include "dm1_pc34_far_floor_item_real.h"
static int click(M11_GameViewState *s, int x, int y)
{
    const int button = dm1heal_button(s, x, y);
    M11_GameView_Draw(s, frame, 320, 200);
    const int steppedUp = far_item_reach(s, frame, &x, &y);
    int result = M11_GameView_HandlePointerButton(s, x, y, button);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 &&
             s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    (void)M11_GameView_HandlePointerButtonRelease(s, x, y, button);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 &&
             s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    if (steppedUp) far_item_leave(s);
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

static int dm1fd_start_probe_or_legacy(M11_GameViewState *s, const char *archive)
{
    const char *native = getenv("FIRESTAFF_TEST_DM1_NATIVE_BOOT");
    /* Another DM1 edition, by the MD5 of its GRAPHICS.DAT. */
    const char *edition = getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5");
    const char *md5 = edition ? edition : "fa6b1aa29e191418713bf2cda93d962e";
    char graphics[ASSET_PATH_MAX];
    M11_GameLaunchSpec spec;

    if (!native && !edition) return M11_GameView_StartDm1(s, archive);
    if (native && strcmp(native, "1") != 0) return 0;
    if (!asset_find_by_md5(archive, md5, graphics, (int)sizeof(graphics), 8))
        return 0;
    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER";
    spec.gameId = "dm1";
    spec.dataDir = archive;
    spec.sourceId = "dm1";
    spec.rendererBackend = M12_RENDERER_BACKEND_AUTO;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.verifiedAssetMd5 = md5;
    spec.verifiedAssetPath = graphics;
    /* The native M11 gate rehashes the exact discovered owner and dungeon;
     * no guessed archive member, save, extraction or legacy fallback. */
    return M11_GameView_Start(s, &spec);
}

/* Narrow authenticated startup probe. Empty HoC ACTIVE/C37 is valid;
 * no party, group, event or clock is supplied by this read-only census. */
static int dm1fd_native_state_probe(M11_GameViewState *s, int positive, int idleTicks)
{
    const char *native = getenv("FIRESTAFF_TEST_DM1_NATIVE_BOOT");

    if (!native || strcmp(native, "1") != 0 || (idleTicks != 0 && idleTicks != 8))
        return 0;
    for (int phase = 0; phase <= idleTicks; ++phase) {
        struct GameWorld_Compat *w = &s->world;
        int physical = 0;
        int active = 0;
        int c37 = 0;
        int occupied = 0;
        int slot = 0;
        unsigned char seen[1024] = {0};
        unsigned char seenSourceSlot[DM1_PC34_ACTIVE_GROUP_CAPACITY] = {0};
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat event;

        if (!w->dungeon || !w->things || w->things->groupCount > 1024 ||
            !F0729_TIMELINE_IsNativePC34_Compat(&w->timeline) ||
            !F0729a_TIMELINE_ValidateNativePC34_Compat(&w->timeline) ||
            F0720c_TIMELINE_GetCapacity_Compat(&w->timeline) != 467 ||
            w->pc34NativeTimelineFault) return 0;
        for (int group = 0; group < w->things->groupCount; ++group) {
            if (w->things->groups[group].health[0] &&
                locate_group(s, group, NULL, NULL, NULL) == w->partyMapIndex)
                ++physical;
        }
        /* F0183 grows the source-slot storage high-water mark; F0189
         * retirement leaves it allocated while the live rows shrink. */
        if (w->creatureAICount < 0 ||
            w->creatureAICount > DM1_PC34_ACTIVE_GROUP_CAPACITY ||
            w->pc34ActiveGroupSourceCount < 0 ||
            w->pc34ActiveGroupSourceCount > DM1_PC34_ACTIVE_GROUP_CAPACITY ||
            w->creatureAICount > w->pc34ActiveGroupSourceCount) {
            fprintf(stderr, "NATIVE_CENSUS_FAIL capacity phase%d T%u liveRows%d "
                    "sourceStorageCount%d maximum%d\n", phase, w->gameTick,
                    w->creatureAICount, w->pc34ActiveGroupSourceCount,
                    DM1_PC34_ACTIVE_GROUP_CAPACITY);
            return 0;
        }
        for (int i = 0; i < w->creatureAICount; ++i) {
            const struct CreatureAIState_Compat *ai = &w->creatureAI[i];
            int x = -1;
            int y = -1;
            int group = ai->reserved0;

            if (group < 0 || group >= w->things->groupCount || seen[group]++ ||
                !w->things->groups[group].health[0] ||
                !w->pc34ActiveGroupSourceSlotValid[i] ||
                locate_group(s, group, &x, &y, NULL) != w->partyMapIndex ||
                ai->groupMapIndex != w->partyMapIndex ||
                ai->groupMapX != x || ai->groupMapY != y) return 0;
            /* Native raw C04 byte5 aliases ACTIVE slot; typed cells keep
             * formation and must not be compared to that source alias. */
            const unsigned char *raw = dm1_v1_dungeon_get_thing_data_pc34(
                w->things, (unsigned short)((THING_TYPE_GROUP << 10) | group));
            int sourceSlot = w->pc34ActiveGroupSourceSlot[i];
            if (sourceSlot < 0 || sourceSlot >= w->pc34ActiveGroupSourceCount ||
                seenSourceSlot[sourceSlot]++ || !raw || raw[5] != sourceSlot) {
                fprintf(stderr, "NATIVE_CENSUS_FAIL source-slot phase%d T%u row%d group%d "
                        "sourceSlot%d storage%d rawValid%d raw5%d\n", phase, w->gameTick,
                        i, group, sourceSlot, w->pc34ActiveGroupSourceCount,
                        raw != NULL, raw ? raw[5] : -1);
                return 0;
            }
            if (phase == 0 && !dm1_real_group_owner_census_with_raw_cells(
                    w->dungeon, w->things, group, w->partyMapIndex, x, y,
                    sourceSlot)) return 0;
            ++active;
        }
        if (active != physical || active > w->pc34ActiveGroupSourceCount) {
            fprintf(stderr, "NATIVE_CENSUS_FAIL counts phase%d T%u live%d physical%d "
                    "aiRows%d sourceStorageCount%d occupied%d\n", phase, w->gameTick,
                    active, physical, w->creatureAICount,
                    w->pc34ActiveGroupSourceCount, w->timeline.count);
            return 0;
        }
        while (F0732_TIMELINE_NativeNextSlot_Compat(
                &w->timeline, slot, &slot, &source, &event)) {
            ++occupied;
            if (source.type == 37) {
                int x = -1;
                int y = -1;
                int group = event.aux0;

                if (event.kind != TIMELINE_EVENT_CREATURE_REACTION ||
                    event.aux2 != 37 || group < 0 || group >= w->things->groupCount ||
                    !w->things->groups[group].health[0] ||
                    locate_group(s, group, &x, &y, NULL) != event.mapIndex ||
                    x != event.mapX || y != event.mapY ||
                    source.b_mapX != event.mapX || source.b_mapY != event.mapY) {
                    int currentX = -1;
                    int currentY = -1;
                    int currentMap = -1;
                    const struct DungeonGroup_Compat *g = NULL;
                    const unsigned char *raw = NULL;
                    if (group >= 0 && group < w->things->groupCount) {
                        g = &w->things->groups[group];
                        currentMap = locate_group(s, group, &currentX, &currentY, NULL);
                        raw = dm1_v1_dungeon_get_thing_data_pc34(w->things,
                            (unsigned short)((THING_TYPE_GROUP << 10) | group));
                    }
                    fprintf(stderr, "NATIVE_CENSUS_FAIL C37 phase%d T%u physicalSlot%d "
                            "sourceTime%08x type%u priority%u xy%u,%u cell%u effect%u "
                            "payloadKind%d due%u map%d xy%d,%d cell%d aux%d/%d/%d/%d/%d "
                            "group%d currentFloor%d:%d,%d groupValid%d rawValid%d\n",
                            phase, w->gameTick, slot, (unsigned)source.map_time,
                            (unsigned)source.type, (unsigned)source.priority,
                            (unsigned)source.b_mapX, (unsigned)source.b_mapY,
                            (unsigned)source.c_cell, (unsigned)source.c_effect,
                            event.kind, event.fireAtTick, event.mapIndex, event.mapX,
                            event.mapY, event.cell, event.aux0, event.aux1, event.aux2,
                            event.aux3, event.aux4, group, currentMap, currentX, currentY,
                            g != NULL, raw != NULL);
                    if (g)
                        fprintf(stderr, "NATIVE_CENSUS_GROUP type%u count%u HP%u/%u/%u/%u "
                                "next%04x possession%04x typedCells%u rawNext%04x raw5%d\n",
                                (unsigned)g->creatureType, (unsigned)g->count,
                                (unsigned)g->health[0], (unsigned)g->health[1],
                                (unsigned)g->health[2], (unsigned)g->health[3],
                                (unsigned)g->next, (unsigned)g->slot, (unsigned)g->cells,
                                raw ? dm1_real_word(raw) : 0xffffu, raw ? raw[5] : -1);
                    for (int i = 0; i < w->creatureAICount; ++i) {
                        const struct CreatureAIState_Compat *ai = &w->creatureAI[i];
                        if (ai->reserved0 == group)
                            fprintf(stderr, "NATIVE_CENSUS_ACTIVE row%d group%d at%d:%d,%d "
                                    "slotValid%d sourceSlot%d formation%d\n", i, group,
                                    ai->groupMapIndex, ai->groupMapX, ai->groupMapY,
                                    w->pc34ActiveGroupSourceSlotValid[i],
                                    w->pc34ActiveGroupSourceSlot[i], ai->groupCells);
                    }
                    return 0;
                }
                ++c37;
            }
            ++slot;
        }
        /* F0195/F0180 produces initial C37 before any subsequent idle;
         * later native C29-C41 transitions need not preserve its type37. */
        if (positive && phase == 0 &&
            (w->partyMapIndex != 1 || w->party.mapIndex != 1 ||
             physical <= 0 || active <= 0 || c37 <= 0)) return 0;
        /* NextSlot returning false at capacity is normal termination. */
        if (occupied != w->timeline.count) {
            fprintf(stderr, "NATIVE_CENSUS_FAIL iterator phase%d T%u enumerated%d "
                    "count%d nextPhysicalSlot%d capacity%d\n", phase, w->gameTick,
                    occupied, w->timeline.count, slot,
                    F0720c_TIMELINE_GetCapacity_Compat(&w->timeline));
            return 0;
        }
        fprintf(stderr, "%s phase%d tick%u native1 capacity467 "
                "occupied%d C37%d ACTIVE%d physicalCurrentMap%d fault%d\n",
                idleTicks ? "NATIVE_STARTUP_PROBE" : "NATIVE_STATE_PROBE",
                phase, w->gameTick, occupied, c37, active, physical,
                w->pc34NativeTimelineFault);
        if (phase < idleTicks) {
            uint32_t tick = w->gameTick;
            if (M11_GameView_AdvanceIdleTick(s) == M11_GAME_INPUT_IGNORED ||
                w->gameTick != tick + 1) {
                fprintf(stderr, "FAIL native startup real idle phase%d tick%u->%u "
                        "champions%d; no clock override\n",
                        phase, tick, w->gameTick, w->party.championCount);
                return 0;
            }
        }
    }
    if (idleTicks == 8)
        puts(positive
            ? "PASS native first-map admission with original ACTIVE/C37 and eight actual ticks"
            : "PASS authenticated native I34E NEWGAME and eight actual idle ticks; startup scope only");
    return 1;
}

#define REQUIRE(x, msg)                                                                            \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            fprintf(stderr, "FAIL %s tick%u hp%u\n", msg, state.world.gameTick,                    \
                    state.world.party.champions[0].hp.current);                                    \
            goto done;                                                                             \
        }                                                                                          \
    } while (0)
static int dm1fd_map3_rockpile_kite(M11_GameViewState *s,
    unsigned char *fb,int map,int gi,int goalX,int goalY,int *rockpileDeaths);
/* Test readers: native payloads use occupied physical slots, while compact
 * event order remains unchanged. No timeline or gameplay state is written. */
struct Dm1ProbeEventReader {
    int next;
    int visited;
};
static int dm1probe_next_event(const M11_GameViewState *s,
                              struct Dm1ProbeEventReader *reader,
                              struct TimelineEvent_Compat *payload)
{
    const struct TimelineQueue_Compat *queue = &s->world.timeline;
    int native = F0729_TIMELINE_IsNativePC34_Compat(queue);
    if (native && !F0729a_TIMELINE_ValidateNativePC34_Compat(queue)) return -1;
    if (reader->visited == queue->count) return 0;
    if (reader->visited < 0 || reader->visited > queue->count) return -1;
    if (native) {
        struct DM1_Event_V1 source;
        int physical = -1;
        if (!F0732_TIMELINE_NativeNextSlot_Compat(
                queue, reader->next, &physical, &source, payload)) return -1;
        reader->next = physical + 1;
    } else {
        *payload = queue->events[reader->next++];
    }
    ++reader->visited;
    return 1;
}

/* GROUP.C F0183:434-435 / F0184:477-478: only a live current-map native
 * group uses its actual ACTIVE source slot in raw C04 byte5. */
static int dm1probe_group_raw_cells_match(const M11_GameViewState *s, int group, int map)
{
    const struct GameWorld_Compat *w = &s->world;
    if (group < 0 || group >= w->things->groupCount) return 0;
    const unsigned char *raw = dm1_v1_dungeon_get_thing_data_pc34(
        w->things, (unsigned short)((THING_TYPE_GROUP << 10) | group));
    if (!raw) return 0;
    if (!F0729_TIMELINE_IsNativePC34_Compat(&w->timeline) || map != w->partyMapIndex)
        return raw[5] == w->things->groups[group].cells;
    if (w->pc34ActiveGroupSourceCount < 0 ||
        w->pc34ActiveGroupSourceCount > DM1_PC34_ACTIVE_GROUP_CAPACITY ||
        w->creatureAICount < 0 || w->creatureAICount > w->pc34ActiveGroupSourceCount)
        return 0;
    int x = -1;
    int y = -1;
    int active = -1;
    if (locate_group(s, group, &x, &y, NULL) != map) return 0;
    for (int i = 0; i < w->creatureAICount; ++i) {
        const struct CreatureAIState_Compat *ai = &w->creatureAI[i];
        if (ai->reserved0 != group) continue;
        if (active >= 0 || ai->groupMapIndex != map || ai->groupMapX != x || ai->groupMapY != y)
            return 0;
        active = i;
    }
    if (active < 0 || w->pc34ActiveGroupSourceSlotValid[active] != 1) return 0;
    int slot = w->pc34ActiveGroupSourceSlot[active];
    if (slot < 0 || slot >= w->pc34ActiveGroupSourceCount) return 0;
    for (int i = 0; i < w->creatureAICount; ++i)
        if (i != active && w->pc34ActiveGroupSourceSlotValid[i] &&
            w->pc34ActiveGroupSourceSlot[i] == slot) return 0;
    return raw[5] == slot;
}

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
#include "dm1_pc34_map6_pre_stair_storage_real.h"
#include "dm1_pc34_map6_food_rest_real.h"
#include "dm1_pc34_map7_ghost118_real.h"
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
static void dm1fd_report_input_rejection(const M11_GameViewState *s)
{
        if (dm1fd_live_route_play()) {
            struct MovementResult_Compat probe = {0};
            int allowed = F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,
                &s->world.party, MOVE_FORWARD, &probe);
            fprintf(stderr, "TOMB_INPUT_STATUS action[%s] outcome[%s] inspect[%s] pause%u inventory%d mapOverlay%d dialog%d resting%d eye%d food%d worldLocks%d/%d worldMap%d pending%d stairApplied%d probe%d/code%d/%d:%d,%d,d%d\n",
                s->lastAction, s->lastOutcome, s->inspectTitle, s->pauseReasons,
                s->inventoryPanelActive, s->mapOverlayActive, s->dialogOverlayActive,
                s->resting, s->v1EyePressActive, s->v1FoodCommandPending,
                s->world.disabledMovementTicks, s->world.projectileDisabledMovementTicks,
                s->world.partyMapIndex, s->world.newPartyMapIndex,
                s->lastDm1V1MovementPipelineResult.core.stairTransitionApplied,
                allowed, probe.resultCode, probe.newMapIndex, probe.newMapX,
                probe.newMapY, probe.newDirection);
        }
}
static int dm1fd_test_refill_idle_tick(M11_GameViewState *s)
{
    uint32_t before = s->world.gameTick;
    (void)M11_GameView_AdvanceIdleTick(s);
    if (s->world.gameTick != before + 1 || s->partyDead || s->world.partyDead) {
        fprintf(stderr, "DM1_REFILL_IDLE rejected result%d tick%u->%u pose%d:%d,%d,d%d disabled%d/%d dead%d/%d emissions%d\n",
            M11_GAME_INPUT_IGNORED, before, s->world.gameTick, s->world.party.mapIndex,
            s->world.party.mapX, s->world.party.mapY, s->world.party.direction,
            s->dm1V1MovementPipeline.disabledMovementTicks,
            s->dm1V1MovementPipeline.projectileDisabledMovementTicks,
            s->partyDead, s->world.partyDead, s->lastTickResult.emissionCount);

        dm1fd_report_input_rejection(s);
        return 0;
    }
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
    int result = M11_GameView_HandleInput(s, input);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 && s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    if (result == M11_GAME_INPUT_IGNORED ||
        s->world.gameTick != tick + 1u || s->partyDead || s->world.partyDead) {
        fprintf(stderr, "DM1_REFILL_INPUT rejected action%d result%d tick%u->%u pose%d:%d,%d,d%d disabled%d/%d dead%d/%d emissions%d\n",
            input, result, tick, s->world.gameTick, s->world.party.mapIndex,
            s->world.party.mapX, s->world.party.mapY, s->world.party.direction,
            s->dm1V1MovementPipeline.disabledMovementTicks,
            s->dm1V1MovementPipeline.projectileDisabledMovementTicks,
            s->partyDead, s->world.partyDead, s->lastTickResult.emissionCount);
        dm1fd_report_input_rejection(s);
        return 0;
    }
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
static int dm1fd_route_combat_active;
static int dm1fd_walk_with_native_route_combat(M11_GameViewState *s,
    unsigned char *fb, int map, int x, int y);
static int dm1fd_walk_to_square_with_test_refill_raw(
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
/* The Tomb variant has a different live creature history after its real
 * Arena detour. Reuse normal combat at blocked later waypoints, preserving
 * every movement, item and puzzle guard. Nested pursuit uses the raw walker. */
static int dm1fd_walk_to_square_with_test_refill(
    M11_GameViewState *s, int map, int goalX, int goalY)
{
    if (!dm1fd_route_combat_active &&
        ((map >= 8 && dm1fd_live_route_play()) ||
         (map >= 9 && getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE"))))
        return dm1fd_walk_with_native_route_combat(s, frame, map, goalX, goalY);
    return dm1fd_walk_to_square_with_test_refill_raw(s, map, goalX, goalY);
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
        int campaignNativeRoute =
            getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE") ||
            getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") ||
            getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN");
        int reachedApproach = s->world.party.mapIndex == map &&
            s->world.party.mapX == approachX &&
            s->world.party.mapY == approachY ? 1 : campaignNativeRoute ?
            dm1fd_walk_with_native_route_combat(s, fb, map, approachX, approachY) :
            dm1fd_walk_to_square_with_test_refill(s, map, approachX, approachY);
        if (!reachedApproach ||
            !dm1fd_face_with_test_refill(s, facing[side])) {
            if (campaignNativeRoute && wanted == 0x2802u)
                fprintf(stderr, "NATURAL_GEM pickup approach side%d result%d pose%d:%d,%d,d%d face%d\n",
                    side, reachedApproach, s->world.party.mapIndex, s->world.party.mapX,
                    s->world.party.mapY, s->world.party.direction, facing[side]);
            continue;
        }
        /* A real campaign death can leave a deep floor pile. Keep taking
         * the currently rendered top object through the ordinary UI until
         * the requested owner is exposed; four clicks silently missed it. */
        for (int pickup = 0; pickup < 64; ++pickup) {
            M11_Dm1FloorItemHostPresentationReceipt receipt;
            M11_GameView_Draw(s, fb, 320, 200);
            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
            if (campaignNativeRoute && wanted == 0x2802u)
                fprintf(stderr, "NATURAL_GEM pickup receipt side%d valid%d lane%d dst%d,%d,%d,%d facing%d pose%d,%d\n",
                    side, receipt.valid, receipt.floorItemLane, receipt.destinationX,
                    receipt.destinationY, receipt.destinationW, receipt.destinationH,
                    s->world.party.direction, s->world.party.mapX, s->world.party.mapY);
            int clickX = receipt.destinationX + receipt.destinationW / 2;
            int clickY = receipt.destinationY + receipt.destinationH / 2;
            int clicked = 0;
            if (receipt.valid && receipt.floorItemLane) {
                if (campaignNativeRoute) {
                    const int steppedUp = far_item_reach(s, fb, &clickX, &clickY);
                    int result = M11_GameView_HandlePointerButton(
                        s, clickX, clickY, M11_DM1_MOUSE_MASK_LEFT);
                    if (M11_GameView_UsesDm1SourceCommandQueue(s))
                        for (int guard = 0; guard < 64 &&
                             s->dm1V1MovementPipeline.commandQueue.count; ++guard)
                            (void)M11_GameView_PollDm1SourceCommands(s);
                    (void)M11_GameView_HandlePointerButtonRelease(
                        s, clickX, clickY, M11_DM1_MOUSE_MASK_LEFT);
                    clicked = result != M11_GAME_INPUT_IGNORED;
                    if (steppedUp) far_item_leave(s);
                } else {
                    clicked = dm1heal_click(s, fb, clickX, clickY);
                }
            }
            if (!clicked) break;
            unsigned short held =
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
            if (campaignNativeRoute && wanted == 0x2802u)
                fprintf(stderr, "NATURAL_GEM pickup side%d n%d held%04x owners%d\n",
                    side, pickup, held,
                    held == THING_NONE || held == THING_ENDOFLIST ? 0 : dm1cavern_owners(s, held));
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
        if (groupMap != map) return 0;
        /* The target is an active roaming creature. Waiting for an earlier
         * projectile advances its AI and can invalidate the saved approach.
         * Recompute pursuit on the current tick before aiming. */
        if (abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1) {
            if (!dm1fd_pursue_group_with_test_refill(s, map, groupIndex)) {
                fprintf(stderr, "LEVEL9_EF_TO_G lost adjacency group%d map%d at%d,%d party%d:%d,%d\n",
                    groupIndex, groupMap, gx, gy, s->world.party.mapIndex,
                    s->world.party.mapX, s->world.party.mapY);
                return 0;
            }
            groupMap = locate_group(s, groupIndex, &gx, &gy, NULL);
            if (groupMap != map ||
                abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1)
                continue;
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
/* GROUP.C F0209 keeps a frightened group moving while its fear counts down,
 * so a fast one outruns the party. Hold the position until the group comes
 * back within reach or dies, for instance from a poison cloud. */
static int dm1fd_hold_until_group_in_reach(M11_GameViewState *s, int map,
                                           int groupIndex)
{
    for (int hold = 0; hold < 1024; ++hold) {
        int gx = -1, gy = -1;
        if (!s->world.things->groups[groupIndex].health[0]) return 1;
        if (locate_group(s, groupIndex, &gx, &gy, NULL) != map) return 0;
        if (abs(gx - s->world.party.mapX) +
            abs(gy - s->world.party.mapY) == 1) return 1;
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    }
    return 0;
}
static int dm1fd_strike_and_step(M11_GameViewState *s, unsigned char *fb,
                                 int map, int gi);
/* From map 9 on, play without help fights everything material one way. */
static int dm1fd_fights_alone(int map)
{
    return map >= 9 && getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") != NULL;
}
static int dm1fd_kill_group_with_practiced_fireball(M11_GameViewState *s,
                                                     unsigned char *fb,
                                                     int map, int groupIndex)
{
    struct DungeonGroup_Compat *group;
    if (!s || !fb || groupIndex < 0 ||
        groupIndex >= s->world.things->groupCount) return 0;
    if (dm1fd_fights_alone(map)) return dm1fd_strike_and_step(s, fb, map, groupIndex);
    group = &s->world.things->groups[groupIndex];
    int unchangedCasts = 0;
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
        /* The group acted during the wait, and poison can have killed it. */
        if (!group->health[0]) break;
        if (locate_group(s, groupIndex, &gx, &gy, NULL) != map) return 0;
        if (abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1 &&
            !dm1fd_pursue_group_with_test_refill(s, map, groupIndex)) {
            if (!dm1fd_hold_until_group_in_reach(s, map, groupIndex)) return 0;
            if (!group->health[0]) break;
        }
        if (locate_group(s, groupIndex, &gx, &gy, NULL) != map ||
            abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1)
            return 0;
        int direction = gx > s->world.party.mapX ? 1 :
                        gx < s->world.party.mapX ? 3 :
                        gy > s->world.party.mapY ? 2 : 0;
        if (!dm1fd_face_with_test_refill(s, direction)) return 0;
        refill_party_for_test(s);
        unsigned before = group->health[0], beforeCount = group->count;
        unsigned fireSkill = (unsigned)M11_GameView_GetSkillLevel(s, 0,
                                                                  DM1_SKILL_FIRE);
        if (!dm1stairs_fireball(s, fb, 0)) return 0;
        for (int tick = 0; tick < 16 && group->health[0] == before; ++tick)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        fprintf(stderr,
            "CAMPAIGN_C_TO_D practiced Lo Ful Ir group%d shot%d Fire%d HP%u->%u pose%d,%d,d%d\n",
            groupIndex, shot + 1, fireSkill, before, group->health[0],
            s->world.party.mapX, s->world.party.mapY, s->world.party.direction);
        if (dm1fd_live_route_play()) {
            unchangedCasts = group->health[0] == before && group->count == beforeCount
                ? unchangedCasts + 1 : 0;
            if (unchangedCasts >= 8) {
                fprintf(stderr, "TOMB_FIREBALL group%d no damage after eight casts\n", groupIndex);
                return 0;
            }
        }
    }
    return !group->health[0] && locate_group(s, groupIndex, NULL, NULL, NULL) != map;
}
static int dm1fd_weary(const M11_GameViewState *s);
static int dm1fd_sleep_away_from(M11_GameViewState *s, int map, int gi);
static int dm1fd_kill_group_with_native_spell(M11_GameViewState *s,
                                               unsigned char *fb, int map,
                                               int groupIndex, int poison)
{
    if (!s || !fb || groupIndex < 0 || groupIndex >= s->world.things->groupCount)
        return 0;
    struct DungeonGroup_Compat *group = &s->world.things->groups[groupIndex];
    /* ReDMCSB PROJEXPL.C F0217:532-533 rejects other projectile kinds
     * against non-material creatures; C019 and C020 have attribute 0x0040. */
    int admittedNonmaterial = group->creatureType == CREATURE_TYPE_WATER_ELEMENTAL ||
        group->creatureType == CREATURE_TYPE_MATERIALIZER;
    if (!poison && !admittedNonmaterial &&
        (dm1fd_tomb_return_hunt || getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))) {
        struct DM1CreatureInfo_Compat info;
        if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world, group->creatureType, &info))
            return 0;
        admittedNonmaterial = (info.attributes & 0x0040u) != 0;
    }
    if (poison ? group->creatureType != CREATURE_TYPE_WIZARD_EYE :
        !admittedNonmaterial) return 0;
    unsigned previousHealth = group->health[0], previousCount = group->count;
    static int savedGroup = -1; /* This fight is entered many times. */
    static unsigned saved;
    int unchangedCasts = 0, naps = 0;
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
            if (!dm1fd_pursue_group_with_test_refill(s, map, groupIndex) &&
                !dm1fd_hold_until_group_in_reach(s, map, groupIndex)) return 0;
            continue;
        }
        int direction = gx > s->world.party.mapX ? 1 :
                        gx < s->world.party.mapX ? 3 :
                        gy > s->world.party.mapY ? 2 : 0;
        if (!dm1fd_face_with_test_refill(s, direction)) return 0;
        /* A spell flies down the caster's own side of the corridor. Put the
         * caster on a side where one of the creatures stands. */
        if (unchangedCasts && group->cells != 0xffu) {
            #define DM1FD_LEFT_SIDE(cell) (((((cell) - direction) & 3) % 3) == 0)
            int casterLeft = DM1FD_LEFT_SIDE(s->world.party.champions[0].cell), covered = 0;
            for (int creature = 0; creature <= (int)group->count && creature < 4; ++creature)
                covered |= DM1FD_LEFT_SIDE((group->cells >> (creature * 2)) & 3) == casterLeft;
            for (int hero = 1; !covered && hero < s->world.party.championCount; ++hero)
                if (DM1FD_LEFT_SIDE(s->world.party.champions[hero].cell) != casterLeft) {
                    if (!dm1stairs_swap_champions(s, fb, 0, hero)) return 0;
                    covered = 1;
                }
            #undef DM1FD_LEFT_SIDE
        }
        /* PROJEXPL.C F0220:834-841 harms a Materializer only while it is
         * attacking, so a player casts when it shows itself. */
        for (int wait = 0; group->creatureType == CREATURE_TYPE_MATERIALIZER &&
             wait < 64 && group->health[0]; ++wait) {
            int attacking = 0;
            for (int ai = 0; ai < s->world.creatureAICount; ++ai)
                if (s->world.creatureAI[ai].reserved0 == groupIndex)
                    for (int creature = 0; creature <= (int)group->count && creature < 4; ++creature)
                        attacking |= s->world.creatureAI[ai].aspect[creature] & 0x80;
            if (attacking) break;
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        }
        if (!group->health[0]) break;
        if (locate_group(s, groupIndex, &gx, &gy, NULL) != map ||
            abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1) continue;
        refill_party_for_test(s);
        /* Play without help: creatures do not heal, so a caster short of
         * mana goes away to sleep and comes back. */
        if (getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
            int cornered = 0;
            if (savedGroup != groupIndex || group->health[0] + 60u <= saved) {
                savedGroup = groupIndex;
                saved = group->health[0];
                (void)dm1retry_checkpoint(s, "in a fight of spells", 6, 1);
            }
            if (s->world.party.champions[0].mana.current < 12 || dm1fd_weary(s)) {
                const uint32_t tired = s->world.gameTick;
                if (!dm1fd_sleep_away_from(s, map, groupIndex)) return 0;
                /* Cornered: spend what mana there is. */
                cornered = s->world.gameTick == tired &&
                    s->world.party.champions[0].mana.current >= 12;
                if (s->world.party.champions[0].mana.current < 12) {
                    for (int wait = 0; wait < 16; ++wait)
                        if (!dm1fd_test_refill_idle_tick(s)) return 0;
                    if (++naps >= 64) return 0;
                    --attempt;
                }
                unchangedCasts = -1;
                if (!cornered) continue;
            }
        }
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
static int dm1fd_emerald_armour_lethal_melee_seen;
static int dm1fd_kill_group_with_native_melee_mode(M11_GameViewState *s,
                                             unsigned char *fb, int map, int gi, int allowPursuit)
{
    if (!s || !fb || gi < 0 || gi >= s->world.things->groupCount) return 0;
    if (dm1fd_fights_alone(map)) return dm1fd_strike_and_step(s, fb, map, gi);
    struct DungeonGroup_Compat *group = &s->world.things->groups[gi];
    const int originalCreatureType = group->creatureType;
    int originalEmeraldCarrier = map == 11 && gi == 20 &&
        originalCreatureType == CREATURE_TYPE_ANIMATED_ARMOUR &&
        (group->slot & 0x3fffu) == 0x2898u && dm1cavern_owners(s, 0x2898u) == 1;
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
            if (!allowPursuit || !dm1fd_pursue_group_with_test_refill(s, map, gi)) return 0;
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
                if (!dropped && originalEmeraldCarrier && receipts[i].groupIndex == gi &&
                    receipts[i].hpBefore > 0 && receipts[i].hpAfter == 0)
                    dm1fd_emerald_armour_lethal_melee_seen = 1;
            }
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    }
    return !group->health[0] && locate_group(s, gi, NULL, NULL, NULL) != map;
}
static int dm1fd_kill_group_with_native_melee(M11_GameViewState *s,
                                             unsigned char *fb, int map, int gi)
{
    return dm1fd_kill_group_with_native_melee_mode(s, fb, map, gi, 1);
}
/* One genuine Katana menu action, with no post-strike idle loop. MENU.C
 * F0402:1031-1041 requires an unblocked front cell; F0407:1620-1624 owns
 * the action's actual cooldown/stamina. Damage is observed, never supplied. */
static int dm1fd_normal_katana_once(M11_GameViewState *s,unsigned char *fb,int gi,
                                  int *rockpileDeaths)
{
    int x,y,w,h,row=-1,best=-1;
    unsigned char actions[3];
    const struct ChampionState_Compat *actor=&s->world.party.champions[1];
    /* ReDMCSB MENU.C F0407:1623-1624 pays the action's actual stamina cost;
     * it does not impose a one-eighth-max admission threshold. */
    if(s->actionDisabledTicks[1]||!actor->hp.current||
       (actor->inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fffu)!=0x1406u||
       ((actor->cell+4-actor->direction)&3)>=2)return 0;
    if(!M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)||
       !dm1heal_click(s,fb,x+w/2,y+h/2)||
       !M11_GameView_GetActingActionIndices(s,actions))return 0;
    for(int i=0;i<3;i++)if(dm1_v1_action_is_melee_contact_f0407_pc34(actions[i])) {
        int ticks=dm1_v1_graphic560_action_disabled_ticks_get_pc34(actions[i]);
        int damage=dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i]);
        int score=ticks>=0?damage*100/(ticks+1):-1;
        /* Prefer the genuinely exposed Katana MELEE action whose damage
         * was observed on this Skeleton; fallback rows still come from
         * the real skill-gated menu and source timing/damage tables. */
        if(actions[i]==DM1_ACTION_MELEE&&ticks>=0)score+=10000;
        if(score>best){best=score;row=i;}
    }
    if(row<0||!M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h))return 0;
    int rockpile=s->world.things->groups[gi].creatureType==CREATURE_TYPE_ROCKPILE;
    int beforeCount=s->world.things->groups[gi].count+1,gx=-1,gy=-1;
    int groupCountBefore=s->world.things->groupCount;
    unsigned short otherHealth[1024][4];unsigned char otherCount[1024],otherType[1024];
    if(rockpile) {
        if(!rockpileDeaths||s->world.things->groupCount>1024||
           s->world.things->junkCount>1024||locate_group(s,gi,&gx,&gy,NULL)!=3)return 0;
        for(int group=0;group<s->world.things->groupCount;group++) {
            memcpy(otherHealth[group],s->world.things->groups[group].health,sizeof(otherHealth[group]));
            otherCount[group]=s->world.things->groups[group].count;
            otherType[group]=s->world.things->groups[group].creatureType;
        }
        memset(dm1m3_unused_junk,0,sizeof(dm1m3_unused_junk));
        for(int i=0;i<s->world.things->junkCount-3;i++)
            dm1m3_unused_junk[i]=s->world.things->junks[i].next==THING_NONE&&
                dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4)==THING_NONE;
    }
    uint64_t cursor=s->world.dm1RuntimeEventSequence,dropped=0;
    if(!dm1heal_click(s,fb,x+w/2,y+h/2))return 0;
    DM1RuntimeEventReceipt_Compat receipts[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
    size_t count=DM1_RuntimeEventReceiptsSince_Compat(&s->world,&cursor,receipts,
        DM1_RUNTIME_EVENT_RECEIPT_CAPACITY,&dropped);
    int observed=0,lethal=0;
    for(size_t i=0;i<count;i++)if(receipts[i].kind==DM1_RUNTIME_EVENT_PLAYER_ATTACK&&
        receipts[i].championIndex==1&&receipts[i].groupIndex==gi) {
        observed++;
        lethal+=receipts[i].hpBefore>0&&receipts[i].hpAfter<=0;
        fprintf(stderr,"NORMAL_KITE Katana group%d action%d damage%d HP%d->%d outcome%d cooldown%u GT%u\n",
            gi,actions[row],receipts[i].damage,receipts[i].hpBefore,receipts[i].hpAfter,
            receipts[i].outcome,s->actionDisabledTicks[1],s->world.gameTick);
    }
    if(dropped||observed!=1||!dm1wt_poison(s))return 0;
    if(rockpile) {
        int afterCount=s->world.things->groups[gi].health[0]?
            s->world.things->groups[gi].count+1:0;
        if(afterCount>beforeCount)return 0;
        if(afterCount<beforeCount) {
            if(beforeCount-afterCount!=1||lethal!=1||
               s->world.things->groupCount!=groupCountBefore)return 0;
            /* A second group's simultaneous death would make the free-JUNK
             * census ambiguous. Preserve that unresolved case as failure. */
            for(int group=0;group<s->world.things->groupCount;group++)if(group!=gi&&
                (otherType[group]!=s->world.things->groups[group].creatureType||
                 otherCount[group]!=s->world.things->groups[group].count||
                 memcmp(otherHealth[group],s->world.things->groups[group].health,sizeof(otherHealth[group]))))return 0;
            if(!dm1m3_boulders(s,gi,gx,gy))return 0;
            ++*rockpileDeaths;
        }else if(lethal)return 0;
    }
    return 1;
}
/* Play without help: while the weapon recovers, step out of reach of a slow
 * creature instead of trading blows with it. Ordinary movement only. */
static int dm1fd_wait_out_of_reach(M11_GameViewState *s, int map, int gi)
{
    static const int moves[4] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD, MOVE_LEFT};
    static const M12_MenuInput inputs[4] = {M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT};
    const struct DungeonMapDesc_Compat *desc = &s->world.dungeon->maps[map];
    int gx = -1, gy = -1, chosen = -1, best = -1;
    if (!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") ||
        locate_group(s, gi, &gx, &gy, NULL) != map ||
        abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) > 1 ||
        s->dm1V1MovementPipeline.disabledMovementTicks ||
        s->dm1V1MovementPipeline.projectileDisabledMovementTicks)
        return dm1fd_test_refill_idle_tick(s);
    for (int action = 0; action < 4; ++action) {
        struct PartyState_Compat predicted = s->world.party;
        struct MovementResult_Compat edge;
        int nearest = 99, exits = 0, x, y;
        if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &predicted,
                moves[action], &edge) || edge.resultCode != MOVE_OK ||
            edge.newMapIndex != map) continue;
        x = edge.newMapX; y = edge.newMapY;
        if (dm1m4_group(s, map, x, y) >= 0 ||
            (s->world.dungeon->tiles[map].squareData[x * desc->height + y] >> 5) !=
                DUNGEON_ELEMENT_CORRIDOR) continue;
        for (int other = 0; other < s->world.things->groupCount; ++other) {
            int ox, oy;
            if (s->world.things->groups[other].health[0] &&
                locate_group(s, other, &ox, &oy, NULL) == map &&
                abs(ox - x) + abs(oy - y) < nearest)
                nearest = abs(ox - x) + abs(oy - y);
        }
        if (nearest < 2) continue;
        for (int e = 0; e < 4; ++e) {
            const int xx = x + (e == 1) - (e == 3), yy = y + (e == 2) - (e == 0);
            exits += xx >= 0 && yy >= 0 && xx < desc->width && yy < desc->height &&
                (s->world.dungeon->tiles[map].squareData[xx * desc->height + yy] >> 5) ==
                    DUNGEON_ELEMENT_CORRIDOR;
        }
        if (exits > best) { best = exits; chosen = action; }
    }
    return chosen < 0 ? dm1fd_test_refill_idle_tick(s)
                      : dm1fd_input_with_test_refill(s, inputs[chosen]);
}
/* Observed map3 Rockpile strike/retreat policy under either resource mode.
 * MENU.C F0412:1822,2039 disables the chosen
 * champion, not the whole party; movement still obeys its own real gates.
 * One actual strike returns immediately to ordinary movement, never a
 * 42-tick adjacent cooldown wait. This controller supplies no combat outcome. */
static int dm1fd_map3_rockpile_kite(M11_GameViewState *s,
                                    unsigned char *fb, int map, int gi,int goalX,int goalY,
                                    int *rockpileDeaths)
{
    static const int moves[4] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD, MOVE_LEFT};
    static const M12_MenuInput inputs[4] = {M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT};
    const struct DungeonMapDesc_Compat *desc = &s->world.dungeon->maps[map];
    int retreat = 0, lastCaster = -1,heals=0;
    const int normalResourceMap3=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")!=NULL;
    unsigned short visits[32][32]={{0}};
    int ruster=s->world.things->groups[gi].creatureType==CREATURE_TYPE_RUSTER;
    int rockpile=map==3&&s->world.things->groups[gi].creatureType==CREATURE_TYPE_ROCKPILE;
    if(rockpileDeaths)*rockpileDeaths=0;
    if (!rockpile) return 0;
    if (!dm1wt_front_formation(s, fb)) { fprintf(stderr,"NORMAL_KITE fail formation group%d pose%d,%d GT%u\n",gi,s->world.party.mapX,s->world.party.mapY,s->world.gameTick); return 0; }
    if(desc->width>32||desc->height>32)return 0;
    for (int decision = 0; decision < 768; ++decision) {
        int gx = -1, gy = -1, caster = -1;
        if (!dm1wt_poison(s) || s->world.party.mapIndex != map) { fprintf(stderr,"NORMAL_KITE fail party/poison decision%d group%d pose%d,%d GT%u\n",decision,gi,s->world.party.mapX,s->world.party.mapY,s->world.gameTick); return 0; }
        if (!s->world.things->groups[gi].health[0])
            return locate_group(s, gi, NULL, NULL, NULL) != map;
        if (locate_group(s, gi, &gx, &gy, NULL) != map) { fprintf(stderr,"NORMAL_KITE fail locate decision%d group%d pose%d,%d GT%u\n",decision,gi,s->world.party.mapX,s->world.party.mapY,s->world.gameTick); return 0; }
        /* Success is a genuine open onward path, not compulsory monster
         * death. The caller follows it with ordinary one-edge movement. */
        /* Static terrain reachability can cross the live Rockpile that the
         * caller itself treats as an occupied C04. Report a living bypass
         * only when ordinary source movement says this exact waypoint is
         * currently reachable. */
        if(dm1fd_plan_square(s,map,goalX,goalY,NULL,0) &&
           (map!=3 || dm1m3_walk_one(s,goalX,goalY,s->world.party.direction,0))) {
            fprintf(stderr,"NORMAL_KITE live route opens goal%d,%d group%d stillHP%u GT%u\n",
                goalX,goalY,gi,s->world.things->groups[gi].health[0],s->world.gameTick);
            return 1;
        }
        /* Source projectile/movement locks are unavoidable; champion
         * action cooldowns do not enter this wait condition. */
        if (s->dm1V1MovementPipeline.disabledMovementTicks ||
            s->dm1V1MovementPipeline.projectileDisabledMovementTicks) {
            if (!dm1fd_test_refill_idle_tick(s)) { fprintf(stderr,"NORMAL_KITE fail idle-gate decision%d group%d pose%d,%d gate%u/%u GT%u\n",decision,gi,s->world.party.mapX,s->world.party.mapY,s->dm1V1MovementPipeline.disabledMovementTicks,s->dm1V1MovementPipeline.projectileDisabledMovementTicks,s->world.gameTick); return 0; }
            continue;
        }
        for (int offset = 1; offset <= 3; ++offset) {
            int hero = (lastCaster + offset + 3) % 3;
            const struct ChampionState_Compat *c = &s->world.party.champions[hero];
            /* Keep one real Lo Vi's mana on the priest when possible. */
            if (hero!=1&&M11_GameView_GetSkillLevel(s,hero,DM1_SKILL_FIRE)>=4&&
                c->present && c->hp.current && !s->actionDisabledTicks[hero] &&
                c->mana.current >= (hero == 1 ? 17u : 13u)) {
                caster = hero;
                break;
            }
        }
        /* The existing real map8 poison probe scales impact1 to zero
         * against Defense100. Preserve scarce casting resources here;
         * the Ruster policy uses Katana contact and a genuine route escape. */
        /* Rockpile deaths below require this Katana's actual lethal receipt
         * and the matching free-JUNK census. Do not mix in spell deaths. */
        if(ruster||rockpile)caster=-1;
        int px = s->world.party.mapX, py = s->world.party.mapY;
        int distance = abs(gx - px) + abs(gy - py);
        if (!distance) return 0;
        int meleeReady=!s->actionDisabledTicks[1]&&
            (s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fffu)==0x1406u&&
            s->world.party.champions[1].stamina.current>=s->world.party.champions[1].stamina.maximum/8;
        if(!retreat&&distance==1&&meleeReady) {
            int face=gx>px?1:gx<px?3:gy>py?2:0;
            if(s->world.party.direction!=face) {
                if(!dm1fd_face_with_test_refill(s,face)||!dm1wt_front_formation(s,fb))return 0;
                continue;
            }
            if(!dm1fd_normal_katana_once(s,fb,gi,rockpileDeaths))return 0;
            retreat=1;
            continue;
        }
        /* The existing paid Vi helper includes source cooldown time. Only
         * use it with a genuinely observed large separation from EVERY
         * live group, never while a front hero is being face-tanked. */
        if(heals<2&&s->world.party.champions[2].hp.current*2u<
            s->world.party.champions[2].hp.maximum&&
            s->world.party.champions[1].mana.current>=4&&!s->actionDisabledTicks[1]) {
            int nearest=distance;
            for(int other=0;other<s->world.things->groupCount;other++) {
                int ox,oy;
                if(s->world.things->groups[other].health[0]&&locate_group(s,other,&ox,&oy,NULL)==map) {
                    int gap=abs(ox-px)+abs(oy-py);if(gap<nearest)nearest=gap;
                }
            }
            if(nearest>=8) {
                if(!dm1heal_vi_resource_loop_for_recipient(s,fb,0,2)||!dm1wt_poison(s))return 0;
                heals++;
                continue;
            }
        }
        int aligned = gx == px || gy == py;
        int clear = aligned;
        int dx = (gx > px) - (gx < px), dy = (gy > py) - (gy < py);
        if (aligned) for (int x = px + dx, y = py + dy; x != gx || y != gy; x += dx, y += dy) {
            unsigned square = s->world.dungeon->tiles[map].squareData[x * desc->height + y];
            int element = square >> 5;
            if ((element != DUNGEON_ELEMENT_CORRIDOR &&
                 !(element == DUNGEON_ELEMENT_DOOR && (square & 7u) == 0)) ||
                dm1m4_group(s, map, x, y) >= 0) { clear = 0; break; }
        }
        if (!retreat && !meleeReady && caster >= 0 && distance==2 && clear) {
            /* Unreachable for the admitted Rockpile: caster was reset to -1.
             * The unverified normal Skeleton/Ruster spell tactic stays private. */
        }
        int chosen = -1, best = -100000, bestRange = distance;
        for (int action = 0; action < 4; ++action) {
            struct PartyState_Compat predicted = s->world.party;
            struct MovementResult_Compat edge;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &predicted,
                    moves[action], &edge) || edge.resultCode != MOVE_OK ||
                edge.newMapIndex != map) continue;
            int x = edge.newMapX, y = edge.newMapY;
            if (x < 0 || y < 0 || x >= desc->width || y >= desc->height ||
                dm1m4_group(s, map, x, y) >= 0) continue;
            unsigned square = s->world.dungeon->tiles[map].squareData[x * desc->height + y];
            int element = square >> 5;
            /* No speculative pit, TP, stairs or fake-wall transport. */
            if (element != DUNGEON_ELEMENT_CORRIDOR &&
                !(element == DUNGEON_ELEMENT_DOOR && (square & 7u) == 0)) continue;
            int range = abs(gx - x) + abs(gy - y), nearest = range,otherNearest=999;
            for (int other = 0; other < s->world.things->groupCount; ++other) {
                int ox, oy;
                if (other != gi && s->world.things->groups[other].health[0] &&
                    locate_group(s, other, &ox, &oy, NULL) == map) {
                    int gap = abs(ox - x) + abs(oy - y);
                    if (gap < nearest) nearest = gap;
                    if (gap < otherNearest) otherNearest = gap;
                }
            }
            int approach=!retreat&&meleeReady;
            if(otherNearest<2)continue;
            if (nearest < 2&&!(approach&&range==1&&nearest==1)) continue;
            /* Prefer a local strike/retreat rhythm and onward progress.
             * The normal-resource map3 route needs a stronger approach bias
             * to open a live path past Rockpile29 before its food runs out. */
            int desired=approach?1:2;
            int score=-abs(range-desired)*(normalResourceMap3&&approach?80:24)-
                (abs(goalX-x)+abs(goalY-y))*2-
                (visits[x][y]>12?12:visits[x][y])*(normalResourceMap3?2:8);
            int exits=0;
            static const int ex[4]={0,1,0,-1},ey[4]={-1,0,1,0};
            for(int e=0;e<4;e++) {
                int xx=x+ex[e],yy=y+ey[e];
                if(xx>=0&&yy>=0&&xx<desc->width&&yy<desc->height&&
                   (s->world.dungeon->tiles[map].squareData[xx*desc->height+yy]>>5)==DUNGEON_ELEMENT_CORRIDOR&&
                   dm1m4_group(s,map,xx,yy)<0)exits++;
            }
            if(exits<2)score-=32;
            if (retreat || distance < 2) {
                if (range > distance) score += 80;
                else if (range < distance) score -= 80;
            }
            if (score > best) { best = score; chosen = action; bestRange = range; }
        }
        /* At safe range, wait one actual phase for mana/another caster or
         * let the chaser expose a new shot. Never sleep in this live fight. */
        if (chosen < 0 || (!retreat && !meleeReady && distance>=2&&distance<=3)) {
            if (!dm1fd_test_refill_idle_tick(s)) { fprintf(stderr,"NORMAL_KITE fail combat-idle decision%d group%d pose%d,%d range%d nearest%d GT%u\n",decision,gi,s->world.party.mapX,s->world.party.mapY,distance,dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY),s->world.gameTick); return 0; }
            continue;
        }
        if (!dm1fd_input_with_test_refill(s, inputs[chosen]) ||
            s->world.party.mapIndex != map ||
            (s->world.party.mapX == px && s->world.party.mapY == py)) { fprintf(stderr,"NORMAL_KITE fail move decision%d group%d action%d pose%d,%d->%d,%d GT%u\n",decision,gi,chosen,px,py,s->world.party.mapX,s->world.party.mapY,s->world.gameTick); return 0; }
        fprintf(stderr, "NORMAL_KITE move group%d %d,%d->%d,%d range%d->%d GT%u\n",
            gi, px, py, s->world.party.mapX, s->world.party.mapY,
            distance, bestRange, s->world.gameTick);
        if(visits[s->world.party.mapX][s->world.party.mapY]<65535)
            visits[s->world.party.mapX][s->world.party.mapY]++;
        retreat = 0;
    }
    fprintf(stderr, "NORMAL_KITE bounded stop group%d HP%u GT%u mana%u/%u/%u\n",
        gi, s->world.things->groups[gi].health[0], s->world.gameTick,
        s->world.party.champions[0].mana.current, s->world.party.champions[1].mana.current,
        s->world.party.champions[2].mana.current);
    return 0;
}
/* Play without help: WUUF brews Vi in the one empty flask and the worst hurt
 * drinks it, as long as WUUF's mana lasts. Every step is an ordinary click. */
static void dm1fd_heal_hurt(M11_GameViewState *s, unsigned char *fb)
{
    for (int dose = 0; dose < 8; ++dose) {
        int hurt = -1, flask = 0;
        const int type = s->world.things->potions[21].type;
        unsigned before;
        for (int c = 0; c < 3; ++c) {
            const struct ChampionState_Compat *hero = &s->world.party.champions[c];
            if (!hero->hp.current) return;
            if (hero->hp.current * 5 < hero->hp.maximum * 3 &&
                (hurt < 0 || hero->hp.current * s->world.party.champions[hurt].hp.maximum <
                 s->world.party.champions[hurt].hp.current * hero->hp.maximum)) hurt = c;
        }
        for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
            const unsigned short t = s->world.party.champions[2].inventory[i];
            flask |= t != THING_NONE && (t & 0x3fffu) == 0x2015u;
        }
        if (hurt < 0 || !flask || s->leaderHandObjectPresent) return;
        /* On the last levels WUUF brews on while nothing is near. */
        for (int wait = 0; s->actionDisabledTicks[2]; ++wait)
            if (wait >= 64 || s->world.party.mapIndex < 11 ||
                s->world.party.champions[2].mana.current < 4 ||
                dm1m4_nearest_group(s, s->world.party.mapIndex,
                    s->world.party.mapX, s->world.party.mapY) < 3 ||
                !dm1fd_test_refill_idle_tick(s)) return;
        if (type == 20 && s->world.party.champions[2].mana.current >= 4 &&
            !dm1prisoner_prepare_potion(s, fb, 1)) return;
        if (s->world.things->potions[21].type != 14) return;
        before = s->world.party.champions[hurt].hp.current;
        if (!dm1cavern_drink_ready_vi(s, fb, hurt)) return;
        fprintf(stderr, "Vi for hero%d HP%u->%u mana%u T%u\n", hurt, before,
                s->world.party.champions[hurt].hp.current,
                s->world.party.champions[2].mana.current, s->world.gameTick);
    }
}
static int dm1fd_weary(const M11_GameViewState *s)
{
    for (int c = 0; c < s->world.party.championCount; ++c) {
        const struct ChampionState_Compat *hero = &s->world.party.champions[c];
        if (hero->present && hero->hp.current &&
            (hero->hp.current * 2 < hero->hp.maximum ||
             hero->stamina.current * 3 < hero->stamina.maximum)) return 1;
    }
    return 0;
}
static int dm1fd_wants_mana;
/* Play without help: creatures do not use stairs, so a hurt party that is
 * hunted takes the nearest staircase, sleeps on the other side and returns,
 * as players do. Every step is an ordinary key. */
static void dm1fd_rest_over_stairs(M11_GameViewState *s, int map)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    static uint32_t notBefore;
    const struct DungeonMapDesc_Compat *desc = &s->world.dungeon->maps[map];
    int bestX = -1, bestY = -1, bestD = 0, best = 40, other;
    const int px = s->world.party.mapX, py = s->world.party.mapY;
    uint32_t start = s->world.gameTick;
    if (!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") || map < 8 ||
        s->world.party.mapIndex != map || start < notBefore ||
        !(dm1fd_weary(s) || dm1fd_wants_mana) ||
        dm1m4_nearest_group(s, map, px, py) >= 4) return;
    for (int x = 0; x < desc->width; ++x)
        for (int y = 0; y < desc->height; ++y) {
            const unsigned char tile = s->world.dungeon->tiles[map].squareData[
                x * desc->height + y];
            if ((tile >> 5) != DUNGEON_ELEMENT_STAIRS) continue;
            /* On Level 12 the western pits open again behind the party. */
            if (map == 11 && px < 13 && x >= 13) continue;
            for (int d = 0; d < 4; ++d) {
                const int nx = x - dx[d], ny = y - dy[d];
                const int away = abs(nx - px) + abs(ny - py);
                if (nx < 0 || ny < 0 || nx >= desc->width || ny >= desc->height ||
                    away >= best ||
                    /* A staircase entered from its side lets the party out
                     * elsewhere (F0155), perhaps with no way back. */
                    F0155_DUNGEON_GetStairsExitDirection(
                        s->world.dungeon->tiles[map].squareData, desc->width,
                        desc->height, x, y) != (d + 2) % 4 ||
                    !dm1fd_plan_square(s, map, nx, ny, NULL, 0)) continue;
                best = away; bestX = nx; bestY = ny; bestD = d;
            }
        }
    notBefore = start + 60;
    if (bestX < 0) return;
    if (!dm1fd_evade(s, map, bestX, bestY, 2) ||
        !dm1fd_face_with_test_refill(s, bestD)) {
        fprintf(stderr, "STAIRS rest not reached from %d,%d T%u->%u\n", px, py,
                start, s->world.gameTick);
        return;
    }
    for (int n = 0; n < 40 && s->world.party.mapIndex == map; ++n) {
        if (!dm1cavern_wait_step_gate(s) || !dm1wt_poison(s)) return;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_UP);
    }
    other = s->world.party.mapIndex;
    if (other == map) return;
    const int away = s->world.party.direction;
    const int upX = s->world.party.mapX, upY = s->world.party.mapY;
    for (int n = 0; n < 6 && !dm1_rested(s) && dm1iron_party_alive(s); ++n)
        if (!dm1_rest_while_safe(s, other)) break;
    fprintf(stderr, "STAIRS rest %d:%d,%d over map%d T%u->%u HP%d/%d/%d\n", map,
            px, py, other, start, s->world.gameTick,
            s->world.party.champions[0].hp.current,
            s->world.party.champions[1].hp.current,
            s->world.party.champions[2].hp.current);
    if (getenv("FTRACE"))
        fprintf(stderr, "STAIRS from %d:%d,%d d%d to %d:%d,%d d%d, now %d,%d d%d\n", map,
                bestX, bestY, bestD, other, upX, upY, away, s->world.party.mapX,
                s->world.party.mapY, s->world.party.direction);
    /* The stairs are behind the party, unless a waking fight turned it. */
    if (s->world.party.mapIndex == other)
        (void)dm1fd_face_with_test_refill(s, away);
    for (int n = 0; n < 200 && s->world.party.mapIndex == other; ++n) {
        if (!dm1cavern_wait_step_gate(s) || !dm1wt_poison(s)) return;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_DOWN);
        if (s->world.party.mapIndex == other &&
            !dm1fd_test_refill_idle_tick(s)) return;
    }
}
/* Sleeps over the stairs or, without stairs at hand, as far from the enemy as
 * the party can walk. */
static int dm1fd_sleep_away_from(M11_GameViewState *s, int map, int gi)
{
    const struct DungeonMapDesc_Compat *desc = &s->world.dungeon->maps[map];
    const unsigned mana = s->world.party.champions[0].mana.current;
    int gx, gy, bestX = -1, bestY = -1, best = 5;
    dm1fd_wants_mana = 1;
    dm1fd_rest_over_stairs(s, map);
    dm1fd_wants_mana = 0;
    if (s->world.party.mapIndex != map || !dm1iron_party_alive(s)) return 0;
    if (s->world.party.champions[0].mana.current > mana ||
        locate_group(s, gi, &gx, &gy, NULL) != map) return 1;
    for (int x = 0; x < desc->width; ++x)
        for (int y = 0; y < desc->height; ++y) {
            const int away = abs(x - gx) + abs(y - gy);
            if (away > best && away <= 14 && dm1fd_plan_square(s, map, x, y, NULL, 0)) {
                best = away; bestX = x; bestY = y;
            }
        }
    if (bestX >= 0) (void)dm1fd_evade(s, map, bestX, bestY, 2);
    if (s->world.party.mapIndex != map || !dm1iron_party_alive(s)) return 0;
    (void)dm1_rest_while_safe(s, map);
    fprintf(stderr, "AWAY from group%d at %d,%d to %d:%d,%d mana%u->%u T%u\n", gi, gx, gy,
            map, s->world.party.mapX, s->world.party.mapY, mana,
            s->world.party.champions[0].mana.current, s->world.gameTick);
    return dm1iron_party_alive(s);
}
/* The quarry was out of reach: say where it is. Only play without help, whose
 * fights pursue again and again, goes on from there. */
static int dm1fd_reports_hunt(const M11_GameViewState *s, int map, int gi)
{
    int gx = -1, gy = -1;
    const int at = locate_group(s, gi, &gx, &gy, NULL);
    fprintf(stderr, "HUNT group%d at %d:%d,%d from %d:%d,%d\n", gi, at, gx, gy,
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY);
    return dm1fd_fights_alone(map) && at == map;
}
/* Play without help: a blow with IAIDO's weapon, then out of reach until the
 * next one. The party saves each time the enemy has lost a good part. */
static int dm1fd_gave_up(const M11_GameViewState *s, int gi, int where)
{
    int gx = -1, gy = -1;
    const int at = locate_group(s, gi, &gx, &gy, NULL);
    fprintf(stderr, "FIGHT group%d at %d:%d,%d health%u given up at %d T%u map%d %d,%d health%d/%d/%d/%d\n",
            gi, at, gx, gy, (unsigned)s->world.things->groups[gi].health[0], where,
            s->world.gameTick,
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.champions[0].hp.current, s->world.party.champions[1].hp.current,
            s->world.party.champions[2].hp.current, s->world.party.champions[3].hp.current);
    return 0;
}
static int dm1fd_strike_and_step(M11_GameViewState *s, unsigned char *fb,
                                 int map, int gi)
{
    const struct DungeonGroup_Compat *group = &s->world.things->groups[gi];
    int saved = 1 << 20;
    const int armour = map == 11 && (gi == 54 || gi == 20) && group->health[0] &&
        group->creatureType == CREATURE_TYPE_ANIMATED_ARMOUR;
    (void)dm1wt_front_formation(s, fb);
    for (int turn = 0; turn < 3000 && group->health[0]; ++turn) {
        unsigned char actions[3] = {255, 255, 255};
        int gx = -1, gy = -1, x, y, w, h, row = -1, left = 0;
        dm1fd_rest_over_stairs(s, map);
        if (s->world.party.mapIndex != map || !dm1iron_party_alive(s)) return dm1fd_gave_up(s, gi, 1);
        dm1fd_heal_hurt(s, fb);
        if (locate_group(s, gi, &gx, &gy, NULL) != map) return dm1fd_gave_up(s, gi, 8);
        for (int i = 0; i <= group->count && i < 4; ++i) left += group->health[i];
        if (getenv("FTRACE") && turn % 50 == 0) fprintf(stderr, "TURN %d T%u party%d,%d group%d,%d dis%d\n", turn, s->world.gameTick, s->world.party.mapX, s->world.party.mapY, gx, gy, s->actionDisabledTicks[1]);
        int weak = 0, caster = -1, type = group->creatureType;
        for (int c = 0; c < s->world.party.championCount; ++c) {
            const struct ChampionState_Compat *hero = &s->world.party.champions[c];
            if (hero->present && hero->hp.current * 3 < hero->hp.maximum) weak = 1;
        }
        /* A save with somebody almost dead leads nowhere. */
        if (left + 40 <= saved && !weak) {
            saved = left;
            (void)dm1retry_checkpoint(s, "in a fight", 6, 1);
        }
        /* A fireball hurts the whole group; use the mana first. Rusters and
         * other fire-proof creatures are left to the weapon. */
        struct DM1CreatureInfo_Compat info;
        if (F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world, type, &info) &&
            ((info.resistances >> 4) & 15u) < 9u &&
            abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) == 1)
            for (int c = 0; c < s->world.party.championCount && caster < 0; ++c)
                if (s->world.party.champions[c].hp.current &&
                    s->world.party.champions[c].mana.current >= 13 &&
                    !s->actionDisabledTicks[c] &&
                    M11_GameView_GetSkillLevel(s, c, DM1_SKILL_FIRE) >= 4) caster = c;
        if (caster >= 0) {
            (void)dm1fd_face_with_test_refill(s, gx > s->world.party.mapX ? 1 :
                gx < s->world.party.mapX ? 3 : gy > s->world.party.mapY ? 2 : 0);
            if (!dm1stairs_fireball(s, fb, caster)) return dm1fd_gave_up(s, gi, 2);
            for (int t = 0; t < 3; ++t)
                if (!dm1wt_poison(s)) return dm1fd_gave_up(s, gi, 3);
            int after = 0;
            for (int i = 0; i <= group->count && i < 4; ++i) after += group->health[i];
            fprintf(stderr, "Fireball by hero%d at group%d health %d->%d\n",
                    caster, gi, left, after);
            continue;
        }
        if (s->actionDisabledTicks[1]) {
            /* Out of reach already, the wait takes no time by itself. */
            const uint32_t now = s->world.gameTick;
            if (!dm1fd_wait_out_of_reach(s, map, gi) ||
                (s->world.gameTick == now && !dm1fd_test_refill_idle_tick(s)))
                return dm1fd_gave_up(s, gi, 4);
            continue;
        }
        if (abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1) {
            (void)dm1fd_pursue_group_with_test_refill(s, map, gi);
            if (!dm1fd_test_refill_idle_tick(s)) return dm1fd_gave_up(s, gi, 5);
            if (locate_group(s, gi, &gx, &gy, NULL) != map ||
                abs(gx - s->world.party.mapX) + abs(gy - s->world.party.mapY) != 1)
                continue;
        }
        (void)dm1fd_face_with_test_refill(s, gx > s->world.party.mapX ? 1 :
            gx < s->world.party.mapX ? 3 : gy > s->world.party.mapY ? 2 : 0);
        M11_GameView_Draw(s, fb, 320, 200);
        if (M11_GameView_GetV1ActionIconCellZone(1, &x, &y, &w, &h) &&
            dm1heal_click(s, fb, x + w / 2, y + h / 2) &&
            M11_GameView_GetActingActionIndices(s, actions)) {
            int best = -1;
            for (int i = 0; i < 3; ++i) {
                int score;
                if (!dm1_v1_action_is_melee_contact_f0407_pc34(actions[i])) continue;
                score = actions[i] == DM1_ACTION_MELEE ? 1000 :
                    dm1_v1_graphic560_action_damage_factor_get_pc34(actions[i]);
                if (score > best) { best = score; row = i; }
            }
        }
        if (row < 0 || !M11_GameView_GetV1ActionMenuRowZone(row, &x, &y, &w, &h) ||
            !dm1heal_click(s, fb, x + w / 2, y + h / 2)) {
            if (!dm1fd_test_refill_idle_tick(s)) return dm1fd_gave_up(s, gi, 6);
            continue;
        }
        if (!dm1wt_poison(s)) return dm1fd_gave_up(s, gi, 7);
    }
    if (armour && !group->health[0]) {
        /* The Armour fell in this fight, to the party's own blows or spells. */
        if (gi == 54) dm1fd_topaz_armour_lethal_melee_seen = 1;
        else dm1fd_emerald_armour_lethal_melee_seen = 1;
    }
    return !group->health[0] || dm1fd_gave_up(s, gi, 99);
}
static int dm1fd_walk_with_native_route_combat_impl(M11_GameViewState *s,
                                               unsigned char *fb, int map,
                                               int x, int y)
{
    int unchangedFights = 0, chaosWaits = 0;
    int continuousCampaign = (map >= 9 &&
        (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") != NULL ||
         getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB") != NULL ||
         getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") != NULL)) ||
        (map >= 6 && dm1fd_tomb_return_hunt);
    for (int attempt = 0; attempt < (continuousCampaign ? 1024 : 64); ++attempt) {
        if (dm1fd_walk_to_square_with_test_refill(s, map, x, y)) return 1;
        int blocker = -1;
        if (continuousCampaign) {
            /* Follow one actual terrain-path edge, then replan against the
             * live world. Chasing a distant Giggler can lead past a different
             * blocker; the next physical edge identifies whom to fight. */
            static const int moves[6] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT};
            static const M12_MenuInput inputs[6] = {M12_MENU_INPUT_UP,
                M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_DOWN,
                M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
                M12_MENU_INPUT_TURN_LEFT};
            int action = -1;
            struct PartyState_Compat predicted = s->world.party;
            struct MovementResult_Compat edge;
            int planned;
            if (map == 8 && getenv("FIRESTAFF_TEST_DM1_LEVEL9_AVOID_GEM_PIT_SENSOR")) {
                /* Match the ordinary route planner's read-only avoidance;
                 * restore the real square before any native input/tick. */
                unsigned char *sensorSquare = &s->world.dungeon->tiles[8].squareData[
                    10 * s->world.dungeon->maps[8].height + 8];
                unsigned char savedSquare = *sensorSquare;
                *sensorSquare = (unsigned char)((savedSquare & 7u) |
                    (DUNGEON_ELEMENT_WALL << 5));
                planned = dm1fd_plan_square(s, map, x, y, &action, 1);
                *sensorSquare = savedSquare;
            } else {
                planned = dm1fd_plan_square(s, map, x, y, &action, 1);
            }
            if (!planned || action < 0 || action >= 6 ||
                !F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &predicted, moves[action], &edge) ||
                edge.newMapIndex != map) return 0;
            int nextX = edge.newMapX, nextY = edge.newMapY;
            if (action < 4) {
                predicted.mapIndex = map;
                predicted.mapX = nextX;
                predicted.mapY = nextY;
                predicted.direction = edge.newDirection;
                struct PostMoveResolution_Compat post;
                if (!F0704_MOVEMENT_ResolvePostMoveEnvironment_Compat(s->world.dungeon,
                        s->world.things, &predicted, s->world.gameTick, &post) ||
                    post.finalMapIndex != map) return 0;
                nextX = post.finalMapX;
                nextY = post.finalMapY;
                blocker = dm1m4_group(s, map, nextX, nextY);
            }
            if (blocker < 0) {
                if (!dm1fd_input_with_test_refill(s, inputs[action]) ||
                    s->world.party.mapIndex != map) return 0;
                unchangedFights = 0;
                continue;
            }
            fprintf(stderr, "DM1_NATIVE_ROUTE_EDGE goal%d:%d,%d party%d,%d blocker%d at%d,%d\n",
                map, x, y, s->world.party.mapX, s->world.party.mapY, blocker, nextX, nextY);
        } else {
            blocker = dm1fd_report_square_route_blockers(s, map, x, y);
        }
        if (blocker < 0) return 0;
        if (dm1fd_tomb_return_hunt &&
            s->world.things->groups[blocker].creatureType == CREATURE_TYPE_LORD_CHAOS) {
            /* PROJEXPL.C F0225 owns the intended Chaos resolution. Do not
             * substitute an ordinary route fight before the Firestaff visit. */
            fprintf(stderr, "TOMB_RETURN Chaos blocks route to%d,%d; native wait%d\n", x, y, chaosWaits);
            if (++chaosWaits > 8) return 0;
            for (int wait = 0; wait < 16; ++wait)
                if (!dm1fd_test_refill_idle_tick(s)) return 0;
            continue;
        }
        if (!dm1fd_pursue_group_with_test_refill(s, map, blocker)) {
            for (int wait = 0; wait < 16; ++wait)
                if (!dm1fd_test_refill_idle_tick(s)) return 0;
            continue;
        }
        int beforeX = s->world.party.mapX, beforeY = s->world.party.mapY;
        unsigned beforeHealth = s->world.things->groups[blocker].health[0];
        unsigned beforeCount = s->world.things->groups[blocker].count;
        int type = s->world.things->groups[blocker].creatureType;
        int tombNonmaterial = 0, tombFireImmune = 0;
        if (dm1fd_tomb_return_hunt || getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
            struct DM1CreatureInfo_Compat info;
            if (!F0890d_ORCH_GetCreatureInfoForWorld_Compat(&s->world, type, &info)) return 0;
            /* DEFS.H M060 is Resistances[7:4], not Properties[15:12].
             * F0217 rejects ordinary projectiles against non-material
             * targets; Ful Ir heals Black Flame instead of clearing it. */
            tombNonmaterial = (info.attributes & 0x0040u) != 0;
            tombFireImmune = ((info.resistances >> 4) & 15u) == 15u;
        }
        int defeated = (type == CREATURE_TYPE_MATERIALIZER ||
                        type == CREATURE_TYPE_WATER_ELEMENTAL || tombNonmaterial) ?
            dm1fd_kill_nonmaterial_with_native_des_ew(s, fb, map, blocker) :
            getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") && map >= 8 ?
                dm1fd_strike_and_step(s, fb, map, blocker) :
            type == CREATURE_TYPE_WIZARD_EYE ?
                dm1fd_kill_group_with_native_spell(s, fb, map, blocker, 1) :
            ((type == CREATURE_TYPE_ANIMATED_ARMOUR &&
              getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) || tombFireImmune) ?
                dm1fd_kill_group_with_native_melee(s, fb, map, blocker) :
                dm1fd_kill_group_with_practiced_fireball(s, fb, map, blocker);
        if (!defeated && (type == CREATURE_TYPE_WIZARD_EYE ||
            (dm1fd_tomb_return_hunt && !tombNonmaterial && !tombFireImmune)))
            defeated = dm1fd_kill_group_with_native_melee(s, fb, map, blocker);
        fprintf(stderr, "DM1_ROUTE_COMBAT goal%d:%d,%d group%d type%d defeated%d\n",
            map, x, y, blocker, type, defeated);
        if (!defeated && beforeX == s->world.party.mapX && beforeY == s->world.party.mapY &&
            beforeHealth == s->world.things->groups[blocker].health[0] &&
            beforeCount == s->world.things->groups[blocker].count) ++unchangedFights;
        else unchangedFights = 0;
        if (((!continuousCampaign ||
              dm1fd_live_route_play() ||
              getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) &&
             unchangedFights >= 3) || !dm1wt_poison(s)) return 0;
    }
    return dm1fd_walk_to_square_with_test_refill(s, map, x, y);
}
/* Play without help: a hungry party fetches food that lies near its way and
 * from where the goal can still be reached. The hungriest champion eats. */
static int dm1fd_food_on_square(const M11_GameViewState *s, int map, int x, int y)
{
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, map, x, y);
    for (int n = 0; t != THING_ENDOFLIST && t != THING_NONE && n < 32;
         ++n, t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t))
        /* Item 123 is kept: it holds down a pressure plate later. */
        if (THING_GET_TYPE(t) == THING_TYPE_JUNK && THING_GET_INDEX(t) != 123 &&
            s->world.things->junks[THING_GET_INDEX(t)].type >= 29 &&
            s->world.things->junks[THING_GET_INDEX(t)].type <= 36) return 1;
    return 0;
}
/* The food the party carries, and room for more in a backpack. */
static unsigned short dm1fd_carried_food(const M11_GameViewState *s, int *count, int *room)
{
    unsigned short food = THING_NONE;
    *count = *room = 0;
    for (int c = 0; c < 3; ++c)
        for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
            const unsigned short t = s->world.party.champions[c].inventory[i];
            if (t == THING_NONE) {
                *room += i >= CHAMPION_SLOT_BACKPACK_1 && i <= CHAMPION_SLOT_BACKPACK_17 &&
                    i != CHAMPION_SLOT_HAND_LEFT && i != CHAMPION_SLOT_HAND_RIGHT;
            } else if (THING_GET_TYPE(t) == THING_TYPE_JUNK && THING_GET_INDEX(t) != 123 &&
                       s->world.things->junks[THING_GET_INDEX(t)].type >= 29 &&
                       s->world.things->junks[THING_GET_INDEX(t)].type <= 36) {
                food = t;
                ++*count;
            }
        }
    return food;
}
static int dm1fd_fetch_food(M11_GameViewState *s, unsigned char *fb, int map,
                            int goalX, int goalY)
{
    const struct DungeonMapDesc_Compat *desc = &s->world.dungeon->maps[map];
    static int fetching; /* The walk below asks for food again. */
    if (fetching) return 1;
    for (int trip = 0; trip < 4; ++trip) {
        const int startX = s->world.party.mapX, startY = s->world.party.mapY;
        int bestX = -1, bestY = -1, arrived;
        int best, carried, room, hungry = s->world.party.champions[dm1_hungriest(s, 0)].food;
        const unsigned short ration = dm1fd_carried_food(s, &carried, &room);
        if (s->world.party.mapIndex != map ||
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE) return 1;
        if (hungry < 400 && ration != THING_NONE) {
            if (!dm1gem_retrieve(s, fb, ration) ||
                !dm1west_eat_cursor(s, fb, DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
                                    dm1_hungriest(s, 0))) return 0;
            fprintf(stderr, "RATION eaten, %d left T%u\n", carried - 1, s->world.gameTick);
            --trip;
            continue;
        }
        /* A fed party still stocks up for the levels where food is scarce. */
        if (hungry >= 400 && (carried >= 8 || room < 2)) return 1;
        best = hungry < 0 ? 40 : hungry < 400 ? 20 : 12;
        for (int x = 0; x < desc->width; ++x)
            for (int y = 0; y < desc->height; ++y) {
                const int away = abs(x - startX) + abs(y - startY);
                int back;
                if (away >= best || !dm1fd_food_on_square(s, map, x, y) ||
                    dm1m4_group(s, map, x, y) >= 0 ||
                    (away && !dm1fd_plan_square(s, map, x, y, NULL, 0))) continue;
                s->world.party.mapX = x; s->world.party.mapY = y;
                back = (x == goalX && y == goalY) ||
                    dm1fd_plan_square(s, map, goalX, goalY, NULL, 1);
                s->world.party.mapX = startX; s->world.party.mapY = startY;
                if (back) { best = away; bestX = x; bestY = y; }
            }
        if (bestX < 0) return 1;
        fprintf(stderr, "FOOD trip %d,%d -> %d,%d carried%d T%u food%d/%d/%d\n", startX, startY,
                bestX, bestY, carried, s->world.gameTick, s->world.party.champions[0].food,
                s->world.party.champions[1].food, s->world.party.champions[2].food);
        fetching = 1;
        arrived = dm1fd_walk_to_square_with_test_refill(s, map, bestX, bestY);
        fetching = 0;
        if (!arrived) return 1;
        for (int pick = 0; pick < 16 && dm1fd_food_on_square(s, map, bestX, bestY); ++pick) {
            unsigned short t;
            if (M11_GameView_HandleInput(s, M12_MENU_INPUT_PICKUP_ITEM) ==
                    M11_GAME_INPUT_IGNORED) break;
            t = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
            if (t == THING_NONE) break;
            if (THING_GET_TYPE(t) == THING_TYPE_JUNK &&
                dm1_inventory_food_amount_from_icon_pc34(
                    M11_GameView_GetObjectIconIndexForThing(s, t)) > 0) {
                if (s->world.party.champions[dm1_hungriest(s, 0)].food >= 400) {
                    if (!dm1gem_store(s, fb)) return 0;
                } else if (!dm1west_eat_cursor(s, fb, t, dm1_hungriest(s, 0))) return 0;
            } else if (!dm1gem_store(s, fb)) return 0;
        }
    }
    return 1;
}
/* Play without help: a thirsty party goes to a fountain on its level, fills
 * the flask it carries and lets everyone drink. */
static int dm1fd_drink_at_fountain(M11_GameViewState *s, unsigned char *fb, int map)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    static int drinking; /* The walk below asks for water again. */
    const struct DungeonMapDesc_Compat *desc = &s->world.dungeon->maps[map];
    int driest = 4096, bestX = -1, bestY = -1, bestD = 0, best, slot = -1, arrived;
    int skinOwner = -1, skinSlot = -1;
    unsigned short flask = THING_NONE, skin = THING_NONE;
    if (drinking || s->world.party.mapIndex != map || !s->ornamentCacheLoaded[map] ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE) return 1;
    for (int c = 0; c < 3; ++c)
        if (s->world.party.champions[c].hp.current &&
            (int16_t)s->world.party.champions[c].water < driest)
            driest = (int16_t)s->world.party.champions[c].water;
    for (int c = 0; c < 3; ++c)
        for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
            const unsigned short t = s->world.party.champions[c].inventory[i];
            if (t != THING_NONE && THING_GET_TYPE(t) == THING_TYPE_JUNK &&
                s->world.things->junks[THING_GET_INDEX(t)].type == 1) {
                skin = t; skinOwner = c; skinSlot = i;
            }
        }
    /* Away from the fountains the waterskin serves whoever is driest. */
    for (int sip = 0; sip < 3 && skinOwner >= 0 && driest < 300 &&
         s->world.things->junks[THING_GET_INDEX(skin)].chargeCount; ++sip) {
        int who = -1;
        for (int c = 0; c < 3; ++c)
            if (s->world.party.champions[c].hp.current && (who < 0 ||
                (int16_t)s->world.party.champions[c].water <
                (int16_t)s->world.party.champions[who].water)) who = c;
        if ((int16_t)s->world.party.champions[who].water >= 300) break;
        if (!dm1heal_open_inventory(s, fb, skinOwner) ||
            !dm1heal_click_slot(s, fb, skinSlot) ||
            !dm1heal_open_inventory(s, fb, who) || !dm1heal_click(s, fb, 64, 54) ||
            !dm1heal_open_inventory(s, fb, skinOwner) ||
            !dm1heal_click_slot(s, fb, skinSlot) ||
            !dm1heal_close_inventory(s, fb, skinOwner)) return 0;
        fprintf(stderr, "SKIN drink hero%d water%d charges%d T%u\n", who,
                (int16_t)s->world.party.champions[who].water,
                s->world.things->junks[THING_GET_INDEX(skin)].chargeCount,
                s->world.gameTick);
    }
    if (driest >= 1400) return 1;
    best = driest < 200 ? 64 : 20;
    for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i) {
        const unsigned short t = s->world.party.champions[2].inventory[i];
        if (t != THING_NONE && THING_GET_TYPE(t) == THING_TYPE_POTION &&
            s->world.things->potions[THING_GET_INDEX(t)].type == 20) { flask = t; slot = i; }
    }
    for (int x = 0; x < desc->width; ++x)
        for (int y = 0; y < desc->height; ++y) {
            unsigned short t;
            if ((s->world.dungeon->tiles[map].squareData[x * desc->height + y] >> 5) !=
                DUNGEON_ELEMENT_WALL) continue;
            t = F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,
                s->world.things, map, x, y);
            for (int n = 0; t != THING_ENDOFLIST && t != THING_NONE && n < 32;
                 ++n, t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t)) {
                int ordinal, side, nx, ny, away;
                if (THING_GET_TYPE(t) != THING_TYPE_SENSOR) continue;
                ordinal = s->world.things->sensors[THING_GET_INDEX(t)].ornamentOrdinal;
                if (ordinal < 1 || ordinal > desc->wallOrnamentCount ||
                    s->wallOrnamentIndices[map][ordinal - 1] != 35) continue;
                side = THING_GET_CELL(t); nx = x + dx[side]; ny = y + dy[side];
                away = abs(nx - s->world.party.mapX) + abs(ny - s->world.party.mapY);
                fprintf(stderr, "FOUNTAIN %d:%d,%d from %d,%d away%d T%u water%d flask%d\n",
                        map, x, y, nx, ny, away, s->world.gameTick, driest, slot);
                if (away >= best || (away && !dm1fd_plan_square(s, map, nx, ny, NULL, 0)))
                    continue;
                best = away; bestX = nx; bestY = ny; bestD = (side + 2) & 3;
            }
        }
    if (bestX < 0 || slot < 0) return 1;
    drinking = 1;
    arrived = dm1fd_walk_to_square_with_test_refill(s, map, bestX, bestY) &&
        dm1fd_face_with_test_refill(s, bestD);
    drinking = 0;
    if (!arrived) return 1;
    for (int c = 0; c < 3; ++c) {
        int x, y, w, h;
        if (!s->world.party.champions[c].hp.current ||
            (int16_t)s->world.party.champions[c].water >= 1700) continue;
        if (!dm1heal_open_inventory(s, fb, 2) || !dm1heal_click_slot(s, fb, slot) ||
            !dm1heal_close_inventory(s, fb, 2) ||
            !M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
            !dm1heal_click(s, fb, x + w / 2, 33 + y + h / 2)) return 0;
        if (s->world.things->potions[THING_GET_INDEX(flask)].type == 15 &&
            (!dm1heal_open_inventory(s, fb, c) || !dm1heal_click(s, fb, 64, 54))) return 0;
        fprintf(stderr, "FOUNTAIN drink hero%d water%d T%u\n", c,
                (int16_t)s->world.party.champions[c].water, s->world.gameTick);
        if (!dm1heal_open_inventory(s, fb, 2) || !dm1heal_click_slot(s, fb, slot) ||
            !dm1heal_close_inventory(s, fb, 2)) return 0;
    }
    if (skinOwner >= 0 && s->world.things->junks[THING_GET_INDEX(skin)].chargeCount < 3) {
        int x, y, w, h;
        if (!dm1heal_open_inventory(s, fb, skinOwner) ||
            !dm1heal_click_slot(s, fb, skinSlot) ||
            !dm1heal_close_inventory(s, fb, skinOwner) ||
            !M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) ||
            !dm1heal_click(s, fb, x + w / 2, 33 + y + h / 2) ||
            !dm1heal_open_inventory(s, fb, skinOwner) ||
            !dm1heal_click_slot(s, fb, skinSlot) ||
            !dm1heal_close_inventory(s, fb, skinOwner)) return 0;
        fprintf(stderr, "FOUNTAIN skin charges%d T%u\n",
                s->world.things->junks[THING_GET_INDEX(skin)].chargeCount, s->world.gameTick);
    }
    return 1;
}
static int dm1fd_walk_with_native_route_combat(M11_GameViewState *s,
    unsigned char *fb, int map, int x, int y)
{
    int previousActive = dm1fd_route_combat_active;
    int previousHunt = dm1fd_tomb_return_hunt;
    if (!previousActive && map >= 8 && getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
        if (!dm1iron_party_alive(s) || !dm1fd_fetch_food(s, fb, map, x, y) ||
            !dm1fd_drink_at_fountain(s, fb, map)) return 0;
        dm1fd_heal_hurt(s, fb);
        dm1fd_rest_over_stairs(s, map);
        if (s->world.party.mapIndex != map) return 0;
        (void)dm1rest_checkpoint(s, "on the way", 3, 7);
    }
    dm1fd_route_combat_active = 1;
    if ((map >= 8 && dm1fd_live_route_play()) ||
        (map >= 9 && (getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE") ||
                      getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB"))))
        dm1fd_tomb_return_hunt = 1;
    int result = dm1fd_walk_with_native_route_combat_impl(s, fb, map, x, y);
    dm1fd_route_combat_active = previousActive;
    dm1fd_tomb_return_hunt = previousHunt;
    return result;
}
/* One ordinary forward step onto a known square. Waits out the movement
 * cooldown, and retries while a passing creature holds the square. */
static int dm1fd_step_forward_when_clear(M11_GameViewState *s,
    int map, int x, int y, int direction)
{
    for (int attempt = 0; attempt < 200; ++attempt) {
        while (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
               s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0)
            if (!dm1fd_test_refill_idle_tick(s)) return 0;
        (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_UP);
        if (s->partyDead || s->world.partyDead) return 0;
        refill_party_for_test(s);
        if (s->world.party.mapIndex == map && s->world.party.mapX == x &&
            s->world.party.mapY == y && s->world.party.direction == direction)
            return 1;
        if (!dm1fd_test_refill_idle_tick(s)) return 0;
    }
    return pose(s, map, x, y, direction);
}
#include "dm1_pc34_late_campaign_route_real.h"
#include "dm1_pc34_tomb_return_real.h"
#include "dm1_pc34_tomb_firestaff_real.h"
#include "dm1_pc34_tomb_winged_key_real.h"
#include "dm1_pc34_winged_to_dragon_real.h"
#include "dm1_pc34_dragon_amalgam_real.h"
#include "dm1_pc34_complete_staff_chaos_return_real.h"
#include "dm1_pc34_chaos_fuse_real.h"
#include "dm1_pc34_arena_skeleton_shortcut_real.h"
#include "dm1_pc34_natural_plate_placement_real.h"
#include "dm1_pc34_gem_return_ra_stair_real.h"
#include "dm1_pc34_nw_fireball_real.h"

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    dm1retry_no_audio_device();
    if (!archive || stat(archive, &st)) {
        puts("SKIP authentic PC34 archive missing");
        return 77;
    }
    const char *firstKeyFlag = getenv("FIRESTAFF_TEST_DM1_NATIVE_FIRST_KEY_ONLY");
    const char *map2Flag = getenv("FIRESTAFF_TEST_DM1_NATIVE_MAP2_ONLY");
    const char *nativeBoot = getenv("FIRESTAFF_TEST_DM1_NATIVE_BOOT");
    const char *normal = getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES");
    const char *nativeAssisted = getenv("FIRESTAFF_TEST_DM1_NATIVE_ASSISTED");
    if (normal && (getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST") ||
                   getenv("FIRESTAFF_TEST_DM1_MANA_ASSIST") ||
                   getenv("FIRESTAFF_TEST_DM1_STAMINA_ASSIST") ||
                   getenv("FIRESTAFF_TEST_DM1_PRISONER_STAMINA_ASSIST"))) {
        fputs("FAIL normal-resource profile cannot enable HP, mana or stamina assistance\n", stderr);
        return 2;
    }
    if (nativeAssisted &&
        (strcmp(nativeAssisted, "1") != 0 || !nativeBoot || strcmp(nativeBoot, "1") != 0 ||
         !map2Flag || strcmp(map2Flag, "1") != 0 || normal ||
         !getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST") ||
         strcmp(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST"), "1") != 0 ||
         !getenv("FIRESTAFF_TEST_DM1_MANA_ASSIST") ||
         strcmp(getenv("FIRESTAFF_TEST_DM1_MANA_ASSIST"), "1") != 0)) {
        fputs("FAIL assisted native map2 profile requires exact native/endpoint/HP/mana flags and no NORMAL_RESOURCES\n", stderr);
        return 2;
    }
    if (firstKeyFlag &&
        (strcmp(firstKeyFlag, "1") != 0 || !nativeBoot || strcmp(nativeBoot, "1") != 0 ||
         !normal || strcmp(normal, "1") != 0 ||
         getenv("FIRESTAFF_TEST_DM1_NATIVE_STARTUP_ONLY") ||
         getenv("FIRESTAFF_TEST_DM1_NATIVE_FIRST_MAP_ONLY") ||
         getenv("FIRESTAFF_TEST_DM1_CHAOS_FUSE_ROUTE") || map2Flag)) {
        fputs("FAIL native first-key profile requires exact native/normal flags and its own endpoint\n", stderr);
        return 2;
    }
    if (map2Flag &&
        (strcmp(map2Flag, "1") != 0 || !nativeBoot || strcmp(nativeBoot, "1") != 0 ||
         (!nativeAssisted && (!normal || strcmp(normal, "1") != 0)) || firstKeyFlag ||
         getenv("FIRESTAFF_TEST_DM1_NATIVE_STARTUP_ONLY") ||
         getenv("FIRESTAFF_TEST_DM1_NATIVE_FIRST_MAP_ONLY") ||
         getenv("FIRESTAFF_TEST_DM1_CHAOS_FUSE_ROUTE"))) {
        fputs("FAIL native map2 profile requires exact native/resource policy flags and its own endpoint\n", stderr);
        return 2;
    }
    M11_GameViewState state;
    uint32_t firstKeyStartTick = 0;
    int result = 1;
    int topazKeyVerified = 0;
    int topazLockVerified = 0;
    int emeraldKeyVerified = 0;
    int level12RaKeyVerified = 0;
    int level12GreenButtonVerified = 0;
    int level12PitCycleVerified = 0;
    int masterKeyVerified = 0;
    int level13EntryVerified = 0;
    int tombReturnVerified = 0;
    int tombFirestaffVerified = 0;
    int tombWingedKeyVerified = 0;
    int wingedDragonVerified = 0;
    int dragonAmalgamVerified = 0;
    int staffChaosReturnVerified = 0;
    int chaosFuseVerified = 0;
    int gemReturnEndpointVerified = 0;
    int naturalGemReturnRaSnakeVerified = 0;
    int level11RubyKeyVerified = 0;
    int level10KeyBVerified = 0;
    int level10EastPlateVerified = 0;
    int level10ZoooomVerified = 0;
    int level11ClockwiseVerified = 0;
    int level11ExtraSkeletonKeyVerified = 0;
    int level11CrossKeyVerified = 0;
    int level11CrossKeyWestVerified = 0;
    int level11MainExitVerified = 0;
    int level12TopazSwitchVerified = 0;
    M11_GameView_Init(&state);
    REQUIRE(dm1fd_start_probe_or_legacy(&state, archive), "startup");
    firstKeyStartTick = state.world.gameTick;
    if (getenv("FIRESTAFF_TEST_DM1_MAP5_FOOD_TOPOLOGY_ONLY")) {
        /* Static source-media graph only. ReDMCSB CLIKMENU.C:280-281
         * blocks a fake wall unless OPEN or IMAGINARY; DUNGEON.C F0511
         * owns each square's original Thing chain. */
        const struct DungeonMapDesc_Compat *map = &state.world.dungeon->maps[5];
        const int doorX[2] = {16, 18}, doorY = 13, doorIndex[2] = {75, 76};
        const int lockIndex[2] = {202, 172};
        int reachable[8] = {0};
        REQUIRE(map->width * map->height <= 1024 &&
                    chain_has(&state, 5, 22, 23, 0xe842u) &&
                    key_owner_count(&state, 0x2842u) == 1 &&
                    M11_GameView_GetObjectIconIndexForThing(&state, 0xe842u) == 174 &&
                    dm1_inventory_food_amount_from_icon_pc34(174) == 990,
                "original map5 food topology starts with one authentic Drumstick");
        for (int d = 0; d < 2; ++d) {
            unsigned short head = F0511_DUNGEON_GetSquareFirstThing_Compat(
                state.world.dungeon, state.world.things, 5, doorX[d], doorY);
            unsigned char tile = state.world.dungeon->tiles[5].squareData[
                doorX[d] * map->height + doorY];
            const struct DungeonSensor_Compat *lock =
                &state.world.things->sensors[lockIndex[d]];
            REQUIRE(THING_GET_TYPE(head) == THING_TYPE_DOOR &&
                        THING_GET_INDEX(head) == doorIndex[d] &&
                        (tile >> 5) == DUNGEON_ELEMENT_DOOR && (tile & 7) == 4 &&
                        !state.world.things->doors[doorIndex[d]].button &&
                        lock->sensorType == 4 && lock->sensorData == 176 &&
                        lock->onceOnly && lock->targetMapX == doorX[d] &&
                        lock->targetMapY == doorY,
                    "two original Iron locks own closed buttonless Doors 75 and 76");
        }
        REQUIRE(state.world.dungeon->tiles[5].squareData[23 * map->height + 23] == 0xc0 &&
                    chain_has(&state, 5, 24, 20, 0x0cc4u) &&
                    state.world.things->sensors[196].sensorType == 2 &&
                    state.world.things->sensors[196].effect == DM1_EFFECT_HOLD &&
                    state.world.things->sensors[196].targetMapX == 23 &&
                    state.world.things->sensors[196].targetMapY == 23 &&
                    chain_has(&state, 5, 22, 22, 0x8d78u) &&
                    state.world.things->sensors[376].sensorType == 1 &&
                    state.world.things->sensors[376].targetMapX == 23 &&
                    state.world.things->sensors[376].targetMapY == 23,
                "the original food entrance is a closed fake wall with source-owned sensors");
        for (int mask = 0; mask < 8; ++mask) {
            unsigned char seen[1024] = {0};
            int queue[1024], first = 0, count = 0;
            int start = 15 * map->height + 22;
            queue[count++] = start;
            seen[start] = 1;
            while (first < count) {
                int cell = queue[first++], x = cell / map->height;
                int y = cell % map->height;
                static const int dx[4] = {1, -1, 0, 0};
                static const int dy[4] = {0, 0, 1, -1};
                for (int side = 0; side < 4; ++side) {
                    int nx = x + dx[side], ny = y + dy[side];
                    if (nx < 0 || ny < 0 || nx >= map->width || ny >= map->height)
                        continue;
                    int next = nx * map->height + ny;
                    if (seen[next]) continue;
                    unsigned char tile = state.world.dungeon->tiles[5].squareData[next];
                    int type = tile >> 5, passable = type == DUNGEON_ELEMENT_CORRIDOR;
                    if (type == DUNGEON_ELEMENT_TELEPORTER && !(tile & 8))
                        passable = 1;
                    if (type == DUNGEON_ELEMENT_FAKEWALL)
                        passable = (tile & 5) != 0 ||
                                   (nx == 23 && ny == 23 && (mask & 4));
                    if (type == DUNGEON_ELEMENT_DOOR) {
                        passable = (tile & 7) == 0;
                        for (int d = 0; d < 2; ++d)
                            if (nx == doorX[d] && ny == doorY && (mask & (1 << d)))
                                passable = 1;
                    }
                    if (passable) {
                        seen[next] = 1;
                        queue[count++] = next;
                    }
                }
            }
            reachable[mask] = seen[22 * map->height + 23];
            fprintf(stderr, "MAP5_FOOD_TOPOLOGY gates_mask%d reachable%d cells%d\n",
                    mask, reachable[mask], count);
        }
        for (int mask = 0; mask < 7; ++mask)
            REQUIRE(!reachable[mask],
                    "static floor graph cannot reach food while an Iron door or fake wall is shut");
        REQUIRE(reachable[7],
                "static floor graph reaches food when both Iron doors and fake wall are open");
        puts("PASS original PC34 map5 pre-Eye food static topology");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_NATIVE_STARTUP_ONLY")) {
        int startupOk = dm1fd_native_state_probe(&state, 0, 8);
        M11_GameView_Shutdown(&state);
        return startupOk ? 0 : 1; /* No campaign, assists or ending assertions. */
    }
    if (dm1fd_live_route_play()) {
        REQUIRE(F0720c_TIMELINE_GetCapacity_Compat(&state.world.timeline) == 467,
            "original PC34 startup binds source G0369 capacity100+257+60+50");
        fprintf(stderr, "TOMB_SOURCE_CAPACITY %d\n",
            F0720c_TIMELINE_GetCapacity_Compat(&state.world.timeline));
    }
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
                    /* CLIKMENU.C F0371:529-576 reads only the action rows
                     * while a menu is open, so pass before the next icon. */
                    REQUIRE(M11_GameView_GetV1ActionPassZone(&ax,&ay,&aw,&ah) &&
                            click(&state,ax+aw/2,ay+ah/2) &&
                            !M11_GameView_GetActingActionIndices(&state,actions),
                            "PASS closes HALK's weapon menu");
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
                if (dm1heal_click_wall(&state, frame)) idle(&state, 2);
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
                if (dm1heal_click_wall(&state, frame)) {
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
        REQUIRE(dm1heal_click_wall(&state, frame),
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
        REQUIRE(dm1heal_click_wall(&state, frame),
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
            /* The death drop lands in a random cell. An original armour lies
             * on the same square and can be drawn after the key. */
            floor_item_receipt(&state, 0x28a5, &receipt);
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
        /* F0003 loads the new party map on the next tick. */
        state.world.newPartyMapIndex = 9;
        idle(&state, 1);
        REQUIRE(state.world.partyMapIndex == 9 && state.world.newPartyMapIndex == -1,
                "native map handoff before the isolated Skeleton fight");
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
            int gx, gy;
            int map = locate_group(&state, gi, &gx, &gy, NULL);
            /* A group with no health left still blocks its square, so take
             * the groups off the two maps. */
            if (map == 8 || map == 9)
                REQUIRE(F0189_ORCH_DeleteGroup_Compat(&state.world, map, gx, gy,
                                                      &state.lastTickResult),
                        "test-only hostile clear removes the original group");
        }
        state.world.newPartyMapIndex = 8;
        idle(&state, 1);
        REQUIRE(state.world.partyMapIndex == 8 && state.world.newPartyMapIndex == -1,
                "native map handoff before the Snake stair");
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
        state.world.partyMapIndex = 8;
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
                /* The PC34 front ornament is rendered at viewport y=92..119;
                 * the C080 pointer includes the 33-pixel top panel. */
                if (dm1heal_click(&state, frame, 112, 139)) idle(&state, 2);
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
                        atDoor = dm1fd_walk_with_native_route_combat(
                            &state, frame, 8, 3, 23) && dm1cavern_face(&state, 0);
                        fprintf(stderr, "POST_B route-combat Door122 approach%d pose%d,%d,d%d\n",
                                atDoor, state.world.party.mapX, state.world.party.mapY,
                                state.world.party.direction);
                    }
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
                                (getenv("FIRESTAFF_TEST_DM1_LEVEL9_NATIVE_BLOCKER_COMBAT") ||
                                 getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) ?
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
                                REQUIRE(dm1heal_click(&state, frame, 112, 139),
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
                                            if (item > 0)
                                                idle(&state, 1);
                                            M11_GameInputResult lootResult =
                                                M11_GAME_INPUT_IGNORED;
                                            int chainBeforePickup = chain_has(&state, 8, 1, 11,
                                                        chamberItems[item]);
                                            if (chainBeforePickup)
                                                lootResult = M11_GameView_HandleInput(
                                                    &state,
                                                    M12_MENU_INPUT_PICKUP_ITEM);
                                            REQUIRE(chainBeforePickup &&
                                                    lootResult != M11_GAME_INPUT_IGNORED &&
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
                                                        dm1heal_click_wall(&state, frame),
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
                                                            dm1heal_click_wall(&state, frame),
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
                                                            int gemZone = gemSlot >= 0 &&
                                                                M11_GameView_GetV1ChestSlotBoxZone(
                                                                    gemSlot, &chestX0, &chestY0,
                                                                    &chestW, &chestH);
                                                            int gemClick = gemZone &&
                                                                dm1heal_click(&state, frame,
                                                                    chestX0 + chestW / 2,
                                                                    33 + chestY0 + chestH / 2);
                                                            unsigned short gemHand =
                                                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                                                    &state);
                                                            int gemClosed = gemClick &&
                                                                (gemHand & 0x3fffu) == 0x2848u &&
                                                                dm1heal_close_inventory(&state, frame, 0);
                                                            REQUIRE(gemSlot >= 0 &&
                                                                    gemZone && gemClick &&
                                                                    (gemHand & 0x3fffu) == 0x2848u && gemClosed &&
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
                                                                unsigned short raKey = THING_NONE;
                                                                REQUIRE(dm1fd_campaign_gem_return_to_ra_stair(
                                                                            &state, frame, 0x2848u, &raKey),
                                                                    "verified F-return continuation reaches Level 10 with the original RA Key");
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
                                                                REQUIRE(dm1_pc34_late_snake_real(&state, frame, raKey),
                                                                        "live-state Level 10 Snake route reaches its native endpoint");
                                                                if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) {
                                                                    Dm1Pc34LateRouteEvidence lateEvidence = {0};
                                                                    int lateRouteCompleted = dm1_pc34_late_keyb_to_level13_real(
                                                                        &state, frame, raKey, &lateEvidence);
                                                                    level10KeyBVerified = lateEvidence.level10_key_b;
                                                                    level10EastPlateVerified = lateEvidence.level10_east_plate;
                                                                    level10ZoooomVerified = lateEvidence.level10_zoooom;
                                                                    level11ClockwiseVerified = lateEvidence.level11_clockwise;
                                                                    level11ExtraSkeletonKeyVerified = lateEvidence.level11_extra_skeleton_key;
                                                                    level11CrossKeyVerified = lateEvidence.level11_cross_key;
                                                                    level11CrossKeyWestVerified = lateEvidence.level11_cross_key_west;
                                                                    level11MainExitVerified = lateEvidence.level11_main_exit;
                                                                    level11RubyKeyVerified = lateEvidence.level11_ruby_key;
                                                                    level12TopazSwitchVerified = lateEvidence.level12_topaz_switch;
                                                                    topazKeyVerified = lateEvidence.topaz_key;
                                                                    topazLockVerified = lateEvidence.topaz_lock;
                                                                    emeraldKeyVerified = lateEvidence.emerald_key;
                                                                    level12RaKeyVerified = lateEvidence.level12_ra_key;
                                                                    level12GreenButtonVerified = lateEvidence.level12_green_button;
                                                                    level12PitCycleVerified = lateEvidence.level12_pit_cycle;
                                                                    masterKeyVerified = lateEvidence.master_key;
                                                                    level13EntryVerified = lateEvidence.level13_entry;
                                                                    REQUIRE(lateRouteCompleted,
                                                                        "the requested live-state Key B continuation completes");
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
        REQUIRE(dm1heal_click_wall(&state, frame),
                "ordinary rendered north-face click reaches the original wall sensor");
        for (int tick = 0; tick < 64 && (*door98 & 7) != 4; ++tick)
            idle(&state, 1);
        REQUIRE((*door98 & 7) == 4 && (*pit & 8) == 0,
                "north-face wall sensor closes Door98 without changing the pit");
        state.world.party.mapX = 10;
        state.world.party.mapY = 9;
        state.world.party.direction = 0;
        REQUIRE(dm1heal_click_wall(&state, frame),
                "ordinary rendered south-face click reaches the second original wall sensor");
        for (int tick = 0; tick < 64 && (*pit & 8) == 0; ++tick)
            idle(&state, 1);
        REQUIRE((*pit & 8) != 0 && (*door98 & 7) == 4,
                "south-face wall sensor opens the Green Gem pit");
        state.world.party.mapX = 10;
        state.world.party.mapY = 7;
        state.world.party.direction = 2;
        REQUIRE(dm1heal_click_wall(&state, frame),
                "a second north-face click retriggers its non-once-only sensor");
        for (int tick = 0; tick < 64 && (*door98 & 7) != 0; ++tick)
            idle(&state, 1);
        state.world.party.mapX = 10;
        state.world.party.mapY = 9;
        state.world.party.direction = 0;
        REQUIRE(dm1heal_click_wall(&state, frame),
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
    if (getenv("FIRESTAFF_TEST_DM1_MAP5_SKELETON44_STRICT_GATE")) {
        /* One test-only starting pose. Every later move is public input;
         * Riddle Room inventory and its C10 output are not installed. */
        unsigned char *door = &state.world.dungeon->tiles[5].squareData[
            13 * state.world.dungeon->maps[5].height + 20];
        state.world.party.mapIndex = state.world.partyMapIndex = 4;
        state.world.party.mapX = 5;
        state.world.party.mapY = 25;
        state.world.party.direction = 1;
        REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 5, 6, 20, 1),
                "public stair input enters authentic map5 from the sole test-only pose");
        for (int x = 7; x <= 12; ++x)
            REQUIRE(input(&state, M12_MENU_INPUT_UP) && pose(&state, 5, x, 20, 1),
                    "ordinary input reaches the original Door68 approach");
        REQUIRE((*door & 7) == 4 &&
                    chain_has(&state, 5, 13, 20, 0x0044u) &&
                    !state.world.things->doors[68].button &&
                    !state.world.things->doors[68].meleeDestructible &&
                    !state.world.things->doors[68].magicDestructible,
                "unpaid original Door68 remains closed and nondestructible");
        (void)M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
        idle(&state, 5);
        REQUIRE(pose(&state, 5, 12, 20, 1) && (*door & 7) == 4,
                "ordinary movement cannot cross unpaid Door68 toward Skeleton44");
        fprintf(stderr, "MAP5_SKELETON44_STRICT_GATE door68state%d party%d,%d HP%u T%u\n",
                *door & 7, state.world.party.mapX, state.world.party.mapY,
                state.world.party.champions[0].hp.current, state.world.gameTick);
        puts("PASS original PC34 strict stair-to-Skeleton44 Door68 blocker");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_MAP5_SKELETON44_LURE_FIXTURE")) {
        /* Controlled original-media fixture: original C040 champion and
         * Skeleton44, test-only party approaches, public stair/door inputs,
         * then native AI. ReDMCSB MOVESENS.C F0267 owns C04 relocation;
         * GROUP.C F0180 schedules the deliberately relocated pad setup.
         * Neither test-only pose nor group relocation is a campaign route. */
        unsigned char *door = &state.world.dungeon->tiles[5].squareData[
            16 * state.world.dungeon->maps[5].height + 17];
        state.world.party.mapIndex = state.world.partyMapIndex = 4;
        state.world.party.mapX = 5;
        state.world.party.mapY = 25;
        state.world.party.direction = 1;
        int stairInput = input(&state, M12_MENU_INPUT_UP);
        REQUIRE(stairInput && pose(&state, 5, 6, 20, 1),
                "public original stair entry initializes live map5 creature AI");
        fprintf(stderr, "SKELETON44_LURE stair%d map%d pose%d,%d GT%u\n",
                stairInput, state.world.party.mapIndex, state.world.party.mapX,
                state.world.party.mapY, state.world.gameTick);
        state.world.party.mapX = 15;
        state.world.party.mapY = 18;
        state.world.party.direction = 0;
        int publicStep = input(&state, M12_MENU_INPUT_UP);
        int publicTurn = input(&state, M12_MENU_INPUT_TURN_RIGHT);
        REQUIRE(publicStep && publicTurn && pose(&state, 5, 15, 17, 1),
                "ordinary movement reaches the real Door73 button after the test-only pose");
        fprintf(stderr, "SKELETON44_LURE publicApproach step%d turn%d map%d pose%d,%d,d%d GT%u\n",
                publicStep, publicTurn, state.world.party.mapIndex,
                state.world.party.mapX, state.world.party.mapY,
                state.world.party.direction, state.world.gameTick);
        int gx = -1, gy = -1;
        unsigned cells = 0;
        int groupMap = locate_group(&state, 44, &gx, &gy, &cells);
        fprintf(stderr, "SKELETON44_LURE beforeButton groupMap%d pose%d,%d door%d AI%d T%u\n",
                groupMap, gx, gy, *door & 7, state.world.creatureAICount,
                state.world.gameTick);
        REQUIRE(groupMap == 5 && gx >= 17 && gx <= 19 && gy >= 16 && gy <= 18 &&
                    (*door & 7) == 4 &&
                    state.world.things->doors[73].button,
                "the original living Skeleton44 remains inside closed Door73");
        M11_GameView_Draw(&state, frame, 320, 200);
        int clicked = dm1heal_click(&state, frame, 167, 81);
        fprintf(stderr, "SKELETON44_LURE click%d door%d T%u\n",
                clicked, *door & 7, state.world.gameTick);
        for (int i = 0; i < 64 && (*door & 7); ++i)
            (void)M11_GameView_AdvanceIdleTick(&state);
        REQUIRE(clicked && (*door & 7) == 0 &&
                    state.world.party.champions[0].hp.current >= 40,
                "ordinary button opens Door73 with the original champion alive");
        fprintf(stderr, "SKELETON44_LURE openedDoor%d T%u HP%u\n",
                *door & 7, state.world.gameTick,
                state.world.party.champions[0].hp.current);
        for (int i = 0; i < 128 && state.world.party.champions[0].hp.current >= 40; ++i) {
            locate_group(&state, 44, &gx, &gy, &cells);
            int active44 = 0;
            for (int ai = 0; ai < state.world.creatureAICount; ++ai)
                active44 += state.world.creatureAI[ai].reserved0 == 44 &&
                            state.world.creatureAI[ai].groupMapIndex == 5;
            if (i % 8 == 0 || gx <= 16)
                fprintf(stderr, "SKELETON44_LURE phase%d group%d,%d active%d door%d party%d,%d HP%u T%u\n",
                        i, gx, gy, active44, *door & 7, state.world.party.mapX,
                        state.world.party.mapY,
                        state.world.party.champions[0].hp.current, state.world.gameTick);
            if (gx <= 16) break;
            (void)M11_GameView_AdvanceIdleTick(&state);
        }
        REQUIRE(gx == 16 && gy == 17 &&
                    state.world.party.champions[0].hp.current >= 40,
                "original Skeleton44 AI enters the opened door from its initial chamber");
        if (gx == 16 && gy == 17) {
            DM1_F0267GroupPhysicalRequestPc34 move;
            struct TickResult_Compat tickResult;
            int sourceReturn = -1;
            memset(&move, 0, sizeof(move));
            memset(&tickResult, 0, sizeof(tickResult));
            move.groupThing = 0x102cu;
            move.sourceMapIndex = 5;
            move.sourceMapX = gx;
            move.sourceMapY = gy;
            move.destinationMapX = 24;
            move.destinationMapY = 21;
            int relocated = F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
                &state.world, &move, &tickResult, NULL, &sourceReturn);
            REQUIRE(relocated && sourceReturn == 0 &&
                        locate_group(&state, 44, &gx, &gy, &cells) == 5 &&
                        gx == 24 && gy == 21,
                    "test-only original C04 relocation stages Skeleton44 next to sensor196");
            fprintf(stderr, "SKELETON44_PAD setupMove%d sourceReturn%d groupMap%d,%d wall%02x T%u\n",
                    relocated, sourceReturn, gx, gy,
                    state.world.dungeon->tiles[5].squareData[
                        23 * state.world.dungeon->maps[5].height + 23],
                    state.world.gameTick);
            if (relocated && sourceReturn == 0) {
                int wandering = F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
                    &state.world, 0x102cu, 5, 24, 21);
                REQUIRE(wandering,
                        "test-only original C04 relocation receives a native AI event");
                fprintf(stderr, "SKELETON44_PAD restartWandering%d T%u\n",
                        wandering, state.world.gameTick);
                state.world.party.mapX = 24;
                state.world.party.mapY = 18;
                state.world.party.direction = 2;
                int step = input(&state, M12_MENU_INPUT_UP);
                REQUIRE(step && pose(&state, 5, 24, 19, 2),
                        "public movement draws the native group toward the actual HOLD pad");
                fprintf(stderr, "SKELETON44_PAD publicApproach%d party%d,%d group%d,%d T%u\n",
                        step, state.world.party.mapX, state.world.party.mapY,
                        gx, gy, state.world.gameTick);
                for (int phase = 0; phase < 96 && state.world.party.champions[0].hp.current >= 40; ++phase) {
                    locate_group(&state, 44, &gx, &gy, &cells);
                    unsigned char wall = state.world.dungeon->tiles[5].squareData[
                        23 * state.world.dungeon->maps[5].height + 23];
                    if (phase % 8 == 0 || (gx == 24 && gy == 20))
                        fprintf(stderr, "SKELETON44_PAD phase%d group%d,%d wall%02x HP%u T%u\n",
                                phase, gx, gy, wall,
                                state.world.party.champions[0].hp.current,
                                state.world.gameTick);
                    if (gx == 24 && gy == 20) break;
                    (void)M11_GameView_AdvanceIdleTick(&state);
                }
                REQUIRE(gx == 24 && gy == 20 &&
                            state.world.party.champions[0].hp.current >= 40,
                        "native Skeleton44 AI enters the original sensor196 square");
                if (gx == 24 && gy == 20) {
                    int advanced = M11_GameView_AdvanceIdleTick(&state);
                    REQUIRE(advanced != M11_GAME_INPUT_IGNORED &&
                                state.world.dungeon->tiles[5].squareData[
                                    23 * state.world.dungeon->maps[5].height + 23] == 0xc4,
                            "native C002 creature entry opens the authentic food fake wall on its due tick");
                    fprintf(stderr, "SKELETON44_PAD dueTick%d wall%02x group%d,%d T%u\n",
                            advanced,
                            state.world.dungeon->tiles[5].squareData[
                                23 * state.world.dungeon->maps[5].height + 23],
                            gx, gy, state.world.gameTick);
                }
            }
        }
        puts("PASS original PC34 Skeleton44 chamber lure and controlled sensor196 AI fixture");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_MAP5_FOOD_SENSOR_PROBE")) {
        /* Focused fixture: original C040 champion, test-only approach pose,
         * then only ordinary movement and native source ticks. ReDMCSB
         * MOVESENS.C F0276 case C002 resolves HOLD on party addition/removal;
         * F0268 queues the corresponding square-state event. This does not
         * establish a reachable campaign path to the approach square. */
        unsigned char *wall = &state.world.dungeon->tiles[5].squareData[
            23 * state.world.dungeon->maps[5].height + 23];
        uint32_t beforeTick = state.world.gameTick;
        REQUIRE(*wall == 0xc0 &&
                    chain_has(&state, 5, 24, 20, 0x0cc4u) &&
                    state.world.things->sensors[196].sensorType ==
                        DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE &&
                    state.world.things->sensors[196].effect == DM1_EFFECT_HOLD &&
                    state.world.things->sensors[196].targetMapX == 23 &&
                    state.world.things->sensors[196].targetMapY == 23,
                "the original floor C002 HOLD owns the initially closed food fake wall");
        {
            struct FloorSensorContext_Compat context;
            struct SensorTriggerResult_Compat trigger;
            memset(&context, 0, sizeof(context));
            context.mapX = 24;
            context.mapY = 20;
            context.isAddition = 1;
            context.thingType = DM1_TRIGGER_SOURCE_OBJECT;
            REQUIRE(F0722_SENSOR_EvaluateFloor_Compat(
                        &state.world.things->sensors[196], &context, &trigger) &&
                        !trigger.triggered,
                    "source C002 ignores a dropped or thrown object on the HOLD square");
            context.thingType = DM1_TRIGGER_SOURCE_CREATURE;
            REQUIRE(F0722_SENSOR_EvaluateFloor_Compat(
                        &state.world.things->sensors[196], &context, &trigger) &&
                        trigger.triggered && trigger.resolvedEffect == DM1_EFFECT_SET,
                    "source C002 accepts a creature entering the HOLD square");
            context.isAddition = 0;
            REQUIRE(F0722_SENSOR_EvaluateFloor_Compat(
                        &state.world.things->sensors[196], &context, &trigger) &&
                        trigger.triggered && trigger.resolvedEffect == DM1_EFFECT_CLEAR,
                    "source C002 clears the HOLD when that creature leaves");
        }
        state.world.party.mapIndex = state.world.partyMapIndex = 5;
        state.world.party.mapX = 24;
        state.world.party.mapY = 21;
        state.world.party.direction = 0;
        REQUIRE(input(&state, M12_MENU_INPUT_UP) &&
                    pose(&state, 5, 24, 20, 0) && *wall == 0xc4 &&
                    state.world.gameTick > beforeTick,
                "ordinary party entry onto original C002 HOLD opens the food fake wall");
        fprintf(stderr, "MAP5_FOOD_HOLD enter wall%02x GT%u\n", *wall,
                state.world.gameTick);
        REQUIRE(input(&state, M12_MENU_INPUT_DOWN) &&
                    pose(&state, 5, 24, 21, 0) && *wall == 0xc0,
                "ordinary party exit from original C002 HOLD closes the food fake wall");
        fprintf(stderr, "MAP5_FOOD_HOLD leave wall%02x GT%u\n", *wall,
                state.world.gameTick);
        state.world.party.mapX = 22;
        state.world.party.mapY = 23;
        state.world.party.direction = 0;
        REQUIRE(*wall == 0xc0 &&
                    chain_has(&state, 5, 22, 22, 0x8d78u) &&
                    state.world.things->sensors[376].sensorType ==
                        DM1_SENSOR_WALL_ORNAMENT_CLICK &&
                    state.world.things->sensors[376].effect == DM1_EFFECT_SET &&
                    state.world.things->sensors[376].targetMapX == 23 &&
                    state.world.things->sensors[376].targetMapY == 23,
                "the original inner wall ornament owns a SET exit from the food square");
        M11_GameView_Draw(&state, frame, 320, 200);
        int wx, wy, ww, wh;
        int ornament = M11_GameView_GetD1CWallOrnamentZone(&state, &wx, &wy, &ww, &wh);
        int wallClick = ornament ? dm1heal_click(&state, frame,
                            wx + ww / 2, 33 + wy + wh / 2) : 0;
        idle(&state, 5);
        REQUIRE(ornament && wallClick && *wall == 0xc4,
                "ordinary inner ornament click opens the original fake wall");
        fprintf(stderr, "MAP5_FOOD_INNER_CLICK ornament%d click%d wall%02x GT%u\n",
                ornament, wallClick, *wall, state.world.gameTick);
        int innerExit = input(&state, M12_MENU_INPUT_STRAFE_RIGHT);
        REQUIRE(innerExit && pose(&state, 5, 23, 23, 0) && *wall == 0xc4,
                "ordinary exit movement crosses and retains the source SET fake wall");
        fprintf(stderr, "MAP5_FOOD_INNER_EXIT move%d wall%02x pose%d,%d GT%u\n",
                innerExit, *wall, state.world.party.mapX, state.world.party.mapY,
                state.world.gameTick);
        puts("PASS original PC34 map5 food fake-wall HOLD fixture");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_NATIVE_PIT_INJURY_ONLY")) {
        /* Genuine I34E C040 and Level 8 A plate/pit. The approach pose is
         * test-only; the plate trigger and fall use normal public input. */
        unsigned char *pit = &state.world.dungeon->tiles[7].squareData[
            13 * state.world.dungeon->maps[7].height + 20];
        unsigned short hpBefore;
        unsigned short woundsBefore;
        int fall;
        REQUIRE(F0729_TIMELINE_IsNativePC34_Compat(&state.world.timeline),
            "native PC34 pit injury requires authenticated source timeline");
        REQUIRE(((*pit >> 5) & 7) == DUNGEON_ELEMENT_PIT &&
            ((*pit & 0x08) == 0) &&
            state.world.things->sensors[231].sensorType == 3 &&
            state.world.things->sensors[231].effect == 2,
            "original Level 8 A plate owns a closed pit at 13,20");
        state.world.party.mapIndex = state.world.partyMapIndex = 7;
        state.world.party.mapX = 15;
        state.world.party.mapY = 20;
        state.world.party.direction = 3;
        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
            M11_GAME_INPUT_IGNORED, "original A plate accepts public movement");
        idle(&state, 4);
        REQUIRE(state.world.party.mapX == 14 && state.world.party.mapY == 20 &&
            (*pit & 0x08), "original A plate opens the pit");
        hpBefore = state.world.party.champions[0].hp.current;
        woundsBefore = state.world.party.champions[0].wounds;
        fall = M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP);
        REQUIRE(fall != M11_GAME_INPUT_IGNORED &&
            state.world.party.mapIndex == 8 && state.world.party.mapX == 21 &&
            state.world.party.mapY == 26,
            "public movement falls through the original A pit to Level 9");
        REQUIRE(state.world.pendingChampionCombat[0].damageApplied > 0 ||
            state.world.party.champions[0].hp.current < hpBefore,
            "original champion receives native pending pit injury");
        REQUIRE(((state.world.pendingChampionCombat[0].woundMaskAdded |
            (state.world.party.champions[0].wounds ^ woundsBefore)) & ~0x0030) == 0,
            "pit injury can wound only legs and feet");
        puts("PASS original PC34 C040 falls through A pit with native injury");
        result = 0;
        goto done;
    }
    if (getenv("FIRESTAFF_TEST_DM1_NATIVE_FIRST_MAP_ONLY")) {
        static const M12_MenuInput firstStair[] = {
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_UP
        };
        int admitted = 0;
        int probeOk = 1;

        for (size_t i = 0; i < sizeof(route_to_scroll) / sizeof(*route_to_scroll); ++i) {
            if (!input(&state, route_to_scroll[i])) {
                probeOk = 0;
                break;
            }
        }
        if (!pose(&state, 0, 4, 15, 0)) probeOk = 0;
        for (size_t i = 0; probeOk && i < sizeof(firstStair) / sizeof(*firstStair); ++i) {
            if (M11_GameView_HandleInput(&state, firstStair[i]) == M11_GAME_INPUT_IGNORED) {
                probeOk = 0;
                break;
            }
            if (state.world.party.mapIndex == 1) {
                admitted = 1;
                break; /* Census initial F0195 C37 before any post-stair idle. */
            }
            idle(&state, 5);
        }
        probeOk = probeOk && admitted && dm1fd_native_state_probe(&state, 1, 8);
        if (!probeOk)
            fputs("FAIL native first-map producer admission; no pose/event override\n", stderr);
        M11_GameView_Shutdown(&state);
        return probeOk ? 0 : 1;
    }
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
    REQUIRE(dm1heal_click_wall(&state, frame) &&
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
    /* PC 3.4 wins this fight at once. The dice fall differently in the other
     * editions, so they save first. Recorded PC paths keep their numbers. */
    if ((state.assetLoader.atariStDm1 || state.assetLoader.legacyBigEndian) &&
        !getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST"))
        (void)dm1retry_checkpoint(&state, "first mummy", 40, 3);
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
        /* The dice fall differently in the other editions. */
        if (getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5") &&
            getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST"))
            state.world.party.champions[0].hp.current =
                state.world.party.champions[0].hp.maximum;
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
    REQUIRE(dm1heal_click_wall(&state, frame), "C004 goldkey use");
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
    if (firstKeyFlag) {
        int alive = !state.partyDead && !state.world.partyDead &&
                    state.world.party.championCount == 2;
        for (int hero = 0; hero < state.world.party.championCount; ++hero)
            alive = alive && state.world.party.champions[hero].present &&
                    state.world.party.champions[hero].hp.current > 0;
        int nativeOk = alive && state.world.gameTick > firstKeyStartTick &&
                       dm1fd_native_state_probe(&state, 0, 0);
        fprintf(stderr, "NATIVE_FIRST_GOLD_GATE tick%u->%u pose%d:%d,%d,d%d "
                "party%d alive%d nativeCensus%d\n", firstKeyStartTick,
                state.world.gameTick, state.world.party.mapIndex,
                state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                state.world.party.championCount, alive, nativeOk);
        if (nativeOk)
            puts("PASS native first Gold gate: real mummy combat, original key and lock; normal resources");
        else
            fputs("FAIL native first Gold gate live/native ownership endpoint\n", stderr);
        M11_GameView_Shutdown(&state);
        return nativeOk ? 0 : 1;
    }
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
    if (getenv("FIRESTAFF_TEST_DM1_NATIVE_IRON_ONLY")) {
        int ok = nativeBoot && normal && strcmp(normal, "1") == 0 &&
                 dm1iron_party_alive(&state) && pose(&state, 1, 9, 3, 3) &&
                 (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fff) == 0x2813 &&
                 dm1fd_native_state_probe(&state, 0, 0);
        puts(ok ? "PASS native normal-resource Iron/Solid endpoint" :
                  "FAIL native normal-resource Iron/Solid endpoint");
        M11_GameView_Shutdown(&state);
        return ok ? 0 : 1;
    }
    REQUIRE(dm1_pc34_gold_three_pad_route_real(&state, frame),
            "natural next Gold lock and three-pad/two-door source toggle puzzle");
    puts("PASS natural PC34 campaign through next Gold gate and original three-pad puzzle");
    /* Other editions fight by their own rules: more places to try again. */
    if (getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5"))
        (void)dm1retry_checkpoint(&state, "six Screamers", 6, 7);
    REQUIRE(dm1_pc34_four_screamer_gold_route_real(&state, frame),
            "natural creatures-only portal, six actual Screamers and reusable Gold lock");
    puts("PASS natural PC34 campaign through six Screamers and reusable Gold gate");
    if (getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5"))
        (void)dm1retry_checkpoint(&state, "HOLD portals", 6, 7);
    REQUIRE(dm1_pc34_hold_teleporter_route_real(&state, frame),
            "natural HOLD weights, original party portals, Gold and inverted pit crossing");
    puts("PASS natural PC34 campaign through original HOLD/portal/Gold/pit puzzle");
    if (getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5"))
        (void)dm1retry_checkpoint(&state, "Iron and Key Of B", 6, 7);
    REQUIRE(dm1_pc34_iron_keyb_route_real(&state, frame),
            "natural local Vi healing, reusable Iron/Key Of B locks and real Screamer4 fight");
    puts("PASS natural PC34 campaign through original Iron and Key Of B gates");
    if (getenv("FIRESTAFF_TEST_DM1_GRAPHICS_MD5"))
        (void)dm1retry_checkpoint(&state, "the AND gate", 6, 7);
    REQUIRE(dm1_pc34_and_gate_route_real(&state, frame),
            "natural Mummy/Screamer hazards, source51 gate and both actual AND55 inputs");
    puts("PASS natural PC34 campaign through original AND55 gate");
    REQUIRE(dm1_pc34_object_gold_route_real(&state, frame),
            "natural creatures-only party passage, real object portal food weight and Gold57 door");
    puts("PASS natural PC34 campaign through original object portal and Gold57 gate");
    if (getenv("FIRESTAFF_TEST_DM1_NATIVE_GOLD57_ONLY")) {
        int ok = nativeBoot && normal && strcmp(normal, "1") == 0 &&
                 dm1iron_party_alive(&state) && pose(&state, 1, 22, 21, 2) &&
                 dm1fd_native_state_probe(&state, 0, 0);
        puts(ok ? "PASS native normal-resource Gold57 endpoint" :
                  "FAIL native normal-resource Gold57 endpoint");
        M11_GameView_Shutdown(&state);
        return ok ? 0 : 1;
    }
    /* The assisted profile can inspect later maps even when the real
     * Mummy corridor exhausts a normal-resource party. */
    if (nativeAssisted || getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST"))
        REQUIRE(dm1fd_apply_early_combat_assist_for_test(&state,"pre-copper-mummy"),
                "explicit assisted traversal starts with the actual living party");
    REQUIRE(dm1_pc34_copper_fountain_route_real(&state, frame),
            "natural Copper pickup, original fountain fill/drink and reusable gate passage");
    puts("PASS natural PC34 campaign through original Copper/fountain gate");
    if (nativeAssisted || getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")) {
        /* Explicit assisted traversal at a complete route boundary, before
         * any descent combat/rune input. Existing helpers reject dead heroes. */
        REQUIRE(dm1fd_apply_early_combat_assist_for_test(&state, "pre-first-descent") &&
                dm1fd_apply_mana_assist_for_test(&state, "pre-first-descent"),
                "explicit pre-descent HP assistance admits only the living original party");
    }
    (void)dm1retry_checkpoint(&state, "first descent", 6, 7);
    REQUIRE(dm1_pc34_first_descent_route_real(&state, frame),
            "natural four-Screamer/button/Mummy route and actual first map2 descent");
    puts("PASS natural PC34 campaign through first actual map2 descent");
    if (map2Flag) {
        int alive = dm1iron_party_alive(&state);
        int nativeOk = alive && pose(&state, 2, 1, 30, 1) &&
                       state.world.partyMapIndex == 2 && state.world.newPartyMapIndex == -1 &&
                       state.world.gameTick > firstKeyStartTick &&
                       dm1fd_native_state_probe(&state, 0, 0);
        fprintf(stderr, "NATIVE_MAP2_ENDPOINT tick%u->%u pose%d:%d,%d,d%d "
                "party%d alive%d nativeCensus%d\n", firstKeyStartTick,
                state.world.gameTick, state.world.party.mapIndex,
                state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                state.world.party.championCount, alive, nativeOk);
        if (nativeOk)
            puts(nativeAssisted
                ? "PASS ASSISTED native first map2 descent: real map1 locks, combat, magic and source stairs; explicit HP/mana assistance"
                : "PASS native first map2 descent: real map1 locks, combat, magic and source stairs; normal resources");
        else
            fputs("FAIL native first map2 live/native ownership endpoint\n", stderr);
        M11_GameView_Shutdown(&state);
        return nativeOk ? 0 : 1;
    }
    (void)dm1retry_checkpoint(&state, "map2 central chest", 6, 7);
    REQUIRE(dm1_pc34_map2_central_chest_route_real(&state, frame),
            "natural map2 central chest pickup and original six-content UI chain");
    puts("PASS natural PC34 campaign through original map2 central chest");
    (void)dm1retry_checkpoint(&state, "map2 matrix gold", 6, 7);
    REQUIRE(dm1_pc34_map2_matrix_gold_route_real(&state, frame),
            "natural Matrix door, both original C001 sensors, genuine Gold and first exit lock passage");
    puts("PASS natural PC34 campaign through original Matrix Gold and first exit lock");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MATRIX_GOLD_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && pose(&state, 2, 22, 30, 1);
        puts(verified ? "PASS normal-resource PC34 Matrix Gold endpoint" :
                        "FAIL normal-resource PC34 Matrix Gold endpoint");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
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

    (void)dm1retry_checkpoint(&state, "map2 creature cavern", 6, 7);
    REQUIRE(dm1_pc34_map2_creature_cavern_route_real(&state, frame),
            "natural Creature Cavern generator, real guards, original Gold and second exit lock");
    dm1cavern_reserve_small_mummy_spells = 1;
    puts("PASS natural PC34 campaign through original Creature Cavern and second Gold exit");
    dm1cavern_recover_primary_spell = 1;
    (void)dm1retry_checkpoint(&state, "map2 room of gem", 6, 7);
    REQUIRE(dm1_pc34_map2_room_of_gem_route_real(&state, frame),
            "natural Room Of The Gem weight, timed object return, Blue Gem and third Gold exit");
    REQUIRE(dm1heal_positive_hp_verified,
            "at least one exact native Vi loop positively heals genuine combat HP loss before the complete Gem endpoint");
    puts("PASS natural PC34 campaign through original Room Of The Gem and third Gold exit");
    dm1cavern_recover_primary_spell = 0;
    (void)dm1retry_checkpoint(&state, "map3 ra key pickup", 6, 7);
    REQUIRE(dm1_pc34_map3_ra_key_pickup_real(&state, frame),
            "natural original Ra190 alcove pickup preserving the separate fourth Gold gate");
    puts("PASS natural PC34 campaign through original Ra key alcove");
    /* The opened Hit And Run wall no longer isolates the Time shelter.
     * Finish its genuine low-HP guard through ordinary combat/disengagement. */
    dm1cavern_automatic_shelter_enabled = 0;
    (void)dm1retry_checkpoint(&state, "map2 time essence", 6, 7);
    REQUIRE(dm1_pc34_map2_time_essence_route_real(&state, frame),
            "natural Time Is Of The Essence timed object portal, both pits, reset and fourth Gold");
    dm1cavern_automatic_shelter_enabled = 1;
    puts("PASS natural PC34 campaign through original Time Is Of The Essence and fourth Gold");
    /* The remaining native Trolin can reach the Time room after its exit is
     * opened. Continue the optional fourth-Gold return with ordinary combat;
     * do not make a safe REST assumption from low mage mana alone. */
    dm1cavern_automatic_shelter_enabled = 0;
    (void)dm1retry_checkpoint(&state, "map3 arrival", 6, 7);
    REQUIRE(dm1_pc34_map3_arrival_route_real(&state, frame),
            "natural fourth Gold gate, preserved Ra and actual map3 stairs handoff");
    dm1cavern_automatic_shelter_enabled = 1;
    puts("PASS natural PC34 campaign through fourth Gold exit and actual map3 arrival");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP3_ARRIVAL_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && pose(&state, 3, 30, 31, 0) &&
            dm1cavern_owners(&state, 0x28fe) == 1;
        puts(verified ? "PASS normal-resource PC34 map3 arrival endpoint" :
                        "FAIL normal-resource PC34 map3 arrival endpoint");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP3_APPLE_ONLY")) {
        REQUIRE(normal && strcmp(normal, "1") == 0 &&
                dm1m3_normal_apple_recovery(&state, frame),
                "the original Apple restores usable normal-resource map3 stamina");
        puts("PASS normal-resource PC34 map3 original Apple and rest endpoint");
        M11_GameView_Shutdown(&state);
        return 0;
    }
    (void)dm1retry_checkpoint(&state, "map3 first play", 6, 7);
    REQUIRE(dm1_pc34_map3_first_play_route_real(&state, frame),
            "natural map3 live Rockpile frontier and authentic first resupply");
    puts("PASS natural PC34 campaign through original map3 first supply floor");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP3_FIRST_SUPPLY_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && pose(&state, 3, 24, 31, 3) &&
            dm1cavern_owners(&state, 0x141e) == 1 &&
            dm1cavern_owners(&state, 0x282a) == 1 &&
            state.world.things->junks[42].chargeCount == 0 &&
            dm1cavern_owners(&state, 0x2887) == 0 &&
            (dm1m3_dead29 || dm1m3_live(&state, 29));
        puts(verified ? "PASS normal-resource PC34 map3 first supply endpoint" :
                        "FAIL normal-resource PC34 map3 first supply endpoint");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    (void)dm1retry_checkpoint(&state, "map3 first gold", 6, 7);
    REQUIRE(dm1_pc34_map3_first_gold_route_real(&state, frame),
            "natural map3 Axe door, timed party HOLD transport, Wasp and first Gold gate escape");
    puts("PASS natural PC34 campaign through original map3 first Gold and gate escape");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP3_FIRST_GOLD_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && pose(&state, 3, 23, 30, 1) &&
            dm1cavern_owners(&state, 0x287c) == 1 &&
            (dm1m3_square(&state, 22, 30) & 7) == 5 &&
            dm1m3_square(&state, 17, 30) == 0xb4;
        puts(verified ? "PASS normal-resource PC34 map3 first Gold endpoint" :
                        "FAIL normal-resource PC34 map3 first Gold endpoint");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    (void)dm1retry_checkpoint(&state, "map3 worms teowand", 6, 7);
    REQUIRE(dm1_pc34_map3_worms_teowand_route_real(&state, frame),
            "natural map3 Teowand through original doors, source-live Worm bypass and Ghost32 death via native C25 explosion");
    puts("PASS natural PC34 campaign to original map3 Teowand with living original Worms and Ghost32 death via native C25 explosion");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP3_TEOWAND_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST") &&
            dm1iron_party_alive(&state) && pose(&state, 3, 20, 18, 0) &&
            dm1wt_ghost_c25_death_valid(&state) &&
            dm1m3_live(&state, 30) && dm1m3_live(&state, 31) &&
            dm1cavern_owners(&state, 0x143d) == 1 &&
            dm1cavern_owners(&state, 0x287c) == 1 &&
            dm1cavern_owners(&state, 0x28fe) == 1;
        puts(verified ? "PASS normal-resource PC34 map3 Teowand endpoint" :
                        "FAIL normal-resource PC34 map3 Teowand endpoint");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    (void)dm1rest_checkpoint(&state, "map3 west food", 6, 7);
    REQUIRE(dm1_pc34_map3_west_food_route_real(&state, frame),
            "natural map3 west-food checkpoint: real doors, complete generated Worm retirement, source-verified Rounds and original ration");
    puts("PASS natural PC34 campaign through original map3 west food and source-owned Worm retirement");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP3_WEST_FOOD_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && pose(&state, 3, 6, 18, 0) &&
            dm1cavern_owners(&state, 0x28fe) == 1;
        puts(verified ? "PASS normal-resource PC34 map3 west-food endpoint" :
                        "FAIL normal-resource PC34 map3 west-food endpoint");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    (void)dm1rest_checkpoint(&state, "map3 prisoner", 6, 7);
    REQUIRE(dm1_pc34_map3_prisoner_route_real(&state, frame),
            "natural prisoner release, live Worm lure, preserved owners and native map4 stairs handoff");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_PRISONER_RELEASE_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && pose(&state, 3, 7, 3, 2) &&
            dm1wt_dead(&state, 38) && dm1cavern_owners(&state, 0x28fe) == 1;
        puts(verified ? "PASS normal-resource PC34 prisoner release and four resident transports" :
                        "FAIL normal-resource PC34 prisoner release and four resident transports");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_DOOR54_ONLY")) {
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && pose(&state, 3, 2, 18, 0) &&
            dm1cavern_owners(&state, 0x28fe) == 1;
        puts(verified ? "PASS normal-resource PC34 Door55 Worm and Door54 endpoint" :
                        "FAIL normal-resource PC34 Door55 Worm and Door54 endpoint");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    puts("PASS natural PC34 campaign through original map3 prisoners and native map4 arrival");
    (void)dm1rest_checkpoint(&state, "map4 riddle items", 6, 7);
    REQUIRE(dm1_pc34_map4_riddle_items_route_real(&state, frame), "natural map4 riddle prerequisites and native map5 arrival");
    (void)dm1retry_checkpoint(&state, "map5 riddle room", 6, 7);
    REQUIRE(dm1_pc34_map5_riddle_room_route_real(&state, frame), "natural Riddle Room alcoves and native countdown latch");
    (void)dm1retry_checkpoint(&state, "map5 iron key door68", 6, 7);
    REQUIRE(dm1_pc34_map5_iron_key_door68_route_real(&state, frame), "natural Iron176 pickup and actual Door68 passage");
    (void)dm1retry_checkpoint(&state, "map5 north grave", 6, 7);
    REQUIRE(dm1_pc34_map5_north_grave_route_real(&state, frame), "natural northern grave Coin127 and second Iron176");
    (void)dm1retry_checkpoint(&state, "map5 south grave", 6, 7);
    REQUIRE(dm1_pc34_map5_south_grave_route_real(&state, frame), "natural southern grave AND and third Iron key");
    (void)dm1retry_checkpoint(&state, "map5 three iron", 6, 7);
    REQUIRE(dm1_pc34_map5_three_iron_real(&state, frame), "three original Iron keys genuinely consumed at their source locks");
    (void)dm1retry_checkpoint(&state, "map5 timed solid", 6, 7);
    REQUIRE(dm1_pc34_map5_timed_solid_real(&state, frame), "actual native clock and teleporter windows yield the original Solid key");
    (void)dm1retry_checkpoint(&state, "map5 solid corn", 6, 7);
    REQUIRE(dm1_pc34_map5_solid_corn_real(&state, frame), "original Solid key stops the clock and original Corn feeds IAIDO");
    (void)dm1retry_checkpoint(&state, "map5 descend", 6, 7);
    REQUIRE(dm1_pc34_map5_descend_real(&state, frame), "natural western teleporter route and original down stairs reach map6");
    puts("PASS natural PC34 campaign through original map6 stair handoff");
    (void)dm1retry_checkpoint(&state, "m6 store surplus boulders", 6, 7);
    REQUIRE(dm1m6_store_surplus_boulders_real(&state, frame),
        "normal-resource public Boulder storage and chest transfer keep unique original owners");
    int normalStorageOnly = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP7_STORAGE_ONLY") != NULL;
    int normalGhostOnly = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP7_GHOST_ONLY") != NULL;
    const int map8ArrivalOnly=getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_ARRIVAL_ONLY")!=NULL;
    const int map8Recipe=map8ArrivalOnly||getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")!=NULL;
    if (normal && strcmp(normal, "1") == 0 && !normalStorageOnly && !normalGhostOnly) {
        REQUIRE(dm1m6_eat_near_stair_food_real(&state, frame),
            "two source-owned map6 rations feed IAIDO through public pickup and mouth input");
        if(map8Recipe){
            REQUIRE(dm1fd_prepare_ya(&state,frame,1)&&dm1fd_drink_ya(&state,frame,1)&&
                dm1prisoner_prepare_potion(&state,frame,1)&&dm1cavern_drink_ready_vi(&state,frame,0),
                "native map6 recipe pays for IAIDO stamina and CHANI healing");
        }else
        for(int dose=0;dose<2&&state.world.party.champions[2].mana.current>=4;dose++){
            int recipient=state.world.party.champions[0].hp.current<24?0:
                          state.world.party.champions[2].hp.current<24?2:-1;
            if(recipient<0)break;
            unsigned hp=state.world.party.champions[recipient].hp.current;
            REQUIRE(dm1prisoner_prepare_potion(&state,frame,1)&&
                dm1cavern_drink_ready_vi(&state,frame,recipient)&&
                state.world.party.champions[recipient].hp.current>hp&&dm1wt_poison(&state),
                "real paid Vi heals the wounded party at the original map6 food pile");
        }
        REQUIRE(dm1m6_rest_after_food_real(&state),
            "bounded native REST phases restore stamina and mana with the original party alive");
        if(map8Recipe){
            for(int h=0;h<3;h+=2)if(state.world.party.champions[2].mana.current>=4)
                REQUIRE(dm1prisoner_prepare_potion(&state,frame,1)&&dm1cavern_drink_ready_vi(&state,frame,h),
                    "native paid post-rest Vi restores the wounded champion");
        }
        if(state.world.party.champions[2].hp.current<24 &&
           state.world.party.champions[2].mana.current>=4) {
            unsigned hp=state.world.party.champions[2].hp.current;
            REQUIRE(dm1prisoner_prepare_potion(&state,frame,1)&&
                dm1cavern_drink_ready_vi(&state,frame,2)&&
                state.world.party.champions[2].hp.current>hp&&dm1wt_poison(&state),
                "paid Vi restores the critically wounded caster before the Arena");
        }
    }
    (void)dm1retry_checkpoint(&state, "floor descend", 6, 7);
    REQUIRE(dm1_pc34_floor_descend_real(&state, 6), "natural original map6 staircase reaches map7");
    puts("PASS natural PC34 campaign through original map7 stair handoff");
    if (normalStorageOnly) {
        int stored = state.world.party.mapIndex == 7 &&
            state.world.party.mapX == 12 && state.world.party.mapY == 20 &&
            dm1wt_poison(&state) &&
            state.world.party.champions[0].load == 171 &&
            state.world.party.champions[1].load == 163 &&
            state.world.party.champions[2].load == 37 &&
            chain_has(&state, 6, 25, 25, 0x281c) &&
            chain_has(&state, 6, 25, 25, 0x280a) &&
            chain_has(&state, 6, 25, 25, 0x2816) &&
            dm1cavern_owners(&state, 0x281c) == 1 &&
            dm1cavern_owners(&state, 0x280a) == 1 &&
            dm1cavern_owners(&state, 0x2816) == 1 &&
            (state.world.party.champions[1].inventory[15] & 0x3fff) == 0x2401 &&
            dm1cavern_owners(&state, 0x2401) == 1;
        printf("%s normal-resource PC34 stored Boulders and live map7 arrival\n",
            stored ? "PASS" : "FAIL");
        M11_GameView_Shutdown(&state);
        return stored ? 0 : 1;
    }
    (void)dm1retry_checkpoint(&state, "m7 clear ghost118", 6, 7);
    REQUIRE(dm1m7_clear_ghost118_real(&state, frame),
        "normal-resource public movement or paid Des Ew opens the original Solid-key route");
    if (normalGhostOnly) {
        int ghostDead = state.world.party.mapIndex == 7 &&
            state.world.party.champions[0].hp.current > 0 &&
            state.world.party.champions[1].hp.current > 0 &&
            state.world.party.champions[2].hp.current > 0 &&
            state.world.things->groups[118].health[0] == 0 &&
            dm1cavern_owners(&state, (THING_TYPE_GROUP << 10) | 118) == 0 &&
            dm1fd_plan_square(&state, 7, 20, 2, NULL, 0);
        printf("%s normal-resource PC34 native Ghost118 death and open Solid-key route\n",
            ghostDead ? "PASS" : "FAIL");
        M11_GameView_Shutdown(&state);
        return ghostDead ? 0 : 1;
    }
    if (normal && strcmp(normal, "1") == 0 && !normalGhostOnly)
        REQUIRE(dm1m7_share_load_after_key_real(&state, frame),
            "public inventory sharing restores native two-tick movement after the Solid-key approach");
    (void)dm1rest_checkpoint(&state, "map7 solid key", 6, 7);
    REQUIRE(dm1_pc34_map7_solid_key_real(&state, frame), "natural original map7 route reaches and carries the Solid key");
    puts("PASS natural PC34 campaign through original map7 Solid key");
    (void)dm1rest_checkpoint(&state, "fd open arena exit", 6, 7);
    REQUIRE(dm1fd_open_arena_exit(&state, frame),
        "ordinary Axe actions destroy the original buttonless Arena exit");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP7_SOLID_ONLY")) {
        int keyCarried = 0;
        for (int hero = 0; hero < 3; hero++)
            for (int slot = 0; slot < CHAMPION_SLOT_COUNT; slot++)
                if ((state.world.party.champions[hero].inventory[slot] & 0x3fff) == 0x284d)
                    keyCarried++;
        unsigned char door = state.world.dungeon->tiles[7].squareData[
            16 * state.world.dungeon->maps[7].height + 5];
        int verified = normal && strcmp(normal, "1") == 0 &&
            dm1iron_party_alive(&state) && keyCarried == 1 &&
            dm1cavern_owners(&state, 0x284d) == 1 &&
            !chain_has(&state, 7, 20, 2, 0x284d) && (door & 7) == 5;
        fprintf(stderr, "Map7 normal Solid endpoint T%u pose%d,%d HP%u/%u/%u keyCarried%d owner%d ArenaDoor%d\n",
            state.world.gameTick, state.world.party.mapX, state.world.party.mapY,
            state.world.party.champions[0].hp.current,
            state.world.party.champions[1].hp.current,
            state.world.party.champions[2].hp.current,
            keyCarried, dm1cavern_owners(&state, 0x284d), door & 7);
        puts(verified ? "PASS normal-resource PC34 original map7 Solid key and Arena exit" :
                        "FAIL normal-resource PC34 original map7 Solid key and Arena exit");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
    if (normal && strcmp(normal, "1") == 0) {
        if(dm1wt_nearest(&state,state.world.party.mapX,state.world.party.mapY)>=4&&
           state.world.things->potions[21].type==20&&dm1cavern_owners(&state,0x2015)==1)
         for(int dose=0;dose<2&&state.world.party.champions[2].mana.current>=4;dose++){
            int recipient=state.world.party.champions[2].hp.current<24?2:
                          state.world.party.champions[0].hp.current<24?0:-1;
            if(recipient<0)break;
            unsigned hp=state.world.party.champions[recipient].hp.current;
            REQUIRE(dm1prisoner_prepare_potion(&state,frame,1)&&
                dm1cavern_drink_ready_vi(&state,frame,recipient)&&
                state.world.party.champions[recipient].hp.current>hp&&dm1wt_poison(&state),
                "paid source Vi heals a critically wounded champion before the Arena chest");
        }

    }
    (void)dm1rest_checkpoint(&state, "arena skeleton key", 6, 7);
    REQUIRE(dm1_pc34_arena_skeleton_key_real(&state, frame),
        "recover the original Arena chest key before leaving the main Arena");
    if(map8Recipe){
        int from=-1,to=-1;
        for(int i=CHAMPION_SLOT_BACKPACK_1;i<=CHAMPION_SLOT_BACKPACK_17;i++){
            if(from<0&&state.world.party.champions[1].inventory[i]!=THING_NONE)from=i;
            if(to<0&&state.world.party.champions[2].inventory[i]==THING_NONE)to=i;
        }
        REQUIRE(from>=0&&to>=0&&dm1heal_open_inventory(&state,frame,1)&&
            dm1heal_click_slot(&state,frame,from)&&dm1heal_open_inventory(&state,frame,2)&&
            dm1heal_click_slot(&state,frame,to)&&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state)==THING_NONE&&
            dm1heal_close_inventory(&state,frame,2)&&
            dm1prisoner_emergency_iaido_stamina(&state,frame,UINT32_MAX)&&
            dm1fd_drink_ya(&state,frame,2),
            "ordinary inventory and paid Ya prepare the map7 west approach");
    }

    (void)dm1rest_checkpoint(&state, "fd unlock solid", 6, 7);
    REQUIRE(dm1fd_unlock_solid(&state, frame), "the original Solid key opens its Arena lock");
    puts("PASS natural PC34 campaign through original map7 Solid lock");
    if(getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_AFTER_REST")){
        REQUIRE(chain_has(&state,7,2,11,0x2888)&&dm1fd_walk_to_square(&state,7,2,11)&&
            M11_GameView_HandleInput(&state,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state)&0x3fff)==0x2888&&
            dm1west_eat_cursor(&state,frame,0x2888,2)&&dm1cavern_owners(&state,0x2888)==0,
            "original map7 Cheese feeds WUUF through ordinary input");
        REQUIRE(M11_GameView_HandleInput(&state,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&state.resting,
            "native rest starts beside the original Cheese");
        int ticks=0;
        for(;ticks<384&&state.resting&&dm1iron_party_alive(&state);ticks++){
            int nearest=64;
            for(int x=0;x<state.world.dungeon->maps[7].width;x++)
             for(int y=0;y<state.world.dungeon->maps[7].height;y++)
              if(dm1m4_group(&state,7,x,y)>=0){
               int d=abs(x-state.world.party.mapX)+abs(y-state.world.party.mapY);
               if(d<nearest)nearest=d;
              }
            if(nearest<4||M11_GameView_AdvanceIdleTick(&state)==M11_GAME_INPUT_IGNORED)break;
        }
        if(state.resting)(void)M11_GameView_HandleInput(&state,M12_MENU_INPUT_REST_TOGGLE);
        REQUIRE(!state.resting&&dm1iron_party_alive(&state)&&dm1wt_poison(&state),
            "native rest ends with the original party alive");
        fprintf(stderr,"Map7 cheese rest ticks%d T%u stamina%u/%u/%u food%d/%d/%d\n",
            ticks,state.world.gameTick,state.world.party.champions[0].stamina.current,
            state.world.party.champions[1].stamina.current,state.world.party.champions[2].stamina.current,
            state.world.party.champions[0].food,state.world.party.champions[1].food,state.world.party.champions[2].food);
    }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP7_CHEESE_ONLY")) {
        int foodBefore = state.world.party.champions[2].food;
        REQUIRE(normal && strcmp(normal, "1") == 0 &&
            chain_has(&state, 7, 2, 11, 0x2888u) && dm1cavern_owners(&state, 0x2888u) == 1 &&
            dm1fd_walk_to_square(&state, 7, 2, 11) &&
            M11_GameView_HandleInput(&state, M12_MENU_INPUT_PICKUP_ITEM) != M11_GAME_INPUT_IGNORED &&
            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2888u &&
            dm1west_eat_cursor(&state, frame, 0x2888u, 2) &&
            state.world.party.champions[2].food > foodBefore &&
            dm1cavern_owners(&state, 0x2888u) == 0 && dm1iron_party_alive(&state),
            "ordinary pickup and eating consume the original map7 Cheese for WUUF");
        fprintf(stderr, "Map7 normal Cheese WUUF food%d->%d HP%u T%u\n",
            foodBefore, state.world.party.champions[2].food,
            state.world.party.champions[2].hp.current, state.world.gameTick);
        puts("PASS normal-resource PC34 map7 original Cheese");
        M11_GameView_Shutdown(&state);
        return 0;
    }


    (void)dm1rest_checkpoint(&state, "arena skeleton shortcut", 6, 7);
    REQUIRE(dm1_pc34_arena_skeleton_shortcut_real(&state, frame),
        "open the original Arena shortcut with the recovered Skeleton Key");
    if(map8ArrivalOnly){
        REQUIRE(dm1_pc34_floor_descend_real(&state,7)&&state.world.party.mapIndex==8&&
            dm1iron_party_alive(&state)&&dm1cavern_owners(&state,0x2015)==1,
            "native map8 arrival preserves all three champions and the original flask");
        fprintf(stderr,"Map8 native arrival %d,%d,d%d T%u HP%u/%u/%u\n",
            state.world.party.mapX,state.world.party.mapY,state.world.party.direction,state.world.gameTick,
            state.world.party.champions[0].hp.current,state.world.party.champions[1].hp.current,
            state.world.party.champions[2].hp.current);
        puts("PASS normal-resource PC34 map8 arrival");
        M11_GameView_Shutdown(&state);return 0;
    }
    {
        int action = -1, stairX = -1, stairY = -1;
        if (dm1fd_plan_down_stair(&state, 7, 8, &action, &stairX, &stairY, 0))
            fprintf(stderr, "Map7 post-lock route survey reachable down-stair%d,%d firstAction%d\n", stairX, stairY, action);
        else {
            int staticRoute = dm1fd_plan_down_stair(&state, 7, 8, &action, &stairX, &stairY, 1);
            fprintf(stderr, "Map7 stair survey: ignoring groups route%d stair%d,%d firstAction%d\n", staticRoute, stairX, stairY, action);
        }
    }
    if(getenv("FIRESTAFF_TEST_DM1_MAP8_SHORT_ENTRANCE")){
        /* The just-opened C003/C004 walls also lead to the original
         * 8,19 stair. Its map8 landing is beside another down stair. */
        int walked=dm1fd_walk_to_square(&state,7,8,20);
        for(int wait=0;!walked&&wait<128&&dm1iron_party_alive(&state);wait++){
            if(dm1fd_plan_square(&state,7,8,20,NULL,0))
                walked=dm1fd_walk_to_square(&state,7,8,20);
            else if(M11_GameView_AdvanceIdleTick(&state)==M11_GAME_INPUT_IGNORED)break;
        }
        REQUIRE(walked&&dm1cavern_face(&state,0)&&dm1cavern_wait_step_gate(&state)&&
            M11_GameView_HandleInput(&state,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&
            pose(&state,8,16,25,2)&&dm1iron_party_alive(&state),
            "ordinary input takes the original map7 eastern stair to map8");
        unsigned arrived=state.world.gameTick;
        REQUIRE(dm1_pc34_floor_descend_real(&state,8)&&pose(&state,9,18,22,2)&&
            dm1iron_party_alive(&state)&&dm1cavern_owners(&state,0x2015)==1,
            "the neighboring original map8 stair reaches map9 with the living party and flask");
        fprintf(stderr,"Map8 short native entrance T%u->%u map%d:%d,%d HP%u/%u/%u food%d/%d/%d water%d/%d/%d\n",
            arrived,state.world.gameTick,state.world.party.mapIndex,state.world.party.mapX,state.world.party.mapY,
            state.world.party.champions[0].hp.current,state.world.party.champions[1].hp.current,state.world.party.champions[2].hp.current,
            state.world.party.champions[0].food,state.world.party.champions[1].food,state.world.party.champions[2].food,
            state.world.party.champions[0].water,state.world.party.champions[1].water,state.world.party.champions[2].water);
        REQUIRE(dm1_pc34_floor_descend_real(&state,9)&&pose(&state,10,18,24,2)&&
            dm1iron_party_alive(&state)&&dm1cavern_owners(&state,0x2015)==1,
            "the original adjacent map9 stair reaches map10 without resource assistance");
        REQUIRE(dm1_pc34_floor_descend_real(&state,10)&&pose(&state,11,8,16,2)&&
            dm1iron_party_alive(&state)&&dm1cavern_owners(&state,0x2015)==1,
            "the original adjacent map10 stair reaches map11 without resource assistance");
        REQUIRE(dm1_pc34_floor_descend_real(&state,11)&&pose(&state,12,3,8,2)&&
            dm1iron_party_alive(&state)&&dm1cavern_owners(&state,0x2015)==1,
            "the original adjacent map11 stair reaches map12 without resource assistance");
        puts("PASS normal-resource PC34 short native map9 through map12 entrance");
        M11_GameView_Shutdown(&state);return 0;
    }
    (void)dm1rest_checkpoint(&state, "floor descend", 6, 7);
    REQUIRE(dm1_pc34_floor_descend_real(&state, 7), "natural original map7 route reaches the ordinary down stair and map8");
    puts("PASS natural PC34 campaign through original map8 stair handoff");
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR97_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR132_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SENSOR252_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY")) {
        unsigned start = state.world.gameTick;
        unsigned mana1 = state.world.party.champions[1].mana.current;
        unsigned mana2 = state.world.party.champions[2].mana.current;
        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_REST_TOGGLE) != M11_GAME_INPUT_IGNORED &&
                state.resting, "ordinary REST starts at the original map8 stair");
        unsigned hpStart[3];
        for(int h=0;h<3;h++)hpStart[h]=state.world.party.champions[h].hp.current;
        for (int tick = 0; tick < 160; ++tick) {
            if(state.world.party.champions[1].mana.current>mana1 &&
               state.world.party.champions[2].mana.current>mana2)break;
            int safe=1;
            for(int h=0;h<3;h++)if(state.world.party.champions[h].hp.current<=hpStart[h]/2+1)safe=0;
            if(!safe)break;
            REQUIRE(state.resting && dm1iron_party_alive(&state) &&
                    M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                    "bounded native REST preserves the original party");
        }
        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_REST_TOGGLE) != M11_GAME_INPUT_IGNORED &&
                !state.resting && state.world.gameTick>=start && dm1iron_party_alive(&state),
                "native REST ends before the living party exhausts its health reserve");
        fprintf(stderr, "Map8 normal native REST T%u->%u mana IAIDO%u->%u WUUF%u->%u HP%u/%u/%u\n",
                start, state.world.gameTick, mana1, state.world.party.champions[1].mana.current,
                mana2, state.world.party.champions[2].mana.current,
                state.world.party.champions[0].hp.current,
                state.world.party.champions[1].hp.current,
                state.world.party.champions[2].hp.current);
    }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_STAIR_ONLY")) {
        unsigned char door = state.world.dungeon->tiles[7].squareData[
            2 * state.world.dungeon->maps[7].height + 12];
        int verified = normal && strcmp(normal, "1") == 0 &&
            state.world.party.mapIndex == 8 &&
            state.world.party.mapX == 12 && state.world.party.mapY == 26 &&
            dm1iron_party_alive(&state) && (door & 7) == 0 &&
            dm1cavern_owners(&state, 0x284d) == 0 &&
            dm1cavern_owners(&state, 0x28cf) == 0;
        fprintf(stderr, "Map8 normal native stair endpoint T%u pose%d,%d,d%d HP%u/%u/%u SolidOwner%d SkeletonOwner%d door%d\n",
            state.world.gameTick, state.world.party.mapX, state.world.party.mapY,
            state.world.party.direction,
            state.world.party.champions[0].hp.current,
            state.world.party.champions[1].hp.current,
            state.world.party.champions[2].hp.current,
            dm1cavern_owners(&state, 0x284d), dm1cavern_owners(&state, 0x28cf),
            door & 7);
        puts(verified ? "PASS normal-resource PC34 Arena keys, Solid lock and native map8 stair" :
                        "FAIL normal-resource PC34 Arena keys, Solid lock and native map8 stair");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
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
        /* A dose made earlier is drunk before the flask is filled again. */
        int ready = flask != THING_NONE && THING_GET_TYPE(flask) == THING_TYPE_POTION &&
            state.world.things->potions[THING_GET_INDEX(flask)].type == 14 &&
            dm1cavern_drink_ready_vi(&state, frame, 0);
        REQUIRE(ready || dm1heal_vi_resource_loop_for_recipient(&state, frame, 0, 0),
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
    (void)dm1rest_checkpoint(&state, "fd walk to square", 6, 7);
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
    (void)dm1rest_checkpoint(&state, "fd walk to square", 6, 7);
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
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR97_ONLY")) {
        unsigned char door = state.world.dungeon->tiles[8].squareData[
            8 * state.world.dungeon->maps[8].height + 23];
        int verified = normal && strcmp(normal, "1") == 0 &&
            pose(&state, 8, 10, 23, 1) && dm1iron_party_alive(&state) &&
            (door & 7) == 0 && dm1cavern_owners(&state, 0x1c0d) == 1 &&
            dm1fd_inventory_has_thing(&state, 0x1c0d);
        fprintf(stderr, "Map8 normal Door97 scroll endpoint T%u pose%d,%d,d%d HP%u/%u/%u door%d scrollOwner%d carried%d\n",
            state.world.gameTick, state.world.party.mapX, state.world.party.mapY,
            state.world.party.direction,
            state.world.party.champions[0].hp.current,
            state.world.party.champions[1].hp.current,
            state.world.party.champions[2].hp.current,
            door & 7, dm1cavern_owners(&state, 0x1c0d),
            dm1fd_inventory_has_thing(&state, 0x1c0d));
        puts(verified ? "PASS normal-resource PC34 Door97 and original scroll" :
                        "FAIL normal-resource PC34 Door97 and original scroll");
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }

    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR132_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SENSOR252_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY")) {
        unsigned char door122 = state.world.dungeon->tiles[8].squareData[
            3 * state.world.dungeon->maps[8].height + 22];
        unsigned char door132 = state.world.dungeon->tiles[8].squareData[
            7 * state.world.dungeon->maps[8].height + 12];
        int sensor = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SENSOR252_ONLY") != NULL;
        int chest = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY") != NULL;
        int gem = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY") != NULL;
        int door98 = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY") != NULL;
        int map9 = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY") != NULL;
        int directMap9 = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_DIRECT_STAIR_ONLY") != NULL;
        int returned = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY") != NULL;
        int directPlate = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_DIRECT_PLATE_ONLY") != NULL;
        int firstPlate = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_FIRST_PLATE_ONLY") != NULL;
        int secondPlate = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SECOND_PLATE_ONLY") != NULL;
        int thirdPlate = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_THIRD_PLATE_ONLY") != NULL;
        int fourthPlate = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_FOURTH_PLATE_ONLY") != NULL;
        int fifthPlate = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_FIFTH_PLATE_ONLY") != NULL;
        int sixthPlate = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_SIXTH_PLATE_ONLY") != NULL;
        int nwCross = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_CROSS_ONLY") != NULL ||
            getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_WEST_ONLY") != NULL;
        int nwThrow = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_THROW_ONLY") != NULL || nwCross;
        int nwFireball = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_FIREBALL_ONLY") != NULL || nwThrow;
        int fieldExit = getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_FIELD_EXIT_ONLY") != NULL || nwFireball;
        if (directPlate) {
            unsigned start = state.world.gameTick;
            unsigned hp = state.world.party.champions[0].hp.current;
            unsigned mana = state.world.party.champions[2].mana.current;
            REQUIRE(door98 && pose(&state, 8, 9, 9, 0) &&
                    dm1cavern_owners(&state, 0x2405u) == 1 &&
                    dm1cavern_owners(&state, 0x2848u) == 1 &&
                    dm1gem_store(&state, frame) &&
                    dm1prisoner_prepare_potion(&state, frame, 1) &&
                    dm1cavern_drink_ready_vi(&state, frame, 0) &&
                    state.world.party.champions[0].hp.current > hp &&
                    state.world.party.champions[2].mana.current < mana,
                    "public original-flask WUUF Lo Vi heals CHANI after Door98");
            REQUIRE(dm1fd_walk_to_square(&state, 8, 16, 3) &&
                    pose(&state, 8, 16, 3, 0) && dm1iron_party_alive(&state) &&
                    dm1cavern_owners(&state, 0x2405u) == 1 &&
                    dm1cavern_owners(&state, 0x2848u) == 1,
                    "ordinary direct movement reaches the original six-plate entry");
            if (firstPlate) {
                static const unsigned short candidates[] = {
                    0x2802u, 0x1827u, 0x287bu, 0x1810u, 0x1441u, 0x5455u,
                    0x6802u, 0x6405u, 0x688eu, 0x5827u, 0x687bu, 0x144au
                };
                unsigned short weight = THING_NONE;
                for (size_t n = 0; n < sizeof(candidates) / sizeof(candidates[0]) && weight == THING_NONE; n++)
                    for (int hero = 0; hero < state.world.party.championCount && weight == THING_NONE; hero++)
                        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; slot++)
                            if ((state.world.party.champions[hero].inventory[slot] & 0x3fffu) == candidates[n] &&
                                dm1cavern_owners(&state, candidates[n]) == 1) { weight = candidates[n]; break; }
                REQUIRE(weight != THING_NONE && dm1fd_walk_to_square(&state, 8, 17, 3) &&
                        dm1cavern_face(&state, 1) && dm1cavern_wait_step_gate(&state) &&
                        dm1gem_retrieve(&state, frame, weight),
                        "ordinary inventory input prepares an original carried plate weight");
                int fx = -1, fy = -1, element = -1, items = -1, summary = -1;
                REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(&state, 1, 0, &fx, &fy,
                        &element, &items, &summary) && fx == 18 && fy == 3 && items == 0 &&
                        state.world.things->sensors[261].sensorType == 1 &&
                        state.world.things->sensors[261].effect == DM1_EFFECT_SET,
                        "the original first plate is empty and owns the launcher sensor");
                M11_GameView_Draw(&state, frame, 320, 200);
                uint32_t dropTick = state.world.gameTick;
                REQUIRE(dm1heal_click(&state, frame, 120, 133) &&
                        state.world.gameTick == dropTick + 1 &&
                        chain_has(&state, 8, 18, 3, weight) &&
                        dm1cavern_owners(&state, weight) == 1 &&
                        M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_RIGHT) != M11_GAME_INPUT_IGNORED &&
                        pose(&state, 8, 17, 4, 1) && dm1iron_party_alive(&state),
                        "public floor drop arms the first plate and south strafe clears its fireball row");
                int launched = 0;
                for (int wait = 0; wait < 32 && !launched && dm1iron_party_alive(&state); wait++) {
                    for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                        const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                        launched |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                    p->launchedAtTick >= (int)dropTick;
                    }
                    if (!launched) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                        "native first-plate launcher advances while the party stays off its row");
                }
                REQUIRE(launched && pose(&state, 8, 17, 4, 1) &&
                        chain_has(&state, 8, 18, 3, weight) &&
                        dm1cavern_owners(&state, weight) == 1 &&
                        dm1cavern_owners(&state, 0x2405u) == 1 &&
                        dm1cavern_owners(&state, 0x2848u) == 1 && dm1iron_party_alive(&state),
                        "first original plate launches a native fireball with all heroes and objects intact");
                fprintf(stderr, "Map8 normal first plate item%04x T%u pose%d:%d,%d,d%d HP%u/%u/%u owners%d/%d/%d\n",
                    weight, state.world.gameTick, state.world.party.mapIndex,
                    state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                    state.world.party.champions[0].hp.current,
                    state.world.party.champions[1].hp.current,
                    state.world.party.champions[2].hp.current,
                    dm1cavern_owners(&state, weight),
                    dm1cavern_owners(&state, 0x2405u),
                    dm1cavern_owners(&state, 0x2848u));
                if (secondPlate) {
                    int firstActive = 1;
                    for (int wait = 0; wait < 32 && firstActive; wait++) {
                        firstActive = 0;
                        for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                            const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                            firstActive |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                           p->launchedAtTick >= (int)dropTick;
                        }
                        if (firstActive) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                            pose(&state, 8, 17, 4, 1) && dm1iron_party_alive(&state),
                            "first fireball retires while the party waits on the lower approach");
                    }
                    REQUIRE(!firstActive, "first fireball retires before the second plate drop");
                    unsigned short secondWeight = THING_NONE;
                    for (size_t n = 0; n < sizeof(candidates) / sizeof(candidates[0]) && secondWeight == THING_NONE; n++)
                        for (int hero = 0; hero < state.world.party.championCount && secondWeight == THING_NONE; hero++)
                            for (int slot = 0; slot < CHAMPION_SLOT_COUNT; slot++)
                                if (candidates[n] != weight &&
                                    (state.world.party.champions[hero].inventory[slot] & 0x3fffu) == candidates[n] &&
                                    dm1cavern_owners(&state, candidates[n]) == 1) { secondWeight = candidates[n]; break; }
                    int sx = -1, sy = -1, se = -1, si = -1, ss = -1;
                    REQUIRE(secondWeight != THING_NONE &&
                            M11_GameView_ProbeViewportFloorItemCounts(&state, 1, 0, &sx, &sy, &se, &si, &ss) &&
                            sx == 18 && sy == 4 && si == 0 &&
                            state.world.things->sensors[258].sensorType == 1 &&
                            state.world.things->sensors[258].effect == DM1_EFFECT_SET &&
                            dm1gem_retrieve(&state, frame, secondWeight),
                            "ordinary inventory input prepares a distinct original lower-plate weight");
                    M11_GameView_Draw(&state, frame, 320, 200);
                    uint32_t secondDropTick = state.world.gameTick;
                    REQUIRE(dm1heal_click(&state, frame, 120, 133) &&
                            state.world.gameTick == secondDropTick + 1 &&
                            chain_has(&state, 8, 18, 4, secondWeight) &&
                            dm1cavern_owners(&state, secondWeight) == 1 &&
                            M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_LEFT) != M11_GAME_INPUT_IGNORED &&
                            pose(&state, 8, 17, 3, 1) && dm1iron_party_alive(&state),
                            "public second-plate drop and immediate north strafe avoid its fireball row");
                    int secondLaunched = 0;
                    for (int wait = 0; wait < 32 && !secondLaunched && dm1iron_party_alive(&state); wait++) {
                        for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                            const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                            secondLaunched |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                              p->launchedAtTick >= (int)secondDropTick && p->mapY == 4;
                        }
                        if (!secondLaunched) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                            "native lower-plate launcher advances while the party stays off its row");
                    }
                    REQUIRE(secondLaunched && pose(&state, 8, 17, 3, 1) && dm1iron_party_alive(&state) &&
                            chain_has(&state, 8, 18, 3, weight) && chain_has(&state, 8, 18, 4, secondWeight) &&
                            dm1cavern_owners(&state, weight) == 1 &&
                            dm1cavern_owners(&state, secondWeight) == 1 &&
                            dm1cavern_owners(&state, 0x2405u) == 1 &&
                            dm1cavern_owners(&state, 0x2848u) == 1,
                            "second original plate launches its native fireball with all owners intact");
                    fprintf(stderr, "Map8 normal second plate item%04x T%u pose%d:%d,%d,d%d HP%u/%u/%u owners%d/%d/%d/%d\n",
                        secondWeight, state.world.gameTick, state.world.party.mapIndex,
                        state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                        state.world.party.champions[0].hp.current,
                        state.world.party.champions[1].hp.current,
                        state.world.party.champions[2].hp.current,
                        dm1cavern_owners(&state, weight),
                        dm1cavern_owners(&state, secondWeight),
                        dm1cavern_owners(&state, 0x2405u),
                        dm1cavern_owners(&state, 0x2848u));
                    if (thirdPlate) {
                        int lanesBusy = 1;
                        for (int wait = 0; wait < 32 && lanesBusy; wait++) {
                            lanesBusy = 0;
                            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                lanesBusy |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                             p->mapIndex == 8 && (p->mapY == 3 || p->mapY == 4);
                            }
                            for (int row = 0; row < dm1wt_event_rows(&state); row++) {
                                struct TimelineEvent_Compat e;
                                if (!dm1wt_event_at(&state, row, &e) || e.mapIndex != 8) continue;
                                lanesBusy |= e.kind == TIMELINE_EVENT_SQUARE_STATE && e.mapX == 22 &&
                                             (e.mapY == 3 || e.mapY == 4);
                                lanesBusy |= e.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                                             (e.mapY == 3 || e.mapY == 4);
                            }
                            if (lanesBusy) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                                pose(&state, 8, 17, 3, 1) && dm1iron_party_alive(&state),
                                "both native firing rows retire before the third plate approach");
                        }
                        REQUIRE(!lanesBusy, "third plate approach waits for quiet firing rows");
                        unsigned short thirdWeight = THING_NONE;
                        for (size_t n = 0; n < sizeof(candidates) / sizeof(candidates[0]) && thirdWeight == THING_NONE; n++)
                            for (int hero = 0; hero < state.world.party.championCount && thirdWeight == THING_NONE; hero++)
                                for (int slot = 0; slot < CHAMPION_SLOT_COUNT; slot++)
                                    if (candidates[n] != weight && candidates[n] != secondWeight &&
                                        (state.world.party.champions[hero].inventory[slot] & 0x3fffu) == candidates[n] &&
                                        dm1cavern_owners(&state, candidates[n]) == 1) { thirdWeight = candidates[n]; break; }
                        REQUIRE(thirdWeight != THING_NONE &&
                                M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                                pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state),
                                "ordinary east step reaches the first plate with a third carried weight");
                        int tx = -1, ty = -1, te = -1, ti = -1, ts = -1;
                        REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(&state, 1, 0, &tx, &ty, &te, &ti, &ts) &&
                                tx == 19 && ty == 3 && ti == 0 &&
                                state.world.things->sensors[262].sensorType == 1 &&
                                state.world.things->sensors[262].effect == DM1_EFFECT_SET &&
                                dm1gem_retrieve(&state, frame, thirdWeight),
                                "original third plate and distinct carried weight are ready");
                        M11_GameView_Draw(&state, frame, 320, 200);
                        uint32_t thirdDropTick = state.world.gameTick;
                        REQUIRE(dm1heal_click(&state, frame, 120, 133) &&
                                state.world.gameTick == thirdDropTick + 1 &&
                                chain_has(&state, 8, 19, 3, thirdWeight) &&
                                dm1cavern_owners(&state, thirdWeight) == 1 &&
                                M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_RIGHT) != M11_GAME_INPUT_IGNORED &&
                                pose(&state, 8, 18, 4, 1) && dm1iron_party_alive(&state),
                                "public third-plate drop and immediate south strafe avoid its fireball row");
                        int thirdLaunched = 0;
                        for (int wait = 0; wait < 32 && !thirdLaunched && dm1iron_party_alive(&state); wait++) {
                            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                thirdLaunched |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                 p->launchedAtTick >= (int)thirdDropTick && p->mapY == 3;
                            }
                            if (!thirdLaunched) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                                "native third-plate launcher advances while the party stays off its row");
                        }
                        REQUIRE(thirdLaunched && pose(&state, 8, 18, 4, 1) && dm1iron_party_alive(&state) &&
                                chain_has(&state, 8, 18, 3, weight) &&
                                chain_has(&state, 8, 18, 4, secondWeight) &&
                                chain_has(&state, 8, 19, 3, thirdWeight) &&
                                dm1cavern_owners(&state, weight) == 1 &&
                                dm1cavern_owners(&state, secondWeight) == 1 &&
                                dm1cavern_owners(&state, thirdWeight) == 1 &&
                                dm1cavern_owners(&state, 0x2405u) == 1 &&
                                dm1cavern_owners(&state, 0x2848u) == 1,
                                "third original plate launches its native fireball with unique owners alive");
                        fprintf(stderr, "Map8 normal third plate item%04x T%u pose%d:%d,%d,d%d HP%u/%u/%u owners%d/%d/%d/%d/%d\n",
                            thirdWeight, state.world.gameTick, state.world.party.mapIndex,
                            state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                            state.world.party.champions[0].hp.current,
                            state.world.party.champions[1].hp.current,
                            state.world.party.champions[2].hp.current,
                            dm1cavern_owners(&state, weight),
                            dm1cavern_owners(&state, secondWeight),
                            dm1cavern_owners(&state, thirdWeight),
                            dm1cavern_owners(&state, 0x2405u),
                            dm1cavern_owners(&state, 0x2848u));
                        if (fourthPlate) {
                            int lanesBusy = 1;
                            for (int wait = 0; wait < 32 && lanesBusy; wait++) {
                                lanesBusy = 0;
                                for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                    const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                    lanesBusy |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                 p->mapIndex == 8 && (p->mapY == 3 || p->mapY == 4);
                                }
                                for (int row = 0; row < dm1wt_event_rows(&state); row++) {
                                    struct TimelineEvent_Compat e;
                                    if (!dm1wt_event_at(&state, row, &e) || e.mapIndex != 8) continue;
                                    lanesBusy |= e.kind == TIMELINE_EVENT_SQUARE_STATE && e.mapX == 22 &&
                                                 (e.mapY == 3 || e.mapY == 4);
                                    lanesBusy |= e.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                                                 (e.mapY == 3 || e.mapY == 4);
                                }
                                if (lanesBusy) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                                    pose(&state, 8, 18, 4, 1) && dm1iron_party_alive(&state),
                                    "native firing rows retire before the fourth plate pickup");
                            }
                            REQUIRE(!lanesBusy && chain_has(&state, 8, 18, 4, secondWeight) &&
                                    dm1cavern_owners(&state, secondWeight) == 1,
                                    "the distinct second weight remains source-owned on its original plate");
                            REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_IGNORED &&
                                    pose(&state, 8, 17, 4, 1) && dm1cavern_wait_step_gate(&state),
                                    "ordinary west step exposes the original second weight for rendered pickup");
                            M11_GameView_Draw(&state, frame, 320, 200);
                            M11_Dm1FloorItemHostPresentationReceipt pickup;
                            M11_GameView_GetDm1FloorItemHostPresentationReceipt(&pickup);
                            REQUIRE(pickup.valid && pickup.floorItemLane &&
                                    pickup.destinationW > 0 && pickup.destinationH > 0 &&
                                    dm1heal_click(&state, frame,
                                        pickup.destinationX + pickup.destinationW / 2,
                                        pickup.destinationY + pickup.destinationH / 2) &&
                                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == secondWeight &&
                                    !chain_has(&state, 8, 18, 4, secondWeight) &&
                                    dm1cavern_owners(&state, secondWeight) == 1,
                                    "rendered floor pickup uniquely transfers the second weight to the leader hand");
                            REQUIRE(dm1cavern_wait_step_gate(&state) &&
                                    M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                                    pose(&state, 8, 18, 4, 1) && dm1iron_party_alive(&state),
                                    "ordinary east return carries the reclaimed weight to the fourth plate");
                            int fx4 = -1, fy4 = -1, fe4 = -1, fi4 = -1, fs4 = -1;
                            REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(&state, 1, 0,
                                    &fx4, &fy4, &fe4, &fi4, &fs4) && fx4 == 19 && fy4 == 4 && fi4 == 0 &&
                                    state.world.things->sensors[259].sensorType == 1 &&
                                    state.world.things->sensors[259].effect == DM1_EFFECT_SET,
                                    "the empty fourth plate owns its original lower-row launcher sensor");
                            M11_GameView_Draw(&state, frame, 320, 200);
                            uint32_t fourthDropTick = state.world.gameTick;
                            REQUIRE(dm1heal_click(&state, frame, 120, 133) &&
                                    state.world.gameTick == fourthDropTick + 1 &&
                                    chain_has(&state, 8, 19, 4, secondWeight) &&
                                    dm1cavern_owners(&state, secondWeight) == 1 &&
                                    M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_LEFT) != M11_GAME_INPUT_IGNORED &&
                                    pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state),
                                    "public fourth-plate drop and immediate north strafe avoid its fireball row");
                            int fourthLaunched = 0;
                            for (int wait = 0; wait < 32 && !fourthLaunched && dm1iron_party_alive(&state); wait++) {
                                for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                    const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                    fourthLaunched |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                      p->launchedAtTick >= (int)fourthDropTick && p->mapY == 4;
                                }
                                if (!fourthLaunched) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                                    "native fourth-plate launcher advances while the party stays off its row");
                            }
                            REQUIRE(fourthLaunched && pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state) &&
                                    chain_has(&state, 8, 18, 3, weight) &&
                                    chain_has(&state, 8, 19, 3, thirdWeight) &&
                                    chain_has(&state, 8, 19, 4, secondWeight) &&
                                    dm1cavern_owners(&state, weight) == 1 &&
                                    dm1cavern_owners(&state, secondWeight) == 1 &&
                                    dm1cavern_owners(&state, thirdWeight) == 1 &&
                                    dm1cavern_owners(&state, 0x2405u) == 1 &&
                                    dm1cavern_owners(&state, 0x2848u) == 1,
                                    "fourth original plate launches its native fireball after source-owned weight reuse");
                            fprintf(stderr, "Map8 normal fourth plate reused%04x T%u pose%d:%d,%d,d%d HP%u/%u/%u owners%d/%d/%d/%d/%d\n",
                                secondWeight, state.world.gameTick, state.world.party.mapIndex,
                                state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                                state.world.party.champions[0].hp.current,
                                state.world.party.champions[1].hp.current,
                                state.world.party.champions[2].hp.current,
                                dm1cavern_owners(&state, weight),
                                dm1cavern_owners(&state, secondWeight),
                                dm1cavern_owners(&state, thirdWeight),
                                dm1cavern_owners(&state, 0x2405u),
                                dm1cavern_owners(&state, 0x2848u));
                            if (fifthPlate) {
                                int lanesBusy = 1;
                                for (int wait = 0; wait < 32 && lanesBusy; wait++) {
                                    lanesBusy = 0;
                                    for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                        const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                        lanesBusy |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                     p->mapIndex == 8 && (p->mapY == 3 || p->mapY == 4);
                                    }
                                    for (int row = 0; row < dm1wt_event_rows(&state); row++) {
                                        struct TimelineEvent_Compat e;
                                        if (!dm1wt_event_at(&state, row, &e) || e.mapIndex != 8) continue;
                                        lanesBusy |= e.kind == TIMELINE_EVENT_SQUARE_STATE && e.mapX == 22 &&
                                                     (e.mapY == 3 || e.mapY == 4);
                                        lanesBusy |= e.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                                                     (e.mapY == 3 || e.mapY == 4);
                                    }
                                    if (lanesBusy) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                                        pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state),
                                        "both native firing rows retire before fifth-plate pickup");
                                }
                                REQUIRE(!lanesBusy && chain_has(&state, 8, 19, 3, thirdWeight) &&
                                        dm1cavern_owners(&state, thirdWeight) == 1,
                                        "the source-owned third weight remains directly ahead");
                                M11_GameView_Draw(&state, frame, 320, 200);
                                M11_Dm1FloorItemHostPresentationReceipt pickup5;
                                M11_GameView_GetDm1FloorItemHostPresentationReceipt(&pickup5);
                                REQUIRE(pickup5.valid && pickup5.floorItemLane &&
                                        pickup5.destinationW > 0 && pickup5.destinationH > 0 &&
                                        dm1heal_click(&state, frame,
                                            pickup5.destinationX + pickup5.destinationW / 2,
                                            pickup5.destinationY + pickup5.destinationH / 2) &&
                                        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == thirdWeight &&
                                        !chain_has(&state, 8, 19, 3, thirdWeight) &&
                                        dm1cavern_owners(&state, thirdWeight) == 1,
                                        "rendered floor pickup uniquely transfers the third weight to the leader hand");
                                REQUIRE(dm1cavern_wait_step_gate(&state) &&
                                        M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                                        pose(&state, 8, 19, 3, 1) && dm1iron_party_alive(&state),
                                        "ordinary east step carries the reclaimed third weight to the fifth plate");
                                int fx5 = -1, fy5 = -1, fe5 = -1, fi5 = -1, fs5 = -1;
                                REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(&state, 1, 0,
                                        &fx5, &fy5, &fe5, &fi5, &fs5) && fx5 == 20 && fy5 == 3 && fi5 == 0 &&
                                        state.world.things->sensors[263].sensorType == 1 &&
                                        state.world.things->sensors[263].effect == DM1_EFFECT_SET,
                                        "the empty fifth plate owns its original upper-row launcher sensor");
                                M11_GameView_Draw(&state, frame, 320, 200);
                                uint32_t fifthDropTick = state.world.gameTick;
                                REQUIRE(dm1heal_click(&state, frame, 120, 133) &&
                                        state.world.gameTick == fifthDropTick + 1 &&
                                        chain_has(&state, 8, 20, 3, thirdWeight) &&
                                        dm1cavern_owners(&state, thirdWeight) == 1 &&
                                        M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_RIGHT) != M11_GAME_INPUT_IGNORED &&
                                        pose(&state, 8, 19, 4, 1) && dm1iron_party_alive(&state),
                                        "public fifth-plate drop and immediate south strafe avoid its fireball row");
                                int fifthLaunched = 0;
                                for (int wait = 0; wait < 32 && !fifthLaunched && dm1iron_party_alive(&state); wait++) {
                                    for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                        const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                        fifthLaunched |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                         p->launchedAtTick >= (int)fifthDropTick && p->mapY == 3;
                                    }
                                    if (!fifthLaunched) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                                        "native fifth-plate launcher advances while the party stays off its row");
                                }
                                REQUIRE(fifthLaunched && pose(&state, 8, 19, 4, 1) && dm1iron_party_alive(&state) &&
                                        chain_has(&state, 8, 18, 3, weight) &&
                                        chain_has(&state, 8, 19, 4, secondWeight) &&
                                        chain_has(&state, 8, 20, 3, thirdWeight) &&
                                        dm1cavern_owners(&state, weight) == 1 &&
                                        dm1cavern_owners(&state, secondWeight) == 1 &&
                                        dm1cavern_owners(&state, thirdWeight) == 1 &&
                                        dm1cavern_owners(&state, 0x2405u) == 1 &&
                                        dm1cavern_owners(&state, 0x2848u) == 1,
                                        "fifth original plate launches its native fireball after source-owned weight reuse");
                                fprintf(stderr, "Map8 normal fifth plate reused%04x T%u pose%d:%d,%d,d%d HP%u/%u/%u owners%d/%d/%d/%d/%d\n",
                                    thirdWeight, state.world.gameTick, state.world.party.mapIndex,
                                    state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                                    state.world.party.champions[0].hp.current,
                                    state.world.party.champions[1].hp.current,
                                    state.world.party.champions[2].hp.current,
                                    dm1cavern_owners(&state, weight),
                                    dm1cavern_owners(&state, secondWeight),
                                    dm1cavern_owners(&state, thirdWeight),
                                    dm1cavern_owners(&state, 0x2405u),
                                    dm1cavern_owners(&state, 0x2848u));
                                if (sixthPlate) {
                                    int lanesBusy = 1;
                                    for (int wait = 0; wait < 32 && lanesBusy; wait++) {
                                        lanesBusy = 0;
                                        for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                            const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                            lanesBusy |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                         p->mapIndex == 8 && (p->mapY == 3 || p->mapY == 4);
                                        }
                                        for (int row = 0; row < dm1wt_event_rows(&state); row++) {
                                            struct TimelineEvent_Compat e;
                                            if (!dm1wt_event_at(&state, row, &e) || e.mapIndex != 8) continue;
                                            lanesBusy |= e.kind == TIMELINE_EVENT_SQUARE_STATE && e.mapX == 22 &&
                                                         (e.mapY == 3 || e.mapY == 4);
                                            lanesBusy |= e.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                                                         (e.mapY == 3 || e.mapY == 4);
                                        }
                                        if (lanesBusy) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED &&
                                            pose(&state, 8, 19, 4, 1) && dm1iron_party_alive(&state),
                                            "both native firing rows retire before sixth-plate pickup");
                                    }
                                    REQUIRE(!lanesBusy && chain_has(&state, 8, 19, 4, secondWeight) &&
                                            dm1cavern_owners(&state, secondWeight) == 1 &&
                                            M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_IGNORED &&
                                            pose(&state, 8, 18, 4, 1) && dm1cavern_wait_step_gate(&state),
                                            "ordinary west step exposes the source-owned fourth-plate weight");
                                    M11_GameView_Draw(&state, frame, 320, 200);
                                    M11_Dm1FloorItemHostPresentationReceipt pickup6;
                                    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&pickup6);
                                    REQUIRE(pickup6.valid && pickup6.floorItemLane &&
                                            pickup6.destinationW > 0 && pickup6.destinationH > 0 &&
                                            dm1heal_click(&state, frame,
                                                pickup6.destinationX + pickup6.destinationW / 2,
                                                pickup6.destinationY + pickup6.destinationH / 2) &&
                                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == secondWeight &&
                                            !chain_has(&state, 8, 19, 4, secondWeight) &&
                                            dm1cavern_owners(&state, secondWeight) == 1,
                                            "rendered floor pickup uniquely transfers the fourth-plate weight");
                                    REQUIRE(dm1cavern_wait_step_gate(&state) &&
                                            M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                                            pose(&state, 8, 19, 4, 1) && dm1iron_party_alive(&state),
                                            "ordinary east return carries the reclaimed weight to the sixth plate");
                                    int fx6 = -1, fy6 = -1, fe6 = -1, fi6 = -1, fs6 = -1;
                                    REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(&state, 1, 0,
                                            &fx6, &fy6, &fe6, &fi6, &fs6) && fx6 == 20 && fy6 == 4 && fi6 == 0 &&
                                            state.world.things->sensors[260].sensorType == 1 &&
                                            state.world.things->sensors[260].effect == DM1_EFFECT_SET,
                                            "the empty sixth plate owns its original lower-row launcher sensor");
                                    M11_GameView_Draw(&state, frame, 320, 200);
                                    uint32_t sixthDropTick = state.world.gameTick;
                                    REQUIRE(dm1heal_click(&state, frame, 120, 133) &&
                                            state.world.gameTick == sixthDropTick + 1 &&
                                            chain_has(&state, 8, 20, 4, secondWeight) &&
                                            dm1cavern_owners(&state, secondWeight) == 1 &&
                                            M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_IGNORED &&
                                            pose(&state, 8, 18, 4, 1) && dm1iron_party_alive(&state),
                                            "public sixth-plate drop and immediate west step leave its firing line");
                                    int northInput = M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_LEFT);
                                    for (int retry = 0; retry < 3 && northInput != M11_GAME_INPUT_IGNORED &&
                                            !pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state); retry++) {
                                        (void)M11_GameView_AdvanceIdleTick(&state);
                                        if (!pose(&state, 8, 18, 3, 1))
                                            northInput = M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_LEFT);
                                    }
                                    REQUIRE(northInput != M11_GAME_INPUT_IGNORED &&
                                            pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state),
                                            "ordinary north strafe leaves the sixth fireball row alive");
                                    int sixthLaunched = 0;
                                    for (int wait = 0; wait < 32 && !sixthLaunched && dm1iron_party_alive(&state); wait++) {
                                        for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                            const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                            sixthLaunched |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                             p->launchedAtTick >= (int)sixthDropTick && p->mapY == 4;
                                        }
                                        if (!sixthLaunched) REQUIRE(M11_GameView_AdvanceIdleTick(&state) != M11_GAME_INPUT_IGNORED,
                                            "native sixth-plate launcher advances while the party stays off its row");
                                    }
                                    REQUIRE(sixthLaunched && pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state) &&
                                            chain_has(&state, 8, 18, 3, weight) &&
                                            chain_has(&state, 8, 20, 3, thirdWeight) &&
                                            chain_has(&state, 8, 20, 4, secondWeight) &&
                                            dm1cavern_owners(&state, weight) == 1 &&
                                            dm1cavern_owners(&state, secondWeight) == 1 &&
                                            dm1cavern_owners(&state, thirdWeight) == 1 &&
                                            dm1cavern_owners(&state, 0x2405u) == 1 &&
                                            dm1cavern_owners(&state, 0x2848u) == 1,
                                            "sixth original plate launches its native fireball with all heroes and owners intact");
                                    fprintf(stderr, "Map8 normal sixth plate reused%04x T%u pose%d:%d,%d,d%d HP%u/%u/%u owners%d/%d/%d/%d/%d\n",
                                        secondWeight, state.world.gameTick, state.world.party.mapIndex,
                                        state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                                        state.world.party.champions[0].hp.current,
                                        state.world.party.champions[1].hp.current,
                                        state.world.party.champions[2].hp.current,
                                        dm1cavern_owners(&state, weight),
                                        dm1cavern_owners(&state, secondWeight),
                                        dm1cavern_owners(&state, thirdWeight),
                                        dm1cavern_owners(&state, 0x2405u),
                                        dm1cavern_owners(&state, 0x2848u));
                                    if (fieldExit) {
                                        const unsigned short cover = 0x282au;
                                        int lanesBusy = 1;
                                        for (int wait = 0; wait < 32 && lanesBusy; wait++) {
                                            lanesBusy = 0;
                                            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                                const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                                lanesBusy |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                             p->mapIndex == 8 && (p->mapY == 3 || p->mapY == 4);
                                            }
                                            for (int row = 0; row < dm1wt_event_rows(&state); row++) {
                                                struct TimelineEvent_Compat e;
                                                if (!dm1wt_event_at(&state, row, &e) || e.mapIndex != 8) continue;
                                                lanesBusy |= e.kind == TIMELINE_EVENT_SQUARE_STATE && e.mapX == 22 &&
                                                             (e.mapY == 3 || e.mapY == 4);
                                                lanesBusy |= e.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                                                             (e.mapY == 3 || e.mapY == 4);
                                            }
                                            if (lanesBusy) {
                                                (void)M11_GameView_AdvanceIdleTick(&state);
                                                REQUIRE(pose(&state, 8, 18, 3, 1) && dm1iron_party_alive(&state),
                                                    "the last lower fireball retires while the party waits above it");
                                            }
                                        }
                                        REQUIRE(!lanesBusy, "both source firing rows are quiet before cover inventory input");
                                        int coverHero = -1, coverSlot = -1, carried = 0;
                                        for (int hero = 0; hero < state.world.party.championCount; hero++)
                                            for (int slot = 0; slot < CHAMPION_SLOT_COUNT; slot++)
                                                if ((state.world.party.champions[hero].inventory[slot] & 0x3fffu) == cover) {
                                                    carried++; coverHero = hero; coverSlot = slot;
                                                }
                                        REQUIRE(carried == 1 && dm1cavern_owners(&state, cover) == 1 &&
                                                coverHero >= 0 && dm1cavern_wait_step_gate(&state) &&
                                                dm1heal_open_inventory(&state, frame, coverHero) &&
                                                dm1heal_click_slot(&state, frame, coverSlot) &&
                                                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == cover &&
                                                dm1heal_close_inventory(&state, frame, coverHero),
                                                "ordinary inventory UI retrieves the unique original carried cover item");
                                        int cx = -1, cy = -1, ce = -1, ci = -1, cs = -1;
                                        REQUIRE(M11_GameView_ProbeViewportFloorItemCounts(&state, 1, 0,
                                                &cx, &cy, &ce, &ci, &cs) && cx == 19 && cy == 3 && ci == 0 &&
                                                state.world.things->sensors[262].sensorType == 1 &&
                                                state.world.things->sensors[262].effect == DM1_EFFECT_SET,
                                                "the former third plate is empty before source-owned cover drop");
                                        M11_GameView_Draw(&state, frame, 320, 200);
                                        uint32_t coverTick = state.world.gameTick;
                                        REQUIRE(dm1heal_click(&state, frame, 120, 133) &&
                                                state.world.gameTick == coverTick + 1 &&
                                                chain_has(&state, 8, 19, 3, cover) &&
                                                dm1cavern_owners(&state, cover) == 1 &&
                                                M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_IGNORED &&
                                                pose(&state, 8, 17, 3, 1) && dm1iron_party_alive(&state),
                                                "public cover drop and west step leave the upper firing row");
                                        int southInput = M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_RIGHT);
                                        for (int retry = 0; retry < 3 && southInput != M11_GAME_INPUT_IGNORED &&
                                                !pose(&state, 8, 17, 4, 1) && dm1iron_party_alive(&state); retry++) {
                                            (void)M11_GameView_AdvanceIdleTick(&state);
                                            if (!pose(&state, 8, 17, 4, 1))
                                                southInput = M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_RIGHT);
                                        }
                                        REQUIRE(southInput != M11_GAME_INPUT_IGNORED &&
                                                pose(&state, 8, 17, 4, 1) && dm1iron_party_alive(&state),
                                                "ordinary south strafe avoids the new upper fireball");
                                        lanesBusy = 1;
                                        for (int wait = 0; wait < 32 && lanesBusy; wait++) {
                                            lanesBusy = 0;
                                            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; slot++) {
                                                const struct ProjectileInstance_Compat *p = &state.world.projectiles.entries[slot];
                                                lanesBusy |= p->reserved3 && p->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                                                             p->mapIndex == 8 && (p->mapY == 3 || p->mapY == 4);
                                            }
                                            for (int row = 0; row < dm1wt_event_rows(&state); row++) {
                                                struct TimelineEvent_Compat e;
                                                if (!dm1wt_event_at(&state, row, &e) || e.mapIndex != 8) continue;
                                                lanesBusy |= e.kind == TIMELINE_EVENT_SQUARE_STATE && e.mapX == 22 &&
                                                             (e.mapY == 3 || e.mapY == 4);
                                                lanesBusy |= e.kind == TIMELINE_EVENT_PROJECTILE_MOVE &&
                                                             (e.mapY == 3 || e.mapY == 4);
                                            }
                                            if (lanesBusy) {
                                                (void)M11_GameView_AdvanceIdleTick(&state);
                                                REQUIRE(pose(&state, 8, 17, 4, 1) && dm1iron_party_alive(&state),
                                                    "both native fireball rows retire while the party waits off lane");
                                            }
                                        }
                                        REQUIRE(!lanesBusy && chain_has(&state, 8, 18, 3, weight) &&
                                                chain_has(&state, 8, 19, 3, cover) &&
                                                chain_has(&state, 8, 20, 3, thirdWeight),
                                                "the quiet upper crossing has original weights on all three source plates");
                                        REQUIRE(dm1fd_walk_to_square(&state, 8, 17, 3) &&
                                                dm1fd_walk_to_square(&state, 8, 21, 3) &&
                                                state.world.party.mapIndex == 8 &&
                                                state.world.party.mapX == 21 && state.world.party.mapY == 3 &&
                                                dm1iron_party_alive(&state) &&
                                                dm1cavern_owners(&state, weight) == 1 &&
                                                dm1cavern_owners(&state, secondWeight) == 1 &&
                                                dm1cavern_owners(&state, thirdWeight) == 1 &&
                                                dm1cavern_owners(&state, cover) == 1 &&
                                                dm1cavern_owners(&state, 0x2405u) == 1 &&
                                                dm1cavern_owners(&state, 0x2848u) == 1,
                                                "ordinary movement crosses the spent fireball field with all unique owners alive");
                                        fprintf(stderr, "Map8 normal field exit T%u pose%d:%d,%d,d%d HP%u/%u/%u owners%d/%d/%d/%d/%d/%d\n",
                                            state.world.gameTick, state.world.party.mapIndex,
                                            state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                                            state.world.party.champions[0].hp.current,
                                            state.world.party.champions[1].hp.current,
                                            state.world.party.champions[2].hp.current,
                                            dm1cavern_owners(&state, weight),
                                            dm1cavern_owners(&state, secondWeight),
                                            dm1cavern_owners(&state, thirdWeight),
                                            dm1cavern_owners(&state, cover),
                                            dm1cavern_owners(&state, 0x2405u),
                                            dm1cavern_owners(&state, 0x2848u));
                                        if (nwFireball)
                                            REQUIRE(dm1nw_first_fireball(&state, frame, weight, secondWeight,
                                                thirdWeight, cover),
                                                "source-paid public NW corridor Fireball hits original group75");
                                    }
                                }
                            }
                        }
                    }
                }
            }
            fprintf(stderr, "Map8 normal direct plate entry T%u->%u pose%d:%d,%d,d%d HP%u/%u/%u WUUFmana%u->%u chestOwner%d gemOwner%d\n",
                start, state.world.gameTick, state.world.party.mapIndex,
                state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                state.world.party.champions[0].hp.current,
                state.world.party.champions[1].hp.current,
                state.world.party.champions[2].hp.current,
                mana, state.world.party.champions[2].mana.current,
                dm1cavern_owners(&state, 0x2405u),
                dm1cavern_owners(&state, 0x2848u));
        }
        if (returned) {
            unsigned start = state.world.gameTick;
            REQUIRE(pose(&state, 9, 12, 0, 2) && dm1cavern_face(&state, 0) &&
                    dm1cavern_wait_step_gate(&state) &&
                    M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) != M11_GAME_INPUT_IGNORED &&
                    pose(&state, 8, 10, 4, 0) && dm1iron_party_alive(&state),
                    "public reciprocal stair input returns the living original party to map8");
            fprintf(stderr, "Map9 normal reciprocal return T%u->%u pose%d:%d,%d,d%d HP%u/%u/%u chestOwner%d gemOwner%d\n",
                start, state.world.gameTick, state.world.party.mapIndex,
                state.world.party.mapX, state.world.party.mapY, state.world.party.direction,
                state.world.party.champions[0].hp.current,
                state.world.party.champions[1].hp.current,
                state.world.party.champions[2].hp.current,
                dm1cavern_owners(&state, 0x2405u),
                dm1cavern_owners(&state, 0x2848u));
        }
        int verified = normal && strcmp(normal, "1") == 0 &&
            (directPlate ? ((nwCross ? ((getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_WEST_ONLY") ?
                                      (pose(&state, 8, 6, 0, 3) && state.world.gameTick == 34813 &&
                                       state.world.party.champions[0].hp.current == 13) :
                                      pose(&state, 8, 8, 0, 3)) &&
                                      state.world.things->groups[75].health[0] == 172) :
                             nwThrow ? pose(&state, 8, 9, 0, 3) &&
                                      state.world.things->groups[75].health[0] == 172 :
                             nwFireball ? pose(&state, 8, 9, 0, 3) &&
                                         state.world.things->groups[75].health[0] == 173 :
                             fieldExit ? (state.world.party.mapIndex == 8 &&
                                          state.world.party.mapX == 21 && state.world.party.mapY == 3) :
                             sixthPlate ? pose(&state, 8, 18, 3, 1) :
                             fifthPlate ? pose(&state, 8, 19, 4, 1) :
                             fourthPlate ? pose(&state, 8, 18, 3, 1) :
                             thirdPlate ? pose(&state, 8, 18, 4, 1) :
                             secondPlate ? pose(&state, 8, 17, 3, 1) :
                             firstPlate ? pose(&state, 8, 17, 4, 1) : pose(&state, 8, 16, 3, 0)) &&
                            dm1cavern_owners(&state, 0x2405u) == 1 &&
                            dm1cavern_owners(&state, 0x2848u) == 1) :
             returned ? (pose(&state, 8, 10, 4, 0) &&
                         dm1cavern_owners(&state, 0x2405u) == 1 &&
                         dm1cavern_owners(&state, 0x2848u) == 1 &&
                         (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2848u) :
             directMap9 ? (map9 && pose(&state, 9, 12, 0, 2) &&
                           getenv("FIRESTAFF_TEST_DM1_MAP8_DOOR122_NATIVE_ROUTE") &&
                           state.world.things->sensors[252].sensorType != 0 &&
                           state.world.things->sensors[253].sensorType != 0) :
             map9 ? (pose(&state, 9, 12, 0, 2) &&
                     dm1cavern_owners(&state, 0x2405u) == 1 &&
                     dm1cavern_owners(&state, 0x2848u) == 1 &&
                     (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2848u) :
             door98 ? (pose(&state, 8, 9, 9, 0) &&
                       state.world.things->sensors[253].sensorType == 0 &&
                       (state.world.dungeon->tiles[8].squareData[
                            9 * state.world.dungeon->maps[8].height + 8] & 7) == 0 &&
                       dm1cavern_owners(&state, 0x2848u) == 1 &&
                       (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2848u) :
             gem ? (pose(&state, 8, 9, 7, 0) &&
                    state.world.things->sensors[252].sensorType == 0 &&
                    dm1cavern_owners(&state, 0x2405u) == 1 &&
                    dm1cavern_owners(&state, 0x2848u) == 1 &&
                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2848u) :
             chest ? (pose(&state, 8, 9, 7, 0) &&
                      state.world.things->sensors[252].sensorType == 0 &&
                      !chain_has(&state, 8, 9, 7, 0x2405u) &&
                      dm1cavern_owners(&state, 0x2405u) == 1 &&
                      (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2405u) :
             sensor ? (pose(&state, 8, 9, 11, 2) &&
                       state.world.things->sensors[252].sensorType == 0 &&
                       chain_has(&state, 8, 9, 7, 0x2405u) &&
                       dm1cavern_owners(&state, 0x2405u) == 1) :
                      pose(&state, 8, 8, 12, 3)) &&
            dm1iron_party_alive(&state) &&
            (door122 & 7) == 0 && (door132 & 7) == 0 &&
            dm1cavern_owners(&state, 0x1c0d) == 1 &&
            dm1fd_inventory_has_thing(&state, 0x1c0d);
        fprintf(stderr, "Map8 normal Door132 endpoint T%u pose%d,%d,d%d HP%u/%u/%u Door122=%d Door132=%d scrollOwner%d\n",
            state.world.gameTick, state.world.party.mapX, state.world.party.mapY,
            state.world.party.direction, state.world.party.champions[0].hp.current,
            state.world.party.champions[1].hp.current, state.world.party.champions[2].hp.current,
            door122 & 7, door132 & 7, dm1cavern_owners(&state, 0x1c0d));
        puts(nwCross ? (verified ? "PASS normal-resource PC34 NW guarded crossing" :
                                 "FAIL normal-resource PC34 NW guarded crossing") :
             nwThrow ? (verified ? "PASS normal-resource PC34 NW throwing star" :
                                 "FAIL normal-resource PC34 NW throwing star") :
             nwFireball ? (verified ? "PASS normal-resource PC34 NW first Fireball" :
                                    "FAIL normal-resource PC34 NW first Fireball") :
             fieldExit ? (verified ? "PASS normal-resource PC34 six-plate field exit" :
                                   "FAIL normal-resource PC34 six-plate field exit") :
             sixthPlate ? (verified ? "PASS normal-resource PC34 sixth plate fireball" :
                                     "FAIL normal-resource PC34 sixth plate fireball") :
             fifthPlate ? (verified ? "PASS normal-resource PC34 fifth plate fireball" :
                                     "FAIL normal-resource PC34 fifth plate fireball") :
             fourthPlate ? (verified ? "PASS normal-resource PC34 fourth plate fireball" :
                                      "FAIL normal-resource PC34 fourth plate fireball") :
             thirdPlate ? (verified ? "PASS normal-resource PC34 third plate fireball" :
                                     "FAIL normal-resource PC34 third plate fireball") :
             secondPlate ? (verified ? "PASS normal-resource PC34 second plate fireball" :
                                      "FAIL normal-resource PC34 second plate fireball") :
             firstPlate ? (verified ? "PASS normal-resource PC34 first plate fireball" :
                                     "FAIL normal-resource PC34 first plate fireball") :
             directPlate ? (verified ? "PASS normal-resource PC34 direct six-plate entry" :
                                       "FAIL normal-resource PC34 direct six-plate entry") :
             returned ? (verified ? "PASS normal-resource PC34 reciprocal map8 return" :
                                   "FAIL normal-resource PC34 reciprocal map8 return") :
             directMap9 ? (verified ? "PASS normal-resource PC34 direct map9 stair arrival without gem" :
                                      "FAIL normal-resource PC34 direct map9 stair arrival without gem") :
             map9 ? (verified ? "PASS normal-resource PC34 native map9 stair arrival" :
                                "FAIL normal-resource PC34 native map9 stair arrival") :
             door98 ? (verified ? "PASS normal-resource PC34 map8 Door98 Gem crossing" :
                                  "FAIL normal-resource PC34 map8 Door98 Gem crossing") :
             gem ? (verified ? "PASS normal-resource PC34 map8 Green Gem extraction" :
                               "FAIL normal-resource PC34 map8 Green Gem extraction") :
             chest ? (verified ? "PASS normal-resource PC34 map8 original chest pickup" :
                                 "FAIL normal-resource PC34 map8 original chest pickup") :
             sensor ? (verified ? "PASS normal-resource PC34 map8 chest sensor252" :
                                  "FAIL normal-resource PC34 map8 chest sensor252") :
                      (verified ? "PASS normal-resource PC34 map8 Door122 and Door132" :
                                  "FAIL normal-resource PC34 map8 Door122 and Door132"));
        M11_GameView_Shutdown(&state);
        return verified ? 0 : 1;
    }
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
            REQUIRE(dm1fd_wait_out_of_reach(&state, 8, 57) &&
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
        int savedHealth = state.world.things->groups[57].health[0];
        const int maxAxeAttempts =
            getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_LONG") ? 160 : 10;
/* The Ruster may step away between the turn and the blow. */
#define RUSTER_TRY_AGAIN { \
    REQUIRE(dm1fd_test_refill_idle_tick(&state), \
            "the party waits a moment for the Ruster to come back"); \
    continue; }
        for (int attempt = 2; attempt <= maxAxeAttempts &&
             state.world.things->groups[57].health[0] > 0; ++attempt) {
            int currentMap = locate_group(&state, 57, &gx, &gy, NULL);
            if (currentMap != 8) break;
            if (state.world.things->groups[57].health[0] + 40 <= savedHealth) {
                savedHealth = state.world.things->groups[57].health[0];
                (void)dm1retry_checkpoint(&state, "at the Ruster", 8, 1);
            }
            for (int tick = 0; tick < 96 && state.actionDisabledTicks[1] > 0; ++tick)
                REQUIRE(dm1fd_wait_out_of_reach(&state, 8, 57),
                        "test refill keeps the party alive while native Axe cooldown and Ruster AI advance");
            if (abs(gx - state.world.party.mapX) +
                    abs(gy - state.world.party.mapY) != 1 &&
                !dm1fd_pursue_group_with_test_refill(&state, 8, 57)) RUSTER_TRY_AGAIN
            currentMap = locate_group(&state, 57, &gx, &gy, NULL);
            if (currentMap != 8 ||
                abs(gx - state.world.party.mapX) +
                    abs(gy - state.world.party.mapY) != 1) RUSTER_TRY_AGAIN
            int facing = gx > state.world.party.mapX ? 1 :
                gx < state.world.party.mapX ? 3 :
                gy > state.world.party.mapY ? 2 : 0;
            if (!dm1fd_face_with_test_refill(&state, facing)) RUSTER_TRY_AGAIN
            M11_GameView_Draw(&state, frame, 320, 200);
            row = -1;
            memset(actions, 255, sizeof(actions));
            if (!M11_GameView_GetV1ActionIconCellZone(1, &ax, &ay, &aw, &ah) ||
                !dm1heal_click(&state, frame, ax + aw / 2, ay + ah / 2) ||
                !M11_GameView_GetActingActionIndices(&state, actions)) RUSTER_TRY_AGAIN
            for (int i = 0; i < 3; ++i)
                if (actions[i] == DM1_ACTION_MELEE) { row = i; break; }
            if (row < 0)
                for (int i = 0; i < 3; ++i)
                    if (actions[i] == DM1_ACTION_CHOP) { row = i; break; }
            if (row < 0)
                for (int i = 0; i < 3; ++i)
                    if (actions[i] == DM1_ACTION_SWING) { row = i; break; }
            if (row < 0 || !M11_GameView_GetV1ActionMenuRowZone(row, &ax, &ay, &aw, &ah)) RUSTER_TRY_AGAIN
            before = state.world.things->groups[57].health[0];
            receiptCursor = state.world.dm1RuntimeEventSequence;
            if (!dm1heal_click(&state, frame, ax + aw / 2, ay + ah / 2) ||
                state.actionDisabledTicks[1] == 0) RUSTER_TRY_AGAIN
            for (int tick = 0; tick < 24 &&
                 state.world.things->groups[57].health[0] == before; ++tick)
                REQUIRE(dm1fd_wait_out_of_reach(&state, 8, 57),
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
        }
#undef RUSTER_TRY_AGAIN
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
                if (dm1heal_click_wall(&state, frame)) {
                    REQUIRE(dm1fd_test_refill_idle_tick(&state) &&
                            dm1fd_test_refill_idle_tick(&state),
                            "sensor424's original delayed effect advances");
                    if ((*bWall & 4u) != 0) { bOpened = 1; break; }
                }
            }
            REQUIRE(bOpened,
                    "ordinary movement and sensor424 open the original candidate-B fakewall after Ruster combat");
            int reachedSpinnerApproach;
            if (dm1fd_live_route_play() &&
                !dm1fd_plan_square(&state, 8, 2, 30, NULL, 0)) {
                int previousHunt = dm1fd_tomb_return_hunt;
                fprintf(stderr, "ARENA_CONTINUATION spinner blocker%d pose%d,%d,d%d\n",
                    dm1fd_report_square_route_blockers(&state, 8, 2, 30),
                    state.world.party.mapX, state.world.party.mapY, state.world.party.direction);
                REQUIRE(dm1wt_poison(&state),
                    "all original heroes remain alive before the optional earlier survival assist");
                for (int hero = 0; hero < state.world.party.championCount; ++hero) {
                    struct ChampionState_Compat *champion = &state.world.party.champions[hero];
                    if (dm1fd_test_resource_assists_enabled() &&
                        champion->present && champion->hp.maximum < 2000) {
                        fprintf(stderr, "ARENA_CONTINUATION test-survival hero%d HPmax%u->2000\n",
                            hero, champion->hp.maximum);
                        dm1fd_zero_hp_before_assist_for_test(&state,"spinner-HPmax",hero);
                        champion->hp.maximum = 2000;
                    }
                }
                refill_party_for_test(&state);
                dm1fd_tomb_return_hunt = 1;
                reachedSpinnerApproach = dm1fd_walk_with_native_route_combat(
                    &state, frame, 8, 3, 30);
                dm1fd_tomb_return_hunt = previousHunt;
            } else {
                reachedSpinnerApproach = dm1fd_plan_square(&state, 8, 2, 30, NULL, 0) &&
                    dm1fd_walk_to_square_with_test_refill(&state, 8, 3, 30);
            }
            if (reachedSpinnerApproach) {
                /* The native Pain Rat is physically on Spinner C's square in
                 * the full campaign. Clear only that live blocker with the
                 * existing real projectile/death receipt, then step onto the
                 * original spinner using its ordinary movement input. */
                for (int attempt = 0; attempt < 8; ++attempt) {
                    int blocker = dm1m4_group(&state, 8, 2, 30);
                    if (blocker < 0) break;
                    struct DungeonGroup_Compat *group = &state.world.things->groups[blocker];
                    REQUIRE(group->creatureType == CREATURE_TYPE_PAIN_RAT && group->health[0] > 0 &&
                            dm1cavern_owners(&state, (unsigned short)(0x1000 | blocker)) == 1 &&
                            dm1fd_kill_group_with_practiced_fireball(&state, frame, 8, blocker) &&
                            !group->health[0],
                            "the live original spinner-square Pain Rat is defeated by real source spell input");
                }
            }
            int spinnerCReachable = dm1fd_plan_square(&state, 8, 2, 30, NULL, 0);
            if (!reachedSpinnerApproach || !spinnerCReachable) {
                fprintf(stderr,"LEVEL9 spinner-C no-reach approach%d planC%d pose%d:%d,%d,d%d GT%u\n",
                    reachedSpinnerApproach,spinnerCReachable,state.world.party.mapIndex,
                    state.world.party.mapX,state.world.party.mapY,state.world.party.direction,state.world.gameTick);
                for(int gi=0;gi<state.world.things->groupCount;gi++)if(state.world.things->groups[gi].health[0]){
                    int gx=-1,gy=-1;if(locate_group(&state,gi,&gx,&gy,NULL)==8)
                        fprintf(stderr,"LEVEL9 spinner-C live group%d type%d at%d,%d HP%u\n",gi,
                            state.world.things->groups[gi].creatureType,gx,gy,state.world.things->groups[gi].health[0]);
                }
            }
            REQUIRE(reachedSpinnerApproach && spinnerCReachable &&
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
                REQUIRE(dm1heal_click_wall(&state, frame),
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
                if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN")) {
                    /* Door98 requires the gem before the east stair is reachable.
                     * Take it from the chest before opening the pit, then use
                     * the original upper pit to deliver it to sensor253. */
                    /* The chest is sealed behind Door98. Reach its square
                     * through the upper pit without opening the E pit. */
                    if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) != THING_NONE)
                        REQUIRE(dm1gem_store(&state, frame),
                            "ordinary inventory input frees the leader hand for the chest");
                    REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 8, 11, 12) &&
                            dm1fd_face_with_test_refill(&state, 0) &&
                            dm1fd_step_forward_when_clear(&state, 7, 3, 5, 0),
                        "ordinary stair input returns to the upper pit level");
                    REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 7, 1, 2) &&
                            dm1fd_face_with_test_refill(&state, 0),
                        "ordinary movement reaches the upper pit");
                    for (int wait = 0; wait < 64 &&
                         (state.dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                          state.dm1V1MovementPipeline.projectileDisabledMovementTicks > 0); ++wait)
                        REQUIRE(dm1fd_test_refill_idle_tick(&state), "upper pit movement cooldown expires");
                    REQUIRE(dm1fd_step_forward_when_clear(&state, 8, 9, 7, 0),
                        "ordinary movement falls onto the original chest square");
                    /* Other original floor objects can be above the chest
                     * in the same square's chain. Pick and store each through
                     * normal input until the chest becomes the pile top. */
                    for (int item = 0; item < 16; ++item) {
                        M11_GameView_Draw(&state, frame, 320, 200);
                        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_PICKUP_ITEM) !=
                                    M11_GAME_INPUT_IGNORED,
                            "ordinary floor input removes the visible pile top");
                        unsigned short held = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state);
                        if ((held & 0x3fffu) == 0x2405u) break;
                        REQUIRE(held != THING_NONE && dm1gem_store(&state, frame),
                            "ordinary inventory input stores the object above the chest");
                    }
                    REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) &
                                0x3fffu) == 0x2405u,
                        "ordinary floor input picks up the original chest");
                    if (state.inventoryPanelActive)
                        REQUIRE(dm1heal_close_inventory(&state, frame,
                                    state.dm1InventoryChampionOrdinal - 1),
                            "close the prior inventory panel");
                    if (state.world.party.champions[0].inventory[
                            CHAMPION_SLOT_ACTION_HAND] != THING_NONE) {
                        REQUIRE(dm1heal_open_inventory(&state, frame, 0) &&
                                dm1heal_click_slot(&state, frame, CHAMPION_SLOT_ACTION_HAND) &&
                                dm1gem_store(&state, frame),
                            "ordinary inventory input clears the action hand");
                    }
                    int chestPanelOpen = dm1heal_open_inventory(&state, frame, 0);
                    /* Clearing an occupied hand above already swapped the chest
                     * into it (F0302); a second click would take it back. */
                    int chestHandClick1 = chestPanelOpen &&
                        ((state.world.party.champions[0].inventory[
                              CHAMPION_SLOT_ACTION_HAND] & 0x3fffu) == 0x2405u ||
                         dm1heal_click_slot(&state, frame,
                             CHAMPION_SLOT_ACTION_HAND));
                    int chestHandClick2 = chestHandClick1 && state.v1OpenChestSlotsValid &&
                        (state.v1OpenChestThing & 0x3fffu) == 0x2405u;
                    if (!chestPanelOpen || !chestHandClick1 || !chestHandClick2 ||
                        !state.v1OpenChestSlotsValid)
                        fprintf(stderr,"CAMPAIGN_E chest-open input panel%d click1%d click2%d chestPanel%d held%04x action%04x valid%d owner%d tick%u\n",
                            chestPanelOpen,chestHandClick1,chestHandClick2,state.inventoryPanelActive,
                            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                            state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND],
                            state.v1OpenChestSlotsValid,dm1cavern_owners(&state,0x2405),state.world.gameTick);
                    REQUIRE(chestPanelOpen && chestHandClick1 && chestHandClick2 &&
                            state.v1OpenChestSlotsValid,
                        "ordinary inventory input opens the original chest");
                    int slot = -1;
                    for (int n = 0; n < 8; ++n)
                        if ((state.v1OpenChestSlots[n] & 0x3fffu) == 0x2848u) slot = n;
                    int x = 0, y = 0, w = 0, h = 0;
                    REQUIRE(slot >= 0 && M11_GameView_GetV1ChestSlotBoxZone(slot, &x, &y, &w, &h) &&
                            dm1heal_click(&state, frame, x + w / 2, 33 + y + h / 2) &&
                            dm1heal_close_inventory(&state, frame, 0) &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2848u &&
                            dm1cavern_owners(&state, 0x2848u) == 1,
                        "ordinary chest input extracts the unique Green Gem");
                    REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_DROP_ITEM) != M11_GAME_INPUT_IGNORED &&
                            chain_has(&state, 8, 9, 7, 0x2848u) &&
                            state.world.things->sensors[253].sensorType == 0,
                        "ordinary floor drop activates the Green Gem sensor");
                    for (int tick = 0; tick < 16 &&
                         (state.world.dungeon->tiles[8].squareData[
                            9 * state.world.dungeon->maps[8].height + 8] & 7u); ++tick)
                        REQUIRE(dm1fd_test_refill_idle_tick(&state), "native Door98 event advances");
                    REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_PICKUP_ITEM) != M11_GAME_INPUT_IGNORED &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) & 0x3fffu) == 0x2848u &&
                            (state.world.dungeon->tiles[8].squareData[
                                9 * state.world.dungeon->maps[8].height + 8] & 7u) == 0,
                        "ordinary floor input retrieves the gem after Door98 opens");
                    REQUIRE(dm1fd_walk_with_native_route_combat(&state, frame, 8, 9, 9) &&
                            dm1fd_face_with_test_refill(&state, 0),
                        "ordinary movement crosses the opened Door98");
                    goto campaign_gem_return_endpoint;
                }
                unsigned char *eGemPit = &state.world.dungeon->tiles[8].squareData[
                    9 * state.world.dungeon->maps[8].height + 7];
                REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 8, 10, 9) &&
                        dm1fd_face_with_test_refill(&state, 0),
                        "ordinary campaign movement reaches the south face of E's original pit button");
                M11_GameView_Draw(&state, frame, 320, 200);
                REQUIRE((*eGemPit & 8u) == 0 &&
                        dm1heal_click_wall(&state, frame),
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
                if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") &&
                    getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE")) {
                    REQUIRE(dm1fd_face_with_test_refill(&state, 0) &&
                            dm1heal_click_wall(&state, frame),
                        "ordinary second E-lever input closes the landing pit for the later Green Gem throw");
                    for (int tick = 0; tick < 16 && (*eGemPit & 8u); ++tick)
                        REQUIRE(dm1fd_test_refill_idle_tick(&state),
                            "native second E-lever event closes the Green Gem landing pit");
                    REQUIRE((*eGemPit & 8u) == 0,
                        "the joined campaign leaves E with its Green Gem landing pit closed");
                }
                REQUIRE(dm1fd_walk_to_square_with_test_refill(&state, 8, 10, 4) &&
                        dm1fd_face_with_test_refill(&state, 2),
                        "ordinary campaign movement reaches the east stair after dropping the chest");
                REQUIRE((dm1fd_live_route_play()
                            ? dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP)
                            : M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
                                M11_GAME_INPUT_IGNORED) &&
                        pose(&state, 9, 12, 0, 2) && dm1wt_poison(&state),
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
                    if (dm1fd_live_route_play()) {
                        fprintf(stderr, "TOMB_F_RETURN_WAIT tick%u disabled%d/%d\n",
                            state.world.gameTick,
                            state.dm1V1MovementPipeline.disabledMovementTicks,
                            state.dm1V1MovementPipeline.projectileDisabledMovementTicks);
                        for (int wait = 0; wait < 64 &&
                             (state.dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                              state.dm1V1MovementPipeline.projectileDisabledMovementTicks > 0);
                             ++wait)
                            REQUIRE(dm1fd_test_refill_idle_tick(&state),
                                "native cooldown expires before the carried-Gem F stair input");
                    }
                    uint32_t fReturnTick = state.world.gameTick;
                    REQUIRE((dm1fd_live_route_play()
                                ? dm1fd_input_with_test_refill(&state, M12_MENU_INPUT_UP)
                                : M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
                                    M11_GAME_INPUT_IGNORED) &&
                            state.world.gameTick == fReturnTick + 1u &&
                            state.world.party.mapIndex == 8 &&
                            state.world.party.mapX == 10 &&
                            state.world.party.mapY == 5 &&
                            (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                &state) & 0x3fffu) == 0x2848u,
                            "the continuous campaign returns up original F with the Green Gem");
campaign_gem_return_endpoint:
                    ;
                    if (!dm1fd_inventory_has_thing(&state, 0x28feu)) {
                        int raX=-1,raY=-1;
                        REQUIRE(dm1cavern_owners(&state,0x28feu)==1&&
                                find_floor_thing(&state,8,0x28feu,&raX,&raY),
                                "a dropped original Ra key keeps one live floor owner on the reached Level 9 map");
                        if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state)!=THING_NONE)
                            REQUIRE(dm1gem_store(&state,frame),
                                "ordinary inventory storage frees the leader hand before recovering the original Ra");
                        REQUIRE(dm1fd_recover_floor_item(&state,frame,8,0x28feu)&&
                                dm1fd_inventory_has_thing(&state,0x28feu)&&
                                dm1cavern_owners(&state,0x28feu)==1,
                                "ordinary movement and pickup recover the authentic dropped Ra key");
                        REQUIRE(dm1fd_walk_with_native_route_combat(&state,frame,8,9,9)&&
                                dm1fd_face_with_test_refill(&state,0),
                                "ordinary combat-aware movement and turning return with Green Gem and Ra to the native E landing");
                    }
                    gemReturnEndpointVerified =
                        (pose(&state, 8, 10, 5, 0) ||
                         (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") &&
                          pose(&state, 8, 9, 9, 0) &&
                          state.world.things->sensors[253].sensorType == 0)) &&
                        dm1cavern_owners(&state, 0x2848u) == 1 &&
                        dm1cavern_owners(&state, 0x28feu) == 1 &&
                        dm1fd_inventory_has_thing(&state, 0x28feu);
                    if (!gemReturnEndpointVerified)
                        fprintf(stderr,"GEM_RETURN evidence pose10,5%d pose9,9%d sensor253%d GemOwners%d RaOwners%d RaInInventory%d RaHand%04x\n",
                            pose(&state,8,10,5,0),pose(&state,8,9,9,0),state.world.things->sensors[253].sensorType,
                            dm1cavern_owners(&state,0x2848u),dm1cavern_owners(&state,0x28feu),
                            dm1fd_inventory_has_thing(&state,0x28feu),DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state));
                    if (!dm1fd_inventory_has_thing(&state,0x28feu)) {
                        for(int map=0;map<state.world.dungeon->header.mapCount;map++) {
                            int fx=-1,fy=-1;if(find_floor_thing(&state,map,0x28feu,&fx,&fy))
                                fprintf(stderr,"GEM_RETURN Ra floor map%d:%d,%d\n",map,fx,fy);
                        }
                        for(int ci=0;ci<state.world.things->containerCount;ci++)
                            if((state.world.things->containers[ci].slot&0x3fffu)==0x28feu)
                                fprintf(stderr,"GEM_RETURN Ra container%d\n",ci);
                        for(int gi=0;gi<state.world.things->groupCount;gi++)
                            if((state.world.things->groups[gi].slot&0x3fffu)==0x28feu)
                                fprintf(stderr,"GEM_RETURN Ra group%d\n",gi);
                    }
                    REQUIRE(gemReturnEndpointVerified,
                            "GEM_RETURN ends at map8 10,5 facing north with the Green Gem and the original Ra uniquely owned");
                    if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE")) {
                        /* Authorized test-only survival assistance. Retain the
                         * real party, inventory, skills, poison and positions. */
                        for (int hero = 0; hero < state.world.party.championCount; ++hero) {
                            REQUIRE(state.world.party.champions[hero].present &&
                                    state.world.party.champions[hero].hp.current > 0,
                                "the real campaign party is alive before late-route test assistance");
                            if (dm1fd_test_resource_assists_enabled()) {
                                fprintf(stderr, "NATURAL_GEM test-survival hero%d HPmax%u->2000\n",
                                    hero, state.world.party.champions[hero].hp.maximum);
                                dm1fd_zero_hp_before_assist_for_test(&state,"late-snake-HPmax",hero);
                                state.world.party.champions[hero].hp.maximum = 2000;
                            }
                        }
                        refill_party_for_test(&state);
                        unsigned short raKey = THING_NONE;
                        REQUIRE(dm1fd_campaign_gem_return_to_ra_stair(
                                    &state, frame, 0x2848u, &raKey) &&
                                raKey != THING_NONE && raKey != THING_ENDOFLIST &&
                                key_owner_count(&state, raKey) == 1 &&
                                pose(&state, 9, 16, 12, 3) &&
                                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                    &state) & 0x3fffu) == (raKey & 0x3fffu),
                            "natural Green Gem return continues through the original puzzle and reaches the Level 10 stair with the unique RA Key");
                        int group125X = -1, group125Y = -1;
                        if (state.world.things->groups[125].health[0] &&
                            locate_group(&state, 125, &group125X, &group125Y, NULL) == 9 &&
                            abs(group125X - state.world.party.mapX) +
                                abs(group125Y - state.world.party.mapY) <= 1) {
                            REQUIRE(dm1fd_kill_group_with_native_spell(
                                        &state, frame, 9, 125, 1) &&
                                    locate_group(&state, 125, NULL, NULL, NULL) < 0 &&
                                    key_owner_count(&state, raKey) == 1 &&
                                    (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                        &state) & 0x3fffu) == (raKey & 0x3fffu),
                                "native poison combat defeats the live Wizard Eye while retaining the original RA Key");
                        }
                        REQUIRE(dm1fd_walk_with_native_route_combat(
                                    &state, frame, 9, 16, 12) &&
                                dm1fd_face_with_test_refill(&state, 3) &&
                                pose(&state, 9, 16, 12, 3) &&
                                (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(
                                    &state) & 0x3fffu) == (raKey & 0x3fffu) &&
                                key_owner_count(&state, raKey) == 1 &&
                                dm1_pc34_late_snake_real(&state, frame, raKey),
                            "native route combat preserves the real entry pose and completes the Snake helper with the RA Key");
                        int originalAxeOnFloor = 0;
                        for (int map = 0; map < state.world.dungeon->header.mapCount; ++map)
                            originalAxeOnFloor |= find_floor_thing(&state, map, 0x141eu, NULL, NULL);
                        if ((!dm1fd_inventory_has_thing(&state, 0x141eu) && !originalAxeOnFloor) ||
                            dm1cavern_owners(&state, 0x141eu) != 1) {
                            fprintf(stderr, "NATURAL_SNAKE Axe owner count%d hand%04x inventory%d party%d:%d,%d\n",
                                dm1cavern_owners(&state, 0x141eu),
                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                                dm1fd_inventory_has_thing(&state, 0x141eu),
                                state.world.party.mapIndex, state.world.party.mapX, state.world.party.mapY);
                            for (int map = 0; map < state.world.dungeon->header.mapCount; ++map) {
                                int fx = -1, fy = -1;
                                if (find_floor_thing(&state, map, 0x141eu, &fx, &fy))
                                    fprintf(stderr, "NATURAL_SNAKE Axe floor map%d:%d,%d\n", map, fx, fy);
                            }
                            for (int h = 0; h < state.world.party.championCount; ++h)
                                for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
                                    if ((state.world.party.champions[h].inventory[slot] & 0x3fffu) == 0x141eu)
                                        fprintf(stderr, "NATURAL_SNAKE Axe inventory hero%d slot%d\n", h, slot);
                        }
                        REQUIRE(dm1fd_inventory_has_thing(&state, 0x28feu) &&
                                dm1cavern_owners(&state, 0x28feu) == 1 &&
                                dm1cavern_owners(&state, 0x141eu) == 1,
                            "the joined Snake route retains the original RA Key and unique map3 Axe");
                        naturalGemReturnRaSnakeVerified = 1;
                        puts("PASS natural Green Gem return, Level 9 RA Key and Level 10 Snake");
                        if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_LEVEL10_KEYB")) {
                            Dm1Pc34LateRouteEvidence lateEvidence = {0};
                            int lateRouteCompleted = dm1_pc34_late_keyb_to_level13_real(
                                &state, frame, raKey, &lateEvidence);
                            level10KeyBVerified = lateEvidence.level10_key_b;
                            level10EastPlateVerified = lateEvidence.level10_east_plate;
                            level10ZoooomVerified = lateEvidence.level10_zoooom;
                            level11ClockwiseVerified = lateEvidence.level11_clockwise;
                            level11ExtraSkeletonKeyVerified = lateEvidence.level11_extra_skeleton_key;
                            level11CrossKeyVerified = lateEvidence.level11_cross_key;
                            level11CrossKeyWestVerified = lateEvidence.level11_cross_key_west;
                            level11MainExitVerified = lateEvidence.level11_main_exit;
                            level11RubyKeyVerified = lateEvidence.level11_ruby_key;
                            level12TopazSwitchVerified = lateEvidence.level12_topaz_switch;
                            topazKeyVerified = lateEvidence.topaz_key;
                            topazLockVerified = lateEvidence.topaz_lock;
                            emeraldKeyVerified = lateEvidence.emerald_key;
                            level12RaKeyVerified = lateEvidence.level12_ra_key;
                            level12GreenButtonVerified = lateEvidence.level12_green_button;
                            level12PitCycleVerified = lateEvidence.level12_pit_cycle;
                            masterKeyVerified = lateEvidence.master_key;
                            level13EntryVerified = lateEvidence.level13_entry;
                            fprintf(stderr,
                                "NATURAL_LEVEL13 key-census pose%d:%d,%d,d%d RAprev%d/%d RAlevel9%d/%d RAlevel12%d/%d Ruby%d/%d Master%d/%d Axe%d/%d\n",
                                state.world.party.mapIndex, state.world.party.mapX,
                                state.world.party.mapY, state.world.party.direction,
                                dm1fd_inventory_has_thing(&state, 0x28feu), dm1cavern_owners(&state, 0x28feu),
                                dm1fd_inventory_has_thing(&state, raKey), dm1cavern_owners(&state, raKey),
                                dm1fd_inventory_has_thing(&state, 0x28a8u), dm1cavern_owners(&state, 0x28a8u),
                                dm1fd_inventory_has_thing(&state, 0x28a7u), dm1cavern_owners(&state, 0x28a7u),
                                dm1fd_inventory_has_thing(&state, 0x2913u), dm1cavern_owners(&state, 0x2913u),
                                dm1fd_inventory_has_thing(&state, 0x141eu), dm1cavern_owners(&state, 0x141eu));
                            for (int thief = 0; thief < state.world.things->groupCount; ++thief) {
                                const struct DungeonGroup_Compat *group = &state.world.things->groups[thief];
                                unsigned short kept = group->next == THING_NONE ? THING_NONE : group->slot;
                                for (int step = 0; step < 64 && kept != THING_NONE && kept != THING_ENDOFLIST; ++step) {
                                    if ((kept & 0x3fffu) == 0x141eu)
                                        fprintf(stderr, "NATURAL_LEVEL13 the Axe is with group%d creature type%d\n",
                                                thief, group->creatureType);
                                    kept = F0512_DUNGEON_GetThingNext_Compat(state.world.things, kept);
                                }
                            }
                            REQUIRE(lateRouteCompleted,
                                "the natural live-state continuation completes its requested late endpoint");
                            if (getenv("FIRESTAFF_TEST_DM1_LEVEL13_ENTRY_ROUTE") &&
                                getenv("FIRESTAFF_TEST_DM1_LEVEL11_RUBY_KEY_DETOUR")) {
                                /* The Axe may lie on a floor or be with a Giggler that stole it. */
                                REQUIRE(level13EntryVerified &&
                                        level11RubyKeyVerified && pose(&state, 12, 5, 3, 2) &&
                                        dm1fd_inventory_has_thing(&state, 0x28feu) && dm1cavern_owners(&state, 0x28feu) == 1 &&
                                        dm1fd_inventory_has_thing(&state, raKey) && dm1cavern_owners(&state, raKey) == 1 &&
                                        dm1fd_inventory_has_thing(&state, 0x28a8u) && dm1cavern_owners(&state, 0x28a8u) == 1 &&
                                        dm1fd_inventory_has_thing(&state, 0x28a7u) && dm1cavern_owners(&state, 0x28a7u) == 1 &&
                                        dm1fd_inventory_has_thing(&state, 0x2913u) && dm1cavern_owners(&state, 0x2913u) == 1 &&
                                        dm1cavern_owners(&state, 0x141eu) == 1,
                                    "natural Level13/Ruby endpoint retains all five original keys and the unique earlier Axe in the party, on a real floor or with the Giggler that stole it");
                                if (getenv("FIRESTAFF_TEST_DM1_LEVEL13_TOMB_RETURN_ROUTE")) {
                                    Dm1Pc34TombReturnEvidence tombEvidence = {0};
                                    int tombCompleted = dm1_pc34_tomb_return_real(
                                        &state, frame, raKey, 0x28a6u, &tombEvidence);
                                    tombReturnVerified = tombCompleted && tombEvidence.skeleton_lock_opened &&
                                        tombEvidence.upward_stairs_completed && tombEvidence.reached_tomb &&
                                        tombEvidence.arena_return_plate_verified;
                                    REQUIRE(tombReturnVerified,
                                        "the preserved campaign completes the requested Skeleton-lock and six-stair Tomb return");
                                    if (getenv("FIRESTAFF_TEST_DM1_TOMB_FIRESTAFF_ROUTE")) {
                                        Dm1Pc34TombFirestaffEvidence staffEvidence = {0};
                                        int previousHunt = dm1fd_tomb_return_hunt;
                                        dm1fd_tomb_return_hunt = 1;
                                        int staffResult = dm1_pc34_tomb_three_ra_ruby_final_ra_firestaff_real(
                                            &state, frame, raKey, &staffEvidence);
                                        dm1fd_tomb_return_hunt = previousHunt;
                                        tombFirestaffVerified =
                                            staffResult == DM1_TOMB_ROUTE_FIRESTAFF_RETRIEVED &&
                                            staffEvidence.raLocksOpened == 4 &&
                                            staffEvidence.rubyDangerTriggered &&
                                            staffEvidence.finalRaRecovered && staffEvidence.finalRaLockOpened &&
                                            staffEvidence.masterLockOpened && staffEvidence.originalFirestaffRetrieved;
                                        fprintf(stderr, "TOMB_FIRESTAFF result%d RA%u Ruby%d finalRA%d/%d Master%d staff%d pose%d:%d,%d,d%d tick%u\n",
                                            staffResult, staffEvidence.raLocksOpened,
                                            staffEvidence.rubyDangerTriggered, staffEvidence.finalRaRecovered,
                                            staffEvidence.finalRaLockOpened, staffEvidence.masterLockOpened,
                                            staffEvidence.originalFirestaffRetrieved, state.world.party.mapIndex,
                                            state.world.party.mapX, state.world.party.mapY,
                                            state.world.party.direction, state.world.gameTick);
                                        REQUIRE(tombFirestaffVerified,
                                            "the preserved Tomb campaign consumes its original locks and retrieves the original Firestaff");
                                        if (getenv("FIRESTAFF_TEST_DM1_TOMB_WINGED_KEY_ROUTE")) {
                                            Dm1Pc34TombWingedKeyEvidence wingedEvidence = {0};
                                            previousHunt = dm1fd_tomb_return_hunt;
                                            dm1fd_tomb_return_hunt = 1;
                                            int wingedResult = dm1_pc34_tomb_winged_key_real(
                                                &state, frame, &wingedEvidence);
                                            dm1fd_tomb_return_hunt = previousHunt;
                                            tombWingedKeyVerified = wingedResult &&
                                                wingedEvidence.westPassageOpen && wingedEvidence.wingedAlcoveOpen &&
                                                wingedEvidence.originalWingedKeyRetrieved;
                                            REQUIRE(tombWingedKeyVerified,
                                                "the preserved Firestaff campaign recovers the original Winged Key through native buttons and floor pickup");
                                            if (getenv("FIRESTAFF_TEST_DM1_WINGED_TO_DRAGON_ROUTE")) {
                                                Dm1Pc34WingedDragonEvidence dragonEvidence = {0};
                                                previousHunt = dm1fd_tomb_return_hunt;
                                                dm1fd_tomb_return_hunt = 1;
                                                int dragonResult = dm1_pc34_winged_to_dragon_real(
                                                    &state, frame, &dragonEvidence);
                                                dm1fd_tomb_return_hunt = previousHunt;
                                                wingedDragonVerified = dragonResult &&
                                                    dragonEvidence.stairsCompleted == 6 &&
                                                    dragonEvidence.reachedDragonMap && dragonEvidence.wingedLockOpened;
                                                REQUIRE(wingedDragonVerified,
                                                    "the preserved campaign returns to Level13, descends to Level14 and opens the original Winged lock");
                                                if (getenv("FIRESTAFF_TEST_DM1_DRAGON_AMALGAM_ROUTE")) {
                                                    Dm1Pc34DragonAmalgamEvidence amalgamEvidence = {0};
                                                    previousHunt = dm1fd_tomb_return_hunt;
                                                    dm1fd_tomb_return_hunt = 1;
                                                    int amalgamResult = dm1_pc34_dragon_amalgam_real(
                                                        &state, frame, &amalgamEvidence);
                                                    dm1fd_tomb_return_hunt = previousHunt;
                                                    dragonAmalgamVerified = amalgamResult &&
                                                        amalgamEvidence.fakewallButtonOpened &&
                                                        amalgamEvidence.dragonKeyRecovered && amalgamEvidence.dragonDoorOpened &&
                                                        amalgamEvidence.zokathraCast && amalgamEvidence.plasmaConsumed &&
                                                        amalgamEvidence.originalFirestaffExchanged && amalgamEvidence.completeFirestaffRecovered;
                                                    REQUIRE(dragonAmalgamVerified,
                                                        "the preserved campaign casts Zokathra and exchanges its original Firestaff for the original complete Firestaff");
                                                    if (getenv("FIRESTAFF_TEST_DM1_STAFF_CHAOS_RETURN_ROUTE")) {
                                                        staffChaosReturnVerified = dm1_pc34_complete_staff_chaos_return_real(
                                                            &state, frame);
                                                        REQUIRE(staffChaosReturnVerified,
                                                            "the complete Firestaff activates its original plate and returns through the original Chaos up-stair");
                                                        if (getenv("FIRESTAFF_TEST_DM1_CHAOS_FUSE_ROUTE")) {
                                                            chaosFuseVerified = dm1_pc34_chaos_fuse_real(&state, frame);
                                                            REQUIRE(chaosFuseVerified,
                                                                "native Fluxcage/Fuse and full authenticated END playback complete the preserved campaign");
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
    (void)dm1rest_checkpoint(&state, "fd cheat descend remaining maps", 6, 7);
    REQUIRE(dm1fd_cheat_descend_remaining_maps(&state),
            "test-only cheated traversal verifies each remaining original stair handoff through map 13");
    puts("PASS cheated PC34 stair traversal through final map");
    result = 0;
done:
    if (getenv("FIRESTAFF_TEST_DM1_CHAOS_FUSE_ROUTE") && !chaosFuseVerified) {
        fprintf(stderr, "FAIL requested native Chaos Fuse and full END were not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_STAFF_CHAOS_RETURN_ROUTE") && !staffChaosReturnVerified) {
        fprintf(stderr, "FAIL requested native complete-staff return to Chaos was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_DRAGON_AMALGAM_ROUTE") && !dragonAmalgamVerified) {
        fprintf(stderr, "FAIL requested native Dragon Amalgam and complete Firestaff endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_WINGED_TO_DRAGON_ROUTE") && !wingedDragonVerified) {
        fprintf(stderr, "FAIL requested native Dragon-level Winged-lock endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_TOMB_WINGED_KEY_ROUTE") && !tombWingedKeyVerified) {
        fprintf(stderr, "FAIL requested native Tomb Winged Key endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_TOMB_FIRESTAFF_ROUTE") && !tombFirestaffVerified) {
        fprintf(stderr, "FAIL requested native Tomb locks and original Firestaff endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_RUBY_KEY_DETOUR") && !level11RubyKeyVerified) {
        fprintf(stderr, "FAIL requested Level11 Ruby Key endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL9_AXE_RUSTER_GEM_RETURN") &&
        !gemReturnEndpointVerified) {
        fprintf(stderr, "FAIL requested GEM_RETURN did not reach its live-state endpoint\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_CAMPAIGN_TO_LEVEL10_SNAKE") &&
        gemReturnEndpointVerified && !naturalGemReturnRaSnakeVerified) {
        fprintf(stderr, "FAIL natural GEM_RETURN-to-RA/Snake route missed its mandatory endpoint\n");
        result = 1;
    }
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
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL13_TOMB_RETURN_ROUTE") && !tombReturnVerified) {
        fprintf(stderr, "FAIL requested native Skeleton-lock and six-stair Tomb return endpoint was not reached\n");
        result = 1;
    }
    if (getenv("FIRESTAFF_TEST_DM1_LEVEL11_EXTRA_SKELETON_KEY") &&
        (!level11ExtraSkeletonKeyVerified ||
         (tombReturnVerified ? dm1cavern_owners(&state, 0x28a6u) != 0 :
          (!dm1fd_inventory_has_thing(&state, 0x28a6u) || dm1cavern_owners(&state, 0x28a6u) != 1)))) {
        fprintf(stderr, "FAIL requested additional original Skeleton Key endpoint or retention was not reached\n");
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
