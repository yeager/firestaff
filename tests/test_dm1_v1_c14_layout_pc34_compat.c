#include "dm1_v1_c14_layout_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <string.h>
#include <stdio.h>

#define OK(x) do { if (!(x)) { fprintf(stderr, "FAIL: %s\n", #x); return 1; } } while (0)
static int test_raw_transaction(void) {
    struct DungeonThings_Compat things = {0}; struct DungeonDatState_Compat dungeon = {0};
    struct DungeonMapDesc_Compat map = {0}; struct DungeonMapTiles_Compat tiles = {0};
    struct DungeonProjectile_Compat p[2] = {0}, before[2]; DM1_C14PoolReservationPc34 r;
    unsigned char square[1] = { (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) | DUNGEON_SQUARE_MASK_THING_LIST) };
    unsigned short sft[1] = { (unsigned short)(THING_TYPE_PROJECTILE << 10) }, cols[1] = {0};
    unsigned char raw[16] = { 0xfe,0xff, 0x11,0x22,3,4,5,0, 0xff,0xff, 9,8,7,6,5,4 }, saved[16];
    p[0].next=THING_ENDOFLIST; p[0].slot=0x2211; p[0].kineticEnergy=3; p[0].attack=4; p[0].eventIndex=5;
    p[1].next=THING_NONE; p[1].slot=0x0809; p[1].kineticEnergy=7; p[1].attack=6; p[1].eventIndex=0x0405;
    memcpy(saved,raw,sizeof(raw)); memcpy(before,p,sizeof(p));
    things.loaded=1; things.projectiles=p; things.projectileCount=things.thingCounts[THING_TYPE_PROJECTILE]=2;
    things.rawThingData[THING_TYPE_PROJECTILE]=raw; things.squareFirstThings=sft; things.squareFirstThingCount=1;
    dungeon.tilesLoaded=1; dungeon.header.mapCount=1; dungeon.maps=&map; dungeon.tiles=&tiles;
    dungeon.columnsCumulativeSquareFirstThingCount=cols; dungeon.dungeonColumnCount=1;
    map.width=map.height=1; tiles.squareData=square; tiles.squareCount=1;
    OK(dm1_v1_c14_pool_reserve_pc34(&things,&r));
    OK(r.thing == (unsigned short)((THING_TYPE_PROJECTILE<<10)|1));
    OK(raw[8]==0xfe && raw[9]==0xff && p[1].next==THING_ENDOFLIST);
    OK(dm1_v1_c14_pool_initialize_and_link_pc34(&r,&dungeon,0x2022,33,44,55,2,0,0,0));
    OK(raw[10]==0x22 && raw[11]==0x20 && raw[12]==33 && raw[13]==44 && raw[14]==55 && raw[15]==0);
    OK(p[1].slot==0x2022 && p[1].kineticEnergy==33 && p[1].attack==44 && p[1].eventIndex==55);
    OK(p[0].next == (unsigned short)((2u<<14)|(THING_TYPE_PROJECTILE<<10)|1));
    OK(dm1_v1_c14_pool_rollback_pc34(&r)); OK(!memcmp(raw,saved,sizeof(raw)) && !memcmp(p,before,sizeof(p)));
    OK(dm1_v1_c14_pool_reserve_pc34(&things,&r));
    OK(!dm1_v1_c14_pool_initialize_and_link_pc34(&r,&dungeon,0x2022,33,44,55,2,0,1,0));
    OK(!r.active && !memcmp(raw,saved,sizeof(raw)) && !memcmp(p,before,sizeof(p)));
    puts("PASS: DM1 C14 raw transaction"); return 0;
}

/* Strict F0212 publication exercises real raw/decoded pools and compact SFT,
 * independently of UI. No source effect is faked by editing a receipt. */
struct SourceFixture {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonProjectile_Compat projectiles[2];
    struct DungeonWeapon_Compat weapons[2];
    unsigned char rawC14[16], rawWeapons[8], squares[2];
    unsigned short sft[2], columns[2];
};
static void init_source_fixture(struct SourceFixture *f)
{
    memset(f,0,sizeof(*f));
    f->world.dungeon=&f->dungeon;f->world.things=&f->things;
    f->world.partyMapIndex=0;f->world.party.mapIndex=0;
    f->world.party.championCount=1;f->world.party.champions[0].present=1;
    f->world.party.champions[0].hp.current=100;
    (void)F0730_COMBAT_RngInit_Compat(&f->world.masterRng,17);
    f->dungeon.loaded=f->dungeon.tilesLoaded=1;f->dungeon.header.mapCount=1;
    f->dungeon.maps=&f->map;f->dungeon.tiles=&f->tiles;
    f->map.width=2;f->map.height=1;
    f->tiles.squareData=f->squares;f->tiles.squareCount=2;
    f->squares[0]=f->squares[1]=DUNGEON_ELEMENT_CORRIDOR<<5;
    f->dungeon.columnsCumulativeSquareFirstThingCount=f->columns;
    f->dungeon.dungeonColumnCount=2;
    f->sft[0]=f->sft[1]=THING_NONE;
    f->things.loaded=1;f->things.squareFirstThings=f->sft;f->things.squareFirstThingCount=2;
    f->things.projectiles=f->projectiles;
    f->things.projectileCount=f->things.thingCounts[THING_TYPE_PROJECTILE]=2;
    f->dungeon.header.thingCounts[THING_TYPE_PROJECTILE]=2;
    f->things.rawThingData[THING_TYPE_PROJECTILE]=f->rawC14;
    f->things.weapons=f->weapons;f->things.weaponCount=2;
    f->things.thingCounts[THING_TYPE_WEAPON]=2;
    f->dungeon.header.thingCounts[THING_TYPE_WEAPON]=2;
    f->things.rawThingData[THING_TYPE_WEAPON]=f->rawWeapons;
    memset(f->rawC14,0xff,sizeof(f->rawC14));
    for(int i=0;i<2;i++) {
        f->projectiles[i].next=f->projectiles[i].slot=THING_NONE;
        f->projectiles[i].kineticEnergy=f->projectiles[i].attack=255;
        f->projectiles[i].eventIndex=0xffff;
        f->weapons[i].next=THING_ENDOFLIST;f->weapons[i].type=i?8:27;
        f->rawWeapons[i*4]=0xfe;f->rawWeapons[i*4+1]=0xff;
        f->rawWeapons[i*4+2]=f->weapons[i].type;
    }
}
static struct ProjectileCreateInput_Compat source_input(void)
{
    struct ProjectileCreateInput_Compat in;
    memset(&in,0,sizeof(in));
    in.category=PROJECTILE_CATEGORY_KINETIC;in.subtype=PROJECTILE_SUBTYPE_KINETIC_ARROW;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;
    in.mapIndex=0;in.mapX=0;in.mapY=0;in.cell=1;in.direction=1;
    in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;
    in.firstMoveGraceFlag=1;in.currentTick=10;
    in.associatedThing=(THING_TYPE_WEAPON<<10);
    return in;
}
static unsigned short read_word(const unsigned char *p)
{
    return p[0]|((unsigned short)p[1]<<8);
}
static int test_source_publication(void)
{
    static struct SourceFixture f,before;
    struct ProjectileCreateInput_Compat in=source_input();int slot=-1;
    init_source_fixture(&f);
    struct RngState_Compat rng=f.world.masterRng;
    OK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==0&&f.world.projectiles.count==1&&f.world.timeline.count==1);
    OK(f.sft[0]==(unsigned short)((1u<<14)|(THING_TYPE_PROJECTILE<<10)));
    OK(f.columns[0]==0&&f.columns[1]==1);
    OK(f.projectiles[0].next==THING_ENDOFLIST&&f.projectiles[0].slot==in.associatedThing);
    OK(f.projectiles[0].kineticEnergy==80&&f.projectiles[0].attack==40);
    OK(f.projectiles[0].eventIndex==0&&read_word(f.rawC14+6)==0);
    OK(f.world.projectiles.entries[0].firstMoveGraceFlag==1);
    OK(f.world.timeline.events[0].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
       f.world.timeline.events[0].fireAtTick==11&&f.world.timeline.events[0].aux0==0);
    OK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    /* PROJEXPL.C F0212:80-92: a launcher requests C49, not champion C48.
     * An earlier owner must rebase the already-live raw EventIndex. */
    in.mapX=1;in.currentTick=4;in.firstMoveGraceFlag=0;in.associatedThing++;
    OK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==1&&f.world.projectiles.count==2&&f.world.timeline.count==2);
    OK(f.world.projectiles.entries[1].firstMoveGraceFlag==0);
    OK(f.projectiles[1].eventIndex==0&&f.projectiles[0].eventIndex==1);
    fprintf(stderr,"F0212 earlier insertion: events=(%d@%u,%d@%u) typedEventIndex=(%u,%u) rawEventIndex=(%u,%u)\n",
            f.world.timeline.events[0].aux0,f.world.timeline.events[0].fireAtTick,
            f.world.timeline.events[1].aux0,f.world.timeline.events[1].fireAtTick,
            f.projectiles[0].eventIndex,f.projectiles[1].eventIndex,
            read_word(f.rawC14+6),read_word(f.rawC14+14));
    OK(read_word(f.rawC14+14)==0&&read_word(f.rawC14+6)==1);
    OK(f.world.timeline.events[0].aux0==1&&f.world.timeline.events[0].fireAtTick==5);
    OK(f.world.timeline.events[1].aux0==0&&f.world.timeline.events[1].fireAtTick==11);
    OK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    /* Rejections preserve all fields, including physical rows and RNG. */
    init_source_fixture(&f);before=f;in=source_input();in.mapX=2;
    OK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==-1&&!memcmp(&f,&before,sizeof(f)));
    init_source_fixture(&f);in=source_input();
    f.world.timeline.count=TIMELINE_QUEUE_CAPACITY;before=f;
    OK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==-1&&!memcmp(&f,&before,sizeof(f)));
    init_source_fixture(&f);in=source_input();
    f.world.projectiles.entries[0].reserved3=1;f.world.projectiles.count=1;before=f;
    OK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==-1&&!memcmp(&f,&before,sizeof(f)));
    init_source_fixture(&f);in=source_input();
    for(int i=0;i<2;i++) {
        f.projectiles[i].next=THING_ENDOFLIST;
        f.rawC14[i*8]=0xfe;f.rawC14[i*8+1]=0xff;
    }
    before=f;
    OK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==-1&&!memcmp(&f,&before,sizeof(f)));
    init_source_fixture(&f);in=source_input();in.associatedThing=THING_NONE;before=f;
    OK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==-1&&!memcmp(&f,&before,sizeof(f)));
    for(int invalid=0;invalid<2;invalid++) {
        init_source_fixture(&f);in=source_input();
        in.associatedThing=invalid?0x10000:-1;before=f;
        OK(!F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
        OK(slot==-1&&!memcmp(&f,&before,sizeof(f)));
    }
    puts("PASS: source F0212 C14/C48-C49 publication, EventIndex rebase and complete rollback");
    return 0;
}

static int test_source_flight_compact_destination(void)
{
    static struct SourceFixture f;
    unsigned char squares[3] = {0x20,0x20,0x20};
    unsigned short sft[3] = {THING_NONE,THING_NONE,THING_NONE};
    unsigned short columns[3] = {0,0,0};
    struct ProjectileCreateInput_Compat in=source_input();
    struct TickResult_Compat result;
    int slot=-1;
    init_source_fixture(&f);
    f.map.width=3;f.tiles.squareData=squares;f.tiles.squareCount=3;
    f.dungeon.columnsCumulativeSquareFirstThingCount=columns;
    f.dungeon.dungeonColumnCount=3;
    f.things.squareFirstThings=sft;f.things.squareFirstThingCount=3;
    /* A real later compact entry must stay at x2 when the source x0
     * entry disappears and the empty destination x1 obtains its own row. */
    OK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
        (unsigned short)(THING_TYPE_WEAPON<<10),THING_ENDOFLIST,0,2,0));
    in.category=PROJECTILE_CATEGORY_MAGICAL;
    in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    in.associatedThing=0xff83;
    OK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
    OK(slot==0);
    f.world.gameTick=11;
    memset(&result,0,sizeof(result));
    OK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
    OK(f.world.projectiles.entries[0].reserved3);
    OK(f.world.projectiles.entries[0].mapX==1);
    OK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0)==THING_ENDOFLIST);
    OK((F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,1,0)&0x3fff)==(THING_TYPE_PROJECTILE<<10));
    OK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,2,0)==(THING_TYPE_WEAPON<<10));
    OK(f.weapons[0].next==THING_ENDOFLIST&&read_word(f.rawWeapons)==THING_ENDOFLIST);
    OK(f.projectiles[0].next==THING_ENDOFLIST&&read_word(f.rawC14)==THING_ENDOFLIST);
    f.world.gameTick=12;
    memset(&result,0,sizeof(result));
    OK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
    OK(f.world.projectiles.entries[0].reserved3);
    OK((F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,1,0)&0x3fff)==(THING_TYPE_PROJECTILE<<10));
    OK(f.projectiles[0].next==THING_ENDOFLIST&&read_word(f.rawC14)==THING_ENDOFLIST);
    OK(f.weapons[0].next==THING_ENDOFLIST&&read_word(f.rawWeapons)==THING_ENDOFLIST);
    puts("PASS: native F0219 flight inserts the empty destination compact SFT without corrupting a later owner");
    return 0;
}
static int test_source_flight_teleporter_scope(void)
{
    static struct SourceFixture f;
    for (int scope=0;scope<4;++scope) {
        struct DungeonTeleporter_Compat tp={0};
        unsigned char rawTp[6]={0};
        unsigned char squares[3]={0x20,0xa8,0x20};
        unsigned short sft[3]={THING_NONE,THING_NONE,THING_NONE},columns[3]={0,0,0};
        struct ProjectileCreateInput_Compat in=source_input();
        struct TickResult_Compat result;
        int slot=-1;
        init_source_fixture(&f);
        f.map.width=3;f.tiles.squareData=squares;f.tiles.squareCount=3;
        f.dungeon.columnsCumulativeSquareFirstThingCount=columns;f.dungeon.dungeonColumnCount=3;
        f.things.squareFirstThings=sft;f.things.squareFirstThingCount=3;
        f.things.teleporters=&tp;f.things.teleporterCount=f.things.thingCounts[THING_TYPE_TELEPORTER]=1;
        f.dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=1;
        f.things.rawThingData[THING_TYPE_TELEPORTER]=rawTp;
        tp.next=THING_ENDOFLIST;tp.targetMapX=2;tp.absoluteRotation=1;tp.scope=scope;
        rawTp[0]=0xfe;rawTp[1]=0xff;
        unsigned short packed=(unsigned short)(2u|0x1000u|((unsigned)scope<<13));
        rawTp[2]=packed&0xff;rawTp[3]=packed>>8;
        OK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
            THING_TYPE_TELEPORTER<<10,THING_ENDOFLIST,0,1,0));
        in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
        in.associatedThing=0xff83;
        OK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
        f.world.gameTick=11;memset(&result,0,sizeof(result));
        OK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
        OK(slot==0&&f.world.projectiles.entries[0].reserved3);
        int target=scope==1?1:2;
        OK(f.world.projectiles.entries[0].mapX==target);
        OK(f.world.projectiles.entries[0].direction==(scope==1?1:0));
        unsigned short head=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,target,0);
        if(scope==1)head=tp.next;
        OK((head&0x3fff)==(THING_TYPE_PROJECTILE<<10));
        OK(f.projectiles[0].next==THING_ENDOFLIST&&read_word(f.rawC14)==THING_ENDOFLIST);
        OK(f.projectiles[0].eventIndex<f.world.timeline.count);
        OK(f.world.timeline.events[f.projectiles[0].eventIndex].mapX==target);
        OK(read_word(f.rawC14+6)==f.projectiles[0].eventIndex);
    }
    puts("PASS: native C14 crossing accepts source teleporter scopes0/2/3, excludes1 and retains F0263/event ownership");
    return 0;
}
int main(void)
{
    if(test_raw_transaction()||test_source_publication()||test_source_flight_compact_destination()||test_source_flight_teleporter_scope())return 1;
    return 0;
}
