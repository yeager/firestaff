#include "../src/csb/csb_v1_runtime_pc34_compat.c"
#include <stdio.h>
int main(void)
{
    CSB_V1_RuntimeProfile profile;
    DM1_V1_NeedsScentListPc34Compat *scents;
    int failures = 0;
    memset(&profile, 0, sizeof(profile));
    profile.party_x = profile.party_y = 5;
    profile.current_level = 2;
    scents = &profile.pc34_party_scents;
    scents->count = 2;
    scents->entries[0].mapX = scents->entries[0].mapY = 5;
    scents->entries[0].mapIndex = 2;
    scents->entries[0].strength = 3;
    scents->entries[1] = scents->entries[0];
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    csb_v1_runtime_f0331_decay_scents(&profile);
    if (scents->entries[0].strength != 2 || scents->entries[1].strength != 3) {
        puts("FAIL: S20 decays the current scent, excluding the last entry");
        ++failures;
    }
    scents->entries[0].strength = 3;
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    csb_v1_runtime_f0331_decay_scents(&profile);
    if (scents->entries[0].strength != 2) {
        puts("FAIL: S21 decays the current scent");
        ++failures;
    }
    scents->entries[0].strength = 3;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    csb_v1_runtime_f0331_decay_scents(&profile);
    if (scents->entries[0].strength != 3) {
        puts("FAIL: F20 preserves the current scent");
        ++failures;
    }
    /* F0317: Atari ST 2.0 and 2.1 ignore the comparison and give every scent
     * the strength counted from the newest. F20 changes matching scents. */
    for (int edition = 0; edition < 3; ++edition) {
        static const CSB_V1_VariantId variants[3] = {
            CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN, CSB_V1_VARIANT_ST_F20E};
        scents->count = 2;
        scents->entries[0].mapX = 1;
        scents->entries[0].strength = 3;
        scents->entries[1].mapX = 2;
        scents->entries[1].strength = 7;
        csb_v1_runtime_add_scent_strength_f0317(variants[edition], scents, 2, 9, 9, 10);
        if (scents->entries[0].strength != (edition < 2 ? 17 : 3) ||
            scents->entries[1].strength != (edition < 2 ? 17 : 7)) {
            printf("FAIL: F0317 scent strengths, edition %d\n", edition);
            ++failures;
        }
    }
    printf("F0331 scent failures %d\n", failures);
    return failures != 0;
}
