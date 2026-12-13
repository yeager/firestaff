#include "dm1_v1_f0446_cage_cleanup_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include <string.h>

int dm1_v1_f0446_source_program_admitted_pc34(const char *graphicsMd5)
{
    return graphicsMd5&&(!strcmp(graphicsMd5,"fa6b1aa29e191418713bf2cda93d962e")||
                         !strcmp(graphicsMd5,"f934d97e43e1ba6e5159839acbcd0611"));
}

/* ENDGAME.C F0446:853-875: exact physical source owners, not the derived
 * ExplosionList. Native C15 Next alone becomes NONE; payload survives free.
 * F0224/F0435 bind native/runtime through C24 aux2/aux0, not equal indices.
 * Since EVERY C050 on BOTH target squares retires, mirrors can be retired
 * by that same complete coordinate/type set without ambiguous fingerprints. */
int dm1_v1_f0446_remove_cages_pc34(struct GameWorld_Compat *world,
    int mapIndex,int partyX,int partyY,int chaosX,int chaosY)
{
    enum { BARE_CAPACITY=1<<14, C15_CAPACITY=1<<10 };
    unsigned char seen[BARE_CAPACITY]={0};
    unsigned short cages[C15_CAPACITY];
    int squareOf[C15_CAPACITY],count=0;
    int xs[2]={partyX,chaosX},ys[2]={partyY,chaosY};
    int squares=(partyX==chaosX&&partyY==chaosY)?1:2;
    struct DungeonDatState_Compat *d;
    struct DungeonThings_Compat *t;
    if(!world||(d=world->dungeon)==NULL||(t=world->things)==NULL||!t->loaded||
       !d->tilesLoaded||!d->maps||!d->tiles||mapIndex<0||mapIndex>=d->header.mapCount||
       !d->columnsCumulativeSquareFirstThingCount||d->dungeonColumnCount<=0||
       !t->squareFirstThings||t->squareFirstThingCount<=0)return 0;
    /* Validate the actual compact format, including spare SFT capacity:
     * cumulative bases count flagged squares, never dense map cells. */
    int column=0,heads=0;
    for(int map=0;map<d->header.mapCount;map++){
        int width=d->maps[map].width,height=d->maps[map].height;
        if(width<=0||height<=0||!d->tiles[map].squareData||d->tiles[map].squareCount<width*height)return 0;
        for(int x=0;x<width;x++){
            if(column>=d->dungeonColumnCount||d->columnsCumulativeSquareFirstThingCount[column++]!=heads)return 0;
            for(int y=0;y<height;y++)if(d->tiles[map].squareData[x*height+y]&DUNGEON_SQUARE_MASK_THING_LIST){
                if(heads>=t->squareFirstThingCount||t->squareFirstThings[heads]==THING_NONE||t->squareFirstThings[heads]==THING_ENDOFLIST)return 0;
                ++heads;
            }
        }
    }
    if(column!=d->dungeonColumnCount)return 0;
    /* Preflight BOTH lists before writes: aliases/cycles, invalid native
     * references or raw/decoded C15 disagreement cannot become a partial
     * intentional cleanup. F0515 owns all SFT/column/predecessor updates. */
    for(int square=0;square<squares;square++){
        int x=xs[square],y=ys[square];
        if(x<0||y<0||x>=d->maps[mapIndex].width||y>=d->maps[mapIndex].height)return 0;
        unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,mapIndex,x,y);
        while(cursor!=THING_ENDOFLIST){
            if(cursor==THING_NONE)return 0;
            unsigned bare=cursor&0x3fffu;
            const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(t,cursor);
            if(!raw||seen[bare])return 0;
            seen[bare]=1;
            unsigned short next=(unsigned short)(raw[0]|((unsigned short)raw[1]<<8));
            if(THING_GET_TYPE(cursor)==THING_TYPE_EXPLOSION){
                int index=THING_GET_INDEX(cursor);
                if(!t->explosions||index>=t->explosionCount||index>=t->thingCounts[15])return 0;
                const struct DungeonExplosion_Compat *source=t->explosions+index;
                if(source->next!=next||source->type!=(raw[2]&0x7fu)||
                   source->centered!=((raw[2]>>7)&1u)||source->attack!=raw[3])return 0;
                if(source->type==C050_EXPLOSION_FLUXCAGE){
                    if(count>=C15_CAPACITY)return 0;
                    cages[count]=cursor;squareOf[count++]=square;
                }
            }
            cursor=next;
        }
    }
    for(int n=0;n<count;n++){
        int square=squareOf[n],index=THING_GET_INDEX(cages[n]);
        if(F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
            if(!DM1_PC34_C24RetireForF0446(world,cages[n],mapIndex,xs[square],ys[square]))return 0;
            continue;
        }
        if(!F0515_DUNGEON_UnlinkThingFromList_Compat(d,t,cages[n],THING_ENDOFLIST,
                mapIndex,xs[square],ys[square]))return 0;
        unsigned char *raw=t->rawThingData[THING_TYPE_EXPLOSION]+4u*(unsigned)index;
        /* F0164/F0515 set END; original F0446 then changes ONLY Next. */
        raw[0]=raw[1]=0xffu;t->explosions[index].next=THING_NONE;
    }
    /* Native retirement already despawned its exact authenticated owner.
     * BUG0_23 may leave another cage's runtime at these old coordinates
     * while its actual floor owner is elsewhere. Never clear that lifetime. */
    if(F0729_TIMELINE_IsNativePC34_Compat(&world->timeline))return 1;
    for(int i=0;i<EXPLOSION_LIST_CAPACITY;i++){
        const struct ExplosionInstance_Compat *live=world->explosions.entries+i;
        if(!live->reserved0||live->explosionType!=C050_EXPLOSION_FLUXCAGE||live->mapIndex!=mapIndex)continue;
        for(int square=0;square<squares;square++)if(live->mapX==xs[square]&&live->mapY==ys[square]){
            (void)F0824_EXPLOSION_Despawn_Compat(&world->explosions,i);break;
        }
    }
    /* Native retirement retains queued C24 and C14 identities; legacy unchanged. */
    return 1;
}
