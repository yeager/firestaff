/* Source-shaped native EVENT clock interleave, not original-media proof.
 * PROJEXPL.C F0219:687-740 decays KE/Attack after grace, advances packed
 * half-cells, and :755-762 increments copied EVENT.Map_Time by3 off-party.
 * F0220:817-821/859-872 advances poison12/9/6/3 on copied event times.
 * world107 is explicit synthetic dispatch input; no natural original-media
 * overdue producer or wall-clock/UI tick skipping is claimed. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
static ResidentTpFixture f;
static uint32_t source_random2(uint32_t *seed)
{
    *seed=*seed*UINT32_C(0xbb40e62d)+UINT32_C(11);
    return ((uint32_t)(uint16_t)(*seed>>8))%2u;
}
/* Check the compact SFT and columns, and independently compare every
 * reachable fixture node's decoded/raw Next, across both actual maps. */
static int census(int expectedC14,int expectedC15)
{
    int column=0,list=0,c14=0,c15=0,group=0,tp=0;
    unsigned char seen[16*1024]={0};
    for(int m=0;m<2;m++)for(int x=0;x<f.maps[m].width;x++){
        RT_CHECK(f.columns[column++]==list);
        for(int y=0;y<f.maps[m].height;y++){
            unsigned char square=f.squares[m][x*f.maps[m].height+y];
            unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);
            if(!(square&DUNGEON_SQUARE_MASK_THING_LIST)){RT_CHECK(t==THING_ENDOFLIST);continue;}
            RT_CHECK(list<8&&f.heads[list++]==t&&t!=THING_NONE&&t!=THING_ENDOFLIST);
            for(int guard=0;t!=THING_ENDOFLIST;guard++){
                int type=THING_GET_TYPE(t),i=THING_GET_INDEX(t);unsigned short next;const unsigned char *raw;
                RT_CHECK(t!=THING_NONE&&guard<4&&i==0&&!seen[t&0x3fff]);seen[t&0x3fff]=1;
                switch(type){
                    case THING_TYPE_TELEPORTER:next=f.tp.next;raw=f.rawTp;tp++;RT_CHECK(m==0&&x==1&&y==1);break;
                    case THING_TYPE_GROUP:next=f.groups[0].next;raw=f.rawGroups;group++;RT_CHECK(m==0&&x==1&&y==1);break;
                    case THING_TYPE_PROJECTILE:next=f.c14.next;raw=f.rawC14;c14++;RT_CHECK(m==1&&x==f.world.projectiles.entries[0].mapX&&y==0&&(int)THING_GET_CELL(t)==f.world.projectiles.entries[0].cell);break;
                    case THING_TYPE_EXPLOSION:next=f.c15.next;raw=f.rawC15;c15++;RT_CHECK(m==0&&x==0&&y==0&&THING_GET_CELL(t)==0);break;
                    default:RT_CHECK(0);return 0;
                }
                RT_CHECK(rt_read(raw)==next&&F0512_DUNGEON_GetThingNext_Compat(&f.things,t)==next);t=next;
            }
        }
    }
    for(int i=list;i<8;i++)RT_CHECK(f.heads[i]==THING_NONE);
    RT_CHECK(c14==expectedC14&&c15==expectedC15&&tp==1&&group==1);
    return 1;
}
static int live_projectile(int x,int cell,int energy,int attack,unsigned due)
{
    const struct ProjectileInstance_Compat *p=f.world.projectiles.entries;
    int index=rt_c49_index(&f);RT_CHECK(index>=0);
    const struct TimelineEvent_Compat *e=f.world.timeline.events+index;
    RT_CHECK(f.world.projectiles.count==1&&p->reserved3&&p->slotIndex==0&&p->reserved1==0xff83);
    RT_CHECK(p->mapIndex==1&&p->mapX==x&&p->mapY==0&&p->cell==cell&&p->direction==1&&p->kineticEnergy==energy&&p->attack==attack&&p->stepEnergy==10&&p->firstMoveGraceFlag==0&&p->scheduledAtTick==(int)due);
    RT_CHECK(f.c14.next==THING_ENDOFLIST&&f.c14.slot==0xff83&&f.c14.kineticEnergy==energy&&f.c14.attack==attack&&f.c14.eventIndex==index);
    RT_CHECK(rt_read(f.rawC14)==THING_ENDOFLIST&&rt_read(f.rawC14+2)==0xff83&&f.rawC14[4]==energy&&f.rawC14[5]==attack&&rt_read(f.rawC14+6)==(unsigned)index);
    RT_CHECK(e->kind==TIMELINE_EVENT_PROJECTILE_MOVE&&e->fireAtTick==due&&e->mapIndex==1&&e->mapX==x&&e->mapY==0&&e->cell==cell&&e->aux0==0&&e->aux2==DM1_EVENT_MOVE_PROJECTILE);
    return 1;
}
static int interleave(void)
{
    struct TickResult_Compat result;struct ExplosionCreateInput_Compat input;
    struct DungeonGroup_Compat beforeGroup;unsigned char beforeRawGroup[16];
    RT_CHECK(rt_init(&f,1));RT_CHECK(rt_launch(&f));RT_CHECK(rt_dispatch(&f,101,&result)==1);
    /* DirectionE/cell1 crosses to x1 then rotates to cell0. C48 grace
     * leaves KE80/Attack40 intact. Neither map1 square contains a target. */
    RT_CHECK(live_projectile(1,0,80,40,104)&&census(1,0));
    beforeGroup=f.groups[0];memcpy(beforeRawGroup,f.rawGroups,16);
    memset(&input,0,sizeof(input));input.explosionType=C007_EXPLOSION_POISON_CLOUD;input.attack=12;
    input.mapIndex=0;input.cell=0;input.centered=1;input.currentTick=101;input.ownerKind=input.ownerIndex=input.creatorProjectileSlot=-1;
    uint32_t seed=f.world.masterRng.seed;
    RT_CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0));
    RT_CHECK(f.world.masterRng.seed==seed&&f.world.timeline.count==2);
    const struct TimelineEvent_Compat *birth=f.world.timeline.events;
    unsigned short thing=THING_NONE;unsigned char priority=255;
    RT_CHECK(birth->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&birth->fireAtTick==102&&birth->mapIndex==0&&birth->mapX==0&&birth->mapY==0&&birth->aux0==0&&birth->aux1==7&&birth->aux2==12);
    RT_CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(birth->aux4,&thing,&priority)&&thing==(THING_TYPE_EXPLOSION<<10)&&priority==0&&birth->aux3==(int)dm1_v1_c15_layout_fingerprint_pc34(f.rawC15,4));
    RT_CHECK(f.c15.next==THING_ENDOFLIST&&f.c15.type==7&&f.c15.centered==1&&f.c15.attack==12&&census(1,1));
    uint32_t oracle=seed;for(int i=0;i<4;i++)(void)source_random2(&oracle);
    int dispatched=rt_dispatch(&f,107,&result);
    fprintf(stderr,"native interleave world107 events%d expected6 C14pose%d,%d/cell%d KE%d A%d next%u rawIndex%u C15Next%04x RNG%08x expected%08x\n",dispatched,f.world.projectiles.entries[0].mapX,f.world.projectiles.entries[0].mapY,f.world.projectiles.entries[0].cell,f.world.projectiles.entries[0].kineticEnergy,f.world.projectiles.entries[0].attack,f.world.timeline.events[0].fireAtTick,rt_read(f.rawC14+6),rt_read(f.rawC15),f.world.masterRng.seed,oracle);
    /* C25:102/103/104/105; C49:104 then107. At104 the projectile
     * remains x1/cell1, KE70/A30; at107 it crosses x2/cell0, KE60/A20.
     * Only four mandatory common poison draws occur, irrespective of the
     * equal-time C25/C49 order. No production RNG helper is the oracle. */
    RT_CHECK(dispatched==6&&f.world.gameTick==107&&f.world.masterRng.seed==oracle);
    RT_CHECK(f.world.timeline.count==1&&rt_c49_index(&f)==0&&live_projectile(2,0,60,20,110));
    struct ExplosionInstance_Compat empty;memset(&empty,0,sizeof(empty));empty.slotIndex=-1;
    RT_CHECK(!f.world.explosions.count&&!memcmp(&empty,f.world.explosions.entries,sizeof(empty)));
    RT_CHECK(f.c15.next==THING_NONE&&rt_read(f.rawC15)==THING_NONE&&f.c15.type==7&&f.c15.centered==1&&f.c15.attack==3&&f.rawC15[2]==0x87&&f.rawC15[3]==3);
    RT_CHECK(census(1,0)&&!memcmp(&beforeGroup,f.groups,sizeof(beforeGroup))&&!memcmp(beforeRawGroup,f.rawGroups,16));
    return 1;
}
static int late_zo(void)
{
    /* F0217:485-489 uses CURRENT GameTime+1 for ZO/C10. Never replace
     * the solver's whole clock with popped MapTime merely to fix flight. */
    static struct DungeonDoor_Compat door;static unsigned char rawDoor[4];
    struct ProjectileCreateInput_Compat in;struct TickResult_Compat result;
    RT_CHECK(rt_init(&f,1));memset(&door,0,sizeof(door));memset(rawDoor,0,4);
    door.next=THING_ENDOFLIST;door.button=1;rt_word(rawDoor,THING_ENDOFLIST);rt_word(rawDoor+2,0x0040);
    f.things.doors=&door;f.things.doorCount=f.things.thingCounts[THING_TYPE_DOOR]=f.dungeon.header.thingCounts[THING_TYPE_DOOR]=1;f.things.rawThingData[THING_TYPE_DOOR]=rawDoor;
    f.squares[1][1]=(DUNGEON_ELEMENT_DOOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST|4;
    f.heads[1]=0;f.columns[5]=f.columns[6]=2;
    memset(&in,0,sizeof(in));in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_OPEN_DOOR;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;in.mapIndex=1;in.direction=1;in.cell=1;
    in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;in.firstMoveGraceFlag=1;in.currentTick=100;in.associatedThing=0xff84;
    csb_v1_projectile_speed_normalization_set(0);int slot=-1;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot)&&slot==0&&rt_dispatch(&f,101,&result)==1);
    RT_CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==104&&f.world.projectiles.entries[0].mapX==1&&f.world.projectiles.entries[0].cell==0&&door.next==0x3800&&rt_read(rawDoor)==0x3800);
    uint32_t seed=f.world.masterRng.seed;
    RT_CHECK(rt_dispatch(&f,107,&result)==1&&f.world.gameTick==107&&f.world.masterRng.seed==seed);
    RT_CHECK(f.world.timeline.count==1);
    const struct TimelineEvent_Compat *e=f.world.timeline.events;
    RT_CHECK(e->kind==TIMELINE_EVENT_SENSOR_DELAYED&&e->fireAtTick==108&&e->mapIndex==1&&e->mapX==1&&e->mapY==0&&e->cell==0&&e->aux0==10&&e->aux1==2);
    RT_CHECK(!f.world.projectiles.entries[0].reserved3&&!f.world.projectiles.count&&f.c14.next==THING_NONE&&rt_read(f.rawC14)==THING_NONE&&f.c14.eventIndex==0xffff&&rt_read(f.rawC14+6)==0xffff&&rt_c49_index(&f)==-1);
    RT_CHECK(door.next==THING_ENDOFLIST&&rt_read(rawDoor)==THING_ENDOFLIST&&rt_read(rawDoor+2)==0x0040&&(f.squares[1][1]&7)==4);
    RT_CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,1,1,0)==0);
    for(int m=0;m<2;m++)for(int x=0;x<f.maps[m].width;x++)for(int y=0;y<f.maps[m].height;y++){
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);int guard=0;
        while(t!=THING_ENDOFLIST){RT_CHECK(t!=THING_NONE&&guard++<4&&THING_GET_TYPE(t)!=THING_TYPE_PROJECTILE);t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);}
    }
    puts("PASS late native ZO keeps current-world C10due108, not copied-flight deadline");return 1;
}
int main(int argc,char **argv){return (argc>1&&!strcmp(argv[1],"late-zo")?late_zo():interleave())?0:1;}
