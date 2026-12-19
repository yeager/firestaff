#include "theron_v1_host_vce_bus.h"

static int port(const TheronV1HostVceBus *b,uint16_t address)
{
    uint16_t offset=address&0x1fffu;
    if (b->mpr[address>>13]!=0xffu || offset<0x0400u || offset>=0x0800u)
        return -1;
    return (int)(offset&7u);
}
static uint8_t read_byte(void *context,uint16_t address)
{
    TheronV1HostVceBus *b=context;
    int p=port(b,address);
    uint8_t value;
    if (p>=0) {
        if ((p==4 || p==5) &&
            theron_v1_vce_palette_read(b->palette,(uint8_t)p,&value)) return value;
        return 0xffu;
    }
    return b->memory->read(b->memory->context,address);
}
static uint8_t peek_byte(void *context,uint16_t address)
{
    TheronV1HostVceBus *b=context;
    int p=port(b,address);
    if ((p==4 || p==5) && b->palette->address<THERON_V1_VCE_COLORS) {
        uint16_t color=b->palette->colors[b->palette->address];
        return p==4 ? (uint8_t)color : (uint8_t)(0xfeu|((color>>8)&1u));
    }
    if (p>=0) return 0xffu;
    return b->memory->peek(b->memory->context,address);
}
static void write_byte(void *context,uint16_t address,uint8_t value)
{
    TheronV1HostVceBus *b=context;
    int p=port(b,address);
    if (p==0) { *b->control=value; return; }
    if (p>=2 && p<=5 &&
        theron_v1_vce_palette_write(b->palette,(uint8_t)p,value)) return;
    if (p>=0) return;
    b->memory->write(b->memory->context,address,value);
}
static void advance(void *context,unsigned cycles)
{
    TheronV1HostVceBus *b=context;
    b->memory->advance(b->memory->context,cycles);
}
static TheronV1CpuIrqSample last_cycle(void *context,uint8_t p)
{
    TheronV1HostVceBus *b=context;
    return b->memory->last_cycle(b->memory->context,p);
}
bool theron_v1_host_vce_bus_bind(TheronV1HostVceBus *b,uint8_t mpr[8],
    TheronV1VcePalettePorts *palette,uint8_t *control,
    const TheronV1HostCpuIrqBus *memory,TheronV1HostCpuIrqBus *out)
{
    if (!b || !mpr || !palette || palette->address>=THERON_V1_VCE_COLORS ||
        !control || !memory || !out || memory==out || !memory->read ||
        !memory->peek || !memory->write || !memory->advance || !memory->last_cycle)
        return false;
    *b=(TheronV1HostVceBus){mpr,control,palette,memory};
    *out=(TheronV1HostCpuIrqBus){b,advance,read_byte,peek_byte,write_byte,last_cycle};
    return true;
}
