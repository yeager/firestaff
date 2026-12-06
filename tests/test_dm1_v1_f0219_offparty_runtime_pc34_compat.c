/* Genuine forward-time F0212/F0219/C49 with a real C08 cold move.
 * Source-shaped synthetic regression, not original-media evidence. */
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

static int launch_away(void)
{
    struct ProjectileCreateInput_Compat in;int slot=-1;memset(&in,0,sizeof(in));
    csb_v1_projectile_speed_normalization_set(0);
    in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;in.mapIndex=1;in.mapY=2;in.direction=1;in.cell=1;
    in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;in.firstMoveGraceFlag=1;in.currentTick=100;in.associatedThing=0xff83;
    return F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot)&&slot==0;
}
static int c14_owners(void)
{
    int n=0;
    for(int m=0;m<2;m++)for(int x=0;x<3;x++)for(int y=0;y<3;y++){
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);int guard=0;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&guard++<64){
            if(THING_GET_TYPE(t)==THING_TYPE_PROJECTILE&&THING_GET_INDEX(t)==0){
                const struct ProjectileInstance_Compat *live=f.world.projectiles.entries;
                RT_CHECK(m==live->mapIndex&&x==live->mapX&&y==live->mapY&&THING_GET_CELL(t)==live->cell);
                ++n;
            }
            t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
        }RT_CHECK(guard<64);
    }return n;
}
static int run(int sameDrain)
{
    struct TickResult_Compat result;
    struct TimelineEvent_Compat beforeMove;
    struct ProjectileInstance_Compat beforeRuntime;
    struct DungeonProjectile_Compat beforeTyped;
    struct RngState_Compat rng;
    unsigned char beforeRaw[8];
    struct DM1CreatureInfo_Compat info;
    int crossTick=sameDrain?103:101,coldTick=crossTick+1,index,delay;
    RT_CHECK(rt_init(&f,0));
    RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,
        "fa6b1aa29e191418713bf2cda93d962e",
        &f.dungeon.dm1OffPartyEditionPolicyBound, &f.dungeon.dm1OffPartyEditionPolicy));
    f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);
    RT_CHECK(rt_reaction(&f,110,37,1,1,0x100)&&rt_c08(&f,crossTick,DM1_EFFECT_SET));
    RT_CHECK(launch_away());
    RT_CHECK(rt_dispatch(&f,101,&result)>0);
    if(sameDrain)RT_CHECK(rt_dispatch(&f,103,&result)>0);
    RT_CHECK(!rt_ai_owners(&f)&&rt_group_owners(&f,1,1,0)==1);
    index=rt_c49_index(&f);
    RT_CHECK(index>=0&&f.world.timeline.events[index].fireAtTick==104);
    RT_CHECK(f.c14.eventIndex==index&&rt_read(f.rawC14+6)==(unsigned)index&&c14_owners()==1);
    beforeMove=f.world.timeline.events[index];beforeRuntime=f.world.projectiles.entries[0];beforeTyped=f.c14;
    memcpy(beforeRaw,f.rawC14,8);rng=f.world.masterRng;
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,f.groups[0].creatureType,&info));
    RT_CHECK(rt_dispatch(&f,coldTick,&result)==(sameDrain?2:1));
    RT_CHECK(f.world.masterRng.seed==rng.seed*UINT32_C(0xBB40E62D)+UINT32_C(11));
    RT_CHECK(!rt_ai_owners(&f)&&source_capacity_retired());
    RT_CHECK(rt_group_owners(&f,1,0,0)==1&&!rt_group_owners(&f,1,1,0));
    index=rt_c49_index(&f);RT_CHECK(index==0&&f.c14.eventIndex==0&&rt_read(f.rawC14+6)==0&&c14_owners()==1);
    if(!sameDrain){
        /* Cold C37 at102 pops before genuine C49T104; the new slowC37
         * must sort AFTER that C49. No fabricated future projectile. */
        beforeTyped.eventIndex=0;beforeRaw[6]=beforeRaw[7]=0;
        RT_CHECK(!memcmp(&beforeMove,f.world.timeline.events,sizeof(beforeMove)));
        RT_CHECK(!memcmp(&beforeRuntime,f.world.projectiles.entries,sizeof(beforeRuntime)));
        RT_CHECK(!memcmp(&beforeTyped,&f.c14,sizeof(beforeTyped))&&!memcmp(beforeRaw,f.rawC14,8));
    }else{
        /* At104 source type49 precedes37: the genuine C49 advances first,
         * then C37 pops and must still point at that new C49T107. */
        const struct ProjectileInstance_Compat *live=f.world.projectiles.entries;
        RT_CHECK(f.world.timeline.events[0].fireAtTick==107&&live->scheduledAtTick==107);
        RT_CHECK(f.world.timeline.events[0].mapIndex==live->mapIndex&&f.world.timeline.events[0].mapX==live->mapX&&f.world.timeline.events[0].mapY==live->mapY&&f.world.timeline.events[0].cell==live->cell);
        RT_CHECK(live->reserved3&&live->slotIndex==0&&live->reserved1==f.c14.slot);
    }
    delay=16;if(delay<info.movementTicks*2)delay=info.movementTicks*2;
    RT_CHECK(f.world.timeline.count==2&&f.world.timeline.events[1].aux2==37&&f.world.timeline.events[1].fireAtTick==(uint32_t)(coldTick+delay));
    RT_CHECK(f.world.timeline.events[1].mapIndex==1&&f.world.timeline.events[1].mapX==0&&f.world.timeline.events[1].mapY==0);
    return 1;
}
int main(int argc,char **argv){return run(argc>1&&!strcmp(argv[1],"same-drain"))?0:1;}
