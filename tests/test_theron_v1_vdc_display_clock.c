#include "theron_v1_vdc_display_clock.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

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
int main(void)
{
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
    for (unsigned line=0;line<7;line++) {
        assert(begin_line(&clock)==0);
        assert(theron_v1_vdc_display_line_end(&clock,0)==0);
        assert(clock.irq_asserted==(line==6));
    }
    assert(clock.raster_count==2 && clock.status==4);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==4);
    assert(!clock.irq_asserted && !clock.status);
    /* Changing the compare register takes effect on the next line. */
    vdc->ports.registers[6]=0x43;
    assert(begin_line(&clock)==0);
    assert(theron_v1_vdc_display_line_end(&clock,0)==0 && clock.irq_asserted);
    assert(theron_v1_vdc_display_status_read(&clock,&status) && status==4);
    vdc->ports.registers[5]=0;
    vdc->ports.registers[6]=0x44;
    assert(begin_line(&clock)==0);
    assert(theron_v1_vdc_display_line_end(&clock,0)==0 && !clock.irq_asserted);
    while (clock.scan.active) {
        assert(begin_line(&clock)>=0);
        assert(theron_v1_vdc_display_line_end(&clock,0)>=0);
    }
    vdc->ports.registers[5]=4;
    vdc->ports.registers[6]=0x40;
    assert(theron_v1_vdc_display_frame_begin(&clock,vdc));
    for (unsigned line=0;line<5;line++) {
        assert(begin_line(&clock)==0);
        assert(theron_v1_vdc_display_line_end(&clock,0)==0);
        assert(clock.irq_asserted==(line==4));
    }
    assert(clock.raster_count==0 && clock.status==4);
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
    for (unsigned line=0;line<5;line++) {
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
    free(other);free(vdc);
    puts("PASS: VDC scan status timing");
    return 0;
}
