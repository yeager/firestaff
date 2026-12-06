/* Real BOOT/PARTY producers and high-wariness TP guards; source-shaped,
 * never original-media or full generator/save-adoption lifetime evidence. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static ResidentTpFixture f;
static struct DungeonMapDesc_Compat maps[3];
static struct DungeonMapTiles_Compat tiles[3];
static unsigned char thirdSquares[9],rawDoors[8],rawTps[12];
static unsigned short columns[9];
static struct DungeonDoor_Compat doors[2];
static struct DungeonTeleporter_Compat tps[2];
static int program(const char *md5)
{
    DM1OffPartySourcePolicy p;int bound;
    RT_CHECK(dm1_v1_offparty_source_policy_bind_admitted_graphics(1,md5,&bound,&p));
    f.dungeon.dm1OffPartyEditionPolicyBound=bound;f.dungeon.dm1OffPartyEditionPolicy=p.timing;
    f.dungeon.dm1G0380AddressMode=p.addressMode;f.dungeon.dm1G0380NativeEndian=p.nativeEndian;
    return 1;
}
static int b_events(void)
{
    int n=0;for(int i=0;i<f.world.timeline.count;i++)n+=f.world.timeline.events[i].kind==TIMELINE_EVENT_CREATURE_REACTION&&f.world.timeline.events[i].aux0==0;return n;
}
static int b_owners(void)
{
    int n=0;for(int m=0;m<3;m++)for(int x=0;x<3;x++)for(int y=0;y<3;y++)n+=rt_group_owners(&f,m,x,y);return n;
}
static int setup(int targetAllowed,int count1,int rawEnd,int party,int partyScope,const char *md5)
{
    struct TickResult_Compat result;
    RT_CHECK(rt_init(&f,0));RT_CHECK(program(md5));
    RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO&&f.world.pc34F0209CurrentGroupThing==0);
    memcpy(maps,f.maps,sizeof(f.maps));maps[2]=maps[1];memcpy(tiles,f.tiles,sizeof(f.tiles));
    memset(thirdSquares,DUNGEON_ELEMENT_CORRIDOR<<5,9);tiles[2].squareData=thirdSquares;tiles[2].squareCount=9;
    memcpy(columns,f.columns,6*sizeof(columns[0]));for(int i=6;i<9;i++)columns[i]=1;
    f.dungeon.maps=maps;f.dungeon.tiles=tiles;f.dungeon.header.mapCount=3;
    f.dungeon.columnsCumulativeSquareFirstThingCount=columns;f.dungeon.dungeonColumnCount=9;
    f.groups[0].creatureType=CREATURE_TYPE_MATERIALIZER;rt_group_raw(&f,0);f.world.creatureAI[0].creatureType=CREATURE_TYPE_MATERIALIZER;
    maps[0].allowedCreatureTypes[0]=maps[1].allowedCreatureTypes[0]=CREATURE_TYPE_MATERIALIZER;
    maps[2].allowedCreatureTypes[0]=(unsigned char)targetAllowed;maps[2].creatureTypeCount=1;
    f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);
    RT_CHECK(rt_c08(&f,100,DM1_EFFECT_SET)&&rt_dispatch(&f,100,&result)==1);
    RT_CHECK(!rt_ai_owners(&f)&&rt_group_owners(&f,1,1,0)==1&&f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==101);
    /* The selected west square really owns C01->...; no currentgroup fake. */
    memset(tps,0,sizeof(tps));memset(rawTps,0,sizeof(rawTps));tps[0]=f.tp;memcpy(rawTps,f.rawTp,6);
    tps[1].next=THING_ENDOFLIST;tps[1].scope=partyScope?2:1;tps[1].rotation=1;tps[1].targetMapX=2;tps[1].targetMapIndex=2;
    rt_word(rawTps+6,THING_ENDOFLIST);rt_word(rawTps+8,2|(1<<10)|((unsigned)tps[1].scope<<13));rt_word(rawTps+10,2<<8);
    f.things.teleporters=tps;f.things.rawThingData[THING_TYPE_TELEPORTER]=rawTps;
    f.things.teleporterCount=f.things.thingCounts[THING_TYPE_TELEPORTER]=f.dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=2;
    f.squares[1][0]=(DUNGEON_ELEMENT_TELEPORTER<<5)|8;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(THING_TYPE_TELEPORTER<<10)|1,THING_ENDOFLIST,1,0,0));
    f.things.groupCount=f.things.thingCounts[THING_TYPE_GROUP]=f.dungeon.header.thingCounts[THING_TYPE_GROUP]=2;
    f.groups[1]=f.groups[0];f.groups[1].next=f.groups[1].slot=THING_ENDOFLIST;f.groups[1].direction=0;
    f.groups[1].creatureType=party?CREATURE_TYPE_GIANT_WASP:targetAllowed;rt_group_raw(&f,1);
    if(party){
        /* Genuine F0195/F0183/F0180 creates A's party owner, faster native
         * priority than B. Its actual1997 runs before B's cold event101. */
        maps[0].creatureTypeCount=2;maps[0].allowedCreatureTypes[1]=CREATURE_TYPE_GIANT_WASP;
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(2u<<14)|(THING_TYPE_GROUP<<10)|1,THING_ENDOFLIST,0,0,0));
        memset(&result,0,sizeof(result));RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
        RT_CHECK(f.world.creatureAICount==1&&f.world.creatureAI[0].reserved0==1&&f.world.timeline.count==2&&f.world.timeline.events[0].aux0==1);
    }else{
        /* A real raw Door->Group link produces Next0x1001: native LEbyte1,
         * BEbyte16. Group1 is a loaded offparty owner, not a fake AI row. */
        int di=count1?0:1;
        memset(doors,0,sizeof(doors));memset(rawDoors,0,sizeof(rawDoors));
        for(int i=0;i<2;i++){doors[i].next=THING_NONE;rt_word(rawDoors+4*i,THING_NONE);}
        doors[di].next=THING_ENDOFLIST;rt_word(rawDoors+4*di,THING_ENDOFLIST);
        f.things.doors=doors;f.things.rawThingData[THING_TYPE_DOOR]=rawDoors;
        f.things.doorCount=f.things.thingCounts[THING_TYPE_DOOR]=f.dungeon.header.thingCounts[THING_TYPE_DOOR]=count1?1:2;
        thirdSquares[0]=DUNGEON_ELEMENT_DOOR<<5;
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(THING_TYPE_DOOR<<10)|di,THING_ENDOFLIST,2,0,0));
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(THING_TYPE_GROUP<<10)|1,THING_ENDOFLIST,2,0,rawEnd?1:0));
        if(!rawEnd)RT_CHECK(rt_read(rawDoors+4*di)==((THING_TYPE_GROUP<<10)|1));
    }
    return 1;
}
static int slot_reuse_read(void)
{
    DM1G0380RawPool pools[16];DM1G0380ReadReceipt r;uint16_t thing=f.world.pc34F0209CurrentGroupThing;
    RT_CHECK(thing==((2u<<14)|(THING_TYPE_GROUP<<10)|1)&&f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997);
    for(int i=0;i<16;i++)pools[i]=(DM1G0380RawPool){f.things.rawThingData[i],(size_t)f.things.thingCounts[i]*s_thingDataByteCount[i],f.things.thingCounts[i],s_thingDataByteCount[i]};
    RT_CHECK(dm1_g0380_read_allowed(pools,thing,f.dungeon.dm1G0380AddressMode,f.dungeon.dm1G0380NativeEndian,maps[2].allowedCreatureTypes,1,&r)&&r.derivedType==CREATURE_TYPE_GIANT_WASP&&!r.allowed);
    /* Explicit current-raw slot-reuse seam AFTER a real party producer.
     * This is not a full native F0190/F0185 lifecycle or another1997 event. */
    f.groups[1].creatureType=CREATURE_TYPE_MATERIALIZER;rt_group_raw(&f,1);
    RT_CHECK(dm1_g0380_read_allowed(pools,thing,f.dungeon.dm1G0380AddressMode,f.dungeon.dm1G0380NativeEndian,maps[2].allowedCreatureTypes,1,&r)&&r.derivedType==CREATURE_TYPE_MATERIALIZER&&r.allowed);
    RT_CHECK(f.world.pc34F0209CurrentGroupThing==thing&&f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997);
    return 1;
}
static int run(const char *mode)
{
    int party=!strncmp(mode,"party-",6),reuse=!strcmp(mode,"party-slot-reuse");
    int be=strstr(mode,"-be-")!=NULL||!strcmp(mode,"boot-st11-typed");
    int st10=!strcmp(mode,"boot-st10-index"),st11=!strcmp(mode,"boot-st11-typed");
    int shortPool=!strcmp(mode,"boot-count1"),missing=!strcmp(mode,"missing-program-metadata");
    int unsupported=shortPool||missing,scope=!strcmp(mode,"tp-party-scope-count1");
    int end=!strcmp(mode,"boot-false254")||!strcmp(mode,"boot-be-false255"),allow=strstr(mode,"-allow")!=NULL;
    int wanted=party?(allow?CREATURE_TYPE_GIANT_WASP:CREATURE_TYPE_MATERIALIZER):allow?(be?16:1):CREATURE_TYPE_MATERIALIZER;
    const char *md5=st10?"b3cfd84e44cdf07ce2eeba47e87f772b":(be||st11)?"5095a13692702235d2e74f6b2b1367a9":"fa6b1aa29e191418713bf2cda93d962e";
    struct TickResult_Compat result;struct DM1CreatureInfo_Compat info;struct RngState_Compat rng;
    RT_CHECK(setup(wanted,shortPool||scope,end,party,scope,md5));
    if(missing){f.dungeon.dm1G0380AddressMode=0;f.dungeon.dm1G0380NativeEndian=0;}
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,CREATURE_TYPE_MATERIALIZER,&info)&&((info.properties>>12)&15)>=10&&!(info.attributes&DM1_ATTR_ARCHENEMY));
    rng=f.world.masterRng;RT_CHECK(rt_dispatch(&f,101,&result)==(party?2:1));
    fprintf(stderr,"observed %s phase%d thing%04x owners%d old%d target%d Bnext%d rawNext%04x\n",mode,f.world.pc34F0209CurrentGroupPhase,f.world.pc34F0209CurrentGroupThing,b_owners(),rt_group_owners(&f,1,1,0),rt_group_owners(&f,2,2,0),b_events(),f.groups[0].next);
    if(party)RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997&&f.world.pc34F0209CurrentGroupThing==((2u<<14)|(THING_TYPE_GROUP<<10)|1));
    else RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO&&f.world.pc34F0209CurrentGroupThing==0);
    if(unsupported){
        RT_CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng))&&rt_group_owners(&f,1,1,0)==1&&b_events()==0&&result.emissionCount==0);return 1;
    }
    if(!party)RT_CHECK(f.world.masterRng.seed==rng.seed*UINT32_C(0xBB40E62D)+UINT32_C(11));
    if(st10){
        RT_CHECK(rt_group_owners(&f,2,2,0)==1&&b_owners()==1&&b_events()==1&&f.groups[0].direction==2);
    }else if(scope){
        RT_CHECK(rt_group_owners(&f,1,0,0)==1&&b_owners()==1&&b_events()==1);
    }else if(allow){
        /* Stale-byte/type guard admits, but real F0267 removes current B
         * because only the stale type is allowed on the destination map. */
        RT_CHECK(b_owners()==0&&f.groups[0].next==THING_NONE&&rt_read(f.rawGroups)==THING_NONE&&b_events()==0&&f.groups[0].direction==2);
    }else{
        /* Known false is ordinary selected-direction blocking, NOT an
         * unsupported receipt: one draw and exact slow C37 must remain. */
        RT_CHECK(rt_group_owners(&f,1,1,0)==1&&b_owners()==1&&b_events()==1);
    }
    if(!st10&&!allow)RT_CHECK(f.groups[0].direction==1&&((rt_read(f.rawGroups+14)>>8)&3)==1);
    for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.world.timeline.events+i;
        if(e->kind!=TIMELINE_EVENT_CREATURE_REACTION||e->aux0!=0)continue;
        int delay=f.dungeon.dm1OffPartyEditionPolicy==DM1_OFFPARTY_EARLY_MIN10?10:16;
        if(delay<info.movementTicks*2)delay=info.movementTicks*2;
        RT_CHECK(e->aux2==37&&e->aux3==0&&e->aux4==(0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|(255-info.movementTicks)));
        RT_CHECK(e->fireAtTick==(uint32_t)(st10?102:101+delay));
        RT_CHECK(e->mapIndex==(st10?2:1)&&e->mapX==(st10?2:scope?0:1)&&e->mapY==0);
    }
    if(reuse)RT_CHECK(slot_reuse_read());
    return 1;
}
int main(int argc,char **argv){return run(argc>1?argv[1]:"boot-le-allow")?0:1;}
