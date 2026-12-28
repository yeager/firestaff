#include "theron_v1_startup_far_return.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t memory[65536];
static uint8_t get(void *context,uint16_t address)
{
    (void)context;
    return memory[address];
}
static void put(void *context,uint16_t address,uint8_t value)
{
    (void)context;
    memory[address]=value;
}
static void check(TheronV1StartupFarSource *source,bool nested)
{
    memset(memory,0,sizeof memory);
    memcpy(memory+0x45dd,source->wrapper,sizeof source->wrapper);
    static const uint8_t direct_frame[]={0x69,0x04,0x42,0x3f,0x40};
    static const uint8_t nested_frame[]={
        0x6a,0xb9,0xcb,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40
    };
    const uint8_t *frame=nested?nested_frame:direct_frame;
    size_t size=nested?sizeof nested_frame:sizeof direct_frame;
    uint8_t sp=nested?0xf3:0xfa, saved=nested?0x6a:0x69;
    memcpy(memory+0x2100u+sp+1u,frame,size);
    uint8_t mpr[]={0xff,0xf8,0x68,0x76,0x6e,0x70,nested?0x6c:0x6a,0};
    TheronV1HostCpuIrqBus bus={.peek=get,.read=get,.write=put};
    TheronV1SystemIrq1Cpu cpu={.core={.pc=0x4622,.sp=sp,.p=3}};
    assert(theron_v1_startup_far_return_step(source,0x6b,&cpu,mpr,&bus)==THERON_START_FRET_INVALID);
    for(unsigned i=0;i<4;i++)
        assert(theron_v1_startup_far_return_step(source,saved,&cpu,mpr,&bus)==THERON_START_FRET_STEP);
    assert(cpu.core.pc==0x4629 && cpu.core.sp==(uint8_t)(sp+1u) && mpr[6]==saved);
    assert(theron_v1_startup_far_return_step(source,saved,&cpu,mpr,&bus)==THERON_START_FRET_CALLER);
    assert(cpu.core.pc==(nested?0xcbba:0x4205) && cpu.core.sp==(uint8_t)(sp+3u));
}
int main(void)
{
    const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if(!path) return 77;
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)length);
    assert(raw && fread(raw,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1StartupFarSource source={0};
    assert(theron_v1_startup_far_source_read(raw,(size_t)length,THERON_TRACK02_MD5_JP_BIN,&source));
    assert(source.jp);
    check(&source,false);
    check(&source,true);
    free(raw);
    return 0;
}
