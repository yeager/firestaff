#include "theron_v1_scene_case0.h"
#include "theron_v1_rect_vdc.h"

bool theron_v1_scene_case0_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t stage, uint8_t stage_capacity,
    const uint8_t (*surfaces)[8], size_t surface_count)
{
    static const uint8_t rectangle[5] = {0, 0, 0, 0x48, 0x1d};
    TheronV1RectSurface surface;
    size_t index = (size_t)stage + 3u;
    if (!device || !surfaces || !stage_capacity || stage_capacity > 8u ||
        stage >= stage_capacity || index >= surface_count ||
        !theron_v1_rect_surface_decode(surfaces[index], &surface))
        return false;
    /* $4E3F calls $48A8 with the inline rectangle, then $4E47
     * branches to the common return. The rectangle bridge preflights
     * the entire range before issuing any VWR writes. */
    return theron_v1_rect_draw_to_vdc(device, &surface, rectangle);
}
