#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_syscard_bm_write.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t main_ram[8192],cd[THERON_COLD_BUS_CD_BYTES],bram[2048],before[2048];
static bool rd_io(void *p,uint32_t a,uint8_t *v) { (void)p; (void)a; *v=0; return true; }
static bool wr_io(void *p,uint32_t a,uint8_t v) { (void)p; (void)a; (void)v; return true; }
static uint32_t fnv(const uint8_t *p,size_t n) {
    uint32_t h=2166136261u; while(n--) h=(h^*p++)*16777619u; return h;
}
static void load(const char *path,uint8_t *p,size_t n) {
    FILE *f=fopen(path,"rb"); assert(f && fread(p,1,n,f)==n && fgetc(f)==EOF); fclose(f);
}
static void exercise(const char *page,const char *save,bool jp) {
    load(page,cd+5u*8192u,8192);
    assert(fnv(cd+5u*8192u,8192)==(jp ? 0xe90b6a21u : 0xdaf6d922u));
    load(save,before,2048);
    assert(!memcmp(before,"HUBM",4) && before[16]==0xa9 && before[17]==1);
    TheronV1SceneColdBusStorage storage={.main_ram=main_ram,.main_size=sizeof main_ram,
      .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram,
      .read_other=rd_io,.write_other=wr_io};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Only the runtime inputs are constructed. Code and payload are authentic. */
    memcpy(main_ram+0x67c,before+32,0x86);
    for(unsigned ordinal=1;ordinal<=3;ordinal++) {
        unsigned offset=(ordinal-1)*0x88;
        cd[jp ? 0x2b5 : 0x2b8]=ordinal;
        uint8_t args[]={jp ? 0x4d : 0xff,jp ? 0xdc : 0xdd,0x7c,0x26,0x86,0,offset,offset>>8};
        memcpy(main_ram+0xf8,args,8);
        for(unsigned write=0;write<2;write++) {
            TheronV1ColdCpu cpu={.pc=write?0xe051:0xe04e,.sp=0xfb};
            main_ram[0x1fc]=jp ? (write?0x48:0xb9) : (write?0xfa:0x6b); main_ram[0x1fd]=jp ? (write ? 0xdd : 0xdc) : 0xde;
            memcpy(bram,before,sizeof bram);
            TheronV1BmPrefix prefix={0};
            assert(theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
            main_ram[0x1fc]^=1; prefix=(TheronV1BmPrefix){0};
            assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
            main_ram[0x1fc]^=1;
            unsigned code=5u*8192u+(jp ? (write?0x1d21u:0x1c92u) : (write?0x1ed3u:0x1e44u));
            cd[code]^=1;
            assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
            cd[code]^=1;
            assert(theron_v1_scene_cold_bus_set_mpr(&bus,2,0xff));
            assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
            assert(theron_v1_scene_cold_bus_set_mpr(&bus,2,0x68));
            main_ram[0xfe]^=1;
            assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&cpu,false,THERON_CPU_CLOCK_HIGH));
            main_ram[0xfe]^=1;
            assert(!memcmp(bram,before,sizeof bram));
        }
        /* Write the authentic body into each slot. All bytes outside the
         * selected body, except the record checksum, must be preserved. */
        memcpy(bram,before,sizeof bram);
        TheronV1BmWriteHandoff h={0};
        assert(theron_v1_syscard_bm_write_begin(0xe051,&bus,&h)==THERON_V1_BM_WRITE_WAIT);
        assert(!memcmp(bram+32+offset,main_ram+0x67c,0x86));
        for(unsigned i=0;i<2048;i++) {
            if((i>=18 && i<20) || (i>=32+offset && i<32+offset+0x86)) continue;
            assert(bram[i]==before[i]);
        }
    }
}
int main(void) {
    const char *page=getenv("FIRESTAFF_THERON_SAVE_MANAGER_PAGE");
    const char *jp=getenv("FIRESTAFF_THERON_SAVE_MANAGER_JP_PAGE");
    const char *save=getenv("FIRESTAFF_THERON_BRAM_US");
    if(!page || !save) return 77;
    exercise(page,save,false);
    if(jp) exercise(jp,save,true);
    puts("DMS-SG.001 selected-body read/write source guards and padding passed");
    return 0;
}
