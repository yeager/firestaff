#include "theron_v1_syscard_cdda_fade.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { unsigned writes; uint8_t value; bool reject; } Io;
static bool write_io(void *ctx,uint32_t addr,uint8_t value)
{
    Io *io=ctx;
    if (addr!=0x1ff80fu || io->reject) return false;
    ++io->writes; io->value=value; return true;
}
static void run(const char *path,const char *md5,size_t base,uint16_t jsr)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*main=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && main && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    /* Populate the actual bank $68 caller bytes from the authenticated disc. */
    for (size_t i=0;i<8192;i++) {
        size_t user=base+i,offset=(user/2048u)*2352u+16u+user%2048u;
        assert(offset<(size_t)len); cd[i]=raw[offset];
    }
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
    Io io={0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Establish the real JSR return frame as a controlled instruction test. */
    uint16_t frame=(uint16_t)(jsr+2u);
    main[0x1ff]=(uint8_t)(frame>>8); main[0x1fe]=(uint8_t)frame;
    TheronV1ColdCpu cpu={0xe02d,0x8c,0x12,0x34,0x41,0xfd};
    unsigned cycles=0;
    assert(theron_v1_syscard_cdda_fade_step(&bus,&cpu,&cycles)==THERON_CDDA_FADE_STEP);
    assert(cpu.pc==0xf379 && cycles==4);
    assert(theron_v1_syscard_cdda_fade_step(&bus,&cpu,&cycles)==THERON_CDDA_FADE_STEP);
    assert(cpu.pc==0xf37b && cpu.a==12 && cpu.p==0x41 && cycles==2);
    io.reject=true;
    assert(theron_v1_syscard_cdda_fade_step(&bus,&cpu,&cycles)==THERON_CDDA_FADE_INVALID);
    assert(cpu.pc==0xf37b && !io.writes);
    io.reject=false;
    assert(theron_v1_syscard_cdda_fade_step(&bus,&cpu,&cycles)==THERON_CDDA_FADE_STEP);
    assert(cpu.pc==0xf37e && cycles==5 && io.writes==1 && io.value==12);
    main[0x1fe]^=1;
    assert(theron_v1_syscard_cdda_fade_step(&bus,&cpu,&cycles)==THERON_CDDA_FADE_INVALID);
    main[0x1fe]^=1;
    assert(theron_v1_syscard_cdda_fade_step(&bus,&cpu,&cycles)==THERON_CDDA_FADE_RETURN);
    assert(cpu.pc==jsr+3u && cpu.sp==0xff && cycles==7);
    free(raw); free(main); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x43f2u);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x43f5u);
    puts("PASS: authentic System Card CD_FADE callers and timing"); return 0;
}
