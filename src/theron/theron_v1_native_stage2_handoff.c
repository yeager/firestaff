#include "theron_v1_native_stage2_handoff.h"

bool theron_v1_native_stage2_handoff(TheronV1NativeColdStage2 *out,
    const Theron_V1_BootProfile *profile,const TheronV1SceneColdMappedBus *bus,
    const TheronV1ColdCpu *cpu,const TheronV1SceneColdBusStorage *raw,
    const TheronV1ScenePhysicalPad *pad,
    TheronV1HostAudioClockBridge *clock,TheronV1VcePalettePorts *vce,uint8_t *control,
    TheronColdServiceSpeed changed,void *context,TheronV1CpuClockSpeed speed)
{
    if (!out || !bus || !bus->bound || !cpu || cpu->pc!=0x4002 || !raw || !pad ||
        !control || !clock || !clock->line || clock->line->vce_control!=control || !clock->audio || clock->busy || clock->faulted ||
        !theron_v1_host_line_clock_can_advance(clock->line,0,0) ||
        clock->line->callback==theron_v1_incremental_scanout_event ||
        !clock->line->cd || !clock->line->cd->bound ||
        clock->line->cd->now!=clock->line->master.elapsed_master ||
        raw->main_ram!=bus->storage.main_ram || raw->main_size!=bus->storage.main_size ||
        raw->cd_ram!=bus->storage.cd_ram || raw->cd_size!=bus->storage.cd_size ||
        raw->backup_ram!=bus->storage.backup_ram || raw->backup_size!=bus->storage.backup_size ||
        raw->system_rom!=bus->storage.system_rom || raw->rom_size!=bus->storage.rom_size)
        return false;
    TheronV1HostLineClock *old=clock->line;
    if (!theron_v1_native_cold_stage2_bind(out,profile,raw,bus->mpr,cpu,old->display,
        vce,control,clock->audio,old->master.phase,
        old->master.completed_lines,old->callback,old->context,speed,changed,context))
        return false;
    TheronV1NativeColdRuntime *runtime=&out->runtime;
    runtime->host.bus.backup_enabled=bus->backup_enabled;
    runtime->host.bus.backup_committed=bus->backup_committed;
    runtime->host.bus.backup_dirty=bus->backup_dirty;
    runtime->host.bus.backup_accepted=bus->backup_accepted;
    runtime->host.bus.backup_accept=bus->backup_accept;
    runtime->host.bus.validity=bus->validity;
    runtime->host.bus.cd_power_initialized=bus->cd_power_initialized;
    runtime->line.master.elapsed_master=old->master.elapsed_master;
    if (!theron_v1_native_cold_runtime_attach_cd(runtime,old->cd) ||
        (old->timer && !theron_v1_host_line_clock_attach_timer(&runtime->line,old->timer)) ||
        (old->adpcm_dma && !theron_v1_host_line_clock_attach_adpcm_dma(&runtime->line,old->adpcm_dma)) ||
        !theron_v1_native_cold_runtime_attach_pad(runtime)) {
        *out=(TheronV1NativeColdStage2){0}; return false;
    }
    /* Transfer the complete peripheral state. The new runtime owns the
     * I/O fallback, while the host's sampling callback remains attached. */
    TheronColdBusReadOther pad_read=runtime->pad.read_fallback;
    TheronColdBusWriteOther pad_write=runtime->pad.write_fallback;
    void *pad_context=runtime->pad.fallback_context;
    runtime->pad=*pad;
    runtime->pad.read_fallback=pad_read;
    runtime->pad.write_fallback=pad_write;
    runtime->pad.fallback_context=pad_context;
    if (!theron_v1_scene_physical_pad_rebind_master_mouse(&runtime->pad,
            &old->master.elapsed_master,&runtime->line.master.elapsed_master)) {
        *out=(TheronV1NativeColdStage2){0}; return false;
    }
    old->bound=false;
    clock->faulted=true;
    return true;
}
