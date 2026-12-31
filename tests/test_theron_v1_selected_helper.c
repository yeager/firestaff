#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t value)
{
    ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)value;
    ram[0x100u|(uint8_t)(sp+off+2u)]=(uint8_t)(value>>8);
}
int main(void)
{
    const char *path=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!path) return 77;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0};
    assert(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,THERON_TRACK02_MD5_US_BIN));
    /* Bank $80's code is taken from the authenticated US Track 02. */
    for (unsigned i=0;i<8192;i++) {
        size_t user=0x264000u+i, physical=user/2048u*2352u+16u+user%2048u;
        assert(physical<(size_t)len); cd[0x30000u+i]=raw[physical];
    }
    const uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    uint8_t sp=0xd0;
    frame(ram,sp,0,0x5a39); frame(ram,sp,2,0x5a2a);
    frame(ram,sp,4,0x59f7); frame(ram,sp,6,0x5710);
    frame(ram,sp,12,0x4315); frame(ram,sp,14,0x42bc);
    frame(ram,sp,16,0x429c); frame(ram,sp,18,0x4d60);
    const uint8_t zps[]={0x0c,0x0d,0x1a,0x1b,0x18,0x19};
    const uint8_t vals[]={0x33,0x44,0x00,0x23,0x55,0x66};
    for(unsigned i=0;i<6;i++) ram[zps[i]]=vals[i];
    TheronV1ColdCpu c={.pc=0x5cbf,.sp=sp,.a=0,.p=0},before=c;
    unsigned n=0;
    cd[0x30000u+0x1cbfu]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); cd[0x30000u+0x1cbfu]^=1;
    ram[0x100u|(uint8_t)(sp+1u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x100u|(uint8_t)(sp+1u)]^=1;
    unsigned steps=0;
    while(c.pc!=0x5a3a && steps++<200) {
        if (c.pc==0x5ce4) {
            TheronV1ColdCpu saved=c;
            cd[0x30000u+0x1cf7u]^=1;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&saved,sizeof c));
            cd[0x30000u+0x1cf7u]^=1;
            uint8_t at=(uint8_t)(c.sp+7u);
            ram[0x100u|at]^=1;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&saved,sizeof c));
            ram[0x100u|at]^=1;
        }
        uint16_t pc=c.pc;
        int r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"rejected pc=%04x sp=%02x\n",pc,c.sp);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
    }
    assert(c.pc==0x5a3a && c.sp==(uint8_t)(sp+2));
    for(unsigned i=0;i<6;i++) assert(ram[zps[i]]==vals[i]);
    assert(c.a==c.x);
    printf("PASS: authenticated US selected helper, frame/code rejection and restoration (%u steps)\n",steps);
    /* JP $5CBF is CLC in the list service, not the US selected helper.
     * Load the authenticated JP bank and the live frame observed at frame 900. */
    const char *jp_path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    assert(jp_path);
    f=fopen(jp_path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    free(raw); raw=malloc((size_t)len);
    assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,THERON_TRACK02_MD5_JP_BIN));
    for(unsigned i=0;i<8192;i++) {
        size_t user=0x263800u+i, physical=user/2048u*2352u+16u+user%2048u;
        assert(physical<(size_t)len); cd[0x30000u+i]=raw[physical];
    }
    memset(ram,0,8192);
    sp=0xec;
    frame(ram,sp,0,0x5c56); frame(ram,sp,3,0x59e2);
    frame(ram,sp,5,0x578a); frame(ram,sp,11,0x4315);
    frame(ram,sp,13,0x42bc); frame(ram,sp,15,0x429c); frame(ram,sp,17,0x4d60);
    c=(TheronV1ColdCpu){.pc=0x5cbf,.sp=sp,.a=0x24,.x=2,.p=0x40};
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x5cc0 && c.sp==sp && !(c.p&1u) && n==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x5cc2 && c.a==0x2a && n==2);
    puts("PASS: authenticated JP overlapping list service");
    free(raw); free(ram); free(cd); return 0;
}
