#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run(const char *path,const char *md5,size_t base,uint16_t jsr)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*main=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && main && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    for (size_t i=0;i<8192;i++) {
        size_t user=base+i,offset=(user/2048u)*2352u+16u+user%2048u;
        assert(offset<(size_t)len); cd[i]=raw[offset];
    }
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    uint16_t frame=(uint16_t)(jsr+2u);
    main[0x1ff]=(uint8_t)(frame>>8); main[0x1fe]=(uint8_t)frame;
    const uint8_t regs[]={0x13,0x44,0x55,0x80,0x14,0,0,0x83};
    memcpy(main+0xf8,regs,8);
    TheronV1ColdCpu cpu={0xe018,0x83,0x03,0x02,0x41,0xfd};
    unsigned cycles=0,total=0;
    main[0x1fe]^=1;
    assert(theron_v1_syscard_cdda_pause_prefix_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_PREFIX_INVALID);
    main[0x1fe]^=1;
    bool subq=false;
    for (unsigned i=0;i<300;i++) {
        TheronV1CddaPausePrefixResult r=theron_v1_syscard_cdda_pause_prefix_step(&bus,&cpu,&cycles);
        assert(r!=THERON_CDDA_PAUSE_PREFIX_INVALID && cycles);
        total+=cycles;
        if (r==THERON_CDDA_PAUSE_PREFIX_SUBQ) { subq=true; break; }
    }
    assert(subq && cpu.pc==0xe900 && cpu.sp==0xf9 && total==313);
    assert(main[0x1fa]==0xd1 && main[0x1fb]==0xef &&
        main[0x1fc]==0x9d && main[0x1fd]==0xef);
    assert(main[0x24c]==0xdd && main[0x24d]==0x0a);
    assert(main[0x260]==0x13 && main[0x262]==0x56 && main[0x263]==0x22);
    free(raw); free(main); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) { run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x4450u); run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x44a6u); }
    if (us) { run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u); run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x44acu); }


    puts("PASS: authentic System Card CD_PAUSE sub-Q prefix and timing"); return 0;
}
