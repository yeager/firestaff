#include "theron_v1_cold_startup_tiles.h"
#include "theron_v1_cold_stage2_dispatch.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { const uint8_t *tiles; unsigned count; bool bad; } Ports;
static bool port_write(void *context,uint32_t physical,uint8_t value)
{
    Ports *p=context;
    unsigned n=p->count++, port, expected;
    if (n<4) {
        static const uint8_t ports[]={0,2,3,0}, values[]={0,0,0x20,2};
        port=ports[n]; expected=values[n];
    } else {
        unsigned i=n-4, row=i/32, pos=i%32, word=pos/2;
        if (row>=41) { p->bad=true; return false; }
        port=(pos&1u) ? 3 : 2;
        expected=word>=8 ? 0xff : p->tiles[row*8+word];
    }
    if (physical!=0x1fe000u+port || value!=expected) {
        fprintf(stderr,"port %u physical %x value %02x expected port %u value %02x\n",n,physical,value,port,expected);
        p->bad=true;
    }
    return !p->bad;
}
static bool run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    uint8_t *track=NULL,*main=NULL,*cd=NULL,backup[2048]={0};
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
    Ports ports={bootstrap.bytes+(jp ? 0xc95 : 0xc61),0,false};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,NULL,0,NULL,port_write,&ports};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0x1ff]=0x40; main[0x1fe]=0x4f;
    TheronV1ColdCpu cpu={0x40f4,1,0,0,0,0xfd};
    unsigned cycles=0;
    for (unsigned i=0;i<20000 && cpu.pc!=0x40f7;i++) {
        unsigned pc=cpu.pc;
        TheronStage2DispatchResult r=theron_v1_cold_stage2_dispatch_step(&bus,&cpu,&cycles);
        if (r!=THERON_STAGE2_DISPATCH_STEP || !cycles)
            fprintf(stderr,"step %u pc %04x sp %02x ports %u bad %d\n",i,pc,cpu.sp,ports.count,ports.bad);
        CHECK(r==THERON_STAGE2_DISPATCH_STEP && cycles);
    }
    CHECK(cpu.pc==0x40f7 && cpu.sp==0xfd && !(cpu.p&4u) && !ports.bad && ports.count==4+41*32);
    CHECK(main[0]==(jp ? 0xdd : 0xa9) && main[1]==0x4d);
    CHECK(theron_v1_cold_stage2_dispatch_step(&bus,&cpu,&cycles)==THERON_STAGE2_DISPATCH_UNSUPPORTED && !cycles);
    cd[24u*8192u+0x438]^=1;
    CHECK(theron_v1_cold_startup_tiles_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_INVALID);
    ok=true;
done:
    if (f) fclose(f);
    free(track); free(main); free(cd); return ok;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        if (!run(paths[i],ids[i],i<2)) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: authentic startup tile upload");
    return 0;
}
