#include "theron_v1_scene_start_prefix.h"

TheronV1SceneStartPrefixResult theron_v1_scene_start_prefix_step(
    const TheronV1SceneStartupSource *source,const TheronV1SceneStartupWait *wait,
    TheronV1SceneSeedCpu *cpu,const TheronV1HostCpuIrqBus *bus)
{
    if (!source || source->tag!=UINT32_C(0x53544754) ||
        (source->region!=1u && source->region!=2u) || !wait ||
        wait->region!=source->region || !theron_v1_scene_startup_in_4190(wait) ||
        !cpu || !bus || !bus->write || !bus->peek) return THERON_START_PREFIX_INVALID;
    /* The source reader authenticates this span. Check the live mapping too,
     * before any instruction effects, without acknowledging bus devices. */
    uint32_t hash=UINT32_C(2166136261);
    for (unsigned i=0;i<32u;++i)
        hash=(hash^bus->peek(bus->context,(uint16_t)(0x4190u+i)))*UINT32_C(16777619);
    if (hash!=(source->region==1u?UINT32_C(0x32f8826c):UINT32_C(0xda2c8586)))
        return THERON_START_PREFIX_INVALID;
    bool us=source->region==2u;
    uint16_t address=0;
    uint8_t value=0;
    unsigned length=0;
    switch (cpu->pc) {
    case 0x4190: value=1; length=2; break;
    case 0x4192: address=us?0x2df9:0x2df8; value=1; length=3; break;
    case 0x4195: value=0xff; length=2; break;
    case 0x4197: address=us?0x2e2d:0x2e2c; value=0xff; length=3; break;
    case 0x419a: address=us?0x2e3a:0x2e39; value=0xff; length=3; break;
    case 0x419d: value=0xff; length=2; break;
    case 0x419f: address=us?0x2e1b:0x2e1a; value=0xff; length=3; break;
    case 0x41a2: value=0xff; length=2; break;
    case 0x41a4: address=us?0x2e1c:0x2e1b; value=0xff; length=3; break;
    case 0x41a7: return THERON_START_PREFIX_BAT_CALL;
    default: return THERON_START_PREFIX_INVALID;
    }
    if (address) {
        if (cpu->a!=value) return THERON_START_PREFIX_INVALID;
        bus->write(bus->context,address,cpu->a);
    } else {
        cpu->a=value;
        cpu->p=(uint8_t)((cpu->p&~0x82u)|(value&0x80u)|(value?0u:2u));
    }
    cpu->pc=(uint16_t)(cpu->pc+length);
    return cpu->pc==0x41a7?THERON_START_PREFIX_BAT_CALL:THERON_START_PREFIX_STEP;
}
