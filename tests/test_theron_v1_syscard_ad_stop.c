#include "theron_v1_syscard_ad_stop.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { uint8_t mask, control; unsigned writes; bool reject; } Io;
static bool read_io(void *ctx,uint32_t a,uint8_t *v)
{
    Io *io=ctx;
    if (io->reject) return false;
    if (a==0x1ff802u) *v=io->mask;
    else if (a==0x1ff80du) *v=io->control;
    else return false;
    return true;
}
static bool write_io(void *ctx,uint32_t a,uint8_t v)
{
    Io *io=ctx;
    if (io->reject) return false;
    if (a==0x1ff802u) io->mask=v;
    else if (a==0x1ff80du) io->control=v;
    else return false;
    ++io->writes; return true;
}
static void run(const char *path,const char *md5,size_t base)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*main=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(raw && main && cd);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    /* Bank $80 includes the actual JSR $E042 at $401F. */
    for (size_t i=0;i<8192;i++) {
        size_t u=base+0x4000u+i, off=(u/2048u)*2352u+16u+u%2048u;
        assert(off<(size_t)len); cd[(0x80u-0x68u)*8192u+i]=raw[off];
    }
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    Io io={.mask=0x10,.control=0x1f};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,
        read_io,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0x1fe]=0x21; main[0x1ff]=0x40; /* JSR $401F */
    main[0x2a5]=main[0x29d]=main[0x29e]=main[0x29f]=main[0x2a0]=0xff;
    TheronV1ColdCpu cpu={0xe042,0x55,0x12,0x34,0x41,0xfd};
    unsigned n=0;
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_STEP);
    assert(cpu.pc==0xf6c1 && n==4);
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_STEP);
    assert(cpu.pc==0xf6c3 && cpu.a==0x0c && n==2);
    io.reject=true;
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_INVALID);
    assert(cpu.pc==0xf6c3 && !io.writes);
    io.reject=false;
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_STEP);
    assert(cpu.pc==0xf6c6 && io.mask==0x10 && !(cpu.p&2u) && n==7);
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_STEP);
    assert(cpu.pc==0xf6c8 && cpu.a==0x60 && n==2);
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_STEP);
    assert(cpu.pc==0xf6cb && io.control==0x1f && !(cpu.p&2u) && n==7 && io.writes==2);
    const unsigned addresses[]={0x2a5,0x29d,0x29e,0x29f,0x2a0};
    for (unsigned i=0;i<5;i++) {
        assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_STEP);
        assert(main[addresses[i]]==0 && n==5);
    }
    main[0x1fe]^=1;
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_INVALID);
    main[0x1fe]^=1;
    assert(theron_v1_syscard_ad_stop_step(&bus,&cpu,&n)==THERON_AD_STOP_RETURN);
    assert(cpu.pc==0x4022 && cpu.sp==0xff && n==7);
    free(raw); free(main); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,0x25f800u);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,0x260000u);
    puts("PASS: authentic AD_STOP callers, live I/O, timing and corrupt frame");
    return 0;
}
