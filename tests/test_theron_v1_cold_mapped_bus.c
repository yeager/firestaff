#include "theron_v1_cold_mapped_bus.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned reads,peeks,writes,cycles,samples; } Other;
static uint8_t rd(void *ctx,uint8_t bank,uint16_t offset) {
    Other *o=ctx; assert(bank==0xf8 && offset<8192); ++o->reads; return o->bytes[offset];
}
static uint8_t pk(void *ctx,uint8_t bank,uint16_t offset) {
    Other *o=ctx; assert(bank==0xf8 && offset<8192); ++o->peeks; return o->bytes[offset];
}
static void wr(void *ctx,uint8_t bank,uint16_t offset,uint8_t v) {
    Other *o=ctx; assert(bank==0xf8 && offset<8192); ++o->writes; o->bytes[offset]=v;
}
static void adv(void *ctx,unsigned n) { ((Other *)ctx)->cycles+=n; }
static TheronV1CpuIrqSample irq(void *ctx,uint8_t p) {
    ++((Other *)ctx)->samples; return (TheronV1CpuIrqSample){p,2,0x200};
}
static void check(const char *path,const char *md5) {
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0); rewind(f);
    uint8_t *track=malloc((size_t)n);
    TheronV1ColdCdRam *ram=malloc(sizeof *ram);
    TheronV1SceneColdBank87 *receipt=malloc(sizeof *receipt);
    assert(track && ram && receipt && fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
    assert(theron_v1_cold_cd_ram_begin(ram,md5));
    Other o={0}; TheronV1HostPhysicalBus other={&o,rd,pk,wr,adv,irq}, physical;
    TheronV1ColdMappedBus cold;
    assert(!theron_v1_cold_mapped_bus_bind(&cold,ram,NULL,&physical));
    assert(theron_v1_cold_mapped_bus_bind(&cold,ram,&other,&physical));
    uint8_t mpr[8]={0x87,0x87,0xf8};
    TheronV1HostMappedBus mapped; TheronV1HostCpuIrqBus cpu;
    assert(theron_v1_host_mapped_bus_bind(&mapped,mpr,&physical,&cpu));
    (void)cpu.peek(cpu.context,0); assert(cold.fault); cold.fault=false;
    cpu.write(cpu.context,0,1); assert(cold.fault); cold.fault=false;
    {
        TheronV1SceneColdBootstrap bootstrap;
        assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)n,md5,&bootstrap));
        assert(theron_v1_cold_cd_ram_apply_bootstrap(ram,&bootstrap));
        mpr[0]=0x80;
        assert(cpu.peek(cpu.context,6143)==bootstrap.bytes[6143] && !cold.fault);
        (void)cpu.read(cpu.context,6144); assert(cold.fault); cold.fault=false;
        cpu.write(cpu.context,6143,0x55);
        assert(cpu.read(cpu.context,6143)==0x55 && !cold.fault);
        mpr[0]=0x87;
    }
    assert(theron_v1_scene_cold_bank87_read(track,(size_t)n,md5,receipt));
    assert(theron_v1_cold_cd_ram_apply_87(ram,receipt));
    for (unsigned i=0;i<8192;++i) {
        assert(cpu.peek(cpu.context,(uint16_t)i)==receipt->bytes[i]);
        assert(cpu.read(cpu.context,(uint16_t)i)==receipt->bytes[i]);
    }
    assert(!cold.fault);
    cpu.write(cpu.context,0x2123,0x5a);
    assert(cpu.read(cpu.context,0x123)==0x5a);
    mpr[1]=0xf8; cpu.write(cpu.context,0x2123,0x37);
    assert(cpu.peek(cpu.context,0x4123)==0x37 && o.writes==1 && o.peeks==1);
    assert(cpu.read(cpu.context,0x123)==0x5a && !cold.fault);
    cpu.advance(cpu.context,8);
    assert(cpu.last_cycle(cpu.context,0x24).pending==0x200 && o.cycles==8 && o.samples==1);
    free(receipt); free(ram); free(track);
}
int main(void) {
    const char *names[]={"FIRESTAFF_THERON_TRACK02_JP_RAW","FIRESTAFF_THERON_TRACK02_JP_ISO",
        "FIRESTAFF_THERON_TRACK02_US_RAW","FIRESTAFF_THERON_TRACK02_US_ISO"};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if (getenv(names[i])) { check(getenv(names[i]),ids[i]); ++count; }
    if (!count) return 77;
    puts("PASS: authentic cold RAM through live mapped CPU bus");
    return 0;
}
