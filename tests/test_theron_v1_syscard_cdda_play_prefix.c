#include "theron_v1_syscard_cdda_play_prefix.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t status, control; unsigned select_writes, data_writes; uint8_t select_value; } CdIo;
static bool read_io(void *ctx,uint32_t addr,uint8_t *value)
{
    CdIo *io=ctx;
    if (addr==0x1ff800u) *value=io->status;
    else if (addr==0x1ff802u) *value=io->control;
    else return false;
    return true;
}
static bool write_io(void *ctx,uint32_t addr,uint8_t value)
{
    CdIo *io=ctx;
    if (addr==0x1ff801u && value==0x81u) ++io->data_writes;
    else if (addr==0x1ff802u) io->control=value;
    else if (addr==0x1ff800u) { ++io->select_writes; io->select_value=value; }
    else return false;
    return true;
}
static void run(const char *path,const char *md5,size_t base,uint16_t jsr,uint8_t status)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*main=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && main && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    for (size_t i=0;i<8192;i++) {
        size_t user=base+i,offset=(user/2048u)*2352u+16u+user%2048u;
        assert(offset<(size_t)len); cd[i]=raw[offset];
    }
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
    CdIo io={status,0xff,0,0,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,read_io,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    uint16_t frame=(uint16_t)(jsr+2u);
    main[0x1ff]=(uint8_t)(frame>>8); main[0x1fe]=(uint8_t)frame;
    const uint8_t regs[]={0x13,0x44,0x55,0x80,0x14,0,0,0x83};
    memcpy(main+0xf8,regs,8);
    TheronV1ColdCpu cpu={0xe012,0x83,0x03,0x02,0x41,0xfd};
    unsigned cycles=0,total=0;
    main[0xfb]=0xc0;
    assert(theron_v1_syscard_cdda_play_prefix_step(&bus,&cpu,&cycles)==THERON_CDDA_PLAY_PREFIX_INVALID);
    assert(cpu.pc==0xe012 && cpu.sp==0xfd);
    main[0xfb]=0x80; main[0x1fe]^=1;
    assert(theron_v1_syscard_cdda_play_prefix_step(&bus,&cpu,&cycles)==THERON_CDDA_PLAY_PREFIX_INVALID);
    main[0x1fe]^=1;
    bool saw_save=false,saw_clear=false,saw_copy=false;
    for (unsigned i=0;i<300;i++) {
        saw_save|=cpu.pc==0xf309; saw_clear|=cpu.pc==0xf0ee; saw_copy|=cpu.pc==0xf327;
        TheronV1CddaPlayPrefixResult r=theron_v1_syscard_cdda_play_prefix_step(&bus,&cpu,&cycles);
        assert(r!=THERON_CDDA_PLAY_PREFIX_INVALID && cycles>0);
        total+=cycles;
        if (r==THERON_CDDA_PLAY_PREFIX_HANDOFF) break;
        assert(i<299);
    }
    assert(saw_save && saw_clear && saw_copy);
    assert(cpu.pc==(status ? 0xe91b : 0xe947) && cpu.sp==0xfb && cpu.x==0 && cpu.y==2);
    assert(cpu.a==(status ? 0x60 : 0x81) && io.select_value==cpu.a);
    assert(main[0x1fc]==0x42 && main[0x1fd]==0xee);
    assert(main[0x1fe]==(uint8_t)frame && main[0x1ff]==(uint8_t)(frame>>8));
    assert(!memcmp(main+0x260,regs,8) && main[0xf9]==0 && main[0xfa]==0);
    const uint8_t cdb[]={0xd8,0,0x13,0,0,0,0,0,0,0x80};
    assert(!memcmp(main+0x24c,cdb,10));
    assert(total==(status ? 409u : 402u) && io.data_writes==1 && io.select_writes==1);
    assert(io.control==(status ? 0x9f : 0xff));
    free(raw); free(main); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) for (unsigned i=0;i<2;i++) run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x440bu,i ? 0x80 : 0);
    if (us) for (unsigned i=0;i<2;i++) run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x440fu,i ? 0x80 : 0);
    puts("PASS: authentic System Card CD_PLAY track prefix and timing"); return 0;
}
