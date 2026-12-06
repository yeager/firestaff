/* Source-shaped metadata producer checks. No native save-adoption claim. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static ResidentTpFixture f;
static int run(const char *mode)
{
    int offparty=!strcmp(mode,"offparty"),freeze=!strcmp(mode,"freeze");
    int won=!strcmp(mode,"gamewon"),bad=!strcmp(mode,"missing-receipt");
    int leave=!strcmp(mode,"party-to-offparty"),refreeze=!strcmp(mode,"freeze-after-party");
    struct TickResult_Compat result;struct RngState_Compat rng;
    int type=won?CREATURE_TYPE_LORD_CHAOS:CREATURE_TYPE_WIZARD_EYE;
    RT_CHECK(rt_init(&f,0));
    DM1OffPartySourcePolicy program;int bound;
    RT_CHECK(dm1_v1_offparty_source_policy_bind_admitted_graphics(1,"fa6b1aa29e191418713bf2cda93d962e",&bound,&program));
    f.dungeon.dm1OffPartyEditionPolicyBound=bound;f.dungeon.dm1OffPartyEditionPolicy=program.timing;
    f.dungeon.dm1G0380AddressMode=program.addressMode;f.dungeon.dm1G0380NativeEndian=program.nativeEndian;
    RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO&&f.world.pc34F0209CurrentGroupThing==0);
    if(!strcmp(mode,"boot"))return 1;
    f.groups[0].creatureType=type;rt_group_raw(&f,0);f.world.creatureAI[0].creatureType=type;
    for(int m=0;m<2;m++)f.maps[m].allowedCreatureTypes[0]=type;
    if(offparty){f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);}
    RT_CHECK(rt_c08(&f,100,DM1_EFFECT_SET)&&rt_dispatch(&f,100,&result)==1);
    RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO&&f.world.pc34F0209CurrentGroupThing==0);
    if(!offparty){
        /* Exact actual floor Thing can carry cell bits. Capturing a forged
         * (C04<<10)|aux0 would lose this authenticated square identity. */
        int index=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(&f.dungeon,0,1,0);
        RT_CHECK(index>=0&&f.heads[index]==(THING_TYPE_GROUP<<10));f.heads[index]|=2u<<14;
        if(leave){f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);}
        else if(!won&&!freeze&&!bad){RT_CHECK(rt_c08(&f,100,DM1_EFFECT_CLEAR)&&rt_dispatch(&f,100,&result)==1);}
    }
    if(freeze)f.world.freezeLifeTicks=100;
    if(won)f.world.gameWon=1;
    if(bad)f.world.timeline.events[0].aux1++;
    rng=f.world.masterRng;
    RT_CHECK(rt_dispatch(&f,101,&result)==1);
    if(offparty||freeze||won||bad){
        RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO&&f.world.pc34F0209CurrentGroupThing==0);
        if(!offparty)RT_CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    }else{
        RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997&&f.world.pc34F0209CurrentGroupThing==((2u<<14)|(THING_TYPE_GROUP<<10)));
        if(leave){
            RT_CHECK(f.world.creatureAICount==0&&rt_group_owners(&f,1,1,0)==1&&f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==102);
            RT_CHECK(rt_dispatch(&f,102,&result)==1);
            RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997&&f.world.pc34F0209CurrentGroupThing==((2u<<14)|(THING_TYPE_GROUP<<10))&&f.world.creatureAICount==0);
        }
        if(refreeze){
            struct TimelineEvent_Compat next;RT_CHECK(f.world.creatureAICount==1&&F0722_TIMELINE_Peek_Compat(&f.world.timeline,&next)&&next.fireAtTick>101);
            rng=f.world.masterRng;f.world.freezeLifeTicks=100;RT_CHECK(rt_dispatch(&f,(int)next.fireAtTick,&result)>0);
            RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997&&f.world.pc34F0209CurrentGroupThing==((2u<<14)|(THING_TYPE_GROUP<<10))&&!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
        }
    }
    return 1;
}
int main(int argc,char **argv){return run(argc>1?argv[1]:"party")?0:1;}
