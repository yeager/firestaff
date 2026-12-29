/* Instruction-boundary test using the authenticated JP Track 02 image.
 * The CPU entry is controlled for the test. It is not a gameplay capture. */
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_scene_main_init.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv)
{
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb"); assert(f);
    unsigned char *media=malloc(0x51800u); assert(media);
    assert(fread(media,1,0x51800u,f)==0x51800u); fclose(f);
    uint8_t ram[8192]={0}, cd[262144]={0}, bram[2048]={0};
    memcpy(cd,media+0x11800u,sizeof cd);
    memcpy(cd+6u*8192u,media+0x1d800u,8192u);
    memcpy(cd+5u*8192u,media+0x1b800u,8192u);
    TheronV1NativeSceneTileHelperSource helper={.entry_pc=0x5034,
        .type_pc=0x510c,.builder_pc=0x5142,.map3_pc=0x44e7,
        .product_pc=0x59b9,.divide_pc=0x5a74,.trampoline_pc=0x453a,
        .tag=0x54485031u};
#define COPY(field,pc) memcpy(helper.field,media+0x11800u+((pc)&8191u),sizeof helper.field)
    COPY(entry,0x5034u); COPY(type,0x510cu); COPY(builder,0x5142u);
    COPY(map3,0x44e7u); COPY(product,0x59b9u); COPY(divide,0x5a74u);
#undef COPY
    TheronV1NativeMainInitSource init={.wrapper_pc=0x45dd,.tag=0x4d494e31u};
    memcpy(init.mapper,media+0x11800u+(0x44e7u&8191u),sizeof init.mapper);
    memcpy(init.index_child,media+0x11800u+(0x51c5u&8191u),sizeof init.index_child);
    free(media);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram};
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* $7A at $51CB is PLY. It preserves A and sets N/Z from the
     * stacked original A, which becomes the subsequent indirect index. */
    const uint8_t values[]={0x00,0x80,0x06};
    for (unsigned i=0;i<sizeof values;i++) {
        uint8_t y=values[i];
        ram[0x1d1]=y;
        ram[0x1d2]=0x30; ram[0x1d3]=0x53;
        ram[0x1d4]=0x33; ram[0x1d5]=0x53;
        ram[0x1d6]=0x30; ram[0x1d7]=0xc2;
        TheronV1ColdCpu a={.pc=0x51cb,.sp=0xd0,.a=0x5a,.x=0x19,.y=0x11,.p=0x41};
        TheronV1ColdCpu b=a;
        unsigned ca,cb;
        TheronV1NativeMainInit state={.active=true,.target=0xc141};
        assert(theron_v1_native_main_init_step(&init,&state,&bus,&a,&ca)==THERON_MAIN_INIT_STEP);
        assert(theron_v1_native_game_command_step(&bus,&b,true,&cb));
        uint8_t expected=(uint8_t)(0x41u|(y&0x80u)|(y?0u:2u));
        assert(ca==4 && cb==4 && a.pc==0x51cc && b.pc==a.pc &&
            a.sp==0xd1 && b.sp==a.sp && a.a==0x5a && b.a==0x5a &&
            a.y==y && b.y==y && a.p==expected && b.p==expected);
    }
    memset(ram,0,sizeof ram);
    TheronV1ColdCpu cpu={.pc=0xc22e,.sp=0xe0,.a=0x44,.p=0};
    unsigned cycles;
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x5332 && cpu.sp==0xde);
    assert(ram[0x1e0]==0xc2 && ram[0x1df]==0x30);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==8 && cpu.pc==0x532c && cpu.sp==0xdc);
    assert(ram[0x1de]==0x53 && ram[0x1dd]==0x33);
    TheronV1ColdCpu entry=cpu;
    ram[0x1dd]^=1;
    assert(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(!memcmp(&cpu,&entry,sizeof cpu)); ram[0x1dd]^=1;
    cd[0x132d]^=1;
    assert(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    cd[0x132d]^=1;
    bus.mpr[6]=0x69;
    assert(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    bus.mpr[6]=0x6e;
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==2 && cpu.pc==0x532e && cpu.a==6 && cpu.sp==0xdc);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x51c5 && cpu.sp==0xda);
    assert(ram[0x1dc]==0x53 && ram[0x1db]==0x30);
    /* Execute the index child up to the builder call. */
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==3 && cpu.pc==0x51c6 && cpu.sp==0xd9);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==3 && cpu.pc==0x51c7 && cpu.sp==0xd8);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x5142 && cpu.sp==0xd6);
    /* Execute the real source builder against a controlled unit-test RAM.
     * Its inputs are not claimed to be a captured gameplay state. */
    ram[0]=0x5d; /* Controlled mapper base for the source builder. */
    unsigned steps=0;
    for (;;) {
        assert(steps++<10000u);
        uint16_t at=cpu.pc;
        TheronV1NativeSceneTileHelperResult r=theron_v1_native_scene_tile_helper_step(
            &helper,&bus,&cpu,&cycles);
        if (r==THERON_NATIVE_TILE_HELPER_INVALID || !cycles || cycles>29u)
            fprintf(stderr,"builder failed at %04x sp %02x steps %u result %d\n",at,cpu.sp,steps,r);
        assert(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles && cycles<=29u);
        if (r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN) break;
    }
    assert(cpu.pc==0x51ca && cpu.sp==0xd8);
    ram[0x3a]=0x50; ram[0x3b]=0x20;
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==4 && cpu.pc==0x51cb);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==4 && cpu.pc==0x51cc);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x51ce);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x5331 && cpu.sp==0xdc);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x5334 && cpu.sp==0xde);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==2 && cpu.pc==0x5335);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x5d91 && cpu.sp==0xdc);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x45dd && cpu.sp==0xda);
    /* Execute the real far wrapper and visibility target with the live
     * stack. Mapper base is the source bank used by this controlled test. */
    ram[0]=0x68;
    TheronV1NativePoseFar far={0};
    assert(theron_v1_native_pose_far_begin(&bus,&cpu,true,&far));
    unsigned far_steps=0;
    while (far.phase) {
        assert(far_steps++<1000u);
        if (far.phase==2u && cpu.pc!=0x4622u)
            assert(theron_v1_native_main_visibility_step(&init,&bus,&cpu,&cycles));
        else
            assert(theron_v1_native_pose_far_step(&bus,&cpu,true,&far,&cycles));
        assert(cycles && cycles<=7u);
    }
    assert(cpu.pc==0x5d96 && cpu.sp==0xdc && bus.mpr[6]==0x6e);
    assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
    assert(cycles==7 && cpu.pc==0x5338 && cpu.sp==0xde);
    ram[0xbc]=0x50; ram[0xbd]=0x20;
    const unsigned tail_cycles[]={2,7,2,2,2,7};
    for (unsigned i=0;i<sizeof tail_cycles/sizeof tail_cycles[0];i++) {
        assert(theron_v1_native_game_command_step(&bus,&cpu,true,&cycles));
        assert(cycles==tail_cycles[i]);
    }
    assert(cpu.pc==0xc231 && cpu.sp==0xe0);
    /* $5253 is HuC6280 CLA, which clears A and preserves P and Y.
     * $5254 ROL A then consumes the original carry. */
    bus.mpr[6]=0x6d;
    ram[0x1e8]=0x54; ram[0x1e9]=0xc3;
    const uint8_t outer[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
    memcpy(ram+0x1ea,outer,sizeof outer);
    TheronV1NativePoseFar cla_far={.caller=0x5d4a,.entry_sp=0xee,.phase=2};
    for (unsigned carry=0;carry<2;carry++) {
        cpu=(TheronV1ColdCpu){.pc=0x5253,.sp=0xe7,.a=0x93,.x=0x37,
            .y=0x6d,.p=(uint8_t)(0xc2u|carry)};
        assert(theron_v1_native_pose_target_step(&bus,&cpu,true,&cla_far,&cycles));
        assert(cycles==2 && cpu.pc==0x5254 && cpu.a==0 && cpu.x==0x37 &&
            cpu.y==0x6d && cpu.p==(uint8_t)(0xc2u|carry));
        assert(theron_v1_native_pose_target_step(&bus,&cpu,true,&cla_far,&cycles));
        assert(cycles==2 && cpu.pc==0x5255 && cpu.a==carry &&
            cpu.y==0x6d && (cpu.p&0x83u)==(carry?0u:2u));
    }
    puts("PASS: qualified JP movement index entry and return");
    return 0;
}
