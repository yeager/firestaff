#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,size_t base,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len),*ram=calloc(1,8192);
    uint8_t *cd=calloc(1,262144),backup[2048]={0};
    assert(media && ram && cd && fread(media,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(media,(size_t)len,md5));
    assert(scene_media_copy_user(media,(size_t)len,md5,base,cd+24u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t us[]={0xee,0x58,0xcf,0x58,0x80,0x71,0xe0,0x56,
        0x7f,0xbf,0x70,0x46,0xbc,0x42,0x9c,0x42,0x60,0x4d};
    const uint8_t js[]={0x68,0x59,0x49,0x59,0x80,0x71,0x5a,0x57,
        0x7f,0xbf,0x70,0x46,0xbc,0x42,0x9c,0x42,0x60,0x4d};
    memcpy(ram+0x1eeu,jp ? js : us,sizeof us);
    const unsigned ub[]={30u,33u},jb[]={32u,38u,41u};
    unsigned scan=jp ? 0x5208u : 0x51d2u;
    for(unsigned k=0;k<(jp ? 3u : 2u);k++) for(unsigned z=0;z<2;z++) {
        unsigned branch=jp ? jb[k] : ub[k];
        TheronV1ColdCpu cpu={.pc=(uint16_t)(scan+branch),.sp=0xed,.p=(uint8_t)(z ? 2 : 0)};
        unsigned cycles=0;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==scan+(z ? branch+2u : 23u+(jp ? 2u : 0u)));
        assert(cycles==(z ? 2u : 4u));
    }
    /* Direct regional stage caller retains a saved stream word where
     * the older foreground path has a $3A79 return. */
    memset(ram+0x100u,0,256);
    uint8_t *stack=ram+0x1eeu;
    memcpy(stack,jp ? js : us,sizeof us);
    stack[0]=jp ? 0x71 : 0xf7;
    stack[1]=jp ? 0x59 : 0x58;
    TheronV1ColdCpu cpu={.pc=jp ? 0x5025 : 0x501e,.sp=0xed};
    unsigned cycles=0;
    stack[10]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    stack[10]^=1;
    cd[24u*8192u+(0x466eu&8191u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[24u*8192u+(0x466eu&8191u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x50b7 : 0x5097));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
    free(media); free(ram); free(cd);
}
int main(void)
{
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if (!us || !jp) return 77;
    check(us,THERON_TRACK02_MD5_US_BIN,0x264000u,false);
    check(jp,THERON_TRACK02_MD5_JP_BIN,0x263800u,true);
    puts("PASS: authentic US/JP post11 scan branch targets");
    return 0;
}
