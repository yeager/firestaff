#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_palette.h"
#include <string.h>

uint32_t theron_v1_vce_color_rgba(uint16_t color, uint8_t control)
{
    if (!(control & 0x80u)) return tqr_bgr333_to_rgba(color);
    /* PCE Fast VDC_SetPixelFormat, vdc.cpp:266-400, default colorburst removal.
     * Each 3-bit channel expands to 36*n before the weighted sum. */
    unsigned r=((color>>3u)&7u)*36u;
    unsigned g=((color>>6u)&7u)*36u;
    unsigned b=(color&7u)*36u;
    unsigned y=(300u*r+589u*g+111u*b+500u)/1000u;
    return 0xff000000u | (y<<16u) | (y<<8u) | y;
}

bool theron_v1_vdc_vce_render_frame(const Theron_V1_VdcDevice *vdc,
    const TheronV1VcePalettePorts *vce, uint16_t scroll_x, uint16_t scroll_y,
    unsigned width, unsigned height, uint32_t *pixels, size_t stride,
    size_t pixel_count) {
    uint16_t line[1024];
    uint32_t colors[THERON_V1_VCE_COLORS];
    if (!vdc || !vce || !pixels || !width || width > 1024u || !height ||
        height > 1024u || stride < width || pixel_count < width ||
        (size_t)(height - 1u) > (pixel_count - width) / stride)
        return false;
    for (size_t i = 0; i < THERON_V1_VCE_COLORS; ++i)
        colors[i] = tqr_bgr333_to_rgba(vce->colors[i]);
    for (unsigned y = 0; y < height; ++y) {
        if (!theron_v1_vdc_device_render_line(vdc, y, scroll_x, scroll_y,
                                              width, line))
            return false;
        for (unsigned x = 0; x < width; ++x)
            pixels[(size_t)y * stride + x] = colors[line[x] & 0x1ffu];
    }
    return true;
}

static bool scan_layout_valid(const TheronV1VceScanFrame *frame)
{
    return frame && frame->pixels && frame->width && frame->width<=1024u &&
        frame->height && frame->height<=1024u && frame->stride>=frame->width &&
        frame->capacity>=frame->width && (size_t)(frame->height-1u) <=
        (frame->capacity-frame->width)/frame->stride;
}

bool theron_v1_vce_scan_begin(TheronV1VceScanFrame *frame, uint32_t *pixels,
    size_t stride, size_t capacity, unsigned width, unsigned height)
{
    if (!frame || frame->active || frame->finished || !pixels || !width || width > 1024u ||
        !height || height > 1024u || stride < width || capacity < width ||
        (size_t)(height-1u) > (capacity-width)/stride) return false;
    *frame=(TheronV1VceScanFrame){pixels,stride,capacity,width,height,0,true,false};
    return true;
}

bool theron_v1_vce_scan_overscan_line(TheronV1VceScanFrame *frame,
    const TheronV1VcePalettePorts *vce, uint8_t control)
{
    if (!scan_layout_valid(frame) || !frame->active || frame->finished ||
        !vce || frame->next_line>=frame->height) return false;
    uint32_t *out=frame->pixels+(size_t)frame->next_line*frame->stride;
    uint32_t color=theron_v1_vce_color_rgba(vce->colors[0x100],control);
    for (unsigned x=0;x<frame->width;++x) out[x]=color;
    ++frame->next_line;
    return true;
}

bool theron_v1_vce_scan_line_control(TheronV1VceScanFrame *frame,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce,
    uint16_t background_x, uint16_t background_y, uint8_t control)
{
    uint16_t line[1024];
    if (!scan_layout_valid(frame) || !frame->active || frame->finished || !vdc || !vce ||
        frame->next_line >= frame->height) return false;
    unsigned y=frame->next_line;
    if (!(vdc->ports.registers[5]&0xc0u)) {
        /* With both layers disabled the VDC emits background color $000.
         * No BAT, pattern or SAT fetch is required for this line. */
        uint32_t *out=frame->pixels+(size_t)y*frame->stride;
        uint32_t backdrop=theron_v1_vce_color_rgba(vce->colors[0],control);
        for (unsigned x=0;x<frame->width;++x) out[x]=backdrop;
        ++frame->next_line;
        return true;
    }
    /* The device renderer adds y for the background and uses y for SAT
     * selection. Cancel that addition when the caller supplies live BG Y. */
    if (!theron_v1_vdc_device_render_line(vdc,y,background_x,
        (uint16_t)(background_y-y),frame->width,line)) return false;
    uint32_t *out=frame->pixels+(size_t)y*frame->stride;
    for (unsigned x=0;x<frame->width;++x)
        out[x]=theron_v1_vce_color_rgba(vce->colors[line[x]&0x1ffu],control);
    ++frame->next_line;
    return true;
}

bool theron_v1_vce_scan_line(TheronV1VceScanFrame *frame,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce,
    uint16_t background_x, uint16_t background_y)
{
    return theron_v1_vce_scan_line_control(frame,vdc,vce,background_x,background_y,0);
}

bool theron_v1_vce_scan_finish(TheronV1VceScanFrame *frame)
{
    if (!scan_layout_valid(frame) || !frame->active || frame->finished ||
        frame->next_line!=frame->height) return false;
    frame->active=false;
    frame->finished=true;
    return true;
}

bool theron_v1_vce_scan_publish(TheronV1VceScanFrame *frame, uint32_t *destination,
    size_t stride, size_t capacity)
{
    if (!scan_layout_valid(frame) || frame->active || !frame->finished ||
        frame->next_line!=frame->height || !destination || stride<frame->width ||
        capacity<frame->width || (size_t)(frame->height-1u) >
        (capacity-frame->width)/stride) return false;
    size_t source_count=(size_t)(frame->height-1u)*frame->stride+frame->width;
    size_t dest_count=(size_t)(frame->height-1u)*stride+frame->width;
    if (source_count>UINTPTR_MAX/sizeof(uint32_t) ||
        dest_count>UINTPTR_MAX/sizeof(uint32_t)) return false;
    uintptr_t a=(uintptr_t)frame->pixels, b=(uintptr_t)destination;
    uintptr_t an=source_count*sizeof(uint32_t), bn=dest_count*sizeof(uint32_t);
    if (an>UINTPTR_MAX-a || bn>UINTPTR_MAX-b || (a<b+bn && b<a+an))
        return false;
    for (unsigned y=0;y<frame->height;++y)
        memcpy(destination+(size_t)y*stride,frame->pixels+(size_t)y*frame->stride,
            (size_t)frame->width*sizeof(uint32_t));
    frame->finished=false;
    return true;
}

void theron_v1_vce_scan_abort(TheronV1VceScanFrame *frame)
{
    if (frame) *frame=(TheronV1VceScanFrame){0};
}

bool theron_v1_vce_compact_frame(const TheronV1VcePalettePorts *vce,
    const uint16_t *source, size_t count, uint8_t *indexed,
    TheronV1HostPalette *palette) {
    uint16_t lookup[THERON_V1_VCE_COLORS];
    TheronV1HostPalette result = {0};
    if (!vce || !source || !count || !indexed || !palette) return false;
    for (size_t i = 0; i < THERON_V1_VCE_COLORS; ++i) lookup[i] = 0xffffu;
    /* Discover all source entries before changing either output. */
    for (size_t i = 0; i < count; ++i) {
        uint16_t index = source[i];
        if (index >= THERON_V1_VCE_COLORS) return false;
        if (lookup[index] == 0xffffu) {
            if (result.count == THERON_V1_HOST_PALETTE_COLORS) return false;
            lookup[index] = (uint16_t)result.count;
            result.source_indices[result.count] = index;
            result.rgba[result.count] = tqr_bgr333_to_rgba(vce->colors[index]);
            ++result.count;
        }
    }
    for (size_t i = 0; i < count; ++i) indexed[i] = (uint8_t)lookup[source[i]];
    *palette = result;
    return true;
}
