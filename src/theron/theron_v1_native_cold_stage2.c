#include "theron_v1_native_cold_stage2.h"
#include "theron_v1_track02.h"
#include <string.h>

bool theron_v1_native_cold_stage2_bind(TheronV1NativeColdStage2 *out,
    const Theron_V1_BootProfile *profile,const TheronV1SceneColdBusStorage *storage,
    const uint8_t mpr[8],const TheronV1ColdCpu *cpu,TheronV1VdcDisplayClock *display,
    TheronV1VcePalettePorts *vce,uint8_t *control,TheronV1AdpcmSchedule *audio,
    uint16_t phase,uint64_t lines,TheronV1HostScanCallback scan,void *scan_context,
    TheronV1CpuClockSpeed speed,TheronColdServiceSpeed changed,void *speed_context)
{
    const TheronV1SceneColdBootstrap *receipt=theron_v1_boot_cold_bootstrap(profile);
    TheronV1SceneColdMappedBus bus;
    static const uint8_t prefix[]={0x73,0x00,0x20,0x01,0x20,0x0f,0x00,
        0x73,0x00,0x20,0x00,0x27,0x80,0x00,0x62};
    if (!out || !receipt || !storage || !storage->read_other || !storage->write_other ||
        !mpr || mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x80 || mpr[7]!=0 ||
        !cpu || cpu->pc!=0x4002 || (cpu->p&0x28u) || !display || !display->device ||
        !display->scan.active || display->scan.line_started || display->vblank_phase ||
        !vce || !control || !audio || !scan || !changed || phase>=THERON_MASTER_TICKS_PER_LINE ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        !theron_v1_scene_cold_bus_bind(&bus,storage,mpr,false)) return false;
    const char *id=receipt->track02_md5;
    bus.jp_font=profile->native_jp_font;
    if ((strcmp(id,THERON_TRACK02_MD5_JP_BIN) && strcmp(id,THERON_TRACK02_MD5_JP_ISO) &&
         strcmp(id,THERON_TRACK02_MD5_US_BIN) && strcmp(id,THERON_TRACK02_MD5_US_ISO)) ||
        memcmp(receipt->bytes+2u,prefix,sizeof prefix) ||
        memcmp(storage->cd_ram+24u*8192u+2u,prefix,sizeof prefix)) return false;
    /* Authenticate live instruction bytes. No other bank or RAM is changed. */
    TheronV1AdpcmSchedule probe=*audio;
    if (theron_v1_adpcm_schedule_advance(&probe,0)!=THERON_V1_ADPCM_ADVANCE_OK) return false;
    *out=(TheronV1NativeColdStage2){0};
    TheronV1NativeColdRuntime *r=&out->runtime;
    bus.storage.read_other=theron_v1_scene_physical_video_io_read;
    bus.storage.write_other=theron_v1_scene_physical_video_io_write;
    bus.storage.other_context=&r->video;
    /* The older host bind accepts $40FA only. This entry owns the separately
     * verified $4002 path and uses the same bus and live CPU representation. */
    r->host=(TheronV1SceneColdHost){.bus=bus,.cpu=*cpu,.bound=true};
    if (!theron_v1_scene_physical_video_io_bind(&r->video,&r->host.bus,
            display,vce,control,storage->read_other,storage->write_other,storage->other_context) ||
        !theron_v1_host_line_clock_bind(&r->line,display,control,phase,lines,scan,scan_context) ||
        !theron_v1_host_audio_clock_bind(&r->audio,&r->line,audio) ||
        !theron_v1_cold_line_bridge_bind(&r->cold,&r->host,&r->line) ||
        !theron_v1_cold_audio_execution_bind(&r->execution,&r->cold,&r->audio) ||
        !theron_v1_cold_start_bind(&r->startup,&r->execution,speed,changed,speed_context) ||
        !theron_v1_cold_stage2_timed_bind(&out->stage2,&r->host,&r->audio)) {
        *out=(TheronV1NativeColdStage2){0}; return false;
    }
    r->scan_callback=scan; r->scan_context=scan_context; r->bound=true;
    return true;
}
