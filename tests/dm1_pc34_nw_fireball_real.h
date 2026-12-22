#ifndef DM1_PC34_NW_FIREBALL_REAL_H
#define DM1_PC34_NW_FIREBALL_REAL_H
#include "dm1_v1_dungeon_weapon_info_pc34_compat.h"

#define NW_REQUIRE(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "Map8 NW Fireball: %s T%u\n", message, s->world.gameTick); return 0; } \
} while (0)

static int dm1nw_first_fireball(M11_GameViewState *s, unsigned char *fb,
                                unsigned short first, unsigned short second,
                                unsigned short third, unsigned short cover)
{
    const unsigned short dose = 0xa00cu;
    unsigned hp0 = s->world.party.champions[0].hp.current;
    unsigned mana0 = s->world.party.champions[0].mana.current;
    NW_REQUIRE(pose(s, 8, 21, 3, 1) && hp0 == 20 && mana0 == 28 &&
               s->world.party.champions[1].inventory[26] == dose &&
               s->world.things->potions[THING_GET_INDEX(dose)].type == 14 &&
               dm1cavern_owners(s, dose) == 1,
               "original IAIDO Vi and CHANI resources are present at the verified field exit");
    NW_REQUIRE(dm1heal_open_inventory(s, fb, 1) && dm1heal_click_slot(s, fb, 26) &&
               DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == dose &&
               dm1heal_open_inventory(s, fb, 0) && dm1heal_click(s, fb, 64, 54) &&
               s->world.things->potions[THING_GET_INDEX(dose)].type == 20 &&
               dm1heal_open_inventory(s, fb, 1) && dm1heal_click_slot(s, fb, 26) &&
               dm1heal_close_inventory(s, fb, 1) &&
               s->world.party.champions[1].inventory[26] == dose &&
               dm1cavern_owners(s, dose) == 1 &&
               s->world.party.champions[0].hp.current == 31 &&
               s->world.party.champions[0].mana.current == mana0,
               "public mouth input spends IAIDO's unique prepared Vi on CHANI without mana");

    static const int moveCodes[6] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                                     MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT};
    static const M12_MenuInput moveInputs[6] = {M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_LEFT};
    for (int step = 0; step < 60 && !pose(s, 8, 10, 1, s->world.party.direction); step++) {
        NW_REQUIRE(s->world.party.champions[0].hp.current > 10 &&
                   s->world.party.champions[1].hp.current > 10 &&
                   s->world.party.champions[2].hp.current > 10 && dm1cavern_wait_step_gate(s),
                   "living party retains HP margin during the public NW approach");
        int action = -1;
        NW_REQUIRE(dm1fd_plan_square(s, 8, 10, 1, &action, 0) && action >= 0 && action < 6,
                   "native live route admits a public move toward the NW corridor");
        struct MovementResult_Compat edge;
        struct PartyState_Compat party = s->world.party;
        NW_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &party, moveCodes[action], &edge) &&
                   edge.newMapIndex == 8,
                   "projected ordinary movement stays on the original map");
        int gx = -1, gy = -1;
        int gm = locate_group(s, 75, &gx, &gy, NULL);
        NW_REQUIRE(gm != 8 || abs(edge.newMapX - gx) + abs(edge.newMapY - gy) > 1,
                   "public approach does not step adjacent to the native corridor group");
        NW_REQUIRE(M11_GameView_HandleInput(s, moveInputs[action]) != M11_GAME_INPUT_IGNORED,
                   "ordinary public movement advances the corridor approach");
    }
    NW_REQUIRE(pose(s, 8, 10, 1, 1) && s->world.party.champions[0].hp.current == 22 &&
               s->world.party.champions[1].hp.current == 19 &&
               s->world.party.champions[2].hp.current == 13,
               "potion-paid approach reaches the observed safe corridor pose");
    int gx = -1, gy = -1;
    NW_REQUIRE(locate_group(s, 75, &gx, &gy, NULL) == 8 && gx == 7 && gy == 0 &&
               dm1fd_walk_to_square(s, 8, 10, 0) && pose(s, 8, 10, 0, 1),
               "public move reaches the north corridor while group75 remains distant");
    NW_REQUIRE(dm1cavern_wait_step_gate(s) &&
               dm1fd_plan_square(s, 8, 8, 0, NULL, 0) &&
               M11_GameView_HandleInput(s, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_IGNORED &&
               pose(s, 8, 9, 0, 1) &&
               s->world.party.champions[0].hp.current == 20,
               "one ordinary west step reaches the safe firing tile");
    for (int turn = 0; turn < 4 && s->world.party.direction != 3; turn++)
        NW_REQUIRE(dm1cavern_wait_step_gate(s) &&
                   M11_GameView_HandleInput(s, M12_MENU_INPUT_TURN_RIGHT) != M11_GAME_INPUT_IGNORED,
                   "ordinary turning faces the native corridor group");
    NW_REQUIRE(pose(s, 8, 9, 0, 3) && locate_group(s, 75, &gx, &gy, NULL) == 8 &&
               gx == 7 && gy == 0 && s->world.things->groups[75].health[0] == 195 &&
               s->world.party.champions[0].mana.current == 27,
               "group75 remains aligned and CHANI has finite source mana before casting");
    unsigned castMana = s->world.party.champions[0].mana.current;
    NW_REQUIRE(dm1stairs_fireball(s, fb, 0) &&
               s->world.party.champions[0].mana.current == castMana - 13,
               "rendered CHANI Lo Ful Ir spends its exact source rune mana");
    for (int tick = 0; tick < 10 && s->world.things->groups[75].health[0] == 195 &&
                       s->world.party.champions[0].hp.current > 10; tick++)
        (void)M11_GameView_AdvanceIdleTick(s);
    NW_REQUIRE(s->world.things->groups[75].health[0] == 173 &&
               pose(s, 8, 9, 0, 3) &&
               s->world.party.champions[0].hp.current == 20 &&
               s->world.party.champions[1].hp.current == 19 &&
               s->world.party.champions[2].hp.current == 13 &&
               dm1cavern_owners(s, first) == 1 &&
               dm1cavern_owners(s, second) == 1 &&
               dm1cavern_owners(s, third) == 1 &&
               dm1cavern_owners(s, cover) == 1 &&
               dm1cavern_owners(s, 0x2405u) == 1 &&
               dm1cavern_owners(s, 0x2848u) == 1 &&
               dm1cavern_owners(s, dose) == 1,
               "native Fireball hits the living group without losing heroes or unique items");
    fprintf(stderr, "Map8 normal NW first Fireball T%u pose%d:%d,%d,d%d HP%u/%u/%u CHANI mana%u->%u group75 HP195->%u owners1/1/1/1/1/1/1\n",
            s->world.gameTick, s->world.party.mapIndex, s->world.party.mapX,
            s->world.party.mapY, s->world.party.direction,
            s->world.party.champions[0].hp.current, s->world.party.champions[1].hp.current,
            s->world.party.champions[2].hp.current, castMana,
            s->world.party.champions[0].mana.current, s->world.things->groups[75].health[0]);
    fprintf(stderr, "Map8 NW retreat live10,0=%d live10,1=%d nearest%d group75map%d at%d,%d\n",
            dm1fd_plan_square(s, 8, 10, 0, NULL, 0),
            dm1fd_plan_square(s, 8, 10, 1, NULL, 0),
            dm1wt_nearest(s, s->world.party.mapX, s->world.party.mapY),
            locate_group(s, 75, &gx, &gy, NULL), gx, gy);
    for (int hero = 0; hero < s->world.party.championCount; hero++) {
        const struct ChampionState_Compat *champ = &s->world.party.champions[hero];
        fprintf(stderr, "Map8 NW resource hero%d HP%u mana%u stamina%u food%d water%d\n",
                hero, champ->hp.current, champ->mana.current, champ->stamina.current,
                champ->food, champ->water);
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; slot++) {
            unsigned short item = champ->inventory[slot];
            if (item == THING_NONE) continue;
            DM1_WeaponInfo weaponInfo;
            int weapon = THING_GET_TYPE(item) == THING_TYPE_WEAPON &&
                dm1_v1_dungeon_get_weapon_info_pc34(s->world.things, item, &weaponInfo) > 0;
            fprintf(stderr, "Map8 NW item hero%d slot%d thing%04x icon%d owner%d weaponSubtype%d weaponClass%d\n",
                    hero, slot, item, M11_GameView_GetObjectIconIndexForThing(s, item),
                    dm1cavern_owners(s, item),
                    weapon ? s->world.things->weapons[THING_GET_INDEX(item)].type : -1,
                    weapon ? weaponInfo.weaponClass : -1);
        }
    }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_THROW_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_CROSS_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_WEST_ONLY")) {
        unsigned short thrown = THING_NONE;
        int tx = -1, ty = -1;
        int groupMap = locate_group(s, 75, &tx, &ty, NULL);
        unsigned groupHP = s->world.things->groups[75].health[0];
        int ready = pose(s, 8, 9, 0, 3) && groupMap == 8 && tx == 7 && ty == 0 &&
                    groupHP == 173 && s->world.party.champions[0].hp.current > 10 &&
                    s->world.party.champions[1].hp.current > 10 &&
                    s->world.party.champions[2].hp.current > 10 &&
                    s->world.party.champions[1].inventory[13] == 0x145du &&
                    dm1cavern_owners(s, 0x145du) == 1;
        int launched = ready && dm1fd_throw_inventory_thing(s, fb, 0x145du, 100, &thrown);
        for (int tick = 0; launched && tick < 10 &&
                           s->world.things->groups[75].health[0] == groupHP &&
                           s->world.party.champions[0].hp.current > 10; tick++) {
            groupMap = locate_group(s, 75, &tx, &ty, NULL);
            if (groupMap == 8 && abs(s->world.party.mapX - tx) +
                    abs(s->world.party.mapY - ty) <= 1) break;
            (void)M11_GameView_AdvanceIdleTick(s);
        }
        groupMap = locate_group(s, 75, &tx, &ty, NULL);
        NW_REQUIRE(ready && launched && thrown == 0x145du &&
                   s->world.things->groups[75].health[0] == 172 &&
                   pose(s, 8, 9, 0, 3) &&
                   s->world.party.champions[0].hp.current == 20 &&
                   s->world.party.champions[1].hp.current == 19 &&
                   s->world.party.champions[2].hp.current == 13 &&
                   dm1cavern_owners(s, 0x145du) == 1 &&
                   dm1cavern_owners(s, 0x2405u) == 1 &&
                   dm1cavern_owners(s, 0x2848u) == 1,
                   "public source-owned throwing star hits group75 with all heroes and owners intact");
        fprintf(stderr, "Map8 NW throwing star ready%d launched%d thing%04x group75 HP%u->%u map%d at%d,%d T%u partyHP%u/%u/%u owner%d chest%d gem%d\n",
                ready, launched, thrown, groupHP,
                s->world.things->groups[75].health[0], groupMap, tx, ty,
                s->world.gameTick, s->world.party.champions[0].hp.current,
                s->world.party.champions[1].hp.current, s->world.party.champions[2].hp.current,
                dm1cavern_owners(s, 0x145du), dm1cavern_owners(s, 0x2405u),
                dm1cavern_owners(s, 0x2848u));
    }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_CROSS_ONLY") ||
        getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_WEST_ONLY")) {
        static const int moveCodes[6] = {MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
            MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT};
        static const M12_MenuInput moveInputs[6] = {M12_MENU_INPUT_UP,
            M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_DOWN,
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
            M12_MENU_INPUT_TURN_LEFT};
        int inputs = 0, samples = 0, refuge = 0, crossed = 0;
        for (int step = 0; step < 12 && !(s->world.party.mapX == 10 &&
                s->world.party.mapY == 1); step++) {
            if (s->world.party.champions[0].hp.current <= 10 ||
                s->world.party.champions[1].hp.current <= 10 ||
                s->world.party.champions[2].hp.current <= 10 ||
                !dm1cavern_wait_step_gate(s)) break;
            int action = -1;
            if (!dm1fd_plan_square(s, 8, 10, 1, &action, 0) ||
                action < 0 || action >= 6) break;
            struct MovementResult_Compat edge;
            struct PartyState_Compat party = s->world.party;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &party,
                    moveCodes[action], &edge) || edge.newMapIndex != 8) break;
            int gx = -1, gy = -1;
            int gm = locate_group(s, 75, &gx, &gy, NULL);
            if (gm == 8 && abs(edge.newMapX - gx) + abs(edge.newMapY - gy) < 2) break;
            if (M11_GameView_HandleInput(s, moveInputs[action]) == M11_GAME_INPUT_IGNORED) break;
            inputs++;
        }
        refuge = s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 10 && s->world.party.mapY == 1;
        for (int tick = 0; refuge && tick < 8; tick++) {
            int gx = -1, gy = -1;
            int gm = locate_group(s, 75, &gx, &gy, NULL);
            int live = dm1fd_plan_square(s, 8, 8, 0, NULL, 0);
            fprintf(stderr, "Map8 NW cross sample%d T%u group75map%d at%d,%d HP%u live%d partyHP%u/%u/%u\n",
                tick, s->world.gameTick, gm, gx, gy,
                s->world.things->groups[75].health[0], live,
                s->world.party.champions[0].hp.current,
                s->world.party.champions[1].hp.current,
                s->world.party.champions[2].hp.current);
            if (s->world.party.champions[0].hp.current <= 10 ||
                s->world.party.champions[1].hp.current <= 10 ||
                s->world.party.champions[2].hp.current <= 10 ||
                (gm == 8 && abs(s->world.party.mapX - gx) +
                    abs(s->world.party.mapY - gy) < 2)) break;
            samples++;
            if (live && gm == 8 &&
                ((gx <= 6 && gy == 0) || (gx == 7 && gy == 1))) break;
            (void)M11_GameView_AdvanceIdleTick(s);
        }
        for (int step = 0; refuge && step < 16 &&
                !(s->world.party.mapX == 8 && s->world.party.mapY == 0); step++) {
            if (s->world.party.champions[0].hp.current <= 10 ||
                s->world.party.champions[1].hp.current <= 10 ||
                s->world.party.champions[2].hp.current <= 10 ||
                !dm1cavern_wait_step_gate(s)) break;
            int action = -1;
            if (!dm1fd_plan_square(s, 8, 8, 0, &action, 0) ||
                action < 0 || action >= 6) break;
            struct MovementResult_Compat edge;
            struct PartyState_Compat party = s->world.party;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &party,
                    moveCodes[action], &edge) || edge.newMapIndex != 8) break;
            int gx = -1, gy = -1;
            int gm = locate_group(s, 75, &gx, &gy, NULL);
            if (gm == 8 && abs(edge.newMapX - gx) + abs(edge.newMapY - gy) < 2) break;
            if (M11_GameView_HandleInput(s, moveInputs[action]) == M11_GAME_INPUT_IGNORED) break;
            inputs++;
            fprintf(stderr, "Map8 NW cross step%d T%u pose%d:%d,%d,d%d group75map%d at%d,%d HP%u/%u/%u\n",
                step, s->world.gameTick, s->world.party.mapIndex,
                s->world.party.mapX, s->world.party.mapY, s->world.party.direction,
                gm, gx, gy, s->world.party.champions[0].hp.current,
                s->world.party.champions[1].hp.current,
                s->world.party.champions[2].hp.current);
            if (s->world.party.champions[0].hp.current <= 10 ||
                s->world.party.champions[1].hp.current <= 10 ||
                s->world.party.champions[2].hp.current <= 10) break;
        }
        crossed = s->world.party.mapIndex == 8 &&
            s->world.party.mapX == 8 && s->world.party.mapY == 0;
        int gx = -1, gy = -1;
        int gm = locate_group(s, 75, &gx, &gy, NULL);
        NW_REQUIRE(crossed && refuge && inputs == 5 && samples == 5 &&
                   s->world.gameTick == 34807 &&
                   pose(s, 8, 8, 0, 3) && gm == 8 && gx == 7 && gy == 1 &&
                   s->world.things->groups[75].health[0] == 172 &&
                   s->world.party.champions[0].hp.current == 15 &&
                   s->world.party.champions[1].hp.current == 19 &&
                   s->world.party.champions[2].hp.current == 13 &&
                   dm1cavern_owners(s, 0x145du) == 1 &&
                   dm1cavern_owners(s, 0x2405u) == 1 &&
                   dm1cavern_owners(s, 0x2848u) == 1,
                   "public Ruster wander crossing reaches the northwest waypoint safely");
        fprintf(stderr, "Map8 NW cross result%d refuge%d inputs%d samples%d T%u pose%d:%d,%d,d%d group75map%d at%d,%d hp%u partyHP%u/%u/%u owners%d/%d/%d\n",
            crossed, refuge, inputs, samples, s->world.gameTick,
            s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
            s->world.party.direction, gm, gx, gy,
            s->world.things->groups[75].health[0],
            s->world.party.champions[0].hp.current,
            s->world.party.champions[1].hp.current,
            s->world.party.champions[2].hp.current,
            dm1cavern_owners(s, 0x145du), dm1cavern_owners(s, 0x2405u),
            dm1cavern_owners(s, 0x2848u));
    }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_WEST_ONLY")) {
        int gx=-1,gy=-1,gm=locate_group(s,75,&gx,&gy,NULL);
        fprintf(stderr,"NW west before T%u pose%d,%d guard%d:%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,gm,gx,gy,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
        if (s->world.party.champions[0].hp.current>10 && pose(s,8,8,0,3)) {
            (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_UP);
            for(int i=0;i<5 && s->world.party.champions[0].hp.current>10 && s->world.party.mapX==8;i++)(void)M11_GameView_AdvanceIdleTick(s);
        }
        gm=locate_group(s,75,&gx,&gy,NULL);
        if (pose(s,8,7,0,3) && s->world.party.champions[0].hp.current>10 &&
            (gm!=8 || abs(6-gx)+abs(0-gy)>=2)) {
            (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_UP);
            for(int i=0;i<5 && s->world.party.champions[0].hp.current>10 && s->world.party.mapX==7;i++)(void)M11_GameView_AdvanceIdleTick(s);
        }
        gm=locate_group(s,75,&gx,&gy,NULL);
        fprintf(stderr,"NW west after T%u pose%d,%d guard%d:%d,%d HP%u/%u/%u\n",s->world.gameTick,s->world.party.mapX,s->world.party.mapY,gm,gx,gy,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
    }
    return 1;
}
#undef NW_REQUIRE
#endif
