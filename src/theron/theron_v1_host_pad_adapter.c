#include "theron_v1_host_pad_adapter.h"

TheronV1PadReads theron_v1_host_pad_reads(uint8_t held)
{
    TheronV1PadReads result;
    result.first=(uint8_t)((~(held>>4u))&15u);
    result.second=(uint8_t)((~held)&15u);
    return result;
}

TheronV1ScenePadResult theron_v1_host_pad_latch(
    TheronV1SceneJoypadIrq *state,uint8_t held)
{
    TheronV1PadReads reads=theron_v1_host_pad_reads(held);
    return theron_v1_scene_pad_latch(state,reads.first,reads.second);
}

TheronV1SceneLiveIrqResult theron_v1_host_irq_sample_pad(
    TheronV1SceneLiveIrq *irq,uint8_t held)
{
    TheronV1PadReads reads=theron_v1_host_pad_reads(held);
    return theron_v1_scene_live_irq_pad(irq,reads.first,reads.second);
}
