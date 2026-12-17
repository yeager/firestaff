#include "theron_v1_scene_cold_mapped_bus.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t address; uint8_t value; unsigned reads, writes; } Other;
static bool read_other(void *ctx, uint32_t address, uint8_t *value)
{
    Other *o=ctx;
    o->address=address; ++o->reads; *value=o->value;
    return true;
}
static bool write_other(void *ctx, uint32_t address, uint8_t value)
{
    Other *o=ctx;
    o->address=address; o->value=value; ++o->writes;
    return true;
}
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"failed at line %d\n",__LINE__); goto done; } } while (0)
int main(void)
{
    int rc=1;
    uint8_t *main_ram=calloc(1,THERON_COLD_BUS_MAIN_BYTES);
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES);
    uint8_t *rom=calloc(1,THERON_COLD_BUS_ROM_BYTES);
    uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES]={0};
    uint8_t mpr[8]={0xff,0xf8,0x80,0x81,0xf7,0x00,0xfb,0x87}, value=0;
    Other other={0};
    TheronV1SceneColdBusStorage storage={main_ram,THERON_COLD_BUS_MAIN_BYTES,
        cd,THERON_COLD_BUS_CD_BYTES,backup,sizeof backup,rom,THERON_COLD_BUS_ROM_BYTES,
        read_other,write_other,&other};
    TheronV1SceneColdMappedBus bus={0}, before;
    CHECK(main_ram && cd && rom);
    before=bus;
    storage.cd_size--;
    CHECK(!theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false) && !memcmp(&bus,&before,sizeof bus));
    storage.cd_size++;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    CHECK(theron_v1_scene_cold_bus_write(&bus,0x2001,0x7a) && main_ram[1]==0x7a);
    CHECK(theron_v1_scene_cold_bus_read(&bus,0xc001,&value) && value==0x7a);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0xc002,0x4c) && main_ram[2]==0x4c);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0x4000,0x12) && cd[24u*8192u]==0x12);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0x6000,0x34) && cd[25u*8192u]==0x34);
    CHECK(theron_v1_scene_cold_bus_read(&bus,0xe000,&value) && value==0);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0xe000,0x56) && cd[31u*8192u]==0x56);
    CHECK(theron_v1_scene_cold_bus_read(&bus,0x8000,&value) && value==0xff);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0x8000,0x33) && backup[0]==0);
    CHECK(theron_v1_scene_cold_bus_set_backup(&bus,true));
    CHECK(theron_v1_scene_cold_bus_write(&bus,0x87ff,0x33) && backup[2047]==0x33);
    CHECK(theron_v1_scene_cold_bus_read(&bus,0x87ff,&value) && value==0x33);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0x8800,0x44) && backup[0]==0);
    CHECK(theron_v1_scene_cold_bus_read(&bus,0x8800,&value) && value==0xff);
    CHECK(theron_v1_scene_cold_bus_set_backup(&bus,false));
    CHECK(theron_v1_scene_cold_bus_read(&bus,0x87ff,&value) && value==0xff);
    bus.storage.system_rom=NULL;
    value=0x5a;
    CHECK(!theron_v1_scene_cold_bus_read(&bus,0xa000,&value) && value==0x5a);
    CHECK(!theron_v1_scene_cold_bus_write(&bus,0xa000,0x99));
    bus.storage.system_rom=rom;
    rom[0]=0x19;
    CHECK(theron_v1_scene_cold_bus_read(&bus,0xa000,&value) && value==0x19);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0xa000,0x99) && rom[0]==0x19);
    CHECK(theron_v1_scene_cold_bus_write(&bus,0x1807,0x80) &&
        other.address==0x1ff807u && other.value==0x80 && other.writes==1);
    CHECK(theron_v1_scene_cold_bus_read(&bus,0x1803,&value) &&
        other.address==0x1ff803u && other.reads==1 && value==0x80);
    CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,2,0xf9));
    CHECK(theron_v1_scene_cold_bus_read(&bus,0x4001,&value) && value==0x7a);
    CHECK(!theron_v1_scene_cold_bus_set_mpr(&bus,8,0));
    bus.storage.read_other=NULL; bus.storage.write_other=NULL;
    value=0x5a;
    CHECK(!theron_v1_scene_cold_bus_read(&bus,0x1800,&value) && value==0x5a);
    CHECK(!theron_v1_scene_cold_bus_write(&bus,0x1800,0));
    rc=0;
done:
    free(main_ram); free(cd); free(rom);
    if (!rc) puts("PASS: live PCE CD mapped bus");
    return rc;
}
