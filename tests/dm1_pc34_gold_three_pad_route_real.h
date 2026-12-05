/* Natural continuation after the genuine next-Gold acquisition.
 * MOVESENS.C F0276:1677-1695/1775-1786: non-HOLD C003 party-entry pads;
 * F0272:1191-1208: exact delayed source effects. No pose, Thing, stats,
 * formation, AI, RNG or source-record injection. Stop before teleporter7. */
#ifndef DM1_PC34_GOLD_THREE_PAD_ROUTE_REAL_H
#define DM1_PC34_GOLD_THREE_PAD_ROUTE_REAL_H
#define PAD_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Gold/three-pad route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)

static int dm1pad_step(M11_GameViewState *s,M12_MenuInput command,int x,int pad,
                       int state18,int state19,const unsigned char raw[3][8])
{
    struct MovementResult_Compat projected;
    int move=command==M12_MENU_INPUT_UP?MOVE_FORWARD:MOVE_BACKWARD;
    PAD_REQUIRE(F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,move,&projected)&&
        projected.resultCode!=MOVE_BLOCKED_DOOR&&projected.newMapIndex==1&&
        projected.newMapX==x&&projected.newMapY==1&&projected.newDirection==1&&
        !dm1iron_group_on_square(s,x,1),"the next centerline edge is actually passable and unoccupied");
    uint32_t commandTick=s->world.gameTick;
    PAD_REQUIRE(M11_GameView_HandleInput(s,command)!=M11_GAME_INPUT_IGNORED&&pose(s,1,x,1,1),
        "ordinary input reaches the exact original centerline square");
    uint32_t when=commandTick+1;
    PAD_REQUIRE(s->world.gameTick==commandTick+1,"END of the actual movement phase opens T+1 while its Value1 event remains queued");
    for(int sensor=36;sensor<=38;sensor++) {
        PAD_REQUIRE(dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.enterEffects,sensor)==(sensor==pad)&&
            dm1emerald_pad_effects(&s->lastDm1V1MovementPipelineResult.core.leaveEffects,sensor)==0,
            "exactly the entered C003 triggers; non-HOLD departures and other pads do not");
        PAD_REQUIRE(memcmp(s->world.things->rawThingData[THING_TYPE_SENSOR]+sensor*8,raw[sensor-36],8)==0,
            "all three genuine reusable source pad records remain unchanged");
    }
    PAD_REQUIRE(dm1gold_events(s,18,1,2,when)==(pad==36||pad==37)&&
        dm1gold_events(s,19,1,2,when)==(pad==38),
        "the single original delay1 TOGGLE targets only the correct source door");
    for(int i=0;i<5;i++)(void)M11_GameView_AdvanceIdleTick(s);
    PAD_REQUIRE((dm1gold_square(s,18,1)&7)==state18&&(dm1gold_square(s,19,1)&7)==state19&&dm1iron_party_alive(s),
        "actual door animation reaches the source puzzle state before the next crossing");
    printf("three-pad entry x%d source%d tick%u doors18/19=%d/%d\n",x,pad,s->world.gameTick,state18,state19);
    return 1;
}
static int dm1_pc34_gold_three_pad_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    unsigned short flask=THING_NONE;int flaskSlot=-1;
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
        unsigned short t=s->world.party.champions[2].inventory[slot];
        if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;flaskSlot=slot;break;}
    }
    PAD_REQUIRE(pose(s,1,9,3,3)&&dm1iron_party_alive(s)&&flaskSlot>=0&&
        (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x2813&&
        key_owner_count(s,0x2813)==1&&key_owner_count(s,katana)==1&&key_owner_count(s,flask)==1,
        "resume the real Gold-hand endpoint with the same living party and original equipment");
    unsigned char raw[3][8];
    for(int sensor=36;sensor<=38;sensor++) {
        const struct DungeonSensor_Compat *p=&s->world.things->sensors[sensor];
        PAD_REQUIRE(p->sensorType==3&&p->sensorData==0&&p->effect==2&&!p->revertEffect&&!p->onceOnly&&
            p->audible&&p->value==1&&!p->localEffect&&p->targetMapX==(sensor==38?19:18)&&p->targetMapY==1&&
            chain_has(s,1,sensor-21,1,(unsigned short)(0xc00|sensor)),
            "each actual centerline pad owns its source C003/data0 TOGGLE target");
        memcpy(raw[sensor-36],s->world.things->rawThingData[THING_TYPE_SENSOR]+sensor*8,8);
    }
    PAD_REQUIRE(dm1gold_square(s,18,1)==0x94&&dm1gold_square(s,19,1)==0x94&&
        dm1gold_steps(s,M12_MENU_INPUT_TURN_RIGHT,1)&&dm1gold_steps(s,M12_MENU_INPUT_UP,3)&&
        dm1gold_steps(s,M12_MENU_INPUT_TURN_RIGHT,1)&&dm1gold_steps(s,M12_MENU_INPUT_UP,1)&&
        dm1gold_steps(s,M12_MENU_INPUT_TURN_RIGHT,1)&&pose(s,1,10,0,2)&&
        dm1iron_use_key(s,fb,0x2813,184,44,10,1,11,0),
        "the actual Gold opens its original sensor44 door through ordinary keyhole input");
    PAD_REQUIRE(dm1gold_steps(s,M12_MENU_INPUT_TURN_LEFT,1)&&dm1gold_steps(s,M12_MENU_INPUT_UP,3)&&
        dm1gold_steps(s,M12_MENU_INPUT_STRAFE_RIGHT,1)&&dm1gold_steps(s,M12_MENU_INPUT_UP,1)&&pose(s,1,14,1,1),
        "walk through the real Gold gate to the pad approach without extra pad entries");
    static const int x[10]={15,16,17,16,17,18,17,18,19,20};
    static const int pad[10]={36,37,38,37,38,-1,38,-1,-1,-1};
    static const int a[10]={0,4,4,0,0,0,0,0,0,0},b[10]={4,4,0,0,4,4,0,0,0,0};
    for(int i=0;i<10;i++)
        PAD_REQUIRE(dm1pad_step(s,(i==3||i==6)?M12_MENU_INPUT_DOWN:M12_MENU_INPUT_UP,x[i],pad[i],a[i],b[i],raw),
            "ordinary centerline input solves the real three-pad/two-door toggle puzzle");
    PAD_REQUIRE(pose(s,1,20,1,1)&&dm1iron_party_alive(s)&&!s->inventoryPanelActive&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&key_owner_count(s,0x2813)==0&&
        key_owner_count(s,katana)==1&&key_owner_count(s,flask)==1&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
        s->world.party.champions[2].inventory[flaskSlot]==flask&&
        key_owner_count(s,(THING_TYPE_GROUP<<10)|169)==0&&key_owner_count(s,(THING_TYPE_GROUP<<10)|170)==0&&
        key_owner_count(s,(THING_TYPE_GROUP<<10)|2)==0,
        "the original campaign reaches both open doors with consumed Gold and all prior ownership and deaths intact");
    printf("Gold/three-pad endpoint map1(20,1,E) tick%u HP=%u/%u/%u sourceGold44=consumed doors18/19=0/0\n",
        s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
    return 1;
}
#undef PAD_REQUIRE
#endif
