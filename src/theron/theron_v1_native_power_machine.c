#include "theron_v1_native_power_machine.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_syscard_cd_input.h"
#include "theron_v1_syscard_cd_finish.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cd_command.h"


enum { POWER_RESET, POWER_IRQ1, POWER_TIMER, POWER_CD, POWER_RESTORE, POWER_BOOT_CD };

/* Run the same source-checked CD_READ instruction owners used by the
 * loaded stage. The cold selector supplies its own live caller frame. */
static bool cold_cd_step(TheronV1NativePowerMachine *m,unsigned *cycles)
{
    TheronV1NativePowerOn *o=m->owner;
    TheronV1ColdCpu *c=&o->cpu;
    for (;;) {
        switch (m->cold_cd_phase) {
        case 0:
            if (c->pc==0xec05u) { m->cold_cd_phase=10; continue; }
            /* fall through */
        case 1: {
            TheronV1CdCommandResult r=theron_v1_syscard_cd_command_step(&o->bus,c,cycles);
            if (r==THERON_CD_COMMAND_READY) { m->cold_cd_phase=2; continue; }
            if (r!=THERON_CD_COMMAND_STEP) return false;
            m->cold_cd_phase=1; return true;
        }
        case 2: {
            TheronV1CdReadPrefixResult r=theron_v1_syscard_cd_read_prefix_step(&o->bus,c,cycles);
            if (r==THERON_CD_READ_PREFIX_HARDWARE) { m->cold_cd_phase=3; continue; }
            return r==THERON_CD_READ_PREFIX_STEP;
        }
        case 3: {
            TheronV1CdHwPrefixResult r=theron_v1_syscard_cd_hw_prefix_step(&o->bus,c,cycles);
            if (r==THERON_CD_HW_PREFIX_BOUNDARY) { m->cold_cd_phase=4; continue; }
            return r==THERON_CD_HW_PREFIX_STEP;
        }
        case 4: {
            TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(&o->bus,c,cycles);
            if (r==THERON_CD_SELECT_BOUNDARY) {
                m->cold_cd_phase=c->pc==0xe908u ? 3 : 5; continue;
            }
            return r==THERON_CD_SELECT_STEP;
        }
        case 5: {
            TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(&o->bus,c,cycles);
            if (r==THERON_CD_HANDSHAKE_BOUNDARY) {
                m->cold_cd_phase=c->pc==0xec51u ? 6 : 4; continue;
            }
            return r==THERON_CD_HANDSHAKE_STEP;
        }
        case 6: {
            TheronV1CdInputResult r=theron_v1_syscard_cd_input_step(&o->bus,c,cycles);
            if (r==THERON_CD_INPUT_BOUNDARY) { m->cold_cd_phase=7; continue; }
            return r==THERON_CD_INPUT_STEP;
        }
        case 7: {
            TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(&o->bus,c,cycles);
            if (r==THERON_CD_FINISH_BOUNDARY) { m->cold_cd_phase=9; continue; }
            if (r==THERON_CD_FINISH_RETURN) m->cold_cd_phase=8;
            return r==THERON_CD_FINISH_STEP || r==THERON_CD_FINISH_RETURN;
        }
        case 8:
            if (c->pc!=0xe1a4u) return false;
            m->phase=POWER_RESET; m->cold_cd_phase=0; *cycles=0; return true;
        case 9: {
            TheronV1CdRecoveryResult r=theron_v1_syscard_cd_recovery_step(&o->bus,c,cycles);
            if (r==THERON_CD_RECOVERY_RESUME) { m->cold_cd_phase=7; continue; }
            if (r==THERON_CD_RECOVERY_BOUNDARY && c->pc==0xec0bu) {
                m->cold_cd_phase=10; continue;
            }
            return r==THERON_CD_RECOVERY_STEP;
        }
        case 10: {
            TheronV1CdInitResult r=theron_v1_syscard_cd_init_step(&o->bus,c,cycles);
            if (r==THERON_CD_INIT_READY) { m->cold_cd_phase=1; continue; }
            return r==THERON_CD_INIT_STEP;
        }
        default: return false;
        }
    }
}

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
            if (m->phase==POWER_CD && !m->restore_remaining) {
                TheronV1CpuIrqSample nested;
                if (!theron_v1_native_power_on_irq_sample(o,m->previous_p,&nested))
                    return THERON_POWER_MACHINE_FAILED;
                uint16_t vector=theron_v1_cpu_irq_vector(nested);
                if (vector) {
                    if (m->irq_depth>=4 || (vector!=0xfff8u && vector!=0xfffau && vector!=0xfff6u)) {
                        m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
                    }
                    unsigned d=m->irq_depth++;
                    m->irq_parent[d].phase=m->interrupted_phase;
                    m->irq_parent[d].pc=o->reset.reset.irq_pc;
                    m->irq_parent[d].vector=m->vector;
                    m->irq_parent[d].shadow=m->splash_irq_shadow;
                    o->reset.reset.irq_pc=o->cpu.pc;
                    m->irq=(TheronV1NativeResetIrqEntry){0};
                    if (!theron_v1_native_reset_irq_enter(o,nested,&m->irq,budget))
                        return THERON_POWER_MACHINE_FAILED;
                    m->interrupted_phase=POWER_CD;
                    m->vector=vector;
                    m->splash_irq_shadow=false;
                    m->phase=vector==0xfffau ? POWER_TIMER :
                        vector==0xfff6u ? POWER_CD : POWER_IRQ1;
                    m->previous_p=o->cpu.p;
                    return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
                }
            }
            uint8_t prior_p=m->previous_p;
            if (!m->restore_remaining) m->previous_p=o->cpu.p;
            TheronV1PowerTimerResult r=m->phase==POWER_TIMER ?
                theron_v1_native_power_on_timer_irq_step(o,&m->restore_remaining,budget) :
                theron_v1_native_reset_irq2_cd_step(o,&m->restore_remaining,budget,prior_p);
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
        m->phase=m->interrupted_phase;
        if (m->irq_depth) {
            unsigned d=--m->irq_depth;
            o->reset.reset.irq_pc=m->irq_parent[d].pc;
            o->reset.reset.irq_window=true;
            m->interrupted_phase=m->irq_parent[d].phase;
            m->vector=m->irq_parent[d].vector;
            m->splash_irq_shadow=m->irq_parent[d].shadow;
            m->sample_due=false;
            m->previous_p=o->cpu.p;
            return THERON_POWER_MACHINE_STEP;
        }
        m->splash_irq_shadow=false;
        m->vector=0;
        m->sample_due=false;
        m->irq=(TheronV1NativeResetIrqEntry){0};
        if (shadow) return THERON_POWER_MACHINE_STEP;
    }
    if (m->phase!=POWER_RESET && m->phase!=POWER_BOOT_CD) return THERON_POWER_MACHINE_INVALID;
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
            m->interrupted_phase=m->phase;
            m->previous_p=o->cpu.p;
            m->phase=m->vector==0xfffau ? POWER_TIMER :
                m->vector==0xfff6u ? POWER_CD : POWER_IRQ1;
            return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
        }
        if (o->reset.reset.irq_window && !theron_v1_native_reset_irq_resume(&o->reset.reset,sample))
            return THERON_POWER_MACHINE_FAILED;
    }
    if (m->phase==POWER_BOOT_CD) {
        uint64_t ratio=o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        uint64_t ticks=8u*ratio;
        if (!theron_v1_host_line_clock_can_advance(&o->line,ticks,budget))
            return THERON_POWER_MACHINE_BLOCKED;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_MACHINE_BLOCKED;
        unsigned cycles=0;
        m->previous_p=o->cpu.p;
        if (!cold_cd_step(m,&cycles) || cycles>8u) return THERON_POWER_MACHINE_FAILED;
        if (cycles) {
            m->splash_remaining=cycles*ratio;
            m->sample_due=true;
        }
        return THERON_POWER_MACHINE_STEP;
    }
    if (o->cpu.pc==0xec05u && !o->reset.pending_master) {
        m->phase=POWER_BOOT_CD; m->cold_cd_phase=0;
        return THERON_POWER_MACHINE_STEP;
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
