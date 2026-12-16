#include "theron_v1_scene_intervening_draw.h"
#include "theron_v1_scene_intervening_glyph.h"
#include "theron_v1_scene_intervening_blit.h"
#include "theron_v1_track02.h"

#include <stdlib.h>
#include <string.h>

static bool command_region(const TheronV1SceneAssets *assets,
    TheronV1SceneCommandRegion *region)
{
    if (!strcmp(assets->track02_md5, THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(assets->track02_md5, THERON_TRACK02_MD5_JP_ISO))
        *region = THERON_SCENE_COMMAND_JP;
    else if (!strcmp(assets->track02_md5, THERON_TRACK02_MD5_US_BIN) ||
             !strcmp(assets->track02_md5, THERON_TRACK02_MD5_US_ISO))
        *region = THERON_SCENE_COMMAND_US;
    else return false;
    return true;
}

static bool draw(Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font, TheronV1SceneCommandRegion region,
    const TheronV1SceneInterveningCommand commands[THERON_SCENE_INTERVENING_MAX])
{
    const uint8_t (*surfaces)[8] = (const uint8_t (*)[8])assets->surfaces.entries;
    size_t count = sizeof assets->surfaces.entries / sizeof surfaces[0];
    for (unsigned i = 0; i < 6u; ++i)
        if (!theron_v1_scene_intervening_glyph_to_vdc(device, region,
                &commands[i], font, surfaces, count)) return false;
    return theron_v1_scene_intervening_blit_to_vdc(device, &commands[6],
                                                   surfaces, count);
}

bool theron_v1_scene_intervening_draw_to_vdc(
    Theron_V1_VdcDevice *device, const TheronV1SceneAssets *assets,
    const TheronV1CompactFont *font, uint8_t stage, uint8_t direction_2957,
    const uint8_t rows_2cfb[16])
{
    TheronV1SceneCommandRegion region;
    TheronV1SceneInterveningCommand commands[THERON_SCENE_INTERVENING_MAX];
    size_t count;
    if (!device || !assets || !assets->ready || !font || !font->ready ||
        !rows_2cfb || stage >= 4u || rows_2cfb[stage] ||
        !memchr(assets->track02_md5, 0, sizeof assets->track02_md5) ||
        !command_region(assets, &region) ||
        !theron_v1_scene_intervening_plan(region, stage, direction_2957,
            rows_2cfb, commands, &count) || count != 7u) return false;

    /* Validate the complete sequence before notifying the live observer. */
    Theron_V1_VdcDevice *trial = malloc(sizeof *trial);
    if (!trial) return false;
    *trial = *device;
    trial->vwr_observer = NULL;
    trial->vwr_observer_context = NULL;
    bool valid = draw(trial, assets, font, region, commands);
    free(trial);
    if (!valid) return false;
    return draw(device, assets, font, region, commands);
}
