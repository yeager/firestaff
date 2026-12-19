#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_scene_main_init.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len),*ram=calloc(1,8192),*cd=calloc(1,262144);
    uint8_t backup[2048]={0}; assert(track && ram && cd);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTileHelperSource src;
    assert(theron_v1_native_scene_tile_helper_read(track,(size_t)len,md5,&src));
    TheronV1NativeMainInitSource main_src;
    assert(theron_v1_native_main_init_read(track,(size_t)len,md5,&main_src));
    assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,262144));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    ram[0]=0x68;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6a,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Real outer frame from the source-owned $C1CD call. */
    const uint8_t frame[]={jp?0x21:0x27,0x46,0x69,0x3d,0x41,0x89,0x41,
        jp?0xe8:0xeb,0x41,0x3f,0x40};
    memcpy(ram+0x1f5,frame,sizeof frame);
    TheronV1ColdCpu cpu={.pc=0xc1cd,.sp=0xf4,.a=0x41,.x=0,.y=1,.p=0};
    unsigned cycles=0,steps=0; bool saved=false, mapped=false;
    TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
    while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<10000) {
        uint16_t pc=cpu.pc;
        if (pc==0xc27cu) break;
        r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
        if (r==THERON_NATIVE_TILE_HELPER_INVALID) fprintf(stderr,"invalid %s pc=%04x SP=%02x A=%02x X=%02x Y=%02x MPR3=%02x MPR6=%02x\n",jp?"JP":"US",pc,cpu.sp,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[6]);
        assert(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles);
        if (pc==src.trampoline_pc+0x32u) {
            assert(cycles==83u); saved=true;
        }
        if (pc==src.map3_pc+7u) mapped=true;
    }
    assert(r==THERON_NATIVE_TILE_HELPER_STEP && saved && mapped);
    assert((cpu.pc==0xc27c || cpu.pc==0xc1e4) && cpu.sp==0xf1);
    assert(bus.mpr[3]==0x74 && bus.mpr[6]==0x6a);
    assert(ram[0x1f2]==0 && ram[0x1f3]==(uint8_t)(src.trampoline_pc+0x3du) &&
        ram[0x1f4]==(uint8_t)((src.trampoline_pc+0x3du)>>8));
    /* A nonzero source data byte exercises the alternative branch and JSR.
     * This is a branch fixture, with executable bytes still from the disc. */
    memset(ram,0,8192); ram[0]=0x68;
    memcpy(ram+0x1f5,frame,sizeof frame);
    assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,262144));
    cd[12u*8192u+(jp?0x93du:0x911u)]=1;
    cpu=(TheronV1ColdCpu){.pc=0xc1cd,.sp=0xf4,.a=0x41,.x=0,.y=1,.p=0};
    r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
    while (r!=THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
           r!=THERON_NATIVE_TILE_HELPER_INVALID && steps++<10000)
        r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
    assert(r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL && cpu.pc==(jp?0x5b86:0x5b88));
    assert(ram[0xbb]==3);
    /* Exercise recognized source type branches with controlled slot data. */
    const uint8_t types[]={7,9,10};
    const uint16_t targets[]={jp?0x5c26:0x5c28,jp?0x5259:0x525e,jp?0x5262:0x5267};
    for (unsigned i=0;i<sizeof types;i++) {
        memset(ram,0,8192); ram[0]=0x68;
        memcpy(ram+0x1f5,frame,sizeof frame);
        assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,262144));
        cd[12u*8192u+(jp?0x93du:0x911u)]=1;
        ram[jp?0xc8au:0xc8bu]=(uint8_t)(types[i]<<2);
        cpu=(TheronV1ColdCpu){.pc=0xc1cd,.sp=0xf4,.a=0x41,.x=0,.y=1,.p=0};
        r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
        while (r!=THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
               r!=THERON_NATIVE_TILE_HELPER_INVALID && steps++<10000)
            r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL && cpu.pc==targets[i]);
    }
    /* The all-FF slot pointer returns immediately to the outer loop. */
    memset(ram,0,8192); ram[0]=0x68;
    memcpy(ram+0x1f5,frame,sizeof frame);
    ram[jp?0xc12:0xc13]=ram[jp?0xc8a:0xc8b]=0xff;
    assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,262144));
    cd[12u*8192u+(jp?0x93du:0x911u)]=1;
    cpu=(TheronV1ColdCpu){.pc=0xc1cd,.sp=0xf4,.a=0x41,.x=0,.y=1,.p=0};
    r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
    while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<10000)
        r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
    assert(r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL && cpu.pc==0xc1eb && cpu.sp==0xf1);
    assert(cpu.a==0xff && cpu.x==3 && ram[0xbb]==3);
    /* Direct source dispatch. The zero case executes the shared return tail. */
    const uint8_t values[]={0,4,14};
    const uint16_t handoffs[]={jp?0x5b7f:0x5b81,jp?0x5c03:0x5c05,jp?0x5c26:0x5c28};
    for (unsigned i=0;i<sizeof values;i++) {
        memset(ram,0,8192); ram[0]=0x68; ram[0x3f]=2;
        ram[0x1ef]=jp?0x7e:0x80; ram[0x1f0]=0x5b;
        assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,262144));
        cpu=(TheronV1ColdCpu){.pc=jp?0x5bec:0x5bee,.sp=0xee,.a=values[i]};
        r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
        while (r!=THERON_NATIVE_TILE_HELPER_FAMILY_CALL &&
               r!=THERON_NATIVE_TILE_HELPER_INVALID && steps++<10000) {
            r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
            if (!i && cpu.pc==handoffs[i]) break;
        }
        assert(cpu.pc==handoffs[i]);
        if (!i) assert(r==THERON_NATIVE_TILE_HELPER_STEP && ram[0x8a]==2 &&
            cpu.a==2 && cpu.sp==0xf0);
        else assert(r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL && cpu.sp==0xee);
    }
    /* The empty-slot path performs a banked sprite copy through the far
     * wrapper. The first three stack bytes are saved X and a return address. */
    memset(ram,0,8192); ram[0]=0x68;
    assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,262144));
    const uint8_t far_frame[]={5,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        0x3d,0x41,0x89,0x41,jp?0xe8:0xeb,0x41,0x3f,0x40};
    memcpy(ram+0x1f2,far_frame,sizeof far_frame);
    bus.mpr[3]=0x74; bus.mpr[6]=0x6a;
    cpu=(TheronV1ColdCpu){.pc=0xc27c,.sp=0xf1,.a=0x2a,.x=0x18,.y=2,.p=3};
    r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
    bool copied=false, entered=false;
    uint8_t expected[32];
    while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<2000) {
        uint16_t pc=cpu.pc;
        if (pc==(jp?0xd9ff:0xda3a)) { assert(bus.mpr[6]==0x6d); entered=true; }
        if (pc==(jp?0xda15:0xda50)) {
            uint8_t lo,hi;
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(pc+1),&lo));
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(pc+2),&hi));
            for (unsigned j=0;j<32;j++)
                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((lo|((unsigned)hi<<8))+j),&expected[j]));
        }
        r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
        if (r==THERON_NATIVE_TILE_HELPER_INVALID)
            fprintf(stderr,"far invalid %s pc=%04x SP=%02x MPR3=%02x MPR6=%02x\n",
                jp?"JP":"US",pc,cpu.sp,bus.mpr[3],bus.mpr[6]);
        if (pc==(jp?0xda15:0xda50)) {
            assert(cycles==209 && !memcmp(ram+0x8bc,expected,32)); copied=true;
        }
    }
    assert(r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL && cpu.pc==0xc281 &&
        cpu.sp==0xf1 && bus.mpr[6]==0x6a && entered && copied);
    /* Resume the banked return through PLX, the trampoline's live reverse
     * TDD, and the outer far wrapper. The saved stack and transfer contents
     * are test state; executable bytes come from the authenticated track. */
    ram[0xd6]=0x0e;
    ram[0x30d]=4;
    for (unsigned j=0;j<4;j++) ram[0x309+j]=(uint8_t)(0x91+j);
    unsigned reverse=0;
    for (unsigned j=0;j<64 && cpu.pc!=(jp?0x4622:0x4628);j++) {
        uint16_t at=cpu.pc;
        r=theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles);
        assert(r!=THERON_NATIVE_TILE_HELPER_INVALID);
        if (at==(jp?0x4593:0x4599)) {
            assert(cycles==41);
            for (unsigned k=0;k<4;k++) assert(ram[0xb8+k]==0x91+k);
            ++reverse;
        }
    }
    assert(reverse==1 && cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xf6 &&
        cpu.x==5 && bus.mpr[6]==0x6a);
    TheronV1NativeMainInit main_state={.active=true,.saved_mpr=0x69};
    TheronV1NativeMainInitResult mr=THERON_MAIN_INIT_STEP;
    for (unsigned j=0;j<12 && mr==THERON_MAIN_INIT_STEP && cpu.pc!=0x413e;j++)
        mr=theron_v1_native_main_init_step(&main_src,&main_state,&bus,&cpu,&cycles);
    assert(mr==THERON_MAIN_INIT_STEP && cpu.pc==0x413e && cpu.sp==0xf9 &&
        bus.mpr[6]==0x69 && !main_state.active);
    mr=theron_v1_native_main_init_step(&main_src,&main_state,&bus,&cpu,&cycles);
    assert(mr==THERON_MAIN_INIT_RETURN && cpu.pc==0x418a && cpu.sp==0xfb && cycles==7);
    ram[0x1f4]^=1; cpu=(TheronV1ColdCpu){.pc=0xc27c,.sp=0xf1};
    assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)==
        THERON_NATIVE_TILE_HELPER_INVALID && cpu.pc==0xc27c && cpu.sp==0xf1);
    /* A changed executable byte must be rejected before the CPU advances. */
    cd[2u*8192u+0x1cdu]^=1u;
    cpu=(TheronV1ColdCpu){.pc=0xc1cd,.sp=0xf4};
    assert(theron_v1_native_scene_tile_helper_step(&src,&bus,&cpu,&cycles)==
        THERON_NATIVE_TILE_HELPER_INVALID && cpu.pc==0xc1cd && cpu.sp==0xf4);
    free(track); free(ram); free(cd);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp; } cases[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false}
    };
    bool ran=false;
    for (unsigned i=0;i<sizeof cases/sizeof cases[0];i++) {
        const char *path=getenv(cases[i].env);
        if (path) { run(path,cases[i].md5,cases[i].jp); ran=true; }
    }
    if (ran) puts("PASS: authenticated actor inline prefix");
    return ran?0:77;
}
