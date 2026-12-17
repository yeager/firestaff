#include "theron_v1_host_mapped_bus.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    uint8_t bytes[256][8192];
    unsigned reads,peeks,writes,cycles,samples;
} Physical;
static uint8_t read_byte(void *context,uint8_t bank,uint16_t offset)
{
    Physical *p=context; assert(offset<8192); ++p->reads; return p->bytes[bank][offset];
}
static uint8_t peek_byte(void *context,uint8_t bank,uint16_t offset)
{
    Physical *p=context; assert(offset<8192); ++p->peeks; return p->bytes[bank][offset];
}
static void write_byte(void *context,uint8_t bank,uint16_t offset,uint8_t value)
{
    Physical *p=context; assert(offset<8192); ++p->writes; p->bytes[bank][offset]=value;
}
static void advance(void *context,unsigned cycles) { ((Physical *)context)->cycles+=cycles; }
static TheronV1CpuIrqSample sample(void *context,uint8_t p)
{
    ++((Physical *)context)->samples;
    return (TheronV1CpuIrqSample){p,2,0x200};
}
int main(void)
{
    Physical *p=calloc(1,sizeof *p); assert(p);
    uint8_t mpr[8]={0x68,0x69,0x6a,0x6b,0xf8,0x7f,0x80,0xff};
    TheronV1HostPhysicalBus physical={p,read_byte,peek_byte,write_byte,advance,sample};
    TheronV1HostMappedBus state;
    TheronV1HostCpuIrqBus bus;
    assert(!theron_v1_host_mapped_bus_bind(&state,mpr,NULL,&bus));
    assert(theron_v1_host_mapped_bus_bind(&state,mpr,&physical,&bus));
    for (unsigned a=0;a<65536u;++a) {
        uint8_t v=(uint8_t)(a^(a>>8));
        bus.write(bus.context,(uint16_t)a,v);
        assert(p->bytes[mpr[a>>13]][a&8191u]==v);
        assert(bus.peek(bus.context,(uint16_t)a)==v);
        assert(bus.read(bus.context,(uint16_t)a)==v);
    }
    assert(p->reads==65536u && p->peeks==65536u && p->writes==65536u);
    mpr[5]=0x70;
    bus.write(bus.context,0xa123,0x4e);
    assert(p->bytes[0x70][0x123]==0x4e && bus.read(bus.context,0xa123)==0x4e);
    TheronV1BitmapMappedBus bitmap_state;
    TheronV1BitmapBlockBus bitmap;
    assert(theron_v1_bitmap_mapped_bus(&bitmap_state,mpr,p,read_byte,write_byte,&bitmap));
    bitmap.map_mpr5(bitmap.context,0x71);
    assert(mpr[5]==0x71 && bus.read(bus.context,0xa123)==0);
    bitmap.write(bitmap.context,0xa123,0x52);
    assert(bus.read(bus.context,0xa123)==0x52 && p->bytes[0x71][0x123]==0x52);
    bus.write(bus.context,0xa124,0x37);
    assert(bitmap.read(bitmap.context,0xa124)==0x37);
    bus.advance(bus.context,8);
    TheronV1CpuIrqSample s=bus.last_cycle(bus.context,0x24);
    assert(p->cycles==8 && p->samples==1 && s.previous_p==0x24 && s.pending==0x200);
    free(p);
    puts("PASS: live MPR mapping, physical access and clock callbacks");
    return 0;
}
