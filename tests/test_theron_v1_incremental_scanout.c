#include "theron_v1_incremental_scanout.h"
#include "theron_v1_host_pointer_pad.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static Theron_V1_Viewport vp,reference;
static TheronV1VdcDisplayClock display;
static TheronV1HostLineClock line;
static TheronV1IncrementalScanout scanout;
static uint16_t bg_y;
static uint8_t control;
static uint32_t staging[32], reference_staging[32];
static unsigned rows;
static bool fail, change, change_vertical, check_reentry, disable_display, grayscale, enable_display;

static bool producer(void *ctx,TheronV1HostScanEvent event,unsigned physical,int flags)
{
    (void)ctx; (void)flags;
    if (check_reentry) {
        assert(!theron_v1_incremental_scanout_finish(&scanout));
        assert(!theron_v1_incremental_scanout_abort(&scanout));
        check_reentry=false;
    }
    if (fail && physical==10 && event==THERON_HOST_SCAN_BEFORE_LINE) return false;
    if (event==THERON_HOST_SCAN_BEFORE_LINE) {
        unsigned dc=display.scan.display_counter, first=display.scan.display_start_counter;
        if (dc>=first && dc-first<display.scan.display_height) {
            unsigned row=dc-first;
            bg_y=(uint16_t)row;
            vdc.vram[128u+2u*row]=row?0x40:0x80;
            vce.colors[1]=row?0x38:7;
            if (grayscale && row==1) control|=0x80u;
            if (enable_display && row==1) vdc.ports.registers[5]|=0x80u;
            if (disable_display && row==1) vdc.ports.registers[5]&=(uint16_t)~0xc0u;
            if (change && row==1) ++vdc.ports.registers[0x0b];
            if (change_vertical && row==1) vdc.ports.registers[0x0e]=4;
            ++rows;
        }
    }
    return true;
}
static TheronV1HostScanout input(Theron_V1_Viewport *v,uint32_t *storage)
{
    return (TheronV1HostScanout){.viewport=v,.vce=&vce,.vce_control=&control,
        .background_y=&bg_y,.staging_rgba=storage,.stride=16,.capacity=32,
        .width=16,.height=2};
}
static void init(void)
{
    theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
    memset(&display,0,sizeof display); memset(&line,0,sizeof line);
    memset(&scanout,0,sizeof scanout);
    control=0; bg_y=0; rows=0; fail=change=change_vertical=check_reentry=disable_display=grayscale=enable_display=false;
    vdc.ports.registers[5]=0x80; vdc.ports.registers[0x0b]=1;
    vdc.ports.registers[0x0d]=1; vdc.ports.registers[0x0c]=0x2302;
    vdc.ports.registers[0x0e]=0xe2; vdc.vram[0]=4;
    assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,
        theron_v1_incremental_scanout_event,&scanout));
}
static void viewport_init(Theron_V1_Viewport *v)
{
    memset(v,0,sizeof *v); v->initialized=1;
    v->fb.data=malloc(1); assert(v->fb.data);
    v->fb.w=v->fb.h=v->fb.stride=1;
}
static void success(void)
{
    viewport_init(&vp); viewport_init(&reference);
    init();
    TheronV1HostScanout s=input(&vp,staging);
    TheronV1HostScanout ref=input(&reference,reference_staging);
    TheronV1HostScenePublication pub;
    memset(&display,0,sizeof display);
    /* Existing complete-frame path is the independent comparison. */
    assert(theron_v1_host_scanout_frame(&ref,&display,&vdc,producer,NULL,&pub));
    assert(pub==THERON_HOST_SCENE_PUBLISHED && rows==2);
    init();
    uint8_t *old=vp.fb.data;
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    assert(!theron_v1_incremental_scanout_finish(&scanout) && vp.fb.data==old);
    check_reentry=true;
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,1365u*40u,40,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==1365u*40u);
    assert(vp.fb.data==old && rows==2 && !check_reentry);
    assert(!theron_v1_incremental_scanout_finish(&scanout));
    assert(theron_v1_host_line_clock_advance(&line,1365u*222u+9u,223,&used)==
        THERON_HOST_LINE_CLOCK_FRAME && used==1365u*222u);
    assert(vp.fb.data==old);
    assert(theron_v1_incremental_scanout_finish(&scanout));
    assert(vp.fb.w==reference.fb.w && vp.fb.h==reference.fb.h &&
        vp.host_palette_source_count==reference.host_palette_source_count);
    assert(!memcmp(vp.fb.data,reference.fb.data,32));
    assert(!memcmp(vp.host_palette_source_indices,reference.host_palette_source_indices,
        vp.host_palette_source_count*sizeof(uint16_t)));
    assert(theron_v1_host_line_clock_next_frame(&line));
    assert(!scanout.active);
    free(vp.fb.data); free(reference.fb.data);
}
static void failure(bool timing)
{
    viewport_init(&vp); init();
    TheronV1HostScanout s=input(&vp,staging);
    uint8_t *old=vp.fb.data;
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    change=timing; fail=!timing;
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FAILED);
    assert(used && line.faulted && scanout.failed && vp.fb.data==old);
    assert(!theron_v1_incremental_scanout_finish(&scanout));
    assert(theron_v1_incremental_scanout_abort(&scanout));
    assert(vp.fb.data==old); free(vp.fb.data);
}
/* HSR/HDR can be programmed after frame origin and before the first
 * active draw. PCE Fast calculates the horizontal bounds at draw time. */
static void blanking_timing(void)
{
    viewport_init(&vp); init();
    TheronV1HostScanout s=input(&vp,staging);
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    /* Narrow the active raster within the existing staging stride. */
    vdc.ports.registers[0x0a]=0x0102u;
    vdc.ports.registers[0x0b]=0x0300u;
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(!scanout.failed && !scanout.suppressed);
    assert(theron_v1_incremental_scanout_finish(&scanout));
    assert(vp.native_vdc_frame_current && vp.fb.w==8 && vp.fb.h==2);
    free(vp.fb.data);
}

/* A wider first draw must fit both the buffer and the non-overlap
 * contract established when the scan began. */
static void blanking_expansion(bool alias)
{
    viewport_init(&vp); init();
    uint8_t *original=vp.fb.data;
    vdc.ports.registers[0x0b]=0;
    TheronV1HostScanout s=input(&vp,staging);
    s.width=8;
    if (alias) vp.fb.data=(uint8_t *)&staging[24];
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    vdc.ports.registers[0x0b]=1;
    uint64_t used=0;
    if (alias) {
        assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
            THERON_HOST_LINE_CLOCK_FAILED);
        assert(scanout.failed && theron_v1_incremental_scanout_abort(&scanout));
        vp.fb.data=original;
    } else {
        assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
            THERON_HOST_LINE_CLOCK_FRAME);
        assert(theron_v1_incremental_scanout_finish(&scanout));
        assert(vp.fb.w==16 && vp.fb.h==2);
    }
    free(vp.fb.data);
}

static void omitted_vram(void)
{
    viewport_init(&vp); init();
    TheronV1HostScanout s=input(&vp,staging);
    uint8_t *old=vp.fb.data;
    assert(theron_v1_vdc_device_mark_unavailable(&vdc,0,THERON_V1_VDC_VRAM_WORDS));
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(theron_v1_incremental_scanout_finish(&scanout) && vp.fb.data==old);
    assert(theron_v1_host_line_clock_next_frame(&line));
    theron_v1_vdc_device_write(&vdc,0,0,NULL);
    theron_v1_vdc_device_write(&vdc,2,0,NULL);
    theron_v1_vdc_device_write(&vdc,3,0,NULL);
    theron_v1_vdc_device_write(&vdc,0,2,NULL);
    for (unsigned i=0;i<THERON_V1_VDC_VRAM_WORDS;i++) {
        theron_v1_vdc_device_write(&vdc,2,0,NULL);
        theron_v1_vdc_device_write(&vdc,3,0,NULL);
    }
    assert(!vdc.unavailable_words);
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(theron_v1_incremental_scanout_finish(&scanout) && vp.fb.data!=old);
    free(vp.fb.data);
}
static void display_disabled(void)
{
    viewport_init(&vp); init();
    TheronV1HostScanout s=input(&vp,staging);
    uint8_t *old=vp.fb.data;
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    disable_display=true; change_vertical=true;
    vce.colors[0]=0x1c0u;
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(!scanout.suppressed && !scanout.failed);
    assert(theron_v1_incremental_scanout_finish(&scanout) && vp.fb.data!=old);
    for (unsigned x=0;x<16;++x) {
        unsigned slot=vp.fb.data[vp.fb.stride+x];
        assert(slot<vp.host_palette_source_count);
        assert(vp.palette.entries[vp.host_palette_source_indices[slot]].rgba==
            tqr_bgr333_to_rgba(vce.colors[0]));
    }
    old=vp.fb.data;
    /* Restore the next frame's vertical timing before it is latched. */
    vdc.ports.registers[0x0e]=0xe2;
    assert(theron_v1_host_line_clock_next_frame(&line));
    disable_display=false; change_vertical=false; vdc.ports.registers[5]|=0x80u;
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(theron_v1_incremental_scanout_finish(&scanout) && vp.fb.data!=old);
    free(vp.fb.data);
}
static void blank_unknown_vram(void)
{
    viewport_init(&vp); init();
    TheronV1HostScanout s=input(&vp,staging);
    assert(theron_v1_vdc_device_mark_unavailable(&vdc,0,THERON_V1_VDC_VRAM_WORDS));
    vdc.ports.registers[5]=0;
    vce.colors[0]=0x007u;
    vce.colors[0x100]=0x1c0u;
    enable_display=true; /* CR changes after VDW entry remain in burst. */
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(!scanout.suppressed && theron_v1_incremental_scanout_finish(&scanout));
    for (unsigned i=0;i<32;++i) {
        unsigned slot=vp.fb.data[i];
        assert(slot<vp.host_palette_source_count &&
            vp.palette.entries[vp.host_palette_source_indices[slot]].rgba==
                tqr_bgr333_to_rgba(vce.colors[0x100]));
    }
    free(vp.fb.data);
}
static void partial_vram(void)
{
    viewport_init(&vp); init();
    TheronV1HostScanout s=input(&vp,staging);
    uint8_t *old=vp.fb.data;
    assert(theron_v1_vdc_device_mark_unavailable(&vdc,0x7fff,1));
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(!scanout.suppressed && theron_v1_incremental_scanout_finish(&scanout));
    assert(vp.fb.data!=old && vp.native_vdc_frame_ready && vp.native_vdc_frame_current);
    old=vp.fb.data;
    assert(theron_v1_host_line_clock_next_frame(&line));
    assert(theron_v1_vdc_device_mark_unavailable(&vdc,0,1));
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(scanout.suppressed && theron_v1_incremental_scanout_finish(&scanout));
    assert(vp.fb.data==old && vp.native_vdc_frame_ready && !vp.native_vdc_frame_current);
    /* A real VWR restores availability; the next complete scan is current. */
    (void)theron_v1_vdc_device_write(&vdc,0,0,NULL);
    (void)theron_v1_vdc_device_write(&vdc,2,0,NULL);
    (void)theron_v1_vdc_device_write(&vdc,3,0,NULL);
    (void)theron_v1_vdc_device_write(&vdc,0,2,NULL);
    (void)theron_v1_vdc_device_write(&vdc,2,0,NULL);
    (void)theron_v1_vdc_device_write(&vdc,3,0,NULL);
    assert(theron_v1_host_line_clock_next_frame(&line));
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(!scanout.suppressed && theron_v1_incremental_scanout_finish(&scanout));
    assert(vp.native_vdc_frame_ready && vp.native_vdc_frame_current);
    free(vp.fb.data);
}
static void grayscale_rows(void)
{
    viewport_init(&vp); init();
    TheronV1HostScanout s=input(&vp,staging);
    grayscale=true;
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,producer,NULL));
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(!scanout.suppressed && theron_v1_incremental_scanout_finish(&scanout));
    assert(staging[0]==tqr_bgr333_to_rgba(7));
    assert(staging[17]==theron_v1_vce_color_rgba(0x38,0x80));
    assert(staging[17]!=tqr_bgr333_to_rgba(0x38));
    for (unsigned i=0;i<32;++i) {
        unsigned slot=vp.fb.data[i];
        assert(slot<vp.host_palette_source_count);
        assert(vp.palette.entries[vp.host_palette_source_indices[slot]].rgba==staging[i]);
    }
    free(vp.fb.data);
}
static bool projection_callback(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{
    (void)ctx; (void)event; (void)line; (void)flags;
    return true;
}
static void projection(uint16_t hsr,uint16_t hdr,unsigned phase,int expected_x)
{
    static uint32_t pixels[320u*200u];
    viewport_init(&vp); init();
    /* Startup geometry and the authenticated US frame 2951 geometry. */
    vdc.ports.registers[0x0a]=hsr; vdc.ports.registers[0x0b]=hdr;
    vdc.ports.registers[0x0c]=0x2302; vdc.ports.registers[0x0d]=0x00c7;
    vdc.ports.registers[0x0e]=0x00e2; vdc.ports.registers[5]=0x80;
    control=5; vce.colors[0]=7; vce.colors[0x100]=0x38;
    memset(&display,0,sizeof display); memset(&line,0,sizeof line);
    assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,
        theron_v1_incremental_scanout_event,&scanout));
    TheronV1HostScanout s={.viewport=&vp,.vce=&vce,.vce_control=&control,
        .background_y=&bg_y,.staging_rgba=pixels,.stride=320,.capacity=320u*200u,
        .width=320,.height=200,.project_display=true};
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,projection_callback,NULL));
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,238u*1365u+phase-1u,239,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(line.vblank_stage==1 && line.draw_pending && scanout.draw_pending);
    assert(theron_v1_host_line_clock_advance(&line,1,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(line.vblank_stage==2 && !line.draw_pending && !scanout.draw_pending);
    assert(theron_v1_host_line_clock_advance(&line,6,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(line.vblank_stage==3 && !scanout.draw_pending);
    assert(theron_v1_host_line_clock_advance(&line,1365u-phase-6u+1u,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(!line.vblank_stage && scanout.draw_pending);
    assert(theron_v1_host_line_clock_advance(&line,24u*1365u-1u,25,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(theron_v1_incremental_scanout_finish(&scanout));
    assert(vp.fb.w==341 && vp.fb.h==232 && vp.native_projection.x==expected_x &&
        vp.native_projection.y==19 && vp.native_projection.active_width==320);
    unsigned border=vp.fb.data[0], active=vp.fb.data[19*341+expected_x];
    assert(vp.palette.entries[vp.host_palette_source_indices[border]].rgba==tqr_bgr333_to_rgba(0x38));
    assert(vp.palette.entries[vp.host_palette_source_indices[active]].rgba==tqr_bgr333_to_rgba(7));
    assert(vp.fb.data[18*341+expected_x]==border && vp.fb.data[19*341+expected_x-1]==border &&
        vp.fb.data[219*341+expected_x]==border && vp.fb.data[19*341+expected_x+320]==border);
    int x,y;
    assert(!theron_v1_host_pointer_unproject(0,0,341,232,expected_x,19,320,200,&x,&y));
    assert(theron_v1_host_pointer_unproject(160,100,341,232,expected_x,19,320,200,&x,&y));
    assert(x==170-expected_x && y==97);
    assert(!theron_v1_host_pointer_unproject(319,199,341,232,expected_x,19,320,200,&x,&y));
    free(vp.fb.data);
}
/* Horizontal timing tuple from the authenticated US frame 2951 receipt.
 * Exercise only the sampling boundary, with a controlled VCE write. */
static void projection_draw_phase(unsigned dot,unsigned phase)
{
    static uint32_t pixels[320u*200u];
    viewport_init(&vp); init();
    memset(&display,0,sizeof display); memset(&line,0,sizeof line);
    vdc.ports.registers[0x0a]=0x0503; vdc.ports.registers[0x0b]=0x0327;
    vdc.ports.registers[0x0c]=0x2302; vdc.ports.registers[0x0d]=0x00c7;
    vdc.ports.registers[0x0e]=0x00e2; vdc.ports.registers[5]=0x80;
    control=(uint8_t)dot; vce.colors[0]=7; pixels[0]=0;
    assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,
        theron_v1_incremental_scanout_event,&scanout));
    TheronV1HostScanout s={.viewport=&vp,.vce=&vce,.vce_control=&control,
        .background_y=&bg_y,.staging_rgba=pixels,.stride=320,.capacity=320u*200u,
        .width=320,.height=200,.project_display=true};
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,projection_callback,NULL));
    uint64_t used=0;
    /* VDS + VSW = 37, and the first line is begun at boundary 38. */
    assert(theron_v1_host_line_clock_advance(&line,38u*1365u+phase-1u,39,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==38u*1365u+phase-1u);
    assert(scanout.frame.next_line==0 && pixels[0]==0);
    vce.colors[0]=0x38;
    assert(theron_v1_host_line_clock_advance(&line,1,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==1);
    assert(scanout.frame.next_line==1);
    assert(pixels[0]==theron_v1_vce_color_rgba(0x38,control));
    assert(theron_v1_incremental_scanout_abort(&scanout));
    assert(!line.draw_pending && !line.draw_phase_enabled);
    free(vp.fb.data);
}

/* CalcStartEnd clips the active raster at the dot-clock boundary.
 * PCE Fast DrawBG never fetches the next BAT entry in this case.
 * An unknown word inside the clipped raster must still suppress publication. */
static void projection_clipped_fetch(bool unknown_visible)
{
    viewport_init(&vp); init();
    memset(&display,0,sizeof display); memset(&line,0,sizeof line);
    vdc.ports.registers[0x0a]=0x2900u; /* HDS=41: start 336, end 341 */
    control=0;
    assert(theron_v1_vdc_device_mark_unavailable(&vdc,unknown_visible?0u:1u,1));
    TheronV1HostScanout s=input(&vp,staging);
    s.project_display=true;
    assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,
        theron_v1_incremental_scanout_event,&scanout));
    uint8_t *old=vp.fb.data;
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,projection_callback,NULL));
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,262u*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(scanout.suppressed==unknown_visible);
    assert(theron_v1_incremental_scanout_finish(&scanout));
    if (unknown_visible) assert(vp.fb.data==old && !vp.native_vdc_frame_current);
    else assert(vp.fb.data!=old && vp.native_vdc_frame_current &&
        vp.native_projection.active_width==5);
    free(vp.fb.data);
}

/* Dot-clock changes in pre-visible blanking do not alter any output row.
 * Once the visible rectangle begins, a single-width projection cannot
 * represent a change and must retain the previous complete frame. */
static void projection_dot_blanking(bool late)
{
    viewport_init(&vp); init();
    memset(&display,0,sizeof display); memset(&line,0,sizeof line);
    assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,
        theron_v1_incremental_scanout_event,&scanout));
    TheronV1HostScanout s=input(&vp,staging);
    s.project_display=true;
    uint8_t *old=vp.fb.data;
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,projection_callback,NULL));
    uint64_t used=0;
    if (late)
        assert(theron_v1_host_line_clock_advance(&line,20u*1365u,20,&used)==
            THERON_HOST_LINE_CLOCK_ADVANCED);
    control=1;
    assert(theron_v1_host_line_clock_advance(&line,(late?242u:262u)*1365u,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME);
    assert(scanout.suppressed==late);
    assert(theron_v1_incremental_scanout_finish(&scanout));
    if (late) assert(vp.fb.data==old && !vp.native_vdc_frame_current);
    else assert(vp.fb.data!=old && vp.fb.w==341 && vp.native_vdc_frame_current);
    free(vp.fb.data);
}

static void projection_background_latch(void)
{
    static uint32_t pixels[320u*200u];
    viewport_init(&vp); init();
    memset(&display,0,sizeof display); memset(&line,0,sizeof line);
    vdc.ports.registers[0x0a]=0x0503; vdc.ports.registers[0x0b]=0x0327;
    vdc.ports.registers[0x0c]=0x2302; vdc.ports.registers[0x0d]=0x00c7;
    vdc.ports.registers[0x0e]=0x00e2; vdc.ports.registers[5]=0x80;
    control=5;
    assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,
        theron_v1_incremental_scanout_event,&scanout));
    TheronV1HostScanout s={.viewport=&vp,.vce=&vce,.vce_control=&control,
        .background_y=&display.background_y_offset,.staging_rgba=pixels,.stride=320,
        .capacity=320u*200u,.width=320,.height=200,.project_display=true};
    assert(theron_v1_incremental_scanout_begin(&scanout,&s,&line,projection_callback,NULL));
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&line,38u*1365u+233u,39,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(display.background_latch_pending && display.background_latch_first);
    /* Both byte writes reload BG_Y, including writes of the same value. */
    (void)theron_v1_vdc_device_write(&vdc,0,8,NULL);
    (void)theron_v1_vdc_device_write(&vdc,2,0x20,NULL);
    (void)theron_v1_vdc_device_write(&vdc,3,1,NULL);
    (void)theron_v1_vdc_device_write(&vdc,0,7,NULL);
    (void)theron_v1_vdc_device_write(&vdc,2,0x35,NULL);
    (void)theron_v1_vdc_device_write(&vdc,3,2,NULL);
    assert(theron_v1_host_line_clock_advance(&line,1,1,&used)==THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(!display.background_latch_pending && display.background_y_offset==0x120);
    assert(vdc.ports.registers[7]==0x235);
    assert(theron_v1_host_line_clock_advance(&line,1364,2,&used)==THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(display.background_latch_pending && !display.background_latch_first);
    (void)theron_v1_vdc_device_write(&vdc,0,8,NULL);
    (void)theron_v1_vdc_device_write(&vdc,3,1,NULL);
    assert(theron_v1_host_line_clock_advance(&line,1,1,&used)==THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(display.background_y_offset==0x121);
    assert(theron_v1_host_line_clock_advance(&line,1131,1,&used)==THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(display.background_latch_pending);
    /* Aborting presentation still completes the hardware latch on time. */
    assert(theron_v1_incremental_scanout_abort(&scanout));
    assert(!line.draw_pending && !line.draw_phase_enabled);
    assert(theron_v1_host_line_clock_advance(&line,234,1,&used)==THERON_HOST_LINE_CLOCK_ADVANCED);
    assert(!display.background_latch_pending && display.background_y_offset==0x122);
    free(vp.fb.data);
}

int main(void)
{
    projection_clipped_fetch(false); projection_clipped_fetch(true);
    projection_dot_blanking(false); projection_dot_blanking(true);
    projection_background_latch(); projection_draw_phase(0,312); projection_draw_phase(1,234);
    projection_draw_phase(2,156);
    /* Mednafen 1.32.1 CalcStartEnd uses HDS for both source geometries. */
    projection(0x0503,0x0327,234,10);
    projection(0x0403,0x0827,330,2);
    success(); failure(false); failure(true); blanking_timing(); blanking_expansion(false); blanking_expansion(true); omitted_vram(); display_disabled();
    blank_unknown_vram(); grayscale_rows(); partial_vram();
    puts("Incremental scanout passed"); return 0;
}
