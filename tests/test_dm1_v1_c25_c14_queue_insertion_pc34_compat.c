/* Source-shaped native insertion regression; no original-media claim.
 * PROJEXPL.C F0212:55-92 creates C14/C48; F0219:755-762 uses +3 off-party
 * for PC34/MEDIA183; F0213:158-165 creates C15/C25 at current GameTime+1.
 * The compact host queue must retain each live C14's physical EventIndex
 * when that genuine earlier C25 is inserted. No fabricated future event. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1; } } while(0)
static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonProjectile_Compat c14;
    struct DungeonExplosion_Compat c15;
    unsigned char rawC14[8],rawC15[4],squares[2][4];
    unsigned short sft[8],columns[8];
} f;
static unsigned short word(const unsigned char* p)
{ return (unsigned short)(p[0]|((unsigned short)p[1]<<8)); }
static int owners(unsigned short expected)
{
    int n=0;
    for(int m=0;m<2;++m)for(int x=0;x<4;++x) {
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,0);
        int guard=0;
        if(t==THING_NONE)continue;
        while(t!=THING_ENDOFLIST&&t!=THING_NONE&&guard++<4) {
            n+=t==expected;t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
        }
        if(t!=THING_ENDOFLIST)return -1;
    }
    return n;
}
static int snapshot_diagnostic(const char* label)
{
    int n=F0899_WORLD_SerializedSize_Compat(&f.world),written=0,rc=0;
    unsigned char* bytes=n>0?malloc((size_t)n):NULL;
    if(bytes)rc=F0897_WORLD_Serialize_Compat(&f.world,bytes,n,&written);
    fprintf(stderr,"%s snapshotSize%d serializeResult%d written%d (diagnostic, not a C14-owner oracle)\n",label,n,rc,written);
    free(bytes);return rc;
}
int main(int argc,char** argv)
{
    const char* mode=argc>1?argv[1]:"birth";
    int equal=!strcmp(mode,"equal"),late=!strcmp(mode,"late");
    int sentinelQueued=!strcmp(mode,"sentinel-queued");
    int sentinelMixed=!strcmp(mode,"sentinel-mixed-next");
    int retiredSentinel=!strcmp(mode,"retired-sentinel");
    int badFire=!strcmp(mode,"bad-raw-fire");
    int badRaw=!strcmp(mode,"bad-raw")||badFire,badIndex=!strcmp(mode,"bad-index");
    int badOwner=!strcmp(mode,"bad-owner"),full=!strcmp(mode,"full");
    int unaffected=!strcmp(mode,"unaffected-bad");
    int continuation=!strcmp(mode,"continuation");
    int badContinuation=!strcmp(mode,"bad-continuation-owner");
    int expectedIndex=(equal||late||unaffected)?0:1;
    int c25Index=expectedIndex?0:1;
    static unsigned char beforeWhole[sizeof(f)];
    struct ProjectileCreateInput_Compat launch;
    struct ExplosionCreateInput_Compat explosion;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    struct TimelineEvent_Compat beforeMove;
    struct ProjectileInstance_Compat beforeRuntime;
    unsigned char beforeRaw[8];
    struct DungeonProjectile_Compat beforeTyped;
    unsigned short c14Thing,c15Thing;
    unsigned char priority;
    unsigned int seed;
    int slot=-1;
    memset(&f,0,sizeof(f));memset(&launch,0,sizeof(launch));
    memset(&explosion,0,sizeof(explosion));memset(&context,0,sizeof(context));
    CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
    csb_v1_projectile_speed_normalization_set(0); /* Explicit PC34 source policy. */
    f.world.partyMapIndex=f.world.party.mapIndex=0;f.world.gameTick=100;
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    f.dungeon.loaded=f.dungeon.tilesLoaded=1;f.dungeon.header.mapCount=2;
    f.dungeon.maps=f.maps;f.dungeon.tiles=f.tiles;
    f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;f.dungeon.dungeonColumnCount=8;
    f.dungeon.header.squareFirstThingCount=8;
    for(int m=0;m<2;++m) {
        f.maps[m].width=4;f.maps[m].height=1;
        f.tiles[m].squareData=f.squares[m];f.tiles[m].squareCount=4;
        for(int x=0;x<4;++x)f.squares[m][x]=DUNGEON_ELEMENT_CORRIDOR<<5;
    }
    for(int i=0;i<8;++i)f.sft[i]=THING_NONE;
    f.things.loaded=1;f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=8;
    memset(f.rawC14,0xff,sizeof(f.rawC14));memset(&f.c14,0,sizeof(f.c14));
    f.c14.next=f.c14.slot=f.c14.eventIndex=THING_NONE;f.c14.kineticEnergy=f.c14.attack=255;
    f.things.projectiles=&f.c14;f.things.projectileCount=f.things.thingCounts[THING_TYPE_PROJECTILE]=1;
    f.dungeon.header.thingCounts[THING_TYPE_PROJECTILE]=1;
    f.things.rawThingData[THING_TYPE_PROJECTILE]=f.rawC14;
    memset(f.rawC15,0xff,sizeof(f.rawC15));
    f.c15.next=THING_NONE;f.c15.type=127;f.c15.centered=1;f.c15.attack=255;
    f.things.explosions=&f.c15;f.things.explosionCount=f.things.thingCounts[THING_TYPE_EXPLOSION]=1;
    f.dungeon.header.thingCounts[THING_TYPE_EXPLOSION]=1;
    f.things.rawThingData[THING_TYPE_EXPLOSION]=f.rawC15;
    launch.category=PROJECTILE_CATEGORY_MAGICAL;launch.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    launch.ownerKind=PROJECTILE_OWNER_CHAMPION;launch.ownerIndex=0;
    launch.mapIndex=1;launch.mapX=0;launch.mapY=0;launch.direction=1;launch.cell=1;
    launch.kineticEnergy=80;launch.attack=40;launch.stepEnergy=10;
    launch.firstMoveGraceFlag=1;launch.currentTick=100;launch.associatedThing=0xff83;
    if(retiredSentinel)f.squares[1][1]=DUNGEON_ELEMENT_WALL<<5;
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&launch,&slot));
    CHECK(slot==0&&f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==101);
    CHECK(f.c14.eventIndex==0&&word(f.rawC14+6)==0);
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    if(!strcmp(mode,"hurt-c20")||!strcmp(mode,"hurt-c20-bad-raw")) {
        f.world.party.mapX=f.world.party.mapY=0;
        f.world.gameTick=101;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==104&&
              f.c14.eventIndex==0&&word(f.rawC14+6)==0);
        seed=f.world.masterRng.seed;
        if(!strcmp(mode,"hurt-c20-bad-raw")) {
            f.rawC14[6]=1;memcpy(beforeWhole,&f,sizeof(f));
            CHECK(!DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world,0));
            CHECK(!memcmp(beforeWhole,&f,sizeof(f)));
            puts("PASS malformed affected C14 rejects C20 before queue/raw/RNG mutation");return 0;
        }
        memcpy(beforeRaw,f.rawC14,8);
        CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world,0));
        fprintf(stderr,"actual F0230 C20T102 before C14T104 rawIndex%u typedIndex%u expected1\n",word(f.rawC14+6),f.c14.eventIndex);
        CHECK(f.world.timeline.count==2&&f.world.timeline.events[0].kind==TIMELINE_EVENT_PLAY_SOUND&&
              f.world.timeline.events[0].fireAtTick==102&&f.c14.eventIndex==1&&word(f.rawC14+6)==1);
        CHECK(!memcmp(beforeRaw,f.rawC14,6)&&f.world.masterRng.seed==seed);
        f.world.gameTick=102;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        CHECK(f.world.timeline.count==1&&f.c14.eventIndex==0&&word(f.rawC14+6)==0&&
              f.world.projectiles.entries[0].scheduledAtTick==104);
        f.world.gameTick=104;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==107&&
              f.c14.eventIndex==0&&word(f.rawC14+6)==0&&f.world.projectiles.entries[0].reserved3);
        puts("PASS genuine C20 insertion/pop preserves raw/typed/runtime C14 through next flight");return 0;
    }
    if(retiredSentinel) {
        struct TimelineEvent_Compat impactC25;
        struct ExplosionInstance_Compat* effect;
        unsigned char freeC14[8];
        struct DungeonProjectile_Compat freeTyped;
        /* A real wall impact pops C48/C49 and F0214 sets EventIndexFFFF
         * while C14 is still allocated. Its actual F0217->F0213 call must
         * admit that congruent, no-longer-queued sentinel before F0215 frees
         * C14. No test writes fabricate the positive sentinel state. */
        f.world.gameTick=101;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&
            f.world.timeline.events[0].fireAtTick==102&&f.world.timeline.events[0].mapIndex==1);
        impactC25=f.world.timeline.events[0];
        CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(impactC25.aux4,&c15Thing,&priority)&&priority==0&&owners(c15Thing)==1);
        effect=&f.world.explosions.entries[impactC25.aux0];
        CHECK(effect->reserved0&&effect->explosionType==C003_EXPLOSION_HARM_NON_MATERIAL&&
            effect->attack==f.c15.attack&&impactC25.aux2==f.c15.attack&&f.c15.type==3&&
            (f.rawC15[2]&127)==3&&f.rawC15[3]==f.c15.attack);
        CHECK(f.c14.next==THING_NONE&&word(f.rawC14)==THING_NONE&&
            f.c14.eventIndex==0xffff&&word(f.rawC14+6)==0xffff&&
            !f.world.projectiles.entries[0].reserved3&&f.world.projectiles.count==0);
        fprintf(stderr,"real popped C14 sentinel accepted by native impact birth: C25T%u packed%04x C15Attack%u rawC14Next%04x index%04x\n",impactC25.fireAtTick,c15Thing,f.c15.attack,word(f.rawC14),word(f.rawC14+6));
        f.world.gameTick=102;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        CHECK(f.world.timeline.count==0&&f.c15.next==THING_NONE&&word(f.rawC15)==THING_NONE&&owners(c15Thing)==0);
        /* The now genuinely free, congruent C14 row also must not block a
         * later native birth. It retains its legitimate stale Slot payload. */
        memcpy(freeC14,f.rawC14,8);freeTyped=f.c14;seed=f.world.masterRng.seed;
        explosion.explosionType=C003_EXPLOSION_HARM_NON_MATERIAL;explosion.attack=18;
        explosion.mapIndex=explosion.mapX=explosion.mapY=0;explosion.cell=2;explosion.currentTick=102;
        CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&explosion,2));
        CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==103&&
            f.world.timeline.events[0].mapIndex==0&&f.world.masterRng.seed==seed);
        CHECK(!memcmp(freeC14,f.rawC14,8)&&!memcmp(&freeTyped,&f.c14,sizeof(freeTyped)));
        CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(f.world.timeline.events[0].aux4,&c15Thing,&priority)&&owners(c15Thing)==1);
        puts("PASS real retired allocated sentinel and subsequent congruent free C14 do not block native C25 births");return 0;
    }
    if(continuation||badContinuation) {
        struct ExplosionInstance_Compat beforeExplosion;
        struct RngState_Compat oracle;
        explosion.explosionType=continuation?C007_EXPLOSION_POISON_CLOUD:C100_EXPLOSION_REBIRTH_STEP1;
        explosion.attack=continuation?18:0;explosion.mapIndex=0;
        explosion.mapX=explosion.mapY=0;explosion.cell=2;explosion.currentTick=100;
        CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&explosion,2));
        CHECK(f.world.timeline.count==2&&f.c14.eventIndex==0&&word(f.rawC14+6)==0);
        f.world.gameTick=101;oracle=f.world.masterRng;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        if(continuation) {
            (void)F0732_COMBAT_RngRandom_Compat(&oracle,2); /* Common F0220 poison draw. */
            CHECK(f.world.masterRng.seed==oracle.seed&&f.world.timeline.count==2);
            CHECK(f.world.timeline.events[0].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&
                f.world.timeline.events[0].fireAtTick==102&&f.world.timeline.events[0].aux2==15);
            CHECK(f.world.timeline.events[1].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&
                f.world.timeline.events[1].fireAtTick==104&&f.world.timeline.events[1].aux0==0);
            CHECK(f.c15.type==7&&f.c15.attack==15&&f.rawC15[3]==15);
            CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(f.world.timeline.events[c25Index].aux4,&c15Thing,&priority)&&
                priority==0&&owners(c15Thing)==1);
            beforeRuntime=f.world.projectiles.entries[0];
            c14Thing=(unsigned short)((beforeRuntime.cell<<14)|(THING_TYPE_PROJECTILE<<10));
            CHECK(owners(c14Thing)==1&&beforeRuntime.reserved3&&beforeRuntime.scheduledAtTick==104);
            fprintf(stderr,"actual native continuation: poison T101->T102 before off-party C49T104; rawIndex%u typedIndex%u expected1 RNG%08x\n",word(f.rawC14+6),f.c14.eventIndex,f.world.masterRng.seed);
            CHECK(f.c14.eventIndex==1&&word(f.rawC14+6)==1);
            CHECK(f.world.timeline.events[f.c14.eventIndex].mapIndex==beforeRuntime.mapIndex&&
                f.world.timeline.events[f.c14.eventIndex].mapX==beforeRuntime.mapX&&
                f.world.timeline.events[f.c14.eventIndex].mapY==beforeRuntime.mapY&&
                f.world.timeline.events[f.c14.eventIndex].cell==beforeRuntime.cell);
            puts("PASS actual native C25 continuation rebases the live off-party C14");return 0;
        }
        /* C100 birth at T100 is due105. The second actual off-party flight
         * at104 makes a real C49 due107; no future projectile is fabricated. */
        CHECK(f.world.timeline.count==2&&f.world.timeline.events[0].fireAtTick==104&&
            f.world.timeline.events[1].fireAtTick==105);
        f.world.gameTick=104;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        CHECK(f.world.timeline.count==2&&f.world.timeline.events[0].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&
            f.world.timeline.events[0].fireAtTick==105&&f.world.timeline.events[1].fireAtTick==107);
        CHECK(f.c14.eventIndex==1&&word(f.rawC14+6)==1);
        beforeExplosion=f.world.explosions.entries[f.world.timeline.events[0].aux0];
        memcpy(beforeRaw,f.rawC15,4);beforeRuntime=f.world.projectiles.entries[0];seed=f.world.masterRng.seed;
        f.world.timeline.events[1].aux0=1; /* Deliberately malformed affected owner. */
        beforeMove=f.world.timeline.events[1];
        f.world.gameTick=105;memset(&result,0,sizeof(result));
        CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
        CHECK(f.world.timeline.count==1&&!memcmp(&beforeMove,&f.world.timeline.events[0],sizeof(beforeMove)));
        CHECK(f.c14.eventIndex==0&&word(f.rawC14+6)==0); /* Only the legitimate pop rebase. */
        CHECK(f.world.masterRng.seed==seed&&!memcmp(f.rawC15,beforeRaw,4)&&f.c15.type==100);
        CHECK(!memcmp(&beforeRuntime,&f.world.projectiles.entries[0],sizeof(beforeRuntime)));
        CHECK(!memcmp(&beforeExplosion,&f.world.explosions.entries[beforeExplosion.slotIndex],sizeof(beforeExplosion))&&result.emissionCount==0);
        puts("PASS malformed continuation owner rejects before Type/Attack/RNG/sound; only popped timer consumed");return 0;
    }
    f.world.gameTick=101;memset(&result,0,sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context));
    CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].kind==TIMELINE_EVENT_PROJECTILE_MOVE);
    if(equal)for(int tick=0;tick<2;++tick) {
        memset(&result,0,sizeof(result));
        CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
            &f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    }
    CHECK(f.world.gameTick==(equal?103u:101u));
    beforeMove=f.world.timeline.events[0];beforeRuntime=f.world.projectiles.entries[0];
    CHECK(beforeMove.fireAtTick==104&&beforeRuntime.reserved3&&beforeRuntime.scheduledAtTick==104);
    CHECK(beforeRuntime.mapIndex==1&&beforeMove.mapIndex==1&&beforeMove.aux0==0);
    CHECK(beforeMove.mapX==beforeRuntime.mapX&&beforeMove.mapY==beforeRuntime.mapY&&beforeMove.cell==beforeRuntime.cell);
    CHECK(f.c14.eventIndex==0&&word(f.rawC14+6)==0&&f.c14.slot==0xff83);
    c14Thing=(unsigned short)((beforeRuntime.cell<<14)|(THING_TYPE_PROJECTILE<<10));
    CHECK(owners(c14Thing)==1&&f.c14.next==word(f.rawC14));
    beforeTyped=f.c14;memcpy(beforeRaw,f.rawC14,8);seed=f.world.masterRng.seed;
    (void)snapshot_diagnostic("beforeC25");
    explosion.explosionType=(late||unaffected)?C100_EXPLOSION_REBIRTH_STEP1:badFire?C000_EXPLOSION_FIREBALL:C003_EXPLOSION_HARM_NON_MATERIAL;
    explosion.attack=(late||unaffected)?0:badFire?200:18;
    explosion.mapIndex=0;explosion.mapX=0;explosion.mapY=0;explosion.cell=2;explosion.currentTick=(int)f.world.gameTick;
    if(sentinelQueued||sentinelMixed) {
        f.c14.eventIndex=0xffff;f.rawC14[6]=f.rawC14[7]=0xff;
        if(sentinelMixed)f.c14.next=THING_NONE; /* raw Next stays allocated END. */
    }
    if(badRaw||unaffected)f.rawC14[4]^=1;
    if(badIndex)f.rawC14[6]=1;
    if(badOwner)f.world.timeline.events[0].aux0=1;
    if(full) {
        struct TimelineEvent_Compat filler;
        memset(&filler,0,sizeof(filler));filler.kind=TIMELINE_EVENT_PLAY_SOUND;filler.fireAtTick=900;
        while(f.world.timeline.count<TIMELINE_QUEUE_CAPACITY)
            CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&filler));
    }
    if(badRaw||badIndex||badOwner||full||sentinelQueued||sentinelMixed) {
        memcpy(beforeWhole,&f,sizeof(f));
        CHECK(!F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&explosion,2));
        CHECK(!memcmp(beforeWhole,&f,sizeof(f)));
        puts("PASS rejected native birth preserves exact C14/C15/runtime/queue/SFT/columns/RNG");return 0;
    }
    memcpy(beforeRaw,f.rawC14,8);
    CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&explosion,2));
    CHECK(f.world.gameTick==(equal?103u:101u)&&f.world.masterRng.seed==seed&&f.world.timeline.count==2);
    CHECK(f.world.timeline.events[c25Index].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&f.world.timeline.events[c25Index].fireAtTick==(equal?104u:(late||unaffected)?106u:102u));
    CHECK(!memcmp(&beforeMove,&f.world.timeline.events[expectedIndex],sizeof(beforeMove)));
    CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(f.world.timeline.events[c25Index].aux4,&c15Thing,&priority)&&priority==0);
    CHECK(c15Thing==((2u<<14)|(THING_TYPE_EXPLOSION<<10))&&owners(c15Thing)==1);
    CHECK(f.c15.next==THING_ENDOFLIST&&word(f.rawC15)==THING_ENDOFLIST&&f.c15.type==explosion.explosionType&&f.c15.attack==explosion.attack);
    CHECK(owners(c14Thing)==1&&!memcmp(&beforeRuntime,&f.world.projectiles.entries[0],sizeof(beforeRuntime)));
    CHECK(!memcmp(beforeRaw,f.rawC14,6));beforeTyped.eventIndex=f.c14.eventIndex;
    CHECK(!memcmp(&beforeTyped,&f.c14,sizeof(beforeTyped)));
    (void)snapshot_diagnostic("afterC25");
    fprintf(stderr,"actual native off-party C14: launchT100 -> C49T101 -> C49T104; native insertion control: rawIndex%u typedIndex%u expectedIndex%d RNG%08x C14owners%d C15owners%d\n",word(f.rawC14+6),f.c14.eventIndex,expectedIndex,seed,owners(c14Thing),owners(c15Thing));
    CHECK(f.c14.eventIndex==expectedIndex&&word(f.rawC14+6)==expectedIndex);
    CHECK(!memcmp(&beforeMove,&f.world.timeline.events[f.c14.eventIndex],sizeof(beforeMove)));
    puts("PASS actual native C25 insertion rebases the live off-party C14 EventIndex");
    return 0;
}
