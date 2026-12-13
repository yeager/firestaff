#include "dm1_v1_f0225_native_input_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_endgame_system_pc34_compat.h"
#include <string.h>

static unsigned short word(const unsigned char *p)
{
    return (unsigned short)(p[0] | ((unsigned short)p[1] << 8));
}

static int compact_loaded(const struct DungeonDatState_Compat *d,
                          const struct DungeonThings_Compat *t)
{
    int column=0,heads=0;
    if(!d||!t||!d->loaded||!d->tilesLoaded||!t->loaded||
       !d->maps||!d->tiles||d->header.mapCount<=0||d->header.mapCount>256||
       !d->columnsCumulativeSquareFirstThingCount||d->dungeonColumnCount<=0||
       !t->squareFirstThings||t->squareFirstThingCount<=0||
       t->squareFirstThingCount!=d->header.squareFirstThingCount)return 0;
    for(int m=0;m<d->header.mapCount;m++){
        int width=d->maps[m].width,height=d->maps[m].height;
        if(width<=0||width>32||height<=0||height>32||!d->tiles[m].squareData||
           d->tiles[m].squareCount<width*height)return 0;
        for(int x=0;x<width;x++){
            if(column>=d->dungeonColumnCount||
               d->columnsCumulativeSquareFirstThingCount[column++]!=heads)return 0;
            for(int y=0;y<height;y++)if(d->tiles[m].squareData[x*height+y]&DUNGEON_SQUARE_MASK_THING_LIST){
                if(heads>=t->squareFirstThingCount||t->squareFirstThings[heads]==THING_NONE||
                   t->squareFirstThings[heads]==THING_ENDOFLIST)return 0;
                ++heads;
            }
        }
    }
    return column==d->dungeonColumnCount;
}

/* Current party-map C04 byte5 is the source ACTIVE slot, while the
 * decoded group retains formation cells. Authenticate both projections. */
static int native_group_owner(const struct GameWorld_Compat *world,
    const struct DungeonGroup_Compat *group,const unsigned char *raw,
    int index,int map,int x,int y)
{
    int owner=-1,slot;
    if(world->pc34NativeTimelineFault||world->creatureAICount<0||
       world->creatureAICount>DM1_PC34_ACTIVE_GROUP_CAPACITY||
       world->pc34ActiveGroupSourceCount<0||
       world->pc34ActiveGroupSourceCount>DM1_PC34_ACTIVE_GROUP_CAPACITY)return 0;
    for(int i=0;i<world->creatureAICount;i++)if(world->creatureAI[i].reserved0==index){
        if(owner>=0)return 0;
        owner=i;
    }
    if(owner<0||owner>=world->pc34ActiveGroupSourceCount||
       world->pc34ActiveGroupSourceSlotValid[owner]!=1)return 0;
    slot=world->pc34ActiveGroupSourceSlot[owner];
    if(slot<0||slot>=DM1_PC34_ACTIVE_GROUP_CAPACITY||raw[5]!=slot)return 0;
    const struct CreatureAIState_Compat *ai=&world->creatureAI[owner];
    if(ai->groupMapIndex!=map||ai->groupMapX!=x||ai->groupMapY!=y||
       ai->creatureType!=group->creatureType||ai->groupCells!=group->cells||
       ai->groupDirection!=(world->pc34ActiveGroupDirections[owner]&3))return 0;
    for(int i=0;i<world->creatureAICount;i++)if(i!=owner&&
        world->pc34ActiveGroupSourceSlotValid[i]==1&&
        world->pc34ActiveGroupSourceSlot[i]==slot)return 0;
    return 1;
}

/* F0222 and F0221 inspect actual linked Things. The 14-bit bare reference
 * space bounds valid allocations; a seen set detects cycles without
 * truncating legitimate source lists at an arbitrary 64 entries. */
static int square_facts(const struct DungeonDatState_Compat *d,
    const struct DungeonThings_Compat *t,const struct GameWorld_Compat *world,
    int map,int x,int y,
    int inspectGroup,unsigned short *chaos,int *cage,unsigned char seen[1<<14])
{
    int groups=0;
    unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,map,x,y);
    while(cursor!=THING_ENDOFLIST){
        if(cursor==THING_NONE)return 0;
        unsigned bare=cursor&0x3fffu;
        const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(t,cursor);
        if(!raw||seen[bare])return 0;
        seen[bare]=1;
        unsigned short next=word(raw);
        int index=THING_GET_INDEX(cursor),type=THING_GET_TYPE(cursor);
        if(type==THING_TYPE_GROUP){
            if(!t->groups||index>=t->groupCount)return 0;
            if(inspectGroup&&++groups>1)return 0;
            const struct DungeonGroup_Compat *g=t->groups+index;
            unsigned bits=word(raw+14);
            if(g->next!=next||g->slot!=word(raw+2)||g->creatureType!=raw[4]||
               g->behavior!=(bits&15)||g->count!=((bits>>5)&3)||
               g->direction!=((bits>>8)&3)||g->doNotDiscard!=((bits>>10)&1))return 0;
            if(world&&F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)&&
               map==world->partyMapIndex){
                if(!native_group_owner(world,g,raw,index,map,x,y))return 0;
            }else if(g->cells!=raw[5])return 0;
            for(int i=0;i<4;i++)if(g->health[i]!=word(raw+6+2*i))return 0;
            if(inspectGroup&&g->creatureType==DM1_CREATURE_LORD_CHAOS_ID)*chaos=cursor;
        }
        if(type==THING_TYPE_EXPLOSION){
            if(!t->explosions||index>=t->explosionCount)return 0;
            const struct DungeonExplosion_Compat *e=t->explosions+index;
            if(e->next!=next||e->type!=(raw[2]&0x7f)||e->centered!=((raw[2]>>7)&1)||e->attack!=raw[3])return 0;
            if(!inspectGroup&&e->type==DM1_EXPLOSION_FLUXCAGE_TYPE)*cage=1;
        }
        cursor=next;
    }
    return 1;
}

static int read_native_input(const struct DungeonDatState_Compat *d,
    const struct DungeonThings_Compat *t,const struct GameWorld_Compat *world,
    int map,int x,int y,DM1_F0225NativeInputPc34 *out)
{
    static const int dx[4]={-1,1,0,0},dy[4]={0,0,-1,1};
    DM1_F0225NativeInputPc34 result;
    unsigned char seen[1<<14]={0};
    if(!out||!compact_loaded(d,t)||map<0||map>=d->header.mapCount||
       x<0||y<0||x>=d->maps[map].width||y>=d->maps[map].height)return 0;
    memset(&result,0,sizeof(result));
    result.chaosThing=THING_NONE;
    int unusedCage=0;
    if(!square_facts(d,t,world,map,x,y,1,&result.chaosThing,&unusedCage,seen))return 0;
    if(result.chaosThing==THING_NONE){*out=result;return 1;}
    /* PROJEXPL.C F0225:1080-1119; GROUP.C F0223:161-174 (MEDIA722).
     * F0151 returns wall for out-of-map neighbors. F0221 ignores wall and
     * stairs lists; F0223 accepts only corridor, TP, pit and door elements,
     * including closed doors, but never an open fakewall. */
    for(int i=0;i<4;i++){
        int tx=x+dx[i],ty=y+dy[i];
        if(tx<0||ty<0||tx>=d->maps[map].width||ty>=d->maps[map].height)continue;
        int type=(d->tiles[map].squareData[tx*d->maps[map].height+ty]>>5)&7;
        result.sourceAllowed[i]=type==DUNGEON_ELEMENT_CORRIDOR||
            type==DUNGEON_ELEMENT_TELEPORTER||type==DUNGEON_ELEMENT_PIT||type==DUNGEON_ELEMENT_DOOR;
        if(type!=DUNGEON_ELEMENT_WALL&&type!=DUNGEON_ELEMENT_STAIRS&&
           !square_facts(d,t,world,map,tx,ty,0,&result.chaosThing,&result.nativeCages[i],seen))return 0;
    }
    *out=result;
    return 1;
}

int DM1_F0225_ReadNativeInputPc34(const struct DungeonDatState_Compat *d,
    const struct DungeonThings_Compat *t,int map,int x,int y,
    DM1_F0225NativeInputPc34 *out)
{
    return read_native_input(d,t,NULL,map,x,y,out);
}

int DM1_F0225_ReadNativeInputForWorldPc34(const struct GameWorld_Compat *world,
    int map,int x,int y,DM1_F0225NativeInputPc34 *out)
{
    if(!world)return 0;
    return read_native_input(world->dungeon,world->things,world,map,x,y,out);
}
