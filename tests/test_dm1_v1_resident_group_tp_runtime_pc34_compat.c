/* Native resident transport: source-shaped synthetic checks, not media parity.
 * MOVESENS.C F0267:857-885 preserves same-map ACTIVE_GROUP and event order. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static ResidentTpFixture f;
static int run(const char *mode)
{
    int attack=!strcmp(mode,"attack"),crossin=!strcmp(mode,"crossin");
    int crossout=!strcmp(mode,"crossout-transfer")||!strcmp(mode,"crossout-followup");
    int blocked=!strcmp(mode,"blocked"),dest=crossin||crossout?1:0,due=101;
    struct TickResult_Compat result;struct RngState_Compat rng;
    RT_CHECK(rt_init(&f,0));
    /* Explicit source-edition fixture admission; raw tables alone are not policy. */
    RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,
        "fa6b1aa29e191418713bf2cda93d962e",
        &f.dungeon.dm1OffPartyEditionPolicyBound,&f.dungeon.dm1OffPartyEditionPolicy));
    f.tp.targetMapIndex=dest;rt_word(f.rawTp+4,dest<<8);
    if(attack){f.groups[0].behavior=DM1_BEHAVIOR_ATTACK;rt_group_raw(&f,0);f.world.creatureAI[0].stateKind=AI_STATE_ATTACK;f.world.creatureAI[0].aspect[0]=0x92;}
    if(crossin){f.world.partyMapIndex=f.world.party.mapIndex=1;f.world.creatureAICount=f.world.pc34ActiveGroupSourceCount=0;f.world.pc34ActiveGroupSourceSlotValid[0]=0;}
    if(blocked){f.world.party.mapX=1;f.world.party.mapY=0;}
    RT_CHECK(rt_reaction(&f,110,37,1,1,0x100));RT_CHECK(rt_c08(&f,100,DM1_EFFECT_SET));
    rng=f.world.masterRng;(void)rt_dispatch(&f,100,&result);
    RT_CHECK(!rt_group_owners(&f,0,1,1));
    if(blocked){
        RT_CHECK(!rt_ai_owners(&f)&&!rt_group_owners(&f,0,1,0)&&!rt_reactions(&f,0,1,1));
        int retry=0;for(int i=0;i<f.world.timeline.count;i++)retry+=f.world.timeline.events[i].kind==TIMELINE_EVENT_MOVE_GROUP_SILENT&&f.world.timeline.events[i].fireAtTick==105;
        RT_CHECK(retry==1);f.world.party.mapX=f.world.party.mapY=2;(void)rt_dispatch(&f,105,&result);due=106;
    }
    RT_CHECK(rt_ai_owners(&f)==(crossout?0:1)&&rt_group_owners(&f,dest,1,0)==1);
    RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST);
    RT_CHECK(!rt_reactions(&f,0,1,1));
    int n=0;for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.world.timeline.events+i;
        if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==dest&&e->mapX==1&&e->mapY==0){n++;RT_CHECK(e->aux2==37&&e->fireAtTick==(unsigned)due&&e->aux3==0);}
    }RT_CHECK(n==1);
    if(!crossin&&!crossout&&!blocked){
        RT_CHECK(f.world.pc34ActiveGroupSourceSlot[0]==3&&f.world.pc34ActiveGroupSourceSlotValid[0]);
        RT_CHECK(f.world.pc34ActiveGroupHomeMapX[0]==2&&f.world.pc34ActiveGroupHomeMapY[0]==1&&f.world.pc34ActiveGroupHistory[0].lastMoveTime==40);
        RT_CHECK(f.world.creatureAI[0].groupMapX==1&&f.world.creatureAI[0].groupMapY==0&&f.world.creatureAI[0].aspect[0]==0x12);
        RT_CHECK(f.world.pc34ActiveGroupDirections[0]==1&&f.groups[0].direction==1&&!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    }
    if(!strcmp(mode,"crossout-transfer"))return 1;
    /* Positive same-map continuation control uses a real C08 CLEAR. Leaving
     * the only exit as active TP would force a source-correct loopback whose
     * F0180->F0181 ordering can remove its new same-square event. */
    if(!crossout){RT_CHECK(rt_c08(&f,(int)f.world.gameTick,DM1_EFFECT_CLEAR));(void)rt_dispatch(&f,(int)f.world.gameTick,&result);RT_CHECK(!(f.squares[0][4]&8));}
    RT_CHECK(rt_dispatch(&f,due,&result)>0);
    int nextX=1;
    int nextY=(!crossin&&!blocked&&!crossout)?1:0;
    if(!crossout){
        RT_CHECK(rt_ai_owners(&f)==1&&f.world.creatureAI[0].reserved0==0);
        RT_CHECK(f.world.creatureAI[0].groupMapIndex==dest&&f.world.creatureAI[0].groupMapX==nextX&&f.world.creatureAI[0].groupMapY==nextY);
        RT_CHECK(rt_group_owners(&f,dest,nextX,nextY)==1);
        if(!crossin&&!blocked)RT_CHECK(!rt_group_owners(&f,dest,1,0));
        RT_CHECK(f.groups[0].creatureType==CREATURE_TYPE_WIZARD_EYE&&f.groups[0].count==0&&f.groups[0].health[0]==100);
        RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST&&f.rawGroups[4]==f.groups[0].creatureType);
    }
    int next=0;for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.world.timeline.events+i;
        if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==0&&e->fireAtTick>(unsigned)due){
            next++;if(!crossout)RT_CHECK(e->mapIndex==dest&&e->mapX==nextX&&e->mapY==nextY&&e->aux1==f.groups[0].creatureType&&e->aux2==37);
            if(crossout){
                RT_CHECK(e->mapIndex==dest&&e->aux2==DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
                RT_CHECK(rt_group_owners(&f,dest,e->mapX,e->mapY)==1);
                RT_CHECK(rt_ai_owners(&f)==0);
                RT_CHECK(e->fireAtTick-due>=16);
            }
        }
    }
    RT_CHECK(next>0);return 1;
}
int main(int argc,char **argv){return run(argc>1?argv[1]:"same")?0:1;}
