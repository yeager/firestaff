#include "theron_v1_host_system_irq1.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[65536]; unsigned cycles; } Memory;
static uint8_t read_byte(void *p,uint16_t a) { return ((Memory *)p)->bytes[a]; }
static void write_byte(void *p,uint16_t a,uint8_t v)
{
    ((Memory *)p)->bytes[a]=v;
}
static void advance(void *p,unsigned n) { ((Memory *)p)->cycles+=n; }
static TheronV1CpuIrqSample last_cycle(void *p,uint8_t flags)
{
    advance(p,1); return (TheronV1CpuIrqSample){.previous_p=flags};
}
static uint8_t *load(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p && fread(p,1,(size_t)n,f)==(size_t)n);
    fclose(f); *size=(size_t)n; return p;
}

static void check(const uint8_t *rom,const uint8_t *track,size_t n,
    const char *md5,bool jp)
{
    TheronV1SystemIrq1Source source={0};
    assert(theron_v1_system_irq1_source_read(track,n,md5,&source));
    Memory m={0};
    (void)rom; /* Native execution does not map the BIOS ROM. */
    uint16_t entry=jp ? 0x42bcu : 0x42bfu;
    size_t off=(jp?0x81800u:0x82000u)+(entry&8191u);
    assert(scene_media_copy_user(track,n,md5,off,m.bytes+entry,14));
    m.bytes[0x2202]=(uint8_t)entry;
    m.bytes[0x2203]=(uint8_t)(entry>>8);
    m.bytes[0x20f5]=2;
    m.bytes[0x2008]=1;
    uint8_t mpr[8]={0xff,0xf8,0x68,0,0,0,0,0};
    Theron_V1_VdcDevice vdc;
    theron_v1_vdc_device_init(&vdc);
    TheronV1VdcDisplayClock video={.device=&vdc,.status=0x20,.irq_asserted=true};
    TheronV1SceneHostIrq host={.accepted=&video};
    TheronV1HostCpuIrqBus memory={&m,advance,read_byte,read_byte,write_byte,last_cycle};
    TheronV1HostVdcBus adapter;
    TheronV1HostCpuIrqBus bus;
    assert(theron_v1_host_vdc_bus_bind(&adapter,mpr,&video,&memory,&bus));
    TheronV1SystemIrq1Cpu cpu={.core={.pc=0xe870,.p=4,.sp=0xfa},
        .a=0x12,.x=0x34,.y=0x56};
    TheronV1SceneLiveIrq irq={0};
    TheronV1SceneClock clock={0};
    Theron_V1_CddaSequence sequence={0};
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={0};
    TheronV1SceneLiveIrqResult route;
    uint8_t status=0xff;
#define RUN() theron_v1_host_system_irq1_dispatch(&source,&host,&cpu,&adapter, \
    &bus,&irq,&clock,&sequence,&sprites,&pad,NULL,&status,&route)
    m.bytes[0x2202]++;
    assert(RUN()==THERON_HOST_SYSIRQ_INVALID && !m.cycles &&
        cpu.core.pc==0xe870 && cpu.core.sp==0xfa && video.status==0x20);
    m.bytes[0x2202]--;
    mpr[7]=1;
    assert(RUN()==THERON_HOST_SYSIRQ_INVALID && !m.cycles);
    mpr[7]=0;
    assert(RUN()==THERON_HOST_SYSIRQ_GAME);
    assert(status==0x20 && !video.status && !video.irq_asserted &&
        !host.accepted && route==THERON_LIVE_IRQ_POLL_PAD);
    assert(cpu.core.pc==entry+14u && cpu.core.sp==0xf7 &&
        m.bytes[0x21fa]==0x12 && m.bytes[0x21f9]==0x56 &&
        m.bytes[0x21f8]==0x34);
    for (unsigned i=0;i<2;i++) {
        irq=(TheronV1SceneLiveIrq){0}; clock=(TheronV1SceneClock){0};
        cpu=(TheronV1SystemIrq1Cpu){.core={.pc=0xe870,.p=4,.sp=0xfa},
            .a=0x12,.x=0x34,.y=0x56};
        host.accepted=&video; video.status=i?0x04:0x20; video.irq_asserted=true;
        m.bytes[0x20f5]=0; m.cycles=0;
        assert(RUN()==(i ? THERON_HOST_SYSIRQ_SYSTEM_CONTINUE :
                            THERON_HOST_SYSIRQ_DEVICE_WORK));
        assert(cpu.core.pc==(i?0xe8b9u:0xe87eu) && cpu.core.sp==0xf7);
        assert(!video.status && !video.irq_asserted && host.accepted==&video);
        assert(m.bytes[0x20f6]==(i?0x04:0x20));
    }
#undef RUN
}
int main(void)
{
    const char *bios=getenv("FIRESTAFF_THERON_SYSCARD_RAW");
    if (!bios) return 77;
    size_t rn; uint8_t *rom=load(bios,&rn);
    assert(rn==262656u && theron_v1_track02_raw_bytes_match_md5(rom,rn,
        "ff1a674273fe3540ccef576376407d1d") &&
        theron_v1_track02_raw_bytes_match_md5(rom+512u,262144u,
        "38179df8f4ac870017db21ebcbf53114"));
    static const uint8_t entry[]={0x9f,0xf5,0xfa,0x48,0xda,0x5a};
    static const uint8_t direct[]={0x6c,0x02,0x22};
    static const uint8_t work[]={0xad,0,0,0x85,0xf6,0x5f,0xf6,0x3b};
    assert(!memcmp(rom+512u+0x870u,entry,sizeof entry) &&
        !memcmp(rom+512u+0x86du,direct,sizeof direct) &&
        !memcmp(rom+512u+0x876u,work,sizeof work));
    const char *env[]={"FIRESTAFF_THERON_TRACK02_JP_RAW","FIRESTAFF_THERON_TRACK02_RAW"};
    const char *md5[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    bool ran=false;
    for (unsigned i=0;i<2;i++) {
        const char *path=getenv(env[i]);
        if (path) {
            size_t n; uint8_t *track=load(path,&n);
            check(rom,track,n,md5[i],i==0); free(track); ran=true;
        }
    }
    free(rom);
    if (!ran) return 77;
    puts("System Card IRQ handoff passed"); return 0;
}
