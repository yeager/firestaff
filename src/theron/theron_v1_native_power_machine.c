#include "theron_v1_native_power_machine.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"

enum { POWER_RESET, POWER_IRQ1, POWER_TIMER, POWER_CD, POWER_RESTORE };

bool theron_v1_native_power_machine_bind(TheronV1NativePowerMachine *m,
    TheronV1NativePowerOn *owner)
{
    if (!m || !owner || !owner->bound || owner->handed_off ||
        owner->reset.faulted) return false;
    *m=(TheronV1NativePowerMachine){.owner=owner,.bound=true};
    return true;
}

bool theron_v1_native_power_machine_enable_direct_start(TheronV1NativePowerMachine *m)
{
    if (!m || !m->bound || !m->owner || m->owner->cpu.pc!=0xe0f3u ||
        m->sample_due || m->direct_start) return false;
    m->direct_start=true;
    return true;
}

bool theron_v1_native_power_machine_next_frame(TheronV1NativePowerMachine *m)
{
    return m && m->bound && m->owner && !m->owner->handed_off && !m->boundary && !m->owner->scanout.active &&
        theron_v1_native_reset_timed_next_frame(&m->owner->reset);
}

TheronV1PowerMachineResult theron_v1_native_power_machine_step(
    TheronV1NativePowerMachine *m,uint64_t budget)
{
    if (!m || !m->bound || !m->owner || !m->owner->bound || m->owner->handed_off)
        return THERON_POWER_MACHINE_INVALID;
    if (m->boundary) return THERON_POWER_MACHINE_BOUNDARY;
    TheronV1NativePowerOn *o=m->owner;
    if (o->line.between_frames) return THERON_POWER_MACHINE_FRAME;
    /* $C8C4 is the firmware title poll after the splash. $E118 is
     * reached after the physical Run edge has been accepted. */
    if (m->direct_start && !o->reset.pending_master && !m->splash_remaining &&
        !m->splash_phase && m->phase==POWER_RESET) {
        if (!m->direct_start_phase && o->cpu.pc==0xc8c4u) {
            uint8_t held=(uint8_t)(o->pad.held|THERON_PAD_RUN);
            if (!theron_v1_host_physical_pad_publish(&o->pad,held,true))
                return THERON_POWER_MACHINE_FAILED;
            m->direct_start_phase=1;
        } else if (m->direct_start_phase==1 && o->cpu.pc==0xe118u) {
            uint8_t held=(uint8_t)(o->pad.held&~THERON_PAD_RUN);
            if (!theron_v1_host_physical_pad_publish(&o->pad,held,true))
                return THERON_POWER_MACHINE_FAILED;
            m->direct_start_phase=2;
        }
    }

    if (m->phase==POWER_IRQ1) {
        int r=theron_v1_native_reset_irq1_step(o,&m->irq,budget);
        if (r<0) return THERON_POWER_MACHINE_FAILED;
        if (!r) return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
        if (o->cpu.pc!=0xe8e2u || m->irq.dispatched) {
            m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
        }
        m->phase=POWER_RESTORE;
    }
    if (m->phase==POWER_TIMER || m->phase==POWER_CD) {
        if (m->irq.remaining_master) {
            uint64_t used=0;
            TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
                &o->audio,m->irq.remaining_master,budget,&used);
            if (used>m->irq.remaining_master) return THERON_POWER_MACHINE_FAILED;
            m->irq.remaining_master-=used;
            if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_POWER_MACHINE_FRAME;
            if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) return THERON_POWER_MACHINE_FAILED;
            return THERON_POWER_MACHINE_STEP;
        }
        if (o->cpu.pc==(m->phase==POWER_TIMER ? 0xe6cbu : 0xe73eu)) m->phase=POWER_RESTORE;
        else {
            TheronV1PowerTimerResult r=m->phase==POWER_TIMER ?
                theron_v1_native_power_on_timer_irq_step(o,&m->restore_remaining,budget) :
                theron_v1_native_reset_irq2_step(o,&m->restore_remaining,budget);
            if (r==THERON_POWER_TIMER_FRAME) return THERON_POWER_MACHINE_FRAME;
            if (r==THERON_POWER_TIMER_STEP) return THERON_POWER_MACHINE_STEP;
            if (r==THERON_POWER_TIMER_BOUNDARY) {
                m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
            }
            return THERON_POWER_MACHINE_FAILED;
        }
    }
    if (m->phase==POWER_RESTORE) {
        TheronV1PowerRestoreResult r=theron_v1_native_power_on_irq_restore(
            o,&m->restore_remaining,budget);
        if (r==THERON_POWER_RESTORE_FRAME) return THERON_POWER_MACHINE_FRAME;
        if (r==THERON_POWER_RESTORE_STEP) return THERON_POWER_MACHINE_STEP;
        if (r!=THERON_POWER_RESTORE_READY) return THERON_POWER_MACHINE_FAILED;
        bool shadow=m->splash_irq_shadow;
        m->phase=POWER_RESET;
        m->splash_irq_shadow=false;
        m->vector=0;
        m->sample_due=false;
        m->irq=(TheronV1NativeResetIrqEntry){0};
        if (shadow) return THERON_POWER_MACHINE_STEP;
    }
    if (m->phase!=POWER_RESET) return THERON_POWER_MACHINE_INVALID;
    /* Splash instructions use the same clock, IRQ controller and live VDC
     * as the rest of reset. Finish any instruction before sampling IRQs. */
    if (m->splash_remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            &o->audio,m->splash_remaining,budget,&used);
        if (used>m->splash_remaining) return THERON_POWER_MACHINE_FAILED;
        m->splash_remaining-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_POWER_MACHINE_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) return THERON_POWER_MACHINE_FAILED;
        return THERON_POWER_MACHINE_STEP;
    }
    if ((m->sample_due || o->reset.reset.irq_window) && !o->reset.pending_master) {
        TheronV1CpuIrqSample sample;
        if (!theron_v1_native_power_on_irq_sample(o,m->sample_due ? m->previous_p : o->cpu.p,&sample))
            return THERON_POWER_MACHINE_FAILED;
        m->sample_due=false;
        m->vector=theron_v1_cpu_irq_vector(sample);
        /* IRQ1's non-dispatching source path saves A at $E873 before
         * reading it, and restores A/P with PLA/RTI. The opaque tags
         * remain live across that round trip. Other vectors or the
         * $E86D indirect dispatch can expose the saved values. */
        bool opaque_irq=m->vector && (m->splash_phase==1 || m->splash_phase==4) &&
            (m->splash_opaque.a_unknown || m->splash_opaque.nz_unknown);
        if (opaque_irq) {
            uint8_t flags;
            if (m->vector!=0xfff8u ||
                !theron_v1_scene_cold_bus_read(&o->bus,0x20f5,&flags) || (flags&2u)) {
                m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
            }
        }
        if (m->vector && !o->reset.reset.irq_window &&
            !theron_v1_native_reset_irq_suspend(&o->reset.reset))
            return THERON_POWER_MACHINE_FAILED;
        if (m->vector) {
            if (m->vector!=0xfff8u && m->vector!=0xfffau && m->vector!=0xfff6u) {
                m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
            }
            if (!theron_v1_native_reset_irq_enter(o,sample,&m->irq,budget))
                return THERON_POWER_MACHINE_BLOCKED;
            m->splash_irq_shadow=opaque_irq;
            m->phase=m->vector==0xfffau ? POWER_TIMER :
                m->vector==0xfff6u ? POWER_CD : POWER_IRQ1;
            return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
        }
        if (o->reset.reset.irq_window && !theron_v1_native_reset_irq_resume(&o->reset.reset,sample))
            return THERON_POWER_MACHINE_FAILED;
    }
    if (m->splash_phase) {
        if (m->splash_phase==3) {
            /* $CBEC and its caller resume in the reset executor. */
            m->splash_phase=0;
        } else if (m->splash_phase==5) {
            /* Resume the caller of the completed UI table. */
            m->splash_phase=0;
        }
        if (m->splash_phase) {
        TheronV1CpuIrqSample idle={0};
        unsigned maximum=o->cpu.pc==0xcceb ? 17u+6u*0x2000u : 8u;
        uint64_t ticks=(uint64_t)maximum*(o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        if (!theron_v1_host_line_clock_can_advance(&o->line,ticks,budget))
            return THERON_POWER_MACHINE_BLOCKED;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_MACHINE_BLOCKED;
        unsigned cycles=0;
        m->previous_p=o->cpu.p;
        if (m->splash_phase==1) {
            TheronV1ResetSplashLoopResult r=theron_v1_native_reset_splash_loop_step(
                &o->bus,&o->cpu,o->line.display->device,&m->splash_opaque,idle,&cycles);
            if (r==THERON_SPLASH_LOOP_DONE) {
                m->splash_phase=2; return THERON_POWER_MACHINE_STEP;
            }
            if (r!=THERON_SPLASH_LOOP_STEP) return THERON_POWER_MACHINE_FAILED;
        } else if (m->splash_phase==4) {
            TheronV1ResetUiResult r=theron_v1_native_reset_ui_step(
                &o->bus,&o->cpu,o->line.display->device,&m->splash_opaque,&cycles);
            if (r==THERON_RESET_UI_INVALID) return THERON_POWER_MACHINE_FAILED;
            if (r==THERON_RESET_UI_RETURN) m->splash_phase=5;
        } else {
            TheronV1ResetSplashTailResult r=theron_v1_native_reset_splash_tail_step(
                &o->bus,&o->cpu,o->line.display->device,&cycles);
            if (r==THERON_RESET_SPLASH_INVALID) return THERON_POWER_MACHINE_FAILED;
            if (r==THERON_RESET_SPLASH_RETURN) m->splash_phase=3;
        }
        m->splash_remaining=(uint64_t)cycles*(o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        m->sample_due=true;
        return THERON_POWER_MACHINE_STEP;
        }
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
        if (o->cpu.pc==0xccbd) {
            m->splash_phase=1; return THERON_POWER_MACHINE_STEP;
        }
        if (o->cpu.pc==0xc950 || o->cpu.pc==0xc922 || o->cpu.pc==0xc96a) {
            m->splash_phase=4; return THERON_POWER_MACHINE_STEP;
        }
        m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
    case THERON_RESET_TIMED_BLOCKED: case THERON_RESET_TIMED_BACKPRESSURE:
        return THERON_POWER_MACHINE_BLOCKED;
    default: return THERON_POWER_MACHINE_FAILED;
    }
}
