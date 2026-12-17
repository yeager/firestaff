#include "theron_v1_host_cpu_irq.h"

static void push(TheronV1HostCpuIrq *cpu,const TheronV1HostCpuIrqBus *bus,
    uint8_t value)
{
    bus->write(bus->context,(uint16_t)(0x2100u|cpu->sp),value);
    cpu->sp--;
}

static uint8_t pull(TheronV1HostCpuIrq *cpu,const TheronV1HostCpuIrqBus *bus)
{
    cpu->sp++;
    return bus->read(bus->context,(uint16_t)(0x2100u|cpu->sp));
}

bool theron_v1_host_cpu_irq_enter(TheronV1SceneHostIrq *host,
    TheronV1HostCpuIrq *cpu,const TheronV1HostCpuIrqBus *bus,
    TheronV1CpuIrqSample *sample)
{
    if (!host || !host->accepted || !host->accepted->device || !cpu ||
        !bus || !bus->advance || !bus->read || !bus->write ||
        !bus->last_cycle || !sample || (cpu->p&4u)) return false;
    void *ctx=bus->context;
    uint16_t pc=cpu->pc;
    bus->advance(ctx,1); (void)bus->read(ctx,pc);
    bus->advance(ctx,1); (void)bus->read(ctx,(uint16_t)(pc+1u));
    bus->advance(ctx,1); push(cpu,bus,(uint8_t)(pc>>8));
    bus->advance(ctx,1); push(cpu,bus,(uint8_t)pc);
    bus->advance(ctx,1); push(cpu,bus,(uint8_t)(cpu->p&~0x10u));
    cpu->p=(uint8_t)((cpu->p|4u)&~0x28u);
    bus->advance(ctx,1); uint8_t lo=bus->read(ctx,0xfff8u);
    bus->advance(ctx,1); uint8_t hi=bus->read(ctx,0xfff9u);
    cpu->pc=(uint16_t)(lo|((uint16_t)hi<<8));
    *sample=bus->last_cycle(ctx,cpu->p);
    return true;
}

bool theron_v1_host_cpu_rti(TheronV1HostCpuIrq *cpu,
    const TheronV1HostCpuIrqBus *bus,TheronV1CpuIrqSample *sample)
{
    if (!cpu || !bus || !bus->advance || !bus->read || !bus->peek ||
        !bus->last_cycle || !sample || bus->peek(bus->context,cpu->pc)!=0x40u)
        return false;
    void *ctx=bus->context;
    bus->advance(ctx,1); /* opcode fetch */
    cpu->p=pull(cpu,bus);
    uint8_t lo=pull(cpu,bus), hi=pull(cpu,bus);
    cpu->pc=(uint16_t)(lo|((uint16_t)hi<<8));
    bus->advance(ctx,5);
    *sample=bus->last_cycle(ctx,cpu->p);
    return true;
}

TheronV1HostWaitResult theron_v1_host_cpu_wait_step(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock,TheronV1VdcDisplayClock *video,
    TheronV1SceneHostIrq *host,TheronV1HostCpuIrq *cpu,
    const TheronV1HostCpuIrqBus *bus,uint16_t *vector,TheronV1CpuIrqSample *sample)
{
    if (!cpu || !bus || !bus->advance || !bus->read || !bus->write ||
        !bus->last_cycle || !sample || !vector) return THERON_HOST_WAIT_INVALID;
    TheronV1SceneWaitCpu instruction={cpu->pc,0,cpu->p};
    /* The wait keeps the sampled timer in A throughout CMP/BEQ. */
    if (!wait) return THERON_HOST_WAIT_INVALID;
    instruction.a=wait->first;
    TheronV1SceneWaitHardware hardware={bus->context,bus->advance,bus->last_cycle};
    TheronV1SceneWaitStep step=theron_v1_scene_vblank_wait_step(
        source,wait,clock,video,host,&instruction,&hardware,vector);
    if (step==THERON_WAIT_STEP_INVALID) return THERON_HOST_WAIT_INVALID;
    cpu->pc=instruction.pc; cpu->p=instruction.p;
    if (step==THERON_WAIT_STEP_VDC_IRQ) {
        /* Entry preconditions follow from successful wait arbitration and
         * the bus preflight above. */
        if (!theron_v1_host_cpu_irq_enter(host,cpu,bus,sample))
            return THERON_HOST_WAIT_INVALID;
        return THERON_HOST_WAIT_IRQ_ENTERED;
    }
    if (step==THERON_WAIT_STEP_OTHER_IRQ) return THERON_HOST_WAIT_OTHER_IRQ;
    if (step==THERON_WAIT_STEP_PLP) return THERON_HOST_WAIT_PLP;
    return THERON_HOST_WAIT_CONTINUE;
}
