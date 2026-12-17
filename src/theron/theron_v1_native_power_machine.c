#include "theron_v1_native_power_machine.h"

enum { POWER_RESET, POWER_IRQ1, POWER_RESTORE };

bool theron_v1_native_power_machine_bind(TheronV1NativePowerMachine *m,
    TheronV1NativePowerOn *owner)
{
    if (!m || !owner || !owner->bound || owner->handed_off ||
        owner->reset.faulted) return false;
    *m=(TheronV1NativePowerMachine){.owner=owner,.bound=true};
    return true;
}

bool theron_v1_native_power_machine_next_frame(TheronV1NativePowerMachine *m)
{
    return m && m->bound && !m->boundary &&
        theron_v1_native_reset_timed_next_frame(&m->owner->reset);
}

TheronV1PowerMachineResult theron_v1_native_power_machine_step(
    TheronV1NativePowerMachine *m,uint64_t budget)
{
    if (!m || !m->bound || !m->owner || !m->owner->bound)
        return THERON_POWER_MACHINE_INVALID;
    if (m->boundary) return THERON_POWER_MACHINE_BOUNDARY;
    TheronV1NativePowerOn *o=m->owner;
    if (o->line.between_frames) return THERON_POWER_MACHINE_FRAME;
    if (m->phase==POWER_IRQ1) {
        int r=theron_v1_native_reset_irq1_step(o,&m->irq,budget);
        if (r<0) return THERON_POWER_MACHINE_FAILED;
        if (!r) return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
        if (o->cpu.pc!=0xe8e2u || m->irq.dispatched) {
            m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
        }
        m->phase=POWER_RESTORE;
    }
    if (m->phase==POWER_RESTORE) {
        TheronV1PowerRestoreResult r=theron_v1_native_power_on_irq_restore(
            o,&m->restore_remaining,budget);
        if (r==THERON_POWER_RESTORE_FRAME) return THERON_POWER_MACHINE_FRAME;
        if (r==THERON_POWER_RESTORE_STEP) return THERON_POWER_MACHINE_STEP;
        if (r!=THERON_POWER_RESTORE_READY) return THERON_POWER_MACHINE_FAILED;
        m->phase=POWER_RESET;
        m->vector=0;
        m->sample_due=false;
        m->irq=(TheronV1NativeResetIrqEntry){0};
    }
    if (m->phase!=POWER_RESET) return THERON_POWER_MACHINE_INVALID;
    if ((m->sample_due || o->reset.reset.irq_window) && !o->reset.pending_master) {
        TheronV1CpuIrqSample sample;
        if (!theron_v1_native_power_on_irq_sample(o,m->sample_due ? m->previous_p : o->cpu.p,&sample))
            return THERON_POWER_MACHINE_FAILED;
        m->sample_due=false;
        m->vector=theron_v1_cpu_irq_vector(sample);
        if (m->vector && !o->reset.reset.irq_window &&
            !theron_v1_native_reset_irq_suspend(&o->reset.reset))
            return THERON_POWER_MACHINE_FAILED;
        if (m->vector) {
            if (m->vector!=0xfff8u) {
                m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
            }
            if (!theron_v1_native_reset_irq_enter(o,sample,&m->irq,budget))
                return THERON_POWER_MACHINE_BLOCKED;
            m->phase=POWER_IRQ1;
            return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
        }
        if (o->reset.reset.irq_window && !theron_v1_native_reset_irq_resume(&o->reset.reset,sample))
            return THERON_POWER_MACHINE_FAILED;
    }
    bool issuing=!o->reset.pending_master;
    if (issuing) m->previous_p=o->cpu.p;
    TheronV1NativeResetTimedResult r=o->reset.pending_master ?
        theron_v1_native_reset_timed_drain(&o->reset,budget) :
        theron_v1_native_reset_timed_step(&o->reset,budget);
    if (issuing && (r==THERON_RESET_TIMED_STEP || r==THERON_RESET_TIMED_IRQ ||
                    r==THERON_RESET_TIMED_FRAME)) m->sample_due=true;
    switch (r) {
    case THERON_RESET_TIMED_STEP: case THERON_RESET_TIMED_IRQ:
        return THERON_POWER_MACHINE_STEP;
    case THERON_RESET_TIMED_FRAME: return THERON_POWER_MACHINE_FRAME;
    case THERON_RESET_TIMED_BOUNDARY:
        m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
    case THERON_RESET_TIMED_BLOCKED: case THERON_RESET_TIMED_BACKPRESSURE:
        return THERON_POWER_MACHINE_BLOCKED;
    default: return THERON_POWER_MACHINE_FAILED;
    }
}
