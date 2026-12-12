/* Test-only source ownership oracle. GROUP.C F0175:52-69 searches past
 * structural Things; F0161's list head need not itself be the C04. */
#ifndef DM1_PC34_PHYSICAL_GROUP_CENSUS_REAL_H
#define DM1_PC34_PHYSICAL_GROUP_CENSUS_REAL_H
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include <stdio.h>

static inline int dm1_real_typed_next(const struct DungeonThings_Compat *t,
                                    unsigned short thing, unsigned short *next)
{
    int i=THING_GET_INDEX(thing),type=THING_GET_TYPE(thing);
    if(!t||!next||i>=t->thingCounts[type])return 0;
#define REAL_NEXT(kind,field,count) case kind: \
    if(!t->field||i>=t->count){return 0;} *next=t->field[i].next;return 1
    switch(type) {
        REAL_NEXT(THING_TYPE_DOOR,doors,doorCount);
        REAL_NEXT(THING_TYPE_TELEPORTER,teleporters,teleporterCount);
        REAL_NEXT(THING_TYPE_TEXTSTRING,textStrings,textStringCount);
        REAL_NEXT(THING_TYPE_SENSOR,sensors,sensorCount);
        REAL_NEXT(THING_TYPE_GROUP,groups,groupCount);
        REAL_NEXT(THING_TYPE_WEAPON,weapons,weaponCount);
        REAL_NEXT(THING_TYPE_ARMOUR,armours,armourCount);
        REAL_NEXT(THING_TYPE_SCROLL,scrolls,scrollCount);
        REAL_NEXT(THING_TYPE_POTION,potions,potionCount);
        REAL_NEXT(THING_TYPE_CONTAINER,containers,containerCount);
        REAL_NEXT(THING_TYPE_JUNK,junks,junkCount);
        REAL_NEXT(THING_TYPE_PROJECTILE,projectiles,projectileCount);
        REAL_NEXT(THING_TYPE_EXPLOSION,explosions,explosionCount);
        default:return 0;
    }
#undef REAL_NEXT
}

static inline unsigned dm1_real_word(const unsigned char *p)
{return (unsigned)p[0]|((unsigned)p[1]<<8);}

/* Native active C04 byte5 aliases ACTIVE slot, while typed cells retain
 * formation. Callers must explicitly supply the source byte expected. */
static inline int dm1_real_group_owner_census_with_raw_cells(
    const struct DungeonDatState_Compat *d,const struct DungeonThings_Compat *t,
    int wanted,int expectedMap,int expectedX,int expectedY,int expectedRawCells)
{
    unsigned char seen[1<<14]={0};
    int capacity=0,owners=0,nodes=0;
    if(!d||!t||!d->loaded||!t->loaded||!d->maps||!t->groups||
       wanted<0||wanted>=t->groupCount||wanted>=t->thingCounts[4])return 0;
    for(int k=0;k<16;k++) {
        if(t->thingCounts[k]<0||t->thingCounts[k]>1024)return 0;
        capacity+=t->thingCounts[k];
    }
    for(int m=0;m<d->header.mapCount;m++)for(int x=0;x<d->maps[m].width;x++)
    for(int y=0;y<d->maps[m].height;y++) {
        unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,m,x,y);
        int guard=0;
        while(thing!=THING_ENDOFLIST) {
            unsigned short typedNext;
            const unsigned char *raw;
            if(thing==THING_NONE||guard++>=capacity||seen[thing&0x3fff]++)return 0;
            raw=dm1_v1_dungeon_get_thing_data_pc34(t,thing);
            if(!raw||!dm1_real_typed_next(t,thing,&typedNext)||
               typedNext==THING_NONE||dm1_real_word(raw)!=typedNext)return 0;
            ++nodes;
            if(THING_GET_TYPE(thing)==THING_TYPE_GROUP&&(int)THING_GET_INDEX(thing)==wanted) {
                const struct DungeonGroup_Compat *g=&t->groups[wanted];
                unsigned props=dm1_real_word(raw+14);
                if(m!=expectedMap||x!=expectedX||y!=expectedY||
                   dm1_real_word(raw+2)!=g->slot||raw[4]!=g->creatureType||raw[5]!=expectedRawCells||
                   (props&15)!=g->behavior||((props>>5)&3)!=g->count||
                   ((props>>8)&3)!=g->direction||((props>>10)&1)!=g->doNotDiscard)return 0;
                /* Stale unused Health slots are legal; require congruence,
                 * never an invented zero after native group compaction. */
                for(int c=0;c<4;c++)if(dm1_real_word(raw+6+2*c)!=g->health[c])return 0;
                ++owners;
            }
            thing=typedNext;
        }
    }
    fprintf(stderr,"physical/raw/typed census C04%d owners%d at%d:%d,%d uniqueFloorNodes%d\n",
            wanted,owners,expectedMap,expectedX,expectedY,nodes);
    return owners==1;
}
/* Preserve legacy callers' existing raw/typed cells expectation. */
static inline int dm1_real_group_owner_census(
    const struct DungeonDatState_Compat *d,const struct DungeonThings_Compat *t,
    int wanted,int expectedMap,int expectedX,int expectedY)
{
    if (!t || !t->groups || wanted < 0 || wanted >= t->groupCount) return 0;
    return dm1_real_group_owner_census_with_raw_cells(
        d, t, wanted, expectedMap, expectedX, expectedY, t->groups[wanted].cells);
}
#endif
