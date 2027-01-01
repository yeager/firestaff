#ifndef FIRESTAFF_DM1_V1_PROJECTILE_IMPACT_ATTACK_F0216_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_PROJECTILE_IMPACT_ATTACK_F0216_PC34_COMPAT_H

#include "memory_projectile_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Legacy cached-runtime approximation, NOT the native F0216 formula.
 * Attack wins, with KineticEnergy as its zero fallback. Source-owned callers
 * must use the authenticated C14 API below; negative host values reject. */
int F0216_PROJECTILE_GetImpactAttack(
    const struct ProjectileInstance_Compat* projectile);

typedef struct {
    int impactAttack;
    int poisonAttack;
    int attackTypeCode;
} DM1_F0216ImpactReceiptPc34;

typedef enum DM1_F0216SourceProfilePc34 {
    DM1_F0216_SOURCE_PC34 = 0,
    DM1_F0216_SOURCE_LEGACY = 1,
    DM1_F0216_SOURCE_IIGS = DM1_F0216_SOURCE_LEGACY,
    /* Theron's Quest: the older rules with the sum kept in one byte, but keys
     * already stop at a door (the program's 0x860c and 0x83c7). */
    DM1_F0216_SOURCE_THERON = 2
} DM1_F0216SourceProfilePc34;

/* Exact GRAPHICS.DAT MD5 admission from asset_status_m12.c g_dm1Versions.
 * PROJEXPL.C:299-337 selects MEDIA722 for PC34/Amiga36 and the older
 * weight/lightning/poison policy for earlier DM1 editions. Unknowns reject
 * without changing *outProfile; no format or architecture guess is made. */
int dm1_v1_projectile_source_profile_from_graphics_md5_pc34(
    const char* graphicsMd5, DM1_F0216SourceProfilePc34* outProfile);

/* PROJEXPL.C:299-321,331-337 MEDIA722 versus legacy DM1: full/half
 * physical weight, lightning shift4+KE/multiply5, poison KE>>4+1/one.
 * The caller supplies its authenticated edition; this is not a game option.
 * Known spell pseudo-Things FF80/81/82/83/84/86/87 never dereference C15.
 * Undefined pseudo-Thing codes reject boundedly rather than guessing data. */
int dm1_v1_projectile_get_impact_attack_f0216_from_source_for_profile_pc34(
    const struct DungeonThings_Compat* things,
    const struct DungeonProjectile_Compat* sourceProjectile,
    DM1_F0216SourceProfilePc34 profile,
    struct RngState_Compat* rng,
    DM1_F0216ImpactReceiptPc34* outReceipt);

/* PC34 wrapper for PROJEXPL.C F0216's source-owned C14 path.  `sourceProjectile->slot` is
 * authenticated through the loaded Thing table; unknown Thing shapes and
 * absent raw data reject instead of borrowing a runtime subtype. */
int dm1_v1_projectile_get_impact_attack_f0216_from_source_pc34(
    const struct DungeonThings_Compat* things,
    const struct DungeonProjectile_Compat* sourceProjectile,
    struct RngState_Compat* rng,
    DM1_F0216ImpactReceiptPc34* outReceipt);
int dm1_v1_projectile_get_impact_attack_f0216_pc34(
    const struct ProjectileInstance_Compat* projectile);
const char* dm1_v1_projectile_get_impact_attack_f0216_source_pc34(void);

#ifdef __cplusplus
}
#endif

#endif
