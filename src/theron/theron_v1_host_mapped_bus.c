#include "theron_v1_host_mapped_bus.h"

static uint8_t read_byte(void *context,uint16_t address)
{
    TheronV1HostMappedBus *b=context;
    return b->physical->read(b->physical->context,b->mpr[address>>13],address&0x1fffu);
}
static uint8_t peek_byte(void *context,uint16_t address)
{
    TheronV1HostMappedBus *b=context;
    return b->physical->peek(b->physical->context,b->mpr[address>>13],address&0x1fffu);
}
static void write_byte(void *context,uint16_t address,uint8_t value)
{
    TheronV1HostMappedBus *b=context;
    b->physical->write(b->physical->context,b->mpr[address>>13],address&0x1fffu,value);
}
static void advance(void *context,unsigned cycles)
{
    TheronV1HostMappedBus *b=context;
    b->physical->advance(b->physical->context,cycles);
}
static TheronV1CpuIrqSample last_cycle(void *context,uint8_t p)
{
    TheronV1HostMappedBus *b=context;
    return b->physical->last_cycle(b->physical->context,p);
}
bool theron_v1_host_mapped_bus_bind(TheronV1HostMappedBus *state,uint8_t mpr[8],
    const TheronV1HostPhysicalBus *physical,TheronV1HostCpuIrqBus *out)
{
    if (!state || !mpr || !physical || !out || !physical->read ||
        !physical->peek || !physical->write || !physical->advance ||
        !physical->last_cycle) return false;
    *state=(TheronV1HostMappedBus){mpr,physical};
    *out=(TheronV1HostCpuIrqBus){state,advance,read_byte,peek_byte,write_byte,last_cycle};
    return true;
}
