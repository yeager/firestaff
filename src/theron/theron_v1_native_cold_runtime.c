#include "theron_v1_native_cold_runtime.h"
#include "theron_v1_boot.h"
#include "theron_v1_scene_cold_boot_init.h"
#include "theron_v1_track02.h"
#include <string.h>

static const TheronV1SceneColdBootstrap *bootstrap(const Theron_V1_BootProfile *profile)
{
    const TheronV1SceneColdBootstrap *b=theron_v1_boot_cold_bootstrap(profile);
    if (!b) return NULL;
    const char *id=b->track02_md5;
    if (strcmp(id,THERON_TRACK02_MD5_JP_BIN) && strcmp(id,THERON_TRACK02_MD5_JP_ISO) &&
        strcmp(id,THERON_TRACK02_MD5_US_BIN) && strcmp(id,THERON_TRACK02_MD5_US_ISO)) return NULL;
    TheronV1SceneColdBootInit init;
    return theron_v1_scene_cold_boot_init(b->bytes+0xfau,
        THERON_SCENE_COLD_BOOT_INIT_CODE_BYTES,&init) ? b : NULL;
}

const char *theron_v1_native_cold_runtime_profile_status(const Theron_V1_BootProfile *profile)
{
    return bootstrap(profile) ? "bootstrap-verified machine-unbound" : "bootstrap-unavailable";
}

bool theron_v1_native_cold_runtime_bind(TheronV1NativeColdRuntime *out,
    const Theron_V1_BootProfile *profile,const TheronV1SceneColdBusStorage *storage,
    const uint8_t mpr[8],const TheronV1ColdCpu *cpu,TheronV1VdcDisplayClock *display,
    TheronV1VcePalettePorts *vce,uint8_t *control,TheronV1AdpcmSchedule *audio,
    uint16_t phase,uint64_t lines,TheronV1HostScanCallback scan,void *scan_context,
    TheronV1CpuClockSpeed speed,TheronColdServiceSpeed changed,void *speed_context)
{
    const TheronV1SceneColdBootstrap *b=bootstrap(profile);
    if (!out || !b || !storage || !storage->read_other || !storage->write_other ||
        !mpr || mpr[0]!=0xff || mpr[1]!=0xf8 || mpr[2]!=0x80 ||
        !cpu || cpu->pc!=0x40fa || (cpu->p&0x20u) || !display ||
        !display->device || !display->scan.active || display->scan.line_started ||
        display->vblank_phase || !vce || !control || !audio || !scan ||
        phase>=THERON_MASTER_TICKS_PER_LINE || !changed ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return false;
    TheronV1AdpcmSchedule audio_probe=*audio;
    if (theron_v1_adpcm_schedule_advance(&audio_probe,0)!=THERON_V1_ADPCM_ADVANCE_OK)
        return false;
    TheronV1SceneColdMappedBus bus;
    if (!theron_v1_scene_cold_bus_bind(&bus,storage,mpr,false)) return false;
    bus.jp_font=profile->native_jp_font;
    /* This entry is the alternate $40FA path. Preserve live CD RAM and
     * authenticate only the instruction window about to execute. */
    if (memcmp(storage->cd_ram+24u*8192u+0xfau,b->bytes+0xfau,
            THERON_SCENE_COLD_BOOT_INIT_CODE_BYTES)) return false;
    /* The bus's device callbacks are redirected to the live video owner.
     * Its fallback retains the caller's CD and other I/O handlers. */
    bus.storage.read_other=theron_v1_scene_physical_video_io_read;
    bus.storage.write_other=theron_v1_scene_physical_video_io_write;
    bus.storage.other_context=&out->video;
    *out=(TheronV1NativeColdRuntime){0};
    if (!theron_v1_scene_cold_host_bind(&out->host,&bus,cpu) ||
        !theron_v1_scene_physical_video_io_bind(&out->video,&out->host.bus,
            display,vce,control,storage->read_other,storage->write_other,storage->other_context) ||
        !theron_v1_host_line_clock_bind(&out->line,display,control,phase,lines,scan,scan_context) ||
        !theron_v1_host_audio_clock_bind(&out->audio,&out->line,audio) ||
        !theron_v1_cold_line_bridge_bind(&out->cold,&out->host,&out->line) ||
        !theron_v1_cold_audio_execution_bind(&out->execution,&out->cold,&out->audio) ||
        !theron_v1_cold_start_bind(&out->startup,&out->execution,speed,changed,speed_context)) {
        *out=(TheronV1NativeColdRuntime){0};
        return false;
    }
    out->scan_callback=scan;
    out->scan_context=scan_context;
    out->bound=true;
    return true;
}

static void restore_scan_callback(TheronV1NativeColdRuntime *r)
{
    r->line.callback=r->scan_callback;
    r->line.context=r->scan_context;
}

bool theron_v1_native_cold_runtime_scanout_begin(TheronV1NativeColdRuntime *r,
    const TheronV1HostScanout *input)
{
    if (!r || !r->bound || !input || r->scanout.active ||
        r->line.busy || r->startup.busy || input->vce!=r->video.vce ||
        input->vce_control!=r->video.vce_control ||
        r->line.callback!=r->scan_callback || r->line.context!=r->scan_context)
        return false;
    r->line.callback=theron_v1_incremental_scanout_event;
    r->line.context=&r->scanout;
    if (!theron_v1_incremental_scanout_begin(&r->scanout,input,&r->line,
            r->scan_callback,r->scan_context)) {
        restore_scan_callback(r);
        return false;
    }
    return true;
}

bool theron_v1_native_cold_runtime_scanout_finish(TheronV1NativeColdRuntime *r)
{
    if (!r || !r->bound || r->startup.busy ||
        !theron_v1_incremental_scanout_finish(&r->scanout)) return false;
    restore_scan_callback(r);
    return true;
}

bool theron_v1_native_cold_runtime_scanout_abort(TheronV1NativeColdRuntime *r)
{
    if (!r || !r->bound || !r->scanout.active || r->startup.busy ||
        !theron_v1_incremental_scanout_abort(&r->scanout)) return false;
    restore_scan_callback(r);
    return true;
}

bool theron_v1_native_cold_runtime_next_frame(TheronV1NativeColdRuntime *r)
{
    return r && r->bound && !r->scanout.active &&
        theron_v1_cold_start_next_frame(&r->startup);
}

static bool cd_read(void *context,uint32_t physical,uint8_t *value)
{
    TheronV1NativeColdRuntime *r=context;
    if (!r || !r->cd || !value) return false;
    if (physical==0x1ff803u) {
        uint8_t other,cd;
        /* The fallback supplies independently owned ADPCM/CDDA/subchannel
         * status. A failed read must not manufacture those bits. */
        if (!r->cd_read_fallback ||
            !r->cd_read_fallback(r->cd_fallback_context,physical,&other) ||
            !theron_v1_cd_drive_read(r->cd,physical,&cd)) return false;
        *value=(uint8_t)((other&~0x72u)|(cd&0x72u));
        return true;
    }
    if (physical==0x1ff8c1u || physical==0x1ff8c2u || physical==0x1ff8c3u ||
        physical==0x1ff8c5u || physical==0x1ff8c6u || physical==0x1ff8c7u)
        return theron_v1_cd_drive_read(r->cd,physical,value);
    if (physical==0x1ff807u)
        return theron_v1_cd_drive_read(r->cd,physical,value);
    if (physical==0x1ff800u || physical==0x1ff801u ||
        physical==0x1ff802u || physical==0x1ff804u || physical==0x1ff808u)
        return theron_v1_cd_drive_read(r->cd,physical,value);
    return r->cd_read_fallback &&
        r->cd_read_fallback(r->cd_fallback_context,physical,value);
}
static bool cd_write(void *context,uint32_t physical,uint8_t value)
{
    TheronV1NativeColdRuntime *r=context;
    if (!r || !r->cd) return false;
    if (physical==0x1ff800u || physical==0x1ff801u ||
        physical==0x1ff802u || physical==0x1ff804u)
        return theron_v1_cd_drive_write(r->cd,physical,value);
    return r->cd_write_fallback &&
        r->cd_write_fallback(r->cd_fallback_context,physical,value);
}
bool theron_v1_native_cold_runtime_attach_cd(TheronV1NativeColdRuntime *r,
    TheronV1CdDrive *cd)
{
    if (!r || !r->bound || r->cd || r->pad_attached || r->video.cold!=&r->host.bus ||
        r->line.busy || r->audio.busy || r->startup.busy ||
        !theron_v1_host_line_clock_attach_cd(&r->line,cd)) return false;
    r->cd=cd;
    r->cd_read_fallback=r->video.read_fallback;
    r->cd_write_fallback=r->video.write_fallback;
    r->cd_fallback_context=r->video.fallback_context;
    r->video.read_fallback=cd_read;
    r->video.write_fallback=cd_write;
    r->video.fallback_context=r;
    return true;
}
bool theron_v1_native_cold_runtime_attach_pad(TheronV1NativeColdRuntime *r)
{
    if (!r || !r->bound || r->pad_attached || r->video.cold!=&r->host.bus ||
        r->host.bus.storage.read_other!=theron_v1_scene_physical_video_io_read ||
        r->host.bus.storage.write_other!=theron_v1_scene_physical_video_io_write ||
        r->host.bus.storage.other_context!=&r->video ||
        r->video.read_fallback==theron_v1_scene_physical_pad_read ||
        r->video.write_fallback==theron_v1_scene_physical_pad_write ||
        r->line.busy || r->audio.busy || r->cold.busy || r->startup.busy ||
        r->execution.busy || r->cold.pending_master) return false;
    theron_v1_scene_physical_pad_bind(&r->pad,0,r->video.read_fallback,
        r->video.write_fallback,r->video.fallback_context);
    r->video.read_fallback=theron_v1_scene_physical_pad_read;
    r->video.write_fallback=theron_v1_scene_physical_pad_write;
    r->video.fallback_context=&r->pad;
    r->pad_attached=true;
    return true;
}
TheronV1ScenePhysicalPad *theron_v1_native_cold_runtime_pad(TheronV1NativeColdRuntime *r)
{
    return r && r->bound && r->pad_attached && r->video.fallback_context==&r->pad &&
        r->video.read_fallback==theron_v1_scene_physical_pad_read &&
        r->video.write_fallback==theron_v1_scene_physical_pad_write ? &r->pad : NULL;
}
bool theron_v1_native_cold_runtime_set_mouse(TheronV1NativeColdRuntime *r,bool enabled)
{
    TheronV1ScenePhysicalPad *pad=theron_v1_native_cold_runtime_pad(r);
    if (!pad || r->line.busy || r->audio.busy || r->cold.busy ||
        r->startup.busy || r->execution.busy || r->cold.pending_master) return false;
    if (enabled)
        return theron_v1_scene_physical_pad_enable_master_mouse(pad,
            &r->line.master.elapsed_master);
    theron_v1_scene_physical_pad_disable_mouse(pad);
    return true;
}
TheronV1CpuIrqSample theron_v1_native_cold_runtime_cd_irq_sample(
    const TheronV1NativeColdRuntime *r,TheronV1CpuIrqSample sample)
{
    if (r && r->bound && theron_v1_cd_drive_irq_pending(r->cd))
        sample.pending|=1u;
    return sample;
}
