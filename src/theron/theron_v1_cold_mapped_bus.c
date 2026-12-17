#include "theron_v1_cold_mapped_bus.h"

static bool cold_bank(uint8_t bank) { return bank>=0x68u && bank<=0x87u; }
static uint8_t read_byte(void *context,uint8_t bank,uint16_t offset)
{
    TheronV1ColdMappedBus *b=context;
    if (!cold_bank(bank)) return b->other->read(b->other->context,bank,offset);
    uint8_t v=0;
    if (!theron_v1_cold_cd_ram_read(b->ram,bank,offset,&v)) b->fault=true;
    return v;
}
static uint8_t peek_byte(void *context,uint8_t bank,uint16_t offset)
{
    TheronV1ColdMappedBus *b=context;
    if (!cold_bank(bank)) return b->other->peek(b->other->context,bank,offset);
    uint8_t v=0;
    if (!theron_v1_cold_cd_ram_read(b->ram,bank,offset,&v)) b->fault=true;
    return v;
}
static void write_byte(void *context,uint8_t bank,uint16_t offset,uint8_t value)
{
    TheronV1ColdMappedBus *b=context;
    if (!cold_bank(bank)) b->other->write(b->other->context,bank,offset,value);
    else if (!theron_v1_cold_cd_ram_write(b->ram,bank,offset,value)) b->fault=true;
}
static void advance(void *context,unsigned cycles)
{
    TheronV1ColdMappedBus *b=context;
    b->other->advance(b->other->context,cycles);
}
static TheronV1CpuIrqSample last_cycle(void *context,uint8_t p)
{
    TheronV1ColdMappedBus *b=context;
    return b->other->last_cycle(b->other->context,p);
}
bool theron_v1_cold_mapped_bus_bind(TheronV1ColdMappedBus *state,
    TheronV1ColdCdRam *ram,const TheronV1HostPhysicalBus *other,TheronV1HostPhysicalBus *out)
{
    if (!state || !ram || !other || !out || !other->read || !other->peek ||
        !other->write || !other->advance || !other->last_cycle) return false;
    *state=(TheronV1ColdMappedBus){ram,other,false};
    *out=(TheronV1HostPhysicalBus){state,read_byte,peek_byte,write_byte,advance,last_cycle};
    return true;
}
