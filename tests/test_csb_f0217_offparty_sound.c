#include "../src/csb/csb_v1_runtime_pc34_compat.c"
#include <stdio.h>
int main(void)
{
    CSB_V1_RuntimeProfile profile;
    struct ProjectileInstance_Compat projectile;
    struct ProjectileTickResult_Compat impact;
    int failures = 0;
    memset(&profile, 0, sizeof(profile));
    memset(&projectile, 0, sizeof(projectile));
    memset(&impact, 0, sizeof(impact));
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.current_level = 2;
    profile.party_x = 5;
    profile.party_y = 5;
    csb_v1_audio_runtime_init(&profile.audio_runtime);
    projectile.mapIndex = 3;
    projectile.mapX = projectile.mapY = 5;
    impact.emittedSoundRequest = 1;
    impact.emittedSoundCode = CSB_V1_SOUND_METALLIC_THUD;
    csb_v1_runtime_request_f0217_impact_sound(&profile, &projectile, &impact, 0);
    if (profile.audio_runtime.totalRequests != 0u) {
        puts("FAIL: explicit off-party impact sound");
        ++failures;
    }
    projectile.mapIndex = 2;
    csb_v1_runtime_request_f0217_impact_sound(&profile, &projectile, &impact, 0);
    if (profile.audio_runtime.pendingSoundIndex != CSB_V1_SOUND_METALLIC_THUD) {
        puts("FAIL: explicit party-map impact sound");
        ++failures;
    }
    csb_v1_audio_runtime_init(&profile.audio_runtime);
    impact.emittedSoundRequest = 0;
    projectile.mapIndex = 3;
    csb_v1_runtime_request_f0217_impact_sound(&profile, &projectile, &impact, 0);
    if (profile.audio_runtime.totalRequests != 0u) {
        puts("FAIL: default off-party impact sound");
        ++failures;
    }
    projectile.mapIndex = 2;
    csb_v1_runtime_request_f0217_impact_sound(&profile, &projectile, &impact, 0);
    if (profile.audio_runtime.pendingSoundIndex !=
        CSB_V1_SOUND_WOODEN_THUD_ATTACK_TROLIN_ANTMAN_STONE_GOLEM) {
        puts("FAIL: default party-map impact sound");
        ++failures;
    }
    printf("F0217 map sound failures %d\n", failures);
    return failures != 0;
}
