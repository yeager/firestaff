#include "theron_v1_native_game_timed.h"
#include <string.h>

bool theron_v1_native_game_timed_bind(TheronV1NativeGameTimed *g,
    TheronV1ColdStage2Timed *t,TheronV1NativeGameIrqSample sample,void *context,uint8_t p)
{
    if (!g || !t || !t->bound || !t->host || !t->audio || !sample ||
        t->busy || t->faulted || t->pending_master || t->service_wait) return false;
    memset(g,0,sizeof *g);
    g->timed=t; g->sample=sample; g->context=context;
    g->previous_p=p; g->bound=true;
    return true;
}

bool theron_v1_native_game_timed_service_resume(TheronV1NativeGameTimed *g,uint8_t p)
{
    if (!g || !g->bound || g->faulted || !g->service_pending ||
        g->timed->busy || g->timed->service_wait || g->timed->pending_master ||
        g->timed->audio->line->between_frames) return false;
    g->previous_p=p; g->service_pending=false;
    return true;
}

TheronV1NativeGameTimedResult theron_v1_native_game_timed_step(
    TheronV1NativeGameTimed *g,TheronV1CpuClockSpeed speed,uint64_t budget,uint16_t *vector)
{
    if (!g || !g->bound || g->faulted || !vector ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW))
        return THERON_NATIVE_GAME_TIMED_FAILED;
    *vector=0;
    TheronV1ColdStage2Timed *t=g->timed;
    TheronV1ColdCpu *cpu=&t->host->cpu;
    if (t->audio->line->between_frames) return THERON_NATIVE_GAME_TIMED_FRAME;
    if (g->service_pending) return THERON_NATIVE_GAME_TIMED_SERVICE;
    if (g->irq.entered) {
        bool instruction=!g->irq.remaining_master && !g->irq.completed && !g->irq.dispatched;
        uint8_t p=cpu->p;
        int r=theron_v1_native_irq1_step_live(&t->host->bus,cpu,t->audio,speed,&g->irq,budget);
        if (r<0) goto fault;
        if (instruction) g->previous_p=p;
        if (t->audio->line->between_frames) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (r==1) {
            if (g->irq.dispatched) return THERON_NATIVE_GAME_TIMED_IRQ_HANDLER;
            if (!g->irq.completed) return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
            memset(&g->irq,0,sizeof g->irq);
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (t->pending_master) {
        TheronV1ColdStage2TimedResult d=theron_v1_cold_stage2_timed_drain(t,budget);
        if (d==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
        if (d!=THERON_STAGE2_TIMED_READY) goto fault;
        if (t->service_wait) {
            g->service_pending=true;
            return THERON_NATIVE_GAME_TIMED_SERVICE;
        }
        return THERON_NATIVE_GAME_TIMED_STEP;
    }
    if (t->service_wait) {
        g->service_pending=true;
        return THERON_NATIVE_GAME_TIMED_SERVICE;
    }
    TheronV1CpuIrqSample sample;
    if (!g->sample(g->context,g->previous_p,&sample)) goto fault;
    *vector=theron_v1_cpu_irq_vector(sample);
    if (*vector) {
        if (*vector!=0xfff8u) return THERON_NATIVE_GAME_TIMED_IRQ_OTHER;
        if (!theron_v1_native_irq1_enter_live(&t->host->bus,cpu,t->audio,speed,
            sample,&g->irq,budget)) goto fault;
        return t->audio->line->between_frames ? THERON_NATIVE_GAME_TIMED_FRAME :
            THERON_NATIVE_GAME_TIMED_STEP;
    }
    uint8_t p=cpu->p;
    TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_step(t,speed,budget);
    if (r==THERON_STAGE2_TIMED_STEP || r==THERON_STAGE2_TIMED_SERVICE ||
        r==THERON_STAGE2_TIMED_FRAME) g->previous_p=p;
    if (r==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_GAME_TIMED_FRAME;
    if (r==THERON_STAGE2_TIMED_SERVICE) {
        g->service_pending=true; return THERON_NATIVE_GAME_TIMED_SERVICE;
    }
    if (r==THERON_STAGE2_TIMED_STEP) return THERON_NATIVE_GAME_TIMED_STEP;
    if (r==THERON_STAGE2_TIMED_UNSUPPORTED || r==THERON_STAGE2_TIMED_HANDOFF ||
        r==THERON_STAGE2_TIMED_CD_HARDWARE) return THERON_NATIVE_GAME_TIMED_UNSUPPORTED;
fault:
    g->faulted=true;
    return THERON_NATIVE_GAME_TIMED_FAILED;
}
