#include "theron_v1_startup_after_bat.h"
#include "theron_v1_native_save_manager.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned io_writes;
static bool io_write(void *p,uint32_t a,uint8_t v)
{ (void)p;(void)a;(void)v; ++io_writes; return true; }
static bool io_read(void *p,uint32_t a,uint8_t *v)
{ (void)p;(void)a; *v=0; return true; }
static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,len,f)==(size_t)len); fclose(f);
    TheronV1StartupAfterBatSource source;
    assert(theron_v1_startup_after_bat_read(raw,(size_t)len,md5,&source));
    static uint8_t ram[8192],cd[32*8192],backup[2048];
    memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(raw,(size_t)len,md5,base,cd,8192));
    assert(scene_media_copy_user(raw,(size_t)len,md5,base+5u*8192u,cd+5u*8192u,8192));
    free(raw);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .read_other=io_read,.write_other=io_write};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    uint16_t target=jp?0xdc60:0xde12;
    for (unsigned main_call=0;main_call<2;main_call++) {
        ram[0x1fb]=jp?0x21:0x27; ram[0x1fc]=0x46; ram[0x1fd]=0x69; ram[0x1fe]=main_call?0x88:0x49; ram[0x1ff]=0x40;
        ram[0xf3]=0xff;
        if (main_call) {
            /* $4084 has an inline descriptor; it is not the scene initializer
             * at $407A. Corrupting the original call must reject the frame. */
            TheronV1ColdCpu probe={.pc=target+3,.sp=0xfa,.p=0};
            unsigned n=0;
            cd[0x84]^=1u;
            assert(!theron_v1_startup_game_target_step(&source,&bus,&probe,&n));
            cd[0x84]^=1u;
        }
        /* Simulate the already-tested tile helper's RTS. */
        TheronV1ColdCpu c={.pc=target+3,.sp=0xfa,.p=0};
        unsigned cycles=0;
        for(unsigned i=0;i<80 && c.pc!=target+15;i++) {
            /* VBlank IRQ updates the counter between the two reads. */
            if(c.pc==0xe3c1) ++ram[0x241];
            /* Exercise the IRQ-enabled nested VBlank service path as well. */
            if(c.pc==target+12) ram[0xf3]=0;
            assert(theron_v1_startup_game_target_step(&source,&bus,&c,&cycles));
            assert(cycles);
        }
        assert(c.pc==target+15 && c.sp==0xfa && !(c.p&4));
        assert((ram[0xf3]&0xc0)==0 && io_writes);
        assert(theron_v1_native_save_manager_owns(&bus,c.pc));
        assert(theron_v1_native_save_manager_step(&bus,&c,&cycles)==THERON_SAVE_MANAGER_STEP);
        assert(c.pc==target+18 && cycles==5);
        c.pc=target+6; c.sp=0xfa; ram[0x1fb]^=1;
        assert(!theron_v1_startup_game_target_step(&source,&bus,&c,&cycles));
    }
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp || !us) return 77;
    check(jp,THERON_TRACK02_MD5_JP_BIN,true);
    check(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS JP/US game prologue to serializer"); return 0;
}
