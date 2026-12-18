#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_vce_palette_ports.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    TheronV1VcePalettePorts vce;
    uint8_t port[34], value[34];
    unsigned count;
} VceCapture;

static bool write_vce(void *ctx,uint32_t physical,uint8_t value)
{
    VceCapture *c=ctx;
    if (physical<0x1fe402u || physical>0x1fe405u || c->count>=34) return false;
    uint8_t port=(uint8_t)(physical&7u);
    c->port[c->count]=port; c->value[c->count++]=value;
    return theron_v1_vce_palette_write(&c->vce,port,value);
}

static void exercise(const uint8_t *raw,size_t size,unsigned sector,uint8_t selection)
{
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned base=(0x82u-0x68u)*8192u;
    /* The original stage-two bytes include the self-modifying TIA. */
    for (unsigned a=0x4800;a<=0x5e29;a++) {
        size_t off=(size_t)(sector+(a-0x4800u)/2048u)*2352u+16u+(a&2047u);
        assert(off<size); cd[base+(a&8191u)]=raw[off];
    }
    VceCapture capture={0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,write_vce,&capture};
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Explicit test inputs vary the live selector and source pointer.
     * The transferred 32 bytes remain the original stage-two data. */
    cd[base+(0x5e29u&8191u)]=selection;
    ram[0x5c]=0x00; ram[0x5d]=0x50;
    ram[0x1e1]=0x67; ram[0x1e2]=0x5d;
    ram[0x1e4]=0x83; ram[0x1e5]=0x49;
    TheronV1ColdCpu cpu={.pc=0x5df5,.sp=0xe0,.a=0x42,.x=0x6a,.p=0x01};
    unsigned cycles=0;
    for (unsigned n=0;cpu.pc!=0x5e09u && n<24;n++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x5e09u && cpu.x==0x6a && capture.count==1);
    uint8_t flags=cpu.p;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x5e0au && cpu.a==0 && cpu.x==0x6a && cpu.p==flags && cycles==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x5e0bu && cpu.a==((selection>>4)&1u) && cpu.x==0x6a);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(capture.count==2 && capture.port[0]==2 && capture.port[1]==3);
    unsigned address=(unsigned)(selection&31u)<<4;
    assert(capture.value[0]==(uint8_t)address && capture.value[1]==(address>>8));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x5e15u && capture.count==34 && cycles==209);
    for (unsigned i=0;i<32;i++) {
        assert(capture.port[i+2]==4+(i&1u));
        assert(capture.value[i+2]==cd[base+(0x5000u&8191u)+i]);
    }
    for (unsigned i=0;i<16;i++) {
        unsigned p=base+(0x5000u&8191u)+2*i;
        assert(capture.vce.colors[address+i]==
            (uint16_t)(cd[p]|((cd[p+1]&1u)<<8u)));
    }
    assert(capture.vce.address==((address+16u)&0x1ffu));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x5d68u && cpu.sp==0xe2 && cpu.x==0x6a);
    free(cd);
}
static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    const uint8_t selections[]={0,1,15,16,29,31};
    for (unsigned i=0;i<sizeof selections;i++) exercise(raw,(size_t)len,sector,selections[i]);
    free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN,0x4d0);
    if (us) check(us,THERON_TRACK02_MD5_US_BIN,0x4d1);
    puts("PASS: sprite palette CLA, live VCE address and transfer");
    return 0;
}
