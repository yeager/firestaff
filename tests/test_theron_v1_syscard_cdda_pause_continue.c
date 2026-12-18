#include "theron_v1_syscard_cdda_pause_continue.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test-only SCSI handshake. The payload is supplied from an authenticated
 * original .sub by the caller, never embedded in the test. */
typedef struct { uint8_t q[10],port; unsigned pos; } Device;
static bool read_io(void *ctx,uint32_t addr,uint8_t *v)
{
    Device *d=ctx;
    if (addr==0x1ff800u) *v=(uint8_t)(d->pos==10 ? 0xd8u : d->port&0x80u ? 0x88u : 0xc8u);
    else if (addr==0x1ff801u && d->pos<10) *v=d->q[d->pos];
    else if (addr==0x1ff802u) *v=d->port;
    else return false;
    return true;
}
static bool write_io(void *ctx,uint32_t addr,uint8_t v)
{
    Device *d=ctx;
    if (addr!=0x1ff802u) return false;
    if ((d->port&0x80u) && !(v&0x80u)) ++d->pos;
    d->port=v; return true;
}
static void run(const char *path,const char *md5,size_t base,uint16_t jsr,const uint8_t *q)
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
    Device dev={0}; if (q) memcpy(dev.q,q,10);
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,read_io,write_io,&dev};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0xfa]=0x56; main[0xfb]=0x22;
    uint16_t ret=(uint16_t)(jsr+2u);
    main[0x1ff]=(uint8_t)(ret>>8); main[0x1fe]=(uint8_t)ret;
    TheronV1ColdCpu cpu={0xefd2,0xc8,0,0,0x01,0xfd};
    unsigned cycles=0;
    main[0x1fe]^=1;
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_INVALID);
    main[0x1fe]^=1;
    for (unsigned i=0;i<6;i++) {
        TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
        assert(r==(i==5 ? THERON_CDDA_PAUSE_CONTINUE_INPUT : THERON_CDDA_PAUSE_CONTINUE_STEP));
        assert(cycles);
    }
    assert(cpu.pc==0xea3b && cpu.sp==0xfb && main[0x1fc]==0xde && main[0x1fd]==0xef);
    assert(main[0xf8]==10 && main[0xf9]==0 && main[0xfa]==0x56 && main[0xfb]==0x22);
    if (q) {
        for (unsigned i=0;i<1000 && cpu.pc!=0xefdf;i++) {
            TheronV1CddaPauseContinueResult r=theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles);
            if (r!=THERON_CDDA_PAUSE_CONTINUE_STEP || !cycles) fprintf(stderr,"pc=%04x sp=%02x p=%02x r=%d pos=%u\n",cpu.pc,cpu.sp,cpu.p,r,dev.pos);
            assert(r==THERON_CDDA_PAUSE_CONTINUE_STEP && cycles);
        }
        assert(cpu.pc==0xefdf && cpu.sp==0xfd && dev.pos==10);
        assert(!memcmp(main+0x256,q,10));
        assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_BOUNDARY);
        assert(!cycles);
    }
    cpu.pc=0xefd2; cpu.a=0xd8; cpu.sp=0xfd;
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_STEP);
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_STEP);
    assert(cpu.pc==0xefdf);
    assert(theron_v1_syscard_cdda_pause_continue_step(&bus,&cpu,&cycles)==THERON_CDDA_PAUSE_CONTINUE_BOUNDARY);
    free(raw); free(main); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    uint8_t q[10]; const uint8_t *payload=NULL;
    if (getenv("FIRESTAFF_THERON_SUB_STDIN")) {
        assert(fread(q,1,10,stdin)==10 && fgetc(stdin)==EOF); payload=q;
    }
    if (!jp && !us) return 77;
    if (jp) { run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x4450u,payload); run(jp,THERON_TRACK02_MD5_JP_BIN,0x81800u,0x44a6u,payload); }
    if (us) { run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x4456u,payload); run(us,THERON_TRACK02_MD5_US_BIN,0x82000u,0x44acu,payload); }
    puts("PASS: CD_PAUSE source continuation and live input loop"); return 0;
}
