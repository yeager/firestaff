#include "theron_v1_host_line_clock.h"

static void boundary_marker(void *context,uint64_t line,uint64_t offset)
{
    (void)context; (void)line; (void)offset;
}

bool theron_v1_host_line_clock_bind(TheronV1HostLineClock *owner,
    TheronV1VdcDisplayClock *display,const uint8_t *vce_control,
    uint16_t phase,uint64_t completed_lines,TheronV1HostScanCallback callback,
    void *context)
{
    TheronV1HostLineClock result={0};
    if (!owner || !display || !display->device || !display->scan.active ||
        display->scan.line_started || display->vblank_phase || !vce_control ||
        !callback || !theron_v1_master_scan_init(&result.master,phase,completed_lines))
        return false;
    result.display=display; result.vce_control=vce_control;
    result.callback=callback; result.context=context; result.bound=true;
    *owner=result;
    return true;
}

bool theron_v1_host_line_clock_attach_cd(TheronV1HostLineClock *o,TheronV1CdDrive *cd)
{
    if (!o || !o->bound || o->busy || o->faulted || o->between_frames ||
        o->cd || !cd || !cd->bound || cd->unsupported ||
        cd->now!=o->master.elapsed_master) return false;
    o->cd=cd; return true;
}

bool theron_v1_host_line_clock_attach_timer(TheronV1HostLineClock *o,TheronV1HucTimer *timer)
{
    if (!o || !o->bound || o->busy || o->faulted || o->between_frames ||
        o->timer || !timer || !timer->initialized || !timer->divider ||
        timer->divider>3072u) return false;
    o->timer=timer;
    return true;
}

bool theron_v1_host_line_clock_attach_adpcm_dma(TheronV1HostLineClock *o,TheronV1AdpcmDma *d)
{
    if (!o || !o->bound || o->busy || o->faulted || o->between_frames ||
        o->adpcm_dma || !o->cd || !d || !d->bound ||
        o->cd->now!=o->master.elapsed_master) return false;
    o->adpcm_dma=d; return true;
}

bool theron_v1_host_line_clock_can_advance(const TheronV1HostLineClock *o,
    uint64_t ticks,uint64_t budget)
{
    if (!o || !o->bound || o->busy || o->faulted || o->between_frames ||
        !o->display || !o->display->device || !o->display->scan.active ||
        o->display->scan.line_started || o->display->vblank_phase ||
        !o->vce_control || !o->callback || !o->master.initialized ||
        (o->timer && (!o->timer->initialized || !o->timer->divider ||
         o->timer->divider>3072u)) ||
        o->master.advancing || o->master.phase>=THERON_MASTER_TICKS_PER_LINE ||
        ticks>UINT64_MAX-o->master.elapsed_master ||
        (o->cd && (!o->cd->bound || o->cd->unsupported ||
          o->cd->now!=o->master.elapsed_master ||
          ticks>UINT64_MAX-o->cd->now ||
          (o->cd->sector_pending && UINT64_MAX-o->cd->now-ticks <
           UINT64_C(2048)*UINT64_C(236250000)/(UINT64_C(11)*126000u))))) return false;
    uint64_t lines=ticks/THERON_MASTER_TICKS_PER_LINE;
    unsigned tail=(unsigned)(ticks%THERON_MASTER_TICKS_PER_LINE)+o->master.phase;
    if (tail>=THERON_MASTER_TICKS_PER_LINE) ++lines;
    return lines<=budget && lines<=UINT64_MAX-o->master.completed_lines;
}

TheronV1HostLineClockResult theron_v1_host_line_clock_advance(
    TheronV1HostLineClock *o,uint64_t ticks,uint64_t budget,uint64_t *consumed)
{
    if (!consumed) return THERON_HOST_LINE_CLOCK_INVALID;
    *consumed=0;
    if (!theron_v1_host_line_clock_can_advance(o,ticks,budget))
        return THERON_HOST_LINE_CLOCK_INVALID;

    o->busy=true;
    uint64_t left=ticks;
    while (left) {
        uint64_t distance=THERON_MASTER_TICKS_PER_LINE-o->master.phase;
        uint64_t part=left<distance ? left : distance;
        if (o->adpcm_dma) {
            uint64_t now=o->master.elapsed_master;
            if (!theron_v1_cd_drive_advance(o->cd,0) ||
                !theron_v1_adpcm_dma_sync(o->adpcm_dma,o->cd,now)) {
                o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
            }
            uint64_t next=theron_v1_adpcm_dma_next_event(o->adpcm_dma);
            if (o->cd->sector_pending && o->cd->sector_due<next) next=o->cd->sector_due;
            if (o->cd->ack_pending && o->cd->ack_due<next) next=o->cd->ack_due;
            if (next>now && next-now<part) part=next-now;
        }
        if (o->display->device->dma.running &&
            !theron_v1_vdc_display_dma_advance(o->display,part,*o->vce_control)) {
            o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
        }
        /* Deliver CD events through this boundary before any scan callback
         * can observe the device. CPU accesses occur at the caller's
         * instruction boundary, as in the existing clock contract. */
        if (o->cd && !theron_v1_cd_drive_advance(o->cd,part)) {
            o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
        }
        if (o->adpcm_dma &&
            !theron_v1_adpcm_dma_sync(o->adpcm_dma,o->cd,o->master.elapsed_master+part)) {
            o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
        }
        if (o->timer && !theron_v1_huc_timer_advance(o->timer,part)) {
            o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
        }
        if (!theron_v1_master_scan_advance(&o->master,part,1,boundary_marker,NULL)) {
            o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
        }
        *consumed+=part; left-=part;
        if (part==distance) {
            TheronV1HostScanStep step=theron_v1_host_scan_line(o->display,
                o->vce_control,o->callback,o->context);
            if (step==THERON_HOST_SCAN_STEP_INVALID) {
                o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
            }
            if (step==THERON_HOST_SCAN_STEP_WRAPPED) {
                o->between_frames=true; o->busy=false;
                return THERON_HOST_LINE_CLOCK_FRAME;
            }
        }
    }
    o->busy=false;
    return THERON_HOST_LINE_CLOCK_ADVANCED;
}

TheronV1HostLineClockResult theron_v1_host_line_clock_advance_cpu(
    TheronV1HostLineClock *o,uint64_t cycles,TheronV1CpuClockSpeed speed,
    uint64_t budget,uint64_t *consumed)
{
    if (!consumed) return THERON_HOST_LINE_CLOCK_INVALID;
    *consumed=0;
    unsigned ratio;
    if (speed==THERON_CPU_CLOCK_HIGH) ratio=3;
    else if (speed==THERON_CPU_CLOCK_LOW) ratio=12;
    else return THERON_HOST_LINE_CLOCK_INVALID;
    if (cycles>UINT64_MAX/ratio) return THERON_HOST_LINE_CLOCK_INVALID;
    return theron_v1_host_line_clock_advance(o,cycles*ratio,budget,consumed);
}

bool theron_v1_host_line_clock_next_frame(TheronV1HostLineClock *o)
{
    if (!o || !o->bound || o->busy || o->faulted || !o->between_frames ||
        !o->display || !o->display->device ||
        !theron_v1_vdc_display_frame_begin(o->display,o->display->device))
        return false;
    o->between_frames=false;
    return true;
}
