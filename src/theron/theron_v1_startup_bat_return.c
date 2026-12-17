#include "theron_v1_startup_bat_return.h"
#include <string.h>

static uint16_t stack_address(uint8_t sp,unsigned offset)
{
    return (uint16_t)(0x2100u|(uint8_t)(sp+offset));
}
static uint8_t pull(TheronV1SystemIrq1Cpu *cpu,const TheronV1HostCpuIrqBus *bus)
{
    ++cpu->core.sp;
    return bus->read(bus->context,stack_address(cpu->core.sp,0));
}
static void nz(TheronV1SystemIrq1Cpu *cpu)
{
    cpu->core.p=(uint8_t)((cpu->core.p&~0x82u)|(cpu->a&0x80u)|(cpu->a?0u:2u));
}
static bool stack_pair(const TheronV1HostCpuIrqBus *bus,uint8_t sp,
    unsigned offset,uint16_t value)
{
    return bus->peek(bus->context,stack_address(sp,offset))==(uint8_t)value &&
        bus->peek(bus->context,stack_address(sp,offset+1u))==(uint8_t)(value>>8u);
}
TheronV1StartupBatReturn theron_v1_startup_bat_return_step(
    const TheronV1StartupBatCallSource *s,const TheronV1StartupBatCall *call,
    const Theron_V1_StartupDisplay *display,const Theron_V1_VdcDevice *vdc,
    TheronV1SystemIrq1Cpu *cpu,uint8_t mpr[8],const TheronV1HostCpuIrqBus *bus)
{
    if (!s || s->tag!=UINT32_C(0x42415443) || !call || !display || !vdc ||
        !cpu || !mpr || !bus || !bus->peek || !bus->read || !bus->write ||
        display->phase!=THERON_STARTUP_DISPLAY_READY || vdc->dma.running ||
        !memchr(display->track02_md5,0,sizeof display->track02_md5) ||
        !memchr(s->track02_md5,0,sizeof s->track02_md5) ||
        strcmp(display->track02_md5,s->track02_md5) ||
        mpr[2]!=0x68u || call->bank!=0x6du ||
        call->target!=(s->jp?0xd868u:0xd8a3u) || s->code[0xa0]!=0x60u)
        return THERON_BAT_RETURN_INVALID;
    uint16_t end=(uint16_t)(call->target+0xa0u);
    uint16_t restore=s->jp?0x4622u:0x4628u;
    static const uint8_t code[]={0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60};
    for (unsigned i=0;i<sizeof code;++i)
        if (bus->peek(bus->context,(uint16_t)(restore+i))!=code[i])
            return THERON_BAT_RETURN_INVALID;
    uint16_t pc=cpu->core.pc;
    uint8_t sp=cpu->core.sp;
    if (pc==end) {
        if (mpr[6]!=call->bank || bus->peek(bus->context,pc)!=0x60u ||
            !stack_pair(bus,sp,1,(uint16_t)(restore-1u)) ||
            bus->peek(bus->context,stack_address(sp,3))!=call->saved_mpr6 ||
            !stack_pair(bus,sp,4,0x41abu)) return THERON_BAT_RETURN_INVALID;
        uint8_t lo=pull(cpu,bus);
        uint8_t hi=pull(cpu,bus);
        cpu->core.pc=(uint16_t)((lo|((uint16_t)hi<<8u))+1u);
    } else {
        unsigned offset=(unsigned)(uint16_t)(pc-restore);
        if (offset>7u || (offset!=0u && offset!=2u && offset!=3u &&
                          offset!=5u && offset!=7u))
            return THERON_BAT_RETURN_INVALID;
        if ((offset<=3u && mpr[6]!=call->bank) ||
            (offset>=5u && mpr[6]!=call->saved_mpr6))
            return THERON_BAT_RETURN_INVALID;
        if (offset<=2u) {
            if (bus->peek(bus->context,stack_address(sp,1))!=call->saved_mpr6 ||
                !stack_pair(bus,sp,2,0x41abu)) return THERON_BAT_RETURN_INVALID;
        } else if (!stack_pair(bus,sp,1,0x41abu)) return THERON_BAT_RETURN_INVALID;
        switch (offset) {
        case 0:
            bus->write(bus->context,0x20d8u,cpu->a);
            cpu->core.pc+=2u;
            break;
        case 2:
            cpu->a=pull(cpu,bus); nz(cpu); cpu->core.pc++;
            break;
        case 3:
            if (cpu->a!=call->saved_mpr6) return THERON_BAT_RETURN_INVALID;
            mpr[6]=cpu->a; cpu->core.pc+=2u;
            break;
        case 5:
            cpu->a=bus->read(bus->context,0x20d8u); nz(cpu);
            cpu->core.pc+=2u;
            break;
        case 7: {
            uint8_t lo=pull(cpu,bus);
        uint8_t hi=pull(cpu,bus);
            cpu->core.pc=(uint16_t)((lo|((uint16_t)hi<<8u))+1u);
            return THERON_BAT_RETURN_CALLER;
        }
        default: return THERON_BAT_RETURN_INVALID;
        }
    }
    return THERON_BAT_RETURN_STEP;
}
