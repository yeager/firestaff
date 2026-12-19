#include "theron_v1_vdc_display_clock.h"
#include "theron_v1_vdc_sprites.h"

/* PCE Fast DrawSprites counts 16-pixel SAT units, including those
 * horizontally off screen. A 32-pixel sprite consumes two units. */
static bool sprite_overflow(const Theron_V1_VdcDevice *d,unsigned row)
{
    static const unsigned height[4]={16,32,64,64};
    unsigned units=0;
    for (unsigned i=0;i<64u;++i) {
        const uint8_t *s=d->sat+i*8u;
        unsigned y=((unsigned)s[0]|((unsigned)s[1]<<8))&0x3ffu;
        unsigned flags=(unsigned)s[6]|((unsigned)s[7]<<8);
        int delta=(int)row-((int)y-0x40);
        if (delta<0 || (unsigned)delta>=height[(flags>>12)&3u]) continue;
        units+=(flags&0x100u)?2u:1u;
        if (units>16u) return true;
    }
    return false;
}

bool theron_v1_vdc_display_frame_begin(TheronV1VdcDisplayClock *clock,
    Theron_V1_VdcDevice *device)
{
    if (!clock || !device || clock->vblank_phase ||
        (clock->device && clock->device!=device)) return false;
    if (!theron_v1_vdc_scan_frame_begin(&clock->scan,device)) return false;
    clock->device=device;
    clock->dma_burst=true; /* VSync starts the non-display period. */
    return true;
}

/* PCE Fast CalcStartEnd, vdc.cpp. Only the difference between the
 * clipped endpoints affects sprite collision. */
static unsigned sprite_visible_width(const Theron_V1_VdcDevice *d, uint8_t control)
{
    static const unsigned pixels[3]={341,455,682};
    unsigned dot=(control&2u)?2u:(control&1u);
    unsigned hds=(d->ports.registers[10]>>8u)&0x7fu;
    unsigned hsw=d->ports.registers[10]&0x1fu;
    unsigned hdw=d->ports.registers[11]&0x7fu;
    unsigned hde=(d->ports.registers[11]>>8u)&0x7fu;
    unsigned start=(hds+1u)*8u, width=(hdw+1u)*8u;
    if (dot==1 && hds==5 && hde==6 && hdw==43 && hsw==2) start-=8;
    else if (dot==0 && hds==2 && hde==3 && hdw==33 && hsw==2) start-=4;
    else if (dot==1 && hds==4 && hde==4 && hdw==43 && hsw==9) start-=4;
    if (start>=pixels[dot]) return 8;
    return width>pixels[dot]-start ? pixels[dot]-start : width;
}

int theron_v1_vdc_display_line_begin_control(TheronV1VdcDisplayClock *clock,
    uint8_t vce_control)
{
    if (!clock || !clock->device || clock->vblank_phase || clock->background_latch_pending)
        return THERON_V1_SCAN_INVALID;
    int event=theron_v1_vdc_scan_line_begin(&clock->scan,clock->device);
    if (event>=0) {
        /* HDS latches BG_YOffset after the previous line's RCR advance.
         * At VDW entry RCRCount is zero and BYR is reloaded. Subsequent
         * display lines increment BG_YMoo. This line clock approximates
         * the hardware's horizontal latch at line start. */
        unsigned dc=clock->scan.display_counter;
        unsigned first=clock->scan.display_start_counter;
        if (dc==first) {
            /* PCE Fast latches burst mode at VDW entry before drawing
             * the first line. Later CR changes do not change this latch. */
            clock->dma_burst=!(clock->device->ports.registers[5]&0xc0u);
            if (!clock->dma_burst && clock->device->dma.started) {
                clock->device->dma.running=false;
                clock->device->dma.started=false;
                clock->device->dma.write_phase=false;
                clock->device->dma.master_remainder=0;
            }
        }
        if (!clock->dma_burst && dc>=first && dc-first<clock->scan.display_height) {
            Theron_V1_VdcDevice *d=clock->device;
            if (clock->defer_background_latch) {
                clock->background_latch_pending=true;
                clock->background_latch_first=dc==first;
            } else {
                if (dc==first) d->background_y_counter=d->ports.registers[8]&0x1ffu;
                else ++d->background_y_counter;
                clock->background_y_offset=(uint16_t)d->background_y_counter;
            }
        }
        /* PCE Fast samples RCR/CR at the start of this line, after
         * CPU work since the preceding boundary. */
        if (dc==first) {
            clock->raster_count=0;
            clock->raster_count_valid=true;
        }
        unsigned rcr=clock->device->ports.registers[6]&0x3ffu;
        if (clock->raster_count_valid && (clock->device->ports.registers[5]&4u) &&
            rcr>=0x40u && clock->raster_count==rcr-0x40u) {
            clock->status|=0x04u;
            clock->irq_asserted=true;
        }
        /* PCE Fast DrawSprites raises sprite-zero collision regardless of
         * sprite/background priority and even when the frame is skipped. */
        if (!clock->dma_burst && dc>=first && dc-first<clock->scan.display_height &&
            (clock->device->ports.registers[5]&0x41u)==0x41u) {
            Theron_V1_VdcDevice *d=clock->device;
            bool hit=false;
            if (!theron_v1_vdc_sprite_collision_checked(d->vram,d->sat,
                d->ports.registers[9],dc-first,sprite_visible_width(d,vce_control),
                d->unavailable_words ? d->unavailable : NULL,&hit))
                return THERON_V1_SCAN_INVALID;
            if (hit) { clock->status|=0x01u; clock->irq_asserted=true; }
        }
        /* Sprite overflow is generated during active sprite drawing,
         * even when the host does not render this frame. */
        if (!clock->dma_burst && dc>=first && dc-first<clock->scan.display_height &&
            (clock->device->ports.registers[5]&0x42u)==0x42u &&
            sprite_overflow(clock->device,dc-first)) {
            clock->status|=0x02u;
            clock->irq_asserted=true;
        }
        if (event & THERON_V1_SCAN_VBLANK) clock->vblank_phase=1;
    }
    return event;
}

bool theron_v1_vdc_display_latch_background(TheronV1VdcDisplayClock *clock)
{
    if (!clock || !clock->device) return false;
    if (!clock->background_latch_pending) return true;
    Theron_V1_VdcDevice *d=clock->device;
    /* PCE Fast vdc.c: BYR writes reload BG_YOffset on either byte.
     * At HDS the first display line reloads BYR, later lines increment
     * the live counter, including a value written during lead-in. */
    if (clock->background_latch_first)
        d->background_y_counter=d->ports.registers[8]&0x1ffu;
    else ++d->background_y_counter;
    clock->background_y_offset=(uint16_t)d->background_y_counter;
    clock->background_latch_pending=false;
    return true;
}

int theron_v1_vdc_display_line_begin(TheronV1VdcDisplayClock *clock)
{
    return theron_v1_vdc_display_line_begin_control(clock,0);
}

bool theron_v1_vdc_display_vblank_sample(TheronV1VdcDisplayClock *clock)
{
    if (!clock || !clock->device || !clock->scan.line_started ||
        clock->vblank_phase!=1) return false;
    if (clock->device->ports.registers[5]&0x08u) clock->status|=0x20u;
    clock->vblank_phase=2;
    return true;
}

bool theron_v1_vdc_display_vblank_commit(TheronV1VdcDisplayClock *clock)
{
    if (!clock || !clock->device || !clock->scan.line_started ||
        clock->vblank_phase!=2) return false;
    if (clock->status&0x20u) clock->irq_asserted=true;
    clock->vblank_phase=0;
    return true;
}

int theron_v1_vdc_display_line_end(TheronV1VdcDisplayClock *clock,uint8_t control)
{
    if (!clock || !clock->device || clock->vblank_phase)
        return THERON_V1_SCAN_INVALID;
    int event=theron_v1_vdc_scan_line_end(&clock->scan,clock->device,control);
    if (event>=0 && (event & THERON_V1_SCAN_SAT_IRQ)) {
        clock->status|=0x08u;
        clock->irq_asserted=true;
    }
    if (event>=0) {
        /* VBlankFL is capped at 261 by PCE Fast, independently of
         * the VDW interval. A tall VDW can still be fetching after
         * that interrupt. DMA becomes free only after VDW ends. */
        if (clock->scan.display_counter==
            clock->scan.display_start_counter+clock->scan.display_height)
            clock->dma_burst=true;
        /* RCRCount advances at line end. The next comparison belongs
         * to the next line's start, using the then-live registers. */
        if (clock->raster_count_valid) ++clock->raster_count;
    }
    return event;
}

bool theron_v1_vdc_display_dma_advance(TheronV1VdcDisplayClock *clock,
    uint64_t ticks,uint8_t control)
{
    static const unsigned ratio[4]={4,3,2,2};
    if (!clock || !clock->device) return false;
    Theron_V1_VdcDevice *vdc=clock->device;
    Theron_V1_VdcDma *dma=&vdc->dma;
    if (!dma->running || !clock->dma_burst || vdc->sat_dma.scanlines_to_completion)
        return true;
    unsigned period=2u*ratio[control&3u];
    uint64_t steps=ticks/period;
    unsigned tail=(unsigned)(ticks%period)+dma->master_remainder;
    steps+=tail/period;
    dma->master_remainder=tail%period;
    while (steps-- && dma->running) {
        dma->started=true;
        Theron_V1_VdcDmaStep result=theron_v1_vdc_device_dma_cycle(vdc);
        if (result==THERON_V1_DMA_INVALID) return false;
        if (result==THERON_V1_DMA_COMPLETE) {
            dma->started=false;
            dma->master_remainder=0;
            if (dma->irq_pending) {
                clock->status|=0x10u;
                clock->irq_asserted=true;
            }
        }
    }
    return true;
}

bool theron_v1_vdc_display_write(TheronV1VdcDisplayClock *clock,
    uint8_t port,uint8_t value)
{
    if (!clock || !clock->device || clock->device->ports.selected>=32u) return false;
    Theron_V1_VdcDevice *vdc=clock->device;
    if (vdc->ports.selected==2u && (port&3u)==3u &&
        vdc->ports.registers[0]<THERON_V1_VDC_VRAM_WORDS && vdc->dma.running) {
        if (!theron_v1_vdc_device_finish_dma(vdc)) return false;
        if (vdc->dma.irq_pending) {
            clock->status|=0x10u;
            clock->irq_asserted=true;
        }
    }
    (void)theron_v1_vdc_device_write(vdc,port,value,NULL);
    return true;
}

bool theron_v1_vdc_display_status_read(TheronV1VdcDisplayClock *clock,uint8_t *status)
{
    if (!clock || !clock->device || !status) return false;
    *status=clock->status;
    if (clock->status&0x08u) clock->device->sat_dma.irq_pending=false;
    if (clock->status&0x10u) clock->device->dma.irq_pending=false;
    clock->status=0;
    clock->irq_asserted=false;
    return true;
}

bool theron_v1_vdc_display_at_start(const TheronV1VdcDisplayClock *clock)
{
    if (!clock || !clock->device || clock->vblank_phase ||
        !clock->scan.active || !clock->scan.line_started || clock->dma_burst ||
        clock->scan.display_counter != clock->scan.display_start_counter ||
        clock->scan.display_start_counter + clock->scan.display_height !=
            clock->scan.vblank_counter ||
        !(clock->device->ports.registers[5] & 0xc0u))
        return false;
    /* The snapshot renderer currently reads VDW from the live register.
     * Reject a mid-frame change until it accepts the latched height. */
    return clock->scan.display_height ==
        (unsigned)((clock->device->ports.registers[0x0d] & 0x1ffu) + 1u);
}
