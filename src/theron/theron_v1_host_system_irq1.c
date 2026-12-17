#include "theron_v1_host_system_irq1.h"

static bool matches(const TheronV1HostCpuIrqBus *b,uint16_t pc,
    const uint8_t *bytes,size_t n)
{
    for (size_t i=0;i<n;i++)
        if (b->peek(b->context,(uint16_t)(pc+i))!=bytes[i]) return false;
    return true;
}

TheronV1HostSystemIrqResult theron_v1_host_system_irq1_dispatch(
    const TheronV1SystemIrq1Source *source,TheronV1SceneHostIrq *host,
    TheronV1SystemIrq1Cpu *cpu,TheronV1HostVdcBus *adapter,
    const TheronV1HostCpuIrqBus *bus,TheronV1SceneLiveIrq *irq,
    TheronV1SceneClock *clock,Theron_V1_CddaSequence *sequence,
    TheronV1SceneSpriteIrq *sprites,TheronV1SceneJoypadIrq *pad,
    const TheronV1SceneLiveDisplay *display,uint8_t *status,
    TheronV1SceneLiveIrqResult *route)
{
    static const uint8_t game[]={0x48,0x5a,0xda,0xad,0,0,0x29,4,
                                 0xf0,4,0xfa,0x7a,0x68,0x40};
    if (!source || !source->ready || !host || !host->accepted ||
        !host->accepted->device || !cpu || cpu->core.pc!=0xe870u ||
        (cpu->core.p&0x24u)!=4u || !adapter || !adapter->mpr ||
        !adapter->memory || adapter->video!=host->accepted ||
        adapter->mpr[0]!=0xffu || adapter->mpr[1]!=0xf8u ||
        adapter->mpr[7]!=0u || !bus || bus->context!=adapter ||
        !bus->advance || !bus->last_cycle || !bus->read || !bus->peek ||
        !bus->write || !irq || irq->stage || !clock || clock->irq.stage ||
        !sequence || !sprites || !pad || !status || !route ||
        (display && display->vdc!=adapter->video->device))
        return THERON_HOST_SYSIRQ_INVALID;

    bool game_path=(bus->peek(bus->context,0x20f5u)&2u)!=0;
    if (game_path) {
        uint16_t target=(uint16_t)(bus->peek(bus->context,0x2202u) |
            ((uint16_t)bus->peek(bus->context,0x2203u)<<8));
        if (adapter->mpr[2]!=0x68u || target!=(source->jp?0x42bcu:0x42bfu) ||
            !matches(bus,target,game,sizeof game))
            return THERON_HOST_SYSIRQ_INVALID;
    }

    /* The three source projections below implement the authenticated
     * System Card prefix. No BIOS ROM is required on the runtime bus. */
    TheronV1SystemIrq1Source native=*source;
    native.native_bios=true;
    TheronV1SystemIrq1Route r=theron_v1_system_irq1_enter(&native,host,cpu,bus);
    if (r==THERON_SYSTEM_IRQ1_WORK) {
        r=theron_v1_system_irq1_work_prefix(&native,host,cpu,bus);
        if (r==THERON_SYSTEM_IRQ1_CONTINUE) return THERON_HOST_SYSIRQ_SYSTEM_CONTINUE;
        if (r==THERON_SYSTEM_IRQ1_DEVICE_WORK) return THERON_HOST_SYSIRQ_DEVICE_WORK;
        return THERON_HOST_SYSIRQ_INTERRUPTED;
    }
    if (r!=THERON_SYSTEM_IRQ1_OTHER_VECTOR ||
        theron_v1_system_irq1_direct(&native,host,cpu,bus)!=THERON_SYSTEM_IRQ1_GAME_STATUS)
        return THERON_HOST_SYSIRQ_INTERRUPTED;
    uint8_t zp08=bus->peek(bus->context,0x2008u);
    r=theron_v1_system_irq1_game_status(&native,host,cpu,adapter,bus,
        irq,clock,sequence,sprites,pad,zp08,display,status,route);
    return r==THERON_SYSTEM_IRQ1_GAME_DISPATCHED ?
        THERON_HOST_SYSIRQ_GAME : THERON_HOST_SYSIRQ_INTERRUPTED;
}
