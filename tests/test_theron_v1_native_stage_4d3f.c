#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path, bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len),*ram=calloc(1,8192);
    uint8_t *cd=calloc(1,262144),backup[2048]={0};
    assert(media && ram && cd && fread(media,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)len,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    /* Original Track 02 bytes for mapped CD bank $82. */
    assert(scene_media_copy_user(media,(size_t)len,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN,
        jp ? 0x267800u : 0x268000u,cd+26u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x82,0x68,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned bit=0;bit<2;bit++) {
        ram[0x1f1]=0xd4; ram[0x1f2]=0x3a;
        ram[0x1f8]=0x43; ram[0x1f9]=0x46;
        ram[0x1fa]=0x1d; ram[0x1fb]=0x40;
        ram[0x0e]=bit ? 0x81 : 1;
        ram[0x5a]=3;
        cd[26u*8192u+0xe0f]=0xff;
        TheronV1ColdCpu cpu={.pc=0x4d3f,.sp=0xf0,.p=0};
        unsigned cycles=0;
        ram[0x1f8]^=1;
        assert(!theron_v1_native_stage_4cfe_step(&bus,&cpu,&cycles));
        ram[0x1f8]^=1;
        cd[26u*8192u+0xd3f]^=1;
        assert(!theron_v1_native_stage_4cfe_step(&bus,&cpu,&cycles));
        cd[26u*8192u+0xd3f]^=1;
        bool branch=false;
        for (unsigned i=0;i<100 && cpu.pc!=0x3ad5;i++) {
            uint16_t pc=cpu.pc;
            assert(theron_v1_native_stage_4cfe_step(&bus,&cpu,&cycles));
            if (pc==0x4d49) {
                branch=true;
                assert(cpu.pc==(bit ? 0x4d4c : 0x4d4e));
                assert(cycles==(bit ? 6u : 8u));
            }
        }
        assert(branch && cpu.pc==0x3ad5 && cpu.sp==0xf2);
        assert(ram[0x10]==(bit ? 0x81 : 1) && ram[0x5a]==0);
        assert(cd[26u*8192u+0xe0f]==(bit ? 0x7d : 0xfd));
    }
    free(media); free(ram); free(cd);
    printf("%s $4D3F both BBR branches and corrupt guards passed\n",jp ? "JP" : "US");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,true);
    if (us) check(us,false);
    return 0;
}
