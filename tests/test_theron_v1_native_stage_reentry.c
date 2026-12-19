#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_syscard_ad_stop.h"
#include "theron_v1_syscard_cdda_fade.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t mask,ad,fader; unsigned fades; } StopIo;
static bool read_io(void *ctx,uint32_t a,uint8_t *v)
{
    StopIo *io=ctx;
    if (a==0x1ff802u) *v=io->mask;
    else if (a==0x1ff80du) *v=io->ad;
    else return false;
    return true;
}
static bool write_io(void *ctx,uint32_t a,uint8_t v)
{
    StopIo *io=ctx;
    if (a==0x1ff802u) io->mask=v;
    else if (a==0x1ff80du) io->ad=v;
    else if (a==0x1ff80fu) { io->fader=v; ++io->fades; }
    else return false;
    return true;
}

/* Original Track 02 bytes, mapped as in the live $4319 indirect call.
 * The $432A frame is constructed from the captured trampoline. */
static void test_stage_reentry(const uint8_t *raw,size_t size,const char *md5)
{
    bool jp=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN);
    assert(jp || !strcmp(md5,THERON_TRACK02_MD5_US_BIN));
    assert(theron_v1_track02_raw_bytes_match_md5(raw,size,md5));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    const uint16_t addresses[]={0x61c4,0x401e,0x40ae,0x4b2d};
    const unsigned lengths[]={3,44,9,15};
    for (unsigned j=0;j<4;j++) {
        unsigned a=addresses[j];
        size_t user=0x1ef800u+a;
        size_t sector=(jp ? 224u : 225u)+user/2048u;
        size_t pos=sector*2352u+16u+user%2048u;
        size_t dst=((j ? 0x80u : 0x81u)-0x68u)*8192u+(a&8191u);
        assert(pos+lengths[j]<=size && user%2048u+lengths[j]<=2048u);
        memcpy(cd+dst,raw+pos,lengths[j]);
    }
    StopIo io={.mask=0x7f,.ad=0x7f};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fc]=0x2a; ram[0x1fd]=0x43;
    ram[0x1fe]=0x60; ram[0x1ff]=0xac;
    TheronV1ColdCpu initial={.pc=0x61c4,.sp=0xfb,.a=0x2a,.x=0xc4,.y=2,.p=0};
    TheronV1ColdCpu c=initial;
    unsigned cycles=0;
    ram[0x1fc]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(c.pc==initial.pc && c.sp==initial.sp);
    ram[0x1fc]^=1u;
    size_t dst=(0x81u-0x68u)*8192u+(0x61c4u&8191u);
    cd[dst]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[dst]^=1u;
    bus.mpr[3]=0x82;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    bus.mpr[3]=0x81;
    const uint16_t next[]={0x401e,0x401f,0xe042};
    const unsigned clocks[]={4,2,7};
    for (unsigned i=0;i<3;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[i] && cycles==clocks[i]);
        assert(c.a==initial.a && c.x==initial.x && c.y==initial.y && c.p==initial.p);
    }
    assert(c.sp==0xf9 && ram[0x1fa]==0x21 && ram[0x1fb]==0x40 &&
        ram[0x1fc]==0x2a && ram[0x1fd]==0x43);
    /* Execute the real stop and fade services before checking the pause
     * caller. No CD transport state is fabricated for the pause itself. */
    TheronV1AdStopResult stop=THERON_AD_STOP_STEP;
    for (unsigned i=0;i<16 && stop==THERON_AD_STOP_STEP;i++)
        stop=theron_v1_syscard_ad_stop_step(&bus,&c,&cycles);
    assert(stop==THERON_AD_STOP_RETURN && c.pc==0x4022 && c.sp==0xfb);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x4023 && c.a==0 && cycles==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0xe02d && c.sp==0xf9 && ram[0x1fa]==0x25 && ram[0x1fb]==0x40);
    TheronV1CddaFadeResult fade=THERON_CDDA_FADE_STEP;
    for (unsigned i=0;i<8 && fade==THERON_CDDA_FADE_STEP;i++)
        fade=theron_v1_syscard_cdda_fade_step(&bus,&c,&cycles);
    assert(fade==THERON_CDDA_FADE_RETURN && c.pc==0x4026 && c.sp==0xfb);
    assert(io.fades==1 && io.fader==0);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0xe018 && c.sp==0xf9 && cycles==7);
    assert(theron_v1_syscard_cdda_pause_caller(&bus,c.sp,0));
    ram[0x1fc]^=1u;
    assert(!theron_v1_syscard_cdda_pause_caller(&bus,c.sp,0));
    ram[0x1fc]^=1u;
    /* Resume at the caller after the external CD_PAUSE returns. */
    c.pc=0x4029; c.sp=0xfb;
    ram[0xfc]=ram[0xfd]=ram[0xfe]=0xff;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x40ae && c.sp==0xf9 && cycles==7 &&
        ram[0x1fa]==0x2b && ram[0x1fb]==0x40);
    const uint16_t pcs[]={0x40b0,0x40b2,0x40b4,0x40b6,0x402c,0xe00c};
    const unsigned clocks2[]={2,4,4,4,7,7};
    for (unsigned i=0;i<6;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks2[i]);
    }
    assert(ram[0xfe]==2 && !ram[0xfd] && !ram[0xfc] &&
        c.sp==0xf9 && ram[0x1fa]==0x2e && ram[0x1fb]==0x40);
    /* The external seek returns to $402F. The old $432A frame is
     * present until TXS abandons it. Check the original bytes and guards. */
    c.pc=0x402f; c.sp=0xfb; c.p=3; c.x=0; c.a=0;
    ram[0x1fc]=0x2a; ram[0x1fd]=0x43;
    ram[0x1fe]=0x60; ram[0x1ff]=0xac;
    TheronV1ColdCpu before=c;
    ram[0x1fc]^=1u;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    assert(!memcmp(&c,&before,sizeof c));
    ram[0x1fc]^=1u;
    bus.mpr[3]=0x82;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    bus.mpr[3]=0x81;
    size_t code_index=(0x80u-0x68u)*8192u+(0x402fu&8191u);
    cd[code_index]^=1u;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    cd[code_index]^=1u;
    const uint16_t reset_pcs[]={0x4030,0x4032,0x4034,0x4035,
        0x4036,0x4038,0x403a,0xe0d8};
    const unsigned reset_cycles[]={2,4,2,2,2,2,4,7};
    for (unsigned i=0;i<8;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==reset_pcs[i] && cycles==reset_cycles[i]);
        if (i==0) assert(c.p&4u);
        if (i==1) assert(!ram[0xf5]);
        if (i==2) assert(c.x==0xff && (c.p&0x80u));
        if (i==3) assert(c.sp==0xff);
        if (i==4) assert(!(c.p&4u));
        if (i==6) assert(c.a==0x10 && ram[0xff]==0x10);
    }
    assert(c.sp==0xfd && ram[0x1ff]==0x40 && ram[0x1fe]==0x3c);
    /* Model only the external service's return, retaining the actual
     * stack bytes from the JSR. The next call must use its own frame. */
    c.pc=0x403d; c.sp=0xff;
    before=c;
    bus.mpr[3]=0x82;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    bus.mpr[3]=0x81;
    c.sp=0xfe;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    c=before;
    size_t suffix=(0x80u-0x68u)*8192u+(0x4041u&8191u);
    cd[suffix]^=1u;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    assert(!memcmp(&c,&before,sizeof c));
    cd[suffix]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x403f && c.a==1 && cycles==2 && !(c.p&0x82u));
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x4041 && ram[0xff]==1 && cycles==4);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0xe0d8 && c.sp==0xfd && cycles==7 &&
        ram[0x1fe]==0x43 && ram[0x1ff]==0x40);
    c.pc=0x4044; c.sp=0xff;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x4b2d && c.sp==0xfd && cycles==7 &&
        ram[0x1fe]==0x46 && ram[0x1ff]==0x40);
    /* The startup caller shares the delay body with the stage loop, but
     * has no stage-root frame. Reject a changed caller or delay byte. */
    before=c;
    ram[0x1fe]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c));
    ram[0x1fe]^=1u;
    size_t delay=(0x80u-0x68u)*8192u+(0x4b2du&8191u);
    cd[delay]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    cd[delay]^=1u;
    bus.mpr[2]=0x82;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    bus.mpr[2]=0x80;
    /* Execute the entire source delay. The original loop counts 255
     * iterations of 255 decrements. No IRQ is delivered in this test. */
    uint8_t saved_a=c.a,saved_x=c.x;
    unsigned long elapsed=0,steps=0;
    while (c.pc!=0x4047 && steps<200000u) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        elapsed+=cycles; ++steps;
    }
    assert(c.pc==0x4047 && c.sp==0xff && c.a==saved_a && c.x==saved_x);
    assert(steps==130821u && elapsed==391701u);
    free(cd); free(ram);
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
                         getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned tested=0;
    for (unsigned i=0;i<2;i++) {
        if (!paths[i]) continue;
        FILE *f=fopen(paths[i],"rb"); assert(f && !fseek(f,0,SEEK_END));
        long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
        uint8_t *raw=malloc((size_t)length); assert(raw);
        assert(fread(raw,1,(size_t)length,f)==(size_t)length && fgetc(f)==EOF);
        fclose(f);
        test_stage_reentry(raw,(size_t)length,ids[i]);
        free(raw); ++tested;
    }
    if (!tested) return 77;
    puts("PASS: original Theron stage reentry");
    return 0;
}
