#include "theron_v1_syscard_ad_trans.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Instruction-boundary fixture for the authenticated $36BC call. The live
 * frontend tests separately exercise actual CD sectors and ADPCM DMA. */
static uint8_t ram[8192], cd[32*8192], backup[2048], io[8192];
static bool rd(void *ctx,uint32_t a,uint8_t *v)
{
    (void)ctx;
    if (a<0x1ff800u || a>=0x200000u) return false;
    *v=io[a-0x1ff800u]; return true;
}
static bool wr(void *ctx,uint32_t a,uint8_t v)
{
    (void)ctx;
    if (a<0x1ff800u || a>=0x200000u) return false;
    io[a-0x1ff800u]=v; return true;
}
static void setup(TheronV1SceneColdMappedBus *b)
{
    memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(io,0,sizeof io);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,rd,wr,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x79,0x7a,0x7b,0};
    assert(theron_v1_scene_cold_bus_bind(b,&storage,mpr,false));
    /* Original game JSR $E033 and the saved caller frames. */
    ram[0x16bc]=0x20; ram[0x16bd]=0x33; ram[0x16be]=0xe0;
    const uint8_t stack[]={0xbe,0x36,0x41,0x31,0x80,0x04,0x17,0x31,
        0x64,0x4f,0xb1,0x49};
    memcpy(ram+0x1ec,stack,sizeof stack);
    ram[0xf8]=5; ram[0xfa]=0; ram[0xfb]=0x20;
    ram[0xfc]=0x12; ram[0xfd]=0x34; ram[0xfe]=0x56;
}

/* $4297/$429A save the stream pointer, in high/low stack order, after
 * $42BC/$429C. The pointer is data and can vary across iterations. */
static void test_outer_context(void)
{
    TheronV1SceneColdMappedBus b;
    setup(&b);
    const uint8_t mixed[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    memcpy(b.mpr,mixed,sizeof mixed);
    ram[0x1ec+12]=0xbc; ram[0x1ec+13]=0x42;
    ram[0x1ec+14]=0x9c; ram[0x1ec+15]=0x42;
    const uint16_t pointers[]={0x604d,0x614d,0x60a2,0x7f01};
    for (unsigned i=0;i<sizeof pointers/sizeof pointers[0];++i) {
        /* PHA $1C followed by PHA $1D puts the high byte on top. */
        ram[0x1ec+16]=(uint8_t)(pointers[i]>>8);
        ram[0x1ec+17]=(uint8_t)pointers[i];
        assert(theron_v1_syscard_ad_outer(&b,0xeb,0));
    }
    const unsigned frame_offsets[]={0,2,6,8,10,12,14};
    for (unsigned i=0;i<sizeof frame_offsets/sizeof frame_offsets[0];++i) {
        for (unsigned j=0;j<2;++j) {
            unsigned off=0x1ec+frame_offsets[i]+j;
            ram[off]^=1;
            assert(!theron_v1_syscard_ad_outer(&b,0xeb,0));
            ram[off]^=1;
        }
    }
    for (unsigned i=2;i<=6;++i) {
        b.mpr[i]^=1;
        assert(!theron_v1_syscard_ad_outer(&b,0xeb,0));
        b.mpr[i]^=1;
    }
    ram[0x16bd]^=1;
    assert(!theron_v1_syscard_ad_outer(&b,0xeb,0));
    ram[0x16bd]^=1;
    /* Existing alternate mixed and contiguous stage mappings still work. */
    b.mpr[4]=0x79; b.mpr[5]=0x7a; b.mpr[6]=0x7b;
    assert(theron_v1_syscard_ad_outer(&b,0xeb,0));
    for (unsigned first=0x6c;first<=0x84;first+=4) {
        for (unsigned j=0;j<4;++j) b.mpr[3+j]=(uint8_t)(first+j);
        assert(theron_v1_syscard_ad_outer(&b,0xeb,0));
    }
}

static void run(void)
{
    TheronV1SceneColdMappedBus b; setup(&b);
    TheronV1ColdCpu c={.pc=0xe033,.sp=0xeb,.p=0,.a=0x20,.x=0,.y=4};
    TheronV1ColdCpu old=c; unsigned n=0;
    ram[0x1ec]^=1;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_INVALID);
    assert(!memcmp(&c,&old,sizeof c)); ram[0x1ec]^=1;
    for (unsigned i=0;i<1000 && c.pc!=0xe900;i++) {
        assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
        assert(n && n<=8);
    }
    assert(c.pc==0xe900 && ram[0x224c - 0x2000]==8);
    assert(ram[0x224d - 0x2000]==0x12 && ram[0x224e - 0x2000]==0x34 &&
        ram[0x224f - 0x2000]==0x56 && ram[0x2250 - 0x2000]==5);
    assert(io[8]==0 && io[9]==0x20);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    /* Observe the actual DMA flag and poll without manufacturing a reply. */
    c.pc=0xf3cb; c.sp=0xeb;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP && io[11]==2);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP && c.pc==0xf3d6);
    c.pc=0xf3e3; c.a=0;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_RETURN);
    assert(c.pc==0x36bf && c.sp==0xed);
    setup(&b); io[11]=1;
    c=(TheronV1ColdCpu){.pc=0xe033,.sp=0xeb};
    for (unsigned i=0;i<8;i++) {
        TheronV1AdTransResult r=theron_v1_syscard_ad_trans_step(&b,&c,&n);
        if (r==THERON_AD_TRANS_RETURN) break;
        assert(r==THERON_AD_TRANS_STEP);
    }
    assert(c.pc==0x36bf && c.a==4);
}
static void reset_caller(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)length); assert(raw);
    assert(fread(raw,1,(size_t)length,f)==(size_t)length && fgetc(f)==EOF);
    assert(!fclose(f) && theron_v1_track02_raw_bytes_match_md5(raw,(size_t)length,md5));
    size_t pos=((jp ? 224u : 225u)+2u)*2352u+16u+0x39u;
    assert(pos+3u<=(size_t)length);
    TheronV1SceneColdMappedBus b; setup(&b);
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    memcpy(b.mpr,mpr,sizeof mpr);
    memcpy(ram+0x1839,raw+pos,3);
    memcpy(ram+0x1854,raw+pos+0x1b,3); free(raw);
    ram[0x1fc]=0x3b; ram[0x1fd]=0x38;
    ram[0xf8]=0x10; ram[0xff]=0;
    TheronV1ColdCpu c={.pc=0xe033,.sp=0xfb,.a=0x68,.x=3,.y=0x0f};
    TheronV1ColdCpu before=c; unsigned n=0;
    ram[0x183a]^=1;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_INVALID &&
        !memcmp(&c,&before,sizeof c));
    ram[0x183a]^=1;
    for (unsigned i=0;i<1000 && c.pc!=0xe900;i++)
        assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(c.pc==0xe900 && ram[0x24c]==8 && ram[0x250]==0x10);
    /* A busy controller returns directly to the same original caller. */
    c=before; io[11]=1;
    for (unsigned i=0;i<8;i++) {
        TheronV1AdTransResult r=theron_v1_syscard_ad_trans_step(&b,&c,&n);
        if (r==THERON_AD_TRANS_RETURN) break;
        assert(r==THERON_AD_TRANS_STEP);
    }
    assert(c.pc==0x383c && c.sp==0xfd && c.a==4);
    /* The second descriptor has a distinct original JSR and return frame. */
    ram[0x1fc]=0x56; ram[0x1fd]=0x38;
    ram[0xfe]=0x13; ram[0xfb]=0x80;
    c=before; io[11]=0;
    ram[0x1855]^=1;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_INVALID &&
        !memcmp(&c,&before,sizeof c));
    ram[0x1855]^=1;
    for (unsigned i=0;i<1000 && c.pc!=0xe900;i++)
        assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(c.pc==0xe900);
    c=before; io[11]=1;
    for (unsigned i=0;i<8;i++) {
        TheronV1AdTransResult r=theron_v1_syscard_ad_trans_step(&b,&c,&n);
        if (r==THERON_AD_TRANS_RETURN) break;
        assert(r==THERON_AD_TRANS_STEP);
    }
    assert(c.pc==0x3857 && c.sp==0xfd && c.a==4);
}
int main(void) {
    test_outer_context(); run();
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (jp) reset_caller(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) reset_caller(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("AD_TRANS source boundaries passed");
}
