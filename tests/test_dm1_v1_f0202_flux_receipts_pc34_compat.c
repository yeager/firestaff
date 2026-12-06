/* Real early-F0209 terrain integration, source-shaped not original media.
 * GROUP.C F0202:1485-1553/F0209:1923-1943. No fake active owner. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static ResidentTpFixture f;
static int source_capacity_retired(void)
{
    const unsigned char zero[sizeof(f.world.pc34ActiveGroupHistory[0])] = {0};
    /* SourceCount is admitted storage capacity, not the live owner count.
     * F0184 retirement clears the departed row without shrinking capacity. */
    return f.world.pc34ActiveGroupSourceCount == 1 &&
        !f.world.pc34ActiveGroupSourceSlotValid[0] &&
        f.world.pc34ActiveGroupSourceSlot[0] == -1 &&
        !f.world.pc34ActiveGroupDirections[0] &&
        !f.world.pc34ActiveGroupHomeMapX[0] &&
        !f.world.pc34ActiveGroupHomeMapY[0] &&
        !memcmp(zero, &f.world.pc34ActiveGroupHistory[0], sizeof(zero));
}


static struct DungeonDoor_Compat door;
static unsigned char rawDoor[4];
static struct DungeonTeleporter_Compat tps[2];
static unsigned char rawTps[12];
static unsigned random_source(uint32_t *seed,unsigned modulus)
{*seed=*seed*UINT32_C(0xBB40E62D)+UINT32_C(11);return ((*seed>>8)&0xffffu)%modulus;}
static int setup(int type)
{
    struct TickResult_Compat result;
    RT_CHECK(rt_init(&f,0));RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,"fa6b1aa29e191418713bf2cda93d962e",&f.dungeon.dm1OffPartyEditionPolicyBound,&f.dungeon.dm1OffPartyEditionPolicy));f.groups[0].creatureType=type;rt_group_raw(&f,0);
    f.world.creatureAI[0].creatureType=type;
    for(int m=0;m<2;m++)f.maps[m].allowedCreatureTypes[0]=type;
    f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);
    RT_CHECK(rt_c08(&f,100,DM1_EFFECT_SET)&&rt_dispatch(&f,100,&result)==1);
    RT_CHECK(!rt_ai_owners(&f)&&f.world.creatureAICount==0&&source_capacity_retired()&&rt_group_owners(&f,1,1,0)==1);
    RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].aux2==37&&f.world.timeline.events[0].fireAtTick==101);
    return 1;
}
static int setup_door(int vertical,int state)
{
    memset(&door,0,sizeof(door));memset(rawDoor,0,4);door.next=THING_ENDOFLIST;door.vertical=vertical;
    rt_word(rawDoor,door.next);rt_word(rawDoor+2,vertical<<5);
    f.things.doors=&door;f.things.doorCount=f.things.thingCounts[THING_TYPE_DOOR]=f.dungeon.header.thingCounts[THING_TYPE_DOOR]=1;
    f.things.rawThingData[THING_TYPE_DOOR]=rawDoor;f.squares[1][0]=(DUNGEON_ELEMENT_DOOR<<5)|state;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,THING_TYPE_DOOR<<10,THING_ENDOFLIST,1,0,0));
    return 1;
}
static int run(const char *mode)
{
    int pit=!strcmp(mode,"pit-levitating")||!strcmp(mode,"pit-grounded");
    int fake=!strcmp(mode,"fake-imaginary")||!strcmp(mode,"fake-open")||!strcmp(mode,"fake-closed");
    int nonmaterial=!strcmp(mode,"door-nonmaterial"),doorMode=!strncmp(mode,"door-",5);
    int flux=!strncmp(mode,"fluxcage-",9)&&strcmp(mode,"fluxcage-control"),arch=!strncmp(mode,"fluxcage-",9);
    int malformed=!strcmp(mode,"fluxcage-malformed")||!strcmp(mode,"fluxcage-bad-next");
    int wall=!strcmp(mode,"fluxcage-wall"),rehit=!strcmp(mode,"fluxcage-rehit"),wrap=!strcmp(mode,"fluxcage-wrap");
    uint8_t beforeFlags[4]={1,0,1,0};uint16_t beforeCount=wrap?65535:9;
    if(rehit)beforeFlags[3]=1;
    int crossin=!strcmp(mode,"tp-crossin");
    int type=arch?CREATURE_TYPE_LORD_CHAOS:nonmaterial?CREATURE_TYPE_GHOST:doorMode?CREATURE_TYPE_SCREAMER:!strcmp(mode,"pit-grounded")?CREATURE_TYPE_TROLIN:CREATURE_TYPE_WIZARD_EYE;
    int move=1,expectedMap=1,x=0,y=0;
    struct TickResult_Compat result;struct DM1CreatureInfo_Compat info;
    struct DungeonGroup_Compat beforeGroup;struct DungeonProjectile_Compat *originalC14;
    uint32_t expected;int expectedAspect=0;
    RT_CHECK(setup(type));
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,type,&info));
    if(pit){f.squares[1][0]=(DUNGEON_ELEMENT_PIT<<5)|8;move=!!(info.attributes&DM1_ATTR_LEVITATION);}
    if(fake){
        int open=!strcmp(mode,"fake-open"),imaginary=!strcmp(mode,"fake-imaginary");
        f.squares[1][0]=(DUNGEON_ELEMENT_FAKEWALL<<5)|(open?4:0)|(imaginary?1:0);move=open;
    }
    if(doorMode){
        int vertical=!strcmp(mode,"door-vertical");int destroyed=!strcmp(mode,"door-destroyed");
        RT_CHECK(setup_door(vertical,destroyed?5:nonmaterial?4:2));
        if(!nonmaterial)RT_CHECK(((info.attributes>>7)&3)==2);
        move=vertical||destroyed||nonmaterial;
    }
    if(arch){
        RT_CHECK(info.attributes&DM1_ATTR_ARCHENEMY);
        if(flux){
            /* An admitted loaded C15 floor record is all F0202 reads.
             * No C25/C24 lifecycle parity is claimed by this static field. */
            f.c15.next=THING_ENDOFLIST;f.c15.type=C050_EXPLOSION_FLUXCAGE;f.c15.centered=1;f.c15.attack=0;
            rt_word(f.rawC15,THING_ENDOFLIST);f.rawC15[2]=C050_EXPLOSION_FLUXCAGE|128;f.rawC15[3]=0;
            RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,THING_TYPE_EXPLOSION<<10,THING_ENDOFLIST,1,0,0));
        }move=!flux;
    }
    if(crossin){
        RT_CHECK(((info.properties>>12)&15)<10&&info.graphicInfo==0xB225);
        memset(tps,0,sizeof(tps));memset(rawTps,0,sizeof(rawTps));tps[0]=f.tp;memcpy(rawTps,f.rawTp,6);
        tps[1].next=THING_ENDOFLIST;tps[1].scope=3;tps[1].rotation=1;
        rt_word(rawTps+6,THING_ENDOFLIST);rt_word(rawTps+8,(1<<10)|(3<<13));
        f.things.teleporters=tps;f.things.rawThingData[THING_TYPE_TELEPORTER]=rawTps;
        f.things.teleporterCount=f.things.thingCounts[THING_TYPE_TELEPORTER]=f.dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=2;
        f.squares[1][0]=(DUNGEON_ELEMENT_TELEPORTER<<5)|8;
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(THING_TYPE_TELEPORTER<<10)|1,THING_ENDOFLIST,1,0,0));
        expectedMap=0;
    }
    if(wall)f.squares[1][0]=(DUNGEON_ELEMENT_WALL<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    if(!strcmp(mode,"fluxcage-malformed"))f.rawC15[3]^=1;
    if(!strcmp(mode,"fluxcage-bad-next")){f.c15.next=THING_NONE;rt_word(f.rawC15,THING_NONE);}
    memcpy(f.world.pc34F0202FluxCages,beforeFlags,4);f.world.pc34F0202FluxCageCount=beforeCount;
    beforeGroup=f.groups[0];originalC14=f.things.projectiles;expected=f.world.masterRng.seed;
    uint32_t originalSeed=expected;
    RT_CHECK(random_source(&expected,4)==3);
    if(crossin){
        /* Independent F0179 source formulas for one non-attacking Eye:
         * literal GraphicInfo B225: H3,V2,flip bit4, then deadline bit. */
        int h=(int)random_source(&expected,3);if(random_source(&expected,2))h=(-h)&7;
        int v=(int)random_source(&expected,2);if(random_source(&expected,2))v=(-v)&7;
        expectedAspect=h|(v<<3);if(random_source(&expected,2))expectedAspect|=64;
        (void)random_source(&expected,2);
    }
    RT_CHECK(rt_dispatch(&f,101,&result)==1);
    fprintf(stderr,"observed %s rng%08x expected%08x old%d new%d queue%d active%d\n",mode,(unsigned)f.world.masterRng.seed,(unsigned)expected,rt_group_owners(&f,1,1,0),rt_group_owners(&f,expectedMap,0,0),f.world.timeline.count,f.world.creatureAICount);
    if(malformed){
        RT_CHECK(f.world.masterRng.seed==originalSeed&&f.world.pc34F0202FluxCageCount==beforeCount&&!memcmp(f.world.pc34F0202FluxCages,beforeFlags,4));
        RT_CHECK(!memcmp(&beforeGroup,f.groups,sizeof(beforeGroup))&&rt_group_owners(&f,1,1,0)==1&&f.world.timeline.count==0&&source_capacity_retired());
        RT_CHECK(result.emissionCount==0);
        if(!strcmp(mode,"fluxcage-malformed"))RT_CHECK(f.rawC15[3]==1&&f.c15.attack==0);
        else RT_CHECK(f.c15.next==THING_NONE&&rt_read(f.rawC15)==THING_NONE);
        return 1;
    }
    uint8_t wantedFlags[4];memcpy(wantedFlags,beforeFlags,4);uint16_t wantedCount=beforeCount;
    if(flux&&!wall){wantedFlags[3]=1;wantedCount=(uint16_t)(wantedCount+1u);}
    RT_CHECK(f.world.pc34F0202FluxCageCount==wantedCount&&!memcmp(f.world.pc34F0202FluxCages,wantedFlags,4));
    RT_CHECK(f.world.masterRng.seed==expected&&f.things.projectiles==originalC14);
    if(!move){x=1;y=0;}
    RT_CHECK(rt_group_owners(&f,expectedMap,x,y)==1);
    if(move)RT_CHECK(!rt_group_owners(&f,1,1,0));
    RT_CHECK(f.groups[0].slot==beforeGroup.slot&&f.groups[0].cells==beforeGroup.cells&&f.groups[0].health[0]==100&&f.groups[0].creatureType==type);
    RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST);
    RT_CHECK(f.world.timeline.count==1);
    const struct TimelineEvent_Compat *e=f.world.timeline.events;
    RT_CHECK(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==expectedMap&&e->mapX==x&&e->mapY==y&&e->aux0==0&&e->aux1==type&&e->aux2==37&&e->aux3==0);
    RT_CHECK(e->aux4==(0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|(255-info.movementTicks)));
    if(crossin){
        RT_CHECK(e->fireAtTick==102&&rt_ai_owners(&f)==1&&f.world.creatureAICount==1&&f.world.pc34ActiveGroupSourceCount==1);
        RT_CHECK(f.world.pc34ActiveGroupSourceSlotValid[0]&&f.world.pc34ActiveGroupSourceSlot[0]==0);
        RT_CHECK(f.world.creatureAI[0].groupMapIndex==0&&f.world.creatureAI[0].groupMapX==0&&f.world.creatureAI[0].groupMapY==0);
        RT_CHECK(f.groups[0].direction==2&&((rt_read(f.rawGroups+14)>>8)&3)==2&&f.world.pc34ActiveGroupDirections[0]==2);
        RT_CHECK(f.world.creatureAI[0].aspect[0]==expectedAspect);
        RT_CHECK(f.world.pc34ActiveGroupHistory[0].valid&&f.world.pc34ActiveGroupHistory[0].groupThingIndex==0&&f.world.pc34ActiveGroupHistory[0].lastMoveTime==(unsigned char)(101-127));
        RT_CHECK(f.world.pc34ActiveGroupHistory[0].priorMapX==0&&f.world.pc34ActiveGroupHistory[0].priorMapY==0&&f.world.pc34ActiveGroupHomeMapX[0]==0&&f.world.pc34ActiveGroupHomeMapY[0]==0);
        RT_CHECK(f.things.teleporters==tps&&f.things.rawThingData[THING_TYPE_TELEPORTER]==rawTps&&tps[1].next==THING_ENDOFLIST&&rt_read(rawTps+6)==THING_ENDOFLIST);
    }else{
        int delay=16;if(delay<info.movementTicks*2)delay=info.movementTicks*2;
        RT_CHECK(e->fireAtTick==(uint32_t)(101+delay)&&!rt_ai_owners(&f)&&f.world.creatureAICount==0&&source_capacity_retired());
        RT_CHECK(f.groups[0].direction==beforeGroup.direction&&((rt_read(f.rawGroups+14)>>8)&3)==beforeGroup.direction);
    }
    return 1;
}
static int party_phase(const char *mode)
{
    int nonarch=!strcmp(mode,"onparty-nonarch-preserve");
    int won=!strcmp(mode,"onparty-gamewon-preserve");
    int type=nonarch?CREATURE_TYPE_WIZARD_EYE:CREATURE_TYPE_LORD_CHAOS;
    struct TickResult_Compat result;
    const uint8_t flags[4]={1,1,0,1};uint32_t seed;
    RT_CHECK(rt_init(&f,0));RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,"fa6b1aa29e191418713bf2cda93d962e",&f.dungeon.dm1OffPartyEditionPolicyBound,&f.dungeon.dm1OffPartyEditionPolicy));f.groups[0].creatureType=type;rt_group_raw(&f,0);f.world.creatureAI[0].creatureType=type;
    f.maps[0].allowedCreatureTypes[0]=type;
    RT_CHECK(rt_c08(&f,100,DM1_EFFECT_SET)&&rt_dispatch(&f,100,&result)==1);
    RT_CHECK(rt_ai_owners(&f)==1&&rt_group_owners(&f,0,1,0)==1&&f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==101);
    memcpy(f.world.pc34F0202FluxCages,flags,4);f.world.pc34F0202FluxCageCount=9;
    f.world.gameWon=won;f.world.freezeLifeTicks=100;seed=f.world.masterRng.seed;
    RT_CHECK(rt_dispatch(&f,101,&result)==1);
    if(won||nonarch){
        RT_CHECK(f.world.pc34F0202FluxCageCount==9&&!memcmp(f.world.pc34F0202FluxCages,flags,4)&&f.world.masterRng.seed==seed);
        if(won)RT_CHECK(f.world.timeline.count==0);
        else RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==105);
    }else{
        const uint8_t zero[4]={0};
        RT_CHECK(f.world.pc34F0202FluxCageCount==0&&!memcmp(f.world.pc34F0202FluxCages,zero,4));
    }
    return 1;
}
int main(int argc,char **argv)
{
    const char *mode=argc>1?argv[1]:"fluxcage-blocked";
    return (!strncmp(mode,"onparty-",8)?party_phase(mode):run(mode))?0:1;
}
