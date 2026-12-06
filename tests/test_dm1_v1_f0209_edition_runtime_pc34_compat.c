/* Native source-only policy control: real C08 map0->map3, real next C37,
 * no projectile launch or context prerequisite, no movement override.
 * DEFS.H:1342 fixes Wizard Eye as C03. DUNGEON.C G0243 row3:682
 * gives MovementTicks10; GROUP.C:1934-1938 therefore gives early20,
 * distance-three late48, and source C37 priority255-10=245.
 * The previous fixture's18 was a Worm-row field mix-up, not a runtime
 * expectation to preserve. Keep the original frozen RED separately. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static struct {
    ResidentTpFixture base;
    struct DungeonMapDesc_Compat maps[4];
    struct DungeonMapTiles_Compat tiles[4];
    unsigned char squares[4][9];
    unsigned short columns[12];
} f;
typedef struct Outcome {
    struct DungeonGroup_Compat group;
    unsigned char raw[16];
    struct TimelineQueue_Compat timeline;
    struct RngState_Compat rng;
    int aiCount,sourceSlotValid,sourceSlot,physical;
    struct TickResult_Compat result;
} Outcome;
static int dispatch(int tick,int contextMode,struct TickResult_Compat *result)
{
    struct GameWorld_Compat *w=&f.base.world;DM1RuntimeContext_Compat context;
    memset(&context,0,sizeof(context));memset(result,0,sizeof(*result));
    w->gameTick=w->timeline.nowTick=tick;
    if(!contextMode)return F0887_ORCH_DispatchTimelineEvents_Compat(w,result);
    context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=contextMode==1?DM1_F0216_SOURCE_LEGACY:DM1_F0216_SOURCE_PC34;
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(w,result,&context);
}
static int run_one(const char *md5,int expectedPolicy,int contextMode,int scope,int unknownAfterBind,Outcome *out)
{
    ResidentTpFixture *b=&f.base;struct TickResult_Compat result;
    struct DM1CreatureInfo_Compat info;struct DungeonGroup_Compat beforeGroup;
    unsigned char beforeRaw[16];struct RngState_Compat beforeRng;
    memset(&f,0,sizeof(f));RT_CHECK(rt_init(b,0));
    /* Four independent map tiles and X-major cumulative columns. Source
     * map0 has the only Thing list until native F0267 inserts on map3. */
    for(int m=0;m<4;m++){
        f.maps[m]=b->maps[0];f.tiles[m].squareData=f.squares[m];f.tiles[m].squareCount=9;
        memset(f.squares[m],DUNGEON_ELEMENT_CORRIDOR<<5,9);
        for(int x=0;x<3;x++)f.columns[m*3+x]=(m==0&&x<2)?0:1;
    }
    memcpy(f.squares[0],b->squares[0],9);
    b->dungeon.maps=f.maps;b->dungeon.tiles=f.tiles;b->dungeon.header.mapCount=4;
    b->dungeon.columnsCumulativeSquareFirstThingCount=f.columns;b->dungeon.dungeonColumnCount=12;
    b->tp.targetMapIndex=3;rt_word(b->rawTp+4,3<<8);
    if(unknownAfterBind){
        RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,"fa6b1aa29e191418713bf2cda93d962e",&b->dungeon.dm1OffPartyEditionPolicyBound,&b->dungeon.dm1OffPartyEditionPolicy));
        RT_CHECK(!dm1_v1_offparty_policy_bind_admitted_graphics(1,md5,&b->dungeon.dm1OffPartyEditionPolicyBound,&b->dungeon.dm1OffPartyEditionPolicy));
    }else{
        int resolved=dm1_v1_offparty_policy_bind_admitted_graphics(scope,md5,&b->dungeon.dm1OffPartyEditionPolicyBound,&b->dungeon.dm1OffPartyEditionPolicy);
        RT_CHECK(resolved==(scope&&expectedPolicy!=0));
    }
    RT_CHECK(b->dungeon.dm1OffPartyEditionPolicy==expectedPolicy);
    RT_CHECK(b->dungeon.dm1OffPartyEditionPolicyBound==(scope?1:0));
    RT_CHECK(rt_reaction(b,110,37,1,1,0x100)&&rt_c08(b,100,DM1_EFFECT_SET));
    RT_CHECK(dispatch(100,contextMode,&result)>0);
    RT_CHECK(!rt_ai_owners(b)&&rt_group_owners(b,3,1,0)==1&&!rt_group_owners(b,0,1,1));
    RT_CHECK(b->world.timeline.count==1&&b->world.timeline.events[0].mapIndex==3&&b->world.timeline.events[0].fireAtTick==101&&b->world.timeline.events[0].aux2==37);
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&b->world,b->groups[0].creatureType,&info)&&info.movementTicks==10);
    beforeRng=b->world.masterRng;beforeGroup=b->groups[0];memcpy(beforeRaw,b->rawGroups,16);
    uint32_t expectedRng=beforeRng.seed*UINT32_C(0xBB40E62D)+UINT32_C(11);
    int direction=(int)(((expectedRng>>8)&0xffffu)%4u);RT_CHECK(direction==3);
    RT_CHECK(dispatch(101,contextMode,&result)>0);
    if(expectedPolicy){
        int delay=expectedPolicy==DM1_OFFPARTY_EARLY_MIN10?20:48;
        RT_CHECK(b->world.masterRng.seed==expectedRng&&rt_group_owners(b,3,0,0)==1&&!rt_group_owners(b,3,1,0));
        RT_CHECK(b->world.timeline.count==1);
        const struct TimelineEvent_Compat *e=b->world.timeline.events;
        RT_CHECK(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->fireAtTick==(unsigned)(101+delay)&&e->mapIndex==3&&e->mapX==0&&e->mapY==0);
        RT_CHECK(e->aux0==0&&e->aux1==b->groups[0].creatureType&&e->aux2==37&&e->aux3==0&&e->aux4==(0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|(255-10)));
    }else{
        RT_CHECK(b->world.timeline.count==0&&!memcmp(&beforeRng,&b->world.masterRng,sizeof(beforeRng))&&rt_group_owners(b,3,1,0)==1);
    }
    RT_CHECK(!rt_ai_owners(b)&&!b->world.creatureAICount&&!b->world.pc34ActiveGroupSourceSlotValid[0]&&b->world.pc34ActiveGroupSourceSlot[0]==-1);
    RT_CHECK(!memcmp(&beforeGroup,b->groups,sizeof(beforeGroup))&&!memcmp(beforeRaw,b->rawGroups,16));
    memset(out,0,sizeof(*out));out->group=b->groups[0];memcpy(out->raw,b->rawGroups,16);
    out->timeline=b->world.timeline;out->rng=b->world.masterRng;out->aiCount=b->world.creatureAICount;
    out->sourceSlotValid=b->world.pc34ActiveGroupSourceSlotValid[0];out->sourceSlot=b->world.pc34ActiveGroupSourceSlot[0];
    out->physical=rt_group_owners(b,3,expectedPolicy?0:1,0);out->result=result;
    return 1;
}
int main(void)
{
    static const struct {const char *name,*md5;int policy,scope,unknown;} cases[]={
        {"PC34","fa6b1aa29e191418713bf2cda93d962e",DM1_OFFPARTY_MAP_DISTANCE16,1,0},
        {"A36","7f9458e4a3972d06e649a6fa85a7f34b",DM1_OFFPARTY_MAP_DISTANCE16,1,0},
        {"ST10","b3cfd84e44cdf07ce2eeba47e87f772b",DM1_OFFPARTY_EARLY_MIN10,1,0},
        {"ST12","9ce2eaf7a9e78620e3f17594437caffa",DM1_OFFPARTY_MAP_DISTANCE16,1,0},
        {"IIGS","1045a36952e64eb2bc7b4c7b2965b112",DM1_OFFPARTY_MAP_DISTANCE16,1,0},
        {"unknown-clear","00000000000000000000000000000000",0,1,1},
        {"CSB-scope-deny","fa6b1aa29e191418713bf2cda93d962e",0,0,0}
    };
    static Outcome expected,actual;
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);i++){
        if(!run_one(cases[i].md5,cases[i].policy,0,cases[i].scope,cases[i].unknown,&expected))return 1;
        for(int context=1;context<=2;context++){
            if(!run_one(cases[i].md5,cases[i].policy,context,cases[i].scope,cases[i].unknown,&actual))return 1;
            if(memcmp(&expected,&actual,sizeof(expected))){fprintf(stderr,"FAIL %s context%d differs from public no-context\n",cases[i].name,context);return 1;}
        }
        printf("native %s no-context/LEGACY/PC34 outcomes identical policy%d\n",cases[i].name,cases[i].policy);
    }
    return 0;
}
