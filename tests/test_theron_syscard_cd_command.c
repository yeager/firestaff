#include "theron_v1_syscard_cd_command.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
static uint8_t user(const uint8_t *raw,size_t offset)
{ return raw[(offset/2048u)*2352u+16u+offset%2048u]; }
static void check(const uint8_t *raw,size_t base,bool nested,unsigned index)
{
    memset(ram,0,sizeof ram);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* The game-owned $40DC record is FC,FE,FD,F8. */
    ram[0xfc]=user(raw,base+0xdc);
    ram[0xfe]=user(raw,base+0xdd);
    ram[0xfd]=user(raw,base+0xde);
    ram[0x2273u&0x1fffu]=(uint8_t)index;
    unsigned y=(index*3u)&255u, table=0x2274u+y-0x2000u;
    ram[table]=0x00; ram[table+1]=0x0e; ram[table+2]=0x9a;
    ram[0x24c]=8;
    ram[0x1f8]=0x15; ram[0x1f9]=0xec;
    ram[0x1fa]=nested ? 0xf7 : 0xcf; ram[0x1fb]=nested ? 0xeb : 0x40;
    ram[0x1fc]=nested ? 0xa6 : 0x6b; ram[0x1fd]=0x40;
    TheronV1ColdCpu c={.pc=0xf104,.sp=0xf7};
    TheronV1ColdCpu saved=c;
    ram[0x1f8]^=1;
    unsigned cycles=0;
    assert(theron_v1_syscard_cd_command_step(&bus,&c,&cycles)==THERON_CD_COMMAND_INVALID);
    assert(!memcmp(&c,&saved,sizeof c)); ram[0x1f8]^=1;
    uint32_t input=((uint32_t)ram[0xfc]<<16)|((uint32_t)ram[0xfd]<<8)|ram[0xfe];
    uint32_t expected=(input+0x0e9au)&0xffffffu;
    TheronV1CdCommandResult result=THERON_CD_COMMAND_STEP;
    for (unsigned i=0;i<64 && result==THERON_CD_COMMAND_STEP;i++) {
        result=theron_v1_syscard_cd_command_step(&bus,&c,&cycles);
        if (result==THERON_CD_COMMAND_STEP) assert(cycles>=2 && cycles<=8);
    }
    assert(result==THERON_CD_COMMAND_READY && c.pc==0xec1d && c.sp==0xf9 && !cycles);
    assert(ram[0x24c]==8 && ram[0x24d]==(expected>>16) &&
        ram[0x24e]==((expected>>8)&255u) && ram[0x24f]==(expected&255u));
    ram[0xff]=1; ram[0xf8]=nested ? 17 : 2;
    unsigned count=ram[0xf8];
    TheronV1CdReadPrefixResult prefix=THERON_CD_READ_PREFIX_STEP;
    for (unsigned i=0;i<32 && prefix==THERON_CD_READ_PREFIX_STEP;i++)
        prefix=theron_v1_syscard_cd_read_prefix_step(&bus,&c,&cycles);
    assert(prefix==THERON_CD_READ_PREFIX_HARDWARE && c.pc==0xe900 && !cycles);
    assert(ram[0x280]==count && ram[0xf8]==0 && ram[0xf9]==count*8u &&
        ram[0x250]==count && ram[0x1f8]==0x50 && ram[0x1f9]==0xec);

}
static void run(const char *path,const char *md5,size_t base)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END)); long n=ftell(f); assert(n>0); rewind(f);
    uint8_t *raw=malloc((size_t)n); assert(raw);
    assert(fread(raw,1,(size_t)n,f)==(size_t)n); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)n,md5));
    check(raw,base,false,0); check(raw,base,true,0); check(raw,base,true,86);
    free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    run(jp,THERON_TRACK02_MD5_JP_BIN,0x241800u);
    run(us,THERON_TRACK02_MD5_US_BIN,0x242000u);
    puts("authenticated CD command source projection passed"); return 0;
}
