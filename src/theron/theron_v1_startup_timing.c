#include "theron_v1_startup_timing.h"

/* Base CPU cycles from the HuC6280 instruction tables. Restrict block
 * transfers to the two authenticated 32-byte startup instructions. */
static unsigned instruction_cycles(uint8_t op,uint8_t p,uint16_t pc)
{
    switch(op) {
    case 0x09: case 0x18: case 0x29: case 0x4a: case 0x58:
    case 0x69: case 0xa0: case 0xa2: case 0xa9: case 0xc8: case 0xca:
        return 2;
    case 0x08: case 0x42: case 0x48: case 0x5a: return 3;
    case 0x28: case 0x43: case 0x68: case 0x7a:
    case 0x64: case 0x65: case 0x84: case 0x85:
    case 0xa4: case 0xa5: case 0xa6: return 4;
    case 0x53: case 0x8d: case 0x9c: case 0x9d: case 0xad: return 5;
    case 0x20: case 0x60: case 0xb1: case 0xee: return 7;
    case 0x10: return (p&0x80u)?2u:4u; /* BPL */
    case 0xd0: return (p&0x02u)?2u:4u; /* BNE */
    case 0x80: return 4;               /* BRA */
    case 0x73: return pc==0xd615u?209u:0u; /* TII, 17+6*32 */
    case 0xf3: return pc==0xd637u?209u:0u; /* TAI, 17+6*32 */
    default: return 0;
    }
}
TheronV1StartupSequenceResult theron_v1_startup_sequence_step_timed(
    const TheronV1StartupSequenceSource *s,TheronV1StartupSequence *st,
    TheronV1SystemIrq1Cpu *cpu,uint8_t mpr[8],const TheronV1HostCpuIrqBus *bus,
    const TheronV1SceneClock *clock,TheronV1VdcDisplayClock *video,
    TheronV1SceneHostIrq *host,const TheronV1SceneWaitHardware *hw,uint16_t *vector,
    TheronV1StartupTiming *timing)
{
    if(!timing) return THERON_SEQUENCE_INVALID;
    *timing=(TheronV1StartupTiming){0};
    if(!s || !s->ready || !st || !cpu || !bus || !bus->peek ||
       (cpu->core.p&0x28u)) return THERON_SEQUENCE_INVALID;
    uint16_t pc=cpu->core.pc;
    uint8_t op=bus->peek(bus->context,pc);
    bool wait=st->phase==4u || st->phase==6u;
    uint16_t cmp=s->wait.wait.jp?0x452bu:0x4531u;
    bool timed=wait && (pc==cmp || pc==(uint16_t)(cmp+3u));
    unsigned cycles=timed?0u:instruction_cycles(op,cpu->core.p,pc);
    if(!timed && !cycles) return THERON_SEQUENCE_INVALID;
    TheronV1StartupSequenceResult r=theron_v1_startup_sequence_step(
        s,st,cpu,mpr,bus,clock,video,host,hw,vector);
    if(r==THERON_SEQUENCE_INVALID) return r;
    if(r==THERON_SEQUENCE_TIMED_STEP || r==THERON_SEQUENCE_VDC_IRQ ||
       r==THERON_SEQUENCE_OTHER_IRQ) timing->hardware_advanced=true;
    else timing->cpu_cycles=cycles;
    return r;
}
