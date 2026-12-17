#include "theron_v1_host_pad_port.h"

static bool mapped(const TheronV1HostPadPort *p,uint16_t a)
{ return p->mpr[0]==0xffu && a==0x1000u; }
static uint8_t sample(const TheronV1HostPadPort *p)
{
    uint8_t nibble=p->index?0u:(uint8_t)((p->select&1u)?p->held>>4:p->held&15u);
    return (uint8_t)(0x30u|((~nibble)&15u));
}
static void advance(void *ctx,unsigned n)
{
    TheronV1HostPadPort *p=ctx; p->memory->advance(p->memory->context,n);
}
static uint8_t read_byte(void *ctx,uint16_t a)
{
    TheronV1HostPadPort *p=ctx;
    return mapped(p,a)?sample(p):p->memory->read(p->memory->context,a);
}
static uint8_t peek_byte(void *ctx,uint16_t a)
{
    TheronV1HostPadPort *p=ctx;
    return mapped(p,a)?sample(p):p->memory->peek(p->memory->context,a);
}
static void write_byte(void *ctx,uint16_t a,uint8_t v)
{
    TheronV1HostPadPort *p=ctx;
    if (!mapped(p,a)) { p->memory->write(p->memory->context,a,v); return; }
    if ((v&1u) && !(p->select&2u) && (v&2u)) p->index=0;
    else if ((v&1u) && !(p->select&1u) && p->index<255u) ++p->index;
    p->select=v&3u;
}
static TheronV1CpuIrqSample last_cycle(void *ctx,uint8_t pflags)
{
    TheronV1HostPadPort *p=ctx;
    return p->memory->last_cycle(p->memory->context,pflags);
}
bool theron_v1_host_pad_port_bind(TheronV1HostPadPort *port,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *memory,uint8_t held,TheronV1HostCpuIrqBus *out)
{
    if (!port || !mpr || !memory || !out || memory==out ||
        !memory->advance || !memory->read || !memory->peek ||
        !memory->write || !memory->last_cycle) return false;
    *port=(TheronV1HostPadPort){.mpr=mpr,.memory=memory,.held=held};
    *out=(TheronV1HostCpuIrqBus){port,advance,read_byte,peek_byte,write_byte,last_cycle};
    return true;
}
