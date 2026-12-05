/* Synthetic source-only regression. F0163 appends C04 after the existing
 * C00/C03/item chain; no original-media parity is inferred from this unit.
 * The actual Door57 RED trace is recorded separately in local scratch. */
#define main unused_packed_chain_fixture_main
#include "test_dm1_v1_f0206_packed_directions_runtime_pc34_compat.c"
#undef main
#define main unused_action_chain_fixture_main
#include "test_m11_action_stamina_runtime_pc34_compat.c"
#undef main

static int chain_case(int mode)
{
    static M11_GameViewState state;
    struct GameWorld_Compat *w=&state.world;
    struct DungeonThings_Compat *things;
    struct DungeonGroup_Compat *g;
    struct TimelineEvent_Compat reaction;
    struct TickResult_Compat result;
    unsigned short prefix[3];
    int count=0,ok=1;
    seed_state(&state,100,101);
    F0883_WORLD_Free_Compat(w);
    if(!build_world(w)) { close_fixture_audio(); return 0; }
    things=w->things;g=&things->groups[0];
    things->squareFirstThings=realloc(things->squareFirstThings,4*sizeof(unsigned short));
    if(!things->squareFirstThings)goto fail;
    things->squareFirstThingCount=w->dungeon->header.squareFirstThingCount=4;
    things->squareFirstThings[2]=things->squareFirstThings[3]=THING_NONE;
    w->dungeon->columnsCumulativeSquareFirstThingCount[2]=2;
    for(int i=0;i<9;i++)w->dungeon->tiles[0].squareData[i]=DUNGEON_ELEMENT_WALL<<5;
    w->dungeon->tiles[0].squareData[3]=(mode==0?DUNGEON_ELEMENT_DOOR:DUNGEON_ELEMENT_CORRIDOR)<<5|16;
    w->dungeon->tiles[0].squareData[4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|16;
    w->dungeon->tiles[0].squareData[5]=DUNGEON_ELEMENT_CORRIDOR<<5;
    things->weaponCount=things->thingCounts[THING_TYPE_WEAPON]=w->dungeon->header.thingCounts[THING_TYPE_WEAPON]=1;
    things->weapons=calloc(1,sizeof(*things->weapons));things->rawThingData[THING_TYPE_WEAPON]=calloc(4,1);
    if(!things->weapons||!things->rawThingData[THING_TYPE_WEAPON])goto fail;
    things->weapons[0].next=THING_ENDOFLIST;things->weapons[0].type=30;
    things->rawThingData[THING_TYPE_WEAPON][0]=0xfe;things->rawThingData[THING_TYPE_WEAPON][1]=0xff;things->rawThingData[THING_TYPE_WEAPON][2]=30;
    if(mode<2) {
        things->sensorCount=things->thingCounts[THING_TYPE_SENSOR]=w->dungeon->header.thingCounts[THING_TYPE_SENSOR]=1;
        things->sensors=calloc(1,sizeof(*things->sensors));things->rawThingData[THING_TYPE_SENSOR]=calloc(8,1);
        if(!things->sensors||!things->rawThingData[THING_TYPE_SENSOR])goto fail;
        things->sensors[0].next=THING_TYPE_WEAPON<<10;
        things->rawThingData[THING_TYPE_SENSOR][1]=0x14; /* Disabled C03: no invented actuator. */
    }
    if(mode==0) {
        things->doorCount=things->thingCounts[THING_TYPE_DOOR]=w->dungeon->header.thingCounts[THING_TYPE_DOOR]=1;
        things->doors=calloc(1,sizeof(*things->doors));things->rawThingData[THING_TYPE_DOOR]=calloc(4,1);
        if(!things->doors||!things->rawThingData[THING_TYPE_DOOR])goto fail;
        things->doors[0].next=THING_TYPE_SENSOR<<10;things->doors[0].type=1;things->doors[0].vertical=1;things->doors[0].button=1;
        things->rawThingData[THING_TYPE_DOOR][1]=0x0c;things->rawThingData[THING_TYPE_DOOR][2]=0x63;
        prefix[count++]=0;
    }
    if(mode<2)prefix[count++]=THING_TYPE_SENSOR<<10;
    prefix[count++]=THING_TYPE_WEAPON<<10;
    things->squareFirstThings[0]=prefix[0];things->squareFirstThings[1]=THING_TYPE_GROUP<<10;
    w->dungeon->header.thingCounts[THING_TYPE_GROUP]=1;
    g->creatureType=CREATURE_TYPE_WIZARD_EYE;g->count=0;g->cells=0xff;g->direction=0;g->slot=THING_ENDOFLIST;g->behavior=DM1_BEHAVIOR_ATTACK;
    for(int i=1;i<4;i++)g->health[i]=0;
    authenticate_group_c04(things,g,things->rawThingData[THING_TYPE_GROUP]);
    w->dungeon->maps[0].allowedCreatureTypes[0]=CREATURE_TYPE_WIZARD_EYE;
    w->gameTick=w->timeline.nowTick=101;w->party.mapX=1;w->party.mapY=2;w->party.direction=0;
    w->party.champions[0].direction=0;w->party.champions[0].cell=0;
    w->party.champions[0].stamina.current=w->party.champions[0].stamina.maximum=100;
    w->party.champions[0].food=w->party.champions[0].water=1024;
    w->creatureAI[0].stateKind=AI_STATE_ATTACK;w->creatureAI[0].creatureType=g->creatureType;w->creatureAI[0].groupCells=0xff;w->creatureAI[0].groupDirection=0;
    w->pc34ActiveGroupSourceCount=1;w->pc34ActiveGroupDirections[0]=0;
    w->pc34ActiveGroupHistory[0].valid=1;w->pc34ActiveGroupHistory[0].groupThingIndex=0;
    w->pc34ActiveGroupHistory[0].priorMapX=2;w->pc34ActiveGroupHistory[0].priorMapY=1;
    F0730_COMBAT_RngInit_Compat(&w->masterRng,1);
    memset(&reaction,0,sizeof(reaction));memset(&result,0,sizeof(result));
    reaction.kind=TIMELINE_EVENT_CREATURE_REACTION;reaction.fireAtTick=101;reaction.mapIndex=0;reaction.mapX=reaction.mapY=1;
    reaction.aux0=0;reaction.aux1=g->creatureType;reaction.aux2=DM1_EVENT_REACTION_DANGER_ON_SQUARE;reaction.aux4=0x100;
    ok &= expect(F0721_TIMELINE_Schedule_Compat(&w->timeline,&reaction)&&F0887_ORCH_DispatchTimelineEvents_Compat(w,&result),"real native C29 dispatch reaches the physical movement owner");
    ok &= expect(w->creatureAI[0].groupMapX==1&&w->creatureAI[0].groupMapY==0,"native C29 actually moves the source C04 north onto the existing list");
    {
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(w->dungeon,things,0,1,0);
        for(int i=0;i<count;i++) {ok &= expect(t==prefix[i],"source F0163 preserves each original static/item prefix node in its exact order");if(t!=THING_NONE&&t!=THING_ENDOFLIST)t=F0512_DUNGEON_GetThingNext_Compat(things,t);}
        ok &= expect(t==(THING_TYPE_GROUP<<10)&&g->next==THING_ENDOFLIST&&read_u16_le_for_test(things->rawThingData[THING_TYPE_GROUP])==THING_ENDOFLIST,"moved native C04 is appended exactly once with raw/typed END");
        ok &= expect(things->weapons[0].next==(THING_TYPE_GROUP<<10)&&read_u16_le_for_test(things->rawThingData[THING_TYPE_WEAPON])==(THING_TYPE_GROUP<<10)&&things->weapons[0].type==30&&things->rawThingData[THING_TYPE_WEAPON][2]==30,"real preceding Rock gets the matching raw/typed Next while its material stays unchanged");
    }
    if(mode==0&&ok) {
        unsigned before=w->gameTick;
        ok &= expect(M11_GameView_HandleInput(&state,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&w->party.mapX==1&&w->party.mapY==1&&w->gameTick==before+1,"actual public UP reaches the vacated source square before using the occupied door button");
        before=w->gameTick;
        int clicked=M11_GameView_HandlePointerButton(&state,167,81,M11_DM1_MOUSE_MASK_LEFT);
        (void)M11_GameView_HandlePointerButtonRelease(&state,167,81,M11_DM1_MOUSE_MASK_LEFT);
        ok &= expect(clicked!=M11_GAME_INPUT_IGNORED&&w->gameTick==before+1,"real C080 occupied-door button retains native C00 ownership and ends exactly one input phase");
        int timers=0;
        for(int i=0;i<w->timeline.count;i++)if(w->timeline.events[i].kind==TIMELINE_EVENT_DOOR_ANIMATE&&w->timeline.events[i].mapX==1&&w->timeline.events[i].mapY==0){++timers;ok &= expect(w->timeline.events[i].fireAtTick==before+1,"real door command retains its native due T+1 timer");}
        ok &= expect(timers==1&&things->doors[0].next==(THING_TYPE_SENSOR<<10)&&read_u16_le_for_test(things->rawThingData[THING_TYPE_DOOR])==(THING_TYPE_SENSOR<<10)&&things->rawThingData[THING_TYPE_DOOR][2]==0x63,"one real door animation owner preserves structural Door/Sensor prefix and exact native door properties");
    }
    close_fixture_audio();F0883_WORLD_Free_Compat(w);return ok;
fail:
    close_fixture_audio();F0883_WORLD_Free_Compat(w);return 0;
}
int main(void)
{
    int ok=1;
    for(int mode=0;mode<3;mode++)ok &= chain_case(mode);
    return ok?0:1;
}
