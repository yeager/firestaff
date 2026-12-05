/* Explicit synthetic API CONTRACT tests, not loaded-native-world proof.
 * PROJEXPL.C F0219:675-762 and F0217:490-506 lock phase, energy and RNG.
 * The recording callback supplies authenticated-impact-shaped values only;
 * native raw C14/profile authentication belongs to separate M10 fixtures. */
#include "memory_projectile_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(c,label) do {if(!(c)){fprintf(stderr,"FAIL F0219 contract: %s line%d\n",label,__LINE__);return 0;}}while(0)
typedef struct {
 int calls,target,attack,draw;
 struct ProjectileInstance_Compat projected;
 uint32_t before,after;
} Recorder;
static int record(void* opaque,const struct ProjectileInstance_Compat* p,
                  int target,struct RngState_Compat* rng,DM1ProjectileImpactReceipt_Compat* out)
{
 Recorder* c=opaque;c->calls++;c->target=target;c->projected=*p;c->before=rng->seed;
 memset(out,0,sizeof(*out));
 if(target==PROJECTILE_RESULT_HIT_CHAMPION||target==PROJECTILE_RESULT_HIT_CREATURE||target==PROJECTILE_RESULT_HIT_DOOR) {
  c->draw=F0732_COMBAT_RngRandom_Compat(rng,8);
  out->impactAttack=c->attack;out->attackTypeCode=COMBAT_ATTACK_BLUNT;out->poisonAttack=0;
 }
 c->after=rng->seed;return 1;
}
static void setup(struct ProjectileInstance_Compat* p,struct CellContentDigest_Compat* d,Recorder* c)
{
 memset(p,0,sizeof(*p));memset(d,0,sizeof(*d));memset(c,0,sizeof(*c));
 p->slotIndex=0;p->reserved3=1;p->projectileCategory=PROJECTILE_CATEGORY_KINETIC;
 p->projectileSubtype=PROJECTILE_SUBTYPE_KINETIC_ARROW;p->direction=1;p->cell=1;
 p->kineticEnergy=80;p->attack=50;p->stepEnergy=5;p->reserved1=THING_TYPE_WEAPON<<10;
 p->ownerIndex=48; /* negative control: this ordinal is not native C48 */
 p->attackTypeCode=COMBAT_ATTACK_FIRE;p->poisonAttack=99; /* stale cache must not win */
 d->sourceSquareType=d->destSquareType=PROJECTILE_ELEMENT_CORRIDOR;
 d->destMapX=1;d->destTeleporterNewDirection=PROJECTILE_TELEPORTER_ROTATION_NONE;
 c->attack=17;
}
static int step(const struct ProjectileInstance_Compat* p,const struct CellContentDigest_Compat* d,
                uint32_t tick,int partyMap,struct RngState_Compat* rng,
                struct ProjectileInstance_Compat* next,struct ProjectileTickResult_Compat* r,Recorder* c)
{
 int ok=F0219_PROJECTILE_ProcessEvents48To49ForSource_Compat(p,d,tick,partyMap,1,rng,next,r,record,c);
 if(ok&&!r->despawn&&r->resultKind==PROJECTILE_RESULT_FLEW) {
  CHECK(r->outNextTick.aux0==next->slotIndex && r->outNextTick.aux1==
        ((THING_TYPE_PROJECTILE<<10)|next->slotIndex|((next->cell&3)<<14)),"native C49 carries the actual C14 Thing/cell");
  CHECK(r->outNextTick.aux2==49&&r->outNextTick.aux2!=p->ownerIndex&&
        r->outNextTick.aux4==0&&r->outNextTick.aux3==next->projectileSubtype,"native C49 discriminator is not ownerIndex48; priority0/subtype mirror preserved");
 }
 return ok;
}
static int champion_phase(int grace)
{
 struct ProjectileInstance_Compat p,next;struct CellContentDigest_Compat d;
 struct ProjectileTickResult_Compat r;struct RngState_Compat rng={1},expected;Recorder c;
 setup(&p,&d,&c);p.firstMoveGraceFlag=grace;d.destHasChampion=1;d.destChampionCellMask=1;
 CHECK(step(&p,&d,100,0,&rng,&next,&r,&c),"crossing accepted");
 CHECK(!c.calls&&rng.seed==1&&!r.despawn&&!r.emittedCombatAction&&r.resultKind==PROJECTILE_RESULT_FLEW,"destination champion waits for next C49 without draws");
 CHECK(next.mapX==1&&next.cell==0&&next.firstMoveGraceFlag==0&&next.kineticEnergy==(grace?80:75)&&next.attack==(grace?50:45),"crossing phase energy and cell");
 CHECK(r.outNextTick.fireAtTick==101,"party-map C49 next deadline");
 p=next;d.sourceMapX=d.destMapX=1;expected=rng;(void)F0732_COMBAT_RngRandom_Compat(&expected,8);
 CHECK(step(&p,&d,101,0,&rng,&next,&r,&c),"next current-square hit accepted");
 CHECK(c.calls==1&&c.target==PROJECTILE_RESULT_HIT_CHAMPION&&c.before==1&&c.after==expected.seed&&rng.seed==expected.seed,"exact one impact callback draw at next C49");
 CHECK(c.projected.mapX==1&&c.projected.cell==0&&c.projected.kineticEnergy==p.kineticEnergy&&c.projected.attack==p.attack,"current impact precedes next energy decay");
 CHECK(r.despawn&&r.emittedCombatAction&&r.outAction.rawAttackValue==17&&r.outAction.attackTypeCode==COMBAT_ATTACK_BLUNT&&r.outAction.allowedWounds==0x0c,"native receipt replaces stale impact/type and uses native wound slots");
 /* Zero is authoritative: a valid zero F0216 receipt is not kinetic energy. */
 c.calls=0;c.attack=0;
 CHECK(step(&p,&d,101,0,&rng,&next,&r,&c)&&r.outAction.rawAttackValue==0,"zero impact has no KE/cache fallback");
 return 1;
}
static int door_phase(int key,int allowed,int keysFix)
{
 struct ProjectileInstance_Compat p,next;struct CellContentDigest_Compat d;
 struct ProjectileTickResult_Compat r;struct RngState_Compat rng={1},expected;Recorder c;
 setup(&p,&d,&c);p.attack=250;p.reserved2=allowed?PROJECTILE_ASSOCIATED_ALLOWED_SLOTS_POUCH_PASS_THROUGH_DOORS:0;
 if(key){p.reserved1=THING_TYPE_JUNK<<10;p.reserved0=PROJECTILE_ASSOCIATED_ICON_IRON_KEY;}
 d.destSquareType=PROJECTILE_ELEMENT_DOOR;d.destDoorState=PROJECTILE_DOOR_STATE_CLOSED_FULL;d.destDoorAllowsProjectilePassThrough=1;
 CHECK(F0219_PROJECTILE_ProcessEvents48To49ForSource_Compat(&p,&d,100,0,keysFix,&rng,&next,&r,record,&c),"door crossing accepted");
 CHECK(r.resultKind==PROJECTILE_RESULT_FLEW&&!c.calls&&rng.seed==1&&next.mapX==1&&next.cell==0,"crossing door neither tests passage nor hits");
 CHECK(r.outNextTick.aux1==(THING_TYPE_PROJECTILE<<10)&&r.outNextTick.aux2==49&&
       r.outNextTick.aux2!=p.ownerIndex&&r.outNextTick.aux4==0&&r.outNextTick.aux3==p.projectileSubtype,"door crossing publishes authentic native C49 metadata");
 p=next;d.sourceMapX=d.destMapX=1;d.sourceSquareType=PROJECTILE_ELEMENT_DOOR;
 expected=rng;(void)F0732_COMBAT_RngRandom_Compat(&expected,128);uint32_t afterPass=expected.seed;
 int impacts=(key&&keysFix)||!allowed;
 if(impacts){(void)F0732_COMBAT_RngRandom_Compat(&expected,8);}
 uint32_t afterCallback=expected.seed;
 if(impacts)(void)F0732_COMBAT_RngRandom_Compat(&expected,18);
 CHECK(F0219_PROJECTILE_ProcessEvents48To49ForSource_Compat(&p,&d,101,0,keysFix,&rng,&next,&r,record,&c),"intra-door native encounter accepted");
 CHECK(rng.seed==expected.seed,"single passage draw precedes callback and door attack draw");
 if(impacts){
  CHECK(c.calls==1&&c.target==PROJECTILE_RESULT_HIT_DOOR&&c.before==afterPass&&c.after==afterCallback,"heavy/key filter consumes RANDOM128 before callback");
  CHECK(c.projected.cell==1&&c.projected.mapX==1&&c.projected.kineticEnergy==70&&c.projected.attack==240,"intra-door projection has new cell and decayed energy");
  CHECK(r.despawn&&r.emittedDoorDestructionEvent&&r.outNextTick.fireAtTick==102,"one native door impact queues its real followup");
 }else CHECK(!c.calls&&!r.despawn&&r.resultKind==PROJECTILE_RESULT_FLEW&&r.outNextTick.fireAtTick==102&&next.cell==1,"one successful passage resumes native scheduling without callback/F0216");
 return 1;
}
static int wall_phase(int grace)
{
 struct ProjectileInstance_Compat p,next;struct CellContentDigest_Compat d;
 struct ProjectileTickResult_Compat r;struct RngState_Compat rng={19};Recorder c;
 setup(&p,&d,&c);p.firstMoveGraceFlag=grace;d.destSquareType=PROJECTILE_ELEMENT_WALL;
 CHECK(step(&p,&d,100,0,&rng,&next,&r,&c),"solid wall encounter");
 CHECK(c.calls==1&&c.target==PROJECTILE_RESULT_HIT_WALL&&c.before==19&&c.after==19&&rng.seed==19,"wall projection callback draws no F0216 RNG");
 CHECK(c.projected.mapX==0&&c.projected.cell==1&&c.projected.kineticEnergy==(grace?80:75)&&c.projected.attack==(grace?50:45),"wall uses source square/preflip cell and correct C48/C49 energy");
 CHECK(r.despawn&&r.resultKind==PROJECTILE_RESULT_HIT_WALL&&next.mapX==0&&next.cell==1,"blocked projectile never enters wall");return 1;
}
static int scheduling_and_legacy(void)
{
 struct ProjectileInstance_Compat p,next;struct CellContentDigest_Compat d;
 struct ProjectileTickResult_Compat r;struct RngState_Compat rng={1};Recorder c;
 setup(&p,&d,&c);
 CHECK(!F0811_PROJECTILE_AdvanceForSource_Compat(&p,&d,100,0,1,&rng,&next,&r,NULL,&c),"native advance requires explicit callback");
 CHECK(!F0820_PROJECTILE_ResolveCollisionForSource_Compat(&p,&d,PROJECTILE_RESULT_HIT_WALL,100,1,&rng,&r,NULL,&c),"native collision requires explicit callback");
 d.destMapIndex=2;d.destMapX=7;d.destTeleporterNewDirection=PROJECTILE_TELEPORTER_DIRECTION_CELL(2,3);
 CHECK(step(&p,&d,100,2,&rng,&next,&r,&c)&&next.mapIndex==2&&next.cell==3&&next.direction==2&&r.outNextTick.fireAtTick==101,"TP onto actual party map schedules +1");
 CHECK(step(&p,&d,100,0,&rng,&next,&r,&c)&&r.outNextTick.fireAtTick==103,"TP onto off-party map schedules +3");
 setup(&p,&d,&c);d.sourceHasOtherProjectile=d.destHasOtherProjectile=1;d.sourceHasFluxcage=d.destHasFluxcage=1;
 CHECK(step(&p,&d,100,0,&rng,&next,&r,&c)&&!c.calls&&!r.despawn&&next.mapX==1,"native ignores invented source/destination peer and fluxcage collisions");
 CHECK(F0811_PROJECTILE_Advance_Compat(&p,&d,100,&rng,&next,&r)&&r.resultKind==PROJECTILE_RESULT_HIT_OTHER_PROJECTILE,"legacy API retains its old current-peer collision policy");
 setup(&p,&d,&c);d.destHasChampion=1;d.destChampionCellMask=1;
 CHECK(F0811_PROJECTILE_Advance_Compat(&p,&d,100,&rng,&next,&r)&&r.resultKind==PROJECTILE_RESULT_HIT_CHAMPION,"legacy API retains immediate destination champion policy");
 return 1;
}
int main(void)
{
 int ok=1;ok&=champion_phase(1);ok&=champion_phase(0);
 ok&=door_phase(0,0,1);ok&=door_phase(1,1,1);ok&=door_phase(0,1,1);
 /* MEDIA722 is the late key correction, not an all-media rule. A key
  * in an earlier profile can pass after its one successful RANDOM128. */
 ok&=door_phase(1,1,0);
 ok&=wall_phase(0);ok&=wall_phase(1);ok&=scheduling_and_legacy();
 if(ok) puts("PASS F0219 synthetic source phase/receipt/RNG contract; legacy controls preserved");
 return !ok;
}
