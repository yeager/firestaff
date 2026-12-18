#include "theron_v1_syscard_ad_read.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise the VDC destination path with a deterministic hardware port.
 * The live frontend tests supply actual game RAM and device timing. */
typedef struct {
    uint8_t control, latch_lo, latch_hi;
    unsigned reads, status_reads, writes;
    uint32_t ports[16];
    uint8_t values[16];
} Io;
static bool read_io(void *ctx,uint32_t a,uint8_t *v)
{
    Io *io=ctx;
    switch(a) {
    case 0x1ff80c: *v=io->status_reads++==1 ? 8u : 0u; return true;
    case 0x1ff803: *v=0; return true;
    case 0x1ff80d: *v=io->control; return true;
    case 0x1ff80a: *v=(uint8_t)(0x40u+io->reads++); return true;
    default: return false;
    }
}
static bool write_io(void *ctx,uint32_t a,uint8_t v)
{
    Io *io=ctx;
    if (a==0x1ff80d) { io->control=v; return true; }
    if (a==0x1ff808) { io->latch_lo=v; return true; }
    if (a==0x1ff809) { io->latch_hi=v; return true; }
    if (a==0x1fe000 || a==0x1fe002 || a==0x1fe003) {
        assert(io->writes<16);
        io->ports[io->writes]=a; io->values[io->writes++]=v; return true;
    }
    return false;
}
/* Test-only caller frames. The alternate layout and its mapping were
 * observed in the native $355B path. The direct and panel frames exercise
 * the existing source-defined callers independently of a running game. */
static void check_outer_contexts(void)
{
    static const uint16_t direct[]={0x3863,0x361b,0x3141,0x0080,0x3117,0x4f64,
        0x49d0,0x42bc,0x429c,0x4d60,0x401d};
    static const uint16_t panel[]={0x3863,0x361b,0x3141,0x0080,0x3117,0x4f64,
        0x4c29,0x4a18,0x42bc,0x429c,0x4d60,0x401d};
    static const uint16_t alternate[]={0x3863,0x355d,0x3548,0x3141,0x0080,
        0x3117,0x4f64,0x4c29,0x4a18,0x42bc,0x429c,0x4d60,0x401d};
    const uint16_t *layouts[]={direct,panel,alternate};
    const unsigned counts[]={sizeof direct/sizeof direct[0],
        sizeof panel/sizeof panel[0],sizeof alternate/sizeof alternate[0]};
    for (unsigned layout=0;layout<3;layout++) for (unsigned depth=0;depth<3;depth++) {
        uint8_t ram[8192]={0},backup[2048]={0};
        uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
        Io io={0};
        TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
            backup,sizeof backup,NULL,0,read_io,write_io,&io};
        uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
        if (layout==2) for (unsigned k=0;k<4;k++) {
            mpr[3+k]=(uint8_t)(0x7c+k);
            ram[0x1b7e + k]=mpr[3+k];
        }
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        ram[0x1861]=0x20; ram[0x1862]=0x36; ram[0x1863]=0xe0; ram[0xff]=0xff;
        const unsigned off=depth*2u;
        uint8_t *stack=ram+0x1e1;
        if (depth==1) { stack[0]=0x09; stack[1]=0xf4; }
        if (depth==2) {
            stack[0]=0xf7; stack[1]=0xf6; stack[2]=0x46; stack[3]=0xf4;
        }
        for (unsigned k=0;k<counts[layout];k++) {
            uint16_t w=layouts[layout][k];
            stack[off+2*k]=(uint8_t)w; stack[off+2*k+1]=(uint8_t)(w>>8);
        }
        const uint16_t pcs[]={0xe036,0xf6db,0xf337};
        const uint16_t next[]={0xf407,0xf6de,0xf339};
        TheronV1ColdCpu cpu={.pc=pcs[depth],.sp=0xe0};
        unsigned cycles;
        /* Saved stream pointer is data, not a return address. */
        for (unsigned k=0;k<off+2u*counts[layout];k++) {
            if (k>=off && layouts[layout][(k-off)/2u]==0x4d60) continue;
            stack[k]^=1; TheronV1ColdCpu copy=cpu;
            assert(theron_v1_syscard_ad_read_step(&bus,&copy,&cycles)==THERON_AD_READ_INVALID);
            assert(!memcmp(&cpu,&copy,sizeof cpu)); stack[k]^=1;
        }
        for (unsigned k=0;k<8;k++) {
            bus.mpr[k]^=1; TheronV1ColdCpu copy=cpu;
            assert(theron_v1_syscard_ad_read_step(&bus,&copy,&cycles)==THERON_AD_READ_INVALID);
            bus.mpr[k]^=1;
        }
        for (unsigned k=0;k<3;k++) {
            ram[0x1861+k]^=1; TheronV1ColdCpu copy=cpu;
            assert(theron_v1_syscard_ad_read_step(&bus,&copy,&cycles)==THERON_AD_READ_INVALID);
            ram[0x1861+k]^=1;
        }
        if (layout==2) for (unsigned k=0;k<4;k++) {
            ram[0x1b7e + k]^=1; TheronV1ColdCpu copy=cpu;
            assert(theron_v1_syscard_ad_read_step(&bus,&copy,&cycles)==THERON_AD_READ_INVALID);
            ram[0x1b7e + k]^=1;
        }
        assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_STEP);
        assert(cpu.pc==next[depth] && cpu.sp==0xe0);
        free(cd);
    }
}

int main(void)
{
    check_outer_contexts();
    static uint8_t ram[8192], backup[2048];
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    Io io={.control=0xc0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,read_io,write_io,&io};
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Source caller and the live descriptor's JSR frames, plus saved pointer. */
    ram[0x1861]=0x20; ram[0x1862]=0x36; ram[0x1863]=0xe0;
    const uint8_t frames[]={0x63,0x38,0x1b,0x36,0x41,0x31,0x80,0x00,
        0x17,0x31,0x64,0x4f,0xd0,0x49,0xbc,0x42,0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1e1,frames,sizeof frames);
    const uint8_t args[]={4,0,0,0x10,0x12,0x34,0,0xff};
    memcpy(ram+0xf8,args,sizeof args);
    TheronV1ColdCpu cpu={.pc=0xe036,.sp=0xe0,.p=0};
    unsigned cycles=0;
    for (unsigned i=0;i<sizeof frames;i++) {
        if (i==18 || i==19) continue; /* saved stream pointer */
        ram[0x1e1+i]^=1;
        assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_INVALID);
        assert(cpu.pc==0xe036 && cpu.sp==0xe0);
        ram[0x1e1+i]^=1;
    }
    ram[0xff]=1; /* Other modes remain an explicit boundary. */
    assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_INVALID);
    ram[0xff]=0xff;
    unsigned steps=0, polls=0, total=0;
    TheronV1AdReadResult result=THERON_AD_READ_STEP;
    while (result==THERON_AD_READ_STEP && steps++<2000) {
        if (cpu.pc==0xf407) ++polls;
        uint16_t pc=cpu.pc;
        if (pc==0xf450) {
            ram[0xfb]=1;
            assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_INVALID);
            assert(cpu.pc==pc);
            ram[0xfb]=0;
        }
        result=theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles);
        if (pc==0xf701 || pc==0xf725) assert((cpu.p&0xc2u)==0xc0u);
        if (pc==0xf441 || pc==0xf44b || pc==0xf33e || pc==0xf343) assert(cycles==6);
        if (pc==0xf450) assert(cycles==8);
        assert(result!=THERON_AD_READ_INVALID && cycles && cycles<=8);
        total+=cycles;
    }
    assert(result==THERON_AD_READ_RETURN && cpu.pc==0x3864 && cpu.sp==0xe2);
    assert(polls==2 && total>0 && io.latch_lo==0x12 && io.latch_hi==0x34);
    assert(io.control==0xc0 && ram[0x272]==0 && ram[0xf8]==0 && ram[0xf9]==0);
    assert(io.writes==8);
    const uint32_t ports[]={0x1fe000,0x1fe002,0x1fe003,0x1fe000,
        0x1fe002,0x1fe003,0x1fe002,0x1fe003};
    const uint8_t values[]={0,0,0x10,2,0x42,0x43,0x44,0x45};
    assert(!memcmp(io.ports,ports,sizeof ports) && !memcmp(io.values,values,sizeof values));
    /* Natural alternate stage frame and direct CD-RAM destination. The
     * source increments both the pointer and the 16-bit byte count. */
    const uint8_t alt_mpr[]={0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,alt_mpr,false));
    memcpy(ram+0x1b7e,alt_mpr+3,4);
    const uint8_t alt_frames[]={0x63,0x38,0x5d,0x35,0x48,0x35,0x41,0x31,
        0x80,0x00,0x17,0x31,0x64,0x4f,0x29,0x4c,0x18,0x4a,0xbc,0x42,
        0x9c,0x42,0x60,0x4d,0x1d,0x40};
    memcpy(ram+0x1e1,alt_frames,sizeof alt_frames);
    const uint8_t direct_args[]={2,0,0xff,0x80,0,0,0,0};
    memcpy(ram+0xf8,direct_args,sizeof direct_args);
    io=(Io){.control=0xc0}; cpu=(TheronV1ColdCpu){.pc=0xe036,.sp=0xe0};
    steps=0; result=THERON_AD_READ_STEP;
    while (result==THERON_AD_READ_STEP && steps++<2000) {
        if (cpu.pc==0xf425) {
            uint8_t lo=ram[0xfa], hi=ram[0xfb];
            ram[0xfa]=0; ram[0xfb]=0;
            assert(theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles)==THERON_AD_READ_INVALID);
            assert(cpu.pc==0xf425);
            ram[0xfa]=lo; ram[0xfb]=hi;
        }
        result=theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles);
    }
    assert(result==THERON_AD_READ_RETURN && cpu.pc==0x3864 && cpu.sp==0xe2);
    unsigned dest=(0x7du-0x68u)*8192u+0xffu;
    assert(cd[dest]==0x42 && cd[dest+1]==0x43);
    assert(ram[0xf8]==0 && ram[0xf9]==0 && ram[0xfa]==1 && ram[0xfb]==0x81);
    assert(io.reads==4 && io.writes==0);
    /* A 256-byte transfer exercises the count borrow at $F431. */
    const uint8_t borrow_args[]={0,1,0xf0,0x80,0,0,0,0};
    memcpy(ram+0xf8,borrow_args,sizeof borrow_args);
    memcpy(ram+0x1e1,alt_frames,sizeof alt_frames);
    io=(Io){.control=0xc0}; cpu=(TheronV1ColdCpu){.pc=0xe036,.sp=0xe0};
    steps=0; unsigned borrows=0; result=THERON_AD_READ_STEP;
    while (result==THERON_AD_READ_STEP && steps++<12000) {
        if (cpu.pc==0xf431) ++borrows;
        result=theron_v1_syscard_ad_read_step(&bus,&cpu,&cycles);
    }
    assert(result==THERON_AD_READ_RETURN && borrows==1 && io.reads==258);
    assert(ram[0xf8]==0 && ram[0xf9]==0 && ram[0xfa]==0xf0 && ram[0xfb]==0x81);
    dest=(0x7du-0x68u)*8192u+0xf0u;
    assert(cd[dest]==0x42 && cd[dest+255]==0x41);
    free(cd);
    puts("AD_READ VDC and direct RAM source paths passed"); return 0;
}
