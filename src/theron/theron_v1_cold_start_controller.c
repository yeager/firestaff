#include "theron_v1_cold_start_controller.h"

static bool valid(const TheronV1ColdStartController *c)
{
    return c && c->bound && c->execution && c->execution->bound &&
        c->execution->cold && c->execution->cold->cpu &&
        c->execution->cold->clock && c->execution->audio;
}

static bool failed(const TheronV1ColdStartController *c)
{
    return c->faulted || c->execution->faulted ||
        c->execution->cold->faulted || c->execution->audio->faulted;
}

static bool busy(const TheronV1ColdStartController *c)
{
    return c->busy || c->execution->busy || c->execution->cold->busy ||
        c->execution->audio->busy;
}

static bool set_speed(void *context,bool high)
{
    TheronV1ColdStartController *c=context;
    if (!c->speed_changed(c->context,high)) return false;
    c->speed=high ? THERON_CPU_CLOCK_HIGH : THERON_CPU_CLOCK_LOW;
    return true;
}

bool theron_v1_cold_start_bind(TheronV1ColdStartController *c,
    TheronV1ColdAudioExecution *execution,TheronV1CpuClockSpeed speed,
    TheronColdServiceSpeed changed,void *context)
{
    if (!c || !execution || !execution->bound || execution->busy ||
        execution->faulted || !changed ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return false;
    *c=(TheronV1ColdStartController){
        .execution=execution,.speed_changed=changed,.context=context,
        .speed=speed,.bound=true
    };
    return true;
}

static TheronV1ColdStartResult translate(TheronV1ColdAudioResult r)
{
    switch (r) {
    case THERON_COLD_AUDIO_READY: return THERON_COLD_START_READY;
    case THERON_COLD_AUDIO_STEP: return THERON_COLD_START_STEP;
    case THERON_COLD_AUDIO_EXTERNAL: return THERON_COLD_START_SERVICE;
    case THERON_COLD_AUDIO_BOUNDARY: return THERON_COLD_START_BOUNDARY;
    case THERON_COLD_AUDIO_FRAME: return THERON_COLD_START_FRAME;
    case THERON_COLD_AUDIO_BLOCKED: return THERON_COLD_START_BLOCKED;
    case THERON_COLD_AUDIO_BACKPRESSURE: return THERON_COLD_START_BACKPRESSURE;
    case THERON_COLD_AUDIO_OVERFLOW: return THERON_COLD_START_OVERFLOW;
    case THERON_COLD_AUDIO_FAILED: return THERON_COLD_START_FAILED;
    default: return THERON_COLD_START_INVALID;
    }
}

TheronV1ColdStartResult theron_v1_cold_start_step(TheronV1ColdStartController *c,
    uint64_t budget)
{
    if (!valid(c)) return THERON_COLD_START_INVALID;
    if (failed(c)) return THERON_COLD_START_FAILED;
    if (busy(c) || c->service_active) return THERON_COLD_START_BLOCKED;
    c->busy=true;
    TheronV1ColdStartResult r=translate(theron_v1_cold_audio_execution_step(
        c->execution,c->speed,budget));
    c->busy=false;
    if (r==THERON_COLD_START_FAILED) c->faulted=true;
    return r;
}

TheronV1ColdStartResult theron_v1_cold_start_drain(TheronV1ColdStartController *c,
    uint64_t budget)
{
    if (!valid(c)) return THERON_COLD_START_INVALID;
    if (failed(c)) return THERON_COLD_START_FAILED;
    if (busy(c) || c->service_active) return THERON_COLD_START_BLOCKED;
    c->busy=true;
    TheronV1ColdStartResult r=translate(theron_v1_cold_audio_execution_drain(
        c->execution,budget));
    c->busy=false;
    if (r==THERON_COLD_START_FAILED) c->faulted=true;
    return r;
}

bool theron_v1_cold_start_next_frame(TheronV1ColdStartController *c)
{
    if (!valid(c) || failed(c) || busy(c)) return false;
    c->busy=true;
    bool ok=theron_v1_cold_audio_execution_next_frame(c->execution);
    c->busy=false;
    return ok;
}

TheronV1ColdStartResult theron_v1_cold_start_service_begin(
    TheronV1ColdStartController *c)
{
    if (!valid(c)) return THERON_COLD_START_INVALID;
    if (failed(c)) return THERON_COLD_START_FAILED;
    TheronV1ColdLineBridge *cold=c->execution->cold;
    if (busy(c) || c->service_active || cold->pending_master ||
        cold->clock->between_frames) return THERON_COLD_START_BLOCKED;
    c->busy=true;
    TheronColdServiceResult r=theron_v1_cold_service_begin(&c->service,cold->cpu,
        set_speed,c);
    c->busy=false;
    if (r==THERON_COLD_SERVICE_UNSUPPORTED) return THERON_COLD_START_UNSUPPORTED;
    if (r!=THERON_COLD_SERVICE_HIGH && r!=THERON_COLD_SERVICE_LOW) {
        c->faulted=true; return THERON_COLD_START_FAILED;
    }
    c->service_active=true;
    return THERON_COLD_START_WAIT;
}

TheronV1ColdStartResult theron_v1_cold_start_service_poll(
    TheronV1ColdStartController *c)
{
    if (!valid(c)) return THERON_COLD_START_INVALID;
    if (failed(c)) return THERON_COLD_START_FAILED;
    if (busy(c)) return THERON_COLD_START_BLOCKED;
    if (!c->service_active) return THERON_COLD_START_INVALID;
    if (c->execution->cold->clock->between_frames) return THERON_COLD_START_FRAME;
    c->busy=true;
    TheronColdServiceResult r=theron_v1_cold_service_poll(&c->service);
    c->busy=false;
    if (r==THERON_COLD_SERVICE_RETURNED) {
        c->service_active=false;
        c->service=(TheronV1ColdService){0};
        return THERON_COLD_START_RETURNED;
    }
    if (r==THERON_COLD_SERVICE_HIGH || r==THERON_COLD_SERVICE_LOW)
        return THERON_COLD_START_WAIT;
    c->faulted=true; return THERON_COLD_START_FAILED;
}

TheronV1ColdStartResult theron_v1_cold_start_service_advance(
    TheronV1ColdStartController *c,uint64_t ticks,uint64_t budget,uint64_t *consumed)
{
    if (!consumed) return THERON_COLD_START_INVALID;
    *consumed=0;
    if (!valid(c)) return THERON_COLD_START_INVALID;
    if (failed(c)) return THERON_COLD_START_FAILED;
    if (busy(c)) return THERON_COLD_START_BLOCKED;
    if (!c->service_active) return THERON_COLD_START_INVALID;
    if (c->execution->cold->clock->between_frames) return THERON_COLD_START_FRAME;
    c->busy=true;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        c->execution->audio,ticks,budget,consumed);
    c->busy=false;
    switch (r) {
    case THERON_V1_CLOCK_BRIDGE_ADVANCED: return THERON_COLD_START_READY;
    case THERON_V1_CLOCK_BRIDGE_FRAME: return THERON_COLD_START_FRAME;
    case THERON_V1_CLOCK_BRIDGE_BACKPRESSURE: return THERON_COLD_START_BACKPRESSURE;
    case THERON_V1_CLOCK_BRIDGE_OVERFLOW: return THERON_COLD_START_OVERFLOW;
    case THERON_V1_CLOCK_BRIDGE_INVALID: return THERON_COLD_START_BLOCKED;
    default: c->faulted=true; return THERON_COLD_START_FAILED;
    }
}
