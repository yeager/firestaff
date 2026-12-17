#include "theron_v1_native_power_on.h"

static bool read_io(void *context,uint32_t a,uint8_t *v)
{
    TheronV1NativePowerOn *o=context;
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
    if (a==0x1ff000u) return theron_v1_scene_physical_pad_write(&o->pad,a,v);
    if (a==0x1ff800u || a==0x1ff801u || a==0x1ff802u ||
        a==0x1ff804u || a==0x1ff808u) return theron_v1_cd_drive_write(o->line.cd,a,v);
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
