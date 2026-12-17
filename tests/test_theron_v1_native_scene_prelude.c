#include "theron_v1_native_scene_prelude.h"
#include "theron_v1_native_scene_a000.h"
#include "theron_v1_scene_a000.h"
#include "theron_v1_scene_a097.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeScenePreludeSource src={0};
    TheronV1SceneA097Source projection={0};
    assert(theron_v1_native_scene_prelude_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_scene_prelude_read(track,(size_t)len,"00000000000000000000000000000000",&src));
    assert(theron_v1_scene_a097_read(track,(size_t)len,md5,&projection));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    memcpy(cd+8u*8192u+0x97u,src.prelude,sizeof src.prelude);
    memcpy(cd+(src.mapper_pc&0x1fffu),src.mapper,sizeof src.mapper);
    memcpy(cd+0x11du,projection.fill_pair,2);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x71,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Pose inputs correspond to the observed $A097 pose (2,3,1). */
    ram[0]=0x68; ram[0x40]=2; ram[0x41]=3; ram[0x3f]=1;
    TheronV1ColdCpu cpu={.pc=0xa097,.a=0x5a,.x=0x34,.y=0x12,.p=0x01,.sp=0xf0};
    TheronV1SceneA097 state={0};
    TheronV1SceneA097Ram view={.ram_2702=ram+0x702,.ram_size=8192-0x702,
        .zp3f=1,.zp40=2,.zp41=3,.mpr5=0x70};
    assert(theron_v1_scene_a097_begin(&state,&projection,&view,0x68,false)==THERON_A097_CALL_FIRST_A000);
    uint8_t expected[0xc0]; memcpy(expected,ram+0x702,sizeof expected);
    memset(ram+0x702,0,sizeof expected);
    unsigned total=0,steps=0,cycles=0;
    TheronV1NativeScenePreludeResult r=THERON_NATIVE_SCENE_PRELUDE_STEP;
    while (r==THERON_NATIVE_SCENE_PRELUDE_STEP && steps++<100) {
        uint16_t pc=cpu.pc;
        r=theron_v1_native_scene_prelude_step(&src,&bus,&cpu,&cycles);
        assert(r!=THERON_NATIVE_SCENE_PRELUDE_INVALID);
        if (pc==0xa0a3) assert(cycles==53);
        total+=cycles;
    }
    assert(r==THERON_NATIVE_SCENE_PRELUDE_CALL && cpu.pc==0xa000 && cpu.sp==0xee);
    assert(cpu.x==0x34 && cpu.y==0x12 && bus.mpr[5]==view.mpr5);
    assert(ram[0x28]==view.zp28 && !memcmp(ram+0x70f,expected+0x0d,13));
    assert(ram[0x1ef]==0xc8 && ram[0x1f0]==0xa0 && total>100);
    TheronV1NativeSceneA000Source call={0};
    TheronV1SceneA000Source camera={0};
    assert(theron_v1_native_scene_a000_read(track,(size_t)len,md5,&call));
    assert(theron_v1_scene_a000_read(track,(size_t)len,md5,&camera));
    memcpy(cd+8u*8192u,call.entry,sizeof call.entry);
    memcpy(cd+(call.helper_pc&0x1fffu),call.inline_helper,sizeof call.inline_helper);
    memcpy(cd+8u*8192u+0xc9u,camera.calls[0]+3,2);
    unsigned call_cycles=0;
    TheronV1NativeSceneA000Result cr=THERON_NATIVE_SCENE_A000_STEP;
    for (unsigned i=0;i<100 && cr==THERON_NATIVE_SCENE_A000_STEP;i++) {
        cr=theron_v1_native_scene_a000_step(&call,&bus,&cpu,&cycles);
        assert(cr!=THERON_NATIVE_SCENE_A000_INVALID);
        call_cycles+=cycles;
    }
    assert(cr==THERON_NATIVE_SCENE_A000_CALL && cpu.pc==call.camera_pc);
    assert(cpu.a==1 && cpu.x==2 && cpu.y==3 && cpu.sp==0xec);
    assert(ram[0x2f]==camera.calls[0][3] && ram[0x30]==camera.calls[0][4]);
    assert(ram[0x1ed]==0x0f && ram[0x1ee]==0xa0 && call_cycles>100);
    /* Every source call, including calls across the page boundary, must
     * remain valid for the inline-argument helper. */
    const uint16_t returns[]={0xa0c8,0xa0d0,0xa0d8,0xa0e0,0xa0e8,0xa0fd,
        0xa118,0xa139,0xa14f,0xa162,0xa172,0xa188,0xa19b};
    for (unsigned i=0;i<sizeof returns/sizeof returns[0];i++) {
        cpu=(TheronV1ColdCpu){.pc=0xa000,.sp=0xee};
        ram[0x1ef]=(uint8_t)returns[i]; ram[0x1f0]=(uint8_t)(returns[i]>>8);
        assert(theron_v1_native_scene_a000_step(&call,&bus,&cpu,&cycles)==THERON_NATIVE_SCENE_A000_STEP);
        assert(cpu.pc==call.helper_pc && cpu.sp==0xec);
    }
    cpu=(TheronV1ColdCpu){.pc=0xa000,.sp=0xee};
    ram[0x1ef]=0x18; ram[0x1f0]=0xa0;
    assert(theron_v1_native_scene_a000_step(&call,&bus,&cpu,&cycles)==THERON_NATIVE_SCENE_A000_INVALID);
    /* Exercise the authentic tail around the external $A000 call seam.
     * The callee is tested separately; here only its documented return
     * boundary and X result are supplied to cover both branch paths. */
    memcpy(cd+8u*8192u+0xcbu,src.tail,sizeof src.tail);
    cpu=(TheronV1ColdCpu){.pc=0xa0cb,.x=0x20,.sp=0xf0};
    const uint16_t call_pc[]={0xa0ce,0xa0d6,0xa0de,0xa0e6,0xa0fb,0xa116,
        0xa137,0xa14d,0xa160,0xa170,0xa186,0xa199};
    const uint16_t stores[]={0x2702,0x2703,0x2704,0x2706,0x2705,0x2708,
        0x270b,0x270d,0x270a,0x2707,0x270e,0x270c,0x2709};
    unsigned calls=0;
    for (unsigned i=0;i<500;i++) {
        uint16_t pc=cpu.pc;
        r=theron_v1_native_scene_prelude_tail_step(&src,&bus,&cpu,&cycles);
        assert(r!=THERON_NATIVE_SCENE_PRELUDE_INVALID);
        if (r==THERON_NATIVE_SCENE_PRELUDE_BOUNDARY) {
            assert(cpu.pc==0xa1be && cycles==0); break;
        }
        if (r==THERON_NATIVE_SCENE_PRELUDE_CALL) {
            assert(calls<12 && pc==call_pc[calls] && cpu.pc==0xa000 && cpu.sp==0xee);
            uint16_t ret=(uint16_t)(ram[0x100u+(uint8_t)(cpu.sp+1u)] |
                ((unsigned)ram[0x100u+(uint8_t)(cpu.sp+2u)]<<8));
            assert(ret==pc+2u);
            cpu.sp+=2; cpu.pc=(uint16_t)(ret+3u);
            cpu.x=(calls++ & 1u) ? 0x20u : 0u;
        }
    }
    assert(cpu.pc==0xa1be && calls==12 && cpu.sp==0xf0);
    for (unsigned i=0;i<13;i++) {
        unsigned addr=stores[i]-0x2000u;
        uint8_t expected_x=(i==0 || !(i&1u)) ? 0x20u : 0u;
        assert(ram[addr]==expected_x);
    }
    assert(ram[0x87f]==0xff);
    for (unsigned i=0;i<20;i++) assert(ram[0x883+i]==((i&3u) ? 0u : 0xffu));
    cpu.pc=0xa0cf;
    assert(theron_v1_native_scene_prelude_tail_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_SCENE_PRELUDE_INVALID);
    cpu.pc=0xa0cb; cd[8u*8192u+0xcbu]^=1;
    assert(theron_v1_native_scene_prelude_tail_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_SCENE_PRELUDE_INVALID);
    cd[8u*8192u+0xcbu]^=1;
    cpu.pc=0xa097; cpu.p=0x08;
    assert(theron_v1_native_scene_prelude_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_SCENE_PRELUDE_INVALID);
    cpu.p=0; cd[8u*8192u+0x97u]^=1;
    assert(theron_v1_native_scene_prelude_step(&src,&bus,&cpu,&cycles)==THERON_NATIVE_SCENE_PRELUDE_INVALID);
    free(track); free(ram); free(cd);
    printf("Native scene prelude: %u instructions, %u cycles\n",steps,total);
    return 0;
}

int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp,"b7afb338ad31be1025b53f9aff12d73a")) return 1;
    if (us && run(us,"f23601102138f87c33025877767ebf76")) return 1;
    return 0;
}
