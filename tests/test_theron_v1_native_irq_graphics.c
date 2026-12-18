#include "theron_v1_native_irq_graphics.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static bool read_io(void *ctx,uint32_t address,uint8_t *v)
{
    if ((address>>13)!=0xff || (address&0x1fffu)!=0) return false;
    *v=*(uint8_t *)ctx; return true;
}
static unsigned vdc_writes;
static bool write_io(void *ctx,uint32_t address,uint8_t v)
{
    (void)ctx; (void)v;
    if ((address>>13)==0xff && (address&0x1fffu)<4) {
        ++vdc_writes; return true;
    }
    return false;
}
static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    assert((size_t)len>((size_t)sector+1u)*2352u);
    uint8_t ram[8192]={0},backup[2048]={0},status=0;
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    memcpy(cd+(0x82u-0x68u)*8192u+0x943u,
        raw+(size_t)sector*2352u+0x153u,183);
    /* Map the original instruction windows, including the port setup,
     * scene dispatcher and nested scene helper. */
    for (unsigned a=0x491f;a<=0x4b3b;a++) {
        size_t u=(size_t)((long)sector*2048+0x143+(long)a-0x4943);
        size_t pos=(u/2048u)*2352u+16u+u%2048u;
        assert(pos<(size_t)len);
        cd[(0x82u-0x68u)*8192u+(a&0x1fffu)]=raw[pos];
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,read_io,write_io,&status};
    uint8_t mpr[]={0xff,0xf8,0x82,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x100a]=0x90; ram[0x1fe]=0x46; ram[0x1ff]=0x3b;
    TheronV1ColdCpu cpu={.pc=0x4943,.sp=0xfd,.p=4,.a=0x12,.x=0x34,.y=0x56};
    unsigned cycles=0,steps=0;
    while (cpu.pc!=0x3b47 && steps++<100) {
        if (!theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles))
            fprintf(stderr,"graphics step failed at %04x, SP=%02x\n",cpu.pc,cpu.sp);
        else continue;
        abort();
    }
    assert(steps<100 && cpu.sp==0xff && !memcmp(bus.mpr,mpr,8));
    status=4; cpu=(TheronV1ColdCpu){.pc=0x4943,.sp=0xfd,.p=4};
    steps=0;
    while (cpu.pc!=0x5e2b && steps++<100)
        assert(theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles));
    assert(steps<100 && cpu.sp==0xf6 && ram[0x1f7]==0x71 && ram[0x1f8]==0x49);
    assert(!theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles));
    /* Exercise the main graphics path. External source calls return through
     * their real stack frames here; their own owners have separate tests. */
    memcpy(bus.mpr,mpr,8);
    status=0x20; ram[0x1fe]=0x46; ram[0x1ff]=0x3b;
    cpu=(TheronV1ColdCpu){.pc=0x4943,.sp=0xfd,.p=4};
    const uint16_t calls[]={0x4bb0,0x56de,0x563d,0x50f1,0x5111,0x570a};
    unsigned called=0; steps=0;
    while (cpu.pc!=0x3b47 && steps++<200) {
        if (cpu.pc<0x4943 || cpu.pc>=0x49fa) {
            assert(called<sizeof calls/sizeof calls[0] && cpu.pc==calls[called++]);
            uint8_t lo=ram[0x100u+(uint8_t)(cpu.sp+1u)];
            uint8_t hi=ram[0x100u+(uint8_t)(cpu.sp+2u)];
            cpu.sp+=2; cpu.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
        } else assert(theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles) && cycles);
    }
    assert(steps<200 && called==sizeof calls/sizeof calls[0] &&
        cpu.sp==0xff && !memcmp(bus.mpr,mpr,8));
    /* Both flags independently select the source calls. Return from each
     * external callee using its real JSR frame. */
    memcpy(bus.mpr,mpr,8);
    for (unsigned mask=0;mask<4;mask++) {
        ram[0x51]=(mask&1u)!=0; ram[0x50]=(mask&2u)!=0;
        ram[0x1fe]=0xcb; ram[0x1ff]=0x49;
        cpu=(TheronV1ColdCpu){.pc=0x49fa,.sp=0xfd,.p=4};
        ram[0x1fe]^=1u;
        assert(!theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles));
        ram[0x1fe]^=1u;
        unsigned calls_seen=0;
        for (unsigned i=0;i<30 && cpu.pc!=0x49cc;i++) {
            if (cpu.pc==0x4a09 || cpu.pc==0x4a84) {
                uint16_t rawret=cpu.pc==0x4a09 ? 0x4a00 : 0x4a07;
                assert((mask&(cpu.pc==0x4a09 ? 1u : 2u)) &&
                    ram[0x100u+(uint8_t)(cpu.sp+1u)]==(uint8_t)rawret &&
                    ram[0x100u+(uint8_t)(cpu.sp+2u)]==(uint8_t)(rawret>>8));
                cpu.sp+=2; cpu.pc=(uint16_t)(rawret+1u); ++calls_seen;
            } else assert(theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles) && cycles);
        }
        assert(cpu.pc==0x49cc && cpu.sp==0xff &&
            calls_seen==(unsigned)((mask&1u)!=0)+(unsigned)((mask&2u)!=0));
    }
    /* $4A09 can skip the update or run the live VDC loops and
     * $4B24 helper. The sibling $4A84 remains a separate owner. */
    memcpy(bus.mpr,mpr,8);
    for (unsigned enabled=0;enabled<2;enabled++) {
        assert(theron_v1_scene_cold_bus_write(&bus,0x47d3,(uint8_t)enabled));
        assert(theron_v1_scene_cold_bus_write(&bus,0x47bc,2));
        assert(theron_v1_scene_cold_bus_write(&bus,0x47bd,0));
        ram[0x1fe]=0x00; ram[0x1ff]=0x4a;
        cpu=(TheronV1ColdCpu){.pc=0x4a09,.sp=0xfd,.p=4};
        ram[0x1fe]^=1u;
        assert(!theron_v1_native_irq_scene_owns(&bus,&cpu));
        ram[0x1fe]^=1u;
        vdc_writes=0; steps=0;
        bool port=false,helper=false;
        while (cpu.pc!=0x4a01 && steps++<100000u) {
            if (cpu.pc==0x4932) port=true;
            if (cpu.pc==0x4b24) helper=true;
            assert(theron_v1_native_irq_scene_owns(&bus,&cpu));
            if (!theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles)) {
                fprintf(stderr,"scene failed at %04x sp=%02x\n",cpu.pc,cpu.sp); abort();
            }
            assert(cycles);
        }
        assert(steps<100000u && cpu.pc==0x4a01 && cpu.sp==0xff);
        assert(port==(enabled!=0) && helper==(enabled!=0) && (vdc_writes!=0)==(enabled!=0));
        uint8_t flag;
        assert(theron_v1_scene_cold_bus_read(&bus,0x47d3,&flag) && flag==0);
    }
    /* The second scene path selects the VDC port and uses the
     * source BSR to $4B24 when a row boundary is reached. */
    memcpy(bus.mpr,mpr,8);
    for (unsigned enabled=0;enabled<2;enabled++) {
        assert(theron_v1_scene_cold_bus_write(&bus,0x47d4,(uint8_t)enabled));
        assert(theron_v1_scene_cold_bus_write(&bus,0x3b7b,1));
        assert(theron_v1_scene_cold_bus_write(&bus,0x3b74,0));
        assert(theron_v1_scene_cold_bus_write(&bus,0x3b75,0));
        assert(theron_v1_scene_cold_bus_write(&bus,0x3b7a,0));
        assert(theron_v1_scene_cold_bus_write(&bus,0x47d8,31));
        ram[0x1fe]=0x07; ram[0x1ff]=0x4a;
        cpu=(TheronV1ColdCpu){.pc=0x4a84,.sp=0xfd,.p=4};
        ram[0x1ff]^=1u;
        assert(!theron_v1_native_irq_scene_owns(&bus,&cpu));
        ram[0x1ff]^=1u;
        vdc_writes=0; steps=0;
        bool port=false,helper=false;
        while (cpu.pc!=0x4a08 && steps++<100000u) {
            if (cpu.pc==0x491f) port=true;
            if (cpu.pc==0x4b24) helper=true;
            assert(theron_v1_native_irq_scene_owns(&bus,&cpu));
            if (!theron_v1_native_irq_graphics_step(&bus,&cpu,&cycles)) {
                fprintf(stderr,"second scene failed at %04x sp=%02x\n",cpu.pc,cpu.sp); abort();
            }
            assert(cycles);
        }
        assert(steps<100000u && cpu.pc==0x4a08 && cpu.sp==0xff);
        assert(port==(enabled!=0) && helper==(enabled!=0) && (vdc_writes!=0)==(enabled!=0));
        uint8_t flag;
        assert(theron_v1_scene_cold_bus_read(&bus,0x47d4,&flag) && flag==0);
    }
    free(cd); free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN,0x4d0);
    if (us) check(us,THERON_TRACK02_MD5_US_BIN,0x4d1);
    puts("PASS: authentic IRQ graphics dispatcher and bank restoration");
    return 0;
}
