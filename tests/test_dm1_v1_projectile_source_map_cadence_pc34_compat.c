/* Source comparison regression, synthetic fixtures; no original-media claim.
 * ReDMCSB PROJEXPL.C F0219:755-761 MEDIA183: source CurrentMap +1/+3,
 * MEDIA265 CSB S20/S21 +1; MOVESENS.C F0267:892-898 restores source map.
 */
#include "memory_projectile_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"
#include <stdio.h>
#include <string.h>

static int unexpected_impact(void *context,
    const struct ProjectileInstance_Compat *p, int target,
    struct RngState_Compat *rng, DM1ProjectileImpactReceipt_Compat *receipt)
{
    int *calls = context;
    (void)p; (void)target; (void)rng; (void)receipt;
    ++*calls;
    return 0;
}

int main(void)
{
    int mode, source, destination, party, alias, failures = 0;
    int savedMode = csb_v1_projectile_speed_normalization_get();
    /* Both same-map and cross-map travel, party at either endpoint or
     * neither, and both process-global comparison modes. Aliasing checks
     * that source capture precedes mutation of the caller's input. */
    for (mode = 0; mode < 2; ++mode)
    for (source = 0; source < 3; ++source)
    for (destination = 0; destination < 3; ++destination)
    for (party = 0; party < 3; ++party)
    for (alias = 0; alias < 2; ++alias) {
        struct ProjectileInstance_Compat in, out;
        struct ProjectileTickResult_Compat result;
        struct CellContentDigest_Compat digest;
        struct TimelineEvent_Compat legacy;
        struct ProjectileInstance_Compat *after = alias ? &in : &out;
        int calls = 0, expectedCell = 2;
        memset(&in, 0, sizeof(in));
        memset(&digest, 0, sizeof(digest));
        in.slotIndex = 7; in.reserved3 = 1;
        in.mapIndex = source; in.mapX = 5; in.mapY = 5;
        in.cell = 1; in.direction = 0;
        in.kineticEnergy = 36; in.attack = 24; in.stepEnergy = 4;
        in.projectileCategory = PROJECTILE_CATEGORY_KINETIC;
        in.projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        in.ownerKind = PROJECTILE_OWNER_CHAMPION; in.ownerIndex = 2;
        digest.sourceMapIndex = source;
        digest.sourceMapX = 5; digest.sourceMapY = 5;
        digest.destMapIndex = destination;
        digest.destMapX = 5; digest.destMapY = 4;
        digest.sourceSquareType = PROJECTILE_ELEMENT_CORRIDOR;
        digest.destSquareType = PROJECTILE_ELEMENT_CORRIDOR;
        digest.destTeleporterNewDirection = -1;
        csb_v1_projectile_speed_normalization_set(mode);
        if (!F0219_PROJECTILE_ProcessEvents48To49ForSource_Compat(
                &in, &digest, 100u, party, 0, NULL, after, &result,
                unexpected_impact, &calls)
            || calls || result.resultKind != PROJECTILE_RESULT_FLEW
            || result.outNextTick.fireAtTick != 100u + (source == party ? 1u : 3u)
            || after->mapIndex != destination
            || result.newMapIndex != destination
            || result.outNextTick.mapIndex != destination
            || result.outNextTick.mapX != 5 || result.outNextTick.mapY != 4
            || result.outNextTick.cell != expectedCell
            || result.outNextTick.aux0 != 7
            || result.outNextTick.aux1 != ((THING_TYPE_PROJECTILE << 10) | 7 | (expectedCell << 14))
            || result.outNextTick.aux2 != DM1_EVENT_MOVE_PROJECTILE
            || result.outNextTick.aux4 != 0) {
            fprintf(stderr, "FAIL mode=%d source=%d destination=%d party=%d alias=%d tick=%u\n",
                mode, source, destination, party, alias,
                (unsigned)result.outNextTick.fireAtTick);
            ++failures;
        }
        /* Legacy scheduling still exposes the explicitly selected CSB
         * normalization policy and DM1 off-party comparison behavior. */
        if (!F0825_PROJECTILE_ScheduleNextMove_Compat(after, 0, 100u, &legacy)
            || legacy.fireAtTick != (mode ? 101u : 103u)) ++failures;
    }
    csb_v1_projectile_speed_normalization_set(savedMode);
    if (failures) return 1;
    puts("PASS: DM1 source-map cadence matrix and C14/C49 event identity");
    return 0;
}
