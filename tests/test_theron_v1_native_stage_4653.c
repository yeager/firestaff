#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Original track code, with a constructed caller stack. This checks the
 * nested service returns; it does not establish live reachability. */
static void check(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len),*ram=calloc(1,8192);
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES),backup[2048]={0};
    assert(media && ram && cd && fread(media,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)len,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    assert(scene_media_copy_user(media,(size_t)len,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN,
        jp ? 0x263800u : 0x264000u,cd+24u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=THERON_COLD_BUS_CD_BYTES,
        .backup_ram=backup,.backup_size=sizeof backup};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* $42BC/$429C, saved stream pointer, and the $401D root frame. */
    const uint8_t stack[]={0xbc,0x42,0x9c,0x42,0x60,0x80,0x1d,0x40};
    memcpy(ram+0x1f8,stack,sizeof stack);
    ram[0x1c]=0x40; ram[0x1d]=0x4d; ram[0x1009]=0x68;
    TheronV1ColdCpu cpu={.pc=0x4653,.sp=0xf7,.a=0x56,.x=0x56};
    unsigned cycles,steps=0;
    cd[24u*8192u+0x653u]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(cpu.pc==0x4653 && cpu.sp==0xf7);
    cd[24u*8192u+0x653u]^=1;
    ram[0x1f8]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1f8]^=1;
    while(cpu.pc!=0x465e && steps++<30) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==0x465e && cpu.sp==0xf6 && bus.mpr[3]==0x68 &&
        bus.mpr[4]==0x69 && bus.mpr[5]==0x6a && bus.mpr[6]==0x6b);
    steps=0;
    while(cpu.pc!=0x466e && steps++<100) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles);
    }
    assert(cpu.pc==0x466e && cpu.sp==0xf7 && !memcmp(ram+0x1f8,stack,sizeof stack));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x5729 : 0x56af) && cpu.sp==0xf5);
    assert(ram[0x1f6]==0x70 && ram[0x1f7]==0x46);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x572c : 0x56b2));
    free(cd); free(ram); free(media);
    printf("%s $4653 nested bank/copy returns and rejection passed\n",jp ? "JP" : "US");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,true);
    if (us) check(us,false);
    return 0;
}
