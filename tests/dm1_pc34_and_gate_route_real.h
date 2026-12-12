/* Natural continuation after Key Of B. TIMELINE.C F0248:1268-1302
 * uses incoming event Cell as the AND input bit, not the physical sensor
 * face. MOVESENS.C F0272:1191-1208 preserves the actual zero delay.
 * No pose, statistics, AI, inventory, original record or RNG injection. */
#ifndef DM1_PC34_AND_GATE_ROUTE_REAL_H
#define DM1_PC34_AND_GATE_ROUTE_REAL_H
#define AND_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"AND55 route: %s at %d:(%d,%d,d%d) tick%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);return 0;}}while(0)

static int dm1and_mummy5(M11_GameViewState *s,unsigned char *fb)
{
    struct DungeonGroup_Compat *g=&s->world.things->groups[5];
    AND_REQUIRE(g->creatureType==10&&g->count==0&&g->health[0]>0&&key_owner_count(s,0x1005)==1,
        "the authentic single Mummy5 remains alive and physically owned");
    for(int turn=0;turn<128&&g->health[0];turn++) {
        AND_REQUIRE(dm1iron_party_alive(s),"party survives the actual corridor Mummy");
        for(int i=0;i<256&&s->actionDisabledTicks[1];i++)(void)M11_GameView_AdvanceIdleTick(s);
        int x=-1,y=-1;unsigned cells=0;int map=locate_group(s,5,&x,&y,&cells);
        struct ChampionState_Compat *actor=&s->world.party.champions[1];
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        AND_REQUIRE(map==1&&dm1iron_actor_can_reach(s)&&actor->hp.current>0&&
            dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,actor->inventory[CHAMPION_SLOT_ACTION_HAND])==13,
            "actual Mummy position and source-unblocked IAIDO retain the real Katana");
        int d=actor->direction&3;
        if(s->world.party.mapX+dx[d]!=x||s->world.party.mapY+dy[d]!=y) {
            AND_REQUIRE(dm1iron_approach_one_input(s,x,y),"follow the actual corridor Mummy through normal collision-aware input");
            continue;
        }
        int zx,zy,w,h;unsigned char actions[3];unsigned before=g->health[0];
        AND_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&
            dm1heal_click(s,fb,zx+w/2,zy+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&
            M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
            M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
            s->actionDisabledTicks[1]>0,"normal action icon and row0 dispatch original Katana SLASH");
        fprintf(stderr,"actual corridor Mummy5 %d,%d cells%02x HP%u->%u tick%u\n",x,y,cells,before,g->health[0],s->world.gameTick);
        idle(s,5);
    }
    AND_REQUIRE(!g->health[0]&&g->next==THING_NONE&&key_owner_count(s,0x1005)==0&&
        dm1topaz_word(s->world.things->rawThingData[THING_TYPE_GROUP]+5*16)==THING_NONE&&dm1iron_party_alive(s),
        "the actual Mummy dies through ordinary actions and loses raw/typed physical ownership");
    return 1;
}

static int dm1and_wall_events(const M11_GameViewState *s,int cell,uint32_t when)
{
    int count=0;
    struct Dm1ProbeEventReader reader = {0};
    struct TimelineEvent_Compat payload;
    int status;
    while ((status = dm1probe_next_event(s, &reader, &payload)) > 0) {
        const struct TimelineEvent_Compat *e = &payload;
        if(e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==1&&e->mapX==17&&e->mapY==20&&
            e->cell==cell&&e->aux1==2&&e->fireAtTick==when)count++;
    }
    if (status < 0) return -1;
    return count;
}

static int dm1and_switch(M11_GameViewState *s,unsigned char *fb,int second)
{
    const int sensor=second?54:53,inputCell=second?1:0;
    const unsigned short beforeData=(unsigned short)(second?0x31:0x30),afterData=(unsigned short)(second?0x33:0x31);
    const int effect=second?0:1,expectedState=second?3:4;
    struct DungeonSensor_Compat *gate=&s->world.things->sensors[55];
    const struct DungeonSensor_Compat *remote=&s->world.things->sensors[sensor];
    unsigned char *gateRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+55*8;
    unsigned char beforeRaw[8];memcpy(beforeRaw,gateRaw,8);
    AND_REQUIRE(pose(s,1,second?22:14,19,second?1:3)&&gate->sensorType==5&&
        gate->sensorData==beforeData&&(dm1topaz_word(gateRaw+2)>>7)==beforeData&&
        gate->effect==3&&!gate->revertEffect&&!gate->onceOnly&&!gate->localEffect&&gate->value==0&&
        gate->targetMapX==18&&gate->targetMapY==20&&chain_has(s,1,17,20,0x8c37)&&
        remote->targetMapX==17&&remote->targetMapY==20&&remote->targetCell==inputCell&&
        THING_GET_CELL(0x8c37)==2&&(dm1gold_square(s,18,20)&7)==4,
        "actual C005 reference3/current0-or1 receives input0/1 independently of its physical face2");
    uint32_t due=s->world.gameTick+1;
    AND_REQUIRE(dm1gold_lever(s,fb,second?23:13,19,second?0xcc36:0x4c35,second?0xcd13:0x4d12,17,20)&&
        dm1and_wall_events(s,inputCell,due)==1&&gate->sensorData==beforeData&&
        memcmp(beforeRaw,gateRaw,8)==0,
        "ordinary original switch rotates its real local owners and queues exactly one delayed input-cell TOGGLE");
    for(int tick=0;tick<4&&gate->sensorData==beforeData;tick++)(void)M11_GameView_AdvanceIdleTick(s);
    int sameTickDoor=0,allDoorEmissions=0;
    for(int i=0;i<s->lastTickResult.emissionCount;i++) {
        const struct TickEmission_Compat *e=&s->lastTickResult.emissions[i];
        if(e->kind==EMIT_DOOR_STATE&&e->payload[0]==18&&e->payload[1]==20&&e->payload[3]==1) {
            allDoorEmissions++;
            if(e->payload[2]==expectedState)sameTickDoor++;
        }
    }
    fprintf(stderr,"actual AND55 input%d wallDue%u dispatchResultTick%u typedData%02x rawData%02x expected%02x door%u samePassDoorEmission%d queuedDoorDueSame%d queuedDoorDuePlus1%d\n",
        inputCell,due,s->world.gameTick,gate->sensorData,dm1topaz_word(gateRaw+2)>>7,afterData,
        dm1gold_square(s,18,20)&7,sameTickDoor,dm1gold_events(s,18,20,effect,due),dm1gold_events(s,18,20,effect,due+1));
    unsigned char expectedRaw[8];memcpy(expectedRaw,beforeRaw,8);
    unsigned short expectedWord=(unsigned short)((dm1topaz_word(beforeRaw+2)&0x7f)|(afterData<<7));
    expectedRaw[2]=(unsigned char)expectedWord;expectedRaw[3]=(unsigned char)(expectedWord>>8);
    AND_REQUIRE(gate->sensorData==afterData&&memcmp(expectedRaw,gateRaw,8)==0,
        "the genuine incoming bit updates matching raw and typed AND data30->31->33 while all other source fields remain unchanged");
    /* TIMELINE.C F0244:894-907 / F0241:803: CLEAR on an already
     * CLOSED4 door returns without animation. The second input's SET is
     * the positive same-pass animation proof, not another no-op. */
    AND_REQUIRE(dm1and_wall_events(s,inputCell,due)==0&&
        dm1gold_events(s,18,20,effect,due+1)==0&&
        sameTickDoor==(second?1:0)&&allDoorEmissions==(second?1:0)&&
        (dm1gold_square(s,18,20)&7)==expectedState,
        "source zero-delay CLEAR leaves already-CLOSED4 silent; SET emits its first state3 animation in the same pass, never plus1");
    for(int tick=0;tick<16&&second&&(dm1gold_square(s,18,20)&7);tick++)(void)M11_GameView_AdvanceIdleTick(s);
    AND_REQUIRE((dm1gold_square(s,18,20)&7)==(second?0:4)&&dm1iron_party_alive(s),
        "one input keeps the real AND door closed; both inputs actually open it with the original party alive");
    return 1;
}

static int dm1_pc34_and_gate_route_real(M11_GameViewState *s,unsigned char *fb)
{
    unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
    AND_REQUIRE(pose(s,1,25,12,2)&&dm1iron_party_alive(s)&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&key_owner_count(s,katana)==1&&
        s->world.things->groups[5].creatureType==10&&s->world.things->groups[5].count==0&&
        s->world.things->groups[160].creatureType==6&&s->world.things->groups[160].count==1&&
        (dm1gold_square(s,18,18)&7)==4&&(dm1gold_square(s,18,20)&7)==4,
        "resume the actual Key Of B endpoint with the original Mummy5, two Screamers160 and unopened source gates");
    if(s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum) {
        AND_REQUIRE(s->world.party.champions[1].mana.current>=4&&dm1heal_vi_resource_loop(s,fb,0)&&
            pose(s,1,25,12,2)&&dm1iron_party_alive(s),
            "another genuine local Vi dose uses the existing flask and restores original equipment before live corridor hazards");
    }
    AND_REQUIRE(dm1and_mummy5(s,fb)&&dm1iron_fight_screamer_count(s,fb,160,katana,2),
        "follow and defeat the actual Mummy5/two-Screamer160 owners through ordinary paid actions");
    /* Recover genuine food while still on the actual death-floor side.
     * The later object-portal route needs an owned Slice; crossing the AND
     * door first would require an unnecessary return through live pads. */
    AND_REQUIRE(dm1hold_collect_food(s,fb)&&dm1heal_walk(s,1,20,17,2)&&
        dm1gold_lever(s,fb,20,18,0x0c33,0x0ddd,18,18),
        "recover genuine death-floor food before the ordinary source51 lever and both AND inputs");
    for(int tick=0;tick<16&&(dm1gold_square(s,18,18)&7);tick++)(void)M11_GameView_AdvanceIdleTick(s);
    AND_REQUIRE((dm1gold_square(s,18,18)&7)==0&&dm1heal_walk(s,1,20,16,2)&&
        dm1gold_steps(s,M12_MENU_INPUT_STRAFE_RIGHT,3)&&dm1gold_steps(s,M12_MENU_INPUT_UP,1)&&
        dm1gold_steps(s,M12_MENU_INPUT_STRAFE_LEFT,1)&&dm1gold_steps(s,M12_MENU_INPUT_UP,2)&&
        pose(s,1,18,19,2)&&(dm1gold_square(s,18,18)&7)==0,
        "cross the actual source51-opened door through the western detour without entering CLEAR pad19,17");
    AND_REQUIRE(dm1heal_walk(s,1,14,19,3)&&dm1and_switch(s,fb,0)&&
        dm1heal_walk(s,1,22,19,1)&&dm1and_switch(s,fb,1)&&dm1heal_walk(s,1,18,20,2),
        "both original switches update their real AND inputs and the party actually crosses the opened AND door");
    AND_REQUIRE(pose(s,1,18,20,2)&&dm1iron_party_alive(s)&&key_owner_count(s,katana)==1&&
        s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
        s->world.things->sensors[55].sensorData==0x33&&
        (dm1topaz_word(s->world.things->rawThingData[THING_TYPE_SENSOR]+55*8+2)>>7)==0x33&&
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
        "actual raw/typed AND33, living heroes and original Katana survive the real door passage before creatures-only TP18");
    fprintf(stderr,"AND55 endpoint map1=18,20,S tick%u HP=%u/%u/%u food=%d/%d/%d water=%d/%d/%d\n",s->world.gameTick,
        s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,
        s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,
        s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water);
    return 1;
}
#undef AND_REQUIRE
#endif
