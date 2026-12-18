#include "theron_v1_native_graphics_4875.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef struct { unsigned writes; uint8_t reg; } Io;
static bool read_io(void *p,uint32_t a,uint8_t *v)
{ (void)p; (void)a; (void)v; return false; }
static bool write_io(void *p,uint32_t a,uint8_t v)
{
    Io *io=p;
    if (a!=0x1fe000u && a!=0x1fe002u) return false;
    ++io->writes; io->reg=v; return true;
}
static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    for (unsigned a=0x4875;a<=0x48ae;a++) {
        size_t off=(size_t)(sector+(a-0x4800u)/2048u)*2352u+16u+(a&2047u);
        assert(off<(size_t)len); cd[(0x82u-0x68u)*8192u+(a&8191u)]=raw[off];
    }
    Io io={0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,read_io,write_io,&io};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t stack[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,0x4b,0x46};
    for (unsigned i=0;i<sizeof stack;i++) ram[0x1f7+i]=stack[i];
    ram[0x5a]=1; ram[0xf3]=0xff; ram[0x1b33]=9;
    TheronV1ColdCpu cpu={.pc=0x4875,.sp=0xf6,.p=0,.a=6,.x=6,.y=3};
    unsigned cycles=0;
    for (unsigned n=0;cpu.pc!=0x48a9 && n<10;n++)
        assert(theron_v1_native_graphics_4875_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x48a9 && ram[0x5a]==0 && ram[0x1b33]==0 && cpu.sp==0xf4);
    for (unsigned n=0;n<6;n++) assert(theron_v1_native_graphics_4875_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x48a9 || cpu.pc==0x48ac);
    /* IRQ handler owns this counter. Model its observed increment here. */
    ram[0x1b33]=1;
    for (unsigned n=0;cpu.pc!=0x3ad5 && n<100;n++)
        assert(theron_v1_native_graphics_4875_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x3ad5 && cpu.sp==0xf8 && ram[0xf3]==0x3b);
    assert(io.writes==2 && io.reg==0x3b);
    assert(ram[0x1b70]==0xff && ram[0x1b73]==0xff &&
        !ram[0x1b74] && !ram[0x1b76] && ram[0x1b77]==1 && !ram[0x1b78]);
    cpu.pc=0x4875; cpu.sp=0xf6; ram[0x1f7]^=1;
    assert(!theron_v1_native_graphics_4875_step(&bus,&cpu,&cycles));
    free(cd); free(raw);
}
/* Exercise the source-owned $48AF path with a constructed far-call frame.
 * The IRQ counter is supplied by the test after observing the wait. */
typedef struct { unsigned count; bool bad; } VdcWrites;
static bool write_vdc(void *p,uint32_t a,uint8_t v)
{
    VdcWrites *w=p;
    static const uint32_t first_addr[]={0x1fe000,0x1fe002,0x1fe003,0x1fe000};
    static const uint8_t first_val[]={0,0,0,2};
    if (w->count<4) {
        if (a!=first_addr[w->count] || v!=first_val[w->count]) w->bad=true;
    } else {
        unsigned i=(w->count-4)%4;
        if (a!=(i%2 ? 0x1fe003u : 0x1fe002u) || v!=(i%2 ? 1u : 0u))
            w->bad=true;
    }
    ++w->count;
    return !w->bad;
}
static void check_48af(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    for (unsigned a=0x48a6;a<=0x48d6;a++) {
        size_t off=(size_t)(sector+(a-0x4800u)/2048u)*2352u+16u+(a&2047u);
        assert(off<(size_t)len); cd[(0x82u-0x68u)*8192u+(a&8191u)]=raw[off];
    }
    VdcWrites writes={0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,read_io,write_vdc,&writes};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t frame[]={0xd4,0x3a,0x6b,0x6a,0x69,0x81,0x80,0xc6,0x44,0xbc,0x42};
    for (unsigned i=0;i<sizeof frame;i++) ram[0x1ef+i]=frame[i];
    TheronV1ColdCpu cpu={.pc=0x48af,.sp=0xee,.p=0};
    unsigned cycles=0;
    cd[(0x82u-0x68u)*8192u+0x8af]^=1;
    assert(!theron_v1_native_graphics_48af_step(&bus,&cpu,&cycles));
    cd[(0x82u-0x68u)*8192u+0x8af]^=1;
    assert(theron_v1_native_graphics_48af_step(&bus,&cpu,&cycles));
    assert(theron_v1_native_graphics_48af_step(&bus,&cpu,&cycles));
    for (unsigned i=0;i<6;i++) assert(theron_v1_native_graphics_48af_step(&bus,&cpu,&cycles));
    assert((cpu.pc==0x48a9 || cpu.pc==0x48ac) && cpu.sp==0xec && !writes.count);
    ram[0x1b33]=1;
    for (unsigned i=0;cpu.pc!=0x3ad5 && i<10000;i++)
        assert(theron_v1_native_graphics_48af_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x3ad5 && cpu.sp==0xf0 && !writes.bad && writes.count==4100);
    assert(ram[0x5a]==0);
    free(cd); free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) { check(jp,THERON_TRACK02_MD5_JP_BIN,0x4d0); check_48af(jp,THERON_TRACK02_MD5_JP_BIN,0x4d0); }
    if (us) { check(us,THERON_TRACK02_MD5_US_BIN,0x4d1); check_48af(us,THERON_TRACK02_MD5_US_BIN,0x4d1); }
    puts("PASS: authentic graphics init, IRQ wait and return");
    return 0;
}
