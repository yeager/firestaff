#include "theron_v1_native_boot_video.h"
#include "theron_v1_vdc_write_transport.h"
#include <assert.h>
#include <string.h>

typedef struct {
    Theron_V1_VdcWriteTransport ports;
    uint8_t vram[THERON_V1_VDC_VRAM_BYTES], control;
    unsigned writes;
    bool reject;
} Video;

static bool write_video(void *context,uint32_t address,uint8_t value)
{
    Video *v=context;
    if (v->reject) return false;
    ++v->writes;
    if (address>=0x1fe000u && address<=0x1fe003u) {
        (void)theron_v1_vdc_write_port(&v->ports,v->vram,
            (uint8_t)(address&3u),value,NULL);
        return true;
    }
    if (address==0x1fe400u) { v->control=value; return true; }
    return false;
}
static uint8_t ram[THERON_COLD_BUS_MAIN_BYTES];
static uint8_t cd[THERON_COLD_BUS_CD_BYTES];
static uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES];
static Video video;
int main(void)
{
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .write_other=write_video,.other_context=&video};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[8]={0xff,0xf8};
    memset(video.vram,0x5a,sizeof video.vram);
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    assert(!theron_v1_native_boot_video_init(NULL));
    bus.mpr[0]=0;
    assert(!theron_v1_native_boot_video_init(&bus) && !video.writes);
    bus.mpr[0]=0xff;
    video.reject=true;
    assert(!theron_v1_native_boot_video_init(&bus));
    video.reject=false;
    assert(theron_v1_native_boot_video_init(&bus));
    assert(ram[0xe6]==0 && ram[0xe7]==0x80);
    assert(video.ports.registers[5]==0x88 && video.ports.selected==2);
    assert(video.ports.registers[10]==0x0202 && video.ports.registers[11]==0x041f);
    assert(video.ports.registers[12]==0x0f02 && video.ports.registers[13]==0xef);
    assert(video.ports.registers[14]==0xf6 && video.control==4);
    assert(ram[0xf3]==0x88 && ram[0xf4]==0 && ram[0xf5]==0 &&
        ram[0xf6]==0x20 && ram[0xf7]==2);
    for (unsigned i=0;i<6;++i) {
        assert(ram[0x200+2*i]==0xe2 && ram[0x201+2*i]==0xe8);
    }
    for (unsigned i=0;i<sizeof video.vram;++i) assert(video.vram[i]==0x5a);
    return 0;
}
