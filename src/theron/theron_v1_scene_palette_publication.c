#include "theron_v1_scene_palette_publication.h"

TheronV1ScenePalettePublicationRoute theron_v1_scene_palette_publish_begin(
    TheronV1SceneMainDisplay *display, TheronV1SceneMainDisplayRam *ram,
    TheronV1SceneIrqPalette *queue)
{
    if (!display || !ram || !queue || display->route != THERON_MAIN_DISPLAY_MERGE)
        return THERON_PALETTE_PUBLISH_INVALID;
    TheronV1SceneMainDisplayRoute route = theron_v1_scene_main_display_merge(display,ram);
    if (route == THERON_MAIN_DISPLAY_DONE) return THERON_PALETTE_PUBLISH_DONE;
    if (route != THERON_MAIN_DISPLAY_CALL_4398) return THERON_PALETTE_PUBLISH_INVALID;
    theron_v1_scene_irq_palette_init(queue);
    return THERON_PALETTE_PUBLISH_CLEAR_COUNTER;
}

TheronV1ScenePalettePublicationRoute theron_v1_scene_palette_publish_finish(
    TheronV1SceneMainDisplay *display, TheronV1SceneMainDisplayRam *ram)
{
    if (!display || !ram || display->route != THERON_MAIN_DISPLAY_CALL_4398)
        return THERON_PALETTE_PUBLISH_INVALID;
    return theron_v1_scene_main_display_after_4398(display,ram) == THERON_MAIN_DISPLAY_DONE ?
        THERON_PALETTE_PUBLISH_DONE : THERON_PALETTE_PUBLISH_INVALID;
}
