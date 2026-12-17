#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_cold_stage2_entry.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct { unsigned reads,writes,speeds; bool high[2]; } Probe;
static bool read_io(void *p,uint32_t a,uint8_t *v)
{
    Probe *q=p;
    static const uint8_t status[]={0x20,0,0,0x20};
    if (a==0x1ff803) { *v=0; return true; }
    if (a!=0x1fe000 || q->reads>=sizeof status) return false;
    *v=status[q->reads++]; return true;
}
static bool write_io(void *p,uint32_t a,uint8_t v)
{
    Probe *q=p;
    static const uint32_t addr[]={0x1ff807,0x1fe000,0x1fe002,0x1fe002,0x1fe000};
    if (q->writes>=5 || a!=addr[q->writes]) return false;
    if ((q->writes==0 && v!=0x80) || (q->writes==1 && v!=5)) return false;
    ++q->writes; return true;
}
static bool speed(void *p,bool high)
{
    Probe *q=p;
    if (q->speeds>=2) return false;
    q->high[q->speeds++]=high; return true;
}
static bool run(const char *path,const char *md5,const char *bram)
{
    FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*main=NULL,*cd=NULL;
    uint8_t backup[2048]={0}; bool ok=false;
    CHECK(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); CHECK(len>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)len); main=calloc(1,8192); cd=calloc(1,262144);
    CHECK(track && main && cd && fread(track,1,(size_t)len,f)==(size_t)len);
    fclose(f); f=NULL;
    TheronV1SceneColdBootstrap boot;
    CHECK(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,md5,&boot));
    memcpy(cd+24u*8192u,boot.bytes,sizeof boot.bytes);
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    /* Formatted empty directory is a controlled hardware fixture. */
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88;
    backup[6]=0x10; backup[7]=0x80;
    Probe q={0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,
        NULL,0,read_io,write_io,&q};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    main[0x1ff]=0x40; main[0x1fe]=0x4f;
    main[0xf3]=0x27; main[0xf7]=3;
    TheronV1ColdCpu cpu={0x40e3,0x12,3,0,3,0xfd};
    unsigned cycles;
    for (unsigned i=0;i<32 && cpu.pc!=0xe04e;i++)
        CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP);
    CHECK(cpu.pc==0xe04e);
    TheronV1ColdCpu entry=cpu;
    TheronV1BmReadEmpty service={0};
    if (bram) {
        f=fopen(bram,"rb"); CHECK(f);
        uint8_t saved[2048]; CHECK(fread(saved,1,sizeof saved,f)==sizeof saved && fgetc(f)==EOF);
        fclose(f); f=NULL;
        uint8_t empty[2048]; memcpy(empty,backup,sizeof empty); memcpy(backup,saved,sizeof saved);
        CHECK(theron_v1_syscard_bm_read_empty_begin(&service,&bus,&cpu,speed,&q)==THERON_BM_READ_UNSUPPORTED);
        CHECK(cpu.pc==entry.pc && !q.speeds && !q.writes && !memcmp(backup,saved,sizeof saved));
        memcpy(backup,empty,sizeof empty);
    }
    backup[16]=1;
    CHECK(theron_v1_syscard_bm_read_empty_begin(&service,&bus,&cpu,speed,&q)==THERON_BM_READ_UNSUPPORTED);
    CHECK(cpu.pc==entry.pc && !q.speeds && !q.writes);
    backup[16]=0;
    CHECK(theron_v1_syscard_bm_read_empty_begin(&service,&bus,&cpu,speed,&q)==THERON_BM_READ_HIGH);
    CHECK(cpu.pc==0xfcb8 && cpu.sp==(uint8_t)(entry.sp-1) && !bus.backup_enabled);
    CHECK(!memcmp(bus.mpr,mpr,8) && !memcmp(main+0x2b5,mpr,8));
    CHECK(main[0xee]==0xac && main[0xef]==0xa1 && main[0xf0]==0x10 && main[0xf1]==0x80);
    CHECK(q.speeds==2 && !q.high[0] && q.high[1]);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_HIGH);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_RETURNED);
    CHECK(cpu.pc==0x4166 && cpu.sp==(uint8_t)(entry.sp+2) && cpu.a==1 &&
        cpu.x==2 && cpu.y==1 && (cpu.p&1) && !(cpu.p&4) && q.writes==5);
    CHECK(theron_v1_cold_stage2_entry_resume(&bus,&entry,&cpu));
    for (unsigned i=0;i<8 && entry.pc!=0x4172;i++)
        CHECK(theron_v1_cold_stage2_entry_step(&bus,&entry,&cycles)==THERON_STAGE2_ENTRY_STEP);
    CHECK(entry.pc==0x4172); /* Missing record leads to the game's delete/create path. */
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_ERROR);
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
        if (!run(paths[i],ids[i],getenv(i<2 ? "FIRESTAFF_THERON_BRAM_JP" : "FIRESTAFF_THERON_BRAM_US"))) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: cold empty BM_READ and source caller continuation"); return 0;
}
