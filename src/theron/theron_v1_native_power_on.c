#include "theron_v1_native_power_on.h"
#include <string.h>

static uint8_t live_irq_status(const TheronV1NativePowerOn *o,uint8_t fallback)
{
    uint8_t status=fallback&4u;
    if (o->io_line->timer) status=theron_v1_huc_timer_pending(o->io_line->timer) ? 4u : 0u;
    if (o->io_line->display && o->io_line->display->irq_asserted) status|=2u;
    if (o->io_line->cd && (theron_v1_cd_drive_irq_pending(o->io_line->cd) ||
        (o->adpcm_bus.half && (o->io_line->cd->port2&4u)) ||
        (o->adpcm_bus.end && (o->io_line->cd->port2&8u)))) status|=1u;
    return status;
}
static bool irq_register(uint32_t a)
{
    return a>=0x1ff400u && a<=0x1ff7ffu && (a&2u)!=0;
}
static bool read_io(void *context,uint32_t a,uint8_t *v)
{
    TheronV1NativePowerOn *o=context;
    if (o->io_line->timer && a>=0x1fec00u && a<=0x1fefffu) {
        uint8_t open_bus;
        if (!o->raw.read_other(o->raw.other_context,a,&open_bus)) return false;
        return theron_v1_huc_timer_read(o->io_line->timer,(uint8_t)(a&1u),open_bus,v);
    }
    if (irq_register(a)) {
        if (!(a&1u)) { *v=o->irq_disable_mask; return true; }
        uint8_t status;
        if (!o->raw.read_other(o->raw.other_context,a,&status)) return false;
        *v=(uint8_t)((status&~7u)|live_irq_status(o,status));
        return true;
    }
    /* Pinned reference: ares PCE pcd/io.cpp and adpcm.cpp at
     * 43af5c298b70815aa23b165f344c38a8f37b7d97. */
    if (a==0x1ff80bu) { *v=o->adpcm_dma; return true; }
    if (a==0x1ff80au || a==0x1ff80cu || a==0x1ff80du)
        return theron_v1_adpcm_dma_read(&o->adpcm_bus,(uint8_t)a,
            o->io_line->master.elapsed_master,v);
    if (a==0x1ff000u) return theron_v1_scene_physical_pad_read(&o->pad,a,v);
    if (a==0x1ff803u) {
        uint8_t other,cd;
        if (!o->raw.read_other(o->raw.other_context,a,&other)) return false;
        /* Once handed off, the stage runtime owns the CD register read.
         * Its fallback supplies only independently owned ADPCM status.
         * Reading the drive here as well would toggle $1803 D1 twice. */
        if (o->handed_off) {
            *v=(uint8_t)((other&~0x0cu)|(o->adpcm_bus.half ? 4u : 0u)|
                (o->adpcm_bus.end ? 8u : 0u));
            return true;
        }
        if (!theron_v1_cd_drive_read(o->io_line->cd,a,&cd)) return false;
        *v=(uint8_t)((other&~0x7eu)|(cd&0x72u)|
            (o->adpcm_bus.half ? 4u : 0u)|(o->adpcm_bus.end ? 8u : 0u));
        return true;
    }
    if (a==0x1ff8c1u || a==0x1ff8c2u || a==0x1ff8c3u ||
        a==0x1ff8c5u || a==0x1ff8c6u || a==0x1ff8c7u)
        return theron_v1_cd_drive_read(o->io_line->cd,a,v);
    if (a==0x1ff807u)
        return theron_v1_cd_drive_read(o->io_line->cd,a,v);
    if (a==0x1ff800u || a==0x1ff801u || a==0x1ff802u ||
        a==0x1ff804u || a==0x1ff808u) return theron_v1_cd_drive_read(o->io_line->cd,a,v);
    return o->raw.read_other(o->raw.other_context,a,v);
}
static bool write_io(void *context,uint32_t a,uint8_t v)
{
    TheronV1NativePowerOn *o=context;
    if (o->io_line->timer && a>=0x1fec00u && a<=0x1fefffu)
        return theron_v1_huc_timer_write(o->io_line->timer,(uint8_t)(a&1u),v);
    if (irq_register(a)) {
        if (!(a&1u)) { o->irq_disable_mask=v&7u; return true; }
        if (o->io_line->timer) { theron_v1_huc_timer_ack(o->io_line->timer); return true; }
    }
    if (a==0x1ff80bu) { o->adpcm_dma=v; return true; }
    if (a==0x1ff80fu)
        return theron_v1_adpcm_fade_write(&o->adpcm_bus,o->io_line->master.elapsed_master,v);
    if (a==0x1ff808u || a==0x1ff809u || a==0x1ff80au ||
        a==0x1ff80du || a==0x1ff80eu) {
        if (a==0x1ff80du && (v&0x20u) && !o->adpcm_device.busy &&
            o->audio.audio->host.device==&o->adpcm_device)
            theron_v1_adpcm_host_reset(&o->audio.audio->host);
        bool ok=theron_v1_adpcm_dma_write(&o->adpcm_bus,(uint8_t)a,
            o->io_line->master.elapsed_master,v);
        if (ok && a==0x1ff80du && !o->adpcm_device.busy &&
            o->audio.audio->host.device==&o->adpcm_device)
            theron_v1_adpcm_host_reset(&o->audio.audio->host);
        return ok;
    }
    if (a==0x1ff000u) return theron_v1_scene_physical_pad_write(&o->pad,a,v);
    if (a==0x1ff800u || a==0x1ff801u || a==0x1ff802u ||
        a==0x1ff804u) return theron_v1_cd_drive_write(o->io_line->cd,a,v);
    return o->raw.write_other(o->raw.other_context,a,v);
}
bool theron_v1_native_power_on_bind(TheronV1NativePowerOn *o,
    const TheronV1SceneColdBusStorage *raw,TheronV1CdDrive *cd,
    TheronV1VdcDisplayClock *display,TheronV1VcePalettePorts *vce,uint8_t *control,
    TheronV1AdpcmSchedule *audio,TheronV1HostScanCallback scan,void *context)
{
    if (!o || !raw || !raw->read_other || !raw->write_other ||
        !cd || !cd->bound || cd->now || !display || !vce || !control || !audio ||
        audio->clocked || audio->pending || audio->phase || audio->host.active || !scan)
        return false;
    *o=(TheronV1NativePowerOn){.raw=*raw};
    o->io_line=&o->line;
    uint8_t mpr[8]={0};
    TheronV1SceneColdBusStorage mapped=*raw;
    mapped.read_other=theron_v1_scene_physical_video_io_read;
    mapped.write_other=theron_v1_scene_physical_video_io_write;
    mapped.other_context=&o->video;
    if (!theron_v1_scene_cold_bus_bind(&o->bus,&mapped,mpr,false) ||
        !theron_v1_scene_physical_video_io_bind(&o->video,&o->bus,display,vce,control,read_io,write_io,o) ||
        !theron_v1_host_line_clock_bind(&o->line,display,control,0,0,scan,context) ||
        !theron_v1_host_line_clock_attach_cd(&o->line,cd) ||
        !theron_v1_host_audio_clock_bind(&o->audio,&o->line,audio)) return false;
    /* The reset prefix establishes RAM through mapped writes. Preserve
     * those facts when the same storage is handed to stage two. */
    o->bus.validity=&o->validity;
    theron_v1_adpcm_init(&o->adpcm_device);
    if (!theron_v1_adpcm_dma_bind(&o->adpcm_bus,&o->adpcm_device,&o->adpcm_dma,audio->rate) ||
        !theron_v1_host_line_clock_attach_adpcm_dma(&o->line,&o->adpcm_bus)) return false;
    theron_v1_scene_physical_pad_bind(&o->pad,0,NULL,NULL,NULL);
    if (!theron_v1_native_reset_timed_bind(&o->reset,&o->bus,&o->cpu,&o->audio,
        THERON_CPU_CLOCK_LOW)) return false;
    audio->clocked=&o->adpcm_bus;
    /* Match the PCE Fast CD power-on model (Mednafen HuC_Power):
     * banks $68-$87 are cleared at power, before any CPU writes.
     * This is a hardware initialization policy, not game data. */
    memset(o->bus.storage.cd_ram,0,THERON_COLD_BUS_CD_BYTES);
    o->bus.cd_power_initialized=true;
    o->bound=true; return true;
}

bool theron_v1_native_power_on_stage2_handoff(TheronV1NativePowerOn *o,
    TheronV1NativeColdStage2 *out,const Theron_V1_BootProfile *profile,
    TheronColdServiceSpeed changed,void *context,TheronV1CpuClockSpeed speed)
{
    if (!o || !o->bound || o->handed_off || o->scanout.active ||
        o->reset.busy || o->reset.pending_master || o->audio.busy ||
        o->cpu.pc!=0x4002 || o->io_line!=&o->line) return false;
    /* Preserve the non-video peripheral callbacks. The new runtime wraps
     * these with its own CD and pad adapters. */
    TheronV1SceneColdBusStorage raw=o->raw;
    raw.read_other=read_io;
    raw.write_other=write_io;
    raw.other_context=o;
    if (!theron_v1_native_stage2_handoff(out,profile,&o->bus,&o->cpu,&raw,
            &o->pad,&o->audio,o->video.vce,o->video.vce_control,
            changed,context,speed)) return false;
    o->io_line=&out->runtime.line;
    o->handed_off=true;
    return true;
}

static void restore_power_scan_callback(TheronV1NativePowerOn *o,
    TheronV1HostScanCallback callback,void *context)
{
    o->line.callback=callback;
    o->line.context=context;
}
bool theron_v1_native_power_on_scanout_begin(TheronV1NativePowerOn *o,
    const TheronV1HostScanout *input)
{
    if (!o || !o->bound || o->handed_off || !input || o->scanout.active ||
        o->line.busy || o->audio.busy || o->reset.busy ||
        input->vce!=o->video.vce || input->vce_control!=o->video.vce_control)
        return false;
    TheronV1HostScanCallback callback=o->line.callback;
    void *context=o->line.context;
    o->line.callback=theron_v1_incremental_scanout_event;
    o->line.context=&o->scanout;
    if (!theron_v1_incremental_scanout_begin(&o->scanout,input,&o->line,
            callback,context)) {
        restore_power_scan_callback(o,callback,context);
        return false;
    }
    return true;
}
bool theron_v1_native_power_on_scanout_finish(TheronV1NativePowerOn *o)
{
    if (!o || !o->bound || !o->scanout.active) return false;
    TheronV1HostScanCallback callback=o->scanout.callback;
    void *context=o->scanout.context;
    if (!theron_v1_incremental_scanout_finish(&o->scanout)) return false;
    restore_power_scan_callback(o,callback,context);
    return true;
}
bool theron_v1_native_power_on_scanout_abort(TheronV1NativePowerOn *o)
{
    if (!o || !o->bound || !o->scanout.active) return false;
    TheronV1HostScanCallback callback=o->scanout.callback;
    void *context=o->scanout.context;
    if (!theron_v1_incremental_scanout_abort(&o->scanout)) return false;
    restore_power_scan_callback(o,callback,context);
    return true;
}

Theron_V1_AdpcmDevice *theron_v1_native_power_on_adpcm_device(TheronV1NativePowerOn *o)
{
    return o && o->bound ? &o->adpcm_device : NULL;
}

TheronV1ScenePhysicalPad *theron_v1_native_power_on_pad(TheronV1NativePowerOn *o)
{
    return o && o->bound && !o->handed_off ? &o->pad : NULL;
}

bool theron_v1_native_power_on_enable_mouse(TheronV1NativePowerOn *o)
{
    return o && o->bound && !o->handed_off &&
        theron_v1_scene_physical_pad_enable_master_mouse(&o->pad,
            &o->line.master.elapsed_master);
}

bool theron_v1_native_power_on_irq_sample(TheronV1NativePowerOn *o,
    uint8_t previous_p,TheronV1CpuIrqSample *sample)
{
    uint8_t status=0;
    if (!o || !o->bound || o->handed_off || !sample || !o->line.display || !o->line.cd) return false;
    if (!o->line.timer &&
        !o->raw.read_other(o->raw.other_context,0x1ff403u,&status)) return false;
    *sample=(TheronV1CpuIrqSample){previous_p,(uint8_t)(~o->irq_disable_mask&7u),
        live_irq_status(o,status)};
    return true;
}

bool theron_v1_native_power_on_attach_timer(TheronV1NativePowerOn *o,TheronV1HucTimer *timer)
{
    return o && o->bound && !o->handed_off && !o->line.master.elapsed_master &&
        theron_v1_host_line_clock_attach_timer(&o->line,timer);
}

TheronV1PowerIrqResult theron_v1_native_power_on_irq_resume(
    TheronV1NativePowerOn *o,uint8_t previous_p,uint16_t *vector)
{
    TheronV1CpuIrqSample sample;
    if (!o || !vector || !o->bound || !o->reset.reset.irq_window ||
        o->reset.pending_master || o->reset.busy || o->cpu.pc!=o->reset.reset.irq_pc ||
        !theron_v1_native_power_on_irq_sample(o,previous_p,&sample))
        return THERON_POWER_IRQ_INVALID;
    *vector=theron_v1_cpu_irq_vector(sample);
    if (*vector) return THERON_POWER_IRQ_HANDLER;
    if (!theron_v1_native_reset_irq_resume(&o->reset.reset,sample))
        return THERON_POWER_IRQ_INVALID;
    return THERON_POWER_IRQ_RESUMED;
}

TheronV1PowerRestoreResult theron_v1_native_power_on_irq_restore(
    TheronV1NativePowerOn *o,uint64_t *remaining,uint64_t budget)
{
    if (!o || !o->bound || o->handed_off || !remaining || o->reset.faulted ||
        o->reset.busy || o->reset.pending_master || !o->reset.reset.irq_window)
        return THERON_POWER_RESTORE_INVALID;
    if (o->line.between_frames) return THERON_POWER_RESTORE_FRAME;
    if (!*remaining) {
        TheronV1ColdCpu c=o->cpu;
        if (c.pc==o->reset.reset.irq_pc) return THERON_POWER_RESTORE_READY;
        bool timer=c.pc>=0xe6cbu && c.pc<=0xe6ceu;
        bool cd=c.pc>=0xe73eu && c.pc<=0xe741u;
        if (!timer && !cd && (c.pc<0xe8dfu || c.pc>0xe8e2u)) return THERON_POWER_RESTORE_INVALID;
        unsigned index=timer ? c.pc-0xe6cbu : cd ? c.pc-0xe73eu : c.pc-0xe8dfu;
        unsigned cycles=index==3u ? 7u : 4u;
        uint64_t ticks=cycles*(o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        if (!theron_v1_host_line_clock_can_advance(&o->line,ticks,budget))
            return THERON_POWER_RESTORE_INVALID;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_RESTORE_INVALID;
        uint8_t v,lo,hi;
        if (!theron_v1_scene_cold_bus_read(&o->bus,
                (uint16_t)(0x2100u|++c.sp),&v)) return THERON_POWER_RESTORE_INVALID;
        if (index==3u) {
            c.p=v;
            if (!theron_v1_scene_cold_bus_read(&o->bus,(uint16_t)(0x2100u|++c.sp),&lo) ||
                !theron_v1_scene_cold_bus_read(&o->bus,(uint16_t)(0x2100u|++c.sp),&hi))
                return THERON_POWER_RESTORE_INVALID;
            c.pc=(uint16_t)(lo|((uint16_t)hi<<8));
        } else {
            if (index==0u) c.y=v;
            else if (index==1u) c.x=v;
            else c.a=v;
            c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
            c.pc++;
        }
        o->cpu=c;
        *remaining=ticks;
    }
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        &o->audio,*remaining,budget,&used);
    if (used>*remaining) { o->reset.faulted=true; return THERON_POWER_RESTORE_INVALID; }
    *remaining-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_POWER_RESTORE_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) {
        o->reset.faulted=true; return THERON_POWER_RESTORE_INVALID;
    }
    return THERON_POWER_RESTORE_STEP;
}


TheronV1PowerTimerResult theron_v1_native_power_on_timer_irq_step(
    TheronV1NativePowerOn *o,uint64_t *remaining,uint64_t budget)
{
    if (!o || !o->bound || o->handed_off || !remaining || o->reset.faulted ||
        o->reset.busy || o->reset.pending_master || !o->reset.reset.irq_window)
        return THERON_POWER_TIMER_INVALID;
    if (o->line.between_frames) return THERON_POWER_TIMER_FRAME;
    if (!*remaining) {
        TheronV1ColdCpu c=o->cpu;
        if (c.pc==0xe6b0u || c.pc==0xe6c2u || c.pc==0xe6cfu)
            return THERON_POWER_TIMER_BOUNDARY;
        uint64_t ratio=o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        if (!theron_v1_host_line_clock_can_advance(&o->line,8u*ratio,budget))
            return THERON_POWER_TIMER_INVALID;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_TIMER_INVALID;
        uint8_t v;
        unsigned cycles;
        switch (c.pc) {
        case 0xe6b3:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x20f5,&v)) return THERON_POWER_TIMER_INVALID;
            c.pc=(v&4u) ? 0xe6b0 : 0xe6b6; cycles=(v&4u) ? 8 : 6; break;
        case 0xe6b6: case 0xe6b7: case 0xe6b8:
            v=c.pc==0xe6b6 ? c.a : c.pc==0xe6b7 ? c.x : c.y;
            if (!theron_v1_scene_cold_bus_write(&o->bus,(uint16_t)(0x2100u|c.sp),v))
                return THERON_POWER_TIMER_INVALID;
            c.sp--; c.pc++; cycles=3; break;
        case 0xe6b9:
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x1403,c.a))
                return THERON_POWER_TIMER_INVALID;
            c.pc+=3; cycles=5; break;
        case 0xe6bc:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x20e6,&c.a)) return THERON_POWER_TIMER_INVALID;
            c.p=(uint8_t)((c.p&~0x82u)|(c.a&0x80u)|(c.a ? 0u : 2u));
            c.pc+=2; cycles=4; break;
        case 0xe6be:
            c.pc=(c.p&2u) ? 0xe6c0 : 0xe6cb;
            cycles=(c.p&2u) ? 2 : 4; break;
        case 0xe6c0:
            if (!theron_v1_scene_cold_bus_read(&o->bus,0x20e6,&v)) return THERON_POWER_TIMER_INVALID;
            v++;
            if (!theron_v1_scene_cold_bus_write(&o->bus,0x20e6,v)) return THERON_POWER_TIMER_INVALID;
            c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
            c.pc+=2; cycles=6; break;
        default: return THERON_POWER_TIMER_INVALID;
        }
        o->cpu=c; *remaining=cycles*ratio;
    }
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        &o->audio,*remaining,budget,&used);
    if (used>*remaining) { o->reset.faulted=true; return THERON_POWER_TIMER_INVALID; }
    *remaining-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_POWER_TIMER_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) {
        o->reset.faulted=true; return THERON_POWER_TIMER_INVALID;
    }
    return THERON_POWER_TIMER_STEP;
}
