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
    /* Saved stream pointer, $56E0, $3A79, $4670, and the stage root. */
    const uint8_t stack[]={0x79,0xec,0xe0,0x56,0x79,0x3a,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x80};
    for (unsigned i=0;i<sizeof stack;i++) ram[0x1f2u+i]=stack[i];
    ram[0x18]=0; ram[0x19]=0x22;
    for (unsigned i=1;i<=11;i++) ram[0x200u+i]=(uint8_t)(0x20u+i);
    TheronV1ColdCpu cpu={.pc=0x58cc,.sp=0xf1};
    unsigned cycles=0;
    ram[0x1f4]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1f4]^=1;
    unsigned code=24u*8192u+(0x58ccu-0x4000u);
    cd[code]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[code]^=1;
    bool called=false,tail=false,resumed=false;
    for (unsigned i=0;i<120 && cpu.pc!=0x590a;i++) {
        uint16_t pc=cpu.pc;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        if (pc==0x58cc) { called=true; assert(cpu.pc==0x58a7 && cycles==8); }
        if (pc==0x580e) tail=true;
        if (pc==0x58ce) { resumed=true; assert(cpu.pc==0x590a && cycles==8); }
    }
    assert(called && tail && resumed && cpu.pc==0x590a);
    const uint8_t fields[]={0x8b,0x8c,0x8d,0x8e,0x92,0x8a,0x89,0x8f,0x96,0x9a,0x9b};
    for (unsigned i=0;i<sizeof fields;i++)
        assert(cd[24u*8192u+0xf00u+fields[i]]==(uint8_t)(0x21u+i));
    cpu.pc=0x58d0; cpu.sp=0xf1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP &&
        cpu.pc==0x589f && cycles==4);
    /* Direct regional stage caller saves the stream pointer instead of
     * returning through $3A79. Load the authentic stage code for its guard. */
    const uint8_t regional[]={0x80,0x71,0xe0,0x56,0x7f,0xbf,0x70,0x46,
        0xbc,0x42,0x9c,0x42,0x60,0x4d};
    for (unsigned i=0;i<sizeof regional;i++) ram[0x1f2u+i]=regional[i];
    cpu=(TheronV1ColdCpu){.pc=0x58cc,.sp=0xf1};
    ram[0x1f8]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1f8]^=1;
    cd[24u*8192u+(0x466eu&8191u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[24u*8192u+(0x466eu&8191u)]^=1;
    for (unsigned i=0;i<120 && cpu.pc!=0x590a;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x590a);
    free(cd); free(ram); free(media);
    puts("PASS: authentic US $58CC foreground fields, returns and guards");
    return 0;
}
