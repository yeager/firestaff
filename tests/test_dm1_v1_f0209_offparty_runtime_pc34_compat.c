/* Source-shaped early off-party F0209. Never original-media proof. */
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

static int run(const char *mode)
{
    struct TickResult_Compat result;
    struct DM1CreatureInfo_Compat info;
    struct DungeonGroup_Compat groupBefore;
    unsigned char rawBefore[16];
    struct RngState_Compat rng;
    int bounds=!strcmp(mode,"bounds"),stale=!strcmp(mode,"raw-free");
    int blocked=!strcmp(mode,"blocked")||bounds,freeze=!strcmp(mode,"freeze");
    int late=!strcmp(mode,"late"),disallowed=!strcmp(mode,"disallowed")||stale;
    int type=!strcmp(mode,"c32")?32:!strcmp(mode,"c33")?33:!strcmp(mode,"c38")?38:(disallowed&&!stale)?34:37;
    int tick=late?107:101, direction, x=1,y=0,delay;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    RT_CHECK(rt_init(&f,0));
    RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,
        "fa6b1aa29e191418713bf2cda93d962e",
        &f.dungeon.dm1OffPartyEditionPolicyBound, &f.dungeon.dm1OffPartyEditionPolicy));
    f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);
    RT_CHECK(rt_reaction(&f,110,37,1,1,0x100)&&rt_c08(&f,100,DM1_EFFECT_SET));
    (void)rt_dispatch(&f,100,&result);
    RT_CHECK(rt_ai_owners(&f)==0&&source_capacity_retired());
    RT_CHECK(rt_group_owners(&f,1,1,0)==1&&rt_group_owners(&f,0,1,1)==0);
    RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].aux2==37&&f.world.timeline.events[0].fireAtTick==101);
    /* Alternate admitted source event classes exercise the same branch.
     * The initial crossout producer and floor transport remain real. */
    f.world.timeline.events[0].aux2=type;
    if(bounds)f.world.masterRng.seed=0; /* Synthetic source-contract input: next RANDOM4=N, outside y=0. */
    if(stale)rt_word(f.rawGroups,THING_NONE); /* Typed/SFT still live: rejected raw owner. */
    rng=f.world.masterRng;
    uint32_t expected=(rng.seed*UINT32_C(0xBB40E62D))+UINT32_C(11);
    direction=(int)(((expected>>8)&0xffffu)%4u);
    RT_CHECK(direction==(bounds?0:3)); /* Fixed source seed: chosen west; east is free. */
    if(blocked&&!bounds)f.squares[1][0]=DUNGEON_ELEMENT_WALL<<5;
    if(freeze)f.world.freezeLifeTicks=100;
    groupBefore=f.groups[0];memcpy(rawBefore,f.rawGroups,16);
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,f.groups[0].creatureType,&info));
    RT_CHECK(rt_dispatch(&f,tick,&result)>0);
    RT_CHECK(rt_ai_owners(&f)==0&&f.world.creatureAICount==0&&source_capacity_retired());
    if(disallowed){
        RT_CHECK(f.world.timeline.count==0&&!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    }else{
        RT_CHECK(f.world.masterRng.seed==expected);
        if(!blocked){x+=dx[direction];y+=dy[direction];}
        RT_CHECK(rt_group_owners(&f,1,x,y)==1);
        if(!blocked)RT_CHECK(!rt_group_owners(&f,1,1,0));
        RT_CHECK(f.world.timeline.count==1);
        const struct TimelineEvent_Compat *e=f.world.timeline.events;
        delay=16;if(delay<info.movementTicks*2)delay=info.movementTicks*2;
        RT_CHECK(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==1&&e->mapX==x&&e->mapY==y);
        RT_CHECK(e->aux0==0&&e->aux1==f.groups[0].creatureType&&e->aux2==37&&e->aux3==0);
        RT_CHECK(e->fireAtTick==(uint32_t)(tick+delay));
        RT_CHECK(e->aux4==(0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|(255-info.movementTicks)));
    }
    /* Ordinary random movement must not turn facing or change C04 cells,
     * possessions, health, packed behavior/count, or any raw owner byte. */
    RT_CHECK(!memcmp(&groupBefore,&f.groups[0],sizeof(groupBefore))&&!memcmp(rawBefore,f.rawGroups,16));
    return 1;
}
int main(int argc,char **argv){return run(argc>1?argv[1]:"corridor")?0:1;}
