#include "theron_v1_syscard_bm_write.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_physical_video_io.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t main_ram[8192],cd_ram[THERON_COLD_BUS_CD_BYTES],backup[2048],before[2048];
static TheronV1SceneColdMappedBus cold;
static TheronV1ScenePhysicalVideoIo io;
static Theron_V1_VdcDevice vdc;
static TheronV1VdcDisplayClock display;
static TheronV1VcePalettePorts vce;
static uint8_t control;
static bool cd_read(void *ctx,uint32_t a,uint8_t *v)
{
    (void)ctx;
    if(a!=((0xffu<<13)|0x1803u)) return false;
    *v=0; return true;
}
static void setup(void)
{
    theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
    display=(TheronV1VdcDisplayClock){.device=&vdc};
    TheronV1SceneColdBusStorage storage={.main_ram=main_ram,.main_size=sizeof main_ram,
        .cd_ram=cd_ram,.cd_size=sizeof cd_ram,.backup_ram=backup,.backup_size=sizeof backup,
        .read_other=theron_v1_scene_physical_video_io_read,
        .write_other=theron_v1_scene_physical_video_io_write,.other_context=&io};
    uint8_t mpr[8]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6c,0x6d};
    assert(theron_v1_scene_cold_bus_bind(&cold,&storage,mpr,false));
    assert(theron_v1_scene_physical_video_io_bind(&io,&cold,&display,&vce,
        &control,cd_read,NULL,NULL));
}
static unsigned word(const uint8_t *p) { return p[0]|((unsigned)p[1]<<8); }
static void run(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fread(backup,1,sizeof backup,f)==sizeof backup && fgetc(f)==EOF); fclose(f);
    assert(!memcmp(backup,"HUBM",4)); memcpy(before,backup,sizeof backup);
    setup();
    unsigned size=word(backup+16); assert(size>24 && size<=2032);
    memcpy(main_ram+0x400,backup+20,12);
    memcpy(main_ram+0x500,backup+32,8);
    /* Name $2400, data $2500, 8 bytes replacing the existing suffix. */
    unsigned offset=size-16u-8u;
    uint8_t zp[8]={0,0x24,0,0x25,8,0,(uint8_t)offset,(uint8_t)(offset>>8)};
    memcpy(main_ram+0xf8,zp,8);
    uint8_t mpr[8]; memcpy(mpr,cold.mpr,8);
    TheronV1BmWriteHandoff h={0};
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    assert(h.saved_a==0 && h.return_a==0 && !h.unwind_signature_failure && h.continuation==0xfcac && !cold.backup_enabled);
    assert(!memcmp(mpr,cold.mpr,8) && !memcmp(main_ram+0x2b5,mpr,8));
    unsigned dest=16u+16u+offset;
    assert(!memcmp(backup+dest,main_ram+0x500,8));
    unsigned sum=word(backup+18);
    for(unsigned i=4;i<size;++i) sum+=backup[16+i];
    assert(!(sum&0xffffu));
    assert(!memcmp(backup+32,before+32,offset));
    assert(!memcmp(backup+16+size,before+16+size,sizeof backup-16-size));
    /* Unsupported resizing must leave both memories and mapping untouched. */
    uint8_t saved[2048]; memcpy(saved,backup,sizeof saved);
    main_ram[0xfc]=7;
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_UNSUPPORTED);
    assert(!memcmp(saved,backup,sizeof saved) && !memcmp(mpr,cold.mpr,8));
    backup[0]^=1;
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    assert(h.saved_a==backup[0] && h.return_a==0xff && h.unwind_signature_failure && !cold.backup_enabled && !memcmp(mpr,cold.mpr,8));
    /* Create the authentic first record in a freshly formatted directory.
     * Name and payload are taken from the verified regional BRAM image. */
    unsigned payload_size=size-16u;
    assert(payload_size && payload_size<=1000u);
    memset(backup,0,sizeof backup);
    memcpy(backup,before,16);
    backup[6]=0x10; backup[7]=0x80;
    setup();
    memcpy(main_ram+0x400,before+20,12);
    memcpy(main_ram+0x500,before+32,payload_size);
    uint8_t create_zp[8]={0,0x24,0,0x25,(uint8_t)payload_size,
        (uint8_t)(payload_size>>8),0,0};
    memcpy(main_ram+0xf8,create_zp,8);
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    assert(!h.saved_a && !h.return_a && !h.unwind_signature_failure);
    assert(word(backup+6)==0x8010u+size && word(backup+16)==size);
    assert(!memcmp(backup+20,before+20,12u+payload_size));
    unsigned created_sum=word(backup+18);
    for (unsigned i=4;i<size;i++) created_sum+=backup[16+i];
    assert(!(created_sum&0xffffu));
    assert(!cold.backup_enabled);
    /* A created record can immediately be overwritten through the
     * existing-record path. */
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    backup[6]=0x11; backup[7]=0x80;
    uint8_t damaged[2048]; memcpy(damaged,backup,sizeof damaged);
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_UNSUPPORTED);
    assert(!memcmp(damaged,backup,sizeof damaged));

}
static void create_from_track(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)n); assert(track);
    assert(fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneColdBootstrap boot={0};
    assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)n,md5,&boot));
    /* The first cold $E051 request uses $41AC and $4EC5, length $0199. */
    const unsigned size=0x199;
    memset(backup,0,sizeof backup);
    memcpy(backup,"HUBM",4);
    backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    setup();
    memcpy(main_ram+0x400,boot.bytes+0x1ac,12);
    memcpy(main_ram+0x500,boot.bytes+0xec5,size);
    const uint8_t zp[]={0,0x24,0,0x25,0x99,1,0,0};
    memcpy(main_ram+0xf8,zp,sizeof zp);
    TheronV1BmWriteHandoff h={0};
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    assert(!h.saved_a && !h.return_a && !h.unwind_signature_failure);
    assert(word(backup+6)==0x8010u+16u+size && word(backup+16)==16u+size);
    assert(!memcmp(backup+20,boot.bytes+0x1ac,12));
    assert(!memcmp(backup+32,boot.bytes+0xec5,size));
    unsigned sum=word(backup+18);
    for (unsigned i=4;i<16u+size;i++) sum+=backup[16+i];
    assert(!(sum&0xffffu));
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    free(track);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_BRAM_JP"),*us=getenv("FIRESTAFF_THERON_BRAM_US");
    const char *jtrack=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *utrack=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us && !jtrack && !utrack) return 77;
    if (jtrack) create_from_track(jtrack,THERON_TRACK02_MD5_JP_BIN);
    if (utrack) create_from_track(utrack,THERON_TRACK02_MD5_US_BIN);
    if(jp) run(jp);
    if(us) run(us);
    puts("System Card BM_WRITE boundary passed"); return 0;
}
