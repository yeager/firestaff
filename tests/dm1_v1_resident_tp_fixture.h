#ifndef FIRESTAFF_TEST_DM1_RESIDENT_TP_FIXTURE_H
#define FIRESTAFF_TEST_DM1_RESIDENT_TP_FIXTURE_H
/* Synthetic source-shaped fixture, not original-media parity.
 * MOVESENS.C F0267:831-885 owns resident ACTIVE_GROUP/event handoff;
 * PROJEXPL.C F0219:755-762 uses +3 for PC34 off-party projectile flight. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define RT_CHECK(c) do { if (!(c)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#c);return 0; } } while (0)
typedef struct ResidentTpFixture {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonGroup_Compat groups[2];
    struct DungeonTeleporter_Compat tp;
    struct DungeonProjectile_Compat c14;
    struct DungeonExplosion_Compat c15;
    unsigned char squares[2][9],rawGroups[32],rawTp[6],rawC14[8],rawC15[4];
    unsigned short heads[8],columns[7];
} ResidentTpFixture;
static inline void rt_word(unsigned char *p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static inline unsigned rt_read(const unsigned char *p){return p[0]|((unsigned)p[1]<<8);}
static inline void rt_group_raw(ResidentTpFixture *f,int i)
{
    const struct DungeonGroup_Compat *g=f->groups+i;unsigned char *r=f->rawGroups+16*i;
    memset(r,0,16);rt_word(r,g->next);rt_word(r+2,g->slot);r[4]=g->creatureType;r[5]=g->cells;
    for(int c=0;c<4;c++)rt_word(r+6+c*2,g->health[c]);
    rt_word(r+14,(g->behavior&15)|((g->count&3)<<5)|((g->direction&3)<<8)|((g->doNotDiscard&1)<<10));
}
/* GROUP.C F0183:434-435: on the party map a C04's raw Cells byte holds its
 * ACTIVE_GROUP index; the formation itself is in ACTIVE_GROUP.Cells. */
static inline void rt_group_raw_active(ResidentTpFixture *f,int i)
{
    rt_group_raw(f,i);f->rawGroups[16*i+5]=(unsigned char)f->world.pc34ActiveGroupSourceSlot[i];
}
static inline int rt_init(ResidentTpFixture *f,int narrowMap1)
{
    memset(f,0,sizeof(*f));RT_CHECK(F0881_WORLD_InitDefault_Compat(&f->world,0xF0206u));
    f->dungeon.loaded=f->dungeon.tilesLoaded=f->things.loaded=1;
    f->dungeon.maps=f->maps;f->dungeon.tiles=f->tiles;f->dungeon.header.mapCount=2;
    f->dungeon.columnsCumulativeSquareFirstThingCount=f->columns;
    f->dungeon.dungeonColumnCount=narrowMap1?7:6;
    f->dungeon.header.squareFirstThingCount=f->things.squareFirstThingCount=8;
    f->things.squareFirstThings=f->heads;
    for(int i=0;i<8;i++)f->heads[i]=THING_NONE;
    for(int m=0;m<2;m++) {
        f->maps[m].width=(m&&narrowMap1)?4:3;f->maps[m].height=(m&&narrowMap1)?1:3;
        f->maps[m].creatureTypeCount=1;f->maps[m].allowedCreatureTypes[0]=CREATURE_TYPE_WIZARD_EYE;
        f->tiles[m].squareData=f->squares[m];f->tiles[m].squareCount=f->maps[m].width*f->maps[m].height;
        memset(f->squares[m],DUNGEON_ELEMENT_CORRIDOR<<5,9);
    }
    memset(f->squares[0],DUNGEON_ELEMENT_WALL<<5,9);
    f->squares[0][0]=f->squares[0][3]=DUNGEON_ELEMENT_CORRIDOR<<5;
    f->squares[0][4]=(DUNGEON_ELEMENT_TELEPORTER<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f->columns[2]=1;for(int i=3;i<f->dungeon.dungeonColumnCount;i++)f->columns[i]=1;
    f->heads[0]=THING_TYPE_TELEPORTER<<10;
    f->things.groups=f->groups;f->things.groupCount=f->things.thingCounts[THING_TYPE_GROUP]=f->dungeon.header.thingCounts[THING_TYPE_GROUP]=1;
    f->things.rawThingData[THING_TYPE_GROUP]=f->rawGroups;
    f->groups[0].next=f->groups[0].slot=THING_ENDOFLIST;f->groups[0].creatureType=CREATURE_TYPE_WIZARD_EYE;
    f->groups[0].cells=0xff;f->groups[0].health[0]=100;rt_group_raw(f,0);
    f->things.teleporters=&f->tp;f->things.teleporterCount=f->things.thingCounts[THING_TYPE_TELEPORTER]=f->dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=1;
    f->things.rawThingData[THING_TYPE_TELEPORTER]=f->rawTp;
    f->tp.next=THING_TYPE_GROUP<<10;f->tp.scope=3;f->tp.targetMapX=1;f->tp.rotation=1;
    rt_word(f->rawTp,f->tp.next);rt_word(f->rawTp+2,1|(1<<10)|(3<<13));
    f->things.projectiles=&f->c14;f->things.projectileCount=f->things.thingCounts[THING_TYPE_PROJECTILE]=f->dungeon.header.thingCounts[THING_TYPE_PROJECTILE]=1;
    f->things.rawThingData[THING_TYPE_PROJECTILE]=f->rawC14;memset(f->rawC14,0xff,8);
    f->c14.next=f->c14.slot=f->c14.eventIndex=THING_NONE;f->c14.kineticEnergy=f->c14.attack=255;
    f->things.explosions=&f->c15;f->things.explosionCount=f->things.thingCounts[THING_TYPE_EXPLOSION]=f->dungeon.header.thingCounts[THING_TYPE_EXPLOSION]=1;
    f->things.rawThingData[THING_TYPE_EXPLOSION]=f->rawC15;memset(f->rawC15,0xff,4);
    f->c15.next=THING_NONE;f->c15.type=127;f->c15.centered=1;f->c15.attack=255;
    f->world.dungeon=&f->dungeon;f->world.things=&f->things;f->world.ownsDungeon=0;
    f->world.gameTick=f->world.timeline.nowTick=100;f->world.partyMapIndex=f->world.party.mapIndex=0;f->world.newPartyMapIndex=-1;
    f->world.party.mapX=f->world.party.mapY=2;f->world.party.championCount=1;
    f->world.party.champions[0].present=1;f->world.party.champions[0].hp.current=f->world.party.champions[0].hp.maximum=100;
    f->world.creatureAICount=f->world.pc34ActiveGroupSourceCount=1;
    f->world.creatureAI[0].reserved0=0;f->world.creatureAI[0].stateKind=AI_STATE_WANDER;
    f->world.creatureAI[0].creatureType=CREATURE_TYPE_WIZARD_EYE;f->world.creatureAI[0].groupMapX=f->world.creatureAI[0].groupMapY=1;
    f->world.creatureAI[0].groupCells=0xff;f->world.creatureAI[0].aspect[0]=0x12;
    f->world.pc34ActiveGroupSourceSlot[0]=3;f->world.pc34ActiveGroupSourceSlotValid[0]=1;
    f->world.pc34ActiveGroupHomeMapX[0]=2;f->world.pc34ActiveGroupHomeMapY[0]=1;
    f->world.pc34ActiveGroupHistory[0].valid=1;f->world.pc34ActiveGroupHistory[0].groupThingIndex=0;
    f->world.pc34ActiveGroupHistory[0].priorMapY=2;f->world.pc34ActiveGroupHistory[0].lastMoveTime=40;
    return 1;
}
static inline int rt_reaction(ResidentTpFixture *f,int tick,int type,int x,int y,int flags)
{
    struct TimelineEvent_Compat e;memset(&e,0,sizeof(e));e.kind=TIMELINE_EVENT_CREATURE_REACTION;e.fireAtTick=tick;
    e.mapX=x;e.mapY=y;e.aux0=0;e.aux1=f->groups[0].creatureType;e.aux2=type;e.aux4=flags;
    return F0721_TIMELINE_Schedule_Compat(&f->world.timeline,&e);
}
static inline int rt_c08(ResidentTpFixture *f,int tick,int effect)
{
    struct TimelineEvent_Compat e;memset(&e,0,sizeof(e));e.kind=TIMELINE_EVENT_SQUARE_STATE;e.fireAtTick=tick;
    e.mapX=e.mapY=1;e.aux0=DM1_EVENT_TELEPORTER;e.aux1=effect;
    return F0721_TIMELINE_Schedule_Compat(&f->world.timeline,&e);
}
static inline int rt_dispatch(ResidentTpFixture *f,int tick,struct TickResult_Compat *r)
{
    DM1RuntimeContext_Compat context;memset(&context,0,sizeof(context));
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    f->world.gameTick=f->world.timeline.nowTick=tick;memset(r,0,sizeof(*r));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f->world,r,&context);
}
static inline int rt_launch(ResidentTpFixture *f)
{
    struct ProjectileCreateInput_Compat in;int slot=-1;memset(&in,0,sizeof(in));
    csb_v1_projectile_speed_normalization_set(0);
    in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;in.mapIndex=1;in.direction=1;in.cell=1;
    in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;in.firstMoveGraceFlag=1;in.currentTick=100;in.associatedThing=0xff83;
    return F0212_ORCH_CreateSourceProjectile_Compat(&f->world,&in,&slot)&&slot==0;
}
static inline int rt_c49_index(const ResidentTpFixture *f)
{int found=-1;for(int i=0;i<f->world.timeline.count;i++)if(f->world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&f->world.timeline.events[i].aux0==0){if(found>=0)return -2;found=i;}return found;}
static inline int rt_group_owners(const ResidentTpFixture *f,int m,int x,int y)
{
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f->dungeon,&f->things,m,x,y);int n=0,s=0;
    while(t!=THING_ENDOFLIST&&t!=THING_NONE&&s++<64){n+=THING_GET_TYPE(t)==THING_TYPE_GROUP&&THING_GET_INDEX(t)==0;t=F0512_DUNGEON_GetThingNext_Compat(&f->things,t);}return s>=64?-1:n;
}
static inline int rt_ai_owners(const ResidentTpFixture *f)
{int n=0;for(int i=0;i<f->world.creatureAICount;i++)n+=f->world.creatureAI[i].reserved0==0;return n;}
static inline int rt_reactions(const ResidentTpFixture *f,int m,int x,int y)
{int n=0;for(int i=0;i<f->world.timeline.count;i++){const struct TimelineEvent_Compat *e=f->world.timeline.events+i;if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==m&&e->mapX==x&&e->mapY==y)n++;}return n;}
#endif
