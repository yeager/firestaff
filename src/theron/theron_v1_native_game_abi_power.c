#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_track02.h"
#include <string.h>

/* The source CD_READ resolver uses the selected Track 02 directory
 * address as its base ($2274..$2276). The direct boot replaces the
 * firmware's preceding GET DIRECTORY operation with the bound disc TOC.
 * Paired $4002 captures match Track 02 INDEX 01 for both regions. */
static bool track02_base(const TheronV1CdDrive *drive,uint32_t *lba)
{
    if (!drive || !drive->bound || !lba || drive->toc.count>THERON_CD_DRIVE_TRACKS)
        return false;
    bool found=false;
    for (unsigned i=0;i<drive->toc.count;i++) {
        const TheronV1CdTocTrack *t=&drive->toc.tracks[i];
        if (t->number!=2u) continue;
        if (found || !(t->control&4u) || t->start_lba>0xffffffu) return false;
        *lba=t->start_lba; found=true;
    }
    return found;
}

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
    /* This projection is only legal before power-on has established any
     * RAM. Never discard tracked live writes or replace another owner. */
    static const TheronV1ColdMemoryValidity empty={0};
    if (p->bus.validity!=&p->validity ||
        memcmp(&p->validity,&empty,sizeof empty)) return false;
    uint32_t base;
    if (!track02_base(p->line.cd,&base)) return false;
    bool jp=!strcmp(receipt->track02_md5,THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(receipt->track02_md5,THERON_TRACK02_MD5_JP_ISO) ||
        !strcmp(receipt->track02_md5,THERON_TRACK02_MD5_JP_REV1_ISO);
    /* $4002 captures report VDC display counters 221 (US) and 228 (JP).
     * The latched geometry must be rebuilt after programming the registers. */
    unsigned counter=jp ? 228u : 221u;
    /* Direct $4002 projection supplies its own validity owner. The
     * reset/handoff path never enters this function. */
    p->bus.validity=NULL;
    if (!theron_v1_native_game_abi_init(&p->bus,&p->cpu,valid,profile)) {
        if (!p->bus.validity) p->bus.validity=&p->validity;
        return false;
    }
    for (unsigned i=0;i<3;i++)
        if (!theron_v1_scene_cold_bus_write(&p->bus,(uint16_t)(0x2274u+i),
            (uint8_t)(base>>(16u-8u*i)))) return false;
    /* $E7D7 clears the CD IRQ busy flag on completion. The direct
     * entry has no outstanding command. */
    if (!theron_v1_scene_cold_bus_write(&p->bus,0x22a4,0) ||
        !theron_v1_scene_cold_bus_write(&p->bus,0x2248,0)) return false;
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
