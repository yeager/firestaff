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
    /* CSBWin QueueSound writes priority byte 5 and sound ID word 8. */
    timer->ubyte5 = 15u;
    timer->ubyte8 = CSB_V1_SOUND_SWITCH;
    timer->ubyte9 = 0u;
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
    timer->ubyte8 = 2u; /* door rattle, loudDistance 3, softDistance 6 */
    timer->ubyte5 = 72u;
    timer->ubyte6 = record.mapX = 8u;
    {
        CsbV1AudioRequest pending;
        memset(&pending, 0, sizeof(pending));
        pending.soundIndex = CSB_V1_SOUND_SWITCH;
        pending.volume = 2;
        pending.priority = 255u;
        pending.mode = CSB_V1_MODE_PLAY_IF_PRIORITIZED;
        (void)csb_v1_audio_runtime_request(&profile.audio_runtime, &pending);
    }
    if (!csb_v1_runtime_dispatch_saved_csbwin_timer_dsa(&profile, &record, 0))
        return 2;
    if (profile.audio_runtime.totalImmediatePlays != 1u ||
        profile.audio_runtime.lastPlayedSoundIndex != 2 ||
        profile.audio_runtime.completedEvents[0].volume != 2 ||
        profile.audio_runtime.pendingSoundIndex != CSB_V1_SOUND_SWITCH) {
        puts("FAIL: TT_20 at loud boundary must play immediately without replacing pending sound");
        ++failures;
    }
    timer->ubyte6 = record.mapX = 9u;
    if (!csb_v1_runtime_dispatch_saved_csbwin_timer_dsa(&profile, &record, 0))
        return 2;
    if (profile.audio_runtime.totalImmediatePlays != 2u ||
        profile.audio_runtime.completedEvents[1].volume != 1) {
        puts("FAIL: TT_20 outside loud boundary must play softly");
        ++failures;
    }
    timer->ubyte6 = record.mapX = 11u;
    if (!csb_v1_runtime_dispatch_saved_csbwin_timer_dsa(&profile, &record, 0))
        return 2;
    if (profile.audio_runtime.totalImmediatePlays != 2u) {
        puts("FAIL: TT_20 at soft boundary must be silent");
        ++failures;
    }
    printf("Saved C20 failures %d\n", failures);
    return failures != 0;
}
