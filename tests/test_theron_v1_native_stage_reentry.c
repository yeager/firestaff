#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_syscard_ad_stop.h"
#include "theron_v1_syscard_cdda_fade.h"
#include "theron_v1_syscard_cdda_pause_prefix.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t mask,ad,fader;
    unsigned fades,video_writes,clear_writes;
    bool check_clear,capture_video,alternate_cd_signature,capture_ad_init;
    bool check_stage3_clear;
    unsigned captured,vce_writes,stage3_writes;
    uint32_t ports[128];
    uint8_t values[128];
} StopIo;
static bool read_io(void *ctx,uint32_t a,uint8_t *v)
{
    StopIo *io=ctx;
    if (a==0x1ff8c5u && io->alternate_cd_signature) *v=0;
    else if (a==0x1ff8c5u || a==0x1ff8c1u) *v=0xaa;
    else if (a==0x1ff8c6u || a==0x1ff8c2u) *v=0x55;
    else if (a==0x1ff8c7u || a==0x1ff8c3u) *v=3;
    else if (a==0x1ff802u) *v=io->mask;
    else if (a==0x1ff80du) *v=io->ad;
    else return false;
    return true;
}
static bool write_io(void *ctx,uint32_t a,uint8_t v)
{
    StopIo *io=ctx;
    if (io->check_stage3_clear) {
        unsigned i=io->stage3_writes++;
        uint32_t port;
        uint8_t expected=0;
        if (i<2) port=0x1fe402u+i;
        else if (i<34) port=0x1fe404u+((i-2u)&1u);
        else if (i<38) {
            static const uint32_t ports[]={0x1fe000u,0x1fe002u,0x1fe003u,0x1fe000u};
            port=ports[i-34u]; expected=i==37 ? 2 : 0;
        } else {
            assert(i<38u+65536u); port=0x1fe002u+((i-38u)&1u);
        }
        assert(a==port && v==expected);
    }
    else if (io->capture_ad_init) {
        assert(io->captured<128);
        io->ports[io->captured]=a;
        io->values[io->captured++]=v;
        if (a==0x1ff802u) io->mask=v;
        if (a==0x1ff80du) io->ad=v;
    }
    else if (io->capture_video && a==0x1ff401u) {
        assert(io->captured<128);
        io->ports[io->captured]=a;
        io->values[io->captured++]=v;
    }
    else if (io->capture_video && a==0x1fe400u) {
        ++io->vce_writes;
    }
    else if (io->capture_video && a>=0x1fe000u && a<=0x1fe003u) {
        assert(io->captured<128);
        io->ports[io->captured]=a;
        io->values[io->captured++]=v;
    }
    else if (io->check_clear && (a==0x1fe000u || a==0x1fe002u || a==0x1fe003u)) {
        unsigned i=io->clear_writes++;
        const unsigned words=120u*256u;
        uint32_t port;
        uint8_t value;
        if (i<4u) {
            static const uint32_t ports[]={0x1fe000u,0x1fe002u,0x1fe003u,0x1fe000u};
            static const uint8_t values[]={0,0,8,2};
            port=ports[i]; value=values[i];
        } else if (i<4u+2u*words) {
            port=(i&1u) ? 0x1fe003u : 0x1fe002u; value=0;
        } else if (i==4u+2u*words) {
            port=0x1fe000u; value=5;
        } else {
            assert(i==5u+2u*words); port=0x1fe002u; value=0x15;
        }
        assert(a==port && v==value);
    }
    else if (a==0x1ff802u) io->mask=v;
    else if (a==0x1ff80du) io->ad=v;
    else if (a==0x1ff80fu) { io->fader=v; ++io->fades; }
    else if (a==0x1fe000u && v==9 && io->video_writes==0) ++io->video_writes;
    else if (a==0x1fe002u && v==0x70 && io->video_writes==1) ++io->video_writes;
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
    const uint16_t addresses[]={0x61c4,0x401e,0x40ae,0x4b2d,0x4000,0x4b73};
    const unsigned lengths[]={3,117,9,15,20,35};
    for (unsigned j=0;j<6;j++) {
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
    static uint8_t system_rom[262144];
    bool have_rom=false;
    const char *rom_path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (rom_path) {
        FILE *rom=fopen(rom_path,"rb"); assert(rom);
        assert(!fseek(rom,512,SEEK_SET) && fread(system_rom,1,sizeof system_rom,rom)==sizeof system_rom);
        assert(fgetc(rom)==EOF && !fclose(rom));
        storage.system_rom=system_rom; storage.rom_size=sizeof system_rom; have_rom=true;
    }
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
    /* $4B2D returns to $4047. Model the port-clear return only;
     * validate the subsequent System Card call independently. */
    c.pc=0x4047; c.sp=0xff;
    before=c;
    size_t caller_code=(0x80u-0x68u)*8192u+(0x4047u&8191u);
    cd[caller_code]^=1u;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    assert(!memcmp(&c,&before,sizeof c));
    cd[caller_code]^=1u;
    bus.mpr[3]=0x82;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    bus.mpr[3]=0x81;
    c.sp=0xfe;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    c=before;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x4b73 && c.sp==0xfd && cycles==7 &&
        ram[0x1fe]==0x49 && ram[0x1ff]==0x40);
    /* Execute the original clear routine and check every VDC port write. */
    c.x=2; ram[0xf3]=0xd5; io.check_clear=true;
    unsigned clear_steps=0;
    while (c.pc!=0x404a && clear_steps++<200000u)
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x404a && c.sp==0xff && c.x==0 && c.y==0 &&
        !(c.p&4u) && ram[0xf3]==0x15 && io.clear_writes==6u+2u*120u*256u);
    io.check_clear=false;
    c.pc=0x404a; c.sp=0xff; c.a=0xff;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x404c && c.a==0 && (c.p&2u) && !(c.p&0x80u) && cycles==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0xe06c && c.sp==0xfd && cycles==7 &&
        ram[0x1fe]==0x4e && ram[0x1ff]==0x40);
    /* Execute the video service with the authentic caller bytes and
     * verify the two VDC writes and their extra bus cycles. */
    ram[0x242]=0xff;
    for (unsigned i=0;i<32 && c.pc!=0x404f;i++) {
        uint16_t pc=c.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"video call stopped at %04x sp=%02x\n",pc,c.sp);
        assert(r==THERON_LOADED_ENTRY_STEP);
        if (pc==0xe288 || pc==0xe28e) assert(cycles==6);
    }
    assert(c.pc==0x404f && c.sp==0xff && ram[0x242]==0x70 &&
        ram[0xf7]==9 && io.video_writes==2);
    /* The video call returns to the geometry argument setup. */
    before=c;
    size_t geometry=(0x80u-0x68u)*8192u+(0x4055u&8191u);
    cd[geometry]^=1u;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    assert(!memcmp(&c,&before,sizeof c));
    cd[geometry]^=1u;
    bus.mpr[4]=0x84;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    bus.mpr[4]=0x69;
    c.sp=0xfe;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles));
    c=before;
    const uint16_t geo_pc[]={0x4051,0x4053,0x4055,0xe06f};
    const unsigned geo_cycles[]={2,2,2,7};
    for (unsigned i=0;i<4;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==geo_pc[i] && cycles==geo_cycles[i]);
    }
    assert(c.a==0 && c.x==0x20 && c.y==0x1e && c.sp==0xfd &&
        ram[0x1fe]==0x57 && ram[0x1ff]==0x40);
    if (have_rom) {
        system_rom[0x6f]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        system_rom[0x6f]^=1u;
    }
    io.capture_video=true;
    for (unsigned i=0;i<1000 && c.pc!=0x4058;i++) {
        uint16_t pc=c.pc;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        if (pc==0xe288 || pc==0xe28e || pc==0xe345 || pc==0xe358 ||
            pc==0xe35f || pc==0xe362 || pc==0xe36b || pc==0xe374 ||
            pc==0xe37e) assert(cycles==6);
    }
    assert(c.pc==0x4058 && c.sp==0xff && ram[0x245]==0x20 &&
        ram[0x246]==0x1e && io.vce_writes==1);
    if (have_rom) {
        system_rom[0x78]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        system_rom[0x78]^=1u;
    }
    io.captured=0;
    for (unsigned i=0;i<200 && c.pc!=0x4066;i++) {
        uint16_t pc=c.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&cycles);
        if (r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"video control stopped at %04x sp=%02x\n",pc,c.sp);
        assert(r==THERON_LOADED_ENTRY_STEP);
        if (pc==0xe3ac || pc==0xe3b1 || pc==0xe3d9 || pc==0xe3de ||
            pc==0xe401 || pc==0xe407) assert(cycles==6);
    }
    static const uint32_t ports[]={0x1fe000,0x1fe003,0x1fe000,0x1fe002,0x1fe000,0x1fe002};
    assert(c.pc==0x4066 && c.sp==0xff && io.captured==6);
    assert(!memcmp(io.ports,ports,sizeof ports) && io.values[0]==5 &&
        io.values[2]==5 && io.values[4]==15 && io.values[5]==0x10);
    io.captured=0;
    if (have_rom) {
        system_rom[0x28e]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        system_rom[0x28e]^=1u;
    }
    for (unsigned i=0;i<100 && c.pc!=0x406a;i++) {
        uint16_t pc=c.pc;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        if (pc==0xe288 || pc==0xe28e) assert(cycles==6);
    }
    assert(c.pc==0x406a && c.sp==0xff && io.captured==2 && c.a==0);
    for (unsigned i=0;i<8;i++) ram[0x20c+i]=0xa5;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x406d && !ram[0x20c] && cycles==5);
    before=c;
    size_t block_code=(0x80u-0x68u)*8192u+(0x406du&8191u);
    cd[block_code]^=1u;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles) && !memcmp(&c,&before,sizeof c));
    cd[block_code]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x4074 && cycles==59 && c.sp==before.sp && c.a==before.a &&
        c.x==before.x && c.y==before.y && c.p==before.p);
    for (unsigned i=0;i<8;i++) assert(!ram[0x20c+i]);
    assert(ram[0x1ff]==before.y && ram[0x1fe]==before.a && ram[0x1fd]==before.x);
    io.captured=0; ram[0xf5]=0; ram[0xf3]&=(uint8_t)~8u;
    unsigned polls=0;
    for (unsigned i=0;i<200 && c.pc!=0x4077;i++) {
        uint16_t pc=c.pc;
        if (pc==0xe3c4 && ++polls==3) ++ram[0x241];
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        if (pc==0xe3d9 || pc==0xe3de) assert(cycles==6);
    }
    assert(c.pc==0x4077 && c.sp==0xff && polls>=3 && io.captured==2);
    io.capture_video=false;
    /* Copy live RAM, then initialize the source CD_READ arguments. */
    c.a=0x87; c.x=0x42; c.y=0x19; c.p=0x81;
    uint8_t expected[128];
    /* Use original Track 02 bytes as the transfer payload. */
    size_t payload_user=0x1ef800u+0x4000u;
    size_t payload_sector=(jp ? 224u : 225u)+payload_user/2048u;
    size_t payload_pos=payload_sector*2352u+16u+payload_user%2048u;
    assert(payload_pos+sizeof expected<=size);
    memcpy(expected,raw+payload_pos,sizeof expected);
    memcpy(ram+0x700,expected,sizeof expected);
    before=c;
    block_code=(0x80u-0x68u)*8192u+(0x4077u&8191u);
    cd[block_code]^=1u;
    assert(!theron_v1_native_stage_call_step(&bus,&c,&cycles) && !memcmp(&c,&before,sizeof c));
    cd[block_code]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x407e && cycles==785 && c.sp==before.sp && c.a==before.a &&
        c.x==before.x && c.y==before.y && c.p==before.p && !memcmp(ram,expected,128));
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x40ae && c.sp==0xfd && cycles==8 &&
        ram[0x1fe]==0x7f && ram[0x1ff]==0x40);
    const uint16_t init_pc[]={0x40b0,0x40b2,0x40b4,0x40b6,0x4080};
    for (unsigned i=0;i<5;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==init_pc[i]);
    }
    assert(ram[0xfe]==2 && !ram[0xfd] && !ram[0xfc]);
    const uint16_t read_pc[]={0x4082,0x4084,0x4086,0x4088,0x408a,
        0x408c,0x408e,0x4090,0xe009};
    for (unsigned i=0;i<9;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==read_pc[i]);
    }
    assert(c.sp==0xfd && ram[0xf8]==1 && ram[0xff]==1 &&
        ram[0xfa]==0 && ram[0xfb]==0x38 && ram[0x1fe]==0x92 && ram[0x1ff]==0x40);

    /* $40AB jumps into the first sector of the second CD read. These
     * bytes come from the original Track 02 sector, not the $1EF800 overlay. */
    size_t startup_sector=jp ? 226u : 227u;
    size_t startup_pos=startup_sector*2352u+16u;
    assert(startup_pos+2048u<=size);
    memcpy(ram+0x1800,raw+startup_pos,2048);
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    c=(TheronV1ColdCpu){.pc=0x3800,.sp=0xff,.p=1,.a=0,.x=0x0f,.y=1};
    before=c;
    ram[0x1800]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1800]^=1u;
    bus.mpr[3]=0x82;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); bus.mpr[3]=0x81;
    const uint16_t startup_pc[]={0x3803,0x3804,0x3806,0x3807,0x3808,0x3809,0x3810,0x3817};
    const unsigned startup_clocks[]={5,3,2,2,3,3,17+6*0xdc,17+6*0x10fe};
    for (unsigned i=0;i<sizeof startup_pc/sizeof *startup_pc;i++) {
        if (c.pc==0x3804) {
            before=c; ram[0x1989]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1989]^=1u;
        }
        if (c.pc==0x3809) {
            before=c; ram[0x1fe]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
            memset(ram,0xa5,0xdc); memset(ram+0x702,0xa5,0x10fe);
        }
        uint8_t a=c.a,x=c.x,y=c.y,p=c.p;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==startup_pc[i] && cycles==startup_clocks[i]);
        if (i>=6) assert(c.a==a && c.x==x && c.y==y && c.p==p && c.sp==0xfd);
    }
    assert(c.sp==0xfd && c.a==0 && c.x==0xff && c.y==0x0f && c.p==0x81 &&
        ram[0x1989]==1 && ram[0x1ff]==0x0f && ram[0x1fe]==0);
    for (unsigned i=0;i<0xdc;i++) assert(ram[i]==ram[0x1985+(i&1u)]);
    for (unsigned i=0;i<0x10fe;i++) assert(ram[0x702+i]==ram[0x1985+(i&1u)]);
    assert(ram[0x1fd]==0x0f && ram[0x1fc]==0 && ram[0x1fb]==0xff);

    /* Continue the actual loaded stage-three prefix into its CD probe. */
    {
    static const uint16_t pcs[]={0x3817,0xe0de,0xfe92,0xfe95,0xfe97,0xfe99,
        0xfe9c,0xfe9e,0xfea0,0xfea3,0xfeba,0xfebd,0xfebe,0x381a,0x381c,0x381e};
    static const unsigned clocks[]={7,4,5,2,2,5,2,2,5,4,5,2,7,2,4,7};
    assert(c.pc==0x3817 && c.sp==0xfd && bus.mpr[4]==0x69);
    TheronV1ColdCpu start=c;
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        assert(c.pc==pcs[i]);
        if (c.pc==0xfe92) {
            before=c; ram[0x1fc]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1u;
        }
        if (have_rom && c.pc==0xe0de) {
            before=c; system_rom[0x1e92]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); system_rom[0x1e92]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==clocks[i]);
    }
    assert(c.pc==0xe030 && c.sp==0xfb && c.a==0x68 && c.x==3 &&
        !(c.p&1u) && ram[0]==0x68 && ram[0x1fc]==0x20 &&
        ram[0x1fd]==0x38 && ram[0x1fe]==0 && ram[0x1ff]==0x0f);
    /* The alternate CD signature takes $FEA5 and the SAX sequence. */
    io.alternate_cd_signature=true; c=start;
    static const uint16_t alternate[]={0x3817,0xe0de,0xfe92,0xfe95,0xfe97,
        0xfea5,0xfea8,0xfeaa,0xfeac,0xfeaf,0xfeb1,0xfeb3,0xfeb6,0xfeb7,
        0xfeb9,0xfeba,0xfebd,0xfebe,0x381a,0x381c,0x381e};
    for (unsigned i=0;i<sizeof alternate/sizeof *alternate;i++) {
        assert(c.pc==alternate[i]);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    }
    assert(c.pc==0xe030 && c.sp==0xfb && c.a==0x68 && c.x==0x83 &&
        !(c.p&1u) && ram[0]==0x68);
    io.alternate_cd_signature=false;
    }


    /* The preceding probe executes the actual JSR $E030. */
    assert(c.pc==0xe030 && c.sp==0xfb);
    io.mask=0x7f; io.ad=0xff; io.captured=0; io.capture_ad_init=true;
    before=c; ram[0x1fc]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1u;
    if (have_rom) {
        /* $F38A loads $6F and $F38C clears those IRQ enables with TRB. */
        static const uint8_t ad_mask_code[]={0xa9,0x6f,0x1c,0x02,0x18};
        assert(!memcmp(system_rom+0x138a,ad_mask_code,sizeof ad_mask_code));
        system_rom[0x137f]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); system_rom[0x137f]^=1u;
    }
    const uint16_t ad_pc[]={0xf37f,0xf381,0xf384,0xf387,0xf38a,0xf38c,0xf38f,0xf392,0x3821};
    const unsigned ad_cycles[]={4,2,5,5,5,2,7,5,7};
    for (unsigned i=0;i<sizeof ad_pc/sizeof *ad_pc;i++) {
        if (c.pc==0xf38c) {
            /* TRB with only an unselected bit distinguishes result Z from
             * the original A/operand intersection. */
            TheronV1ColdCpu probe=c;
            io.capture_ad_init=false; io.mask=0x10;
            assert(theron_v1_native_loaded_entry_step(&bus,&probe,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(probe.pc==0xf38f && !(probe.p&2u) && io.mask==0x10 && cycles==7);
            io.mask=0x7f; io.capture_ad_init=true;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==ad_pc[i] && cycles==ad_cycles[i]);
    }
    static const uint32_t ad_ports[]={0x1ff80d,0x1ff80d,0x1ff80b,0x1ff802,0x1ff80e};
    static const uint8_t ad_values[]={0x80,0,0,0x10,0};
    assert(c.sp==0xfd && c.a==0x6f && c.x==0x83 && c.y==0x0f &&
        (c.p&0xc2u)==0x40u && io.captured==5 && io.mask==0x10 &&
        !memcmp(io.ports,ad_ports,sizeof ad_ports) &&
        !memcmp(io.values,ad_values,sizeof ad_values));
    io.capture_ad_init=false;

    /* Continue the actual E030 return into the first AD_TRANS descriptor. */
    {
    static const uint16_t pcs[]={0x3821,0x3823,0x3825,0x3827,0x3829,0x382b,
        0x382d,0x382f,0x3831,0x3833,0x3835,0x3837,0x3839};
    static const unsigned clocks[]={4,2,4,2,4,4,2,4,2,4,2,4,7};
    assert(c.pc==0x3821 && c.sp==0xfd);
    before=c; ram[0x1836]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1836]^=1u;
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        assert(c.pc==pcs[i]);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==clocks[i]);
    }
    assert(c.pc==0xe033 && c.sp==0xfb && c.a==0x10 &&
        ram[0xfc]==0 && ram[0xfd]==0 && ram[0xfe]==3 && ram[0xff]==0 &&
        ram[0xfa]==0 && ram[0xfb]==0 && ram[0xf8]==0x10 &&
        ram[0x1fc]==0x3b && ram[0x1fd]==0x38 && ram[0x1fe]==0 && ram[0x1ff]==0x0f);
    /* The AD_TRANS owner returns via the raw $383B frame. Its service
     * execution is tested separately; resume the caller at $383C. */
    c.sp+=2; c.pc=0x383c;
    static const uint16_t second_pc[]={0x383c,0x383e,0x3840,0x3842,0x3844,
        0x3846,0x3848,0x384a,0x384c,0x384e,0x3850,0x3852,0x3854};
    before=c; ram[0x184d]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x184d]^=1u;
    for (unsigned i=0;i<sizeof second_pc/sizeof *second_pc;i++) {
        assert(c.pc==second_pc[i]);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==(i==12 ? 7u : (i==0 || i==5) ? 4u :
            (i==2 || i==4 || i==7 || i==9 || i==11) ? 4u : 2u));
    }
    assert(c.pc==0xe033 && c.sp==0xfb && c.a==0x10 &&
        ram[0xfc]==0 && ram[0xfd]==0 && ram[0xfe]==0x13 && ram[0xff]==0 &&
        ram[0xfa]==0 && ram[0xfb]==0x80 && ram[0xf8]==0x10 &&
        ram[0x1fc]==0x56 && ram[0x1fd]==0x38 && ram[0x1fe]==0 && ram[0x1ff]==0x0f);
    /* Resume the verified $3856 frame. The AD_TRANS service itself is
     * covered by its own tests. */
    c.sp+=2; c.pc=0x3857;
    static const uint16_t backup_pc[]={0x3857,0x385e,0x3860,0x3862,0x3864,
        0x3866,0x3868,0x386a,0x386c,0x386e,0x3870,0x3872,0x3874,
        0x3876,0x3879,0x387c,0x387e,0x3881,0x3883};
    static const unsigned backup_cycles[]={17+6*0x86,2,4,2,4,2,4,2,4,2,4,2,4,
        5,5,4,5,4,7};
    before=c; ram[0x1883]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1883]^=1u;
    for (unsigned i=0;i<sizeof backup_pc/sizeof *backup_pc;i++) {
        assert(c.pc==backup_pc[i]);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==backup_cycles[i]);
        if (i==0) for (unsigned j=0;j<0x86;j++) assert(ram[0x67c+j]==ram[0x1987+(j&1u)]);
    }
    assert(c.pc==0xe04e && c.sp==0xfb && ram[0xf8]==0x90 && ram[0xf9]==0x39 &&
        ram[0xfa]==0x7c && ram[0xfb]==0x26 && ram[0xfc]==0x86 && ram[0xfd]==0 &&
        ram[0xfe]==ram[0x1989+ram[0x1989]] && ram[0xff]==ram[0x198c+ram[0x1989]] &&
        ram[0x1fc]==0x85 && ram[0x1fd]==0x38 && ram[0x1fe]==0 && ram[0x1ff]==0x0f);
    }
    /* $3883 enters BM_READ with the saved A/Y underneath its JSR frame.
     * Check admission against the live descriptor, then exercise both
     * source branches after the service's independently tested RTS. */
    {
    TheronV1BmPrefix prefix={0};
    assert(theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&c,false,THERON_CPU_CLOCK_LOW));
    TheronV1BmPrefix rejected={0};
    assert(!theron_v1_syscard_bm_prefix_begin(&rejected,&bus,&c,true,THERON_CPU_CLOCK_LOW));
    const unsigned corrupt[]={0x1fc,0x1fd,0x1883,0x1884,0x1885,0xfa,0xfb,0xfc,0xfd};
    for (unsigned i=0;i<sizeof corrupt/sizeof *corrupt;i++) {
        ram[corrupt[i]]^=1u;
        assert(!theron_v1_syscard_bm_prefix_begin(&rejected,&bus,&c,false,THERON_CPU_CLOCK_LOW));
        ram[corrupt[i]]^=1u;
    }
    bus.mpr[6]^=1u;
    assert(!theron_v1_syscard_bm_prefix_begin(&rejected,&bus,&c,false,THERON_CPU_CLOCK_LOW));
    bus.mpr[6]^=1u;
    c.sp+=2; c.pc=0x3886; c.a=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x3888 && cycles==2 && !(c.p&2u));
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x388a && cycles==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0xe000 && cycles==4 && c.sp==0xfd);
    c.pc=0x3886; c.a=0;
    const uint16_t pcs[]={0x3888,0x388d,0x3890,0x3892,0x3895,0x3896,0x3899,
        0x389c,0x389e,0x38a0,0x38a1,0x38a3,0x38a5,0x38a7,0x38a8,0x38aa,0x399c};
    const unsigned clocks[]={2,4,5,2,5,4,5,5,2,4,2,6,4,2,2,4,7};
    before=c; ram[0x1895]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1895]^=1u;
    uint8_t prior=ram[0x67c], saved_a=ram[0x1fe], saved_y=ram[0x1ff];
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
    }
    uint8_t merged=(uint8_t)((prior&0x80u)|saved_a);
    assert(ram[0x67c]==merged && ram[0x14]==0 && ram[0x15]==((merged&0x7fu)>>1));
    assert(c.sp==0xfc && ram[0x1fd]==0xac && ram[0x1fe]==0x38 &&
        ram[0x1ff]==saved_y);
    /* $38AA calls the original RAM mapper. Its four TAM writes must
     * remain visible before RTS, including the intermediate mappings. */
    {
    static const uint16_t next[]={0x399e,0x399f,0x39a1,0x39a2,
        0x39a4,0x39a5,0x39a7,0x38ad};
    static const unsigned clocks[]={5,2,5,2,5,2,5,7};
    c.a=0x68;
    before=c; ram[0x199c]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x199c]^=1u;
    for (unsigned i=0;i<sizeof next/sizeof *next;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[i] && cycles==clocks[i]);
    }
    assert(c.sp==0xfe && c.a==0x6b && bus.mpr[2]==0x68 &&
        bus.mpr[3]==0x69 && bus.mpr[4]==0x6a && bus.mpr[5]==0x6b &&
        bus.mpr[6]==0x6b);
    }
    /* Seven original inline windows follow the first CD descriptor.
     * Exercise caller and TAM steps; descriptor service is independently
     * covered. Resume at the next source return after each handoff. */
    {
    ram[0]=0x68;
    for (unsigned slot=1;slot<=7;slot++) {
        uint16_t start=(uint16_t)(0x38b6u+17u*(slot-1u));
        c.pc=start; c.sp=0xfe;
        const uint16_t pcs[]={start+2,start+3,start+5,0x399c,
            0x399e,0x399f,0x39a1,0x39a2,0x39a4,0x39a5,0x39a7,
            start+8,start+8,0x39e0};
        const unsigned clocks[]={2,2,4,7,5,2,5,2,5,2,5,7,0,7};
        for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
            if (i==12) continue;
            if (i==0) {
                before=c; ram[0x1800u+start-0x3800u]^=1u;
                assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&c,&before,sizeof c));
                ram[0x1800u+start-0x3800u]^=1u;
            }
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==pcs[i] && cycles==clocks[i]);
        }
        assert(c.sp==0xfc && bus.mpr[2]==0x68u+4u*slot &&
            bus.mpr[3]==bus.mpr[2]+1u && bus.mpr[4]==bus.mpr[2]+2u &&
            bus.mpr[5]==bus.mpr[2]+3u);
        assert(ram[0x1fd]==(uint8_t)(start+10u) &&
            ram[0x1fe]==(uint8_t)((start+10u)>>8));
    }
    }
    /* After the final descriptor, the source clears the VCE and VDC
     * registers and writes 32768 zero words through the VDC ports. */
    {
    c.pc=0x392d; c.sp=0xfe;
    before=c; ram[0x192d]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x192d]^=1u;
    io.check_stage3_clear=true; io.stage3_writes=0;
    unsigned steps=0; uint64_t clocks=0;
    while (c.pc!=0x3958u) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        clocks+=cycles; assert(++steps<200000u);
    }
    assert(io.stage3_writes==38u+65536u && (c.p&4u) && c.a==0 &&
        c.x==0 && c.y==0 && c.sp==0xfe);
    assert(steps==131404u && clocks==590660u);
    io.check_stage3_clear=false;
    }
    /* $3958 calls the System Card's RMB7 $F3 service. */
    {
    assert(c.pc==0x3958 && c.sp==0xfe);
    uint8_t flags=c.p;
    ram[0xf3]=0xff;
    if (have_rom) {
        before=c; system_rom[0x8d]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); system_rom[0x8d]^=1u;
    }
    const uint16_t pcs[]={0xe08d,0xe3e5,0xe3e7,0x395b};
    const unsigned clocks[]={7,4,7,7};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        if (c.pc==0xe3e5) {
            before=c; ram[0x1fd]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c) && ram[0xf3]==0xff);
            ram[0x1fd]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
    }
    assert(c.sp==0xfe && c.p==flags && ram[0xf3]==0x7f);
    }
    /* $395B waits for a VBlank counter change. Execute CLI, the nested
     * VDC setup, and the polling loop before advancing the IRQ counter. */
    {
    assert(c.pc==0x395b && c.sp==0xfe);
    ram[0xf5]=0; ram[0xf3]=0x40; ram[0x241]=0x23;
    io.capture_video=true; io.captured=0;
    const uint16_t pcs[]={0xe07b,0xe3b5,0xe3b8,0xe3b9,0xe3bc,0xe3cf,
        0xe3d1,0xe3d5,0xe3d7,0xe3d9,0xe3dc,0xe3de,0xe3e1,0xe3be,
        0xe3c1,0xe3c4,0xe3c1};
    const unsigned clocks[]={7,4,6,2,6,8,7,4,2,4,6,4,6,7,5,5,4};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
        if (c.pc==0xe3b9) assert(!(c.p&4u));
    }
    assert(io.captured==2 && io.ports[0]==0x1fe000u && io.values[0]==5 &&
        io.ports[1]==0x1fe002u && io.values[1]==0x48 && ram[0xf3]==0x48);
    /* Model the live IRQ's increment of $2241, then resume the compare. */
    ++ram[0x241];
    const uint16_t tail[]={0xe3c4,0xe3c6,0x395e,0xe093,0xe3eb,0xe3ed,0x3961};
    const unsigned tail_clocks[]={5,2,7,7,4,7,7};
    for (unsigned i=0;i<sizeof tail/sizeof *tail;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==tail[i] && cycles==tail_clocks[i]);
    }
    assert(c.sp==0xfe && ram[0xf3]==8);
    /* The second wait can return immediately when $F5 bit 1 is set. */
    ram[0xf5]=2;
    const uint16_t fast[]={0xe07b,0xe3b5,0xe3c6,0x3964};
    const unsigned fast_clocks[]={7,4,8,7};
    for (unsigned i=0;i<sizeof fast/sizeof *fast;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==fast[i] && cycles==fast_clocks[i]);
    }
    io.capture_video=false;
    }
    /* $3964 sets the VDC increment mode, then requests 40 by 25
     * geometry. The geometry service has its own next boundary. */
    {
    assert(c.pc==0x3964 && c.sp==0xfe);
    ram[0x242]=0xa3; io.capture_video=true; io.captured=0;
    const uint16_t pcs[]={0x3966,0xe069,0xe267,0xe269,0xe26a,0xe26b,0xe26c,
        0xe26d,0xe26e,0xe270,0xe277,0xe27a,0xe27d,0xe27e,0xe281,0xe284,
        0xe286,0xe288,0xe28b,0xe28e,0xe291,0x3969,0x396b,0x396d,0x396f,0xe06f};
    const unsigned clocks[]={2,7,4,2,2,2,2,2,2,2,4,5,5,2,5,5,2,4,6,5,6,7,2,2,2,7};
    if (have_rom) {
        before=c; system_rom[0x267]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); system_rom[0x267]^=1u;
    }
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        if (c.pc==0xe267) {
            before=c; ram[0x1fd]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fd]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
    }
    assert(io.captured==2 && io.ports[0]==0x1fe000u && io.values[0]==9 &&
        io.ports[1]==0x1fe002u && io.values[1]==0xd3 &&
        ram[0x242]==0xd3 && ram[0xf7]==9);
    assert(c.sp==0xfc && c.a==1 && c.x==0x28 && c.y==0x19 &&
        ram[0x1fd]==0x71 && ram[0x1fe]==0x39);
    io.capture_video=false;
    }
    /* $396F uses the 40x25 geometry path. Run the actual BIOS
     * instructions through both nested calls and the outer RTS. */
    {
    assert(c.pc==0xe06f && c.sp==0xfc);
    before=c; ram[0x1fd]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1fd]^=1u;
    if (have_rom) {
        before=c; system_rom[0x320]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); system_rom[0x320]^=1u;
    }
    io.capture_video=true; io.captured=0;
    unsigned steps=0; uint64_t clocks=0;
    bool saw_vertical=false,saw_control=false;
    while (c.pc!=0x3972) {
        if (c.pc==0xe341) {
            assert(c.sp==0xfa && ram[0x1fb]==0x0a && ram[0x1fc]==0xe3);
            saw_vertical=true;
        }
        if (c.pc==0xe272) {
            assert(c.sp==0xfa && ram[0x1fb]==0x3e && ram[0x1fc]==0xe3);
            saw_control=true;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        clocks+=cycles; assert(++steps<200);
    }
    assert(saw_vertical && saw_control && c.sp==0xfe);
    assert(ram[0x244]==1 && ram[0x245]==0x28 && ram[0x246]==0x19);
    assert(io.captured==17 && io.vce_writes>0 &&
        io.ports[0]==0x1fe000u && io.values[0]==0x0c);
    assert(steps==95 && clocks==347);
    io.capture_video=false;
    }
    /* Program the remaining VDC timing, restore the work-window bank
     * from $00, and resume the original stage at $4000. */
    {
    assert(c.pc==0x3972 && c.sp==0xfe);
    ram[0]=0x68; ram[0x1ff]=0x7d;
    io.capture_video=true; io.captured=0;
    const uint16_t pcs[]={0x3974,0x3976,0x3978,0x397a,0x397c,0x397e,
        0x397f,0x3982,0x4000};
    const unsigned clocks[]={4,4,4,4,4,5,4,5,4};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        if (c.pc==0x397e) {
            before=c; bus.mpr[2]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); bus.mpr[2]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
    }
    assert(io.captured==4 && io.ports[0]==0x1fe000u && io.values[0]==0x0a &&
        io.ports[1]==0x1fe003u && io.values[1]==0x05 &&
        io.ports[2]==0x1fe000u && io.values[2]==0x0b &&
        io.ports[3]==0x1fe003u && io.values[3]==0x03);
    assert(bus.mpr[2]==0x68 && c.sp==0xff && c.a==0x7d && c.y==ram[0x1989]);
    io.capture_video=false;
    }
    /* The first descriptor contains the regional $4000 entry. Its
     * System Card calls program VDC register $13 and the volume shadow. */
    {
    assert(c.pc==0x4000 && c.sp==0xff && bus.mpr[2]==0x68);
    size_t pos=(jp ? 259u : 260u)*2352u+16u;
    assert(pos+2048u<=size);
    memcpy(cd,raw+pos,2048);
    before=c; cd[0]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); cd[0]^=1u;
    io.capture_video=true; io.captured=0;
    const uint16_t pcs[]={0x4003,0x4006,0x4008,0x400b,0x400d,0x4010,
        0xe09f,0xe40b,0xe40d,0xe40f,0xe412,0xe415,0xe418,0xe41b,
        0xe41e,0x4013,0x4015,0xe09c,0xe3f8,0xe3fa,0xe3fd,0xe3ff,
        0xe401,0xe404,0xe407,0xe40a,0x4018};
    const unsigned clocks[]={5,5,2,5,2,5,7,4,2,4,6,5,6,5,6,7,2,7,
        4,2,5,2,4,6,5,6,7};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        if (c.pc==0xe09f || c.pc==0xe09c) {
            before=c; ram[0x1fe]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
    }
    assert(cd[jp ? 0x2b4 : 0x2b7]==0x7d &&
        cd[jp ? 0x2b5 : 0x2b8]==ram[0x1989] &&
        ram[0x214]==0 && ram[0x215]==0x7f && ram[0x243]==0x10 && c.sp==0xff);
    assert(io.captured==5 && io.ports[0]==0x1fe000u && io.values[0]==0x13 &&
        io.ports[1]==0x1fe002u && io.values[1]==0 &&
        io.ports[2]==0x1fe003u && io.values[2]==0x7f &&
        io.ports[3]==0x1fe000u && io.values[3]==0x0f &&
        io.ports[4]==0x1fe002u && io.values[4]==0x10);
    io.capture_video=false;
    }
    /* The next source call installs the regional palette pointer. */
    {
    assert(c.pc==0x4018 && c.sp==0xff);
    const uint16_t pcs[]={0x401a,0x401c,0x401e,0xe05d,0xf034,0xf035,
        0xf036,0xf038,0xf042,0xf043,0xf044,0xf045,0xf046,0xf047,
        0xf048,0xf04b,0xf04c,0xf04d,0xf050,0xf051,0xf052,0x4021};
    const unsigned clocks[]={2,2,2,7,4,3,2,2,4,3,3,3,2,2,4,5,2,4,5,4,4,7};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        if (c.pc==0xf034) {
            before=c; ram[0x1fe]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
            if (have_rom) {
                system_rom[0x1045]^=1u;
                assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&c,&before,sizeof c)); system_rom[0x1045]^=1u;
            }
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
    }
    assert(c.sp==0xff && c.a==1 && c.x==3 && c.y==0x42 &&
        ram[0x202]==(jp ? 0xbcu : 0xbfu) && ram[0x203]==0x42);
    }
    /* SMB7 sets only bit 7 and preserves the caller's flags. */
    {
    assert(c.pc==0x4021 && c.sp==0xff);
    ram[0xf3]=0x11;
    uint8_t flags=c.p;
    const uint16_t pcs[]={0xe08a,0xe3e2,0xe3e4,0x4024};
    const unsigned clocks[]={7,4,7,7};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        if (c.pc==0xe08a) {
            before=c; ram[0x1fe]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i] && c.p==flags);
    }
    assert(c.sp==0xff && ram[0xf3]==0x91);
    }
    /* The first VBlank wait polls until IRQ1 advances $2241. The
     * second can take the already-signalled $F5 path. */
    {
    assert(c.pc==0x4024 && c.sp==0xff);
    ram[0xf5]=0; ram[0xf3]=0x91; ram[0x241]=0x23;
    io.capture_video=true; io.captured=0;
    bool saw_cli=false,saw_nested=false,saw_poll=false,saw_fast=false;
    unsigned steps=0;
    while (c.pc!=0x402d) {
        if (c.pc==0x402a) ram[0xf5]=2;
        if (c.pc==0xe3b8) saw_cli=true;
        if (c.pc==0xe3cf) {
            saw_nested=true;
            assert(c.sp==0xfb && ram[0x1fc]==0xbd && ram[0x1fd]==0xe3 &&
                ram[0x1fe]==0x26 && ram[0x1ff]==0x40);
            before=c; ram[0x1fc]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1u;
        }
        bool poll=c.pc==0xe3c4 && !saw_poll;
        bool fast=c.pc==0xe3b5 && (ram[0xf5]&2u);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        if (saw_cli && c.pc==0xe3b9) assert(!(c.p&4u));
        if (poll) { assert(c.pc==0xe3c1 && cycles==4); ++ram[0x241]; saw_poll=true; }
        if (fast) { assert(c.pc==0xe3c6 && cycles==8); saw_fast=true; }
        assert(++steps<100);
    }
    assert(saw_cli && saw_nested && saw_poll && saw_fast && c.sp==0xff &&
        !(c.p&4u) && ram[0xf3]==0xd9 && ram[0x241]==0x24);
    assert(io.captured==2 && io.ports[0]==0x1fe000u && io.values[0]==5 &&
        io.ports[1]==0x1fe002u && io.values[1]==0x99);
    io.capture_video=false;
    }




    }

    /* The interrupt setup follows the VBlank wait. TSB must use
     * the old byte for N/V, and CLI must be visible before STZ. */
    {
    assert(c.pc==0x402d && c.sp==0xff);
    c.p=0x05; ram[0xf5]=0xc0;
    io.capture_video=true; io.captured=0;
    const uint16_t pcs[]={0x402f,0x4031,0x4032,0x4035};
    const unsigned clocks[]={2,6,2,5};
    for (unsigned i=0;i<sizeof pcs/sizeof *pcs;i++) {
        before=c; size_t off=0x4000u+(c.pc-0x4000u);
        if (i==1) {
            cd[off-0x4000u]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); cd[off-0x4000u]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==pcs[i] && cycles==clocks[i]);
        if (i==1) assert(ram[0xf5]==0xc2 && (c.p&0xc2)==0xc0 && (c.p&5)==5);
        if (i==2) assert(!(c.p&4u));
    }
    assert(io.captured==1 && io.ports[0]==0x1ff401u && io.values[0]==0);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==(jp ? 0x464a : 0x4650) && c.sp==0xfd && cycles==7 &&
        ram[0x1fe]==0x37 && ram[0x1ff]==0x40);
    io.capture_video=false;
    }

    /* The two timer reads may observe different values. Preserve the
     * carry from the first ADC through the second LDA and stores. */
    {
    uint16_t base=jp ? 0x464a : 0x4650;
    assert(c.pc==base && c.sp==0xfd);
    ram[0x8b7]=0xff; ram[0xdb]=0x55; ram[jp ? 0xe09 : 0xe0a]=0x66;
    const unsigned offsets[]={3,4,6,9,12,14,16,19,22};
    const unsigned clocks[]={5,2,2,5,5,2,2,5,5};
    for (unsigned i=0;i<sizeof offsets/sizeof *offsets;i++) {
        if (i==4) {
            assert(ram[0x8b9]==0x41 && (c.p&1u));
            ram[0x8b7]=0xa0;
        }
        if (i==0) {
            before=c; ram[0x1fe]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==base+offsets[i] && cycles==clocks[i]);
    }
    assert(ram[0x8ba]==0x48 && ram[0x8bb]==0x48 && (c.p&1u));
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x4038 && c.sp==0xff && cycles==7);
    const uint16_t next[]={0x403a,0x403d,0x4190};
    const unsigned ticks[]={4,5,7};
    for (unsigned i=0;i<3;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[i] && cycles==ticks[i]);
    }
    assert(!ram[0xdb] && !ram[jp ? 0xe09 : 0xe0a] && c.sp==0xfd &&
        ram[0x1fe]==0x3f && ram[0x1ff]==0x40);
    }

    /* The scene prefix initializes regional RAM before the far call. */
    {
    assert(c.pc==0x4190 && c.sp==0xfd);
    const uint16_t next[]={0x4192,0x4195,0x4197,0x419a,0x419d,0x419f,0x41a2,0x41a4,0x41a7};
    const unsigned ticks[]={2,5,2,5,5,2,5,2,5};
    for (unsigned i=0;i<sizeof next/sizeof *next;i++) {
        if (i==0) {
            before=c; ram[0x1fe]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[i] && cycles==ticks[i]);
    }
    assert(c.sp==0xfd && ram[jp ? 0xdf8 : 0xdf9]==1 &&
        ram[jp ? 0xe2c : 0xe2d]==0xff && ram[jp ? 0xe39 : 0xe3a]==0xff &&
        ram[jp ? 0xe1a : 0xe1b]==0xff && ram[jp ? 0xe1b : 0xe1c]==0xff);
    }

    /* The clear-table routine has returned. Exercise the JSR and
     * regional initialization through the next far-call boundary. */
    {
    bus.mpr[3]=0x76; /* The clear routine's mapper leaves this bank live. */
    c.pc=jp ? 0x41e6 : 0x41e9; c.sp=0xfd;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    const uint16_t next[]={0x413f,0x4142,0x4145,0x4148,0x414b,0x414e,
        0x4151,0x4153,0x4156,0x4159};
    const unsigned ticks[]={7,5,5,5,5,5,5,2,5,5};
    const uint16_t cleared[]={jp ? 0xe02 : 0xe03,jp ? 0xe03 : 0xe04,
        jp ? 0xe04 : 0xe05,jp ? 0xe05 : 0xe06,jp ? 0xdfa : 0xdfb,
        jp ? 0xe1c : 0xe1d,0x928};
    for (unsigned i=0;i<sizeof cleared/sizeof *cleared;i++) ram[cleared[i]]=0x88;
    ram[jp ? 0xe20 : 0xe21]=0x88;
    for (unsigned i=0;i<sizeof next/sizeof *next;i++) {
        if (i==1) {
            before=c; ram[0x1fe]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[i] && cycles==ticks[i]);
    }
    assert(c.sp==0xfb && ram[0x1fc]==(jp ? 0xe8 : 0xeb) &&
        ram[0x1fd]==0x41 && ram[0x1fe]==0x3f && ram[0x1ff]==0x40);
    assert(ram[jp ? 0xe20 : 0xe21]==1);
    for (unsigned i=0;i<sizeof cleared/sizeof *cleared;i++) assert(!ram[cleared[i]]);
    }

    /* Reconstruct the genuine far-wrapper stack and exercise the live
     * mapper and both atomic TII instructions from the second call. */
    {
    uint16_t base=jp ? 0xd9b5 : 0xd9f0, map=jp ? 0x44e7 : 0x44ed;
    size_t u=5u*8192u+(base&8191u);
    size_t pos=((jp ? 259u : 260u)+u/2048u)*2352u+16u+u%2048u;
    assert(pos+21u<=size); memcpy(cd+u,raw+pos,21);
    bus.mpr[3]=0x76; bus.mpr[6]=0x6d; ram[0]=0x68;
    ram[0x1f7]=jp ? 0x21 : 0x27; ram[0x1f8]=0x46;
    ram[0x1f9]=0x6b; ram[0x1fa]=0x5d; ram[0x1fb]=0x41;
    ram[0x1fc]=jp ? 0xe8 : 0xeb; ram[0x1fd]=0x41;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    c=(TheronV1ColdCpu){.pc=base,.sp=0xf6,.a=0x77,.x=0x22,.y=0x33,.p=0x41};
    const uint16_t next[]={base+2,base+4,map,map+1,map+2,map+3,map+5,map+7,
        map+8,map+9,base+7,base+14,base+21};
    const unsigned ticks[]={4,2,7,3,3,2,4,5,4,4,7,209,209};
    for (unsigned i=0;i<sizeof next/sizeof *next;i++) {
        if (i==0 || i==3) {
            before=c; ram[0x1f9]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1f9]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[i] && cycles==ticks[i]);
    }
    assert(c.sp==0xf6 && c.a==0x0e && c.x==0x22 && c.y==0x33 &&
        bus.mpr[3]==0x76 && !ram[0xd3]);
    assert(!memcmp(ram+0x8bc,cd+(0x76u-0x68u)*8192u+0xbf7u,32) &&
        !memcmp(ram+0x8dc,cd+(0x76u-0x68u)*8192u+0xc57u,32));
    bus.mpr[3]=0x85; bus.mpr[6]=0x6b;
    }

    /* First buffer parameter setup after the two scene TII transfers. */
    {
    uint16_t base=jp ? 0xd9ca : 0xda05;
    size_t u=5u*8192u+(base&8191u);
    size_t pos=((jp ? 259u : 260u)+u/2048u)*2352u+16u+u%2048u;
    assert(pos+31u<=size); memcpy(cd+u,raw+pos,31);
    bus.mpr[3]=0x76; bus.mpr[6]=0x6d;
    ram[0x1f7]=jp ? 0x21 : 0x27; ram[0x1f8]=0x46;
    ram[0x1f9]=0x6b; ram[0x1fa]=0x5d; ram[0x1fb]=0x41;
    ram[0x1fc]=jp ? 0xe8 : 0xeb; ram[0x1fd]=0x41;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    c=(TheronV1ColdCpu){.pc=base,.sp=0xf6};
    const unsigned off[]={2,5,7,10,12,14,16,18,20,22,24,26,28};
    const unsigned ticks[]={2,5,2,5,2,4,2,4,2,4,4,2,4};
    for (unsigned i=0;i<sizeof off/sizeof *off;i++) {
        if (!i) {
            before=c; ram[0x1f9]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1f9]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==base+off[i] && cycles==ticks[i]);
    }
    assert(ram[0x8ec]==0x82 && !ram[0x8ed] && ram[0xd0]==0x28 &&
        ram[0xcf]==0xbc && ram[0xd1]==0x10 && !ram[0xd2] && ram[0xd3]==0x20);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==(jp ? 0x4526 : 0x452c) && cycles==7 && c.sp==0xf4 &&
        ram[0x1f5]==(uint8_t)(base+30u) && ram[0x1f6]==(uint8_t)((base+30u)>>8));
    bus.mpr[3]=0x85; bus.mpr[6]=0x6b;
    }

    /* Resume the second buffer setup after the first wait. */
    {
    uint16_t base=jp ? 0xd9e9 : 0xda24;
    size_t u=5u*8192u+(base&8191u);
    size_t pos=((jp ? 259u : 260u)+u/2048u)*2352u+16u+u%2048u;
    assert(pos+22u<=size); memcpy(cd+u,raw+pos,22);
    bus.mpr[3]=0x76; bus.mpr[6]=0x6d;
    ram[0x1f7]=jp ? 0x21 : 0x27; ram[0x1f8]=0x46;
    ram[0x1f9]=0x6b; ram[0x1fa]=0x5d; ram[0x1fb]=0x41;
    ram[0x1fc]=jp ? 0xe8 : 0xeb; ram[0x1fd]=0x41;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    c=(TheronV1ColdCpu){.pc=base,.sp=0xf6};
    const unsigned off[]={2,5,7,10,12,14,16,18},ticks[]={2,5,2,5,2,4,2,4};
    for (unsigned i=0;i<8;i++) {
        if (!i) {
            before=c; ram[0x1f9]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1f9]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==base+off[i] && cycles==ticks[i]);
    }
    assert(ram[0x8ce]==0x82 && !ram[0x8cf] && ram[0xd1]==0x30 && ram[0xd3]==0x10);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==(jp ? 0x4526 : 0x452c) && cycles==7 && c.sp==0xf4 &&
        ram[0x1f5]==(uint8_t)(base+20u) && ram[0x1f6]==(uint8_t)((base+20u)>>8));
    c.pc=base+21u; c.sp=0xf6;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==(jp ? 0x4622 : 0x4628) && cycles==7 && c.sp==0xf8);
    bus.mpr[3]=0x85; bus.mpr[6]=0x6b;
    }

    /* The far clear restores MPR6 before the next scene mapper. The
     * post-clear caller and mapper are in the first loaded bank $68. */
    {
    size_t sector=(jp ? 259u : 260u)*2352u+16u;
    assert(sector+2048u<=size);
    memcpy(cd,raw+sector,2048u);
    bus.mpr[3]=0x76; bus.mpr[4]=0x86; bus.mpr[5]=0x87;
    bus.mpr[6]=0x6b; ram[0]=0x68;
    ram[0x1fc]=jp ? 0xe8 : 0xeb; ram[0x1fd]=0x41;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    c=(TheronV1ColdCpu){.pc=0x415e,.sp=0xfb,.p=0x41};
    uint16_t map=jp ? 0x4505 : 0x450b;
    const uint16_t next[]={0x4160,map,map+1,map+2,map+3,map+5,map+7,map+8,map+9,0x4163,0x4165,0x4167};
    const unsigned ticks[]={2,7,3,3,2,4,5,4,4,7,2,4};
    for (unsigned j=0;j<sizeof next/sizeof *next;j++) {
        if (j==2) {
            before=c; ram[0x1fa]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fa]^=1u;
        }
        TheronV1LoadedEntryResult result=theron_v1_native_loaded_entry_step(&bus,&c,&cycles);
        if (result!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"scene mapper step %u pc=%04x sp=%02x mpr6=%02x result=%d\n",
                j,c.pc,c.sp,bus.mpr[6],result);
        assert(result==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[j] && cycles==ticks[j]);
    }
    assert(c.sp==0xfb && c.a==10 && ram[7]==10 && bus.mpr[6]==0x69);
    bus.mpr[3]=0x85; bus.mpr[4]=0x69; bus.mpr[5]=0x6a; bus.mpr[6]=0x6b;
    }

    /* The far scene leaves MPR3/4 mapped to the descriptor banks.
     * The next mapper selects MPR5, then reaches the scene call. */
    {
    size_t sector=(jp ? 259u : 260u)*2352u+16u;
    assert(sector+2048u<=size);
    memcpy(cd,raw+sector,2048u);
    bus.mpr[3]=0x69; bus.mpr[4]=0x6a; bus.mpr[5]=0x87;
    bus.mpr[6]=0x69; ram[0]=0x68;
    ram[0x1fc]=jp ? 0xe8 : 0xeb; ram[0x1fd]=0x41;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    c=(TheronV1ColdCpu){.pc=0x416e,.sp=0xfb,.p=0x41};
    uint16_t map=jp ? 0x44fb : 0x4501;
    const uint16_t next[]={0x4170,map,map+1,map+2,map+3,map+5,map+7,map+8,map+9,0x4173,0x4175};
    const unsigned ticks[]={2,7,3,3,2,4,5,4,4,7,2};
    for (unsigned j=0;j<sizeof next/sizeof *next;j++) {
        if (j==2) {
            before=c; ram[0x1fa]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c)); ram[0x1fa]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[j] && cycles==ticks[j]);
    }
    assert(c.sp==0xfb && c.a==8 && bus.mpr[3]==0x69 && bus.mpr[4]==0x6a &&
        bus.mpr[5]==0x70 && bus.mpr[6]==0x69);
    /* The outline returns to the startup initializer call with the same
     * outer frame. Check its source JSR and stack before entering it. */
    c.pc=0x4185; ram[0x3e]=0x27;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x4187 && c.x==0x27 && cycles==4);
    before=c; ram[0x1fc]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x411f && c.sp==0xf9 && cycles==7);
    assert(ram[0x1fa]==0x89 && ram[0x1fb]==0x41);
    bus.mpr[3]=0x85; bus.mpr[4]=0x69; bus.mpr[5]=0x6a; bus.mpr[6]=0x6b;
    }

    /* The startup reset uses bank $68 after the scene clear returns.
     * Copy the original first user sector, not the similarly addressed
     * bank-$80 scene overlay. The outer $403F return survives the JSR. */
    {
    size_t sector=(jp ? 259u : 260u)*2352u+16u;
    assert(sector+2048u<=size);
    memcpy(cd,raw+sector,2048u);
    bus.mpr[2]=0x68; bus.mpr[3]=0x76; bus.mpr[4]=0x86;
    bus.mpr[5]=0x87; bus.mpr[6]=0x69;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    ram[(jp ? 0x2efbu : 0x2efcu)&8191u]=0xff;
    uint16_t call=jp ? 0x41e9 : 0x41ec, body=jp ? 0x4679 : 0x467f;
    c=(TheronV1ColdCpu){.pc=call,.sp=0xfd,.p=0x41};
    before=c; ram[0x1fe]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1fe]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==body && c.sp==0xfb && cycles==7);
    before=c; ram[0x1fc]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x1fc]^=1u;
    cd[body&8191u]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); cd[body&8191u]^=1u;
    const unsigned offsets[]={0,2,5,8,10,13,16,19,22,24,27,29,32};
    const unsigned ticks[]={2,5,5,2,5,5,5,5,2,5,2,5,7};
    for (unsigned j=0;j<sizeof offsets/sizeof *offsets;j++) {
        assert(c.pc==body+offsets[j]);
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==ticks[j]);
    }
    assert(c.pc==call+3u && c.sp==0xfd && c.a==1);
    assert(ram[(jp ? 0x2e3au : 0x2e3bu)&8191u]==0x78);
    assert(ram[(jp ? 0x2e7au : 0x2e7bu)&8191u]==0x78);
    assert(ram[(jp ? 0x2ebau : 0x2ebbu)&8191u]==0);
    assert(ram[(jp ? 0x2ebbu : 0x2ebcu)&8191u]==2);
    assert(!ram[0x91e] && !ram[0x91f] && !ram[0x91d] && ram[0x923]==1);
    const unsigned post[]={0,2,4,6,8,10,12,14,16,19};
    const unsigned post_ticks[]={2,4,2,4,2,4,2,4,7,2};
    uint8_t before_cla=0;
    for (unsigned j=0;j<sizeof post/sizeof *post;j++) {
        assert(c.pc==call+3u+post[j]);
        if (j==9) before_cla=c.p;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(cycles==post_ticks[j]);
    }
    assert(c.pc==(jp ? 0x4200u : 0x4203u) && c.sp==0xfd && c.a==0 && !c.x && !c.y);
    assert(c.p==before_cla && !ram[0x3e] && ram[0x3f]==1 && !ram[0x40] &&
        !ram[0x41] && !ram[(jp ? 0x2efbu : 0x2efcu)&8191u]);
    }
    free(cd); free(ram);
}

/* The missing-name branch calls the full-record writer, distinct from
 * $7DE3/$7DE5's one-byte update. Use original Track 02 for both code
 * ranges; construct only the caller frame and an empty HUBM directory. */
static void panel_write_frame(uint8_t *ram,unsigned sp,unsigned offset,uint16_t value)
{
    ram[0x100u+sp+offset+1u]=(uint8_t)value;
    ram[0x100u+sp+offset+2u]=(uint8_t)(value>>8);
}

static void test_directory_write(const uint8_t *raw,size_t size,bool jp)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    memcpy(backup,"HUBM",4);
    backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    const uint16_t addresses[]={jp ? 0x7c80 : 0x7c7e, jp ? 0x7d52 : 0x7d50};
    const unsigned lengths[]={4,36};
    const unsigned bank=(0x81u-0x68u)*8192u;
    for (unsigned i=0;i<2;i++) {
        unsigned a=addresses[i];
        size_t user=0x1ef800u+a;
        size_t sector=(jp ? 224u : 225u)+user/2048u;
        size_t pos=sector*2352u+16u+user%2048u;
        assert(pos+lengths[i]<=size && user%2048u+lengths[i]<=2048u);
        memcpy(cd+bank+(a&8191u),raw+pos,lengths[i]);
    }
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    StopIo io={0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned nested=0;nested<2;nested++) {
        unsigned sp=0xe0,off=4;
        panel_write_frame(ram,sp,0,jp ? 0x7d1c : 0x7d1a);
        panel_write_frame(ram,sp,2,jp ? 0x7c87 : 0x7c85);
        if (nested) { panel_write_frame(ram,sp,off,jp ? 0x7598 : 0x7596); off+=2; }
        panel_write_frame(ram,sp,off,0x432a);
        panel_write_frame(ram,sp,off+2,0x6b28); /* saved stream pointer */
        panel_write_frame(ram,sp,off+4,0x42bc);
        panel_write_frame(ram,sp,off+6,0x429c);
        panel_write_frame(ram,sp,off+8,0x4d60);
        panel_write_frame(ram,sp,off+10,0x401d);
        TheronV1ColdCpu c={.pc=addresses[1],.sp=sp,.p=0},before=c;
        unsigned cycles;
        ram[0x100u+sp+3u]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); ram[0x100u+sp+3u]^=1u;
        cd[bank+(addresses[1]&8191u)]^=1u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c)); cd[bank+(addresses[1]&8191u)]^=1u;
        for (unsigned i=0;i<16;i++) {
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles==(i&1u ? 4u : 2u));
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==0xe051 && c.sp==sp-2u && cycles==7);
        uint8_t req[8],expected[]={jp ? 0x74 : 0x72,0x7c,jp ? 0x4b : 0x49,0x7e,0x99,1,0,0};
        for (unsigned i=0;i<8;i++) assert(theron_v1_scene_cold_bus_read(&bus,0x20f8u+i,&req[i]));
        assert(!memcmp(req,expected,sizeof req));
        TheronV1BmPrefix prefix={0};
        assert(theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&c,false,THERON_CPU_CLOCK_HIGH));
        ram[0x100u+sp+3u]^=1u; prefix=(TheronV1BmPrefix){0};
        assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&c,false,THERON_CPU_CLOCK_HIGH));
        ram[0x100u+sp+3u]^=1u;
        /* Resume at the writer RTS after the BIOS has popped its JSR. */
        c.sp=sp; c.pc=addresses[1]+35u;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==(jp ? 0x7d1d : 0x7d1b) && c.sp==sp+2u && cycles==7);
    }
    free(cd);free(ram);
}

/* A selected empty slot calls the VBlank wait before polling again.
 * The code and lookup tables come from the authenticated original Track 02.
 * The fixture supplies the live caller frame and IRQ byte only. */
static void test_empty_slot_wait(const uint8_t *raw,size_t size,bool jp)
{
    assert(theron_v1_track02_raw_bytes_match_md5(raw,size,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    const uint16_t addresses[]={0x6d8e,jp ? 0x754b : 0x7549,jp ? 0x7c80 : 0x7c7e};
    const unsigned lengths[]={0x7d,9,4},bank=(0x81u-0x68u)*8192u;
    for (unsigned i=0;i<3;i++) {
        unsigned a=addresses[i];
        size_t user=0x1ef800u+a,sector=(jp ? 224u : 225u)+user/2048u;
        size_t pos=sector*2352u+16u+user%2048u;
        assert(pos+lengths[i]<=size && user%2048u+lengths[i]<=2048u);
        memcpy(cd+bank+(a&8191u),raw+pos,lengths[i]);
    }
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    StopIo io={0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    unsigned sp=0xe0,cycles;
    panel_write_frame(ram,sp,0,0x432a);
    panel_write_frame(ram,sp,2,0x6b28);
    panel_write_frame(ram,sp,4,0x42bc);
    panel_write_frame(ram,sp,6,0x429c);
    panel_write_frame(ram,sp,8,0x4d60);
    panel_write_frame(ram,sp,10,0x401d);
    TheronV1ColdCpu c={.pc=0x6df5,.sp=sp,.p=0};
    const uint16_t next[]={0x6df8,0x6df9,0x6dfc,0x6dfd,0x6e00,0x6e02,0x6e04};
    const unsigned clocks[]={5,2,5,2,5,2,2};
    for (unsigned i=0;i<sizeof next/sizeof next[0];i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==next[i] && cycles==clocks[i] && c.sp==sp);
    }
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==addresses[1] && c.sp==sp-2 && cycles==7);
    assert(ram[0x100u+sp-1u]==0x06 && ram[0x100u+sp]==0x6e);
    TheronV1ColdCpu before=c;
    ram[0x100u+sp-1u]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); ram[0x100u+sp-1u]^=1;
    cd[bank+(0x6e04u&8191u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); cd[bank+(0x6e04u&8191u)]^=1;
    const uint16_t wait=addresses[1];
    /* A matching byte with unknown provenance must still be rejected. */
    TheronV1ColdMemoryValidity validity;
    memset(&validity,0xff,sizeof validity);
    unsigned bit=bank+(wait&8191u);
    validity.cd_known[bit>>3]&=(uint8_t)~(1u<<(bit&7u));
    bus.validity=&validity; before=c;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c));
    bus.validity=NULL;
    cd[bit]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); cd[bit]^=1;
    const uint16_t waiting[]={wait+3u,wait+6u,wait+3u};
    for (unsigned i=0;i<3;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==waiting[i] && c.sp==sp-2);
    }
    assert(theron_v1_scene_cold_bus_write(&bus,0x3b33,1));
    const uint16_t resumed[]={wait+6u,wait+8u,0x6e07,0x6dba};
    const unsigned resumed_cycles[]={5,2,7,4};
    for (unsigned i=0;i<4;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==resumed[i] && cycles==resumed_cycles[i]);
    }
    assert(c.sp==sp);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0xe063 && c.sp==sp-2 && cycles==7);
    /* A populated slot still takes the original RTS path. */
    assert(theron_v1_scene_cold_bus_write(&bus,0x6d8f,1));
    c=(TheronV1ColdCpu){.pc=0x6df5,.sp=sp,.p=0};
    for (unsigned i=0;i<8;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0x432b && c.sp==sp+2 && cycles==7);
    free(cd);free(ram);
}

/* The selected slot's up/down path saves an indexed slot across two
 * sound commands. Map both routines and the RAM trampoline from Track 02. */
static void test_slot_cursor(const uint8_t *raw,size_t size,bool jp)
{
    assert(theron_v1_track02_raw_bytes_match_md5(raw,size,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    const uint16_t src[]={0x6d8e,0x7c80,0x2aa0,0x8dbb,0x6e80};
    const uint16_t dst[]={0x6d8e,jp ? 0x7c80 : 0x7c7e,0x3aa0,0x4dbb,0x6e80};
    const unsigned len[]={0xb0,4,0x6b,0x145,0x18};
    for (unsigned i=0;i<5;i++) {
        unsigned a=src[i];
        if (i==1 && !jp) a=0x7c7e;
        size_t user=0x1ef800u+a,sector=(jp ? 224u : 225u)+user/2048u;
        size_t pos=sector*2352u+16u+user%2048u;
        assert(pos+len[i]<=size && user%2048u+len[i]<=2048u);
        uint8_t *target=i==2 ? ram+0x1aa0u :
            cd+((i==3 ? 0x82u : 0x81u)-0x68u)*8192u+(dst[i]&8191u);
        memcpy(target,raw+pos,len[i]);
    }
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    StopIo io={0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,&io};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* The trampoline reads the live base-bank byte from $3009. */
    ram[0x1009]=0x81;
    const uint16_t starts[]={0x6dd1,0x6dd1,0x6de4,0x6de4};
    const uint8_t initial[]={0,6,1,0},expected[]={1,6,0,0};
    for (unsigned k=0;k<4;k++) {
        unsigned sp=0xe0,cycles,wrappers=0,sounds=0;
        unsigned acknowledgments=0;
        memcpy(bus.mpr,mpr,sizeof mpr);
        panel_write_frame(ram,sp,0,0x432a);
        panel_write_frame(ram,sp,2,0x6b28);
        panel_write_frame(ram,sp,4,0x42bc);
        panel_write_frame(ram,sp,6,0x429c);
        panel_write_frame(ram,sp,8,0x4d60);
        panel_write_frame(ram,sp,10,0x401d);
        assert(theron_v1_scene_cold_bus_write(&bus,0x2780,initial[k]));
        TheronV1ColdCpu c={.pc=starts[k],.sp=sp,.p=0};
        unsigned steps=0;
        while (c.pc!=0x6dba && steps++<5000) {
            if (c.pc==0x6e80 || c.pc==0x6e88) {
                ++wrappers;
                TheronV1ColdCpu before=c;
                ram[0x100u+(uint8_t)(c.sp+4u)]^=1u;
                assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
                assert(!memcmp(&c,&before,sizeof c));
                ram[0x100u+(uint8_t)(c.sp+4u)]^=1u;
            }
            if (c.pc==0x3ab7) ++sounds;
            /* $4DCA polls the sound mailbox. Model the asynchronous
             * acknowledgment after observing one complete busy poll. */
            if (c.pc==0x4dcc && !(c.p&2u)) {
                assert(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x4ddbu+c.y),0));
                ++acknowledgments;
            }

            if (theron_v1_native_loaded_entry_step(&bus,&c,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                fprintf(stderr,"cursor %u stopped at %04x sp=%02x step=%u\n",k,c.pc,c.sp,steps);
                assert(0);
            }
        }
        uint8_t slot;
        assert(c.pc==0x6dba && c.sp==sp && steps<5000);
        assert(theron_v1_scene_cold_bus_read(&bus,0x2780,&slot) && slot==expected[k]);
        assert(wrappers==(k==0 || k==2 ? 4u : 0u));
        assert(sounds==wrappers);
        assert(acknowledgments==(k==0 || k==2 ? 2u : 0u));
        assert(!memcmp(bus.mpr,mpr,sizeof mpr));
    }
    free(cd);free(ram);
}


/* Selected slot: source lookup, restored stream, real System Card pad call,
 * and indexed dispatch. Only the controller port is supplied by the test. */
static bool select_read(void *ctx,uint32_t a,uint8_t *v)
{
    (void)ctx;
    if (a!=0x1ff000u) return false;
    *v=0x0b;
    return true;
}
static bool select_write(void *ctx,uint32_t a,uint8_t v)
{
    (void)ctx; (void)v;
    return a==0x1ff000u;
}
static void select_map(const uint8_t *raw,size_t size,bool jp,uint8_t *cd,
                       uint16_t address,unsigned length)
{
    for (unsigned i=0;i<length;i++) {
        unsigned a=address+i;
        size_t user=0x1ef800u+a,sector=(jp ? 224u : 225u)+user/2048u;
        size_t pos=sector*2352u+16u+user%2048u;
        unsigned bank=a<0x6000u ? 0x80u : 0x81u;
        assert(pos<size);
        cd[(bank-0x68u)*8192u+(a&8191u)]=raw[pos];
    }
}
static void test_selected_dispatch(const uint8_t *raw,size_t size,bool jp)
{
    assert(theron_v1_track02_raw_bytes_match_md5(raw,size,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    const uint16_t addr[]={0x6d8e,jp ? 0x7c80 : 0x7c7e,0x432b,0x40f9,
        0x40e4,0x40cc,0x4af7,0x40d2,0x410d,0x6138,0x6b28,0x41b9};
    const unsigned len[]={0xb0,4,9,4,12,6,9,18,164,16,4,18};
    for (unsigned i=0;i<sizeof addr/sizeof addr[0];i++)
        select_map(raw,size,jp,cd,addr[i],len[i]);
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,select_read,select_write,NULL};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    assert(theron_v1_scene_cold_bus_write(&bus,0x6d8f,1));
    panel_write_frame(ram,0xe0,0,0x432a);
    panel_write_frame(ram,0xe0,2,0x286b);
    panel_write_frame(ram,0xe0,4,0x42bc);
    panel_write_frame(ram,0xe0,6,0x429c);
    panel_write_frame(ram,0xe0,8,0x4d60);
    panel_write_frame(ram,0xe0,10,0x401d);
    TheronV1ColdCpu c={.pc=0x6df5,.sp=0xe0,.p=0};
    unsigned cycles,steps=0,seen=0;
    while (c.pc!=0x45eb && steps++<2000) {
        switch(c.pc) {
        case 0x6e09: seen|=1u; break;
        case 0x432b: {
            seen|=2u;
            assert(c.sp==0xe2);
            TheronV1ColdCpu before=c;
            size_t pos=(0x80u-0x68u)*8192u+(0x432bu&8191u);
            cd[pos]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c));
            cd[pos]^=1u;
            break;
        }
        case 0x40f9: seen|=4u; assert(c.sp==0xe4); break;
        case 0x40e4: seen|=8u; break;
        case 0x40cc: seen|=16u; break;
        case 0x4af7: seen|=32u; break;
        case 0x40cf: seen|=64u; break;
        case 0xe063: seen|=128u; assert(c.sp==0xe2); break;
        case 0x40d2: seen|=256u; assert(c.sp==0xe4); break;
        case 0x40e1: {
            seen|=512u;
            assert(c.x==0x88);
            TheronV1ColdCpu before=c;
            size_t pos=(0x80u-0x68u)*8192u+(0x4195u&8191u);
            cd[pos]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c));
            cd[pos]^=1u;
            break;
        }
        }
        if (theron_v1_native_loaded_entry_step(&bus,&c,&cycles)!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"selected %s stopped at %04x sp=%02x step=%u seen=%03x\n",
                jp ? "JP" : "US",c.pc,c.sp,steps,seen);
            assert(0);
        }
    }
    assert(c.pc==0x45eb && c.sp==0xe4 && seen==0x3ff && steps<2000);
    uint8_t lo,hi;
    assert(theron_v1_scene_cold_bus_read(&bus,0x201c,&lo) && lo==0x2b);
    assert(theron_v1_scene_cold_bus_read(&bus,0x201d,&hi) && hi==0x6b);
    assert(!memcmp(bus.mpr,mpr,sizeof mpr));
    free(cd);free(ram);
}


/* The first stream pointer is installed by $6148. Its $12 command
 * clears the retry stub and restores $6040, then $6043 selects $4214.
 * Exercise the real $422D -> $4F5E -> $3114 frame through its return.
 * Controller port and asynchronous sound acknowledgment are test inputs. */
static void test_startup_tile_return(const uint8_t *raw,size_t size,bool jp)
{
    assert(theron_v1_track02_raw_bytes_match_md5(raw,size,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    select_map(raw,size,jp,cd,0x4000,0x4000);
    for (unsigned a=0x2100;a<0x3000;a++) {
        size_t u=0x1ef800u+a, sector=(jp ? 224u : 225u)+u/2048u;
        size_t pos=sector*2352u+16u+u%2048u;
        assert(pos<size); ram[(a+0x1000u)&8191u]=raw[pos];
    }
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,select_read,select_write,NULL};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1008]=0x68; ram[0x1009]=0x81;
    assert(theron_v1_scene_cold_bus_write(&bus,0x201c,0x40));
    assert(theron_v1_scene_cold_bus_write(&bus,0x201d,0x60));
    panel_write_frame(ram,0xe4,0,0x42bc);
    panel_write_frame(ram,0xe4,2,0x429c);
    panel_write_frame(ram,0xe4,4,0x4d60);
    panel_write_frame(ram,0xe4,6,0x401d);
    TheronV1ColdCpu c={.pc=0x40dc,.sp=0xe4,.p=0};
    unsigned cycles,steps=0,seen=0;
    while (c.pc!=0x4230 && steps++<2000) {
        if (c.pc==0x4319) seen|=1u;
        if (c.pc==0x6109) seen|=2u;
        if (c.pc==0x432b) seen|=4u;
        if (c.pc==0x4214) seen|=8u;
        if (c.pc==0x4f5e) seen|=16u;
        if (c.pc==0x3114) seen|=32u;
        if (c.pc==0x3151) {
            seen|=64u;
            assert(c.sp==0xdc);
            TheronV1ColdCpu before=c;
            ram[0x100u+(uint8_t)(c.sp+5u)]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c));
            ram[0x100u+(uint8_t)(c.sp+5u)]^=1u;
            size_t pos=(0x80u-0x68u)*8192u+(0x422du&8191u);
            cd[pos]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c));
            cd[pos]^=1u;
        }
        if (c.pc==0x4f65) seen|=128u;
        if (theron_v1_native_loaded_entry_step(&bus,&c,&cycles)!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"tile %s stopped at %04x sp=%02x step=%u\n",
                jp ? "JP" : "US",c.pc,c.sp,steps);
            assert(0);
        }
    }
    assert(c.pc==0x4230 && c.sp==0xe2 && seen==0xff && steps<2000);
    assert(!memcmp(bus.mpr,mpr,sizeof mpr));
    free(cd);free(ram);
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
        test_directory_write(raw,(size_t)length,i==0);
        test_empty_slot_wait(raw,(size_t)length,i==0);
        test_slot_cursor(raw,(size_t)length,i==0);
        test_selected_dispatch(raw,(size_t)length,i==0);
        test_startup_tile_return(raw,(size_t)length,i==0);
        free(raw); ++tested;
    }
    if (!tested) return 77;
    puts("PASS: original Theron stage reentry");
    return 0;
}
