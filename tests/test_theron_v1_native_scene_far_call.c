#include "theron_v1_native_scene_far_call.h"
#include "theron_v1_scene_descriptor.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t read_bus(void *ctx,uint16_t a)
{
    uint8_t v=0;
    assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v;
}
static void write_bus(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static void map(void *ctx,unsigned page,uint8_t bank)
{ assert(theron_v1_scene_cold_bus_set_mpr(ctx,page,bank)); }
static void map5(void *ctx,uint8_t bank) { map(ctx,5,bank); }
static void rts(TheronV1ColdCpu *c,const uint8_t *ram)
{
    uint8_t lo=ram[0x100u+(uint8_t)(c->sp+1u)];
    uint8_t hi=ram[0x100u+(uint8_t)(c->sp+2u)];
    c->sp+=2; c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
}
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneFarCallSource src;
    TheronV1SceneDescriptorSource desc;
    assert(theron_v1_native_scene_far_call_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_far_call_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    assert(theron_v1_scene_descriptor_source_read(track,(size_t)len,md5,&desc));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    memcpy(cd+0x167u,src.startup_caller,sizeof src.startup_caller);
    memcpy(cd+8u*8192u+0x1d1u,src.caller,sizeof src.caller);
    memcpy(cd+8u*8192u+0x1d8u,src.following,(size_t)src.following_count*7u);
    memcpy(cd+8192u+0x1dfu,src.dispatch,sizeof src.dispatch);
    memcpy(cd+(src.enter_pc&8191u),src.enter,sizeof src.enter);
    memcpy(cd+(src.clear_pc&8191u),src.clear,sizeof src.clear);
    memcpy(cd+(src.resume_pc&8191u),src.resume,sizeof src.resume);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1BitmapBlockBus bitmap={&bus,read_bus,write_bus,map5};
    for (unsigned index=0;index<=src.following_count;index++)
    for (unsigned draw=0;draw<2;draw++) {
        uint16_t caller=(uint16_t)(0xa1d1u+7u*index);
        const uint8_t *inline_call=index ? src.following+7u*(index-1u) : src.caller;
        assert(theron_v1_native_scene_far_call_is_caller(&src,caller));
        ram[0]=0x68; ram[1]=0x76; ram[2]=0x98;
        TheronV1ColdCpu cpu={.pc=caller,.sp=0xf0};
        unsigned cycles=0;
        TheronV1NativeSceneFarCallResult r=THERON_NATIVE_FAR_STEP;
        for (unsigned i=0;i<100 && r==THERON_NATIVE_FAR_STEP;i++) {
            uint16_t pc=cpu.pc;
            r=theron_v1_native_scene_far_call_step(&src,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_FAR_INVALID) fprintf(stderr,"bad PC %04x -> %04x sp %02x\n",pc,cpu.pc,cpu.sp);
        }
        assert(r==THERON_NATIVE_FAR_DESCRIPTOR && cpu.pc==0xc39e);
        assert(cpu.x==inline_call[3] && cpu.y==inline_call[4] && cpu.sp==0xec);
        assert(ram[1]==(uint8_t)(caller+2u) && ram[2]==0xa1);
        assert(ram[0x1ed]==0xe4 && ram[0x1ee]==0xc1);
        /* Execute the existing source-backed descriptor projection. Its
         * $272B result controls the real inline return length. */
        TheronV1SceneDescriptorResult d;
        assert(theron_v1_scene_descriptor_decode(&desc,&bitmap,map,cpu.x,cpu.y,false,&d));
        assert(ram[0x72b]==5);
        rts(&cpu,ram); assert(cpu.pc==0xc1e5 && cpu.sp==0xee);
        /* Exercise both possible descriptor/clip return flags at the
         * independently owned callee boundary. */
        cpu.p=draw ? 0u : 2u; cpu.a=draw ? 0x80u : 0u;
        r=THERON_NATIVE_FAR_STEP;
        for (unsigned i=0;i<20 && r==THERON_NATIVE_FAR_STEP;i++)
            r=theron_v1_native_scene_far_call_step(&src,&bus,&cpu,&cycles);
        if (draw) {
            assert(r==THERON_NATIVE_FAR_DRAW && cpu.pc==0xc515);
            assert(!memcmp(ram+0x897,ram+0x90,4));
            /* The external draw owner may change MPR5. */
            assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x71));
            rts(&cpu,ram); assert(cpu.pc==0xc1f4);
        } else assert(r==THERON_NATIVE_FAR_STEP || r==THERON_NATIVE_FAR_RETURN);
        for (unsigned i=0;i<50 && r!=THERON_NATIVE_FAR_RETURN;i++) {
            r=theron_v1_native_scene_far_call_step(&src,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_FAR_INVALID);
        }
        assert(r==THERON_NATIVE_FAR_RETURN && cpu.pc==caller+7u && cpu.sp==0xf0);
        assert(ram[1]==0x76 && ram[2]==0x98 && bus.mpr[5]==0x70);
        assert(ram[0x727]==0 && ram[0x720]==0 && ram[0x721]==0 && ram[0x71b]==0xff);
    }
    /* The startup call shares the dispatcher but has live MPR5, not $70.
     * Its JSR frame and inline descriptor must be used unchanged. */
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x6a));
    ram[0]=0x68; ram[1]=0x76; ram[2]=0x98;
    TheronV1ColdCpu startup={.pc=0x4167,.sp=0xf0};
    unsigned startup_cycles=0;
    TheronV1NativeSceneFarCallResult sr=theron_v1_native_scene_far_call_step(
        &src,&bus,&startup,&startup_cycles);
    assert(sr==THERON_NATIVE_FAR_STEP && startup.pc==0xc1df &&
        startup.sp==0xee && startup_cycles==7);
    assert(ram[0x1f0]==0x41 && ram[0x1ef]==0x69);
    for (unsigned i=0;i<100 && sr==THERON_NATIVE_FAR_STEP;i++)
        sr=theron_v1_native_scene_far_call_step(&src,&bus,&startup,&startup_cycles);
    assert(sr==THERON_NATIVE_FAR_DESCRIPTOR && startup.pc==0xc39e);
    assert(startup.x==src.startup_caller[3] && startup.y==src.startup_caller[4]);
    assert(ram[1]==0x69 && ram[2]==0x41 && startup.sp==0xec);
    assert(ram[0x1ed]==0xe4 && ram[0x1ee]==0xc1);
    /* A changed inline descriptor or wrong dispatcher bank is rejected
     * before the call changes CPU/stack. */
    startup=(TheronV1ColdCpu){.pc=0x4167,.sp=0xf0};
    cd[0x16a]^=1;
    assert(theron_v1_native_scene_far_call_step(&src,&bus,&startup,&startup_cycles)==
        THERON_NATIVE_FAR_INVALID && startup.pc==0x4167 && startup.sp==0xf0);
    cd[0x16a]^=1;
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x68));
    assert(theron_v1_native_scene_far_call_step(&src,&bus,&startup,&startup_cycles)==
        THERON_NATIVE_FAR_INVALID && startup.pc==0x4167 && startup.sp==0xf0);
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x69));
    assert(!theron_v1_native_scene_far_call_is_caller(&src,0xa1d2));
    assert(!theron_v1_native_scene_far_call_is_caller(&src,
        (uint16_t)(0xa1d1u+7u*(src.following_count+1u))));
    TheronV1ColdCpu bad={.pc=0xa1d1,.p=8};
    unsigned cycles=0;
    assert(theron_v1_native_scene_far_call_step(&src,&bus,&bad,&cycles)==THERON_NATIVE_FAR_INVALID);
    free(track); free(ram); free(cd);
    puts("Native scene far call: descriptor, draw and inline return");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a");
    if (us) run(us,"f23601102138f87c33025877767ebf76");
    return 0;
}
