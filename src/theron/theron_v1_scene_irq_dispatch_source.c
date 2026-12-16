#include "theron_v1_scene_irq_dispatch_source.h"

TheronV1SceneIrqDispatch theron_v1_scene_irq_dispatch_source(
    TheronV1SceneClock *clock, Theron_V1_CddaSequence *sequence,
    uint8_t status, uint8_t zp08, const TheronV1SceneIrqDisplayWork *display)
{
    if (!clock || !sequence || clock->irq.stage)
        return THERON_SCENE_IRQ_INVALID;
    if (!theron_v1_scene_clock_irq_begin(clock, sequence, status))
        return THERON_SCENE_IRQ_SKIPPED;
    Theron_V1_CddaIrqRoute route = theron_v1_scene_clock_irq_route(clock, zp08);
    if (route == THERON_V1_CDDA_IRQ_BUSY)
        return THERON_SCENE_IRQ_BUSY;
    if (route != THERON_V1_CDDA_IRQ_DISPLAY)
        return THERON_SCENE_IRQ_INVALID;
    if (!display || !theron_v1_scene_irq_display_work(display->palette,
            display->ram_28bc, display->ram_size, display->vce, display->vdc,
            display->zp05, display->zp06, display->d6ed, display->context))
        return THERON_SCENE_IRQ_DISPLAY_UNSUPPORTED;
    return THERON_SCENE_IRQ_DISPLAY;
}
