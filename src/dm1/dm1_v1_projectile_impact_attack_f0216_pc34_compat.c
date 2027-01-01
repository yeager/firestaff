#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include "dm1_v1_combat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"

#include <string.h>

/* PROJEXPL.C:299-337 compile-time policy, selected only by an exact
 * admitted DM1 graphics fingerprint (asset_status_m12.c g_dm1Versions).
 * IIGS 2.0/2.1 share one fingerprint and one legacy policy. */
int dm1_v1_projectile_source_profile_from_graphics_md5_pc34(
    const char* graphicsMd5, DM1_F0216SourceProfilePc34* outProfile)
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
    if (!graphicsMd5 || !outProfile) return 0;
    for (unsigned int i = 0; i < sizeof(known) / sizeof(known[0]); ++i) {
        if (strcmp(graphicsMd5, known[i].md5) == 0) {
            *outProfile = known[i].profile;
            return 1;
        }
    }
    return 0;
}

int F0216_PROJECTILE_GetImpactAttack(
    const struct ProjectileInstance_Compat* projectile) {
    if (!projectile) return -1;
    if (projectile->attack < 0 || projectile->kineticEnergy < 0) return -1;

    return projectile->attack != 0
               ? projectile->attack
               : projectile->kineticEnergy;
}

int dm1_v1_projectile_get_impact_attack_f0216_pc34(
    const struct ProjectileInstance_Compat* projectile) {
    return F0216_PROJECTILE_GetImpactAttack(projectile);
}

int dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
    const struct DungeonThings_Compat* things,
    const struct DungeonProjectile_Compat* sourceProjectile,
    DM1_F0216SourceProfilePc34 profile,
    struct RngState_Compat* rng,
    DM1_F0216ImpactReceiptPc34* outReceipt)
{
    unsigned short slot;
    const unsigned char* raw;
    int type, weight = 0, attack = 0, projectileIndex = -1;
    int poison = 0, attackType = COMBAT_ATTACK_BLUNT;
    if (!outReceipt) return 0;
    memset(outReceipt, 0, sizeof(*outReceipt));
    if ((profile != DM1_F0216_SOURCE_PC34 && profile != DM1_F0216_SOURCE_LEGACY &&
         profile != DM1_F0216_SOURCE_THERON) ||
        !things || !things->loaded || !things->projectiles || !sourceProjectile ||
        !rng || !things->rawThingData[THING_TYPE_PROJECTILE] ||
        things->projectileCount < 0 ||
        things->thingCounts[THING_TYPE_PROJECTILE] < things->projectileCount) return 0;
    for (int i = 0; i < things->projectileCount; ++i)
        if (sourceProjectile == &things->projectiles[i]) { projectileIndex = i; break; }
    if (projectileIndex < 0) return 0;
    raw = things->rawThingData[THING_TYPE_PROJECTILE] + projectileIndex * 8;
    if ((unsigned short)(raw[0] | ((unsigned short)raw[1] << 8)) != sourceProjectile->next ||
        sourceProjectile->next == THING_NONE ||
        (unsigned short)(raw[2] | ((unsigned short)raw[3] << 8)) != sourceProjectile->slot ||
        raw[4] != sourceProjectile->kineticEnergy || raw[5] != sourceProjectile->attack ||
        (unsigned short)(raw[6] | ((unsigned short)raw[7] << 8)) != sourceProjectile->eventIndex ||
        sourceProjectile->eventIndex == 0xffffu) return 0;
    slot = sourceProjectile->slot;
    if (slot == THING_NONE || slot == THING_ENDOFLIST) return 0;
    type = THING_GET_TYPE(slot);
    if (type == THING_TYPE_EXPLOSION) {
        /* PROJEXPL.C:305-337 compares the encoded spell Thing itself.
         * These are pseudo-Things, not allocated C15 table indices. */
        switch (slot) {
        case 0xff80u: /* FIREBALL */
        case 0xff82u: /* LIGHTNING */
            attack = F0732_COMBAT_RngRandom_Compat(rng, 16);
            attack += F0732_COMBAT_RngRandom_Compat(rng, 16) + 10;
            attackType = slot == 0xff82u ? COMBAT_ATTACK_LIGHTNING : COMBAT_ATTACK_FIRE;
            if (slot == 0xff82u) {
                if (profile == DM1_F0216_SOURCE_PC34)
                    attack = (attack << 4) + sourceProjectile->kineticEnergy;
                else attack *= 5;
            }
            break;
        case 0xff81u: /* SLIME: poison remains the first draw plus ten. */
            attack = F0732_COMBAT_RngRandom_Compat(rng, 16);
            poison = attack + 10;
            attack += F0732_COMBAT_RngRandom_Compat(rng, 32);
            break;
        case 0xff86u: /* POISON BOLT returns before common attack RNG. */
            outReceipt->impactAttack = profile == DM1_F0216_SOURCE_PC34
                ? (sourceProjectile->kineticEnergy >> 4) + 1 : 1;
            outReceipt->poisonAttack = sourceProjectile->kineticEnergy;
            outReceipt->attackTypeCode = COMBAT_ATTACK_MAGIC;
            return 1;
        case 0xff83u: /* HARM NON-MATERIAL */
        case 0xff84u: /* OPEN DOOR */
        case 0xff87u: /* POISON CLOUD */
            outReceipt->attackTypeCode = COMBAT_ATTACK_MAGIC;
            return 1; /* source :310-323 zero impact, no RNG */
        default:
            return 0;
        }
    } else {
        /* F0140 only supports real throwable object families here. Admit
         * the raw slot and weight before any random draw on invalid input. */
        if (type < THING_TYPE_WEAPON || type > THING_TYPE_JUNK) return 0;
        raw = dm1_v1_dungeon_get_thing_data_pc34(things, slot);
        if (!raw || (raw[0] == 0xffu && raw[1] == 0xffu) ||
            !dm1_v1_dungeon_get_object_weight_f0140_pc34(things, slot, &weight)) return 0;
        if (type == THING_TYPE_WEAPON) {
            DM1_WeaponInfo info;
            if (!dm1_weapon_info_pc34(raw[2] & 0x7f, &info)) return 0;
            attack = info.kineticEnergy;
        } else attack = F0732_COMBAT_RngRandom_Compat(rng, 4);
        /* PROJEXPL.C:299-303: MEDIA722 full object weight; older DM1 half weight. */
        attack += profile == DM1_F0216_SOURCE_PC34 ? weight : weight >> 1;
    }
    /* PROJEXPL.C:344-347: common postlude, in written RNG order. */
    attack += sourceProjectile->kineticEnergy;
    if (profile == DM1_F0216_SOURCE_THERON) attack &= 0xff;
    attack = (attack >> 4) + 1;
    attack += F0732_COMBAT_RngRandom_Compat(rng, (attack >> 1) + 1);
    attack += F0732_COMBAT_RngRandom_Compat(rng, 4);
    {
        int reduced = attack - (32 - (sourceProjectile->attack >> 3));
        attack = (attack >> 1) > reduced ? attack >> 1 : reduced;
    }
    outReceipt->impactAttack = attack;
    outReceipt->poisonAttack = poison;
    outReceipt->attackTypeCode = attackType;
    return 1;
}

int dm1_v1_projectile_get_impact_attack_f0216_from_source_pc34(
    const struct DungeonThings_Compat* things,
    const struct DungeonProjectile_Compat* sourceProjectile,
    struct RngState_Compat* rng, DM1_F0216ImpactReceiptPc34* outReceipt)
{
    return dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
        things, sourceProjectile, DM1_F0216_SOURCE_PC34, rng, outReceipt);
}

const char* dm1_v1_projectile_get_impact_attack_f0216_source_pc34(void) {
    return "ReDMCSB PROJEXPL.C F0216:283-347 source C14/slot/profile formulas; "
           "legacy cached fallback uses Attack or KineticEnergy and is not that formula.";
}
