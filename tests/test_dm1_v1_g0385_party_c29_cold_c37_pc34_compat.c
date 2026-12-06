/* Synthetic native floor/source-dispatch proof, not an original-media or
 * C050 creation/C24-lifecycle claim. Cages are genuine congruent C15 owners
 * linked by F0514, not runtime-only movement flags. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static ResidentTpFixture f;
static struct DungeonTeleporter_Compat tp[2];
static unsigned char rawTp[12];
static struct DungeonExplosion_Compat cage[7];
static unsigned char rawCage[28];
static unsigned short heads[12];

static int run(void)
{
    struct TickResult_Compat result;
    DM1OffPartySourcePolicy policy;int bound;
    const int xy[7][3]={{0,0,0},{0,2,0},{0,1,1},{1,1,0},{1,2,1},{1,1,2},{1,0,1}};
    RT_CHECK(rt_init(&f,0));
    RT_CHECK(dm1_v1_offparty_source_policy_bind_admitted_graphics(1,
        "fa6b1aa29e191418713bf2cda93d962e",&bound,&policy));
    f.dungeon.dm1OffPartyEditionPolicyBound=bound;f.dungeon.dm1OffPartyEditionPolicy=policy.timing;
    f.dungeon.dm1G0380AddressMode=policy.addressMode;f.dungeon.dm1G0380NativeEndian=policy.nativeEndian;
    f.groups[0].creatureType=CREATURE_TYPE_LORD_CHAOS;rt_group_raw(&f,0);
    f.world.creatureAI[0].creatureType=CREATURE_TYPE_LORD_CHAOS;
    for(int m=0;m<2;m++)f.maps[m].allowedCreatureTypes[0]=CREATURE_TYPE_LORD_CHAOS;
    memcpy(heads,f.heads,sizeof(f.heads));for(int i=8;i<12;i++)heads[i]=THING_NONE;
    f.things.squareFirstThings=heads;
    f.things.squareFirstThingCount=f.dungeon.header.squareFirstThingCount=12;
    tp[0]=f.tp;memcpy(rawTp,f.rawTp,6);
    tp[1].next=THING_ENDOFLIST;tp[1].scope=3;tp[1].targetMapIndex=1;
    tp[1].targetMapX=tp[1].targetMapY=1;
    rt_word(rawTp+6,THING_ENDOFLIST);rt_word(rawTp+8,1|(1<<5)|(3<<13));rt_word(rawTp+10,1<<8);
    f.things.teleporters=tp;f.things.rawThingData[1]=rawTp;
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=2;
    f.squares[0][3]=(DUNGEON_ELEMENT_TELEPORTER<<5); /* inactive until real second C08 */
    f.squares[0][6]=DUNGEON_ELEMENT_CORRIDOR<<5;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0x0401,THING_ENDOFLIST,0,1,0));
    RT_CHECK(rt_c08(&f,100,DM1_EFFECT_SET)&&rt_dispatch(&f,100,&result)==1);
    RT_CHECK(rt_ai_owners(&f)==1&&rt_group_owners(&f,0,1,0)==1);
    memset(cage,0,sizeof(cage));memset(rawCage,0,sizeof(rawCage));
    f.things.explosions=cage;f.things.rawThingData[15]=rawCage;
    f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=7;
    for(int i=0;i<7;i++) {
        cage[i].next=THING_ENDOFLIST;cage[i].type=C050_EXPLOSION_FLUXCAGE;cage[i].centered=1;
        rt_word(rawCage+4*i,THING_ENDOFLIST);rt_word(rawCage+4*i+2,C050_EXPLOSION_FLUXCAGE|128);
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
            (unsigned short)(0x3c00|i),THING_ENDOFLIST,xy[i][0],xy[i][1],xy[i][2]));
    }
    /* F0209 party Chaos resets before its REAL C29 movement tests. */
    f.world.pc34F0202FluxCageCount=19;memset(f.world.pc34F0202FluxCages,1,4);
    RT_CHECK(rt_reaction(&f,100,29,1,0,0x100)&&rt_dispatch(&f,100,&result)==1);
    const unsigned char expectedFlags[4]={0,1,1,1};
    fprintf(stderr,"party C29 flux count%u flags%u%u%u%u sourceThing%04x RNG%08x\n",
        f.world.pc34F0202FluxCageCount,f.world.pc34F0202FluxCages[0],f.world.pc34F0202FluxCages[1],
        f.world.pc34F0202FluxCages[2],f.world.pc34F0202FluxCages[3],f.world.pc34F0209CurrentGroupThing,f.world.masterRng.seed);
    RT_CHECK(f.world.pc34F0202FluxCageCount==3&&!memcmp(f.world.pc34F0202FluxCages,expectedFlags,4));
    RT_CHECK(f.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997);
    struct TimelineEvent_Compat e;memset(&e,0,sizeof(e));
    e.kind=TIMELINE_EVENT_SQUARE_STATE;e.fireAtTick=100;e.mapX=1;e.mapY=0;
    e.aux0=DM1_EVENT_TELEPORTER;e.aux1=DM1_EFFECT_SET;
    RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&e)&&rt_dispatch(&f,100,&result)==1);
    RT_CHECK(rt_ai_owners(&f)==0&&rt_group_owners(&f,1,1,1)==1);
    RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==101);
    unsigned seed=f.world.masterRng.seed;seed=seed*UINT32_C(0xBB40E62D)+UINT32_C(11);
    unsigned direction=((seed>>8)&0xffffu)%4u;
    unsigned char wanted[4];memcpy(wanted,expectedFlags,4);wanted[direction]=1;
    RT_CHECK(rt_dispatch(&f,101,&result)==1);
    RT_CHECK(f.world.masterRng.seed==seed&&f.world.pc34F0202FluxCageCount==4&&
        !memcmp(f.world.pc34F0202FluxCages,wanted,4)&&rt_group_owners(&f,1,1,1)==1&&!rt_ai_owners(&f));
    RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].aux2==37&&
        f.world.timeline.events[0].mapIndex==1&&f.world.timeline.events[0].mapX==1&&f.world.timeline.events[0].mapY==1);
    struct DM1CreatureInfo_Compat info;
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,f.groups[0].creatureType,&info));
    unsigned delay=info.movementTicks*2u;if(delay<16u)delay=16u;
    RT_CHECK(f.world.timeline.events[0].fireAtTick==101u+delay);
    fprintf(stderr,"cold C37 inherits3 +actualdir%u hit =>4; sourceRNG%08x next%u\n",
        direction,seed,f.world.timeline.events[0].fireAtTick);
    puts("PASS genuine C050 floor -> actual party C29 -> C08 ownership -> cold C37 sticky G0385 receipt");
    return 1;
}
int main(void){return run()?0:1;}
