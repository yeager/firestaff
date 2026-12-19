#include "theron_v1_native_cd_coordinator.h"
#include <string.h>

static bool usable(const TheronV1ColdStage2Timed *t)
{
    return t && t->bound && t->host && t->host->bound && t->host->bus.bound &&
        t->audio && t->audio->line && t->audio->audio && !t->faulted &&
        !t->audio->faulted && !t->audio->line->faulted;
}

bool theron_v1_native_cd_begin(TheronV1NativeCdCoordinator *c,TheronV1ColdStage2Timed *t)
{
    if (!c || c->active || !usable(t) || !t->service_wait || t->busy ||
        t->audio->busy || t->audio->line->between_frames || t->pending_master ||
        t->bm_active || t->startup_service_active || t->cd_prefix_phase ||
        (t->cd_exec_active && !t->cd_exec_read_wait)) return false;
    uint16_t pc=t->host->cpu.pc;
    if (pc!=0xe009 && pc!=0xec05 && pc!=0xf104 && pc!=0xe00f) return false;
    *c=(TheronV1NativeCdCoordinator){.stage=t,.active=true};
    return true;
}

static void snapshot(TheronV1NativeCdCoordinator *c)
{
    c->interrupted=c->stage->host->cpu;
    memcpy(c->mpr,c->stage->host->bus.mpr,8);
}

static bool restored(const TheronV1NativeCdCoordinator *c)
{
    const TheronV1ColdCpu *a=c->nested_external ? &c->nested_interrupted : &c->interrupted;
    const uint8_t *mpr=c->nested_external ? c->nested_mpr : c->mpr;
    const TheronV1ColdCpu *b=&c->stage->host->cpu;
    return a->pc==b->pc && a->a==b->a && a->x==b->x && a->y==b->y &&
        !((a->p^b->p)&~0x10u) && a->sp==b->sp && !memcmp(mpr,c->stage->host->bus.mpr,8);
}

bool theron_v1_native_cd_irq_resume(TheronV1NativeCdCoordinator *c)
{
    if (!c || !c->active || !c->external || !usable(c->stage) ||
        c->stage->audio->line->between_frames || !restored(c)) return false;
    if (c->nested_external) {
        /* RTI restores P immediately. Keep the interrupted IRQ2 owner. */
        c->irq2_previous_p=c->stage->host->cpu.p;
        c->nested_external=false; c->external=false;
        return true;
    }
    c->external=false; c->irq_active=false; c->irq2_active=false;
    c->irq=(TheronV1NativeResetIrqEntry){0};
    return true;
}

TheronV1NativeCdResult theron_v1_native_cd_step(TheronV1NativeCdCoordinator *c,
    TheronV1CpuClockSpeed speed,TheronV1CpuIrqSample sample,uint64_t budget,uint16_t *vector)
{
    if (!c || !c->active || c->faulted || !usable(c->stage) || !vector ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW))
        return THERON_NATIVE_CD_ERROR;
    *vector=0;
    TheronV1ColdStage2Timed *t=c->stage;
    if (t->busy || t->audio->busy || !t->service_wait) goto fault;
    if (t->audio->line->between_frames) return THERON_NATIVE_CD_FRAME;
    if (c->external) return THERON_NATIVE_CD_IRQ_EXTERNAL;
    if (c->irq_active) {
        /* Sample only at a completed instruction boundary. Clock debt can
         * span frames, and the previous P delays CLI by one instruction. */
        bool instruction=!c->irq.remaining_master && !c->irq.completed;
        if (c->irq2_active && instruction) {
            TheronV1CpuIrqSample nested=sample;
            nested.previous_p=c->irq2_previous_p;
            *vector=theron_v1_cpu_irq_vector(nested);
            if (*vector==0xfff6u && !c->irq2_nested) {
                c->outer_irq=c->irq; c->outer_interrupted=c->interrupted;
                memcpy(c->outer_mpr,c->mpr,8);
                snapshot(c); c->irq=(TheronV1NativeResetIrqEntry){0};
                if (!theron_v1_native_irq2_enter_live(&t->host->bus,&t->host->cpu,
                    t->audio,speed,nested,&c->irq,budget)) goto fault;
                c->irq2_nested=true; c->irq2_previous_p=t->host->cpu.p;
                *vector=0;
                return t->audio->line->between_frames ? THERON_NATIVE_CD_FRAME :
                    THERON_NATIVE_CD_STEP;
            }
            if (*vector) {
                c->nested_interrupted=t->host->cpu;
                memcpy(c->nested_mpr,t->host->bus.mpr,8);
                c->nested_external=true; c->external=true;
                return THERON_NATIVE_CD_IRQ_EXTERNAL;
            }
        }
        uint8_t previous=t->host->cpu.p;
        int r=c->irq2_active ?
            theron_v1_native_irq2_step_live(&t->host->bus,&t->host->cpu,
                t->audio,speed,&c->irq,budget) :
            theron_v1_native_irq1_step_live(&t->host->bus,&t->host->cpu,
                t->audio,speed,&c->irq,budget);
        if (r<0) goto fault;
        if (c->irq2_active && instruction && r==0) c->irq2_previous_p=previous;
        if (t->audio->line->between_frames) return THERON_NATIVE_CD_FRAME;
        if (r==0) return THERON_NATIVE_CD_STEP;
        if (!c->irq.completed) {
            c->external=true; return THERON_NATIVE_CD_IRQ_EXTERNAL;
        }
        if (!restored(c)) goto fault;
        if (c->irq2_nested) {
            c->irq=c->outer_irq; c->interrupted=c->outer_interrupted;
            memcpy(c->mpr,c->outer_mpr,8);
            c->irq2_nested=false; c->irq2_previous_p=t->host->cpu.p;
        } else {
            c->irq_active=false; c->irq2_active=false;
            c->irq=(TheronV1NativeResetIrqEntry){0};
        }
        return THERON_NATIVE_CD_STEP;
    }
    if (t->pending_master) {
        TheronV1ColdStage2TimedResult r=theron_v1_cold_stage2_timed_drain(t,budget);
        if (r==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_CD_FRAME;
        if (r!=THERON_STAGE2_TIMED_READY) goto fault;
        return THERON_NATIVE_CD_STEP;
    }
    *vector=theron_v1_cpu_irq_vector(sample);
    if (*vector) {
        snapshot(c);
        if (*vector!=0xfff8u && *vector!=0xfff6u) {
            c->external=true; return THERON_NATIVE_CD_IRQ_EXTERNAL;
        }
        c->irq2_active=*vector==0xfff6u;
        bool entered=c->irq2_active ?
            theron_v1_native_irq2_enter_live(&t->host->bus,&t->host->cpu,
                t->audio,speed,sample,&c->irq,budget) :
            theron_v1_native_irq1_enter_live(&t->host->bus,&t->host->cpu,
                t->audio,speed,sample,&c->irq,budget);
        if (!entered) goto fault;
        c->irq_active=true;
        if (c->irq2_active) c->irq2_previous_p=t->host->cpu.p;
        return t->audio->line->between_frames ? THERON_NATIVE_CD_FRAME : THERON_NATIVE_CD_STEP;
    }
    bool executing=t->cd_exec_active && !t->cd_exec_read_wait && !t->cd_prefix_phase;
    if (!t->cd_exec_active && t->host->cpu.pc==0xe00fu) executing=true;
    TheronV1ColdStage2TimedResult r=executing ?
        theron_v1_cold_stage2_timed_cd_exec_step(t,speed,budget) :
        theron_v1_cold_stage2_timed_cd_prefix_step(t,speed,budget);
    if (r==THERON_STAGE2_TIMED_SERVICE && t->cd_exec_read_wait)
        return THERON_NATIVE_CD_STEP;
    if (r==THERON_STAGE2_TIMED_HANDOFF) {
        c->active=false; return THERON_NATIVE_CD_HANDOFF;
    }
    if (r==THERON_STAGE2_TIMED_FRAME) return THERON_NATIVE_CD_FRAME;
    if (r==THERON_STAGE2_TIMED_STEP) return THERON_NATIVE_CD_STEP;
    if (r==THERON_STAGE2_TIMED_READY) {
        if (t->cd_exec_active) return THERON_NATIVE_CD_STEP;
        c->active=false; return THERON_NATIVE_CD_READY;
    }
    if (r==THERON_STAGE2_TIMED_UNSUPPORTED || r==THERON_STAGE2_TIMED_CD_HARDWARE)
        return THERON_NATIVE_CD_UNSUPPORTED;
fault:
    c->faulted=true; t->faulted=true;
    return THERON_NATIVE_CD_ERROR;
}
