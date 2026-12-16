#include "csb_v1_magic_map_presentation_pc34_compat.h"

#include <string.h>

CSB_PanelDrawRoute csb_v1_f0292_panel_route_pc34_compat(
    const CSB_F0292PanelInput *input)
{
    if (!input || !(input->champion_attributes & 0x0800u) ||
        !input->is_inventory_champion) return CSB_PANEL_NO_DRAW;
    if (input->pressing_mouth) return CSB_PANEL_F0345_FOOD;
    if (!input->pressing_eye) return CSB_PANEL_F0347_ACTION_HAND;
    if (input->leader_empty_handed) return CSB_PANEL_F0351_STATISTICS;
    /* PANEL.C C09/C10 are the only eye-held scroll panels redrawn here. */
    if (input->panel_content == 9 || input->panel_content == 10)
        return CSB_PANEL_F0342_LEADER_OBJECT;
    return CSB_PANEL_NO_DRAW;
}

int16_t csb_v1_magic_map_random_four_pc34_compat(void *context)
{
    CSB_MagicMapRandom *random = context;
    if (!random) return 0;
    /* ReDMCSB BASE.C F0029, G0349. Unsigned arithmetic wraps at 32 bits. */
    random->seed = random->seed * UINT32_C(0xbb40e62d) + UINT32_C(11);
    ++random->draws;
    return (int16_t)((random->seed >> 8) & 3u);
}

int csb_v1_magic_map_present_event_pc34_compat(
    CSB_MagicMapPresentation *presentation, CSB_MagicMapSourceEvent event,
    uint32_t *native_seed, CSB_MagicMapCompose compose, void *context)
{
    CSB_MagicMapRaster raster;
    CSB_MagicMapRandom random;
    if (!presentation || !native_seed || !compose ||
        (event != CSB_MAGIC_MAP_F0347_OPEN_OR_CHANGE &&
         event != CSB_MAGIC_MAP_F0342_DIRECT &&
         event != CSB_MAGIC_MAP_F0292_REFRESH)) return 0;
    memset(&raster, 0, sizeof(raster));
    random.seed = *native_seed;
    random.draws = 0;
    if (!compose(context, &raster, &random)) return 0;
    presentation->raster = raster;
    ++presentation->generation;
    presentation->valid = 1;
    *native_seed = random.seed;
    return 1;
}

int csb_v1_magic_map_repaint_pc34_compat(
    const CSB_MagicMapPresentation *presentation, uint8_t *destination,
    int width, int height, int x, int y)
{
    int sx, sy;
    if (!presentation || !presentation->valid || !destination ||
        width <= 0 || height <= 0) return 0;
    for (sy = 0; sy < CSB_MAGIC_MAP_PANEL_HEIGHT; ++sy) {
        int64_t dy = (int64_t)y + sy;
        if (dy < 0 || dy >= height) continue;
        for (sx = 0; sx < CSB_MAGIC_MAP_PANEL_WIDTH; ++sx) {
            int64_t dx = (int64_t)x + sx;
            int index = sy * CSB_MAGIC_MAP_PANEL_WIDTH + sx;
            if (dx < 0 || dx >= width || !presentation->raster.coverage[index])
                continue;
            destination[(size_t)dy * (size_t)width + (size_t)dx] =
                presentation->raster.pixels[index];
        }
    }
    return 1;
}

void csb_v1_magic_map_invalidate_pc34_compat(CSB_MagicMapPresentation *presentation)
{
    if (presentation) presentation->valid = 0;
}
