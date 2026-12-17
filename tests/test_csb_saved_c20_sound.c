#include "../src/csb/csb_v1_runtime_pc34_compat.c"
#include <stdio.h>
int main(void)
{
    CSB_V1_RuntimeProfile profile;
    struct DM1_DispatchRecord_V1 record;
    CSB_V1_CSBWin512TimerSummary *timer;
    int failures = 0;
    memset(&profile, 0, sizeof(profile));
    memset(&record, 0, sizeof(record));
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.current_level = 2;
    profile.party_x = profile.party_y = 5;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_queue_summary_count = 1;
    profile.csbwin_timer_summary_count = 1;
    profile.csbwin_timer_queue[0] = 0;
    timer = &profile.csbwin_timers[0];
    timer->valid = 1;
    timer->source_index = 0;
    timer->function = 20;
    timer->level = 3;
    timer->ubyte5 = CSB_V1_SOUND_SWITCH;
    timer->ubyte6 = timer->ubyte7 = 5;
    record.eventType = 20;
    record.mapIndex = 3;
    record.mapX = record.mapY = 5;
    csb_v1_audio_runtime_init(&profile.audio_runtime);
    if (!csb_v1_runtime_dispatch_saved_csbwin_timer_dsa(&profile, &record, 0))
        return 2;
    if (profile.audio_runtime.totalRequests != 0u) {
        puts("FAIL: restored off-party C20 must be silent");
        ++failures;
    }
    timer->level = record.mapIndex = 2;
    if (!csb_v1_runtime_dispatch_saved_csbwin_timer_dsa(&profile, &record, 0))
        return 2;
    if (profile.audio_runtime.pendingSoundIndex != CSB_V1_SOUND_SWITCH) {
        puts("FAIL: restored party C20 must request sound");
        ++failures;
    }
    printf("Saved C20 failures %d\n", failures);
    return failures != 0;
}
