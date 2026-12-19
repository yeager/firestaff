#include "theron_v1_startup_timing.h"
#include "theron_v1_startup_sequence.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned wait_cycles;
static void wait_advance(void *context,unsigned n) { (void)context; wait_cycles+=n; }
static TheronV1CpuIrqSample wait_last(void *context,uint8_t p)
{
    wait_advance(context,1);
    return (TheronV1CpuIrqSample){.previous_p=p,.mask_delay=3};
}
static uint8_t memory[65536];
static uint16_t writes[256];
static uint8_t values[256];
static unsigned write_count;
static Theron_V1_VdcDevice vdc;
static uint8_t peek(void *unused,uint16_t address)
{
    (void)unused; return memory[address];
}
static uint8_t read_byte(void *unused,uint16_t address)
{
    (void)unused; return memory[address];
}
static void write_byte(void *unused,uint16_t address,uint8_t value)
{
    (void)unused; assert(write_count<256);
    writes[write_count]=address; values[write_count++]=value; memory[address]=value;
}
static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1StartupSequenceSource sequence={0};
    assert(theron_v1_startup_sequence_read(raw,(size_t)len,md5,&sequence));
    memset(memory,0,sizeof memory); memory[0x2000]=0x68;
    size_t base=jp?0x81800u:0x82000u;
    uint16_t call=jp?0x41deu:0x41e1u, wrapper=jp?0x45ddu:0x45e3u;
    uint16_t mapper=jp?0x44e7u:0x44edu, wait=jp?0x4526u:0x452cu;
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(call&8191u),
        memory+call,sizeof sequence.far.call));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(wrapper&8191u),
        memory+wrapper,sizeof sequence.far.wrapper));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd5fau&8191u),
        memory+0xd5fa,sizeof sequence.clear.code));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(mapper&8191u),
        memory+mapper,sizeof sequence.mapper.code));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd615u&8191u),
        memory+0xd615,sizeof sequence.palette.code));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+14u*8192u+0xbf7u,
        memory+0x6bf7,32));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+(wait&8191u),memory+wait,12));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd637u&8191u),
        memory+0xd637,0x12));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u+(0xd649u&8191u),
        memory+0xd649,4));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+0x11du,memory+0x411d,32));

    free(raw);

    uint8_t mpr[8]={0xff,0xf8,0x68,0,0,0,0x6a,0};
    TheronV1HostCpuIrqBus bus={.peek=peek,.read=read_byte,.write=write_byte};
    TheronV1SystemIrq1Cpu cpu={.core={.pc=jp?0x41de:0x41e1,.sp=0xfd,.p=4},
        .a=0xff,.x=0x12,.y=0x34};
    /* Raw return from the enclosing JSR $4190. */
    memory[0x21fe]=0x3f; memory[0x21ff]=0x40;
    TheronV1StartupSequence state={0};
    TheronV1SceneClock clock={.timer_28b7=7};
    TheronV1VdcDisplayClock video={.device=&vdc};
    TheronV1SceneHostIrq host={0};
    TheronV1SceneWaitHardware hw={NULL,wait_advance,wait_last};
    uint16_t vector=0;
    memory[0x28b7]=7;
    wait_cycles=0;
    unsigned steps=0,timed=0, bpl_taken=0,bpl_not=0,blocks=0,cycles=0;
    TheronV1StartupSequenceResult r;
    do {
        write_count=0;
        uint8_t op=peek(NULL,cpu.core.pc), p=cpu.core.p;
        TheronV1StartupTiming timing={0};
        unsigned old_wait_cycles=wait_cycles;
        r=theron_v1_startup_sequence_step_timed(&sequence,&state,&cpu,mpr,&bus,
            &clock,&video,&host,&hw,&vector,&timing);
        if(timing.hardware_advanced) {
            assert(!timing.cpu_cycles && wait_cycles>old_wait_cycles);
            unsigned expected=op==0xcd?5u:(p&2u)?4u:2u;
            assert(wait_cycles-old_wait_cycles==expected);
        } else {
            assert(timing.cpu_cycles && wait_cycles==old_wait_cycles);
            cycles+=timing.cpu_cycles;
            if(op==0x10) {
                assert(timing.cpu_cycles==((p&0x80)?2u:4u));
                if(p&0x80) ++bpl_not; else ++bpl_taken;
            }
            if(op==0x73 || op==0xf3) {
                assert(timing.cpu_cycles==209); ++blocks;
            }
        }
        assert(r!=THERON_SEQUENCE_INVALID && r!=THERON_SEQUENCE_VDC_IRQ &&
            r!=THERON_SEQUENCE_OTHER_IRQ && ++steps<500);
        if (r==THERON_SEQUENCE_TIMED_STEP) {
            ++timed;
            if (timed==2) { clock.timer_28b7=8; memory[0x28b7]=8; }
            if (timed==6) { clock.timer_28b7=9; memory[0x28b7]=9; }
        }
    } while (r!=THERON_SEQUENCE_RETURN);
    assert(cpu.core.pc==(jp?0x41e3u:0x41e6u) && mpr[6]==0x6a && mpr[3]==0x76);
    assert(timed>=8 && wait_cycles>=32);
    assert(bpl_taken==63 && bpl_not==1 && blocks==2 && cycles>1000);
    for (unsigned i=0;i<32;++i)
        assert(memory[0x28bcu+i]==memory[0x411du+(i&1u)]);
    assert(theron_v1_startup_sequence_step(&sequence,&state,&cpu,mpr,&bus,
        &clock,&video,&host,&hw,&vector)==THERON_SEQUENCE_INVALID);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if (path) { check(path,cases[i].md5,cases[i].jp); ran=true; }
    }
    if (!ran) return 77;
    puts("PASS: authenticated startup instruction timing and wait ownership");
    return 0;
}
