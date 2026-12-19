#include "theron_v1_vdc_display_clock.h"
#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_palette.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* PCE Fast caps VBlankFL at 261 but keeps drawing through VDW.
 * A request made in that overlap must not run as blanking DMA. */
static void tall_display_dma(void)
{
    static Theron_V1_VdcDevice vdc;
    TheronV1VdcDisplayClock clock={0};
    theron_v1_vdc_device_init(&vdc);
    vdc.ports.registers[5]=0x80;
    vdc.ports.registers[12]=0x0302;
    vdc.ports.registers[13]=299;
    vdc.ports.registers[14]=8;
    assert(theron_v1_vdc_display_frame_begin(&clock,&vdc));
    assert(clock.scan.vblank_counter==261);
    for (unsigned line=0;line<261;line++) {
        assert(theron_v1_vdc_display_line_begin(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    assert(!clock.dma_burst && clock.scan.display_counter==261);
    assert(theron_v1_vdc_display_line_begin(&clock)&THERON_V1_SCAN_VBLANK);
    assert(theron_v1_vdc_display_vblank_sample(&clock));
    assert(theron_v1_vdc_display_vblank_commit(&clock));
    theron_v1_vdc_dma_begin(&vdc.dma);
    assert(theron_v1_vdc_display_dma_advance(&clock,100,0));
    assert(vdc.dma.running && !vdc.dma.started && !clock.dma_burst);
    assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
}

static int begin_line(TheronV1VdcDisplayClock *clock)
{
    int event=theron_v1_vdc_display_line_begin(clock);
    assert(event>=0);
    if (event&THERON_V1_SCAN_VBLANK) {
        assert(theron_v1_vdc_display_vblank_sample(clock));
        assert(theron_v1_vdc_display_vblank_commit(clock));
    }
    return event;
}
/* Constructed SAT vectors exercise the PCE Fast DrawSprites unit limit.
 * No game data is represented by these hardware boundary cases. */
static void overflow_case(Theron_V1_VdcDevice *vdc, unsigned count,
    bool wide, uint16_t cr, unsigned sy, bool expected)
{
    TheronV1VdcDisplayClock clock={0};
    uint8_t status=0xff;
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[12]=0x0302;
    vdc->ports.registers[13]=4;
    vdc->ports.registers[14]=8;
    vdc->ports.registers[5]=cr;
    for (unsigned i=0;i<count;++i) {
        uint8_t *sat=vdc->sat+i*8u;
        sat[0]=(uint8_t)sy;
        sat[1]=(uint8_t)(sy>>8);
        sat[2]=0xff; sat[3]=3; /* Offscreen X still counts. */
        sat[7]=wide ? 1u : 0u;
    }
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<5;++line) {
        assert(begin_line(&clock)==0);
        assert(!clock.irq_asserted && !clock.status);
        assert(theron_v1_vdc_display_line_end(&clock,0)==0);
    }
    assert(begin_line(&clock)==0);
    assert(((clock.status&2u)!=0)==expected);
    assert(clock.irq_asserted==expected);
    assert(theron_v1_vdc_display_status_read(&clock,&status));
    assert(status==(expected?2u:0u) && !clock.irq_asserted);
    assert(theron_v1_vdc_display_line_end(&clock,0)==0);
}

int main(void)
{
    tall_display_dma();
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc),*other=calloc(1,sizeof *other);
    assert(vdc && other);
    theron_v1_vdc_device_init(vdc);
    theron_v1_vdc_device_init(other);
    TheronV1VdcDisplayClock clock={0};
    uint8_t status=0xff;
    assert(!theron_v1_vdc_display_at_start(&clock));
    assert(!theron_v1_vdc_display_status_read(&clock,&status) && status==0xff);
    assert(!theron_v1_vdc_display_vblank_sample(&clock));
    assert(!theron_v1_vdc_display_vblank_commit(&clock));
    /* Source-latched VDS=3, VSW=2, VDW=4, matching the
     * display-counter transition used by PCE Fast. */
    vdc->ports.registers[12]=0x0302;
    vdc->ports.registers[13]=4;
    vdc->ports.registers[14]=8;
    vdc->ports.registers[5]=0xc0;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<=6;++line) {
        assert(!theron_v1_vdc_display_at_start(&clock));
        assert(begin_line(&clock)==0);
        assert(theron_v1_vdc_display_at_start(&clock)==(line==5));
        if (line==5) {
            vdc->ports.registers[13]=5;
            assert(!theron_v1_vdc_display_at_start(&clock));
            vdc->ports.registers[13]=4;
            vdc->ports.registers[5]=0;
            assert(!theron_v1_vdc_display_at_start(&clock));
            vdc->ports.registers[5]=0x80;
            assert(theron_v1_vdc_display_at_start(&clock));
            vdc->ports.registers[5]=0xc0;
        }
        assert(theron_v1_vdc_display_line_end(&clock,0)==0);
    }
    while (clock.scan.active) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    /* Burst mode is sampled before the first active line. Enabling BG
     * during that line cannot turn fetches on until the next VDW. */
    clock=(TheronV1VdcDisplayClock){0};
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[12]=0x0302;
    vdc->ports.registers[13]=4;
    vdc->ports.registers[14]=8;
    vdc->background_y_counter=123;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<=6;++line) {
        assert(begin_line(&clock)==0);
        if (line==5) {
            assert(clock.dma_burst && !theron_v1_vdc_display_at_start(&clock));
            vdc->ports.registers[5]=0x80;
        }
        if (line>=5) assert(vdc->background_y_counter==123);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    while (clock.scan.active) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<=5;++line) {
        assert(begin_line(&clock)==0);
        if (line==5) assert(!clock.dma_burst && theron_v1_vdc_display_at_start(&clock));
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    while (clock.scan.active) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    /* BYR reloads at VDW entry, then advances once per display line.
     * Byte writes reload the counter even when BYR is unchanged. */
    clock=(TheronV1VdcDisplayClock){0};
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[12]=0x0302;
    vdc->ports.registers[13]=4;
    vdc->ports.registers[14]=8;
    vdc->ports.registers[8]=0x1fd;
    vdc->ports.registers[5]=0x80; /* Enable display fetches at VDW entry. */
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<=9;++line) {
        assert(begin_line(&clock)==0);
        if (line==5) assert(clock.background_y_offset==0x1fd);
        if (line==6) {
            assert(clock.background_y_offset==0x1fe);
            assert(!theron_v1_vdc_device_write(vdc,0,8,NULL));
            assert(!theron_v1_vdc_device_write(vdc,2,0xfd,NULL));
            assert(vdc->background_y_counter==0x1fd);
        }
        if (line==7) {
            assert(clock.background_y_offset==0x1fe);
            assert(!theron_v1_vdc_device_write(vdc,3,0xfe,NULL));
            assert(vdc->ports.registers[8]==0xfd);
            assert(vdc->background_y_counter==0xfd);
        }
        if (line==8) assert(clock.background_y_offset==0xfe);
        if (line==9) assert(clock.background_y_offset==0xff);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    while (clock.scan.active) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<=5;++line) {
        assert(begin_line(&clock)==0);
        if (line==5) assert(clock.background_y_offset==0xfd);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    /* The latched offset selects different pattern rows in real scanout. */
    {
        TheronV1VcePalettePorts vce;
        TheronV1VceScanFrame frame={0};
        uint32_t pixels[16]={0};
        clock=(TheronV1VdcDisplayClock){0};
        theron_v1_vdc_device_init(vdc);
        theron_v1_vce_palette_init(&vce);
        vdc->ports.registers[12]=0x0302;
        vdc->ports.registers[13]=1;
        vdc->ports.registers[14]=8;
        vdc->ports.registers[5]=0x80;
        vdc->vram[0]=1;             /* BAT tile 1 */
        vdc->vram[32]=0x80;         /* row 0, column 0 */
        vdc->vram[34]=0x40;         /* row 1, column 1 */
        vce.colors[1]=7;
        assert(theron_v1_vce_scan_begin(&frame,pixels,8,16,8,2));
        assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
        for (unsigned line=0;line<=6;++line) {
            assert(begin_line(&clock)==0);
            if (line>=5)
                assert(theron_v1_vce_scan_line(&frame,vdc,&vce,0,
                                              clock.background_y_offset));
            assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
        }
        assert(pixels[0]==tqr_bgr333_to_rgba(7));
        assert(pixels[1]==tqr_bgr333_to_rgba(0));
        assert(pixels[8]==tqr_bgr333_to_rgba(0));
        assert(pixels[9]==tqr_bgr333_to_rgba(7));
        assert(theron_v1_vce_scan_finish(&frame));
    }
    clock=(TheronV1VdcDisplayClock){0};
    theron_v1_vdc_device_init(vdc);
    /* VBlank clamps at 261, so this active area cannot fit in a
     * complete frame snapshot. */
    vdc->ports.registers[12]=0xfe06;
    vdc->ports.registers[13]=4;
    vdc->ports.registers[5]=0x80;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<=260;++line) {
        assert(begin_line(&clock)==0);
        assert(!theron_v1_vdc_display_at_start(&clock));
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    clock=(TheronV1VdcDisplayClock){0};
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[15]=1;
    vdc->sat_dma.pending=true;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    assert(!theron_v1_vdc_display_frame_begin(&clock,other));
    assert(!theron_v1_vdc_display_frame_begin(&clock,vdc));
    assert(begin_line(&clock)==0);
    assert(theron_v1_vdc_display_line_begin(&clock)==THERON_V1_SCAN_INVALID);
    assert(theron_v1_vdc_display_line_end(&clock,0)==0);

    int event=theron_v1_vdc_display_line_begin(&clock);
    assert(event==(THERON_V1_SCAN_VBLANK|THERON_V1_SCAN_SAT_COPIED));
    assert(!clock.status && !clock.irq_asserted); /* Lead-in CPU work. */
    assert(theron_v1_vdc_display_line_end(&clock,0)==THERON_V1_SCAN_INVALID);
    assert(!theron_v1_vdc_display_vblank_commit(&clock));
    vdc->ports.registers[5]=8; /* Enable during the lead-in. */
    assert(theron_v1_vdc_display_vblank_sample(&clock));
    assert(clock.status==0x20 && !clock.irq_asserted);
    assert(!theron_v1_vdc_display_vblank_sample(&clock));
    vdc->ports.registers[5]=0; /* Two cycles after the sample. */
    assert(theron_v1_vdc_display_vblank_commit(&clock));
    assert(clock.irq_asserted);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==0x20);
    assert(!clock.irq_asserted && !clock.status);
    assert(theron_v1_vdc_display_line_end(&clock,0)==0);
    assert(begin_line(&clock)==0);
    assert(theron_v1_vdc_display_line_end(&clock,0)==THERON_V1_SCAN_SAT_IRQ);
    assert(vdc->sat_dma.irq_pending && clock.status==8 && clock.irq_asserted);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==8);
    assert(!vdc->sat_dma.irq_pending && !clock.irq_asserted);

    /* A status read in the two-cycle interval prevents assertion. */
    while (true) {
        event=theron_v1_vdc_display_line_begin(&clock);
        assert(event>=0);
        if (event&THERON_V1_SCAN_VBLANK) break;
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    vdc->ports.registers[5]=8;
    assert(theron_v1_vdc_display_vblank_sample(&clock) && clock.status==0x20);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==0x20);
    assert(theron_v1_vdc_display_vblank_commit(&clock) && !clock.irq_asserted);
    assert(theron_v1_vdc_display_line_end(&clock,0)>=0);

    /* Enabling after the sample waits for a later VBlank. */
    while (true) {
        event=theron_v1_vdc_display_line_begin(&clock);
        assert(event>=0);
        if (event&THERON_V1_SCAN_VBLANK) break;
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    vdc->ports.registers[5]=0;
    assert(theron_v1_vdc_display_vblank_sample(&clock) && !clock.status);
    vdc->ports.registers[5]=8;
    assert(theron_v1_vdc_display_vblank_commit(&clock) && !clock.irq_asserted);
    assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    while (clock.scan.active) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    assert(clock.scan.line==0);
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    /* IncRCR resets on VDW entry and compares RCR minus $40 using live CR.
     * Status reads acknowledge the raster IRQ without losing other bits. */
    clock=(TheronV1VdcDisplayClock){0};
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[12]=0x0302;
    vdc->ports.registers[13]=4;
    vdc->ports.registers[14]=8;
    vdc->ports.registers[5]=4;
    vdc->ports.registers[6]=0x42;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<8;line++) {
        assert(begin_line(&clock)==0);
        assert(clock.irq_asserted==(line==7));
        assert(theron_v1_vdc_display_line_end(&clock,0)==0);
        if (line==6) assert(!clock.irq_asserted); /* no early next-line IRQ */
    }
    assert(clock.raster_count==3 && clock.status==4);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==4);
    assert(!clock.irq_asserted && !clock.status);
    /* Change RCR after the preceding line ends and before sampling.
     * The new value, including a newly enabled CR, must take effect. */
    vdc->ports.registers[5]=0;
    vdc->ports.registers[6]=0x43;
    vdc->ports.registers[5]=4;
    assert(begin_line(&clock)==0 && clock.irq_asserted);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==4);
    assert(theron_v1_vdc_display_line_end(&clock,0)==0);
    vdc->ports.registers[5]=0;
    vdc->ports.registers[6]=0x44;
    assert(begin_line(&clock)==0 && !clock.irq_asserted);
    assert(theron_v1_vdc_display_line_end(&clock,0)==0);
    while (clock.scan.active) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    vdc->ports.registers[5]=4;
    vdc->ports.registers[6]=0x40;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<=5;line++) {
        assert(begin_line(&clock)==0);
        assert(clock.irq_asserted==(line==5));
        assert(theron_v1_vdc_display_line_end(&clock,0)==0);
    }
    assert(clock.raster_count==1 && clock.status==4);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==4);
    /* LENR starts a request. Each read/write takes two VDC clocks,
     * and SAT transfer has priority. The final write latches DV IRQ. */
    clock=(TheronV1VdcDisplayClock){0};
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[12]=0x0302;
    vdc->ports.registers[13]=4;
    vdc->ports.registers[14]=8;
    vdc->ports.registers[0x0f]=2;
    vdc->ports.registers[0x10]=0;
    vdc->ports.registers[0x11]=4;
    vdc->vram[0]=0x34; vdc->vram[1]=0x12;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    (void)theron_v1_vdc_device_write(vdc,0,0x12,NULL);
    (void)theron_v1_vdc_device_write(vdc,2,0,NULL);
    (void)theron_v1_vdc_device_write(vdc,3,0,NULL);
    assert(vdc->dma.running && !vdc->dma.started);
    assert(theron_v1_vdc_display_dma_advance(&clock,7,0));
    assert(!vdc->dma.started && !vdc->dma.write_phase);
    assert(theron_v1_vdc_display_dma_advance(&clock,1,0));
    assert(vdc->dma.started && vdc->dma.write_phase);
    vdc->sat_dma.scanlines_to_completion=1;
    assert(theron_v1_vdc_display_dma_advance(&clock,100,0));
    assert(vdc->dma.running && vdc->vram[8]==0);
    vdc->sat_dma.scanlines_to_completion=0;
    assert(theron_v1_vdc_display_dma_advance(&clock,8,0));
    assert(!vdc->dma.running && vdc->vram[8]==0x34 && vdc->vram[9]==0x12);
    assert(clock.status==0x10 && clock.irq_asserted && vdc->dma.irq_pending);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==0x10);
    assert(!clock.irq_asserted && !vdc->dma.irq_pending);

    /* A transfer begun in blank is cancelled at VDW entry when display
     * fetches are enabled. Requests made during VDW wait for blank. */
    vdc->ports.registers[5]=0x80;
    theron_v1_vdc_dma_begin(&vdc->dma);
    assert(theron_v1_vdc_display_dma_advance(&clock,8,0) && vdc->dma.started);
    for (unsigned line=0;line<=5;line++) {
        assert(begin_line(&clock)==0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    assert(!clock.dma_burst && !vdc->dma.running);
    theron_v1_vdc_dma_begin(&vdc->dma);
    assert(theron_v1_vdc_display_dma_advance(&clock,100,0) && !vdc->dma.started);
    while (!clock.dma_burst) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    assert(theron_v1_vdc_display_dma_advance(&clock,4,2) && vdc->dma.started);
    /* PCE Fast VDC_Write drains an active DMA before a mapped CPU
     * VWR high-byte commit. Exercise an already-read DMA word and a
     * destination that aliases the CPU write. */
    clock=(TheronV1VdcDisplayClock){0};
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[0x0f]=2;
    vdc->ports.registers[0x10]=0;
    vdc->ports.registers[0x11]=2;
    vdc->vram[0]=0x34; vdc->vram[1]=0x12;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    (void)theron_v1_vdc_device_write(vdc,0,0x12,NULL);
    (void)theron_v1_vdc_device_write(vdc,2,0,NULL);
    (void)theron_v1_vdc_device_write(vdc,3,0,NULL);
    assert(theron_v1_vdc_device_dma_cycle(vdc)==THERON_V1_DMA_READ);
    assert(theron_v1_vdc_display_write(&clock,0,0));
    assert(theron_v1_vdc_display_write(&clock,2,2));
    assert(theron_v1_vdc_display_write(&clock,3,0));
    assert(theron_v1_vdc_display_write(&clock,0,2));
    assert(theron_v1_vdc_display_write(&clock,2,0x78));
    assert(theron_v1_vdc_display_write(&clock,3,0x56));
    assert(!vdc->dma.running && vdc->ports.registers[0x12]==0xffff);
    assert(vdc->ports.registers[0x10]==1 && vdc->ports.registers[0x11]==3);
    assert(vdc->vram[4]==0x78 && vdc->vram[5]==0x56);
    assert(clock.irq_asserted && clock.status==0x10);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==0x10);
    assert(!clock.irq_asserted && !vdc->dma.irq_pending);

    /* A missing DMA source is never treated as zero. The CPU high byte
     * is rejected, and an unmapped CPU destination does not drain DMA. */
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_device_mark_unavailable(vdc,0,1));
    vdc->ports.registers[0x10]=0;
    vdc->ports.registers[0x11]=2;
    (void)theron_v1_vdc_device_write(vdc,0,0x12,NULL);
    (void)theron_v1_vdc_device_write(vdc,2,0,NULL);
    (void)theron_v1_vdc_device_write(vdc,3,0,NULL);
    vdc->ports.registers[0]=0x8000;
    assert(theron_v1_vdc_display_write(&clock,0,2));
    assert(theron_v1_vdc_display_write(&clock,2,0x78));
    assert(theron_v1_vdc_display_write(&clock,3,0x56));
    assert(vdc->dma.running && vdc->ports.registers[0]==0x8001);
    vdc->ports.registers[0]=2;
    assert(!theron_v1_vdc_display_write(&clock,3,0x56));
    assert(vdc->dma.running && vdc->ports.registers[0]==2);
    assert(!clock.irq_asserted && !clock.status);
    overflow_case(vdc,16,false,0x42,0x40,false);
    overflow_case(vdc,17,false,0x42,0x40,true);
    overflow_case(vdc,8,true,0x42,0x40,false);
    overflow_case(vdc,9,true,0x42,0x40,true);
    overflow_case(vdc,17,false,0x40,0x40,false); /* IRQ disabled */
    overflow_case(vdc,17,false,0x02,0x40,false); /* Sprites disabled */
    overflow_case(vdc,17,false,0x42,0x41,false); /* Next row */
    free(other);free(vdc);
    puts("PASS: VDC scan status timing");
    return 0;
}
