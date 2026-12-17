#include "theron_v1_native_power_on.h"

static bool read_io(void *context,uint32_t a,uint8_t *v)
{
    TheronV1NativePowerOn *o=context;
    if (o->line.timer && a>=0x1fec00u && a<=0x1fefffu) {
        uint8_t open_bus;
        if (!o->raw.read_other(o->raw.other_context,a,&open_bus)) return false;
        return theron_v1_huc_timer_read(o->line.timer,(uint8_t)(a&1u),open_bus,v);
    }
    if (o->line.timer && a>=0x1ff400u && a<=0x1ff7ffu && (a&3u)==3u) {
        uint8_t status;
        if (!o->raw.read_other(o->raw.other_context,a,&status)) return false;
        *v=(uint8_t)((status&~4u)|(theron_v1_huc_timer_pending(o->line.timer) ? 4u : 0u));
        return true;
    }
    if (a==0x1ff000u) return theron_v1_scene_physical_pad_read(&o->pad,a,v);
    if (a==0x1ff803u) {
        uint8_t other,cd;
        if (!o->raw.read_other(o->raw.other_context,a,&other) ||
            !theron_v1_cd_drive_read(o->line.cd,a,&cd)) return false;
        *v=(uint8_t)((other&~0x62u)|(cd&0x62u)); return true;
    }
    if (a==0x1ff800u || a==0x1ff801u || a==0x1ff802u ||
        a==0x1ff804u || a==0x1ff808u) return theron_v1_cd_drive_read(o->line.cd,a,v);
    return o->raw.read_other(o->raw.other_context,a,v);
}
static bool write_io(void *context,uint32_t a,uint8_t v)
{
    TheronV1NativePowerOn *o=context;
    if (o->line.timer && a>=0x1fec00u && a<=0x1fefffu)
        return theron_v1_huc_timer_write(o->line.timer,(uint8_t)(a&1u),v);
    if (o->line.timer && a>=0x1ff400u && a<=0x1ff7ffu && (a&3u)==3u) {
        theron_v1_huc_timer_ack(o->line.timer); return true;
    }
    if (a==0x1ff000u) return theron_v1_scene_physical_pad_write(&o->pad,a,v);
    if (a==0x1ff800u || a==0x1ff801u || a==0x1ff802u ||
        a==0x1ff804u) return theron_v1_cd_drive_write(o->line.cd,a,v);
    return o->raw.write_other(o->raw.other_context,a,v);
}
bool theron_v1_native_power_on_bind(TheronV1NativePowerOn *o,
    const TheronV1SceneColdBusStorage *raw,TheronV1CdDrive *cd,
    TheronV1VdcDisplayClock *display,TheronV1VcePalettePorts *vce,uint8_t *control,
    TheronV1AdpcmSchedule *audio,TheronV1HostScanCallback scan,void *context)
{
    if (!o || !raw || !raw->read_other || !raw->write_other ||
        !cd || !cd->bound || cd->now || !display || !vce || !control || !audio || !scan)
        return false;
    *o=(TheronV1NativePowerOn){.raw=*raw};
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
    theron_v1_scene_physical_pad_bind(&o->pad,0,NULL,NULL,NULL);
    if (!theron_v1_native_reset_timed_bind(&o->reset,&o->bus,&o->cpu,&o->audio,
        THERON_CPU_CLOCK_LOW)) return false;
    o->bound=true; return true;
}

bool theron_v1_native_power_on_irq_sample(TheronV1NativePowerOn *o,
    uint8_t previous_p,TheronV1CpuIrqSample *sample)
{
    uint8_t mask,status;
    if (!o || !o->bound || !sample || !o->line.display || !o->line.cd ||
        !o->raw.read_other(o->raw.other_context,0x1ff402u,&mask) ||
        !o->raw.read_other(o->raw.other_context,0x1ff403u,&status)) return false;
    /* VDC and CD own the external lines. The raw controller supplies the
     * timer bit only when no native timer is attached. */
    uint16_t pending=status&4u;
    if (o->line.timer) {
        pending&=(uint16_t)~4u;
        if (theron_v1_huc_timer_pending(o->line.timer)) pending|=4u;
    }
    if (o->line.display->irq_asserted) pending|=2u;
    if (theron_v1_cd_drive_irq_pending(o->line.cd)) pending|=1u;
    *sample=(TheronV1CpuIrqSample){previous_p,(uint8_t)(~mask&7u),pending};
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
        o->reset.pending_master || o->reset.busy || o->cpu.pc!=0xcb27u ||
        !theron_v1_native_power_on_irq_sample(o,previous_p,&sample))
        return THERON_POWER_IRQ_INVALID;
    *vector=theron_v1_cpu_irq_vector(sample);
    if (*vector) return THERON_POWER_IRQ_HANDLER;
    if (!theron_v1_native_reset_irq_resume(&o->reset.reset,sample))
        return THERON_POWER_IRQ_INVALID;
    return THERON_POWER_IRQ_RESUMED;
}
