#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_track02.h"
#include <string.h>

bool theron_v1_native_game_abi_power_init(TheronV1NativePowerOn *p,
    TheronV1ColdMemoryValidity *valid,const Theron_V1_BootProfile *profile,
    uint16_t phase,uint8_t mask)
{
    const TheronV1SceneColdBootstrap *receipt=theron_v1_boot_cold_bootstrap(profile);
    if (!p || !p->bound || p->handed_off || !valid || !receipt ||
        p->cpu.pc!=0xe0f3 || !p->reset.bound || p->reset.busy ||
        p->reset.pending_master || p->audio.busy || p->audio.faulted ||
        p->scanout.active || p->line.busy || p->line.faulted ||
        p->line.between_frames || p->line.master.elapsed_master ||
        p->line.master.completed_lines || p->line.master.phase ||
        !p->line.cd || p->line.cd->now || p->line.cd->phase!=THERON_CD_BUS_FREE ||
        !p->line.display || !p->line.display->device ||
        p->line.display->scan.line_started || p->line.display->vblank_phase ||
        p->line.display->status || p->line.display->irq_asserted ||
        (p->line.timer && (p->line.timer->enabled || p->line.timer->irq_pending)) ||
        phase>=THERON_MASTER_TICKS_PER_LINE || mask>7u) return false;
    bool jp=!strcmp(receipt->track02_md5,THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(receipt->track02_md5,THERON_TRACK02_MD5_JP_ISO) ||
        !strcmp(receipt->track02_md5,THERON_TRACK02_MD5_JP_REV1_ISO);
    /* $4002 captures report VDC display counters 221 (US) and 228 (JP).
     * The latched geometry must be rebuilt after programming the registers. */
    unsigned counter=jp ? 228u : 221u;
    if (!theron_v1_native_game_abi_init(&p->bus,&p->cpu,valid,profile))
        return false;
    TheronV1VdcDisplayClock *display=p->line.display;
    if (!theron_v1_vdc_device_mark_unavailable(display->device,0,
        THERON_V1_VDC_VRAM_WORDS)) return false;
    display->scan.active=false;
    if (!theron_v1_vdc_display_frame_begin(display,display->device)) return false;
    display->scan.line=counter;
    display->scan.display_counter=counter;
    if (!theron_v1_master_scan_init(&p->line.master,phase,counter)) return false;
    p->irq_disable_mask=mask;
    p->reset.speed=THERON_CPU_CLOCK_HIGH;
    p->reset.bound=false;
    TheronV1CpuIrqSample irq;
    return theron_v1_native_power_on_irq_sample(p,p->cpu.p,&irq) &&
        !theron_v1_cpu_irq_vector(irq);
}
