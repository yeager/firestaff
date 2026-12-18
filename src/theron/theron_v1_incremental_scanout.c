#include "theron_v1_incremental_scanout.h"
#include <stdint.h>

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
    for (unsigned i=0;i<5;++i) result.timing[i]=d->ports.registers[0x0au+i];
    *s=result;
    return true;
}
bool theron_v1_incremental_scanout_event(void *opaque,TheronV1HostScanEvent event,
    unsigned line,int flags)
{
    TheronV1IncrementalScanout *s=opaque;
    if (!binding_valid(s) || s->failed || s->in_callback || !s->line->busy)
        return false;
    s->in_callback=true;
    TheronV1VdcDisplayClock *clock=s->line->display;
    const Theron_V1_VdcScanClock *scan=&clock->scan;
    bool ok=true;
    if (event==THERON_HOST_SCAN_LINE_STARTED) {
        if (line!=scan->line || !scan->line_started ||
            s->lines>=524u || s->line->master.completed_lines<s->first_line ||
            s->line->master.completed_lines-s->first_line!=s->lines+1u) ok=false;
        else ++s->lines;
        unsigned first=scan->display_start_counter, height=scan->display_height;
        unsigned dc=scan->display_counter;
        if (ok && dc>=first && dc-first<height) {
            Theron_V1_VdcDevice *d=clock->device;
            if (s->suppressed) {
                /* No partial frame is ever published while boot VRAM is unknown. */
            } else if (clock->vblank_phase || height!=s->input.height ||
                first+height!=scan->vblank_counter ||
                dc-first!=s->frame.next_line)
                ok=false;
            /* Vertical timing is latched at frame origin by the scan clock.
             * HSR/HDR remain live at the draw boundary. */
            for (unsigned i=0;ok && !s->suppressed && i<2;++i)
                if (d->ports.registers[0x0au+i]!=s->timing[i]) ok=false;
            if (ok && !s->suppressed) {
                uint8_t control=*s->input.vce_control & 7u;
                if (s->started && control!=s->active_control) ok=false;
                else {
                    s->started=true; s->active_control=control;
                    if (clock->dma_burst)
                        ok=theron_v1_vce_scan_overscan_line(&s->frame,s->input.vce,
                            *s->input.vce_control);
                    else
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
    if (ok) ok=s->callback(s->context,event,line,flags);
    s->in_callback=false;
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
    if (s->suppressed) {
        /* Retain the last complete image for presentation. Its pixels no
         * longer describe the current scan, so it cannot guide input. */
        v->native_vdc_frame_current=0;
        *s=(TheronV1IncrementalScanout){0}; return true;
    }
    if (!theron_v1_vce_scan_finish(&s->frame)) { s->failed=true; return false; }
    if (!theron_vp_publish_native_scanout(v,s->frame.pixels,s->frame.stride,
            s->frame.capacity,s->frame.width,s->frame.height)) {
        s->failed=true; return false;
    }
    *s=(TheronV1IncrementalScanout){0};
    return true;
}
bool theron_v1_incremental_scanout_abort(TheronV1IncrementalScanout *s)
{
    if (!s || s->in_callback || (s->line && s->line->busy)) return false;
    *s=(TheronV1IncrementalScanout){0};
    return true;
}
