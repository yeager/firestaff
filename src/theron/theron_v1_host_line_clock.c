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
        ((o->display->scan.line_started || o->display->vblank_phase) &&
         !(o->vblank_stage &&
           o->display->scan.line_started &&
           o->display->vblank_phase==(o->vblank_stage==3?0u:o->vblank_stage))) ||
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

/* PCE Fast vdc.c line_leadin1. This is measured in CPU cycles at
 * high speed. Convert to master ticks independently of CPU speed. */
static bool draw_phase(const TheronV1HostLineClock *o,uint16_t *phase)
{
    const uint16_t *r=o->display->device->ports.registers;
    int hds=(r[10]>>8u)&0x7f, hdw=r[11]&0x7f, hde=(r[11]>>8u)&0x7f;
    int magical=((hds+hdw+1+hde+2)&~1)-(hdw+1);
    int cycles=magical*8-2;
    unsigned control=*o->vce_control;
    unsigned dot=(control&2u)?2u:(control&1u);
    if (dot==0) cycles=4*cycles/3;
    else if (dot==2) cycles=2*cycles/3;
    if (cycles<0) cycles=0;
    if (cycles*3>=THERON_MASTER_TICKS_PER_LINE) return false;
    *phase=(uint16_t)(cycles*3);
    return true;
}

static bool emit_draw(TheronV1HostLineClock *o)
{
    if (!theron_v1_vdc_display_latch_background(o->display)) return false;
    o->draw_pending=false;
    return o->callback(o->context,THERON_HOST_SCAN_DRAW,0,0);
}

/* VBlank status is sampled after the horizontal lead-in, with IRQ1
 * asserted two high-speed CPU cycles later. PCE Fast vdc.c lines
 * 1015-1025. SAT DMA begins at line start, as in line_begin_control. */
static bool begin_vblank(TheronV1HostLineClock *o,uint16_t phase)
{
    TheronV1VdcDisplayClock *d=o->display;
    unsigned line=d->scan.line;
    if (phase+6u>=THERON_MASTER_TICKS_PER_LINE ||
        !o->callback(o->context,THERON_HOST_SCAN_BEFORE_LINE,line,0))
        return false;
    int event=theron_v1_vdc_display_line_begin_control(d,*o->vce_control);
    if (event<0 || !(event&THERON_V1_SCAN_VBLANK) ||
        !o->callback(o->context,THERON_HOST_SCAN_LINE_STARTED,line,event))
        return false;
    o->vblank_line=line; o->vblank_event=event;
    o->vblank_stage=1; o->vblank_commit_phase=(uint16_t)(phase+6u);
    o->draw_phase=phase; o->draw_pending=true;
    return true;
}

static bool sample_vblank(TheronV1HostLineClock *o)
{
    if (!theron_v1_vdc_display_vblank_sample(o->display) ||
        !o->callback(o->context,THERON_HOST_SCAN_VBLANK_SAMPLED,
            o->vblank_line,o->vblank_event)) return false;
    o->vblank_stage=2;
    return true;
}

static bool commit_vblank(TheronV1HostLineClock *o)
{
    if (!theron_v1_vdc_display_vblank_commit(o->display) ||
        !o->callback(o->context,THERON_HOST_SCAN_VBLANK_COMMITTED,
            o->vblank_line,o->vblank_event)) return false;
    o->vblank_stage=3;
    return true;
}

static TheronV1HostScanStep end_vblank(TheronV1HostLineClock *o)
{
    if (!o->callback(o->context,THERON_HOST_SCAN_BEFORE_LINE_END,
            o->vblank_line,o->vblank_event)) return THERON_HOST_SCAN_STEP_INVALID;
    int event=theron_v1_vdc_display_line_end(o->display,*o->vce_control);
    if (event<0 || ((event&THERON_V1_SCAN_SAT_IRQ) &&
        !o->callback(o->context,THERON_HOST_SCAN_SAT_IRQ,o->vblank_line,event)))
        return THERON_HOST_SCAN_STEP_INVALID;
    o->vblank_stage=0;
    return o->display->scan.active ? THERON_HOST_SCAN_STEP_MORE :
        THERON_HOST_SCAN_STEP_WRAPPED;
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
        if (o->draw_pending || o->vblank_stage==1 ||
            o->display->background_latch_pending) {
            if (o->draw_phase<=o->master.phase) {
                o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
            }
            unsigned until_draw=o->draw_phase-o->master.phase;
            if (until_draw<part) part=until_draw;
        }
        if (o->vblank_stage==2) {
            if (o->vblank_commit_phase<=o->master.phase) {
                o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
            }
            unsigned until_commit=o->vblank_commit_phase-o->master.phase;
            if (until_commit<part) part=until_commit;
        }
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
        if ((o->draw_pending || o->vblank_stage==1 ||
             o->display->background_latch_pending) &&
            o->master.phase==o->draw_phase) {
            if (!theron_v1_vdc_display_latch_background(o->display) ||
                (o->draw_pending && !emit_draw(o)) ||
                (o->vblank_stage==1 && !sample_vblank(o))) {
                o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
            }
        }
        if (o->vblank_stage==2 && o->master.phase==o->vblank_commit_phase &&
            !commit_vblank(o)) {
            o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
        }
        if (part==distance) {
            if (o->vblank_stage) {
                if (o->vblank_stage!=3 || end_vblank(o)==THERON_HOST_SCAN_STEP_INVALID) {
                    o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
                }
                /* Start the following line at this same physical boundary. */
            }
            uint16_t phase=0;
            if (o->draw_phase_enabled && !draw_phase(o,&phase)) {
                o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
            }
            /* The synchronous API remains unchanged. A wrapping VBlank
             * line uses it too, since frame publication requires phase zero. */
            bool phased=o->draw_phase_enabled &&
                o->display->scan.display_counter==o->display->scan.vblank_counter &&
                o->display->scan.line<261u;
            if (phased) {
                if (!begin_vblank(o,phase)) {
                    o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
                }
                continue;
            }
            o->display->defer_background_latch=o->draw_phase_enabled;
            TheronV1HostScanStep step=theron_v1_host_scan_line(o->display,
                o->vce_control,o->callback,o->context);
            o->display->defer_background_latch=false;
            if (step==THERON_HOST_SCAN_STEP_INVALID) {
                o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
            }
            if (o->draw_phase_enabled) {
                o->draw_phase=phase;
                o->draw_pending=true;
                /* Finish a final active line before the frame is published.
                 * Unusual timings can put a visible row on the wrapping line. */
                if ((!phase || step==THERON_HOST_SCAN_STEP_WRAPPED) && !emit_draw(o)) {
                    o->faulted=true; o->busy=false; return THERON_HOST_LINE_CLOCK_FAILED;
                }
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
