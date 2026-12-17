#include "theron_v1_vdc_scan_clock.h"

bool theron_v1_vdc_scan_frame_begin(Theron_V1_VdcScanClock *clock,
    const Theron_V1_VdcDevice *vdc)
{
    if (!clock || !vdc || clock->active) return false;
    unsigned vsr = vdc->ports.registers[0x0c];
    unsigned vds = (vsr >> 8u) & 0xffu, vsw = vsr & 0x1fu;
    unsigned vdw = vdc->ports.registers[0x0d] & 0x1ffu;
    unsigned vcr = vdc->ports.registers[0x0e] & 0xffu;
    unsigned blank = vds + vsw + vdw + 1u;
    *clock = (Theron_V1_VdcScanClock){
        .display_wrap = vds + vsw + vdw + vcr + 3u,
        .display_start_counter = vds + vsw,
        .display_height = vdw + 1u,
        .vblank_counter = blank > 261u ? 261u : blank,
        .active = true
    };
    return true;
}

int theron_v1_vdc_scan_line_begin(Theron_V1_VdcScanClock *clock,
    Theron_V1_VdcDevice *vdc)
{
    if (!clock || !vdc || !clock->active || clock->line_started)
        return THERON_V1_SCAN_INVALID;
    int event = THERON_V1_SCAN_NONE;
    if (clock->display_counter == clock->vblank_counter) {
        Theron_V1_VdcSatResult sat = theron_v1_vdc_device_vblank(vdc);
        if (sat == THERON_V1_SAT_DMA_INVALID) return THERON_V1_SCAN_INVALID;
        event = THERON_V1_SCAN_VBLANK;
        if (sat == THERON_V1_SAT_DMA_COPIED) event |= THERON_V1_SCAN_SAT_COPIED;
    }
    clock->line_started = true;
    return event;
}

int theron_v1_vdc_scan_line_end(Theron_V1_VdcScanClock *clock,
    Theron_V1_VdcDevice *vdc, uint8_t vce_control)
{
    if (!clock || !vdc || !clock->active || !clock->line_started)
        return THERON_V1_SCAN_INVALID;
    unsigned before = vdc->sat_dma.scanlines_to_completion;
    theron_v1_vdc_device_scanline_end(vdc);
    int event = before == 1u && (vdc->ports.registers[0x0f] & 1u)
        ? THERON_V1_SCAN_SAT_IRQ : THERON_V1_SCAN_NONE;
    if (++clock->display_counter == clock->display_wrap)
        clock->display_counter = 0;
    clock->line_started = false;
    clock->line = (clock->line + 1u) % ((vce_control & 4u) ? 263u : 262u);
    if (!clock->line) clock->active = false;
    return event;
}
