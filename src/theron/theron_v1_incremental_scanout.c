#include "theron_v1_incremental_scanout.h"
#include <stdint.h>
#include <stdlib.h>

static bool overlap(const void *a,size_t an,const void *b,size_t bn)
{
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    if (an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y) return true;
    return x<y+bn && y<x+an;
}
static bool viewport_valid(const Theron_V1_Viewport *v)
{
    return v && v->initialized && v->fb.data && !v->vram_trace_loaded &&
        v->fb.w>0 && v->fb.h>0 && v->fb.stride>=v->fb.w &&
        (size_t)v->fb.stride<=SIZE_MAX/(size_t)v->fb.h;
}
static bool binding_valid(const TheronV1IncrementalScanout *s)
{
    return s && s->active && s->line && s->line->bound &&
        s->line->callback==theron_v1_incremental_scanout_event &&
        s->line->context==s && s->line->vce_control==s->input.vce_control &&
        s->line->display && s->line->display->device;
}
bool theron_v1_incremental_scanout_begin(TheronV1IncrementalScanout *s,
    const TheronV1HostScanout *input,TheronV1HostLineClock *line,
    TheronV1HostScanCallback callback,void *context)
{
    if (!s || s->active || s->in_callback || !input || !line || !callback ||
        !line->bound || line->busy || line->faulted || line->between_frames ||
        line->callback!=theron_v1_incremental_scanout_event || line->context!=s ||
        !line->display || !line->display->device || !line->display->scan.active ||
        line->display->scan.line_started || line->display->vblank_phase ||
        line->display->scan.line || line->display->scan.display_counter ||
        line->master.phase || line->vce_control!=input->vce_control ||
        !input->vce || !input->vce_control || !input->background_y ||
        !viewport_valid(input->viewport) || input->capacity>SIZE_MAX/sizeof(uint32_t))
        return false;
    Theron_V1_VdcDevice *d=line->display->device;
    if (input->width!=((d->ports.registers[0x0b]&0x7fu)+1u)*8u ||
        input->height!=(d->ports.registers[0x0d]&0x1ffu)+1u ||
        input->height!=line->display->scan.display_height) return false;
    TheronV1VceScanFrame frame={0};
    if (!theron_v1_vce_scan_begin(&frame,input->staging_rgba,input->stride,
            input->capacity,input->width,input->height)) return false;
    size_t bytes=((size_t)(input->height-1u)*input->stride+input->width)*sizeof(uint32_t);
    Theron_V1_Viewport *v=input->viewport;
    size_t fb_bytes=(size_t)v->fb.stride*(size_t)v->fb.h;
    if (overlap(input->staging_rgba,bytes,v->fb.data,fb_bytes) ||
        overlap(input->staging_rgba,bytes,v,sizeof *v) ||
        overlap(input->staging_rgba,bytes,d,sizeof *d) ||
        overlap(input->staging_rgba,bytes,input->vce,sizeof *input->vce) ||
        overlap(input->staging_rgba,bytes,s,sizeof *s) ||
        overlap(input->staging_rgba,bytes,line,sizeof *line) ||
        overlap(input->staging_rgba,bytes,line->display,sizeof *line->display))
        return false;
    TheronV1IncrementalScanout result={.input=*input,.line=line,.callback=callback,
        .context=context,.frame=frame,.active=true,
        .first_line=line->master.completed_lines,.original_fb=v->fb.data,
        .original_w=v->fb.w,.original_h=v->fb.h,.original_stride=v->fb.stride};
    result.projection_dot=(*input->vce_control & 2u) ? 2u : (*input->vce_control & 1u);
    for (unsigned i=0;i<5;++i) result.timing[i]=d->ports.registers[0x0au+i];
    if (line->draw_phase_enabled || line->draw_pending) return false;
    *s=result;
    line->draw_phase_enabled=input->project_display;
    return true;
}
static bool scanout_sample(TheronV1IncrementalScanout *s,TheronV1HostScanEvent event,
    unsigned line,int flags)
{
    (void)flags;
    if (!binding_valid(s) || s->failed || s->in_callback || !s->line->busy)
        return false;
    s->in_callback=true;
    TheronV1VdcDisplayClock *clock=s->line->display;
    const Theron_V1_VdcScanClock *scan=&clock->scan;
    bool ok=true;
    if (event==THERON_HOST_SCAN_LINE_STARTED) {
        bool delayed=s->line->draw_phase_enabled;
        if ((!delayed && (line!=scan->line || !scan->line_started)) ||
            s->lines>=524u || s->line->master.completed_lines<s->first_line ||
            s->line->master.completed_lines-s->first_line!=s->lines+1u) ok=false;
        else ++s->lines;
        if (s->input.project_display) {
            unsigned dot=(*s->input.vce_control & 2u) ? 2u : (*s->input.vce_control & 1u);
            /* PCE Fast selects the output width per line. A dot-clock
             * change before the first visible line and before any active
             * raster has been sampled cannot invalidate this frame.
             * Later changes need a per-line width projection. */
            if (dot!=s->projection_dot) {
                if (line<18u && !s->started) s->projection_dot=dot;
                else s->suppressed=true;
            }
            if (line>=18u && line<250u)
                s->border[line-18u]=theron_v1_vce_color_rgba(
                    s->input.vce->colors[0x100],*s->input.vce_control);
        }
        unsigned first=scan->display_start_counter, height=scan->display_height;
        unsigned dc=delayed ? s->draw_counter : scan->display_counter;
        if (ok && dc>=first && dc-first<height) {
            Theron_V1_VdcDevice *d=clock->device;
            if (s->suppressed) {
                /* No partial frame is ever published while boot VRAM is unknown. */
            } else if (clock->vblank_phase || height!=s->input.height ||
                first+height!=scan->vblank_counter ||
                dc-first!=s->frame.next_line)
                ok=false;
            /* Vertical timing is latched at frame origin by the scan clock.
             * Mednafen 1.32.1 pce_fast/vdc.cpp:655,1420 calls
             * CalcStartEnd with live HSR/HDR at each draw.
             * Writes during the preceding blanking interval are therefore
             * valid for the first active line. Subsequent changes still
             * require a per-line projection, which this frame cannot hold. */
            if (ok && !s->suppressed && !s->started) {
                unsigned width=((d->ports.registers[0x0bu]&0x7fu)+1u)*8u;
                if (width>s->frame.stride || s->frame.capacity<width ||
                    (size_t)(s->frame.height-1u)>
                        (s->frame.capacity-width)/s->frame.stride) ok=false;
                else {
                    /* Expansion can extend the final staging row into an
                     * object outside the span validated at begin. */
                    size_t bytes=((size_t)(s->frame.height-1u)*s->frame.stride+
                        width)*sizeof(uint32_t);
                    if (width>s->frame.width &&
                        (overlap(s->frame.pixels,bytes,s->original_fb,
                            (size_t)s->original_stride*(size_t)s->original_h) ||
                         overlap(s->frame.pixels,bytes,s->input.viewport,sizeof *s->input.viewport) ||
                         overlap(s->frame.pixels,bytes,d,sizeof *d) ||
                         overlap(s->frame.pixels,bytes,s->input.vce,sizeof *s->input.vce) ||
                         overlap(s->frame.pixels,bytes,s,sizeof *s) ||
                         overlap(s->frame.pixels,bytes,s->line,sizeof *s->line) ||
                         overlap(s->frame.pixels,bytes,clock,sizeof *clock)))
                        ok=false;
                    if (ok) {
                        s->frame.width=width;
                        s->input.width=width;
                        s->timing[0]=d->ports.registers[0x0au];
                        s->timing[1]=d->ports.registers[0x0bu];
                    }
                }
            }
            for (unsigned i=0;ok && !s->suppressed && i<2;++i)
                if (d->ports.registers[0x0au+i]!=s->timing[i]) ok=false;
            if (ok && !s->suppressed) {
                uint8_t control=*s->input.vce_control & 7u;
                if (s->started && control!=s->active_control) ok=false;
                else {
                    if (s->input.project_display) {
                        unsigned row=dc-first;
                        if (row>=512u || line>=524u) ok=false;
                        else {
                            int origin=(int)line-18-(int)row;
                            if (!s->started) {
                                unsigned dot=s->projection_dot;
                                unsigned hsr=d->ports.registers[0x0a];
                                unsigned hdr=d->ports.registers[0x0b];
                                unsigned hds=(hsr>>8u)&0x7fu, hsw=hsr&31u;
                                unsigned hde=(hdr>>8u)&0x7fu, hdw=hdr&0x7fu;
                                int start=(int)(hds+1u)*8;
                                if (dot==1u && hds==5u && hde==6u && hdw==43u && hsw==2u) start-=8;
                                else if (dot==0u && hds==2u && hde==3u && hdw==33u && hsw==2u) start-=4;
                                else if (dot==1u && hds==4u && hde==4u && hdw==43u && hsw==9u) start-=4;
                                static const int clock_width[]={341,455,682};
                                static const int offset[]={24,38,96};
                                int end=start+(int)(hdw+1u)*8;
                                if (start>clock_width[dot]) start=clock_width[dot];
                                if (end>clock_width[dot]) end=clock_width[dot];
                                if (start==end) start=end-8;
                                s->projection_x=start-offset[dot];
                                s->projection_width=end-start;
                                s->projection_y=origin;
                            } else if (origin!=s->projection_y) ok=false;
                        }
                    }
                    /* CalcStartEnd clips the VDC raster to the dot-clock
                     * line length before DrawBG/DrawSprites (PCE Fast
                     * vdc.cpp:655-685,1420-1427). Do not fetch tiles beyond
                     * that end merely because HDR requests a wider row. */
                    if (ok && s->input.project_display &&
                        s->projection_width>0 &&
                        (unsigned)s->projection_width<s->frame.width) {
                        s->frame.width=(unsigned)s->projection_width;
                        s->input.width=s->frame.width;
                    }
                    s->started=true; s->active_control=control;
                    if (ok && (delayed ? s->draw_burst : clock->dma_burst))
                        ok=theron_v1_vce_scan_overscan_line(&s->frame,s->input.vce,
                            *s->input.vce_control);
                    else if (ok)
                        ok=theron_v1_vce_scan_line_control(&s->frame,d,s->input.vce,
                        d->ports.registers[7]&0x3ffu,*s->input.background_y,
                        *s->input.vce_control);
                    /* An unknown word was actually fetched by an enabled
                     * layer. Discard this frame without stopping the clock. */
                    if (!ok && d->unavailable_words) {
                        s->suppressed=true; ok=true;
                    }
                }
            }
        }
    }
    s->in_callback=false;
    if (!ok) s->failed=true;
    return ok;
}

bool theron_v1_incremental_scanout_event(void *opaque,TheronV1HostScanEvent event,
    unsigned line,int flags)
{
    TheronV1IncrementalScanout *s=opaque;
    if (!binding_valid(s) || s->failed || s->in_callback || !s->line->busy)
        return false;
    if (event==THERON_HOST_SCAN_DRAW) {
        if (!s->line->draw_phase_enabled || !s->draw_pending) return false;
        s->draw_pending=false;
        return scanout_sample(s,THERON_HOST_SCAN_LINE_STARTED,s->draw_line,0);
    }
    bool ok=true;
    if (event==THERON_HOST_SCAN_LINE_STARTED && s->line->draw_phase_enabled) {
        if (s->draw_pending) return false;
        s->draw_pending=true;
        s->draw_line=line;
        s->draw_counter=s->line->display->scan.display_counter;
        s->draw_burst=s->line->display->dma_burst;
    } else {
        ok=scanout_sample(s,event,line,flags);
    }
    if (ok) {
        s->in_callback=true;
        ok=s->callback(s->context,event,line,flags);
        s->in_callback=false;
    }
    if (!ok) s->failed=true;
    return ok;
}
bool theron_v1_incremental_scanout_finish(TheronV1IncrementalScanout *s)
{
    if (!binding_valid(s) || s->failed || s->in_callback || s->line->busy ||
        s->line->faulted || !s->line->between_frames ||
        s->line->display->scan.active || s->line->master.phase || (!s->started && !s->suppressed) ||
        s->line->master.completed_lines<s->first_line ||
        s->line->master.completed_lines-s->first_line!=s->lines) return false;
    Theron_V1_Viewport *v=s->input.viewport;
    if (!viewport_valid(v) || v->fb.data!=s->original_fb || v->fb.w!=s->original_w ||
        v->fb.h!=s->original_h || v->fb.stride!=s->original_stride) {
        s->failed=true; return false;
    }
    if (s->draw_pending || s->line->draw_pending) return false;
    s->line->draw_phase_enabled=false;
    if (s->suppressed) {
        /* Retain the last complete image for presentation. Its pixels no
         * longer describe the current scan, so it cannot guide input. */
        v->native_vdc_frame_current=0;
        *s=(TheronV1IncrementalScanout){0}; return true;
    }
    if (!theron_v1_vce_scan_finish(&s->frame)) { s->failed=true; return false; }
    if (s->input.project_display) {
        /* PCE Fast's default visible rectangle is physical lines 18..249.
         * Its horizontal target offset is CalcStartEnd minus 136 and xs.
         * Keep the active raster in staging and publish a complete image. */
        static const unsigned widths[]={256u,341u,512u};
        unsigned w=widths[s->projection_dot], h=232u;
        uint32_t *display=malloc((size_t)w*h*sizeof(*display));
        if (!display) { s->failed=true; return false; }
        for (unsigned y=0;y<h;++y) {
            uint32_t *out=display+(size_t)y*w;
            for (unsigned x=0;x<w;++x) out[x]=s->border[y];
            int row=(int)y-s->projection_y;
            if (row<0 || (unsigned)row>=s->frame.height) continue;
            const uint32_t *in=s->frame.pixels+(size_t)row*s->frame.stride;
            for (unsigned x=0;x<s->frame.width && (int)x<s->projection_width;++x) {
                int target=s->projection_x+(int)x;
                if (target>=0 && (unsigned)target<w) out[target]=in[x];
            }
        }
        bool published=theron_vp_publish_native_scanout(v,display,w,(size_t)w*h,w,h);
        free(display);
        if (!published) { s->failed=true; return false; }
        v->native_projection.width=(int)w;
        v->native_projection.height=(int)h;
        v->native_projection.x=s->projection_x;
        v->native_projection.y=s->projection_y;
        v->native_projection.active_width=(int)s->frame.width;
        v->native_projection.active_height=(int)s->frame.height;
    } else if (!theron_vp_publish_native_scanout(v,s->frame.pixels,s->frame.stride,
            s->frame.capacity,s->frame.width,s->frame.height)) {
        s->failed=true; return false;
    }
    *s=(TheronV1IncrementalScanout){0};
    return true;
}
bool theron_v1_incremental_scanout_abort(TheronV1IncrementalScanout *s)
{
    if (!s || s->in_callback || (s->line && s->line->busy)) return false;
    if (s->line && s->line->context==s) {
        s->line->draw_pending=false;
        s->line->draw_phase_enabled=false;
    }
    *s=(TheronV1IncrementalScanout){0};
    return true;
}
