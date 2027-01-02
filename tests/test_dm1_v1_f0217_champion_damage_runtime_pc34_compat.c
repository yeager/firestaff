/* Native raw-owner F0217 regression; synthetic dungeon, not original-media
 * parity. PROJEXPL.C:283-347 F0216 precedes F0321/candidate admission at
 * :509-558. CHAMPION.C:1264-1368/1842-1914 owns shield/body RNG and pending
 * wounds; projectile poison is RAW (F0217:557-558), never F0230 vitality. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "dm1_v1_dungeon_weapon_info_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include <stdio.h>
#include <string.h>

static int expect(int value,const char* label)
{
    if(!value) fprintf(stderr,"FAIL: %s\n",label);
    return value;
}
static void word(unsigned char* p,unsigned int n) { p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8); }
static int bounded(int low,int value,int high) { return value<low?low:value>high?high:value; }

typedef struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonProjectile_Compat projectile;
    struct DungeonWeapon_Compat weapon;
    struct DungeonArmour_Compat armour[4];
    struct DungeonExplosion_Compat explosion;
    unsigned char squares[2],rawProjectile[8],rawWeapon[4],rawArmour[16],rawExplosion[4];
    unsigned short heads[2],columns[2];
} Fixture;

static int setup(Fixture* f,int poison)
{
    static const int armourTypes[4]={52,52,26,16}; /* two Darc shields, Helmet, Leather Jerkin */
    struct ProjectileInstance_Compat* p;
    struct TimelineEvent_Compat ev;
    unsigned short slot=poison?0xff86:(THING_TYPE_WEAPON<<10);
    memset(f,0,sizeof(*f));
    if(!F0881_WORLD_InitDefault_Compat(&f->world,2)) return 0;
    f->dungeon.loaded=f->dungeon.tilesLoaded=1; f->dungeon.header.mapCount=1;
    f->dungeon.maps=&f->map; f->dungeon.tiles=&f->tiles;
    f->dungeon.dungeonColumnCount=2; f->dungeon.columnsCumulativeSquareFirstThingCount=f->columns;
    f->map.width=2; f->map.height=1;
    f->tiles.squareData=f->squares; f->tiles.squareCount=2;
    f->squares[0]=0x30; f->squares[1]=0x20;
    f->columns[0]=0; f->columns[1]=1;
    f->heads[0]=(1<<14)|(THING_TYPE_PROJECTILE<<10); f->heads[1]=THING_NONE;
    f->things.loaded=1; f->things.squareFirstThings=f->heads; f->things.squareFirstThingCount=2;
    f->things.projectiles=&f->projectile; f->things.projectileCount=f->things.thingCounts[THING_TYPE_PROJECTILE]=1;
    f->things.rawThingData[THING_TYPE_PROJECTILE]=f->rawProjectile;
    f->projectile.next=THING_ENDOFLIST; f->projectile.slot=slot;
    f->projectile.kineticEnergy=poison?128:255; f->projectile.attack=poison?200:255;
    f->projectile.eventIndex=0;
    word(f->rawProjectile,THING_ENDOFLIST); word(f->rawProjectile+2,slot);
    f->rawProjectile[4]=f->projectile.kineticEnergy; f->rawProjectile[5]=f->projectile.attack;
    f->things.weapons=&f->weapon; f->things.weaponCount=f->things.thingCounts[THING_TYPE_WEAPON]=1;
    f->things.rawThingData[THING_TYPE_WEAPON]=f->rawWeapon;
    f->weapon.next=poison?THING_NONE:THING_ENDOFLIST; f->weapon.type=30; /* native Rock */
    word(f->rawWeapon,f->weapon.next); word(f->rawWeapon+2,30);
    f->things.armours=f->armour; f->things.armourCount=f->things.thingCounts[THING_TYPE_ARMOUR]=4;
    f->things.rawThingData[THING_TYPE_ARMOUR]=f->rawArmour;
    for(int i=0;i<4;++i) {
        f->armour[i].next=THING_ENDOFLIST; f->armour[i].type=(unsigned char)armourTypes[i];
        word(f->rawArmour+i*4,THING_ENDOFLIST); word(f->rawArmour+i*4+2,armourTypes[i]);
    }
    f->things.explosions=&f->explosion; f->things.explosionCount=f->things.thingCounts[THING_TYPE_EXPLOSION]=1;
    f->things.rawThingData[THING_TYPE_EXPLOSION]=f->rawExplosion;
    f->explosion.next=THING_NONE; word(f->rawExplosion,THING_NONE);
    for(int type=0;type<DUNGEON_THING_TYPE_COUNT;++type)
        f->dungeon.header.thingCounts[type]=(unsigned short)f->things.thingCounts[type];
    f->world.dungeon=&f->dungeon; f->world.things=&f->things; f->world.ownsDungeon=0;
    f->world.gameTick=f->world.timeline.nowTick=100;
    f->world.partyMapIndex=f->world.party.mapIndex=0; f->world.newPartyMapIndex=-1;
    f->world.party.mapX=f->world.party.mapY=0;
    f->world.party.championCount=2; f->world.party.activeChampionIndex=0;
    for(int c=0;c<2;++c) {
        struct ChampionState_Compat* hero=&f->world.party.champions[c];
        hero->present=1; hero->cell=(unsigned char)c;
        hero->hp.current=hero->hp.maximum=500;
        hero->stamina.current=hero->stamina.maximum=500;
        for(int i=0;i<CHAMPION_SLOT_COUNT;++i) hero->inventory[i]=THING_NONE;
        for(int i=0;i<CHAMPION_ATTR_COUNT;++i) hero->attributes[i]=50;
    }
    {
        struct ChampionState_Compat* hero=&f->world.party.champions[1];
        hero->attributes[CHAMPION_ATTR_STRENGTH]=250;
        hero->load=100; hero->wounds=0x0006; /* native action hand and head */
        hero->actionDefense=3;
        hero->inventory[CHAMPION_SLOT_HAND_LEFT]=THING_TYPE_ARMOUR<<10;
        hero->inventory[CHAMPION_SLOT_ACTION_HAND]=(THING_TYPE_ARMOUR<<10)|1;
        hero->inventory[CHAMPION_SLOT_HEAD]=(THING_TYPE_ARMOUR<<10)|2;
        hero->inventory[CHAMPION_SLOT_TORSO]=(THING_TYPE_ARMOUR<<10)|3;
    }
    f->world.magic.partyShieldDefense=7;
    f->world.lifecycle.champions[1].shieldDefense=5;
    f->world.projectiles.count=1; p=&f->world.projectiles.entries[0];
    p->slotIndex=0; p->reserved3=1; p->reserved1=slot; p->cell=1;
    p->direction=1; p->projectileCategory=poison?PROJECTILE_CATEGORY_MAGICAL:PROJECTILE_CATEGORY_KINETIC;
    p->projectileSubtype=poison?PROJECTILE_SUBTYPE_POISON_BOLT:30;
    p->kineticEnergy=f->projectile.kineticEnergy; p->attack=f->projectile.attack;
    p->poisonAttack=poison?128:0; p->attackTypeCode=poison?COMBAT_ATTACK_MAGIC:COMBAT_ATTACK_BLUNT;
    p->stepEnergy=4; p->scheduledAtTick=100;
    memset(&ev,0,sizeof(ev)); ev.kind=TIMELINE_EVENT_PROJECTILE_MOVE; ev.fireAtTick=100;
    ev.cell=1; ev.aux0=0; ev.aux2=DM1_EVENT_MOVE_PROJECTILE;
    return F0721_TIMELINE_Schedule_Compat(&f->world.timeline,&ev);
}

/* Independent transcription of F0312/F0313 for this full-stamina,
 * no-footwear fixture. STR+RANDOM16 stays in an int, never the source byte. */
static int shield_strength(const Fixture* f,int hand,int weight,struct RngState_Compat* rng,int* overflow)
{
    const struct ChampionState_Compat* hero=&f->world.party.champions[1];
    int strength=250+F0732_COMBAT_RngRandom_Compat(rng,16);
    int capacity=F0309_CHAMPION_GetMaximumLoadForSource_Compat(hero,-1,f->world.pc34F0306FirstOperandFirst);
    int threshold=capacity>>4;
    *overflow |= strength>255;
    if(weight<=threshold) strength+=weight-12;
    else {
        int limit=threshold+((threshold-12)>>1);
        if(weight<=limit) strength+=(weight-threshold)>>1;
        else strength-=(weight-limit)<<1;
    }
    /* Full stamina bypasses F0306's low-stamina branch. */
    if(hero->wounds&(1<<hand)) strength>>=1;
    return bounded(0,strength>>1,100);
}
static int slot_defense(const Fixture* f,int slot,int sharp,struct RngState_Compat* rng,int* overflow)
{
    static const int factors[6]={5,5,4,6,3,1};
    const struct ChampionState_Compat* hero=&f->world.party.champions[1];
    int value=0,body=0;
    for(int hand=0;hand<2;++hand) {
        DM1_ArmourInfoPc34 info; int defense;
        unsigned short thing=(unsigned short)((THING_TYPE_ARMOUR<<10)|hand);
        if(!dm1_v1_dungeon_get_armour_info_pc34(&f->things,thing,&info) ||
           !(info.attributes&0x80) ||
           !dm1_v1_dungeon_get_armour_defense_f0143_pc34(&f->things,thing,sharp,&defense)) return -1;
        value+=((shield_strength(f,hand,info.weight,rng,overflow)+defense)*factors[slot])>>5;
    }
    if(!dm1_v1_dungeon_get_armour_defense_f0143_pc34(&f->things,
        (unsigned short)((THING_TYPE_ARMOUR<<10)|(slot==2?2:3)),sharp,&body)) return -1;
    {
        int vitality=F0732_COMBAT_RngRandom_Compat(rng,(50>>3)+1);
        if(sharp) vitality>>=1;
        value+=vitality+3+5+7+body;
    }
    if(hero->wounds&(1<<slot)) value-=8+F0732_COMBAT_RngRandom_Compat(rng,4);
    return bounded(0,value>>1,100);
}
static int oracle(const Fixture* f,int poison,int candidate,struct RngState_Compat* rng,
    int* damage,int* wounds,int* poisonApplied,int* overflow)
{
    int attack,defense2,defense3,threshold;
    *damage=*wounds=*poisonApplied=*overflow=0;
    if(poison) attack=(128>>4)+1; /* native I34 F0216, not cached Attack200 */
    else {
        DM1_WeaponInfo weapon;
        if(!dm1_weapon_info_pc34(30,&weapon)) return 0;
        attack=((weapon.kineticEnergy+weapon.weight+255)>>4)+1;
        attack+=F0732_COMBAT_RngRandom_Compat(rng,(attack>>1)+1);
        attack+=F0732_COMBAT_RngRandom_Compat(rng,4);
        { int reduced=attack-(32-(255>>3)); attack=(attack>>1)>reduced?(attack>>1):reduced; }
    }
    /* F0216 precedes F0321's candidate guard: retain physical RNG above. */
    if(candidate) return 1;
    defense2=slot_defense(f,2,0,rng,overflow); defense3=slot_defense(f,3,0,rng,overflow);
    if(defense2<0 || defense3<0) return 0;
    if(poison) attack=(attack*(170-50))>>7; /* MAGIC F0307 then goto common vitality loop */
    else attack=(attack*(130-(defense2+defense3)/2))>>6;
    if(attack<=0) return 0;
    *damage=attack;
    threshold=((F0732_COMBAT_RngRandom_Compat(rng,128)+10)*(170-50))>>7;
    if(attack>threshold) do {
        *wounds|=(1<<F0732_COMBAT_RngRandom_Compat(rng,8))&0x000c;
        threshold<<=1;
    } while(attack>threshold && threshold);
    if(poison && F0732_COMBAT_RngRandom_Compat(rng,2)) {
        *poisonApplied=1; *damage+=128>>6; /* F0322 raw128, not vitality-adjusted120 */
    }
    return 1;
}

static int run_case(int poison,int candidate)
{
    static Fixture f;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    struct RngState_Compat expected;
    int damage,wounds,poisonApplied,overflow,c75=0,ok=1;
    if(!setup(&f,poison)) return expect(0,"bounded native C14 and unique raw inventory owners are established");
    expected=f.world.masterRng;
    if(!oracle(&f,poison,candidate,&expected,&damage,&wounds,&poisonApplied,&overflow)) return 0;
    memset(&context,0,sizeof(context)); context.leaderHandThing=THING_NONE;
    context.candidateChampionOrdinal=candidate?2:0;
    context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
    ok &= expect(f.world.masterRng.seed==expected.seed,"native F0216 precedes exact shield/body/wound/poison RNG");
    ok &= expect(f.world.party.champions[0].hp.current==500 &&
                 f.world.party.champions[1].hp.current==500 &&
                 !f.world.pendingChampionCombat[0].damageApplied &&
                 f.world.pendingChampionCombat[1].damageApplied==damage &&
                 f.world.pendingChampionCombat[1].woundMaskAdded==wounds,
                 "C14 actual cell remaps to champion1 and stages exact source damage without early HP mutation");
    if(!candidate) ok &= expect(overflow,"strong-STR shield draws cross byte255 without truncating the source temporary");
    ok &= expect(!f.world.projectiles.entries[0].reserved3 && f.projectile.next==THING_NONE &&
                 f.projectile.eventIndex==0xffff &&
                 f.rawProjectile[0]==0xff && f.rawProjectile[1]==0xff &&
                 f.rawProjectile[6]==0xff && f.rawProjectile[7]==0xff,
                 "positive and candidate impacts both retire their genuine raw C14/timeline owner");
    if(!poison) {
        unsigned short floor=F0511_DUNGEON_GetSquareFirstThing_Compat(
            &f.dungeon,&f.things,0,0,0);
        ok &= expect((floor&0x3fff)==(THING_TYPE_WEAPON<<10) && THING_GET_CELL(floor)==1 &&
                     f.weapon.next==THING_ENDOFLIST && f.rawWeapon[0]==0xfe &&
                     f.rawWeapon[1]==0xff && f.rawWeapon[2]==30,
                     "retired kinetic C14 leaves its one real carried Rock owner on the actual impact cell");
    }
    for(int i=0;i<f.world.timeline.count;++i) {
        const struct TimelineEvent_Compat* p=&f.world.timeline.events[i];
        if(p->kind==TIMELINE_EVENT_STATUS_TIMEOUT && p->aux0==DM1_EVENT_POISON_CHAMPION &&
           p->aux2==DM1_EVENT_POISON_CHAMPION && p->aux4==1 && p->aux1==127 &&
           p->fireAtTick==136 && p->mapIndex==0) ++c75;
        ok &= expect(p->kind!=TIMELINE_EVENT_PROJECTILE_MOVE,"retired C14 leaves no second C48/C49 hit owner");
    }
    ok &= expect(c75==poisonApplied && f.world.lifecycle.champions[1].poisonEventCount==poisonApplied,
                 "native projectile poison retains raw128 in C75 rather than applying vitality adjustment");
    if(poison && !candidate) ok &= expect(poisonApplied==1,"fixed source seed2 exercises the real raw projectile poison gate");
    F0889_ORCH_ApplyPendingDamage_Compat(&f.world,&result);
    ok &= expect(f.world.party.champions[0].hp.current==500 && f.world.party.champions[1].hp.current==500-damage,
                 "F0320 alone commits the struck champion's exact total");
    printf("native F0217 poison=%d candidate=%d expectedDamage=%d wounds=%x RNG=%08x actual=%08x C75=%d\n",
        poison,candidate,damage,wounds,expected.seed,f.world.masterRng.seed,c75);
    return ok;
}
/* PROJEXPL.C F0217: before PC 3.4 a Poison Bolt that hits a champion leaves no
 * cloud and makes the sound of a spell; PC 3.4 makes its explosion. */
static int poison_bolt_case(int early)
{
    static Fixture f;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    int clouds=0,spellSounds=0;
    if(!setup(&f,1)) return 0;
    memset(&context,0,sizeof(context)); context.leaderHandThing=THING_NONE;
    context.projectileSourceProfileBound=1;
    context.projectileSourceProfile=early?DM1_F0216_SOURCE_LEGACY:DM1_F0216_SOURCE_PC34;
    memset(&result,0,sizeof(result));
    (void)F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
    for(int i=0;i<EXPLOSION_LIST_CAPACITY;++i) clouds+=f.world.explosions.entries[i].reserved0!=0;
    for(int i=0;i<result.emissionCount;++i)
        spellSounds+=result.emissions[i].kind==EMIT_SOUND_REQUEST&&
                     result.emissions[i].payload[0]==16 /* the slot of the spell sound */;
    printf("poison bolt early=%d clouds=%d spell sounds=%d\n",early,clouds,spellSounds);
    /* F0216 returns 1 before PC 3.4, which this vitality turns to nothing. */
    return expect(early==!f.world.pendingChampionCombat[1].damageApplied&&
                  f.projectile.next==THING_NONE,"the bolt hits the champion with its edition's force")&
           expect(clouds==!early,"only PC 3.4 leaves a poison cloud")&
           expect(spellSounds==1,"both make the sound of a spell");
}
int main(void)
{
    int ok=run_case(0,0);
    ok &= poison_bolt_case(0);
    ok &= poison_bolt_case(1);
    ok &= run_case(0,1);
    ok &= run_case(1,0);
    ok &= run_case(1,1);
    return ok?0:1;
}
