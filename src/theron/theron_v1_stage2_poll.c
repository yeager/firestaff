#include "theron_v1_stage2_poll.h"

TheronV1Stage2PollRoute theron_v1_stage2_syscard3_poll(
    uint8_t *ram, size_t size, uint8_t *mpr3, bool decimal_mode,
    const TheronV1Stage2PadRead samples[5], TheronV1Stage2Poll *out)
{
    if (!ram || size < 8192u || !mpr3 || !samples || !out || decimal_mode)
        return THERON_STAGE2_POLL_INVALID;
    /* $4AF7 maps $FFF5 + 1. $E49A polls five slots, saving
     * the previous state before deriving the new rising bits. */
    *mpr3 = 0x81u;
    for (unsigned i=0; i<5; ++i) {
        uint8_t previous=ram[0x228u+i];
        uint8_t current=(uint8_t)~((samples[i].first << 4u) |
                                  (samples[i].second & 15u));
        ram[0x232u+i]=previous;
        ram[0x228u+i]=current;
        ram[0x22du+i]=(uint8_t)((current^previous)&current);
    }
    /* $E4E1..$E503 scans enabled slots. The two comparisons are
     * exact byte equality, and $E4FB jumps through the live pointer. */
    uint8_t a=0;
    for (unsigned i=0; i<5; ++i) {
        a=ram[0x227u] & (uint8_t)(1u<<i);
        if (!a) continue;
        a=ram[0x22du+i];
        if (a!=4u) continue;
        a=ram[0x228u+i];
        if (a!=12u) continue;
        ram[0xe7u]=0x80u;
        uint16_t target=(uint16_t)(ram[0x284u] | ((uint16_t)ram[0x285u]<<8));
        *out=(TheronV1Stage2Poll){target,0x80u,(uint8_t)i,0x81u,
                                THERON_STAGE2_POLL_CALLBACK};
        return THERON_STAGE2_POLL_CALLBACK;
    }
    *out=(TheronV1Stage2Poll){0x40d2u,a,5u,0x81u,THERON_STAGE2_POLL_RETURN};
    return THERON_STAGE2_POLL_RETURN;
}

TheronV1Stage2PollRoute theron_v1_stage2_poll_gate(
    uint8_t *ram, size_t size, uint8_t *mpr3, bool decimal_mode,
    const TheronV1Stage2PadRead samples[5], TheronV1Stage2PollGate *out)
{
    if (!out) return THERON_STAGE2_POLL_INVALID;
    TheronV1Stage2PollGate result={0};
    TheronV1Stage2PollRoute route=theron_v1_stage2_syscard3_poll(
        ram,size,mpr3,decimal_mode,samples,&result.poll);
    if (route==THERON_STAGE2_POLL_INVALID) return route;
    result.next_pc=result.poll.next_pc;
    result.a=result.poll.a;
    result.y=result.poll.y;
    if (route==THERON_STAGE2_POLL_RETURN) {
        /* 0D2..0DB: both paths converge at 0DC. */
        result.gate_executed=true;
        result.a=ram[0x228u]&0x0cu;
        result.zero=result.a==0;
        result.branch_taken=result.zero;
        result.next_pc=0x40dcu;
    }
    *out=result;
    return route;
}
