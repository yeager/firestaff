#include "theron_v1_cold_stage2_entry.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static bool run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    uint8_t *track=NULL,*main=NULL,*cd=NULL;
    uint8_t backup[2048]={0};
    bool ok=false;
    CHECK(f && !fseek(f,0,SEEK_END));
    long len=ftell(f);
    CHECK(len>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)len); main=calloc(1,8192); cd=calloc(1,262144);
    CHECK(track && main && cd && fread(track,1,(size_t)len,f)==(size_t)len);
    TheronV1SceneColdBootstrap bootstrap;
    CHECK(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,md5,&bootstrap));
    memcpy(cd+24u*8192u,bootstrap.bytes,sizeof bootstrap.bytes);
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    for (unsigned scenario=0;scenario<2;scenario++) {
        memset(main,0,8192);
        TheronV1SceneColdMappedBus bus;
        CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        main[0x1ff]=0x40; main[0x1fe]=0x4f;
        TheronV1ColdCpu cpu={0x40e3,0x12,3,0,3,0xfd};
        unsigned cycles=0;
        for (unsigned i=0;i<32 && cpu.pc!=0xe04e;i++)
            CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP);
        CHECK(cpu.pc==0xe04e && cpu.sp==0xf9 && cpu.a==0 &&
            main[0xf8]==0xac && main[0xf9]==0x41 &&
            main[0xfa]==(jp ? 0x5e : 0x19) && main[0xfb]==(jp ? 0x50 : 0x53) &&
            main[0xfc]==0x99 && main[0xfd]==1 && !main[0xfe] && !main[0xff]);
        CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_BOUNDARY);
        /* Test-owned service result. No save service is executed. */
        TheronV1ColdCpu returned=cpu;
        returned.pc=0x4166; returned.sp+=2; returned.a=(uint8_t)scenario;
        TheronV1ColdCpu wrong=returned; ++wrong.sp;
        CHECK(!theron_v1_cold_stage2_entry_resume(&bus,&cpu,&wrong) && cpu.pc==0xe04e);
        CHECK(theron_v1_cold_stage2_entry_resume(&bus,&cpu,&returned));
        for (unsigned i=0;i<16 && cpu.pc!=0x4050 && cpu.pc!=0x4172;i++)
            CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP);
        if (!scenario) CHECK(cpu.pc==0x4050 && cpu.sp==0xff && !(cpu.p&1));
        else {
            CHECK(cpu.pc==0x4172 && cpu.sp==0xfb && main[0xf8]==0xac && main[0xf9]==0x41);
            CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP &&
                cpu.pc==0xe054 && cpu.sp==0xf9);
            CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_BOUNDARY);
            TheronV1ColdCpu deleted=cpu;
            deleted.pc=0x4175; deleted.sp+=2; deleted.a=1;
            CHECK(theron_v1_cold_stage2_entry_resume(&bus,&cpu,&deleted));
            CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP &&
                cpu.pc==0x4176 && (cpu.p&1));
            CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP &&
                cpu.pc==0x40e6 && cpu.sp==0xfd);
        }
    }
    ok=true;
done:
    if (f) fclose(f);
    free(track); free(main); free(cd); return ok;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        if (!run(paths[i],ids[i],i<2)) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: authentic cold startup argument and caller continuation");
    return 0;
}
