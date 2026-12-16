#include "theron_v1_display_frame.h"

bool theron_vp_publish_native_display_start(Theron_V1_Viewport *viewport,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce)
{
    if (!viewport || !vdc || !vce) return false;
    /* HuC6270 HDR.HDW and VDR.VDW encode the active dimensions minus
     * one. At the first active line the background Y counter reloads
     * BYR, and X uses BXR. Subsequent lines advance the Y counter. */
    unsigned width = ((vdc->ports.registers[0x0b] & 0x7fu) + 1u) * 8u;
    unsigned height = (vdc->ports.registers[0x0d] & 0x1ffu) + 1u;
    uint16_t x = vdc->ports.registers[0x07] & 0x3ffu;
    uint16_t y = vdc->ports.registers[0x08] & 0x1ffu;
    return theron_vp_publish_native_frame(viewport, vdc, vce, x, y,
                                           width, height);
}
