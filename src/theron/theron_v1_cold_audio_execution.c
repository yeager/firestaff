#include "theron_v1_cold_audio_execution.h"

static bool owners_current(const TheronV1ColdAudioExecution *o)
{
    return o && o->bound && o->cold && o->audio && o->cold->bound &&
        o->cold->cpu && o->cold->clock && o->audio->line==o->cold->clock &&
        o->audio->audio;
}

bool theron_v1_cold_audio_execution_bind(TheronV1ColdAudioExecution *o,
    TheronV1ColdLineBridge *cold,TheronV1HostAudioClockBridge *audio)
{
    if (!o || !cold || !cold->bound || !cold->cpu || !cold->cpu->bound ||
        !cold->clock || cold->busy || cold->faulted || cold->pending_master ||
        !audio || audio->line!=cold->clock || !audio->audio || audio->busy ||
        audio->faulted || !theron_v1_host_line_clock_can_advance(cold->clock,0,0))
        return false;
    TheronV1AdpcmSchedule probe=*audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,0)!=THERON_V1_ADPCM_ADVANCE_OK)
        return false;
    *o=(TheronV1ColdAudioExecution){.cold=cold,.audio=audio,.bound=true};
    return true;
}

/* Probe only the schedule's arithmetic. Its device and pending debt are
 * untouched. The clock bridge repeats this preflight when advancing. */
static TheronV1ColdAudioResult preflight(TheronV1ColdAudioExecution *o,
    uint64_t ticks,uint64_t budget)
{
    if (!theron_v1_host_line_clock_can_advance(o->cold->clock,ticks,budget))
        return THERON_COLD_AUDIO_BLOCKED;
    TheronV1AdpcmSchedule probe=*o->audio->audio;
    switch (theron_v1_adpcm_schedule_advance(&probe,ticks)) {
    case THERON_V1_ADPCM_ADVANCE_OK: return THERON_COLD_AUDIO_READY;
    case THERON_V1_ADPCM_ADVANCE_QUEUE_FULL: return THERON_COLD_AUDIO_BACKPRESSURE;
    case THERON_V1_ADPCM_ADVANCE_OVERFLOW: return THERON_COLD_AUDIO_OVERFLOW;
    default: return THERON_COLD_AUDIO_INVALID;
    }
}

/* The cold bridge's ordinary step/drain already advances the line clock.
 * This owner instead advances it exactly once through the audio bridge,
 * preserving the cold bridge's pending-time and outcome fields. */
static TheronV1ColdAudioResult advance_pending(TheronV1ColdAudioExecution *o,
    uint64_t budget)
{
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        o->audio,o->cold->pending_master,budget,&used);
    if (used>o->cold->pending_master) goto fault;
    o->cold->pending_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_ADVANCED) return THERON_COLD_AUDIO_READY;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_COLD_AUDIO_FRAME;
fault:
    o->faulted=true;
    o->cold->faulted=true;
    return THERON_COLD_AUDIO_FAILED;
}

TheronV1ColdAudioResult theron_v1_cold_audio_execution_step(
    TheronV1ColdAudioExecution *o,TheronV1CpuClockSpeed speed,uint64_t budget)
{
    if (!owners_current(o)) return THERON_COLD_AUDIO_INVALID;
    if (o->faulted || o->cold->faulted || o->audio->faulted)
        return THERON_COLD_AUDIO_FAILED;
    if (o->busy || o->cold->busy || o->audio->busy || o->cold->pending_master)
        return THERON_COLD_AUDIO_BLOCKED;
    if (o->cold->clock->between_frames) return THERON_COLD_AUDIO_FRAME;
    unsigned ratio,cycles;
    if (speed==THERON_CPU_CLOCK_HIGH) ratio=3;
    else if (speed==THERON_CPU_CLOCK_LOW) ratio=12;
    else return THERON_COLD_AUDIO_INVALID;
    if (!theron_v1_scene_cold_host_cycles(o->cold->cpu,&cycles))
        return THERON_COLD_AUDIO_INVALID;
    uint64_t ticks=(uint64_t)cycles*ratio;
    TheronV1ColdAudioResult ready=preflight(o,ticks,budget);
    if (ready!=THERON_COLD_AUDIO_READY) return ready;
    o->busy=o->cold->busy=true;
    TheronV1ColdHostResult result=theron_v1_scene_cold_host_step(o->cold->cpu);
    o->cold->last_cpu_result=result;
    if (result==THERON_COLD_HOST_INVALID) {
        o->busy=o->cold->busy=false; return THERON_COLD_AUDIO_INVALID;
    }
    o->cold->pending_master=ticks;
    if (ticks) ready=advance_pending(o,budget);
    o->busy=o->cold->busy=false;
    if (ready!=THERON_COLD_AUDIO_READY) return ready;
    if (result==THERON_COLD_HOST_EXTERNAL) return THERON_COLD_AUDIO_EXTERNAL;
    if (result==THERON_COLD_HOST_BOUNDARY) return THERON_COLD_AUDIO_BOUNDARY;
    return THERON_COLD_AUDIO_STEP;
}

TheronV1ColdAudioResult theron_v1_cold_audio_execution_drain(
    TheronV1ColdAudioExecution *o,uint64_t budget)
{
    if (!owners_current(o)) return THERON_COLD_AUDIO_INVALID;
    if (o->faulted || o->cold->faulted || o->audio->faulted)
        return THERON_COLD_AUDIO_FAILED;
    if (o->busy || o->cold->busy || o->audio->busy) return THERON_COLD_AUDIO_BLOCKED;
    if (o->cold->clock->between_frames) return THERON_COLD_AUDIO_FRAME;
    TheronV1ColdAudioResult ready=preflight(o,o->cold->pending_master,budget);
    if (ready!=THERON_COLD_AUDIO_READY || !o->cold->pending_master) return ready;
    o->busy=o->cold->busy=true;
    ready=advance_pending(o,budget);
    o->busy=o->cold->busy=false;
    return ready;
}

bool theron_v1_cold_audio_execution_next_frame(TheronV1ColdAudioExecution *o)
{
    if (!owners_current(o) || o->busy || o->faulted || o->cold->busy ||
        o->cold->faulted || o->audio->busy || o->audio->faulted) return false;
    return theron_v1_host_audio_clock_next_frame(o->audio);
}
