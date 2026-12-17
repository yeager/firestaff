#include "theron_v1_cold_startup_boot.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static bool run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    uint8_t *track=NULL,*ram=NULL,*cd=NULL,backup[2048]={0};
    bool ok=false;
    CHECK(f && !fseek(f,0,SEEK_END));
    long len=ftell(f);
    CHECK(len>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)len); ram=calloc(1,8192); cd=calloc(1,262144);
    CHECK(track && ram && cd && fread(track,1,(size_t)len,f)==(size_t)len);
    TheronV1SceneColdBootstrap bootstrap;
    CHECK(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,md5,&bootstrap));
    memcpy(cd+24u*8192u,bootstrap.bytes,sizeof bootstrap.bytes);
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* All stores must overwrite live nonzero bytes. */
    const uint16_t addr[]={jp ? 0x4ec0 : 0x517b,0x475b,0x476c,0x476d,0x476a,0x476b,0x4757,jp ? 0x4ebe : 0x5179};
    const uint8_t val[]={0,0,0,0x30,jp ? 0xca : 0x85,jp ? 0x50 : 0x53,jp ? 0xf0 : 0,1};
    for (unsigned i=0;i<8;i++) cd[24u*8192u+addr[i]-0x4000u]=0x55;
    ram[0x1ff]=0x40; ram[0x1fe]=0x4f;
    TheronV1ColdCpu cpu={0x40fa,0x99,0x42,0x24,0,0xfd};
    unsigned cycles=0,total=0;
    for (unsigned i=0;i<16 && cpu.pc!=0x42d1;i++) {
        CHECK(theron_v1_cold_startup_boot_step(&bus,&cpu,&cycles)==THERON_COLD_HOST_STEP);
        total+=cycles;
    }
    CHECK(cpu.pc==0x42d1 && cpu.sp==0xfb && cpu.a==1 && cpu.x==0x42 && cpu.y==0x24);
    CHECK(ram[0x1fc]==0x20 && ram[0x1fd]==0x41);
    for (unsigned i=0;i<8;i++) CHECK(cd[24u*8192u+addr[i]-0x4000u]==val[i]);
    CHECK(total==8u*5u+6u*2u+7u);
    CHECK(theron_v1_cold_startup_boot_step(&bus,&cpu,&cycles)==THERON_COLD_HOST_BOUNDARY && !cycles);
    ram[0x1fd]^=1;
    CHECK(theron_v1_cold_startup_boot_step(&bus,&cpu,&cycles)==THERON_COLD_HOST_INVALID);
    cpu.pc=0x40fa; cd[24u*8192u+0xfa]^=1;
    CHECK(theron_v1_cold_startup_boot_step(&bus,&cpu,&cycles)==THERON_COLD_HOST_INVALID);
    ok=true;
done:
    if (f) fclose(f);
    free(track); free(ram); free(cd); return ok;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        if (!run(paths[i],ids[i],i<2)) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: authentic cold boot stores and call"); return 0;
}
