/* Exercise the F0213 owner directly, as with the viewport source tests. */
#include "../src/csb/csb_v1_runtime_pc34_compat.c"
#include <stdio.h>
int main(void)
{
    CSB_V1_RuntimeProfile profile;
    struct ExplosionInstance_Compat explosion;
    int failures = 0;
    memset(&profile, 0, sizeof(profile));
    memset(&explosion, 0, sizeof(explosion));
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.current_level = 2;
    profile.party_x = 5;
    profile.party_y = 5;
    csb_v1_audio_runtime_init(&profile.audio_runtime);
    explosion.explosionType = C000_EXPLOSION_FIREBALL;
    explosion.attack = 90;
    explosion.mapX = 5;
    explosion.mapY = 5;
    explosion.mapIndex = 3;
    csb_v1_runtime_request_f0213_creation_sound(&profile, &explosion);
    if (profile.audio_runtime.totalRequests != 0u ||
        profile.audio_runtime.pendingSoundIndex != CSB_V1_SOUND_NONE) {
        puts("FAIL: off-party explosion must not request sound");
        ++failures;
    }
    explosion.mapIndex = 2;
    csb_v1_runtime_request_f0213_creation_sound(&profile, &explosion);
    if (profile.audio_runtime.totalRequests != 1u ||
        profile.audio_runtime.pendingSoundIndex != CSB_V1_SOUND_STRONG_EXPLOSION) {
        puts("FAIL: party-map explosion must request sound");
        ++failures;
    }
    printf("F0213 map sound failures %d\n", failures);
    return failures != 0;
}
