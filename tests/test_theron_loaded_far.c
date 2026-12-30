#include "theron_v1_startup_far_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
static uint8_t rd(void *ctx,uint16_t a)
{
    uint8_t v=0;
    assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v;
}
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static uint32_t fingerprint(FILE *f)
{
    uint8_t bytes[4096]; size_t n; uint32_t h=2166136261u;
    while((n=fread(bytes,1,sizeof bytes,f))!=0)
        for(size_t i=0;i<n;i++) h=(h^bytes[i])*16777619u;
    assert(!ferror(f)); rewind(f); return h;
}
static void run(const char *path,bool jp)
{
    const unsigned sectors[]={260,388,516,644,772,900,1028};
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fingerprint(f)==(jp?0x17f3431bu:0xbf17446fu));
    for(unsigned d=0;d<7;d++) {
        unsigned sector=sectors[d]-(jp?1u:0u);
        for(unsigned bank=0;bank<8;bank++)
            for(unsigned part=0;part<4;part++) {
                assert(!fseek(f,(long)(sector+bank*4u+part)*2352L+16L,SEEK_SET));
                assert(fread(cd+bank*8192u+part*2048u,1,2048,f)==2048);
            }
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
        TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        for(unsigned which=0;which<2;which++) {
            memset(ram,0,sizeof ram); ram[0]=0x68;
            const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?(d==6?0x24:0x21):0x27,
                0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
            memcpy(ram+0x1f7,outer,sizeof outer);
            TheronV1ColdCpu cpu={.pc=(uint16_t)((jp?0xcc09:0xcc1c)+which*7u),
                                 .sp=0xf6,.p=0,.a=0x5a,.x=0x34,.y=0x21};
            TheronV1StartupFarSource source;
            assert(theron_v1_startup_far_loaded_bind(&bus,&cpu,jp,&source));
            assert(source.wrapper_pc==(jp?(d==6?0x45e0:0x45dd):0x45e3));
            unsigned wi=source.wrapper_pc-0x4000u;
            cd[wi+0x0bu]^=1;
            assert(!theron_v1_startup_far_loaded_bind(&bus,&cpu,jp,&source));
            cd[wi+0x0bu]^=1;
            unsigned ci=2u*8192u+((jp?0xcc09u:0xcc1cu)&8191u);
            cd[ci+8u]^=1;
            assert(!theron_v1_startup_far_loaded_bind(&bus,&cpu,jp,&source));
            cd[ci+8u]^=1;
            ram[0x1f9]^=1;
            assert(!theron_v1_startup_far_loaded_bind(&bus,&cpu,jp,&source));
            ram[0x1f9]^=1;
            assert(theron_v1_startup_far_loaded_bind(&bus,&cpu,jp,&source));
            TheronV1StartupFarEntry state={0};
            TheronV1SystemIrq1Cpu c={.core={cpu.pc,cpu.p,cpu.sp},
                                    .a=cpu.a,.x=cpu.x,.y=cpu.y};
            TheronV1HostCpuIrqBus io={.context=&bus,.read=rd,.peek=rd,.write=wr};
            TheronV1StartupFarResult r=THERON_START_FAR_STEP;
            unsigned steps=0,cycles=0;
            while(r==THERON_START_FAR_STEP) {
                assert(++steps<100);
                unsigned n=steps==1?7u:theron_v1_startup_far_entry_cycles_p(
                    (uint16_t)(c.core.pc-source.wrapper_pc+(jp?0x45dd:0x45e3)),
                    jp,c.core.p);
                assert(n && n<=7); cycles+=n;
                r=theron_v1_startup_far_entry_step(&source,&state,&c,bus.mpr,&io);
                if(r==THERON_START_FAR_INVALID)
                    fprintf(stderr,"invalid jp=%d d=%u which=%u pc=%04x sp=%02x step=%u\n",
                        jp,d,which,c.core.pc,c.core.sp,steps);
            }
            assert(r==THERON_START_FAR_CALLEE && !state.active);
            assert(c.core.pc==(which?(jp?0xcde0:0xcdee):0xcf02));
            assert(bus.mpr[6]==(which?0x6b:0x6d));
            assert(c.core.sp==0xf1 && cycles>50);
            assert(rd(&bus,0x21f2)==(uint8_t)(source.wrapper_pc+0x44));
            assert(rd(&bus,0x21f3)==0x46);
            bus.mpr[6]=0x6a;
        }
    }
    fclose(f);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if(!us) us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if(!jp || !us) return 77;
    run(jp,true); run(us,false);
    puts("PASS: authentic loaded far calls and paired wrappers"); return 0;
}
