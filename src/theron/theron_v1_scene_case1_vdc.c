#include "theron_v1_scene_case1_vdc.h"
#include "theron_v1_rect_vdc.h"
#include "theron_v1_outline_vdc.h"

bool theron_v1_scene_case1_to_vdc(Theron_V1_VdcDevice *device,
    uint8_t flags, uint16_t bounds, uint8_t stage, uint8_t stage_capacity,
                                uint8_t selected_champion,
    const uint8_t (*surfaces)[8], size_t surface_count)
{
    TheronV1SceneCase1Plan plan;
    TheronV1RectSurface surface;
    if (!device || !surfaces ||
        !theron_v1_scene_case1_plan(flags, bounds, stage, stage_capacity, selected_champion, &plan) ||
        plan.surface_index >= surface_count ||
        !theron_v1_rect_surface_decode(surfaces[plan.surface_index], &surface))
        return false;

    /* All three source commands are inside the first rectangle. Check the
     * complete tile range before issuing any VWR writes. The bridges require
     * an increment of one word and reject wrapping beyond physical VRAM. */
    const unsigned right = (unsigned)plan.rectangle[1] + plan.rectangle[3] - 1u;
    const unsigned bottom = (unsigned)plan.rectangle[2] + plan.rectangle[4] - 1u;
    if ((surface.row_stride_words & 15u) ||
        (device->ports.registers[5] & 0x1800u) ||
        right >= (unsigned)surface.row_stride_words / 2u)
        return false;
    const size_t last = (size_t)surface.base_word +
        (bottom / 8u) * (size_t)surface.row_stride_words +
        (right / 8u) * 16u + 15u;
    if (last >= THERON_V1_VDC_VRAM_WORDS)
        return false;
    for (unsigned i = 0; i < 2; ++i) {
        const uint8_t *line = plan.outline[i];
        if (line[0] == 255u || line[1] < line[0] ||
            (unsigned)line[1] - line[0] == 255u || line[3] <= line[2] ||
            line[0] < plan.rectangle[1] || line[1] > right ||
            line[2] < plan.rectangle[2] || line[3] > bottom)
            return false;
    }

    /* Preserve source command order. The existing VDC bridges expand each
     * command into tile writes, so this is not a CPU-cycle trace. */
    if (!theron_v1_rect_draw_to_vdc(device, &surface, plan.rectangle))
        return false;
    for (unsigned i = 0; i < 2; ++i)
        if (!theron_v1_outline_to_vdc(device, &surface,
                                      plan.outline_color[i], plan.outline[i]))
            return false;
    return true;
}
