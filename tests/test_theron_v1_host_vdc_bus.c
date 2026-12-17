#include "theron_v1_host_vdc_bus.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
typedef struct { uint8_t mem[65536]; unsigned cycles; } Memory;
static void advance(void *p,unsigned n) { ((Memory *)p)->cycles+=n; }
static uint8_t read_mem(void *p,uint16_t a) { return ((Memory *)p)->mem[a]; }
static void write_mem(void *p,uint16_t a,uint8_t v) { ((Memory *)p)->mem[a]=v; }
static TheronV1CpuIrqSample last(void *p,uint8_t flags)
{ advance(p,1); return (TheronV1CpuIrqSample){.previous_p=flags}; }
int main(void)
{
    Memory memory={0};
    TheronV1HostCpuIrqBus raw={&memory,advance,read_mem,read_mem,write_mem,last}, bus;
    Theron_V1_VdcDevice device;
    theron_v1_vdc_device_init(&device);
    TheronV1VdcDisplayClock video={.device=&device,.status=0x24,.irq_asserted=true};
    uint8_t mpr[8]={0xff};
    TheronV1HostVdcBus adapter;
    assert(theron_v1_host_vdc_bus_bind(&adapter,mpr,&video,&raw,&bus));
    assert(bus.peek(bus.context,0)==0x24 && video.irq_asserted);
    assert(bus.read(bus.context,0)==0x24 && !video.status && !video.irq_asserted);
    assert(bus.read(bus.context,0)==0);
    video.status=0x08; video.irq_asserted=true;
    assert(bus.read(bus.context,0)==0x08 && !video.irq_asserted);
    mpr[0]=0xf8; memory.mem[0]=0x71;
    assert(bus.read(bus.context,0)==0x71);
    bus.write(bus.context,0,0x33); assert(memory.mem[0]==0x33);
    mpr[0]=0xff;
    bus.write(bus.context,0,0); bus.write(bus.context,2,2);
    bus.write(bus.context,0,2); bus.write(bus.context,2,0x34);
    bus.write(bus.context,3,0x12);
    assert(device.vram[4]==0x34 && device.vram[5]==0x12);
    bus.write(bus.context,0,1); bus.write(bus.context,2,2); bus.write(bus.context,3,0);
    bus.write(bus.context,0,2);
    uint16_t before=device.ports.registers[1];
    assert(bus.peek(bus.context,3)==0x12 && device.ports.registers[1]==before);
    assert(bus.read(bus.context,2)==0x34 && bus.read(bus.context,3)==0x12);
    assert(device.ports.registers[1]==before+1);
    bus.advance(bus.context,5); (void)bus.last_cycle(bus.context,4);
    assert(memory.cycles==6);
    puts("PASS: live VDC bus mapping and status acknowledgement");
    return 0;
}
