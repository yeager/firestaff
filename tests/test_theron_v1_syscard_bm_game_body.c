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
static void load_fixture(const char *path,uint8_t *p,size_t n) {
    FILE *f=fopen(path,"rb"); assert(f && fread(p,1,n,f)==n && fgetc(f)==EOF); fclose(f);
}
/* Run the source-translated System Card read instructions independently
 * of the fast write owner. The bytes are taken from the original save. */
#define theron_v1_syscard_bm_write_body_step test_write_body_step
#define theron_v1_syscard_bm_read_body_step test_read_body_step
#include "../src/theron/theron_v1_syscard_bm_write_body.c"
#undef theron_v1_syscard_bm_write_body_step
#undef theron_v1_syscard_bm_read_body_step

static void read_slot(const uint8_t expected[2048],unsigned offset)
{
    memcpy(bram,expected,2048);
    memset(main_ram,0,sizeof main_ram);
    TheronV1SceneColdBusStorage storage={.main_ram=main_ram,.main_size=sizeof main_ram,
      .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram,
      .read_other=rd_io,.write_other=wr_io};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    memcpy(main_ram+0x400,expected+20,12);
    memset(main_ram+0x500,0xa5,0x86);
    uint8_t args[]={0,0x24,0,0x25,0x86,0,(uint8_t)offset,(uint8_t)(offset>>8)};
    memcpy(main_ram+0xf8,args,sizeof args);
    memcpy(main_ram+0x2b5,mpr,8);
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&bus,0x1807,0x80));
    assert(theron_v1_scene_cold_bus_set_backup(&bus,true));
    TheronV1ColdCpu cpu={.pc=0xf8e6,.sp=0xff,.p=4};
    for(unsigned i=0;cpu.pc!=0xfc7f && i<2000000u;i++) {
        unsigned n=0; assert(execute(&bus,&cpu,&n) && n);
    }
    assert(cpu.pc==0xfc7f && cpu.a==0 && cpu.sp==0xff);
    assert(!memcmp(main_ram+0x500,expected+32+offset,0x86));
    assert(!memcmp(bram,expected,2048));
}

static void roundtrip_slots(const char *save)
{
    uint8_t original[2048],expected[2048];
    load_fixture(save,original,sizeof original);
    assert(original[16]==0xa9 && original[17]==1);
    for(unsigned slot=0;slot<3;slot++) {
        unsigned offset=slot*0x88u, donor=((slot+1u)%3u)*0x88u;
        read_slot(original,offset);
        memcpy(bram,original,sizeof bram);
        memset(main_ram,0,sizeof main_ram);
        TheronV1SceneColdBusStorage storage={.main_ram=main_ram,.main_size=sizeof main_ram,
          .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram,
          .read_other=rd_io,.write_other=wr_io};
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        memcpy(main_ram+0x400,original+20,12);
        memcpy(main_ram+0x500,original+32+donor,0x86);
        uint8_t args[]={0,0x24,0,0x25,0x86,0,(uint8_t)offset,(uint8_t)(offset>>8)};
        memcpy(main_ram+0xf8,args,sizeof args);
        TheronV1BmWriteHandoff h={0};
        assert(theron_v1_syscard_bm_write_begin(0xe051,&bus,&h)==THERON_V1_BM_WRITE_WAIT);
        assert(!h.return_a && !bus.backup_enabled);
        memcpy(expected,original,sizeof expected);
        memcpy(expected+32+offset,original+32+donor,0x86);
        unsigned sum=0; for(unsigned i=20;i<16+0x1a9u;i++) sum+=expected[i];
        sum=(0u-sum)&65535u; expected[18]=(uint8_t)sum; expected[19]=(uint8_t)(sum>>8);
        assert(!memcmp(bram,expected,sizeof bram));
        read_slot(expected,offset);
        for(unsigned other=0;other<3;other++)
            if(other!=slot) read_slot(expected,other*0x88u);
    }
}

static void exercise(const char *page,const char *save,bool jp) {
    load_fixture(page,cd+5u*8192u,8192);
    assert(fnv(cd+5u*8192u,8192)==(jp ? 0xe90b6a21u : 0xdaf6d922u));
    load_fixture(save,before,2048);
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
    roundtrip_slots(save);
    if(jp) exercise(jp,save,true);
    puts("DMS-SG.001 selected-body read/write source guards and padding passed");
    return 0;
}
