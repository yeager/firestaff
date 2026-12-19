#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *path=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!path) return 77;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len),*ram=calloc(1,8192);
    uint8_t *cd=calloc(1,262144),backup[2048]={0};
    assert(media && ram && cd && fread(media,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)len,
        THERON_TRACK02_MD5_US_BIN));
    assert(scene_media_copy_user(media,(size_t)len,THERON_TRACK02_MD5_US_BIN,
        0x264000u,cd+24u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Saved stream pointer, $56E0, $3A79, $4670 and stage root. */
    const uint8_t stack[]={0xcf,0x58,0x79,0xec,0xe0,0x56,0x79,0x3a,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x80};
    for (unsigned i=0;i<sizeof stack;i++) ram[0x1f0u+i]=stack[i];
    TheronV1ColdCpu cpu={.pc=0x590a,.sp=0xef};
    unsigned cycles=0;
    ram[0x1f0]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1f0]^=1;
    unsigned code=24u*8192u+(0x54dbu&0x1fffu);
    cd[code]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[code]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x54db && cpu.sp==0xed && cycles==7);
    assert(ram[0x1ee]==0x0c && ram[0x1ef]==0x59);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x536e && cpu.sp==0xeb && cycles==7);
    assert(ram[0x1ec]==0xdd && ram[0x1ed]==0x54);
    /* Model the completed nested JSR's return for the two branch paths. */
    cpu.pc=0x54de; cpu.sp=0xed; cpu.p|=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x54e2 && cycles==4);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x590d && cpu.sp==0xef && cycles==7);
    cpu.pc=0x54de; cpu.sp=0xed; cpu.p&=(uint8_t)~1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x54e0 && cycles==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x54ef && cpu.sp==0xeb && cycles==8);
    assert(ram[0x1ec]==0xe1 && ram[0x1ed]==0x54);
    free(cd); free(ram); free(media);
    puts("PASS: authentic US $590A/$54DB foreground call, branch and return guards");
    return 0;
}
