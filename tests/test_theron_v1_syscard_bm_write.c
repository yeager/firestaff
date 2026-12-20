#include "theron_v1_syscard_bm_write.h"
#include "theron_v1_native_bram_file.h"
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
/* Test-only execution of the source-translated System Card body provides
 * an independent instruction-level reference for the fast preflight path. */
#define theron_v1_syscard_bm_write_body_step test_write_body_step
#define theron_v1_syscard_bm_read_body_step test_read_body_step
#include "../src/theron/theron_v1_syscard_bm_write_body.c"
#undef theron_v1_syscard_bm_write_body_step
#undef theron_v1_syscard_bm_read_body_step

/* Use the authentic payload, limited to the source-observed JP transfer
 * length when requested. Directory rearrangement is a test-only fixture. */
static void append_after_record(const uint8_t original[2048],unsigned count,
    unsigned length)
{
    unsigned size=word(original+16);
    assert(length==size-16u || length==0x193u);
    assert(size==0x1a9 && word(original+6)==0x8010u+size);
    uint8_t initial[2048],expected[2048];
    assert(count==1u || count==3u);
    memcpy(initial,original,sizeof initial);
    /* Unused BRAM may contain stale data. The BIOS clears the new
     * terminator while moving the directory. */
    unsigned end=16u+count*size;
    for (unsigned i=end+2u;i<sizeof initial;i++)
        initial[i]=(uint8_t)(i*37u+11u);
    for (unsigned record=0;record<count;record++) {
        unsigned pos=16u+record*size;
        memcpy(initial+pos,original+16,size);
        /* Test-only preceding records retain the authentic payload. */
        memcpy(initial+pos+4,"OTHER-TEST01",12);
        initial[pos+15]=(uint8_t)('1'+record);
        unsigned sum=0;
        for (unsigned i=4;i<size;i++) sum+=initial[pos+i];
        unsigned checksum=(0u-sum)&0xffffu;
        initial[pos+2]=(uint8_t)checksum; initial[pos+3]=(uint8_t)(checksum>>8);
    }
    initial[end]=initial[end+1]=0;
    initial[6]=(uint8_t)(0x8000u+end);
    initial[7]=(uint8_t)((0x8000u+end)>>8);
    memcpy(backup,initial,sizeof backup);
    memset(main_ram,0,sizeof main_ram);
    setup();
    memcpy(main_ram+0x400,original+20,12);
    memcpy(main_ram+0x500,original+32,length);
    uint8_t zp[]={0,0x24,0,0x25,(uint8_t)length,(uint8_t)(length>>8),0,0};
    memcpy(main_ram+0xf8,zp,sizeof zp);
    memcpy(main_ram+0x2b5,cold.mpr,8);
    assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
    assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
    /* The same source scan reports a missing name for BM_READ and
     * leaves the existing directory untouched. */
    TheronV1ColdCpu read_cpu={.pc=0xf8e6,.sp=0xff,.p=4};
    for (unsigned i=0;read_cpu.pc!=0xfc7f && i<2000000u;i++) {
        unsigned n=0; assert(execute(&cold,&read_cpu,&n) && n);
    }
    assert(read_cpu.pc==0xfc7f && read_cpu.a==1 && read_cpu.sp==0xff);
    assert(!memcmp(backup,initial,sizeof backup));
    /* Rebind the original mapping for the independent write run. */
    memset(main_ram,0,sizeof main_ram);
    setup();
    memcpy(main_ram+0x400,original+20,12);
    memcpy(main_ram+0x500,original+32,length);
    memcpy(main_ram+0xf8,zp,sizeof zp);
    memcpy(main_ram+0x2b5,cold.mpr,8);
    assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
    assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
    TheronV1ColdCpu cpu={.pc=0xf958,.sp=0xff,.p=4};
    unsigned steps=0,cycles=0;
    while (cpu.pc!=0xfc7f && steps++<2000000u) {
        unsigned n=0;
        assert(execute(&cold,&cpu,&n) && n);
        cycles+=n;
    }
    assert(cpu.pc==0xfc7f && cycles && cpu.sp==0xff);
    memcpy(expected,backup,sizeof expected);
    memcpy(backup,initial,sizeof backup);
    memset(main_ram,0,sizeof main_ram);
    setup();
    memcpy(main_ram+0x400,original+20,12);
    memcpy(main_ram+0x500,original+32,length);
    memcpy(main_ram+0xf8,zp,sizeof zp);
    /* Unsupported requests must not touch the previous records or MPRs. */
    uint8_t mpr[8]; memcpy(mpr,cold.mpr,sizeof mpr);
    main_ram[0xfe]=1;
    assert(!theron_v1_syscard_bm_write_supported(0xe051,&cold));
    assert(!memcmp(backup,initial,sizeof backup) && !memcmp(cold.mpr,mpr,8));
    main_ram[0xfe]=0;
    unsigned limit=0x8000u+16u+size+16u+length-1u;
    backup[4]=(uint8_t)limit; backup[5]=(uint8_t)(limit>>8);
    assert(!theron_v1_syscard_bm_write_supported(0xe051,&cold));
    assert(backup[4]==(uint8_t)limit && backup[5]==(uint8_t)(limit>>8));
    backup[4]=initial[4]; backup[5]=initial[5];
    assert(!memcmp(backup,initial,sizeof backup));
    TheronV1BmWriteHandoff h={0};
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    assert(!h.return_a && !h.unwind_signature_failure && !cold.backup_enabled);
    assert(!memcmp(backup+16,initial+16,count*size));
    assert(word(backup+6)==0x8010u+count*size+16u+length);
    assert(!memcmp(backup+end+4,original+20,12u+length));
    assert(!memcmp(backup,expected,sizeof backup));
    /* Read the created record through the original System Card path.
     * The destination is cleared so a missing transfer cannot pass. */
    memset(main_ram,0,sizeof main_ram);
    setup();
    memcpy(main_ram+0x400,original+20,12);
    memcpy(main_ram+0xf8,zp,sizeof zp);
    memcpy(main_ram+0x2b5,cold.mpr,8);
    assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
    assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
    read_cpu=(TheronV1ColdCpu){.pc=0xf8e6,.sp=0xff,.p=4};
    for (unsigned i=0;read_cpu.pc!=0xfc7f && i<2000000u;i++) {
        unsigned n=0; assert(execute(&cold,&read_cpu,&n) && n);
    }
    assert(read_cpu.pc==0xfc7f && read_cpu.a==0 && read_cpu.sp==0xff);
    assert(!memcmp(main_ram+0x500,original+32,length));
    assert(!memcmp(backup,expected,sizeof backup));
}
static void run(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fread(backup,1,sizeof backup,f)==sizeof backup && fgetc(f)==EOF); fclose(f);
    assert(!memcmp(backup,"HUBM",4)); memcpy(before,backup,sizeof backup);
    append_after_record(before,1,word(before+16)-16u);
    append_after_record(before,3,word(before+16)-16u);
    append_after_record(before,1,0x193u);
    append_after_record(before,3,0x193u);
    memcpy(backup,before,sizeof backup);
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
/* Compare the JP file-manager's $0193-byte write with the original
 * System Card instructions when the existing authentic record is $0199.
 * The changed byte is test-only; the supplied original is never written. */
static void regional_short_write(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fread(backup,1,sizeof backup,f)==sizeof backup && fgetc(f)==EOF);
    fclose(f);
    assert(!memcmp(backup,"HUBM",4) && word(backup+16)==0x1a9u);
    memcpy(before,backup,sizeof backup);
    setup();
    memset(main_ram,0,sizeof main_ram);
    memcpy(main_ram+0x400,before+20,12);
    memcpy(main_ram+0x500,before+32,0x193);
    main_ram[0x540]^=1u;
    const uint8_t zp[]={0,0x24,0,0x25,0x93,1,0,0};
    memcpy(main_ram+0xf8,zp,sizeof zp);
    memcpy(main_ram+0x2b5,cold.mpr,8);
    assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
    assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
    TheronV1ColdCpu cpu={.pc=0xf958,.sp=0xff,.p=4};
    for (unsigned i=0;cpu.pc!=0xfc7f && i<2000000u;i++) {
        unsigned n=0; assert(execute(&cold,&cpu,&n) && n);
    }
    assert(cpu.pc==0xfc7f && cpu.sp==0xff);
    uint8_t expected[2048]; memcpy(expected,backup,sizeof expected);
    assert(word(expected+16)==0x1a9u && word(expected+6)==word(before+6));
    assert(expected[0x60]==(uint8_t)(before[0x60]^1u));
    assert(!memcmp(expected+32+0x193,before+32+0x193,6));
    /* The JP-sized read also leaves the destination suffix untouched when
     * the stored record has the longer transport layout. */
    memset(main_ram,0,sizeof main_ram);
    setup();
    memcpy(main_ram+0x400,before+20,12);
    memset(main_ram+0x500,0xa5,0x199);
    memcpy(main_ram+0xf8,zp,sizeof zp);
    memcpy(main_ram+0x2b5,cold.mpr,8);
    assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
    assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
    cpu=(TheronV1ColdCpu){.pc=0xf8e6,.sp=0xff,.p=4};
    for (unsigned i=0;cpu.pc!=0xfc7f && i<2000000u;i++) {
        unsigned n=0; assert(execute(&cold,&cpu,&n) && n);
    }
    assert(cpu.pc==0xfc7f && cpu.a==0 && cpu.sp==0xff);
    assert(!memcmp(main_ram+0x500,expected+32,0x193));
    for (unsigned i=0x193;i<0x199;i++) assert(main_ram[0x500+i]==0xa5);
    assert(!memcmp(backup,expected,sizeof backup));
    memcpy(backup,before,sizeof backup);
    setup();
    memset(main_ram,0,sizeof main_ram);
    memcpy(main_ram+0x400,before+20,12);
    memcpy(main_ram+0x500,before+32,0x193);
    main_ram[0x540]^=1u;
    memcpy(main_ram+0xf8,zp,sizeof zp);
    TheronV1BmWriteHandoff h={0};
    assert(theron_v1_syscard_bm_write_supported(0xe051,&cold));
    assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
    assert(!memcmp(backup,expected,sizeof expected));
    memcpy(backup,before,sizeof backup);
    /* Unrelated short lengths and names remain unsupported. */
    main_ram[0xfc]=0x92;
    assert(!theron_v1_syscard_bm_write_supported(0xe051,&cold));
    main_ram[0xfc]=0x93;
    main_ram[0x400]^=1; backup[20]^=1;
    unsigned sum=0;
    for (unsigned i=20;i<16u+0x1a9u;i++) sum+=backup[i];
    unsigned checksum=(0u-sum)&0xffffu;
    backup[18]=(uint8_t)checksum; backup[19]=(uint8_t)(checksum>>8);
    assert(!theron_v1_syscard_bm_write_supported(0xe051,&cold));
    memcpy(backup,before,sizeof backup);
}

/* The JP file manager clears $0193 bytes at $4178/$417B before
 * creating DMS-SG.001. This is a placeholder, not a game save. Compare
 * both regional read sizes against the actual translated System Card
 * instructions. Only a private in-memory copy of the input is modified. */
static void regional_blank_create(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fread(before,1,sizeof before,f)==sizeof before && fgetc(f)==EOF);
    fclose(f);
    assert(!memcmp(before,"HUBM",4) && word(before+16)==0x1a9u);
    memset(backup,0xcc,sizeof backup);
    memcpy(backup,before,16);
    backup[6]=0x10; backup[7]=0x80; backup[16]=backup[17]=0;
    memset(main_ram,0,sizeof main_ram); setup();
    memcpy(main_ram+0x400,before+20,12);
    memset(main_ram+0x500,0,0x193);
    const uint8_t zp[]={0,0x24,0,0x25,0x93,1,0,0};
    memcpy(main_ram+0xf8,zp,sizeof zp);
    memcpy(main_ram+0x2b5,cold.mpr,8);
    assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
    assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
    assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
    TheronV1ColdCpu cpu={.pc=0xf958,.sp=0xff,.p=4};
    for (unsigned i=0;cpu.pc!=0xfc7f && i<2000000u;i++) {
        unsigned n=0; assert(execute(&cold,&cpu,&n) && n);
    }
    assert(cpu.pc==0xfc7f && cpu.a==0 && cpu.sp==0xff);
    assert(word(backup+16)==0x1a3u && word(backup+6)==0x81b3u);
    assert(!memcmp(backup+20,before+20,12));
    for(unsigned i=0;i<0x193;i++) assert(backup[32+i]==0);
    uint8_t created[2048]; memcpy(created,backup,sizeof created);
    for(unsigned pass=0;pass<2;pass++) {
        memset(main_ram,0,sizeof main_ram); setup();
        memcpy(main_ram+0x400,before+20,12);
        memset(main_ram+0x500,0xa5,0x199);
        memcpy(main_ram+0xf8,zp,sizeof zp);
        main_ram[0xfc]=pass ? 0x99 : 0x93;
        memcpy(main_ram+0x2b5,cold.mpr,8);
        assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
        assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
        assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
        cpu=(TheronV1ColdCpu){.pc=0xf8e6,.sp=0xff,.p=4};
        for (unsigned i=0;cpu.pc!=0xfc7f && i<2000000u;i++) {
            unsigned n=0; assert(execute(&cold,&cpu,&n) && n);
        }
        assert(cpu.pc==0xfc7f && cpu.sp==0xff && cpu.a==0);
        for(unsigned i=0;i<0x199;i++)
            assert(main_ram[0x500+i]==(i<0x193 ? 0 : 0xa5));
        assert(!memcmp(backup,created,sizeof created));
    }
    /* A third slot crosses the original $0193-byte allocation by three
     * bytes. Compare the fast path against the translated BIOS, with and
     * without a following record. The payload is from the authentic save. */
    for(unsigned following=0;following<2;following++) {
        uint8_t initial[2048],expected[2048];
        memcpy(initial,created,sizeof initial);
        if(following) {
            unsigned pos=16u+0x1a3u, size=word(before+16);
            memcpy(initial+pos,before+16,size);
            memcpy(initial+pos+4,"OTHER-TEST01",12);
            unsigned sum=0;
            for(unsigned i=4;i<size;i++) sum+=initial[pos+i];
            unsigned checksum=(0u-sum)&65535u;
            initial[pos+2]=(uint8_t)checksum; initial[pos+3]=(uint8_t)(checksum>>8);
            unsigned end=pos+size;
            initial[6]=(uint8_t)(0x8000u+end);
            initial[7]=(uint8_t)((0x8000u+end)>>8);
            initial[end]=initial[end+1]=0;
        }
        for(unsigned fast=0;fast<2;fast++) {
            memcpy(backup,initial,sizeof backup);
            memset(main_ram,0,sizeof main_ram); setup();
            memcpy(main_ram+0x400,before+20,12);
            memcpy(main_ram+0x500,before+32,0x86);
            const uint8_t third[]={0,0x24,0,0x25,0x86,0,0x10,1};
            memcpy(main_ram+0xf8,third,sizeof third);
            if(fast) {
                TheronV1BmWriteHandoff h={0};
                assert(theron_v1_syscard_bm_write_begin(0xe051,&cold,&h)==THERON_V1_BM_WRITE_WAIT);
                assert(!h.return_a && !cold.backup_enabled);
                assert(!memcmp(backup,expected,sizeof expected));
                assert(theron_v1_native_bram_game_valid(backup));
            } else {
                memcpy(main_ram+0x2b5,cold.mpr,8);
                assert(theron_v1_scene_cold_bus_set_mpr(&cold,4,0xf7));
                assert(theron_v1_scene_cold_bus_write(&cold,0x1807,0x80));
                assert(theron_v1_scene_cold_bus_set_backup(&cold,true));
                cpu=(TheronV1ColdCpu){.pc=0xf958,.sp=0xff,.p=4};
                for(unsigned i=0;cpu.pc!=0xfc7f && i<2000000u;i++) {
                    unsigned n=0; assert(execute(&cold,&cpu,&n) && n);
                }
                assert(cpu.pc==0xfc7f && cpu.a==0 && cpu.sp==0xff);
                assert(word(backup+16)==0x1a6u && word(backup+6)==word(initial+6)+3u);
                assert(!memcmp(backup+32+0x110,before+32,0x86));
                memcpy(expected,backup,sizeof expected);
            }
        }
    }
}

int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_BRAM_JP"),*us=getenv("FIRESTAFF_THERON_BRAM_US");
    const char *jtrack=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *utrack=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us && !jtrack && !utrack) return 77;
    if (jtrack) create_from_track(jtrack,THERON_TRACK02_MD5_JP_BIN);
    if (utrack) create_from_track(utrack,THERON_TRACK02_MD5_US_BIN);
    if(jp) { run(jp); regional_short_write(jp); regional_blank_create(jp); }
    if(us) run(us);
    puts("System Card BM_WRITE boundary passed"); return 0;
}
