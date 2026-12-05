/* Always-on synthetic native C14/profile gate. No original-media claim. */
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include <stdio.h>
#include <string.h>

static int failed;
#define CHECK(c,m) do { if(!(c)) { ++failed; fprintf(stderr,"FAIL: %s\n",m); } } while(0)
static void word(unsigned char* p,unsigned int n) { p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8); }
/* BASE.C F0027:1688-1695. Independent RNG oracle, not the tested helper. */
static int random_source(uint32_t* seed,int modulus)
{
    *seed=*seed*UINT32_C(0xbb40e62d)+11u;
    return (int)(((*seed>>8)&0xffffu)%(uint32_t)modulus);
}
typedef struct {
    struct DungeonThings_Compat things;
    struct DungeonProjectile_Compat projectile;
    struct DungeonWeapon_Compat weapon;
    struct DungeonJunk_Compat junk;
    unsigned char rawProjectile[8],rawWeapon[4],rawJunk[4];
} Fixture;
static void setup(Fixture* f,unsigned short slot,int ke,int attack)
{
    memset(f,0,sizeof(*f)); f->things.loaded=1;
    f->things.projectiles=&f->projectile; f->things.projectileCount=1;
    f->things.thingCounts[THING_TYPE_PROJECTILE]=1;
    f->things.rawThingData[THING_TYPE_PROJECTILE]=f->rawProjectile;
    f->projectile.next=THING_ENDOFLIST; f->projectile.eventIndex=9;
    f->projectile.slot=slot; f->projectile.kineticEnergy=(unsigned char)ke;
    f->projectile.attack=(unsigned char)attack;
    word(f->rawProjectile,THING_ENDOFLIST); word(f->rawProjectile+2,slot);
    f->rawProjectile[4]=(unsigned char)ke; f->rawProjectile[5]=(unsigned char)attack;
    word(f->rawProjectile+6,9);
    f->things.weapons=&f->weapon; f->things.weaponCount=f->things.thingCounts[THING_TYPE_WEAPON]=1;
    f->things.rawThingData[THING_TYPE_WEAPON]=f->rawWeapon;
    f->weapon.next=THING_ENDOFLIST; f->weapon.type=0;
    word(f->rawWeapon,THING_ENDOFLIST);
    f->things.junks=&f->junk; f->things.junkCount=f->things.thingCounts[THING_TYPE_JUNK]=1;
    f->things.rawThingData[THING_TYPE_JUNK]=f->rawJunk;
    f->junk.next=THING_ENDOFLIST; f->junk.type=8;
    word(f->rawJunk,THING_ENDOFLIST); word(f->rawJunk+2,8);
    /* C15 deliberately has NO raw or typed bank: encoded spell Things
     * must not be interpreted as allocated C15 table indices. */
}
static DM1_F0216ImpactReceiptPc34 oracle(Fixture* f,unsigned short slot,int gs,uint32_t* seed)
{
    DM1_F0216ImpactReceiptPc34 r={0,0,COMBAT_ATTACK_BLUNT};
    int a=0,ke=f->projectile.kineticEnergy;
    if(slot==0xff86) {
        r.impactAttack=gs?1:(ke>>4)+1; r.poisonAttack=ke;
        r.attackTypeCode=COMBAT_ATTACK_MAGIC; return r;
    }
    if(slot==0xff83 || slot==0xff84 || slot==0xff87) {
        r.attackTypeCode=COMBAT_ATTACK_MAGIC; return r;
    }
    if(slot==0xff81) {
        a=random_source(seed,16); r.poisonAttack=a+10; a+=random_source(seed,32);
    } else if(slot==0xff80 || slot==0xff82) {
        a=random_source(seed,16); a+=random_source(seed,16)+10;
        r.attackTypeCode=slot==0xff82?COMBAT_ATTACK_LIGHTNING:COMBAT_ATTACK_FIRE;
        if(slot==0xff82) a=gs?a*5:(a<<4)+ke;
    } else {
        int weight=0;
        CHECK(dm1_v1_dungeon_get_object_weight_f0140_pc34(&f->things,slot,&weight),"fixture source object has native weight");
        if(THING_GET_TYPE(slot)==THING_TYPE_WEAPON) {
            DM1_WeaponInfo weapon; CHECK(dm1_weapon_info_pc34(0,&weapon),"fixture weapon has native G0238 owner");
            a=weapon.kineticEnergy;
        } else a=random_source(seed,4);
        a+=gs?weight>>1:weight;
    }
    a=((a+ke)>>4)+1;
    a+=random_source(seed,(a>>1)+1); a+=random_source(seed,4);
    { int reduced=a-(32-(f->projectile.attack>>3)); a=(a>>1)>reduced?a>>1:reduced; }
    r.impactAttack=a; return r;
}
static void test_matrix(void)
{
    static const unsigned short slots[]={0x1400,0x2800,0xff80,0xff81,0xff82,0xff83,0xff84,0xff86,0xff87};
    static const int energies[]={0,73,255};
    static const uint32_t seeds[]={2,0x216,0x7fffffffu};
    for(int gs=0;gs<2;++gs) for(unsigned n=0;n<sizeof(slots)/sizeof(slots[0]);++n)
      for(unsigned e=0;e<3;++e) for(unsigned z=0;z<3;++z) {
        Fixture f; struct RngState_Compat rng={seeds[z]}; uint32_t expectedSeed=seeds[z];
        DM1_F0216ImpactReceiptPc34 expected,result,wrapper;
        setup(&f,slots[n],energies[e],200);
        expected=oracle(&f,slots[n],gs,&expectedSeed);
        CHECK(dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
            &f.things,&f.projectile,gs?DM1_F0216_SOURCE_IIGS:DM1_F0216_SOURCE_PC34,&rng,&result),
            "native C14 profile formula admits congruent raw source owner");
        CHECK(result.impactAttack==expected.impactAttack && result.poisonAttack==expected.poisonAttack &&
              result.attackTypeCode==expected.attackTypeCode && rng.seed==expectedSeed,
              "native effect/poison/type and exact source RNG match the independent profile oracle");
        if(!gs) {
            rng.seed=seeds[z];
            CHECK(dm1_v1_projectile_get_impact_attack_f0216_from_source_pc34(
                &f.things,&f.projectile,&rng,&wrapper) &&
                memcmp(&wrapper,&result,sizeof(wrapper))==0 && rng.seed==expectedSeed,
                "existing source wrapper selects PC34 without changing native receipt or RNG");
        }
      }
}
static void rejected(Fixture* f,const struct DungeonProjectile_Compat* p,DM1_F0216SourceProfilePc34 profile)
{
    struct RngState_Compat rng={0x216}; DM1_F0216ImpactReceiptPc34 r={77,88,99};
    CHECK(!dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
        &f->things,p,profile,&rng,&r) && rng.seed==0x216 &&
        !r.impactAttack && !r.poisonAttack && !r.attackTypeCode,
        "invalid native identity/type/profile rejects with cleared receipt and unchanged RNG");
}
static void test_rejections(void)
{
    Fixture f; struct DungeonProjectile_Compat detached;
    for(int byte=0;byte<8;++byte) { setup(&f,0xff80,73,200); f.rawProjectile[byte]^=1; rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34); }
    setup(&f,0xff80,73,200); detached=f.projectile; rejected(&f,&detached,DM1_F0216_SOURCE_PC34);
    setup(&f,0xff80,73,200); rejected(&f,&f.projectile,(DM1_F0216SourceProfilePc34)99);
    setup(&f,0xff85,73,200); rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34);
    setup(&f,0x3c00,73,200); rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34);
    setup(&f,0,73,200); rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34);
    setup(&f,THING_NONE,73,200); rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34);
    setup(&f,0x1400,73,200); word(f.rawWeapon,THING_NONE); rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34);
    setup(&f,0xff80,73,200); f.projectile.next=THING_NONE; word(f.rawProjectile,THING_NONE); rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34);
    setup(&f,0xff80,73,200); f.projectile.eventIndex=0xffff; word(f.rawProjectile+6,0xffff); rejected(&f,&f.projectile,DM1_F0216_SOURCE_PC34);
}
static void test_legacy_boundary(void)
{
    struct ProjectileInstance_Compat p; memset(&p,0,sizeof(p));
    p.attack=23; p.kineticEnergy=71;
    CHECK(F0216_PROJECTILE_GetImpactAttack(&p)==23,"legacy cache fallback keeps Attack priority");
    p.attack=0; CHECK(F0216_PROJECTILE_GetImpactAttack(&p)==71,"legacy cache fallback keeps zero-Attack KE fallback");
    p.attack=-1; CHECK(F0216_PROJECTILE_GetImpactAttack(&p)==-1,"legacy negative Attack rejects");
    p.attack=0; p.kineticEnergy=-1; CHECK(F0216_PROJECTILE_GetImpactAttack(&p)==-1,"legacy negative KE rejects");
    CHECK(F0216_PROJECTILE_GetImpactAttack(NULL)==-1,"legacy null rejects");
    CHECK(strstr(dm1_v1_projectile_get_impact_attack_f0216_source_pc34(),"legacy cached fallback")!=NULL,
          "source evidence explicitly distinguishes the legacy approximation");
}
static void test_graphics_profiles(void)
{
    static const struct { const char* md5; DM1_F0216SourceProfilePc34 profile; } known[] = {
        {"c10c512f63461ebe79b5ac365115b61b", DM1_F0216_SOURCE_LEGACY}, /* fmtowns-en */
        {"edf47d7da5de8184604d6d80477ef01f", DM1_F0216_SOURCE_LEGACY}, /* fmtowns-ja */
        {"fa6b1aa29e191418713bf2cda93d962e", DM1_F0216_SOURCE_PC34}, /* pc34-en */
        {"f934d97e43e1ba6e5159839acbcd0611", DM1_F0216_SOURCE_PC34}, /* pc34-multi */
        {"b3cfd84e44cdf07ce2eeba47e87f772b", DM1_F0216_SOURCE_LEGACY}, /* st10a-en */
        {"7eee396993745e8af212f44d75ff6c1a", DM1_F0216_SOURCE_LEGACY}, /* st10b-en */
        {"5095a13692702235d2e74f6b2b1367a9", DM1_F0216_SOURCE_LEGACY}, /* st11-en */
        {"9ce2eaf7a9e78620e3f17594437caffa", DM1_F0216_SOURCE_LEGACY}, /* st12-en */
        {"2bdc5f431f84c0ece738f54dbd787c3b", DM1_F0216_SOURCE_LEGACY}, /* st12-de */
        {"0d7af44dd14f383464288abdcec76afc", DM1_F0216_SOURCE_LEGACY}, /* st13-fr */
        {"6a2f135b53c2220f0251fa103e2a6e7e", DM1_F0216_SOURCE_LEGACY}, /* amiga20-en */
        {"dd373954b3fb127db7387946131ea322", DM1_F0216_SOURCE_LEGACY}, /* amiga20-fr */
        {"0679e39da9dcc2e855cb33c6c64ddcb5", DM1_F0216_SOURCE_LEGACY}, /* amiga20-de */
        {"b35931b55db649a1bd2d415b61b29801", DM1_F0216_SOURCE_LEGACY}, /* amiga21-en */
        {"7f9458e4a3972d06e649a6fa85a7f34b", DM1_F0216_SOURCE_PC34}, /* amiga36-multi */
        {"491ca939f9abb33ceeb26619b841fe91", DM1_F0216_SOURCE_LEGACY}, /* amiga-demo-en */
        {"1045a36952e64eb2bc7b4c7b2965b112", DM1_F0216_SOURCE_LEGACY}, /* iigs20-en */
    };
    CHECK(DM1_F0216_SOURCE_IIGS == DM1_F0216_SOURCE_LEGACY,
          "IIGS source compatibility name retains the legacy numeric policy");
    for (unsigned int i = 0; i < sizeof(known) / sizeof(known[0]); ++i) {
        DM1_F0216SourceProfilePc34 result = (DM1_F0216SourceProfilePc34)99;
        CHECK(dm1_v1_projectile_source_profile_from_graphics_md5_pc34(known[i].md5, &result) &&
              result == known[i].profile, "every admitted DM1 graphics identity selects its exact source policy");
    }
    {
        DM1_F0216SourceProfilePc34 result = (DM1_F0216SourceProfilePc34)99;
        CHECK(!dm1_v1_projectile_source_profile_from_graphics_md5_pc34(NULL, &result) && result == 99,
              "null identity rejects without changing profile");
        CHECK(!dm1_v1_projectile_source_profile_from_graphics_md5_pc34("", &result) && result == 99,
              "empty identity rejects without guessing edition");
        CHECK(!dm1_v1_projectile_source_profile_from_graphics_md5_pc34("00000000000000000000000000000000", &result) && result == 99,
              "unknown identity rejects without changing profile");
        CHECK(!dm1_v1_projectile_source_profile_from_graphics_md5_pc34("405b757038eea3c263e60f240854d6de", &result) && result == 99,
              "CSB FM Towns identity does not enter the DM1 source policy table");
        CHECK(!dm1_v1_projectile_source_profile_from_graphics_md5_pc34(known[0].md5, NULL),
              "null output rejects");
    }
}
int main(void)
{
    test_graphics_profiles(); test_matrix(); test_rejections(); test_legacy_boundary();
    printf("native F0216 profile matrix failures=%d\n",failed);
    return failed?1:0;
}
