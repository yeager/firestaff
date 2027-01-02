/* Synthetic raw-owner F0217/F0232 runtime gate. No original-media claim.
 * Reuse the admitted C14/C48 constructor, not a cached impact substitution. */
#define main f0217_champion_fixture_unused_main
#include "test_dm1_v1_f0217_champion_damage_runtime_pc34_compat.c"
#undef main
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"

static void door_diagnostic(const Fixture* f,const struct DungeonDoor_Compat* door,
                            const unsigned char* rawDoor,const char* phase)
{
    const struct ProjectileInstance_Compat* p=&f->world.projectiles.entries[0];
    fprintf(stderr,"DOOR %s expect100: F0511 sourceEND/targetDOOR0 (SFT compacts), door.next C14index0 C14.next fffe K/A251 event live; actual compact heads %04x/%04x door.next %04x/raw%04x C14.next %04x/raw%04x K/A %u/%u raw%u/%u event %u/raw%u squares %02x/%02x runtime %d:%d,%d cell%d scheduled%u active%d rng%08x queue%d\n",
            phase,f->heads[0],f->heads[1],door->next,rawDoor[0]|(rawDoor[1]<<8),
            f->projectile.next,f->rawProjectile[0]|(f->rawProjectile[1]<<8),
            f->projectile.kineticEnergy,f->projectile.attack,f->rawProjectile[4],f->rawProjectile[5],
            f->projectile.eventIndex,f->rawProjectile[6]|(f->rawProjectile[7]<<8),
            f->squares[0],f->squares[1],p->mapIndex,p->mapX,p->mapY,p->cell,
            (unsigned)p->scheduledAtTick,p->reserved3,(unsigned)f->world.masterRng.seed,f->world.timeline.count);
    for(int i=0,shown=0;i<f->world.timeline.count && shown<4;++i) {
        const struct TimelineEvent_Compat* e=&f->world.timeline.events[i];
        if(e->mapIndex!=0) continue;
        fprintf(stderr,"DOOR queue[%d] kind%d T%u map%d %d,%d cell%d aux=%d/%d/%d/%d/%d\n",
                i,e->kind,(unsigned)e->fireAtTick,e->mapIndex,e->mapX,e->mapY,e->cell,
                e->aux0,e->aux1,e->aux2,e->aux3,e->aux4);
        ++shown;
    }
}

static int door_case(int native,int state,int melee,int magic,int doorSet,
                     int openDoor,int crowded,int physical)
{
    static Fixture f;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonDoor_Compat door;
    unsigned char rawDoor[4],otherSquares[2]={0x20,0x20};
    unsigned short columns[4]={0,1,2,2};
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    struct RngState_Compat predicted;
    int attack=0,expectedState=state,ok=1,c02=0,c10=0;
    if(!setup(&f,0)) return expect(0,"real C14 source constructor admits");
    memset(&door,0,sizeof(door)); memset(rawDoor,0,sizeof(rawDoor));
    maps[0]=f.map; maps[1]=f.map; maps[0].doorSet0=doorSet; maps[1].doorSet0=3;
    tiles[0]=f.tiles; tiles[1]=f.tiles; tiles[1].squareData=otherSquares;
    f.dungeon.maps=maps; f.dungeon.tiles=tiles; f.dungeon.header.mapCount=2;
    f.dungeon.header.squareFirstThingCount=2;
    f.dungeon.dungeonColumnCount=4; f.dungeon.columnsCumulativeSquareFirstThingCount=columns;
    f.world.partyMapIndex=f.world.party.mapIndex=1;
    f.world.party.mapX=1;
    f.squares[1]=(unsigned char)((DUNGEON_ELEMENT_DOOR<<5)|0x10|state);
    f.heads[1]=0; /* C00 door zero, first owner on its real flagged square. */
    f.things.doors=&door; f.things.doorCount=f.things.thingCounts[THING_TYPE_DOOR]=1;
    f.things.rawThingData[THING_TYPE_DOOR]=rawDoor; f.dungeon.header.thingCounts[THING_TYPE_DOOR]=1;
    door.next=THING_ENDOFLIST; door.meleeDestructible=melee;
    door.magicDestructible=magic; door.button=openDoor;
    word(rawDoor,THING_ENDOFLIST); word(rawDoor+2,(melee<<8)|(magic<<7)|(openDoor<<6));
    /* Lightning has enough native energy for a wooden door, but not Ra.
     * FF84 instead exercises its independent C10 toggle route. */
    f.projectile.slot=physical?(THING_TYPE_WEAPON<<10):(openDoor?0xff84:0xff82);
    if(!physical) {
        /* The shared constructor's Rock is not the encoded spell's Slot. */
        f.weapon.next=THING_NONE;
        word(f.rawWeapon,THING_NONE);
    }
    word(f.rawProjectile+2,f.projectile.slot);
    f.world.projectiles.entries[0].reserved1=f.projectile.slot;
    f.world.projectiles.entries[0].projectileCategory=physical?PROJECTILE_CATEGORY_KINETIC:PROJECTILE_CATEGORY_MAGICAL;
    f.world.projectiles.entries[0].projectileSubtype=physical?30:(openDoor?PROJECTILE_SUBTYPE_OPEN_DOOR:PROJECTILE_SUBTYPE_LIGHTNING_BOLT);
    /* Runtime and raw source Attack agree; no cached formula substitution. */
    f.world.projectiles.entries[0].attack=255;
    predicted=f.world.masterRng;
    if(!openDoor && native && !physical) {
        /* F0219 first crosses into the door square without impact. The
         * following intra-square C49 at T103 decays another four before
         * F0216 lightning and F0217's +1 and RANDOM(impact+1). */
        int a=F0732_COMBAT_RngRandom_Compat(&predicted,16);
        a+=F0732_COMBAT_RngRandom_Compat(&predicted,16)+10;
        a=(a<<4)+247; a=((a+247)>>4)+1;
        a+=F0732_COMBAT_RngRandom_Compat(&predicted,(a>>1)+1);
        a+=F0732_COMBAT_RngRandom_Compat(&predicted,4);
        { int reduced=a-(32-(247>>3)); a=(a>>1)>reduced?a>>1:reduced; }
        ++a; attack=a+F0732_COMBAT_RngRandom_Compat(&predicted,a);
        if(state==4 && melee && attack>=(int[]){110,42,230,255}[doorSet]) expectedState=5;
        /* F0213:165-170 publishes lightning Attack=247>>1=123,
         * then always draws RANDOM((123>>1)+1), before actor presence. */
        (void)F0732_COMBAT_RngRandom_Compat(&predicted,62);
    }
    if(crowded) {
        struct TimelineEvent_Compat future;
        memset(&future,0,sizeof(future)); future.kind=TIMELINE_EVENT_DOOR_DESTRUCTION;
        future.fireAtTick=10000; future.mapIndex=1; future.mapX=0;
        while(f.world.timeline.count<TIMELINE_QUEUE_CAPACITY)
            if(!F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&future)) return expect(0,"bounded future queue fills");
    }
    memset(&context,0,sizeof(context)); context.leaderHandThing=THING_NONE;
    context.projectileSourceProfileBound=native; context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
    if(native) {
        int next=0,unexpected=0;
        for(int i=0;i<f.world.timeline.count;++i) {
            const struct TimelineEvent_Compat* e=&f.world.timeline.events[i];
            if(e->kind==TIMELINE_EVENT_PROJECTILE_MOVE && e->fireAtTick==103 &&
               e->mapIndex==0 && e->mapX==1 && e->mapY==0 &&
               e->aux2==DM1_EVENT_MOVE_PROJECTILE) ++next;
            if(e->mapIndex==0 && (e->kind==TIMELINE_EVENT_DOOR_DESTRUCTION ||
               e->kind==TIMELINE_EVENT_SENSOR_DELAYED)) ++unexpected;
        }
        ok &= expect(next==1 && !unexpected && (f.squares[1]&7)==state &&
                     f.world.masterRng.seed==2,
                     "native crossing moves into door without impact, RNG or door event; actual C49 owns T103");
        ok &= expect(F0511_DUNGEON_GetSquareFirstThing_Compat(
                         &f.dungeon,&f.things,0,0,0)==THING_ENDOFLIST &&
                     F0511_DUNGEON_GetSquareFirstThing_Compat(
                         &f.dungeon,&f.things,0,1,0)==0 &&
                     THING_GET_TYPE(door.next)==THING_TYPE_PROJECTILE &&
                     THING_GET_INDEX(door.next)==0 &&
                     (rawDoor[0]|(rawDoor[1]<<8))==door.next &&
                     f.projectile.next==THING_ENDOFLIST && f.projectile.kineticEnergy==251 &&
                     (f.rawProjectile[0]|(f.rawProjectile[1]<<8))==THING_ENDOFLIST &&
                     f.rawProjectile[4]==251 && f.rawProjectile[5]==251 &&
                     f.projectile.eventIndex!=0xffffu,
                     "crossing preserves real raw C14 and target door SFT ownership");
        if(!ok) door_diagnostic(&f,&door,rawDoor,"after crossing100");
        f.world.gameTick=f.world.timeline.nowTick=103;
        memset(&result,0,sizeof(result));
        (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
        if(f.rawProjectile[0]!=0xff || f.rawProjectile[1]!=0xff ||
           (!openDoor && !physical && f.world.masterRng.seed!=predicted.seed))
            door_diagnostic(&f,&door,rawDoor,"after intra103");
    }
    for(int i=0;i<f.world.timeline.count;++i) {
        const struct TimelineEvent_Compat* e=&f.world.timeline.events[i];
        if(e->mapIndex==0 && e->mapX==1 && e->mapY==0) {
            if(e->kind==TIMELINE_EVENT_DOOR_DESTRUCTION) { ++c02; ok &= expect(e->fireAtTick==101,"legacy C02 stays T+1"); }
            if(e->aux0==10 && e->kind==TIMELINE_EVENT_SENSOR_DELAYED) { ++c10; ok &= expect(e->fireAtTick==104,"OpenDoor C10 stays intra-impact T103+1"); }
        }
    }
    if(openDoor) {
        ok &= expect(c10==1 && c02==0 && (f.squares[1]&7)==state,"native OpenDoor preserves its separate toggle route");
        /* PROJEXPL.C F0217:485-490 only breaks: F0213 then makes C004 and
         * its one-tick C25, and no thud is requested (560-585). */
        if(native) ok &= expect(door.next==((1<<14)|(THING_TYPE_EXPLOSION<<10)) &&
                     f.explosion.type==4 && !f.explosion.centered &&
                     (f.rawExplosion[2]&0x7f)==4 && f.world.explosions.count==1,
                     "native OpenDoor leaves a C004 explosion on the door square");
    }
    else if(native && !physical) {
        int c25=0;
        for(int i=0;i<f.world.timeline.count;++i) {
            const struct TimelineEvent_Compat* e=&f.world.timeline.events[i];
            if(e->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE && e->fireAtTick==104 &&
               e->mapIndex==0 && e->mapX==1 && e->mapY==0 && e->cell==1)
                ++c25;
        }
        ok &= expect((f.squares[1]&7)==expectedState && c02==0,"native FALSE/zero-delay F0232 gates immediate state without C02");
        ok &= expect(F0511_DUNGEON_GetSquareFirstThing_Compat(
                         &f.dungeon,&f.things,0,1,0)==0 &&
                     door.next==((1<<14)|(THING_TYPE_EXPLOSION<<10)) &&
                     (rawDoor[0]|(rawDoor[1]<<8))==door.next &&
                     f.explosion.next==THING_ENDOFLIST && f.explosion.type==2 &&
                     f.explosion.attack==123 && !f.explosion.centered &&
                     (f.rawExplosion[2]&0x7f)==2 && f.rawExplosion[3]==123 && c25==1,
                     "source lightning C15 type2 Attack123 cell1 has one door-chain owner and C25 at104");
        ok &= expect(f.world.masterRng.seed==predicted.seed,"exact native F0216, door roll and real lightning initial-burst RNG");
        if(state==4 && melee && doorSet==1) ok &= expect(expectedState==5,"independent strong wooden-door oracle actually destroys");
    } else if(!native) ok &= expect(c02==1 && (f.squares[1]&7)==state,"legacy keeps queued approximation without immediate mutation");
    if(physical) {
        /* F0219:743 hits on the NEW cell1, but F0215:258 drops Slot in
         * the ORIGINAL projectile Thing cell0 from this intra-step. */
        ok &= expect(c02==0 &&
                     F0511_DUNGEON_GetSquareFirstThing_Compat(
                         &f.dungeon,&f.things,0,1,0)==0 &&
                     door.next==(THING_TYPE_WEAPON<<10) &&
                     THING_GET_CELL(door.next)==0 &&
                     f.weapon.next==THING_ENDOFLIST &&
                     f.rawWeapon[0]==0xfe && f.rawWeapon[1]==0xff &&
                     !f.world.projectiles.entries[0].reserved3,
                     "one native Rock floor owner retains original cell0, not intra-door hit cell1");
    }
    ok &= expect(f.rawProjectile[0]==0xff && f.rawProjectile[1]==0xff &&
                 f.rawProjectile[6]==0xff && f.rawProjectile[7]==0xff,
                 "real native C14 and event owner retire after door transaction");
    return ok;
}
/* PROJEXPL.C F0217:490-506 consumes RANDOM128 before its late key-icon
 * exclusion. Raw JUNK.Type9 maps through F0032/F0033 to Iron Key icon176;
 * substituting the subtype byte would incorrectly admit a required key. */
static int raw_iron_key_bars_case(int late)
{
    static Fixture f;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonDoor_Compat door;
    struct DungeonJunk_Compat key;
    unsigned char rawDoor[4]={0xfe,0xff,0,0},rawKey[4]={0xfe,0xff,9,0},otherSquares[2]={0x20,0x20};
    unsigned short columns[4]={0,1,2,2};
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    struct RngState_Compat predicted;
    int ok=1,roll,attack;
    if(!setup(&f,0))return expect(0,"raw source C14 fixture is admitted before the key-slot case");
    memset(&door,0,sizeof(door));memset(&key,0,sizeof(key));
    maps[0]=f.map;maps[1]=f.map;maps[0].doorSet0=0;
    tiles[0]=f.tiles;tiles[1]=f.tiles;tiles[1].squareData=otherSquares;
    f.dungeon.maps=maps;f.dungeon.tiles=tiles;f.dungeon.header.mapCount=2;
    f.dungeon.dungeonColumnCount=4;f.dungeon.columnsCumulativeSquareFirstThingCount=columns;
    f.dungeon.header.squareFirstThingCount=2;
    f.squares[1]=(DUNGEON_ELEMENT_DOOR<<5)|0x10|4;f.heads[1]=0;
    f.things.doors=&door;f.things.doorCount=f.things.thingCounts[THING_TYPE_DOOR]=1;
    f.things.rawThingData[THING_TYPE_DOOR]=rawDoor;f.dungeon.header.thingCounts[THING_TYPE_DOOR]=1;
    door.next=THING_ENDOFLIST;
    f.things.junks=&key;f.things.junkCount=f.things.thingCounts[THING_TYPE_JUNK]=1;
    f.things.rawThingData[THING_TYPE_JUNK]=rawKey;f.dungeon.header.thingCounts[THING_TYPE_JUNK]=1;
    key.next=THING_ENDOFLIST;key.type=9;
    f.weapon.next=THING_NONE;word(f.rawWeapon,THING_NONE);
    f.projectile.slot=THING_TYPE_JUNK<<10;word(f.rawProjectile+2,f.projectile.slot);
    f.world.projectiles.entries[0].reserved1=f.projectile.slot;
    /* No reserved0 icon injection: the loaded raw owner must supply F0033. */
    f.world.partyMapIndex=f.world.party.mapIndex=1;f.world.party.mapX=1;
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=late?DM1_F0216_SOURCE_PC34:DM1_F0216_SOURCE_LEGACY;
    context.projectileKeysPassDoors=!late; /* as Atari ST 1.0 */
    ok &= expect(dm1_v1_dungeon_get_object_subtype_pc34(&f.things,THING_TYPE_JUNK<<10)==9&&
                 dm1_v1_dungeon_get_object_icon_index_pc34(&f.things,THING_TYPE_JUNK<<10,0)==176&&
                 (dm1_v1_dungeon_get_object_allowed_slots_pc34(&f.things,THING_TYPE_JUNK<<10)&0x0100),
                 "real raw Iron Key subtype9 owns source icon176 and pouch/door-pass AllowedSlots bit0100");
    predicted=f.world.masterRng;
    memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
    ok &= expect(f.world.masterRng.seed==predicted.seed&&f.projectile.kineticEnergy==251&&
                 f.world.projectiles.entries[0].reserved3&&door.next==(THING_TYPE_PROJECTILE<<10),
                 "actual first C49 crosses into bars with no gate draw and one native projectile owner");
    /* Fixed fixture seed2, chosen before execution; no result/seed search.
     * Both source profiles consume the same favorable door-pass draw. */
    roll=F0732_COMBAT_RngRandom_Compat(&predicted,128);
    ok &= expect(roll<247,"independent fixed-seed RANDOM128 admits the key except for the late native icon-range exclusion");
    if(late) {
        /* F0216 physical JUNK: RANDOM4 + full source weight2, then the
         * native energy/attack adjustment and unconditional F0232 roll. */
        attack=F0732_COMBAT_RngRandom_Compat(&predicted,4)+2;
        attack=((attack+247)>>4)+1;
        attack+=F0732_COMBAT_RngRandom_Compat(&predicted,(attack>>1)+1);
        attack+=F0732_COMBAT_RngRandom_Compat(&predicted,4);
        {int reduced=attack-(32-(247>>3));attack=(attack>>1)>reduced?attack>>1:reduced;}
        ++attack;(void)F0732_COMBAT_RngRandom_Compat(&predicted,attack);
    }
    f.world.gameTick=f.world.timeline.nowTick=103;
    memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
    ok &= expect(f.world.masterRng.seed==predicted.seed,"late blocked-key impact and early key passage consume their exact source RNG branches after the same door draw");
    int keyFloors=0,c14Floors=0,c49=0;
    for(int m=0;m<2;m++)for(int x=0;x<2;x++) {
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,0);
        for(int guard=0;t!=THING_NONE&&t!=THING_ENDOFLIST&&guard<8;guard++,t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t)) {
            keyFloors+=(t&0x3fff)==(THING_TYPE_JUNK<<10);
            c14Floors+=THING_GET_TYPE(t)==THING_TYPE_PROJECTILE;
        }
    }
    for(int i=0;i<f.world.timeline.count;i++)c49+=f.world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&f.world.timeline.events[i].aux0==0;
    ok &= expect((f.squares[1]&7)==4&&key.next==THING_ENDOFLIST&&
                 rawKey[0]==0xfe&&rawKey[1]==0xff&&rawKey[2]==9&&rawKey[3]==0,
                 "the original closed bars and genuine Iron Key payload stay unchanged in both source profiles");
    if(late)ok &= expect(!f.world.projectiles.entries[0].reserved3&&c14Floors==0&&c49==0&&keyFloors==1&&
                         door.next==(THING_TYPE_JUNK<<10)&&THING_GET_CELL(door.next)==0&&
                         f.rawProjectile[0]==0xff&&f.rawProjectile[1]==0xff&&f.rawProjectile[6]==0xff&&f.rawProjectile[7]==0xff,
                         "late native icon176 exclusion retires C14/C49 and drops the one real key on its original cell0 without passing bars");
    else {
        int index=f.projectile.eventIndex;
        ok &= expect(f.world.projectiles.entries[0].reserved3&&c14Floors==1&&keyFloors==0&&c49==1&&
                     door.next==((1<<14)|(THING_TYPE_PROJECTILE<<10))&&index<f.world.timeline.count&&
                     f.world.timeline.events[index].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                     f.world.timeline.events[index].aux0==0&&f.world.timeline.events[index].fireAtTick==106&&
                     (f.rawProjectile[0]|(f.rawProjectile[1]<<8))==THING_ENDOFLIST&&
                     (f.rawProjectile[6]|(f.rawProjectile[7]<<8))==index&&f.projectile.slot==(THING_TYPE_JUNK<<10),
                     "native LEGACY profile really passes the favorable bars gate and retains one raw C14/key association with exact off-map C49T106");
    }
    return ok;
}
int main(void)
{
    int ok=1;
    ok &= door_case(1,4,1,0,1,0,0,0);
    ok &= door_case(1,4,1,0,3,0,0,0); /* weak against Ra on target map, not party's map */
    ok &= door_case(1,4,0,1,1,0,0,0); /* magical projectile still FALSE */
    ok &= door_case(1,2,1,1,1,0,0,0);
    ok &= door_case(1,3,1,1,1,0,0,0);
    ok &= door_case(1,4,1,0,1,0,1,0);
    ok &= door_case(0,4,1,0,1,0,0,0);
    ok &= door_case(1,4,1,1,1,1,0,0);
    ok &= door_case(1,4,0,0,1,0,0,1);
    ok &= raw_iron_key_bars_case(1);
    ok &= raw_iron_key_bars_case(0);
    return ok?0:1;
}
