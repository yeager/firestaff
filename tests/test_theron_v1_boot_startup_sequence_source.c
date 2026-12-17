#include "theron_v1_track02.h"
#include "theron_v1_boot.h"
#include "theron_v1_cold_cd_ram.h"
#include "theron_v1_boot_cold_host.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
    static const struct { const char *env,*md5; bool jp; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(cases[i].env);
        if (!path) continue;
        Theron_V1_BootStartupLaunch launch={0};
        assert(theron_v1_boot_startup_launch_alloc(".",path,cases[i].md5,NULL,&launch));
        Theron_V1_BootProfile *p=launch.profile;
        const TheronV1StartupSequenceSource *source=theron_v1_boot_startup_sequence_source(p);
        assert(source && source->ready && source->far.jp==cases[i].jp);
        assert(!strcmp(p->startup_sequence_md5,cases[i].md5));
        const TheronV1SceneColdBootstrap *bootstrap=theron_v1_boot_cold_bootstrap(p);
        assert(bootstrap && bootstrap->ready && !strcmp(bootstrap->track02_md5,cases[i].md5));
        TheronV1ColdCdRam *ram=malloc(sizeof *ram);
        assert(ram && theron_v1_cold_cd_ram_begin(ram,cases[i].md5));
        assert(theron_v1_cold_cd_ram_apply_bootstrap(ram,bootstrap));
        for (unsigned j=0;j<THERON_SCENE_COLD_BOOTSTRAP_BYTES;++j) {
            uint8_t value=0;
            assert(theron_v1_cold_cd_ram_read(ram,0x80,(uint16_t)j,&value));
            assert(value==bootstrap->bytes[j]);
        }
        free(ram);
        uint8_t *cd=malloc(THERON_COLD_BUS_CD_BYTES);
        uint8_t *main_ram=calloc(1,THERON_COLD_BUS_MAIN_BYTES);
        uint8_t backup[THERON_COLD_BUS_BACKUP_BYTES]={0};
        assert(cd && main_ram);
        memset(cd,0xa5,THERON_COLD_BUS_CD_BYTES);
        TheronV1SceneColdBusStorage storage={main_ram,THERON_COLD_BUS_MAIN_BYTES,
            cd,THERON_COLD_BUS_CD_BYTES,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
        uint8_t mpr[8]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
        TheronV1ColdCpu cpu={.pc=0x40fa,.p=4,.sp=0xff};
        TheronV1SceneColdHost host={0};
        mpr[2]=0x81;
        assert(!theron_v1_boot_cold_host_after_bootstrap(p,&host,&storage,mpr,false,&cpu));
        assert(!host.bound && cd[24u*8192u]==0xa5);
        mpr[2]=0x80;
        assert(theron_v1_boot_cold_host_after_bootstrap(p,&host,&storage,mpr,false,&cpu));
        assert(!memcmp(cd+24u*8192u,bootstrap->bytes,sizeof bootstrap->bytes));
        assert(cd[24u*8192u+sizeof bootstrap->bytes]==0xa5);
        assert(theron_v1_scene_cold_host_step(&host)==THERON_COLD_HOST_STEP);
        free(cd); free(main_ram);
        p->graphics_md5[0]^=1;
        assert(!theron_v1_boot_startup_sequence_source(p));
        assert(!theron_v1_boot_cold_bootstrap(p));
        assert(!theron_v1_boot_cold_host_after_bootstrap(p,&host,&storage,mpr,false,&cpu));
        p->graphics_md5[0]^=1;
        assert(theron_v1_boot_startup_sequence_source(p)==source);
        theron_v1_boot_startup_launch_cleanup(&launch);
        ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authenticated boot startup source retention");
    return 0;
}
