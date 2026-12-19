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
    unsigned captured,vce_writes;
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
    if (io->capture_ad_init) {
        assert(io->captured<128);
        io->ports[io->captured]=a;
        io->values[io->captured++]=v;
        if (a==0x1ff802u) io->mask=v;
        if (a==0x1ff80du) io->ad=v;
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
    }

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
