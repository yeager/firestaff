#include "theron_v1_scene_host_irq.h"

TheronV1SceneHostIrqResult theron_v1_scene_host_irq_accept(
    TheronV1SceneHostIrq *host, TheronV1VdcDisplayClock *vdc_clock,
    bool cpu_irq_enabled)
{
    if (!host || host->accepted || !vdc_clock || !vdc_clock->device)
        return THERON_HOST_IRQ_INVALID;
    if (!vdc_clock->irq_asserted) return THERON_HOST_IRQ_IDLE;
    if (!cpu_irq_enabled) return THERON_HOST_IRQ_MASKED;
    host->accepted = vdc_clock;
    return THERON_HOST_IRQ_ACCEPTED;
}

bool theron_v1_scene_host_irq_read_dispatch(
    TheronV1SceneHostIrq *host, TheronV1SceneLiveIrq *irq,
    TheronV1SceneClock *clock, Theron_V1_CddaSequence *sequence,
    TheronV1SceneSpriteIrq *sprites, TheronV1SceneJoypadIrq *pad,
    uint8_t zp08, const TheronV1SceneLiveDisplay *display,
    uint8_t *status, TheronV1SceneLiveIrqResult *route)
{
    if (!host || !host->accepted || !host->accepted->device ||
        !irq || irq->stage || !clock || clock->irq.stage || !sequence ||
        !sprites || !pad || !status || !route ||
        (display && display->vdc != host->accepted->device))
        return false;
    if (!theron_v1_vdc_display_status_read(host->accepted, status))
        return false;
    host->accepted = NULL;
    *route = theron_v1_scene_live_irq_begin(irq, clock, sequence, sprites,
                                          pad, *status, zp08, display);
    return true;
}
