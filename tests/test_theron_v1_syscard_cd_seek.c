#include "theron_v1_syscard_cd_seek.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned reads, writes;
    uint8_t cdb[8];
    unsigned count, seen;
    TheronV1ColdCpu *cpu;
    uint8_t mask;
    bool sense;
    unsigned data_reads;
} SeekPorts;
static bool port_read(void *ctx,uint32_t port,uint8_t *v)
{
    SeekPorts *d=ctx;
    if (port==0x1ff800u) {
        /* Supply the CD bus phase appropriate to the source instruction.
         * The command bytes themselves still come from the game. */
        uint16_t pc=d->cpu->pc;
        if (pc==0xe90d) *v=0;
        else if (pc==0xe948) *v=0x40;
        else if (pc==0xe95e) *v=d->count>=7 ? 0xd8 : 0xd0;
        else if (pc==0xea29) *v=0;
        else if (pc==0xe9a7) *v=d->sense ? 0xc8 : 0x40;
        else if (pc==0xea3b) *v=d->data_reads<10 ? 0xc8 : 0xd8;
        else if (pc==0xe9df || pc==0xeb5e || pc==0xea67) *v=0xd8;
        else if (pc==0xe9fb) *v=0xf8;
        else if (pc==0xea15 || pc==0xea1d || pc==0xe9f3) *v=0;
        else return false;
        ++d->reads; return true;
    }
    if (port==0x1ff802u) { *v=d->mask; return true; }
    if (port==0x1ff801u || port==0x1ff804u) {
        if (port==0x1ff801u && d->cpu->pc==0xea4d) ++d->data_reads;
        *v=0; return true;
    }
    return false;
}
static bool port_write(void *ctx,uint32_t port,uint8_t v)
{
    SeekPorts *d=ctx; ++d->writes;
    if (port==0x1ff801u) {
        /* The first byte is the bus selection value, then the six CDB bytes. */
        if (d->count>=sizeof d->cdb) return false;
        d->cdb[d->count++]=v;
    }
    if (port==0x1ff802u) d->mask=v;
    return port==0x1ff800u || port==0x1ff801u || port==0x1ff802u || port==0x1ff804u;
}
static void run(const char *path,const char *md5,size_t base)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && ram && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    for (size_t i=0;i<8192;i++) {
        size_t u=base+0x4000u+i, off=(u/2048u)*2352u+16u+u%2048u;
        assert(off<(size_t)len); cd[(0x80u-0x68u)*8192u+i]=raw[off];
    }
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Source-derived frame from $402C and the $4319 trampoline. */
    ram[0x1fa]=0x2e; ram[0x1fb]=0x40; ram[0x1fc]=0x2a; ram[0x1fd]=0x43;
    ram[0x1fe]=0x60; ram[0x1ff]=0xac;
    ram[0xfc]=0x56; ram[0xfd]=0x34; ram[0xfe]=0x12; ram[0xff]=0x9a;
    TheronV1ColdCpu c={0xe00c,0x71,0x82,0x93,0x41,0xf9};
    unsigned cycles=0;
    ram[0x1fa]^=1;
    assert(theron_v1_syscard_cd_seek_step(&bus,&c,&cycles)==THERON_CD_SEEK_INVALID);
    assert(c.pc==0xe00c && c.sp==0xf9);
    ram[0x1fa]^=1;
    TheronV1CdSeekResult r=THERON_CD_SEEK_STEP;
    unsigned steps=0;
    while (r==THERON_CD_SEEK_STEP && steps<300) {
        r=theron_v1_syscard_cd_seek_step(&bus,&c,&cycles);
        assert(cycles); ++steps;
    }
    assert(r==THERON_CD_SEEK_HANDOFF && c.pc==0xe900 && c.sp==0xf7);
    assert(ram[0x1f8]==0xea && ram[0x1f9]==0xed);
    assert(ram[0x24c]==8 && ram[0x24d]==0x56 && ram[0x24e]==0x34 &&
        ram[0x24f]==0x12 && ram[0x250]==1 && ram[0x251]==0);
    assert(ram[0x260+4]==0x56 && ram[0x260+5]==0x34 &&
        ram[0x260+6]==0x12 && ram[0x260+7]==0x9a);
    /* Transport keeps the same real $EDEA frame and forwards the actual
     * source-built CDB to the mapped controller. The device supplies only
     * register responses, never game bytes. */
    SeekPorts device={.cpu=&c};
    storage.read_other=port_read; storage.write_other=port_write; storage.other_context=&device;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    unsigned phase=1;
    while (!(c.pc==0xe985 && device.count==7) && steps<1000000) {
        r=theron_v1_syscard_cd_seek_transport_step(&bus,&c,&phase,&cycles);
        assert(r==THERON_CD_SEEK_STEP && cycles && cycles<=8);
        ++steps;
    }
    assert(c.pc==0xe985 && phase==2 && c.sp==0xf7);
    assert(device.count==7 && device.cdb[0]==0x81 &&
        !memcmp(device.cdb+1,ram+0x24c,6));
    ram[0x1f8]^=1;
    TheronV1ColdCpu saved=c;
    assert(theron_v1_syscard_cd_seek_transport_step(&bus,&c,&phase,&cycles)==THERON_CD_SEEK_INVALID);
    assert(!memcmp(&c,&saved,sizeof c));
    ram[0x1f8]^=1;
    r=THERON_CD_SEEK_STEP;
    for (unsigned i=0;i<2048 && r==THERON_CD_SEEK_STEP;i++)
        r=theron_v1_syscard_cd_seek_transport_step(&bus,&c,&phase,&cycles);
    assert(r==THERON_CD_SEEK_HANDOFF && c.pc==0x402f && c.sp==0xfb &&
        phase==0 && cycles==7);
    /* A status-phase return of $C8 calls $EB5E before the status check. */
    c=(TheronV1ColdCpu){.pc=0xedeb,.a=0xc8,.sp=0xf9}; phase=6;
    r=THERON_CD_SEEK_STEP;
    for (unsigned i=0;i<2048 && r==THERON_CD_SEEK_STEP;i++)
        r=theron_v1_syscard_cd_seek_transport_step(&bus,&c,&phase,&cycles);
    assert(r==THERON_CD_SEEK_HANDOFF && c.pc==0x402f && c.sp==0xfb && phase==0);
    /* A failed status runs the real reset and classifier, then restores
     * registers before retrying the original command. */
    ram[0x29b]=1; c=(TheronV1ColdCpu){.pc=0xedeb,.a=0,.sp=0xf9}; phase=6;
    r=THERON_CD_SEEK_STEP;
    for (unsigned i=0;i<5000 && c.pc!=0xedd1 && r==THERON_CD_SEEK_STEP;i++)
        r=theron_v1_syscard_cd_seek_transport_step(&bus,&c,&phase,&cycles);
    assert(r==THERON_CD_SEEK_STEP && c.pc==0xedd1 && c.sp==0xf9 &&
        phase==12 && ram[0x29b]==0);
    /* The classifier's REQUEST SENSE performs a nested live command and
     * transfers the ten returned bytes before yielding to $E221. */
    device=(SeekPorts){.cpu=&c,.sense=true};
    c=(TheronV1ColdCpu){.pc=0xe20b,.a=2,.sp=0xf7}; phase=10;
    ram[0x1f8]=0xfb; ram[0x1f9]=0xed;
    r=THERON_CD_SEEK_STEP;
    for (unsigned i=0;i<10000 && c.pc!=0xe221 && r==THERON_CD_SEEK_STEP;i++)
        r=theron_v1_syscard_cd_seek_transport_step(&bus,&c,&phase,&cycles);
    assert(r==THERON_CD_SEEK_STEP && c.pc==0xe221 && c.sp==0xf7 &&
        phase==18 && device.count==7 && device.cdb[1]==3 &&
        device.cdb[5]==10 && device.data_reads==10);
    for (unsigned value=0;value<256;value++) {
        static const uint8_t hard[]={0x0b,0x0d,0x1c,0x1d,0x20,0x21,0x22,0x25,0x2a,0x2c};
        bool carry=false;
        for (unsigned i=0;i<sizeof hard;i++) if (value==hard[i]) carry=true;
        ram[0x27c]=(uint8_t)value; ram[0x247]=0x55;
        ram[0x1f8]=0xfb; ram[0x1f9]=0xed;
        c=(TheronV1ColdCpu){.pc=0xe221,.sp=0xf7}; phase=18;
        r=THERON_CD_SEEK_STEP;
        for (unsigned i=0;i<64 && c.pc!=0xedfc && r==THERON_CD_SEEK_STEP;i++)
            r=theron_v1_syscard_cd_seek_transport_step(&bus,&c,&phase,&cycles);
        assert(r==THERON_CD_SEEK_STEP && c.pc==0xedfc && c.sp==0xf9 &&
            !!(c.p&1u)==carry && ram[0x247]==(value==4 ? 4 : 0x55));
    }
    free(raw); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,0x25f800u);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,0x260000u);
    puts("PASS: authentic CD_SEEK prefix and command handoff"); return 0;
}
