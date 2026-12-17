#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_host_vdc_bus.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t mem[65536]; unsigned cycles; } Memory;
static uint8_t read_mem(void *p,uint16_t a) { return ((Memory *)p)->mem[a]; }
static void write_mem(void *p,uint16_t a,uint8_t v) { ((Memory *)p)->mem[a]=v; }
static void advance(void *p,unsigned n) { ((Memory *)p)->cycles+=n; }
static TheronV1CpuIrqSample last(void *p,uint8_t flags)
{
    advance(p,1);
    return (TheronV1CpuIrqSample){.previous_p=flags};
}
static uint8_t *load(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p && fread(p,1,(size_t)n,f)==(size_t)n);
    fclose(f); *size=(size_t)n; return p;
}
int main(int argc,char **argv)
{
    if (argc!=4) return 77;
    size_t size,rs; uint8_t *track=load(argv[1],&size), *rom=load(argv[3],&rs);
    TheronV1SystemIrq1Source source={0};
    assert(theron_v1_system_irq1_source_read(track,size,argv[2],&source));
    assert(!theron_v1_system_irq1_source_read(track,size,"invalid",&source));
    assert(rs>=0x2200);
    Memory m={0};
    memcpy(m.mem+0xe000,rom+0x200,8192);
    size_t user=(source.jp?0x81800u:0x82000u)+
        ((source.jp?0x42bcu:0x42bfu)&8191u);
    bool iso=!strcmp(argv[2],THERON_TRACK02_MD5_JP_ISO) ||
             !strcmp(argv[2],THERON_TRACK02_MD5_US_ISO);
    size_t offset=iso?user-(source.jp?224u:225u)*2048u:
        (user/2048u)*2352u+16u+user%2048u;
    uint16_t entry=source.jp?0x42bcu:0x42bfu;
    assert(offset+14u<=size); memcpy(m.mem+entry,track+offset,14);
    free(track); free(rom);
    m.mem[0x2208]=(uint8_t)entry; m.mem[0x2209]=(uint8_t)(entry>>8);
    TheronV1HostCpuIrqBus bus={&m,advance,read_mem,read_mem,write_mem,last};
    Theron_V1_VdcDevice device;
    TheronV1VdcDisplayClock video={.device=&device};
    TheronV1SceneHostIrq host={.accepted=&video};
    TheronV1SystemIrq1Cpu cpu={.core={.pc=0xe870,.p=4,.sp=0xff},
        .a=0x12,.x=0x34,.y=0x56};
    m.mem[0x20f5]=2;
    assert(theron_v1_system_irq1_enter(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_OTHER_VECTOR);
    assert(cpu.core.pc==0xe86d && cpu.core.sp==0xff && m.cycles==8);
    m.mem[0x2202]=(uint8_t)entry; m.mem[0x2203]=(uint8_t)(entry>>8);
    m.mem[0x2202]++;
    assert(theron_v1_system_irq1_direct(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_INVALID);
    assert(cpu.core.pc==0xe86d && cpu.core.sp==0xff && m.cycles==8);
    m.mem[0x2202]--; m.mem[0x20f5]=0;
    assert(theron_v1_system_irq1_direct(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_INVALID);
    assert(cpu.core.pc==0xe86d && cpu.core.sp==0xff && m.cycles==8);
    m.mem[0x20f5]=2;
    assert(theron_v1_system_irq1_direct(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_GAME_STATUS);
    assert(cpu.core.pc==entry+3u && cpu.core.sp==0xfc && m.cycles==24);
    assert(m.mem[0x21ff]==0x12 && m.mem[0x21fe]==0x56 && m.mem[0x21fd]==0x34);
    /* Only the game prologue pushed registers, with no BSR frame. */
    {
        Theron_V1_VdcDevice device;
        theron_v1_vdc_device_init(&device);
        TheronV1VdcDisplayClock video={.device=&device,.status=0x20,.irq_asserted=true};
        TheronV1HostVdcBus adapter;
        TheronV1HostCpuIrqBus mapped;
        uint8_t mpr[8]={0xff};
        assert(theron_v1_host_vdc_bus_bind(&adapter,mpr,&video,&bus,&mapped));
        host.accepted=&video;
        TheronV1SceneClock clock={0};
        Theron_V1_CddaSequence seq={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneLiveIrq irq={0};
        TheronV1SceneLiveIrqResult route;
        uint8_t status=0;
        assert(theron_v1_system_irq1_game_status(&source,&host,&cpu,&adapter,&mapped,
            &irq,&clock,&seq,&sprites,&pad,1,NULL,&status,&route)==
            THERON_SYSTEM_IRQ1_GAME_DISPATCHED);
        assert(status==0x20 && !video.status && !video.irq_asserted &&
            !host.accepted && route==THERON_LIVE_IRQ_POLL_PAD);
        assert(cpu.core.pc==entry+14u && cpu.core.sp==0xfc && cpu.a==0);
        irq=(TheronV1SceneLiveIrq){0}; clock=(TheronV1SceneClock){0};
        host.accepted=&video; video.status=4; video.irq_asserted=true;
        cpu.core.pc=(uint16_t)(entry+3u);
        assert(theron_v1_system_irq1_game_status(&source,&host,&cpu,&adapter,&mapped,
            &irq,&clock,&seq,&sprites,&pad,1,NULL,&status,&route)==
            THERON_SYSTEM_IRQ1_GAME_DISPATCHED);
        assert(status==4 && route==THERON_LIVE_IRQ_SKIPPED &&
            cpu.core.pc==entry+10u && cpu.a==4 && !host.accepted);
    }
    host.accepted=&video;
    cpu.core.sp=0xff; cpu.a=0x12; cpu.x=0x34; cpu.y=0x56;

    cpu.core.pc=0xe870; m.mem[0x20f5]=0; m.cycles=0;
    assert(theron_v1_system_irq1_enter(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_WORK);
    assert(cpu.core.pc==0xe876 && cpu.core.sp==0xfc && m.cycles==15);
    assert(m.mem[0x21ff]==0x12 && m.mem[0x21fe]==0x34 && m.mem[0x21fd]==0x56);
    for (unsigned value=0;value<256;value++) {
        cpu.core.pc=0xe876; cpu.core.p=4; m.cycles=0;
        m.mem[0]=(uint8_t)value;
        TheronV1SystemIrq1Route route=theron_v1_system_irq1_work_prefix(
            &source,&host,&cpu,&bus);
        assert(route==((value&0x20u)?THERON_SYSTEM_IRQ1_DEVICE_WORK:THERON_SYSTEM_IRQ1_CONTINUE));
        assert(cpu.core.pc==((value&0x20u)?0xe87e:0xe8b9));
        assert(cpu.a==value && m.mem[0x20f6]==value);
        assert((cpu.core.p&0x82u)==((value&0x80u)|(value?0u:2u)));
        assert(m.cycles==((value&0x20u)?15u:17u));
        assert(cpu.core.sp==0xfc);
    }
    /* A mapped System Card status read acknowledges the live VDC.
     * The later game read must see the current status, not the saved F6. */
    uint8_t mpr[8]={0xff};
    TheronV1HostVdcBus adapter;
    TheronV1HostCpuIrqBus mapped;
    assert(theron_v1_host_vdc_bus_bind(&adapter,mpr,&video,&bus,&mapped));
    video.status=0x24; video.irq_asserted=true;
    cpu.core.pc=0xe876; cpu.core.p=4;
    assert(theron_v1_system_irq1_work_prefix(&source,&host,&cpu,&mapped)==
        THERON_SYSTEM_IRQ1_DEVICE_WORK);
    assert(m.mem[0x20f6]==0x24 && !video.status && !video.irq_asserted &&
        host.accepted==&video);
    TheronV1SceneClock clock={0};
    Theron_V1_CddaSequence sequence={0};
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={0};
    TheronV1SceneLiveIrq irq={0};
    TheronV1SceneLiveIrqResult route;
    uint8_t status=0xff;
    assert(theron_v1_scene_host_irq_read_dispatch(&host,&irq,&clock,&sequence,
        &sprites,&pad,1,NULL,&status,&route));
    assert(status==0 && !host.accepted && route==THERON_LIVE_IRQ_POLL_PAD);
    host.accepted=&video;
    cpu.core.p=4; cpu.a=0x12; cpu.x=0x34; cpu.y=0x56;
    /* The test supplies the boundary after system work. It does not
     * execute or claim to reproduce the intervening System Card code. */
    cpu.core.pc=0xe8b4; m.cycles=0;
    assert(theron_v1_system_irq1_dispatch(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_CONTINUE);
    assert(cpu.core.pc==0xe8b9 && cpu.core.sp==0xfc && m.cycles==8);
    cpu.core.pc=0xe8b4; m.mem[0x20f5]=0x10; m.cycles=0;
    m.mem[0x2208]++;
    assert(theron_v1_system_irq1_dispatch(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_INVALID && !m.cycles);
    m.mem[0x2208]--;
    assert(theron_v1_system_irq1_dispatch(&source,&host,&cpu,&bus)==THERON_SYSTEM_IRQ1_GAME_STATUS);
    assert(cpu.core.pc==(uint16_t)(entry+3u) && cpu.core.sp==0xf7 && m.cycles==30);
    assert(m.mem[0x21fc]==0xe8 && m.mem[0x21fb]==0xb8);
    assert(m.mem[0x21fa]==0x12 && m.mem[0x21f9]==0x56 && m.mem[0x21f8]==0x34);
    assert(host.accepted==&video);
    puts("PASS: authenticated System Card/game IRQ dispatch");
}
