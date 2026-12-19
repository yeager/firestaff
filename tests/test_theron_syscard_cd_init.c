#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_syscard_cd_command.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
static void run(bool nested)
{
    memset(ram,0xa5,sizeof ram);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus b;
    assert(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
    ram[0x1fa]=nested ? 0xf7 : 0xcf; ram[0x1fb]=nested ? 0xeb : 0x40;
    ram[0x1fc]=nested ? 0xa6 : 0x6b; ram[0x1fd]=0x40;
    for (unsigned i=0;i<8;i++) ram[0xf8+i]=(uint8_t)(0x30+i);
    TheronV1ColdCpu c={.pc=nested ? 0xec05 : 0xe009,.sp=0xf9,.a=0x5a,.x=0x44};
    unsigned n=0; TheronV1CdInitResult r=THERON_CD_INIT_STEP;
    for (unsigned i=0;i<256 && r==THERON_CD_INIT_STEP;i++) {
        r=theron_v1_syscard_cd_init_step(&b,&c,&n);
        if (r==THERON_CD_INIT_STEP) assert(n>=2 && n<=8);
    }
    assert(r==THERON_CD_INIT_READY && c.pc==0xf104 && c.sp==0xf7 &&
        c.a==8 && c.x==0x44 && !n);
    assert(ram[0x273]==0 && ram[0x24c]==8 && !memcmp(ram+0x260,ram+0xf8,8));
    for (unsigned i=1;i<10;i++) assert(ram[0x24c+i]==0);
    ram[0x1f8]^=1;
    assert(theron_v1_syscard_cd_init_step(&b,&c,&n)==THERON_CD_INIT_INVALID);
}
static void stage_banks(void)
{
    TheronV1SceneColdMappedBus b={0};
    b.mpr[2]=0x80; b.mpr[3]=0x68;
    assert(theron_v1_syscard_cd_stage_bank(&b));
    for (unsigned first=0x6c;first<=0x84;first+=4) {
        for (unsigned i=0;i<4;i++) b.mpr[3+i]=(uint8_t)(first+i);
        assert(theron_v1_syscard_cd_stage_bank(&b));
        b.mpr[5]^=1; assert(!theron_v1_syscard_cd_stage_bank(&b));
    }
    b.mpr[3]=0x88; b.mpr[4]=0x89; b.mpr[5]=0x8a; b.mpr[6]=0x8b;
    assert(!theron_v1_syscard_cd_stage_bank(&b));
    b.mpr[3]=0x6d; b.mpr[4]=0x6e; b.mpr[5]=0x6f; b.mpr[6]=0x70;
    assert(!theron_v1_syscard_cd_stage_bank(&b));
    b.mpr[2]=0x81; b.mpr[3]=0x6c;
    assert(!theron_v1_syscard_cd_stage_bank(&b));
}
/* Scripted hardware status for the focused handoff check. */
static bool reset_io_read(void *ctx,uint32_t addr,uint8_t *v)
{
    (void)ctx;
    if (addr!=0x1ff800u) return false;
    *v=0x80; return true;
}
static bool reset_io_write(void *ctx,uint32_t addr,uint8_t v)
{
    (void)ctx;
    return addr==0x1ff801u && v==0x81;
}
/* Original Track 02 supplies the call bytes. The stack and arguments are
 * a focused caller fixture, not a captured machine state. */
static void reset_read(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)length); assert(raw);
    assert(fread(raw,1,(size_t)length,f)==(size_t)length && fgetc(f)==EOF);
    assert(!fclose(f) && theron_v1_track02_raw_bytes_match_md5(raw,(size_t)length,md5));
    bool jp=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN);
    size_t user=0x1ef800u+0x4090u;
    size_t sector=(jp ? 224u : 225u)+user/2048u;
    size_t pos=sector*2352u+16u+user%2048u;
    assert(pos+3u<=(size_t)length);
    memset(ram,0,sizeof ram); memset(cd,0,sizeof cd);
    assert(pos+30u<=(size_t)length);
    memcpy(cd+(0x80u-0x68u)*8192u+0x90u,raw+pos,30);
    free(raw);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,reset_io_read,reset_io_write,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus b;
    assert(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
    ram[0xf8]=1; ram[0xff]=1; ram[0xfa]=0; ram[0xfb]=0x38;
    ram[0x1fe]=0x92; ram[0x1ff]=0x40;
    TheronV1ColdCpu c={.pc=0xe009,.sp=0xfd};
    unsigned cycles=0;
    assert(theron_v1_syscard_cd_reset_context(&b,c.sp,0));
    for (unsigned i=0;i<8;i++) {
        b.mpr[i]^=1;
        assert(!theron_v1_syscard_cd_reset_context(&b,c.sp,0));
        b.mpr[i]^=1;
    }
    ram[0x1fe]^=1;
    assert(theron_v1_syscard_cd_init_step(&b,&c,&cycles)==THERON_CD_INIT_INVALID);
    ram[0x1fe]^=1;
    size_t op=(0x80u-0x68u)*8192u+0x91u;
    cd[op]^=1;
    assert(theron_v1_syscard_cd_init_step(&b,&c,&cycles)==THERON_CD_INIT_INVALID);
    cd[op]^=1;
    TheronV1CdInitResult init=THERON_CD_INIT_STEP;
    for (unsigned i=0;i<256 && init==THERON_CD_INIT_STEP;i++)
        init=theron_v1_syscard_cd_init_step(&b,&c,&cycles);
    assert(init==THERON_CD_INIT_READY && c.pc==0xf104);
    TheronV1CdCommandResult command=THERON_CD_COMMAND_STEP;
    for (unsigned i=0;i<256 && command==THERON_CD_COMMAND_STEP;i++)
        command=theron_v1_syscard_cd_command_step(&b,&c,&cycles);
    assert(command==THERON_CD_COMMAND_READY && c.pc==0xec1d);
    TheronV1CdReadPrefixResult prefix=THERON_CD_READ_PREFIX_STEP;
    for (unsigned i=0;i<256 && prefix==THERON_CD_READ_PREFIX_STEP;i++)
        prefix=theron_v1_syscard_cd_read_prefix_step(&b,&c,&cycles);
    assert(prefix==THERON_CD_READ_PREFIX_HARDWARE && c.pc==0xe900 &&
        c.sp==0xfb && ram[0x1fc]==0x50 && ram[0x1fd]==0xec &&
        ram[0x1fe]==0x92 && ram[0x1ff]==0x40 &&
        ram[0xf8]==0 && ram[0xf9]==8 && ram[0x280]==1 && ram[0x250]==1);
    TheronV1CdHwPrefixResult hw=THERON_CD_HW_PREFIX_STEP;
    for (unsigned i=0;i<32 && hw==THERON_CD_HW_PREFIX_STEP;i++)
        hw=theron_v1_syscard_cd_hw_prefix_step(&b,&c,&cycles);
    assert(hw==THERON_CD_HW_PREFIX_BOUNDARY && c.pc==0xe913);
    /* $E908 is the hardware handoff; check its caller via handshake too. */
    c.pc=0xe908;
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&cycles)==THERON_CD_HANDSHAKE_BOUNDARY &&
        c.pc==0xe908);
    ram[0x1fe]^=1;
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&cycles)==THERON_CD_HANDSHAKE_INVALID);
    ram[0x1fe]^=1;
    /* Exercise the post-read caller on original bytes. The returned CPU
     * registers and work RAM here are a focused test fixture. */
    c=(TheronV1ColdCpu){.pc=0x4093,.sp=0xff,.a=1};
    assert(theron_v1_native_stage_call_step(&b,&c,&cycles) && c.pc==0x4095 &&
        cycles==2 && (c.p&3u)==1);
    assert(theron_v1_native_stage_call_step(&b,&c,&cycles) && c.pc==0x407e && cycles==4);
    memset(ram+0x700,0xaa,0x1100);
    ram[0x78a]=0x31; ram[0x78b]=0x42; ram[0x78c]=0xff; ram[0x1800]=0x5a;
    c=(TheronV1ColdCpu){.pc=0x4093,.sp=0xff,.a=0,.p=0x40};
    size_t op2=(0x80u-0x68u)*8192u+0xa5u;
    cd[op2]^=1;
    TheronV1ColdCpu before=c;
    assert(!theron_v1_native_stage_call_step(&b,&c,&cycles) && !memcmp(&c,&before,sizeof c));
    cd[op2]^=1;
    const uint16_t pcs[]={0x4095,0x4097,0x409a,0x409d,0x40a0,0x40a1,0x40a4,0x40ab,0x3800};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        assert(theron_v1_native_loaded_entry_step(&b,&c,&cycles)==THERON_LOADED_ENTRY_STEP &&
            c.pc==pcs[i]);
        if (c.pc==0x40ab) assert(cycles==17+6*0x1100 && c.sp==0xff &&
            c.a==0x31 && c.x==0x42 && c.y==0 && (c.p&0x82u)==2);
    }
    assert(cycles==4 && c.sp==0xff && ram[0x6ff]==0 && ram[0x1800]==0x5a);
    for (unsigned i=0x700;i<0x1800;i++) assert(ram[i]==0);
}
int main(void) {
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (jp) reset_read(jp,THERON_TRACK02_MD5_JP_BIN);
    if (us) reset_read(us,THERON_TRACK02_MD5_US_BIN);
    stage_banks(); run(false); run(true); puts("CD initialization source passed"); }
