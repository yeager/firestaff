#include "theron_v1_native_loaded_vdc.h"
#include "theron_v1_vdc_device.h"
#include "theron_v1_vce_palette_ports.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned writes,video_writes,palette_data;
    uint8_t table[36];
    bool init,capture;
    unsigned captured;
    uint32_t addresses[4];
    uint8_t values[4];
    Theron_V1_VdcDevice *vdc;
    TheronV1VcePalettePorts *vce;
} Device;
static bool device_write(void *ctx,uint32_t a,uint8_t v)
{
    Device *d=ctx;
    if (d->capture) {
        assert(d->captured<4);
        d->addresses[d->captured]=a;
        d->values[d->captured++]=v;
    }
    if (d->init) {
        ++d->video_writes;
        if (a>=0x1fe000u && a<=0x1fe003u) {
            (void)theron_v1_vdc_device_write(d->vdc,a&3u,v,NULL);
            return true;
        }
        if (a>=0x1fe402u && a<=0x1fe405u) {
            if (a>=0x1fe404u) ++d->palette_data;
            return theron_v1_vce_palette_write(d->vce,a&7u,v);
        }
        return false;
    }
    if (!d->writes) assert(a==0x1fe400u && v==4);
    else {
        unsigned i=d->writes-1u;
        assert(i<36u && a==0x1fe000u+(i%3u==0 ? 0u : i%3u+1u));
        assert(v==d->table[i]);
    }
    ++d->writes; return true;
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)len,md5));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    size_t base=jp ? 0x263800u : 0x264000u;
    Device dev={0};
    assert(scene_media_copy_user(track,(size_t)len,md5,base+0x8000u,cd+28u*8192u,8192));
    assert(scene_media_copy_user(track,(size_t)len,md5,
        base+(jp ? 0x840du : 0x83d8u),dev.table,sizeof dev.table));
    /* Read the VDC callback directly from the authenticated game image. */
    unsigned callback=jp ? 0x551au : 0x54a0u;
    assert(scene_media_copy_user(track,(size_t)len,md5,base+(callback-0x4000u),
        cd+24u*8192u+callback-0x4000u,15));
    unsigned tail=jp ? 0x5675u : 0x55fbu;
    assert(scene_media_copy_user(track,(size_t)len,md5,base+(tail-0x4000u),
        cd+24u*8192u+tail-0x4000u,16));
    free(track);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048,
        .write_other=device_write,.other_context=&dev};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x84,0x83,0x82,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0x8012,.sp=0xf0,.p=4};
    unsigned steps=0,cycles=0;
    while (cpu.pc!=0x8015 && steps++<200) {
        assert(theron_v1_native_loaded_vdc_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles>=2 && cycles<=7);
    }
    assert(cpu.pc==0x8015 && cpu.sp==0xf0 && cpu.x==36 && dev.writes==37);
    /* The next JSR switches MPR2 for the nested $8066 call.
     * Return only the actual BSR frame, then execute the restore and RTS. */
    TheronV1LoadedEntryResult result=THERON_LOADED_ENTRY_STEP;
    for (steps=0;steps<20 && result==THERON_LOADED_ENTRY_STEP;steps++)
        result=theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles);
    assert(result==THERON_LOADED_ENTRY_CALL && cpu.pc==0x8066 &&
        cpu.sp==0xec && bus.mpr[2]==0x82);
    uint8_t lo,hi;
    assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x2100u|++cpu.sp),&lo));
    assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x2100u|++cpu.sp),&hi));
    assert(lo==0x5d && hi==0x80);
    cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
    for (steps=0;steps<10 && cpu.pc!=0x8018;steps++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x8018 && cpu.sp==0xf0 && bus.mpr[2]==0x80);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    TheronV1VcePalettePorts vce;
    assert(vdc); theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    dev.init=true; dev.vdc=vdc; dev.vce=&vce;
    cpu=(TheronV1ColdCpu){.pc=0x8015,.sp=0xf0,.p=0};
    for (steps=0;steps<20000 && cpu.pc!=0x8018;steps++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP ||
            (cpu.pc==0x8066 && bus.mpr[2]==0x82));
        assert(cycles>=2 && cycles<=209);
    }
    assert(cpu.pc==0x8018 && cpu.sp==0xf0 && bus.mpr[2]==0x80 && !(cpu.p&4u));
    assert(dev.palette_data==1024 && dev.video_writes>5000);
    /* Execute the live VDC callback with a source JSR frame. */
    cpu=(TheronV1ColdCpu){.pc=(uint16_t)callback,.sp=0xf0,.p=0};
    ram[0x1f1]=jp ? 0x74 : 0xfa; ram[0x1f2]=jp ? 0x56 : 0x55;
    ram[0x0e]=0x34; ram[0x0f]=0x12;
    dev.capture=true;
    TheronV1ColdCpu before=cpu;
    ram[0x1f1]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&cpu,&before,sizeof cpu) && !dev.captured);
    ram[0x1f1]^=1;
    for (steps=0;steps<7 && cpu.pc!=((jp ? 0x5674u : 0x55fau)+1u);steps++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(steps==7 && cpu.pc==((jp ? 0x5674u : 0x55fau)+1u) && cpu.sp==0xf2);
    assert(dev.captured==4);
    static const uint32_t ports[]={0x1fe000,0x1fe002,0x1fe003,0x1fe000};
    static const uint8_t values[]={0,0x34,0x12,2};
    assert(!memcmp(dev.addresses,ports,sizeof ports) && !memcmp(dev.values,values,sizeof values));
    dev.capture=false;
    /* The callback's caller writes the saved VRAM address and clears $5A. */
    cpu=(TheronV1ColdCpu){.pc=(uint16_t)tail,.sp=0xf0,.p=0};
    uint16_t ret=jp ? 0x563d : 0x55c3;
    ram[0x1f1]=(uint8_t)ret; ram[0x1f2]=(uint8_t)(ret>>8);
    ram[6]=0x78; ram[7]=0x56; ram[0x5a]=3;
    dev.capture=true; dev.captured=0;
    for (steps=0;steps<8;steps++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(uint16_t)(ret+1u) && cpu.sp==0xf2 && ram[0x5a]==0);
    assert(dev.captured==2 && dev.addresses[0]==0x1fe002u && dev.addresses[1]==0x1fe003u &&
        dev.values[0]==0x78 && dev.values[1]==0x56);
    dev.capture=false;
    free(vdc);
    dev.init=false;
    cpu.pc=jp ? 0x83ed : 0x83b8;
    assert(theron_v1_native_loaded_vdc_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(theron_v1_scene_cold_bus_write(&bus,0x8012,0));
    cpu.pc=0x8012;
    assert(theron_v1_native_loaded_vdc_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: native loaded VCE/VDC table"); return 0;
}
