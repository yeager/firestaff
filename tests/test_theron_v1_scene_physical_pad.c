#include "theron_v1_scene_physical_pad.h"
#include <assert.h>

static uint8_t main_ram[8192],cd_ram[THERON_COLD_BUS_CD_BYTES],backup[2048];
static bool read_other(void *ctx,uint32_t a,uint8_t *v)
{ if (a!=0x1fe000u) return false; *v=*(uint8_t *)ctx; return true; }
static bool write_other(void *ctx,uint32_t a,uint8_t v)
{ if (a!=0x1fe000u) return false; *(uint8_t *)ctx=v; return true; }
int main(void)
{
    uint8_t other=0,v=0;
    TheronV1ScenePhysicalPad p;
    theron_v1_scene_physical_pad_bind(&p,0,read_other,write_other,&other);
    for (unsigned held=0;held<256;held++) {
        p.held=(uint8_t)held;
        for (unsigned sel=0;sel<4;sel++) {
            assert(theron_v1_scene_physical_pad_write(&p,0x1ff000u,(uint8_t)sel));
            assert(theron_v1_scene_physical_pad_read(&p,0x1ff000u,&v));
            unsigned nibble=(sel&1u) ? held>>4 : held&15u;
            assert(v==(uint8_t)(0x30u|((~nibble)&15u)));
        }
    }
    assert(theron_v1_scene_physical_pad_write(&p,0x1fe000u,0x53));
    assert(theron_v1_scene_physical_pad_read(&p,0x1fe000u,&v) && v==0x53);
    assert(!theron_v1_scene_physical_pad_read(&p,0x200000u,&v));
    assert(!theron_v1_scene_physical_pad_write(&p,0x1ff001u,0));
    uint8_t mpr[]={0xff,0xf8,0x80,0xff,0,0,0,0};
    TheronV1SceneColdBusStorage storage={main_ram,sizeof main_ram,cd_ram,sizeof cd_ram,
        backup,sizeof backup,NULL,0,theron_v1_scene_physical_pad_read,
        theron_v1_scene_physical_pad_write,&p};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    p.held=0x81;
    assert(theron_v1_scene_cold_bus_write(&bus,0x1000,1));
    assert(theron_v1_scene_cold_bus_read(&bus,0x7000,&v) && v==0x37);
    assert(theron_v1_scene_cold_bus_write(&bus,0x7000,0));
    assert(theron_v1_scene_cold_bus_read(&bus,0x1000,&v) && v==0x3e);
    assert(theron_v1_scene_cold_bus_write(&bus,0,0x42));
    assert(theron_v1_scene_cold_bus_read(&bus,0,&v) && v==0x42);
    return 0;
}
