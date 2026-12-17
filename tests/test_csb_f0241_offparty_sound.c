#include "../src/csb/csb_v1_runtime_pc34_compat.c"
#include <stdio.h>
int main(void)
{
    CSB_V1_RuntimeProfile profile;
    struct DM1_DispatchRecord_V1 record;
    int failures = 0;
    memset(&profile, 0, sizeof(profile));
    memset(&record, 0, sizeof(record));
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.current_level = 2;
    profile.party_x = profile.party_y = 5;
    csb_v1_audio_runtime_init(&profile.audio_runtime);
    record.mapIndex = 3;
    record.mapX = record.mapY = 5;
    csb_v1_runtime_door_sound(&profile, &record, CSB_V1_SOUND_DOOR_RATTLE);
    if (profile.audio_runtime.totalRequests != 0u) {
        puts("FAIL: off-party door must be silent");
        ++failures;
    }
    record.mapIndex = 2;
    csb_v1_runtime_door_sound(&profile, &record, CSB_V1_SOUND_DOOR_RATTLE);
    if (profile.audio_runtime.pendingSoundIndex != CSB_V1_SOUND_DOOR_RATTLE) {
        puts("FAIL: party-map door must rattle");
        ++failures;
    }
    printf("F0241 map sound failures %d\n", failures);
    return failures != 0;
}
