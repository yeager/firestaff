#include "theron_v1_host_vdc_bus.h"

static bool mapped(const TheronV1HostVdcBus *b,uint16_t address)
{
    return b->mpr[0]==0xffu && address<4u;
}
static void advance(void *context,unsigned cycles)
{
    TheronV1HostVdcBus *b=context;
    b->memory->advance(b->memory->context,cycles);
}
static uint8_t read_byte(void *context,uint16_t address)
{
    TheronV1HostVdcBus *b=context;
    uint8_t value;
    if (mapped(b,address)) {
        if (address==0u && theron_v1_vdc_display_status_read(b->video,&value))
            return value;
        if ((address==2u || address==3u) &&
            theron_v1_vdc_device_read_vrr(b->video->device,(uint8_t)address,&value))
            return value;
    }
    return b->memory->read(b->memory->context,address);
}
static uint8_t peek_byte(void *context,uint16_t address)
{
    TheronV1HostVdcBus *b=context;
    if (mapped(b,address) && address==0u) return b->video->status;
    /* VRR reads can advance MARR. Peek must remain non-mutating. */
    if (mapped(b,address) && (address==2u || address==3u) &&
        b->video->device->vrr.valid)
        return (uint8_t)(b->video->device->vrr.buffer>>(address==3u?8u:0u));
    return b->memory->peek(b->memory->context,address);
}
static void write_byte(void *context,uint16_t address,uint8_t value)
{
    TheronV1HostVdcBus *b=context;
    if (mapped(b,address) && (address==0u || address==2u || address==3u)) {
        (void)theron_v1_vdc_device_write(b->video->device,(uint8_t)address,value,NULL);
        return;
    }
    b->memory->write(b->memory->context,address,value);
}
static TheronV1CpuIrqSample last_cycle(void *context,uint8_t p)
{
    TheronV1HostVdcBus *b=context;
    return b->memory->last_cycle(b->memory->context,p);
}
bool theron_v1_host_vdc_bus_bind(TheronV1HostVdcBus *adapter,
    uint8_t mpr[8],TheronV1VdcDisplayClock *video,
    const TheronV1HostCpuIrqBus *memory,TheronV1HostCpuIrqBus *out)
{
    if (!adapter || !mpr || !video || !video->device || !memory || !out ||
        out==memory || !memory->advance || !memory->read || !memory->peek ||
        !memory->write || !memory->last_cycle) return false;
    *adapter=(TheronV1HostVdcBus){mpr,video,memory};
    *out=(TheronV1HostCpuIrqBus){adapter,advance,read_byte,peek_byte,write_byte,last_cycle};
    return true;
}

void theron_v1_host_vdc_map_mpr(void *context,unsigned mpr,uint8_t bank)
{
    TheronV1HostVdcBus *b=context;
    if (b && b->mpr && mpr<8u) b->mpr[mpr]=bank;
}
static void map_five(void *context,uint8_t bank)
{
    theron_v1_host_vdc_map_mpr(context,5u,bank);
}
bool theron_v1_host_vdc_bitmap_bind(TheronV1HostVdcBus *adapter,
    TheronV1BitmapBlockBus *out)
{
    if (!adapter || !adapter->mpr || !adapter->video || !adapter->video->device ||
        !adapter->memory || !out) return false;
    *out=(TheronV1BitmapBlockBus){adapter,read_byte,write_byte,map_five};
    return true;
}
