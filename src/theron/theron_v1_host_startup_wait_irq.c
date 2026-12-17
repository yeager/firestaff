#include "theron_v1_host_startup_wait_irq.h"

TheronV1HostStartupWaitResult theron_v1_host_startup_wait_irq_step(
    const TheronV1StartupSequenceSource *source,TheronV1StartupSequence *state,
    TheronV1SystemIrq1Cpu *cpu,uint8_t mpr[8],const TheronV1HostCpuIrqBus *bus,
    const TheronV1SceneClock *clock,TheronV1VdcDisplayClock *video,
    TheronV1SceneHostIrq *host,uint16_t *vector,TheronV1CpuIrqSample *sample)
{
    if (!source || !source->ready || !state ||
        (state->phase!=4u && state->phase!=6u) || !cpu || !mpr ||
        !bus || !bus->advance || !bus->last_cycle || !bus->read ||
        !bus->peek || !bus->write || !clock || !video || !video->device ||
        !host || host->accepted || !vector || !sample)
        return THERON_HOST_START_WAIT_INVALID;
    uint16_t cmp=source->wait.wait.jp ? 0x452bu : 0x4531u;
    if (cpu->core.pc!=cmp && cpu->core.pc!=(uint16_t)(cmp+3u))
        return THERON_HOST_START_WAIT_INVALID;
    TheronV1SceneWaitHardware hw={bus->context,bus->advance,bus->last_cycle};
    TheronV1StartupTiming timing;
    uint16_t selected=0;
    TheronV1StartupSequenceResult r=theron_v1_startup_sequence_step_timed(
        source,state,cpu,mpr,bus,clock,video,host,&hw,&selected,&timing);
    if (r==THERON_SEQUENCE_INVALID) return THERON_HOST_START_WAIT_INVALID;
    *vector=selected;
    if (r==THERON_SEQUENCE_VDC_IRQ) {
        if (!theron_v1_host_cpu_irq_enter(host,&cpu->core,bus,sample))
            return THERON_HOST_START_WAIT_INVALID;
        return THERON_HOST_START_WAIT_IRQ_ENTERED;
    }
    if (r==THERON_SEQUENCE_OTHER_IRQ) return THERON_HOST_START_WAIT_OTHER_IRQ;
    return THERON_HOST_START_WAIT_CONTINUE;
}
