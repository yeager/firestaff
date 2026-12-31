#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned writes; uint8_t values[256]; uint32_t ports[256]; } VdcWrites;
static bool record_vdc_write(void *ctx,uint32_t port,uint8_t value)
{
    VdcWrites *w=ctx;
    if (w->writes>=256u) return false;
    w->ports[w->writes]=port; w->values[w->writes++]=value;
    return true;
}

/* $4253 is reached through the panel's $40CC dispatcher. The saved
 * stream pointer is data, and varies with the preceding command. */
static void check_panel_return(const uint8_t *media,size_t size,const char *md5,bool jp)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,jp ? 0x263800u : 0x264000u,
        cd+24u*8192u,8192u));
    assert(scene_media_copy_user(media,size,md5,jp ? 0x265800u : 0x266000u,
        cd+25u*8192u,8192u));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint16_t pcs[]={0x4253,0x42bd,0x429d,0x429e,0x42a0,0x42a1,0x42a3,0x40f5};
    const unsigned ticks[]={7,7,4,4,4,4,4};
    const uint16_t pointers[]={0x4d60,0x856d,0x826d};
    for (unsigned p=0;p<sizeof pointers/sizeof pointers[0];p++) {
        ram[0x1fa]=0xbc; ram[0x1fb]=0x42;
        ram[0x1fc]=0x9c; ram[0x1fd]=0x42;
        ram[0x1fe]=(uint8_t)(pointers[p]>>8); ram[0x1ff]=(uint8_t)pointers[p];
        ram[0x1c]=0; ram[0x1d]=0;
        TheronV1ColdCpu cpu={.pc=0x4253,.sp=0xf9,.p=0};
        unsigned cycles;
        ram[0x1fa]^=1;
        assert(!theron_v1_native_stage_install_step(&bus,&cpu,&cycles));
        ram[0x1fa]^=1;
        for (unsigned i=0;i<7;i++) {
            assert(cpu.pc==pcs[i]);
            assert(theron_v1_native_stage_install_step(&bus,&cpu,&cycles));
            assert(cycles==ticks[i] && cpu.pc==pcs[i+1]);
        }
        assert(cpu.sp==0xff && ram[0x1c]==(uint8_t)pointers[p] &&
            ram[0x1d]==(uint8_t)(pointers[p]>>8));
    }
    /* The older $42C7 caller still returns through $42CA. */
    ram[0x1fa]=0xc9; ram[0x1fb]=0x42;
    ram[0x1fc]=0x85; ram[0x1fd]=0x6d;
    ram[0x1fe]=0x1d; ram[0x1ff]=0x40;
    TheronV1ColdCpu cpu={.pc=0x4253,.sp=0xf9,.p=0};
    unsigned cycles;
    assert(theron_v1_native_stage_install_step(&bus,&cpu,&cycles) &&
        cpu.pc==0x42ca && cpu.sp==0xfb && cycles==7);
    ram[0x1fa]=0xbc; ram[0x1fb]=0x42; ram[0x1fc]=0x9c; ram[0x1fd]=0x42;
    cd[24u*8192u+0x253u]^=1;
    assert(!theron_v1_native_stage_install_step(&bus,&cpu,&cycles));
    cd[24u*8192u+0x253u]^=1;
    bus.mpr[2]=0x82;
    assert(!theron_v1_native_stage_install_step(&bus,&cpu,&cycles));
    free(cd); free(ram);
}

/* $615B installs a different retry target after the cursor-reader
 * trampoline. The source stream pointer below the return frame is live data. */
static void check_alternate_install(const uint8_t *media,size_t size,const char *md5,bool jp)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,jp ? 0x263800u : 0x264000u,
        cd+24u*8192u,8192u));
    assert(scene_media_copy_user(media,size,md5,jp ? 0x265800u : 0x266000u,
        cd+25u*8192u,8192u));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1fc]=0x2a; ram[0x1fd]=0x43;
    ram[0x1fe]=0x6d; ram[0x1ff]=0x85;
    TheronV1ColdCpu cpu={.pc=0x615b,.sp=0xfb,.a=0x2a,.x=0x5b,.y=2};
    unsigned cycles;
    cd[25u*8192u+0x15bu]^=1;
    assert(!theron_v1_native_stage_install_step(&bus,&cpu,&cycles));
    cd[25u*8192u+0x15bu]^=1;
    ram[0x1fc]^=1;
    assert(!theron_v1_native_stage_install_step(&bus,&cpu,&cycles));
    ram[0x1fc]^=1;
    const uint16_t pcs[]={0x615b,0x615d,0x6160,0x6162,0x6165,0x6167,0x616a,0x432b};
    const unsigned ticks[]={2,5,2,5,2,5,7};
    for (unsigned i=0;i<7;i++) {
        assert(cpu.pc==pcs[i]);
        assert(theron_v1_native_stage_install_step(&bus,&cpu,&cycles));
        assert(cycles==ticks[i] && cpu.pc==pcs[i+1]);
    }
    const uint8_t vector[]={0x4c,0x6b,0x61};
    assert(!memcmp(cd+24u*8192u+0xd9u,vector,sizeof vector) && cpu.sp==0xfd);
    assert(theron_v1_native_joy_dispatch_step(&bus,&(TheronV1ColdCpu){0},&cycles)==false);
    cpu=(TheronV1ColdCpu){.pc=0x40d9,.sp=0xff};
    assert(theron_v1_native_joy_dispatch_step(&bus,&cpu,&cycles) &&
        cpu.pc==0x616b && cycles==4);
    cd[24u*8192u+0xdau]=0x6c;
    cpu=(TheronV1ColdCpu){.pc=0x40d9,.sp=0xff};
    assert(!theron_v1_native_joy_dispatch_step(&bus,&cpu,&cycles));
    free(cd); free(ram);
}

/* Exercise the nested $C141 caller using the authenticated source. The
 * register/RAM values are a constructed branch vector, not a cold snapshot. */
static void check_nested_c141(const uint8_t *media,size_t size,const char *md5,bool jp)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    size_t base=jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(media,size,md5,base,cd,8192));
    assert(scene_media_copy_user(media,size,md5,base+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x69,0x6a,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    TheronV1NativeMainInit state={.active=true,.saved_mpr=0x69};
    TheronV1ColdCpu cpu={.pc=0xc141,.sp=0xf6,.p=0,.x=0,.y=3};
    const uint8_t outer[]={jp?0x21:0x27,0x46,0x69,jp?0x89:0x8b,0x5d,
                           jp?0x09:0x0c,0x42,0x3f,0x40};
    memcpy(ram+0x1f7,outer,sizeof outer);
    ram[0x36]=ram[0x37]=0xff;
    unsigned cycles=0;
    bool helper=false,copy=false,callee=false;
    for (unsigned i=0;i<200;i++) {
        uint16_t at=cpu.pc;
        if (cpu.pc>=(jp?0x453a:0x4540) && cpu.pc<=(jp?0x4577:0x457d)) {
            if (at==(jp?0x453a:0x4540)) {
                helper=true;
                ram[0x100u+(uint8_t)(cpu.sp+1u)]^=1;
                assert(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
                ram[0x100u+(uint8_t)(cpu.sp+1u)]^=1;
            }
            assert(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
        } else {
            TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(
                &source,&state,&bus,&cpu,&cycles);
            assert(r!=THERON_MAIN_INIT_INVALID);
            if (at==0xc145) {
                copy=true; assert(cycles==29 && ram[0xba]==0xff && ram[0xbb]==0xff);
            }
            if (r==THERON_MAIN_INIT_FAR_CHILD && cpu.pc==0xc761) {
                assert(state.external_resume_pc==0xc1d1 && cycles==7);
                callee=true; break;
            }
        }
        assert(cycles);
    }
    assert(helper && copy && callee);
    /* Constructed $FFFF branch, using the authentic $C761 and $5B40 code.
     * The live JSR frame from the preceding source step is preserved. */
    assert(cpu.pc==0xc761 && state.external_resume_pc==0xc1d1);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_FAR_CHILD && cpu.pc==(jp?0x453a:0x4540));
    ram[0x100u+(uint8_t)(cpu.sp+1u)]^=1;
    assert(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
    ram[0x100u+(uint8_t)(cpu.sp+1u)]^=1;
    for (unsigned i=0;i<100 && cpu.pc!=(jp?0xc765:0xc765);i++)
        assert(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
    assert(cpu.pc==0xc765);
    ram[0x36]=ram[0x37]=0xff;
    ram[0xda]=0;
    cd[6u*8192u+0x761u]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    cd[6u*8192u+0x761u]^=1;
    for (unsigned i=0;i<150 && cpu.pc!=0xc7d4;i++) {
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            !=THERON_MAIN_INIT_INVALID);
        assert(cycles);
    }
    assert(cpu.pc==0xc7d4 && ram[0xad]==0xfe);
    for (unsigned i=0;i<4;i++) assert(ram[0xae + i]==0);
    /* Operand bytes cannot be entered as instructions. */
    cpu.pc=0xc766;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    /* The second byte of STX is an operand. */
    cpu.pc=jp ? 0x5b42 : 0x5b44;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    /* Both routes through $C7D4 use live byte arithmetic. */
    for (unsigned test=0;test<3;test++) {
        cpu.pc=0xc7d4; ram[0xb6]=test==2 ? 0x80 : 0;
        ram[0xb7]=0; ram[0xba]=test==1 ? 2 : 0; ram[0xb8]=1;
        TheronV1NativeMainInitResult r=THERON_MAIN_INIT_STEP;
        for (unsigned i=0;i<32 && r==THERON_MAIN_INIT_STEP && cpu.pc!=0xc7f4 && cpu.pc!=0xc852;i++)
            r=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
        assert(r==THERON_MAIN_INIT_STEP);
        assert(cpu.pc==(test==0 ? 0xc7f4 : 0xc852));
    }
    /* Non-sentinel $C79F calls the regional $5136/$513B wrapper.
     * Its BSR pushes the raw return, not the following address. */
    cpu.pc=0xc79f; cpu.sp=0xed;
    for (unsigned i=0;i<3;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            !=THERON_MAIN_INIT_INVALID);
    assert(cpu.pc==(jp ? 0x5136 : 0x513b));
    cd[(jp ? 0x1136u : 0x113bu)]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    cd[(jp ? 0x1136u : 0x113bu)]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_FAR_CHILD);
    assert(cpu.pc==(jp ? 0x5142 : 0x5147) && cycles==8);
    assert(ram[0x1ea]==(jp ? 0x37 : 0x3c) && ram[0x1eb]==0x51);
    /* Supply the builder's return state and verify the source wrapper. */
    cpu.pc=(uint16_t)(jp ? 0x5138 : 0x513d); cpu.sp=0xeb; cpu.a=0x5a;
    ram[0x3a]=0x12; ram[0x3b]=0x34;
    for (unsigned i=0;i<3;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            !=THERON_MAIN_INIT_INVALID);
    assert(cpu.pc==0xc7a6 && cpu.sp==0xed && ram[0x5f]==0x5a &&
        ram[0x5d]==0x12 && ram[0x5e]==0x34);
    /* A previous far call has patched the JSR operand in the live wrapper. */
    cd[(source.wrapper_pc&8191u)+0x43u]=0x99;
    cd[(source.wrapper_pc&8191u)+0x44u]=0xdd;
    /* Both visibility far calls preserve the outer wrapper's bank.
     * Return from the target is supplied explicitly for this wrapper test. */
    for (unsigned route=0;route<2;route++) {
        cpu=(TheronV1ColdCpu){.pc=route ? 0xc7f4 : 0xc7a6,.sp=0xed};
        state=(TheronV1NativeMainInit){.active=true,.saved_mpr=0x6b};
        bus.mpr[6]=0x6e; ram[0]=0x69; ram[0x5d]=0; ram[0x5e]=0x22;
        bool target=false;
        for (unsigned i=0;i<100;i++) {
            TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(
                &source,&state,&bus,&cpu,&cycles);
            assert(r!=THERON_MAIN_INIT_INVALID);
            if (r==THERON_MAIN_INIT_FAR_CHILD && cpu.pc==(route ? 0xcc2b : 0xcaed)) {
                target=true; break;
            }
        }
        assert(target && state.inner && bus.mpr[6]==(route ? 0x6d : 0x70));
        cpu.sp=(uint8_t)(cpu.sp+2u);
        cpu.pc=(uint16_t)(source.wrapper_pc+0x45u);
        for (unsigned i=0;i<5 && state.inner;i++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                !=THERON_MAIN_INIT_INVALID);
        assert(!state.inner && state.active && bus.mpr[6]==0x6e &&
            cpu.pc==(route ? 0xc804 : 0xc7bf));
    }
    /* Post-wrapper continuations use constructed CPU and RAM state. */
    state=(TheronV1NativeMainInit){.active=true,.saved_mpr=0x6b};
    bus.mpr[6]=0x6e;
    cpu=(TheronV1ColdCpu){.pc=0xc7bf,.sp=0xec,.a=0};
    ram[0x1ed]=3; ram[0x1ee]=0xd0; ram[0x1ef]=0xc1; ram[0xac]=0;
    for (unsigned i=0;i<20 && cpu.pc!=0xc1d1;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            !=THERON_MAIN_INIT_INVALID);
    assert(cpu.pc==0xc1d1 && cpu.sp==0xef && (cpu.p&2u));
    cpu=(TheronV1ColdCpu){.pc=0xc804,.sp=0xed,.a=0};
    ram[0xae]=1; ram[0xaf]=2;
    bool reference=false;
    for (unsigned i=0;i<100;i++) {
        TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(
            &source,&state,&bus,&cpu,&cycles);
        assert(r!=THERON_MAIN_INIT_INVALID);
        if (r==THERON_MAIN_INIT_FAR_CHILD && cpu.pc==(jp ? 0x5034 : 0x5039)) {
            reference=true; break;
        }
    }
    assert(reference && state.external_resume_pc==0xc861);
    assert(ram[0x100u+(uint8_t)(cpu.sp+1u)]==0x60 &&
        ram[0x100u+(uint8_t)(cpu.sp+2u)]==0xc8);
    cpu.pc=0xc805;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    cd[6u*8192u+0x804u]^=1; cpu.pc=0xc804;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    cd[6u*8192u+0x804u]^=1;
    /* Supply the reference return and check both $C861 branches. */
    for(unsigned sentinel=0;sentinel<2;sentinel++) {
        cpu=(TheronV1ColdCpu){.pc=0xc861,.sp=0xed};
        ram[0x36]=sentinel ? 0xfe : 0; ram[0x37]=0xff;
        TheronV1NativeMainInitResult r=THERON_MAIN_INIT_STEP;
        for(unsigned i=0;i<12 && r==THERON_MAIN_INIT_STEP &&
            cpu.pc!=0xc8cc;i++)
            r=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
        if(sentinel) assert(r==THERON_MAIN_INIT_STEP && cpu.pc==0xc8cc);
        else assert(r==THERON_MAIN_INIT_FAR_CHILD && cpu.pc==(jp ? 0x510c : 0x5111) &&
            state.external_resume_pc==0xc877);
    }
    /* $C8CC handles the empty and populated neighbour lists. */
    state=(TheronV1NativeMainInit){.active=true,.saved_mpr=0x6b};
    bus.mpr[6]=0x6e;
    cpu=(TheronV1ColdCpu){.pc=0xc8cc,.sp=0xed};
    ram[0xaa]=0; ram[0x1ee]=0xd0; ram[0x1ef]=0xc1;
    for(unsigned i=0;i<4;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            !=THERON_MAIN_INIT_INVALID);
    assert(cpu.pc==0xc1d1 && cpu.sp==0xef && (cpu.p&2u));
    cpu=(TheronV1ColdCpu){.pc=0xc8cc,.sp=0xed};
    ram[0xaa]=1; ram[0xb6]=0x10; ram[0xb7]=0x20;
    for(unsigned i=0;i<4;i++) ram[0xb2u+i]=(uint8_t)(i+1u);
    for(unsigned i=0;i<12 && cpu.pc!=0xc85a;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            !=THERON_MAIN_INIT_INVALID);
    assert(cpu.pc==0xc85a && !ram[0xaa] && ram[0xa9]==0x10 &&
        ram[0xbb]==0x11 && ram[0xa8]==0x20 && ram[0xb9]==0x20 &&
        ram[0xae]==1 && ram[0xb1]==4);
    /* Both $C877 type outcomes retain the actual nested JSR frame. */
    for(unsigned match=0;match<2;match++) {
        cpu=(TheronV1ColdCpu){.pc=0xc877,.sp=0xed,.a=match?0x0e:0};
        TheronV1NativeMainInitResult r=THERON_MAIN_INIT_STEP;
        for(unsigned i=0;i<12 && r==THERON_MAIN_INIT_STEP;i++)
            r=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
        assert(r==THERON_MAIN_INIT_FAR_CHILD &&
            cpu.pc==(match ? (jp ? 0x532c : 0x5331) : (jp ? 0x5179 : 0x517e)));
        assert(state.external_resume_pc==(match ? 0xc87e : 0xc8ca));
    }
    cpu=(TheronV1ColdCpu){.pc=(uint16_t)(jp ? 0x532c : 0x5331),.sp=0xed};
    for(unsigned i=0;i<2;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            !=THERON_MAIN_INIT_INVALID);
    assert(cpu.pc==(jp ? 0x51c5 : 0x51ca) && cpu.a==6 && cycles==7);
    cd[6u*8192u+0x877u]^=1; cpu.pc=0xc877;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    cd[6u*8192u+0x877u]^=1;
    free(cd); free(ram);
}

/* The US actor loop branches around the increment when its predicate is
 * nonzero. The instructions and return frame are checked independently. */
/* The focused renderer test records VDC writes without a video host. */
static bool actor_vdc_read(void *context,uint32_t port,uint8_t *value)
{
    (void)context;
    if(port!=0x1fe002u && port!=0x1fe003u) return false;
    *value=0;
    return true;
}
static bool actor_vdc_write(void *context,uint32_t port,uint8_t value)
{
    (void)value;
    if((port>>13)!=0xffu) return false;
    ++*(unsigned *)context;
    return true;
}
static void check_us_actor_branch(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    /* The inline copier resides in bank $68. */
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192u));
    assert(scene_media_copy_user(media,size,md5,0x82000u+5u*8192u,cd+5u*8192u,8192u));
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192u));
    assert(scene_media_copy_user(media,size,md5,0x82000u+3u*8192u,cd+3u*8192u,8192u));
    assert(scene_media_copy_user(media,size,md5,0x82000u+2u*8192u,cd+2u*8192u,8192u));
    assert(scene_media_copy_user(media,size,md5,0x82000u+8u*8192u,cd+8u*8192u,8192u));
    /* The nested builder selects tables in the authentic $73/$74 banks. */
    assert(scene_media_copy_user(media,size,md5,0x82000u+11u*8192u,cd+11u*8192u,8192u));
    assert(scene_media_copy_user(media,size,md5,0x82000u+12u*8192u,cd+12u*8192u,8192u));
    unsigned vdc_writes=0;
    TheronV1SceneColdBusStorage storage={.read_other=actor_vdc_read,.write_other=actor_vdc_write,.other_context=&vdc_writes,.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0x02,0x41};
    memcpy(ram+0x1fb,frame,sizeof frame);
    TheronV1NativeMainInit state={.active=true,.saved_mpr=0x69,.target=0xd342};
    assert(theron_v1_native_main_init_owns_irq_actor(true,&source,&state,0xd342,0x6d));
    assert(!theron_v1_native_main_init_owns_irq_actor(false,&source,&state,0xd342,0x6d));
    assert(!theron_v1_native_main_init_owns_irq_actor(true,&source,&state,0xd347,0x6d));
    assert(!theron_v1_native_main_init_owns_irq_actor(true,&source,&state,0xd342,0x6b));
    state.inner=true;
    assert(!theron_v1_native_main_init_owns_irq_actor(true,&source,&state,0xd342,0x6d));
    state.inner=false; state.target=0xd1cc;
    assert(!theron_v1_native_main_init_owns_irq_actor(true,&source,&state,0xd342,0x6d));
    state.target=0xd342;
    source.wrapper_pc=0x45dd;
    assert(!theron_v1_native_main_init_owns_irq_actor(true,&source,&state,0xd342,0x6d));
    source.wrapper_pc=0x45e3;

    TheronV1ColdCpu cpu={.pc=0xd34f,.sp=0xfa,.p=1,.a=0x50,.x=1};
    unsigned cycles=0;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd363 && cycles==4);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd365 && cycles==2);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd367 && cycles==2);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd369 && cycles==2);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd383 && cycles==4);
    ram[0x1fb]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    ram[0x1fb]^=1;
    /* $5D87 invokes the inline $C141 descriptor, preserving the actor bank
     * and the local caller frame through the wrapper's adjusted return. */
    {
        ram[0]=0x68; /* $2000 is the far-bank base. */
        const uint8_t outer[]={0x27,0x46,0x69,0x02,0x41};
        memcpy(ram+0x1f5,(const uint8_t[]){0x05,0xce},2);
        memcpy(ram+0x1f7,outer,sizeof outer);
        cpu=(TheronV1ColdCpu){.pc=0x5d87,.sp=0xf4,.p=1};
        state=(TheronV1NativeMainInit){.active=true,.saved_mpr=0x69,.target=0xd342};
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP && cpu.pc==source.wrapper_pc && cpu.sp==0xf2);
        for(unsigned i=0;i<80 && cpu.pc!=0xc141;i++) {
            uint16_t pc=cpu.pc;
            TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
            if(r!=THERON_MAIN_INIT_STEP) fprintf(stderr,"wrapper failed pc=%04x sp=%02x r=%d mpr=%02x target=%04x next=%04x a=%02x y=%02x\n",pc,cpu.sp,r,bus.mpr[6],state.target,state.next_pc,cpu.a,cpu.y);
            assert(r==THERON_MAIN_INIT_STEP);
        }
        assert(cpu.pc==0xc141 && bus.mpr[6]==0x6e && state.target==0xc141 &&
               state.next_pc==0x5d8c && state.inner_saved_mpr==0x6d);
        {
            TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
            assert(r==THERON_MAIN_INIT_FAR_CHILD && cpu.pc==0x4540);
            /* The helper must reject a corrupted nested saved-bank frame. */
            unsigned saved=0x100u+(uint8_t)(cpu.sp+5u);
            ram[saved]^=1u;
            assert(!theron_v1_native_game_command_helper_step(&bus,&cpu,false,&cycles));
            ram[saved]^=1u;
            for(unsigned i=0;i<100 && cpu.pc!=0xc145;i++)
                assert(theron_v1_native_game_command_helper_step(&bus,&cpu,false,&cycles));
            assert(cpu.pc==0xc145);
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                ==THERON_MAIN_INIT_STEP && cpu.pc==0xc14c);
            TheronV1ColdCpu saved_cpu=cpu;
            TheronV1NativeMainInit saved_state=state;
            uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
            bool child=false, entered=false, leaf=false;
            for(unsigned i=0;i<240 && !child;i++) {
                uint16_t at=cpu.pc;
                if(at==0xc0ecu) {
                    entered=true;
                    /* Exercise the source's type-four call with the same
                     * nested caller frame and authentic instruction bytes. */
                    TheronV1ColdCpu probe=cpu;
                    TheronV1NativeMainInit ps=state;
                    uint8_t snapshot[8192]; memcpy(snapshot,ram,sizeof snapshot);
                    ram[0x37]=0x10;
                    TheronV1NativeMainInitResult pr=THERON_MAIN_INIT_STEP;
                    uint8_t mpr3=bus.mpr[3],mpr4=bus.mpr[4];
                    bool builder=false,product=false,mapper=false;
                    for(unsigned j=0;j<30000 && pr==THERON_MAIN_INIT_STEP &&
                        probe.pc!=0x534eu;j++) {
                        if(probe.pc==0x5147u) {
                            builder=true;
                            unsigned bank=0x100u+(uint8_t)(probe.sp+7u);
                            ram[bank]^=1u;
                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                ==THERON_MAIN_INIT_INVALID);
                            ram[bank]^=1u;
                        }
                        if(probe.pc==0x59bbu) product=true;
                        if(probe.pc==0x44edu) mapper=true;
                        pr=theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles);
                    }
                    assert(pr==THERON_MAIN_INIT_STEP && probe.pc==0x534eu &&
                           builder && product && mapper && bus.mpr[4]==0x73u);
                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,mpr3));
                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,4,mpr4));
                    ram[0x14]=0; ram[0x15]=0x23;
                    ram[0x302]=0x36; ram[0x303]=0x42;
                    for(unsigned j=0;j<6;j++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x5357u && probe.x==0x36u && probe.y==0x42u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc0f6u);
                    for(unsigned j=0;j<100 && probe.pc!=0xc23fu;j++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc23fu);
                    /* Direct cold startup retains the root far frame. */
                    {
                        TheronV1ColdCpu direct=probe;
                        TheronV1NativeMainInit state=ps;
                        uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
                        state.next_pc=0;
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&direct,&cycles)
                            ==THERON_MAIN_INIT_STEP && direct.pc==0x50f6u);
                        ram[0x100u+(uint8_t)(direct.sp+9u)]=0x69u;
                        unsigned ret=0x100u+(uint8_t)(direct.sp+1u);
                        ram[ret]^=1u;
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&direct,&cycles)
                            ==THERON_MAIN_INIT_INVALID);
                        ram[ret]^=1u;
                        for(unsigned k=0;k<12 && direct.pc!=0xc242u;k++)
                            assert(theron_v1_native_main_init_step(&source,&state,&bus,&direct,&cycles)
                                ==THERON_MAIN_INIT_STEP);
                        assert(direct.pc==0xc242u);
                        memcpy(ram,saved,sizeof saved);
                    }
                    /* Exercise the alternate source branch with controlled
                     * comparison operands, then restore the captured frame. */
                    TheronV1ColdCpu before_gate=probe;
                    TheronV1NativeMainInit before_c28a_state=ps;
                    uint8_t c28a_ram[8192]; memcpy(c28a_ram,ram,sizeof c28a_ram);
                    probe.x=1; probe.y=1; ram[0x2d]=2; ram[0x2e]=2;
                    for(unsigned j=0;j<20 && probe.pc!=0x5100u;j++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x5100u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0x50ccu);
                    assert(ram[0x100u+(uint8_t)(probe.sp+1u)]==0x01u &&
                           ram[0x100u+(uint8_t)(probe.sp+2u)]==0x51u);
                    uint8_t c28a_mpr3=bus.mpr[3];
                    for(unsigned j=0;j<100 && probe.pc!=0x5102u;j++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x5102u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0x5103u && probe.y==0u);
                    /* The isolated bus has no live VRAM-derived tile page.
                     * Supply a mapped RAM operand to exercise LDA ($14),Y. */
                    ram[0x14]=0x00; ram[0x15]=0x22; ram[0x200]=0xa5;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0x5105u && probe.a==0xa5u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc242u);
                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,c28a_mpr3));
                    probe=before_gate; ps=before_c28a_state; memcpy(ram,c28a_ram,sizeof c28a_ram);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0x50f6u);
                    unsigned saved_return=0x100u+(uint8_t)(probe.sp+1u);
                    ram[saved_return]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[saved_return]^=1u;
                    for(unsigned j=0;j<12 && probe.pc!=0xc242u;j++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc242u && probe.a==0);
                    bool copied=false, selected=false;
                    TheronV1ColdCpu at_select={0};
                    TheronV1NativeMainInit select_state={0};
                    uint8_t select_ram[8192];
                    for(unsigned k=0;k<200 && probe.pc!=0xc4dcu && probe.pc!=0xc6fcu;k++) {
                        if(probe.pc==0xc48eu) {
                            copied=true;
                            unsigned ret=0x100u+(uint8_t)(probe.sp+1u);
                            ram[ret]^=1u;
                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                ==THERON_MAIN_INIT_INVALID);
                            ram[ret]^=1u;
                        }
                        if(probe.pc==0xc49du) selected=true;
                        if(probe.pc==0xc4a3u) {
                            at_select=probe; select_state=ps; memcpy(select_ram,ram,sizeof select_ram);
                        }
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(copied && selected && (probe.pc==0xc4dcu || probe.pc==0xc6fcu));
                    assert(probe.pc==0xc6fcu);
                    unsigned saved_ret=0x100u+(uint8_t)(probe.sp+1u);
                    ram[saved_ret]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[saved_ret]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc6feu && probe.a==0u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc14eu);
                    for(unsigned k=0;k<8 && probe.pc!=0x457eu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x457eu);
                    unsigned saved_frame=0x100u+(uint8_t)(probe.sp+1u);
                    ram[saved_frame]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[saved_frame]^=1u;
                    /* Seed the isolated trampoline's saved scratch window. */
                    ram[0xd6]=0x40;
                    ram[0x33f]=9;
                    for(unsigned k=0;k<9;k++) ram[0x336+k]=(uint8_t)(0x88u-k);
                    for(unsigned k=0;k<32 && probe.pc!=0x4628u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x4628u);
                    for(unsigned k=0;k<9;k++) assert(ram[0xb3+k]==(uint8_t)(0x88u-k));
                    for(unsigned k=0;k<8 && probe.pc!=0x5d8cu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x5d8cu && bus.mpr[6]==0x6du);
                    /* Drive the source's alternate slot selection using
                     * controlled comparison operands in the isolated bus. */
                    assert(at_select.pc==0xc4a3u);
                    probe=at_select; ps=select_state; memcpy(ram,select_ram,sizeof select_ram);
                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6eu));
                    ram[0xb0]=1; ram[0xaf]=0; ram[0xda]=1; ram[0xba]=0xff; ram[0xbb]=0xff;
                    for(unsigned k=0;k<8 && probe.pc!=0xc4dcu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc4dcu);
                    for(unsigned k=0;k<20 && probe.pc!=0xc501u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc501u);
                    /* The alternate slot path calls the inline far target
                     * with both the original B2 and current A on the stack. */
                    probe=at_select; ps=select_state; memcpy(ram,select_ram,sizeof select_ram);
                    ram[0xb0]=1; ram[0xaf]=0; ram[0xda]=1; ram[0xba]=0;
                    ram[0xbb]=0xff; ram[0xba]=0xff; ram[0xb2]=1; ram[0xd8f]=0x18;
                    for(unsigned k=0;k<32 && probe.pc!=0xc4f6u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc4f6u);
                    for(unsigned k=0;k<2;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc4f8u && probe.a==0);
                    unsigned saved_a=0x100u+(uint8_t)(probe.sp+1u);
                    assert(ram[saved_a]==0x18);
                    ram[0x100u+(uint8_t)(probe.sp+3u)]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[0x100u+(uint8_t)(probe.sp+3u)]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0x45e3u && ps.inner);
                    for(unsigned k=0;k<64 && probe.pc!=0xd0f8u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xd0f8u && ps.target==0xd0f8u && bus.mpr[6]==0x6eu);
                    saved_a=0x100u+(uint8_t)(probe.sp+4u);
                    assert(ram[saved_a]==0xfcu && ram[saved_a+1u]==0xc4u);
                    ram[saved_a]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[saved_a]^=1u;
                    ram[0xad]=0; ram[0xaf]=0; ram[0xb8]=0;
                    bool helper=false;
                    for(unsigned k=0;k<64 && probe.pc!=0xd0fcu;k++) {
                        if(probe.pc==0x4540u) helper=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(helper && probe.pc==0xd0fcu);
                    TheronV1ColdCpu after_helper=probe;
                    TheronV1NativeMainInit after_helper_state=ps;
                    uint8_t after_helper_ram[8192]; memcpy(after_helper_ram,ram,sizeof after_helper_ram);
                    ram[0xd8f]=1; /* Controlled zero difference after DEC. */
                    for(unsigned k=0;k<8 && probe.pc!=0xd121u;k++) {
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(probe.pc==0xd121u && ram[0xd8f]==0);
                    ram[0xd91]=2; ram[0xd92]=1;
                    for(unsigned k=0;k<12 && probe.pc!=0x457eu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x457eu && ram[0xd91]==1 && ram[0xd92]==0);
                    probe=after_helper; ps=after_helper_state; memcpy(ram,after_helper_ram,sizeof after_helper_ram);
                    ram[0xd8f]=0x18;
                    for(unsigned k=0;k<24 && probe.pc!=0xd119u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xd119u && ram[0xd8f]==0x17u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xd142u);
                    for(unsigned k=0;k<12 && probe.pc!=0x5b34u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x5b34u);
                    /* CLX supplies X=0. A controlled Y=1 exercises the
                     * 256-byte TII with the original caller frame. */
                    probe.x=0; probe.y=1;
                    for(unsigned k=0;k<2;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0x5b3au);
                    uint8_t slo,shi,dlo,dhi,expected[256],actual;
                    assert(theron_v1_scene_cold_bus_read(&bus,0x5b3b,&slo));
                    assert(theron_v1_scene_cold_bus_read(&bus,0x5b3c,&shi));
                    assert(theron_v1_scene_cold_bus_read(&bus,0x5b3d,&dlo));
                    assert(theron_v1_scene_cold_bus_read(&bus,0x5b3e,&dhi));
                    uint16_t src=(uint16_t)(slo|((unsigned)shi<<8));
                    uint16_t dst=(uint16_t)(dlo|((unsigned)dhi<<8));
                    for(unsigned q=0;q<256;q++)
                        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(src+q),&expected[q]));
                    assert(theron_v1_scene_cold_bus_write(&bus,0x5b40,0));
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    assert(theron_v1_scene_cold_bus_write(&bus,0x5b40,1));
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0x5b41u && cycles==1553u);
                    for(unsigned q=0;q<256;q++)
                        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(dst+q),&actual)
                            && actual==expected[q]);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xd11bu);
                    unsigned transfers=1;
                    for(unsigned k=0;k<256 && probe.pc!=0xc501u;k++) {
                        if(probe.pc==0x5b3au) ++transfers;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(transfers==4 && probe.pc==0xc501u && bus.mpr[6]==0x6eu);
                    for(unsigned k=0;k<64 && probe.pc!=0xd156u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xd156u && ps.inner && bus.mpr[6]==0x6eu);
                    bool inline_copy=false, transfer=false;
                    for(unsigned k=0;k<80 && probe.pc!=0xd165u;k++) {
                        if(probe.pc==0x4540u) inline_copy=true;
                        if(probe.pc==0xd15eu) {
                            transfer=true;
                            uint8_t lo,hi,lo2,hi2;
                            assert(theron_v1_scene_cold_bus_read(&bus,0x208a,&lo) &&
                                   theron_v1_scene_cold_bus_read(&bus,0x208b,&hi));
                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                ==THERON_MAIN_INIT_STEP && probe.pc==0xd165u &&
                                theron_v1_scene_cold_bus_read(&bus,0x20b6,&lo2) && lo2==lo &&
                                theron_v1_scene_cold_bus_read(&bus,0x20b7,&hi2) && hi2==hi);
                            continue;
                        }
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(inline_copy && transfer && probe.pc==0xd165u);
                    TheronV1ColdCpu after_d156=probe;
                    TheronV1NativeMainInit after_d156_state=ps;
                    uint8_t after_d156_ram[8192]; memcpy(after_d156_ram,ram,sizeof after_d156_ram);
                    ram[0xd8f]=0;
                    for(unsigned k=0;k<2;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xd1b7u);
                    probe=after_d156; ps=after_d156_state; memcpy(ram,after_d156_ram,sizeof after_d156_ram);
                    for(unsigned k=0;k<16 && probe.pc!=0xd17eu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xd17eu);
                    bool loop=false,returned=false;
                    for(unsigned k=0;k<2048 && probe.pc!=0xc51fu;k++) {
                        if(probe.pc==0xd17eu) loop=true;
                        if(probe.pc==0xd1b7u) returned=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(loop && returned && probe.pc==0xc51fu && !ps.inner &&
                           ps.target==0xc141u && ps.inner_saved_mpr==0x6du && bus.mpr[6]==0x6eu);
                    bool nested=false, popped=false;
                    for(unsigned k=0;k<8192 && probe.pc!=0xc55cu;k++) {
                        if(probe.pc==0xd156u) nested=true;
                        if(probe.pc==0xc559u) popped=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(nested && popped && probe.pc==0xc55cu);
                    assert(!ps.inner && bus.mpr[6]==0x6eu);
                    for(unsigned k=0;k<256 && probe.pc!=0xc565u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc565u);
                    TheronV1ColdCpu at_geom=probe;
                    TheronV1NativeMainInit geom_state=ps;
                    uint8_t geom_ram[8192]; memcpy(geom_ram,ram,sizeof geom_ram);
                    ram[0xb6]=0x80;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc593u && cycles==8);
                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6eu));
                    probe=at_geom; ps=geom_state; memcpy(ram,geom_ram,sizeof geom_ram);
                    ram[0xb6]=0; ram[0xba]=0xff; ram[0xbb]=0xff;
                    for(unsigned k=0;k<8 && probe.pc!=0xc576u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc576u);
                    unsigned setup_sp=probe.sp;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc158u);
                    for(unsigned k=0;k<16 && probe.pc!=0xc162u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc162u && probe.sp==(uint8_t)(setup_sp-2u));
                    TheronV1NativeMainInitResult handoff=THERON_MAIN_INIT_STEP;
                    for(unsigned k=0;k<100 && handoff==THERON_MAIN_INIT_STEP;k++)
                        handoff=theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles);
                    assert(handoff==THERON_MAIN_INIT_FAR_CHILD && probe.pc==0xc23eu &&
                           ps.inner && ps.target==0xc23eu && bus.mpr[6]==0x6du &&
                           ps.inner_saved_mpr==0x6eu);
                    bool inline_23=false;
                    for(unsigned k=0;k<100 && probe.pc!=0xc242u;k++) {
                        if(probe.pc==0x4540u) inline_23=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(inline_23 && probe.pc==0xc242u);
                    TheronV1ColdCpu at_242=probe;
                    TheronV1NativeMainInit state_242=ps;
                    uint8_t ram_242[8192]; memcpy(ram_242,ram,sizeof ram_242);
                    ram[0x36]=0; ram[0x37]=0x18;
                    for(unsigned k=0;k<32 && probe.pc!=0xc26cu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc26cu && ram[0xa8]==0 && ram[0xa9]==0x18 &&
                           ram[0xbb]==0x06u);
                    TheronV1ColdCpu at_query=probe;
                    TheronV1NativeMainInit query_state=ps;
                    uint8_t query_ram[8192]; memcpy(query_ram,ram,sizeof query_ram);
                    ram[0x36]=0xff; ram[0x37]=0xff; ram[0xad]=1;
                    bool query_seen=false;
                    for(unsigned k=0;k<32 && probe.pc!=0xc28au;k++) {
                        if(probe.pc==0x5bc8u) query_seen=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(query_seen && probe.pc==0xc28au && ram[0x54]==0xffu);
                    {
                    TheronV1ColdCpu c28a_cpu=probe;
                    TheronV1NativeMainInit c28a_state=ps;
                    uint8_t c28a_ram[8192]; memcpy(c28a_ram,ram,sizeof c28a_ram);
                    uint8_t c28a_mpr[8]; memcpy(c28a_mpr,bus.mpr,sizeof c28a_mpr);
                    probe.x=1; probe.y=1; ram[0x2d]=2; ram[0x2e]=2;
                    ram[0x2a]=0; ram[0x2b]=0x23; ram[0x300]=0; ram[0x301]=0x23;
                    ram[0x2c]=0; ram[0x33]=0;
                    bool lookup_seen=false;
                    for(unsigned k=0;k<256 && probe.pc!=0xc28du;k++) {
                        if(probe.pc==0x50ccu) lookup_seen=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(lookup_seen && probe.pc==0xc28du);
                    {
                        TheronV1ColdCpu at_28d=probe;
                        TheronV1NativeMainInit state_28d=ps;
                        uint8_t ram_28d[8192],mpr_28d[8];
                        memcpy(ram_28d,ram,sizeof ram_28d); memcpy(mpr_28d,bus.mpr,8);
                        for(unsigned branch=0;branch<2;branch++) {
                            probe=at_28d; ps=state_28d;
                            memcpy(ram,ram_28d,sizeof ram_28d); memcpy(bus.mpr,mpr_28d,8);
                            probe.a=branch?0xe0u:0u; ram[0x37]=0x12u;
                            bool face_seen=false;
                            for(unsigned k=0;k<40 && probe.pc!=0x5039u;k++) {
                                if(probe.pc==0x5109u) face_seen=true;
                                assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                    ==THERON_MAIN_INIT_STEP);
                            }
                            assert(probe.pc==0x5039u && face_seen==!branch);
                            assert(ram[0xb1]==(branch?0xe0u:0u) && ram[0xb9]==0 && ram[0xb6]==0);
                            assert(ram[0x100u+(uint8_t)(probe.sp+1u)]==0xa8u &&
                                   ram[0x100u+(uint8_t)(probe.sp+2u)]==0xc2u);
                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                ==THERON_MAIN_INIT_STEP && probe.pc==0x5040u);
                            assert(ram[0x100u+(uint8_t)(probe.sp+1u)]==0x3au &&
                                   ram[0x100u+(uint8_t)(probe.sp+2u)]==0x50u);
                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                ==THERON_MAIN_INIT_STEP && probe.pc==0x4fc7u);
                            assert(ram[0x100u+(uint8_t)(probe.sp+1u)]==0x42u &&
                                   ram[0x100u+(uint8_t)(probe.sp+2u)]==0x50u);
                            /* The inline copy at $4FC7 consumes the three-byte descriptor. */
                            ram[0xd6]=0x20u;
                            for(unsigned k=0;k<64 && probe.pc!=0x4fcbu;k++) {
                                assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                    ==THERON_MAIN_INIT_STEP);
                            }
                            assert(probe.pc==0x4fcbu &&
                                   ram[0x100u+(uint8_t)(probe.sp+1u)]==0x7du);
                            {
                                TheronV1ColdCpu at_4fcb=probe;
                                TheronV1NativeMainInit state_4fcb=ps;
                                uint8_t ram_4fcb[8192],mpr_4fcb[8]; memcpy(ram_4fcb,ram,sizeof ram_4fcb);
                                memcpy(mpr_4fcb,bus.mpr,sizeof mpr_4fcb);
                                probe.x=1; probe.y=1; ram[0x2d]=2; ram[0x2e]=2;
                                for(unsigned k=0;k<32 && probe.pc!=0x4fd3u;k++) {
                                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                        ==THERON_MAIN_INIT_STEP);
                                }
                                assert(probe.pc==0x4fd3u && !(probe.p&1u));
                                {
                                    TheronV1ColdCpu at_square=probe;
                                    TheronV1NativeMainInit state_square=ps;
                                    uint8_t ram_square[8192]; memcpy(ram_square,ram,sizeof ram_square);
                                    uint8_t *ret=&ram[0x100u+(uint8_t)(probe.sp+1u)];
                                    *ret^=1u;
                                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                        ==THERON_MAIN_INIT_INVALID);
                                    *ret^=1u;
                                    uint8_t mpr_square[8]; memcpy(mpr_square,bus.mpr,sizeof mpr_square);
                                    ram[0x2a]=0x00; ram[0x2b]=0x23;
                                    ram[0x300]=0x10; ram[0x301]=0x23;
                                    ram[0x302]=0xff; ram[0x303]=0x22;
                                    ram[0x2c]=0; ram[0x33]=0;
                                    /* A set tile bit takes the source's row-walk branch. */
                                    for(unsigned k=0;k<128 && probe.pc!=0x4fe4u;k++) {
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_STEP);
                                    }
                                    assert(probe.pc==0x4fe4u);
                                    probe=at_square; ps=state_square; memcpy(ram,ram_square,sizeof ram_square);
                                    memcpy(bus.mpr,mpr_square,sizeof mpr_square);
                                    ram[0x2a]=0x00; ram[0x2b]=0x23;
                                    ram[0x300]=0x00; ram[0x301]=0x23;
                                    ram[0x302]=0xff; ram[0x303]=0x22;
                                    ram[0x2c]=0; ram[0x33]=0;
                                    for(unsigned k=0;k<320 && probe.pc!=0x5043u;k++) {
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_STEP);
                                    }
                                    assert(probe.pc==0x5043u);
                                    assert(probe.x==0xffu && probe.y==0xffu);
                                    uint8_t return_lo=ram[0x100u+(uint8_t)(probe.sp+1u)];
                                    ram[0x100u+(uint8_t)(probe.sp+1u)]^=1u;
                                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                        ==THERON_MAIN_INIT_INVALID);
                                    ram[0x100u+(uint8_t)(probe.sp+1u)]=return_lo;
                                    for(unsigned k=0;k<64 && probe.pc!=0x503bu;k++)
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_STEP);
                                    assert(probe.pc==0x503bu);
                                    uint8_t projected_x=probe.x,projected_y=probe.y;
                                    for(unsigned k=0;k<3 && probe.pc!=0xc2a9u;k++)
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_STEP);
                                    assert(probe.pc==0xc2a9u && ram[0x36]==projected_x && ram[0x37]==projected_y);
                                    probe=at_square; ps=state_square; memcpy(ram,ram_square,sizeof ram_square);
                                    probe.pc=0x4fdfu;
                                    for(unsigned k=0;k<3 && probe.pc!=0x457eu;k++)
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_STEP);
                                    assert(probe.pc==0x457eu && probe.x==0xff && probe.y==0xff);
                                }
                                probe=at_4fcb; ps=state_4fcb; memcpy(ram,ram_4fcb,sizeof ram_4fcb);
                                memcpy(bus.mpr,mpr_4fcb,sizeof mpr_4fcb);
                            }
                            /* Resume after the square predicate, owned separately. */
                            probe.sp=(uint8_t)(probe.sp+4u); probe.pc=0x5043u;
                            probe.x=branch?1u:0xffu; probe.y=branch?2u:0xffu;
                            uint8_t saved=ram[0x100u+(uint8_t)(probe.sp+1u)];
                            ram[0x100u+(uint8_t)(probe.sp+1u)]^=1u;
                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                ==THERON_MAIN_INIT_INVALID);
                            ram[0x100u+(uint8_t)(probe.sp+1u)]=saved;
                            for(unsigned k=0;k<64 && probe.pc!=0xc2a9u;k++) {
                                assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                    ==THERON_MAIN_INIT_STEP);
                            }
                            assert(probe.pc==0xc2a9u && ram[0x36]==probe.x && ram[0x37]==probe.y);
                            {
                                TheronV1ColdCpu at_2a9=probe;
                                TheronV1NativeMainInit state_2a9=ps;
                                for(unsigned path=0;path<3;path++) {
                                    probe=at_2a9; ps=state_2a9;
                                    ram[0x54]=path?0xffu:0u;
                                    ram[0x36]=path==1?0xfeu:0u;
                                    ram[0x37]=path==1?0xffu:0u;
                                    uint16_t end=path==0?0xc2f1u:path==1?0xc313u:0xc2bbu;
                                    for(unsigned k=0;k<16 && probe.pc!=end;k++)
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_STEP);
                                    assert(probe.pc==end);
                                    if(path==1) {
                                        TheronV1ColdCpu at_post=probe;
                                        TheronV1NativeMainInit state_post=ps;
                                        uint8_t post_ram[8192],post_mpr[8];
                                        memcpy(post_ram,ram,sizeof post_ram); memcpy(post_mpr,bus.mpr,sizeof post_mpr);
                                        uint8_t *ret=&ram[0x100u+(uint8_t)(probe.sp+1u)];
                                        *ret^=1u;
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_INVALID);
                                        *ret^=1u;
                                        for(unsigned q=0;q<3;q++) {
                                            probe=at_post; ps=state_post; memcpy(ram,post_ram,sizeof post_ram);
                                            memcpy(bus.mpr,post_mpr,sizeof post_mpr);
                                            ram[0xa8]=q?1u:0xfeu; ram[0xa9]=q?2u:0xffu;
                                            ram[0xad]=q==2?1u:0u; ram[0xbb]=0u;
                                            uint16_t dest=q==2?0x5dbdu:0x5039u;
                                            for(unsigned k=0;k<32 && probe.pc!=dest;k++)
                                                assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                                    ==THERON_MAIN_INIT_STEP);
                                            assert(probe.pc==dest && ram[0x36]==ram[0xa8] && ram[0x37]==ram[0xa9]);
                                            assert(ram[0x100u+(uint8_t)(probe.sp+1u)]==(q==2?0x2au:0x31u) &&
                                                ram[0x100u+(uint8_t)(probe.sp+2u)]==0xc3u);
                                            if(q==0) {
                                                /* Resume after the separately owned $5039 call. */
                                                probe.sp=(uint8_t)(probe.sp+2u); probe.pc=0xc332u;
                                                for(unsigned k=0;k<8 && probe.pc!=0xc4c0u;k++)
                                                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                                        ==THERON_MAIN_INIT_STEP);
                                                assert(probe.pc==0xc4c0u);
                                            }
                                        }
                                        probe=at_post; ps=state_post; memcpy(ram,post_ram,sizeof post_ram);
                                        memcpy(bus.mpr,post_mpr,sizeof post_mpr);
                                    }
                                }
                                probe=at_2a9; ps=state_2a9;
                                ram[0x54]=0xff; ram[0x36]=0; ram[0x37]=0; ram[0xbb]=0;
                                bool direction_seen=false, pointer_seen=false, builder_seen=false;
                                for(unsigned k=0;k<128 && probe.pc!=0x59bbu;k++) {
                                    if(probe.pc==0x5111u) direction_seen=true;
                                    if(probe.pc==0x5147u) builder_seen=true;
                                    if(probe.pc==0x517eu) {
                                        pointer_seen=true;
                                        uint8_t *saved_return=&ram[0x100u+(uint8_t)(probe.sp+1u)];
                                        *saved_return^=1u;
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_INVALID);
                                        *saved_return^=1u;
                                        TheronV1ColdCpu pointer_cpu=probe;
                                        TheronV1NativeMainInit pointer_state=ps;
                                        uint8_t pointer_ram[8192]; memcpy(pointer_ram,ram,sizeof pointer_ram);
                                        ram[0x36]=0xfe; ram[0x37]=0xff;
                                        for(unsigned j=0;j<8 && probe.pc!=0xc2edu;j++)
                                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                                ==THERON_MAIN_INIT_STEP);
                                        assert(probe.pc==0xc2edu);
                                        probe=pointer_cpu; ps=pointer_state; memcpy(ram,pointer_ram,sizeof pointer_ram);
                                    }
                                    if(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                       !=THERON_MAIN_INIT_STEP) {
                                        fprintf(stderr,"builder failed pc=%04x sp=%02x p=%02x\n",probe.pc,probe.sp,probe.p);
                                        assert(0);
                                    }
                                }
                                assert(direction_seen && pointer_seen && builder_seen && probe.pc==0x59bbu &&
                                       ram[0x100u+(uint8_t)(probe.sp+1u)]==0x64u &&
                                       ram[0x100u+(uint8_t)(probe.sp+2u)]==0x51u);
                                {
                                    TheronV1ColdCpu product_cpu=probe;
                                    TheronV1NativeMainInit product_state=ps;
                                    uint8_t product_ram[8192],product_mpr[8];
                                    memcpy(product_ram,ram,sizeof product_ram);
                                    memcpy(product_mpr,bus.mpr,sizeof product_mpr);
                                    uint16_t lhs=(uint16_t)(ram[0x14]|((unsigned)ram[0x15]<<8));
                                    uint16_t rhs=(uint16_t)(ram[0x16]|((unsigned)ram[0x17]<<8));
                                    uint8_t *ret=&ram[0x100u+(uint8_t)(probe.sp+1u)];
                                    *ret^=1u;
                                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                        ==THERON_MAIN_INIT_INVALID);
                                    *ret^=1u;
                                    for(unsigned k=0;k<2048 && probe.pc!=0x5165u;k++) {
                                        if(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            !=THERON_MAIN_INIT_STEP) {
                                            fprintf(stderr,"product failed pc=%04x sp=%02x p=%02x\n",probe.pc,probe.sp,probe.p);
                                            assert(0);
                                        }
                                    }
                                    assert(probe.pc==0x5165u);
                                    uint32_t product=(uint32_t)lhs*rhs;
                                    assert((uint16_t)(ram[0x1a]|((unsigned)ram[0x1b]<<8))==(uint16_t)product);
                                    assert((uint16_t)(ram[0x1c]|((unsigned)ram[0x1d]<<8))==(uint16_t)(product>>16));
                                    for(unsigned k=0;k<64 && probe.pc!=0x518cu;k++)
                                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            ==THERON_MAIN_INIT_STEP);
                                    assert(probe.pc==0x518cu);
                                    /* Follow the actual pointer result back to its next caller branch. */
                                    for(unsigned k=0;k<2048 && probe.pc!=0xc313u &&
                                        probe.pc!=0xc4c0u && probe.pc!=0xc4ddu &&
                                        probe.pc!=0xc4cdu && probe.pc!=0x5dbdu;k++) {
                                        if(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                            !=THERON_MAIN_INIT_STEP) {
                                            fprintf(stderr,"post-pointer frontier %04x sp=%02x p=%02x\n",probe.pc,probe.sp,probe.p);
                                            assert(0);
                                        }
                                    }
                                    assert(probe.pc==0xc313u || probe.pc==0xc4c0u || probe.pc==0xc4ddu ||
                                           probe.pc==0xc4cdu || probe.pc==0x5dbdu);
                                    /* Exercise the arithmetic loop and both zero exits. */
                                    static const uint16_t operands[][2]={{0x1234,0x5678},{0,0xffff},{0xffff,0}};
                                    for(unsigned q=0;q<3;q++) {
                                        probe=product_cpu; ps=product_state;
                                        memcpy(ram,product_ram,sizeof product_ram);
                                        memcpy(bus.mpr,product_mpr,sizeof product_mpr);
                                        ram[0x14]=(uint8_t)operands[q][0]; ram[0x15]=(uint8_t)(operands[q][0]>>8);
                                        ram[0x16]=(uint8_t)operands[q][1]; ram[0x17]=(uint8_t)(operands[q][1]>>8);
                                        for(unsigned k=0;k<2048 && probe.pc!=0x5165u;k++)
                                            assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                                                ==THERON_MAIN_INIT_STEP);
                                        uint32_t expected=(uint32_t)operands[q][0]*operands[q][1];
                                        assert(probe.pc==0x5165u &&
                                            (uint16_t)(ram[0x1a]|((unsigned)ram[0x1b]<<8))==(uint16_t)expected &&
                                            (uint16_t)(ram[0x1c]|((unsigned)ram[0x1d]<<8))==(uint16_t)(expected>>16));
                                    }
                                }
                            }
                        }
                        probe=at_28d; ps=state_28d;
                        memcpy(ram,ram_28d,sizeof ram_28d); memcpy(bus.mpr,mpr_28d,8);
                        ram[0x100u+(uint8_t)(probe.sp+1u)]^=1u;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_INVALID);
                        memcpy(ram,ram_28d,sizeof ram_28d);
                    }
                    probe=c28a_cpu; ps=c28a_state; memcpy(ram,c28a_ram,sizeof c28a_ram);
                    memcpy(bus.mpr,c28a_mpr,sizeof c28a_mpr);
                    probe.x=0xff;
                    bool gate_seen=false;
                    for(unsigned k=0;k<32 && probe.pc!=0xc28du;k++) {
                        if(probe.pc==0x50f6u) gate_seen=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(gate_seen && probe.pc==0xc28du && (probe.p&1u));
                    }

                    probe=at_query; ps=query_state; memcpy(ram,query_ram,sizeof query_ram);
                    ram[0x36]=0xff; ram[0x37]=0xff; ram[0xad]=0;
                    for(unsigned k=0;k<32 && probe.pc!=0xc27fu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc27fu);

                    probe=at_242; ps=state_242; memcpy(ram,ram_242,sizeof ram_242);
                    ram[0x36]=0xff; ram[0x37]=0xff;
                    for(unsigned k=0;k<32 && probe.pc!=0xc271u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc271u);

                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6eu));
                    probe=at_geom; ps=geom_state; memcpy(ram,geom_ram,sizeof geom_ram);
                    ram[0xb6]=0; ram[0xba]=1;
                    for(unsigned k=0;k<8 && probe.pc!=0xc57bu;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc57bu);
                    ram[0xab]=1;
                    for(unsigned k=0;k<4 && probe.pc!=0xc583u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc583u);
                    unsigned before=probe.sp;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc14eu &&
                        probe.sp==(uint8_t)(before-2u));
                    assert(ram[0x100u+(uint8_t)(probe.sp+1u)]==0x85u &&
                           ram[0x100u+(uint8_t)(probe.sp+2u)]==0xc5u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc14fu);
                    for(unsigned k=0;k<8 && probe.pc!=0xc586u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc586u && probe.sp==(uint8_t)before);
                    handoff=THERON_MAIN_INIT_STEP;
                    for(unsigned k=0;k<100 && handoff==THERON_MAIN_INIT_STEP;k++)
                        handoff=theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles);
                    assert(handoff==THERON_MAIN_INIT_FAR_CHILD && probe.pc==0xca9au &&
                           ps.inner && ps.target==0xca9au && ps.inner_saved_mpr==0x6eu);
                    bool ca_helper=false;
                    for(unsigned k=0;k<100 && probe.pc!=0xcaa2u;k++) {
                        if(probe.pc==0x4540u) ca_helper=true;
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    }
                    assert(ca_helper && probe.pc==0xcaa2u);
                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6eu));
                    probe=at_geom; ps=geom_state; memcpy(ram,geom_ram,sizeof geom_ram);
                    ram[0xb6]=0x80;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc593u);
                    before=probe.sp;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc14eu &&
                        probe.sp==(uint8_t)(before-2u));
                    assert(ram[0x100u+(uint8_t)(probe.sp+1u)]==0x95u &&
                           ram[0x100u+(uint8_t)(probe.sp+2u)]==0xc5u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc14fu);
                    for(unsigned k=0;k<8 && probe.pc!=0xc596u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc596u && probe.sp==(uint8_t)before);
                    ram[0xb4]=0x80;
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc599u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc6fcu);
                    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6eu));
                    probe=at_geom; ps=geom_state; memcpy(ram,geom_ram,sizeof geom_ram);
                    ram[0xb6]=0;
                    /* Palette JSR uses the shared palette owner and returns
                     * through $C565 when its cached index already matches. */
                    probe=at_select; ps=select_state; memcpy(ram,select_ram,sizeof select_ram);
                    ram[0xb0]=1; ram[0xaf]=2; ram[0xda]=0; ram[0xb6]=0x80;
                    ram[0x29]=2;
                    for(unsigned k=0;k<32 && probe.pc!=0xc565u;k++)
                        assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                            ==THERON_MAIN_INIT_STEP);
                    assert(probe.pc==0xc565u && probe.x==2u);
                    assert(theron_v1_native_main_init_step(&source,&ps,&bus,&probe,&cycles)
                        ==THERON_MAIN_INIT_STEP && probe.pc==0xc593u);
                    memcpy(ram,snapshot,sizeof snapshot);
                }
                if(at==0x5111u && entered) leaf=true;
                if(at==0xc1a3u) { assert(entered && leaf); child=true; break; }
                if(at==0x5111u || at==0x5109u) {
                    unsigned bank=0x100u+(uint8_t)(cpu.sp+9u);
                    ram[bank]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[bank]^=1u;
                }
                TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(
                    &source,&state,&bus,&cpu,&cycles);
                assert(r!=THERON_MAIN_INIT_INVALID);
                if(r==THERON_MAIN_INIT_FAR_CHILD) {
                    if(cpu.pc==0x4540) {
                        for(unsigned j=0;j<100 && cpu.pc!=state.external_resume_pc;j++)
                            assert(theron_v1_native_game_command_helper_step(&bus,&cpu,false,&cycles));
                    } else {
                        assert(entered && leaf && cpu.pc==0x5346u &&
                               state.external_resume_pc==0xc0f6u);
                        child=true;
                    }
                }
            }
            assert(child);
            cpu=saved_cpu; state=saved_state; memcpy(ram,saved_ram,sizeof saved_ram);
        }
        /* Model the completed child RTS, retaining the actual wrapper frame. */
        cpu.sp+=2u;
        assert(ram[0x100u+(uint8_t)(cpu.sp+1u)]==0x27u &&
               ram[0x100u+(uint8_t)(cpu.sp+2u)]==0x46u);
        cpu.sp+=2u;
        cpu.pc=(uint16_t)(source.wrapper_pc+0x45u);
        for(unsigned i=0;i<8 && cpu.pc!=0x5d8c;i++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                ==THERON_MAIN_INIT_STEP);
        assert(cpu.pc==0x5d8c && cpu.sp==0xf4 && bus.mpr[6]==0x6d &&
               state.target==0xd342 && state.next_pc==0x5d8c);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP && cpu.pc==0xce06 && cpu.sp==0xf6 &&
            state.next_pc==0);
        cpu=(TheronV1ColdCpu){.pc=0x5d87,.sp=0xf4};
        state=(TheronV1NativeMainInit){.active=true,.saved_mpr=0x69,.target=0xd342};
        ram[0x1f7]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_INVALID);
        ram[0x1f7]^=1;
        ram[0]=0;
        memcpy(ram+0x1fb,frame,sizeof frame);
    }
    /* The captured $D395 call retains the actor return frame. */
    cpu=(TheronV1ColdCpu){.pc=0xd395,.sp=0xfa,.p=1,.a=0x50,.x=1};
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd3b0 && cpu.sp==0xf8 && cycles==7);
    const uint16_t route[]={0xd3b0,0xd3b2,0xd3b4,0xd3b6,0xd3bf,0xd3c1,
        0xd3c3,0xd3c5,0xd3ce,0xd3d0,0xd3d2,0xd3d4,0xd3f0,0xd3f2,0xd3f4,0xd3f6,0xd408,0xd40a,
        0xd416,0xd418,0xd41a,0xd41c,0xd42e,0xd430,0xd432,0xd434,0xd44b,0xd44d,
        0xd46e,0xd470,0xd48e,0xd490,0xd4d4,0xd4d6,0xd52d,0xd52f,
        0xd537,0xd539,0xd541,0xd543,0xd545,0xd548};
    for(unsigned i=0;i<sizeof route/sizeof route[0];i++) {
        assert(cpu.pc==route[i]);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP);
    }
    assert(cpu.pc==0xd551);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd165 && cycles==4);
    /* Branch vectors use the authentic instructions and live caller frame. */
    ram[0x93f]=0; ram[0xdf8]=0;
    const uint16_t jump[]={0xd165,0xd168,0xd16a,0xd1c0,0xd1c3,0xd1c5};
    for(unsigned i=0;i<sizeof jump/sizeof jump[0];i++) {
        assert(cpu.pc==jump[i]);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP);
    }
    assert(cpu.pc==0xd1f9);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    cpu.pc=0xd1c8; ram[0x90b]=0x28; ram[0x90a]=0;
    bool helper=false,returned=false;
    for(unsigned i=0;i<300;i++) {
        if(cpu.pc==0xd123) helper=true;
        if(cpu.pc==0xd1db) { returned=true; break; }
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP);
    }
    assert(helper && returned && cpu.sp==0xf7 && cpu.a==0);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd1f0);
    ram[0x1f8]=6;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    ram[0x1f8]=0;
    unsigned rounds=0;
    for(unsigned i=0;i<2000 && cpu.pc!=0xd398;i++) {
        if(cpu.pc==0xd1f0) ++rounds;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP);
    }
    assert(cpu.pc==0xd398 && cpu.sp==0xfa && rounds==6);

    cpu=(TheronV1ColdCpu){.pc=0xd123,.sp=0xf5};
    ram[0x1f6]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    ram[0x1f6]^=1;
    /* Restore the caller frame for the following independent branch vector. */
    memcpy(ram+0x1f9,(const uint8_t[]){0x97,0xd3,0x27,0x46,0x69,0x02,0x41},7);

    cpu=(TheronV1ColdCpu){.pc=0xd165,.sp=0xf8}; ram[0x93f]=0xf1; ram[0xdf4]=0xff;
    const uint16_t ret[]={0xd165,0xd168,0xd16a,0xd16c,0xd16f,0xd171,0xd173};
    for(unsigned i=0;i<sizeof ret/sizeof ret[0];i++) {
        assert(cpu.pc==ret[i]);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP);
    }
    assert(cpu.pc==0xd398 && cpu.sp==0xfa);
    cpu=(TheronV1ColdCpu){.pc=0xd3b0,.sp=0xf8,.p=3,.a=0x50,.x=1};
    cpu.pc=0xd545; ram[0xdfb]=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd548 && cpu.a==1);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0xd54a);
    ram[0x1f9]^=1;
    cpu.pc=0xd3b0;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    for(unsigned flag=0;flag<2;flag++) {
        ram[0x1f9]=0x97; ram[0x1fa]=0xd3; ram[0xdb]=(uint8_t)flag;
        cpu=(TheronV1ColdCpu){.pc=0xd3c7,.sp=0xf8,.p=0};
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP && cpu.pc==0xd3c9 && cpu.x==flag);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP && cpu.pc==(flag?0xd3afu:0xd3cbu));
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
            ==THERON_MAIN_INIT_STEP && cpu.pc==(flag?0xd398u:0xcd87u) &&
            cpu.sp==(flag?0xfau:0xf8u));
        if(!flag) {
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                ==THERON_MAIN_INIT_STEP && cpu.pc==0x4540u && cpu.sp==0xf6u);
            assert(ram[0x1f7]==0x89u && ram[0x1f8]==0xcdu);
            ram[0x1f7]^=1;
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
            ram[0x1f7]^=1;
            for(unsigned j=0;j<50 && cpu.pc!=0xcd8bu;j++)
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
            assert(cpu.pc==0xcd8bu && cpu.sp==0xf6u);
            /* Continue from the actual inline return. Both CPX/BCS
             * outcomes share the authenticated actor caller frame. */
            ram[0]=0x68u; /* Mapper base from the authenticated runtime frame. */
            TheronV1ColdCpu entry=cpu;
            for(unsigned take=0;take<2;take++) {
                cpu=entry; cpu.a=0x70u; ram[0xda]=take?0u:1u;
                ram[0x3d]=0x20u; ram[0xb8]=0x55u;
                ram[0x1f7]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                    ==THERON_MAIN_INIT_INVALID);
                ram[0x1f7]^=1;
                const uint16_t route[]={0xcd8b,0xcd8d,0xcd8f,0xcd90,0xcd92};
                for(unsigned j=0;j<sizeof route/sizeof route[0];j++) {
                    assert(cpu.pc==route[j]);
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_STEP && cycles);
                }
                assert(ram[0x3d]==0x21u && ram[0xbb]==0x70u);
                assert(cpu.pc==(take?0xcda0u:0xcd94u));
                if(take) {
                    const uint16_t tail[]={0xcda0,0xcda2,0xcda3,0xcda5,0xcda7,0xcda8,0xcdaa};
                    for(unsigned j=0;j<sizeof tail/sizeof tail[0];j++) {
                        assert(cpu.pc==tail[j]);
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                            ==THERON_MAIN_INIT_STEP && cycles);
                    }
                    assert(cpu.pc==0xcdabu && cpu.a==0x6fu && cpu.x==0x6fu &&
                           ram[0xb8]==0x6du && cpu.sp==0xf6u);
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_STEP && cpu.pc==0x4d70u &&
                        state.next_pc==0xcdaeu && cpu.sp==0xf4u &&
                        ram[0x1f5]==0xadu && ram[0x1f6]==0xcdu && cycles==7u);
                    uint8_t old_map=bus.mpr[3];
                    for(unsigned j=0;j<100 && cpu.pc!=0x4da8u;j++) {
                        uint16_t pc=cpu.pc; uint8_t sp=cpu.sp;
                        TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                        if(r!=THERON_MAIN_INIT_STEP) fprintf(stderr,"setup failed pc=%04x sp=%02x m3=%02x p=%02x next=%04x\n",pc,sp,bus.mpr[3],cpu.p,state.next_pc);
                        assert(r==THERON_MAIN_INIT_STEP && cycles);
                    }
                    assert(cpu.pc==0x4da8u && cpu.sp==0xf3u && bus.mpr[3]==0x6bu &&
                           ram[0x1f4]==old_map);
                    /* Exercise the same source-owned outline with adjacent
                     * coordinate table entries. Restore the complete entry
                     * frame and memory between independent test vectors. */
                    {
                        uint8_t saved_ram[8192],saved_mpr[8];
                        memcpy(saved_ram,ram,sizeof saved_ram);
                        memcpy(saved_mpr,bus.mpr,sizeof saved_mpr);
                        TheronV1ColdCpu saved_cpu=cpu;
                        TheronV1NativeMainInit saved_state=state;
                        const uint8_t indexes[]={0x6e,0x6d,0x70,0x6f};
                        for(unsigned k=0;k<sizeof indexes;k++) {
                            memcpy(ram,saved_ram,sizeof saved_ram);
                            memcpy(bus.mpr,saved_mpr,sizeof saved_mpr);
                            cpu=saved_cpu; state=saved_state; cpu.x=indexes[k];
                            unsigned steps=0;
                            while(cpu.pc!=0xcdaeu && steps++<200000u) {
                                uint16_t pc=cpu.pc;
                                TheronV1NativeMainInitResult z=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                                if(z!=THERON_MAIN_INIT_STEP)
                                    fprintf(stderr,"actor index=%02x failed pc=%04x sp=%02x steps=%u\n",indexes[k],pc,cpu.sp,steps);
                                assert(z==THERON_MAIN_INIT_STEP && cycles);
                            }
                            assert(cpu.pc==0xcdaeu && cpu.sp==0xf6u && bus.mpr[3]==old_map);
                        }
                        memcpy(ram,saved_ram,sizeof saved_ram);
                        memcpy(bus.mpr,saved_mpr,sizeof saved_mpr);
                        cpu=saved_cpu; state=saved_state;
                    }
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_STEP && cpu.pc==0x4501u);
                    for(unsigned j=0;j<20 && cpu.pc!=0x4dadu;j++)
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                            ==THERON_MAIN_INIT_STEP && cycles);
                    assert(cpu.pc==0x4dadu && bus.mpr[5]==0x70u);
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_STEP && cpu.pc==0xbacdu);
                    ram[0x1f2]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[0x1f2]^=1u;
                    for(unsigned j=0;j<100000 && cpu.pc!=0x4db5u;j++) {
                        TheronV1NativeMainInitResult z=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                        assert(z==THERON_MAIN_INIT_STEP && cycles);
                    }
                    assert(cpu.pc==0x4db5u && cpu.sp==0xf3u && vdc_writes>0u);
                    for(unsigned j=0;j<8 && cpu.pc!=0xcdaeu;j++)
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                            ==THERON_MAIN_INIT_STEP && cycles);
                    assert(cpu.pc==0xcdaeu && bus.mpr[3]==old_map && cpu.sp==0xf6u &&
                           !state.next_pc);
                    /* Continue the actual returned actor frame through both
                     * bounds calls and the coordinate projection. */
                    {
                        TheronV1ColdCpu entry_cpu=cpu;
                        TheronV1NativeMainInit entry_state=state;
                        uint8_t entry_ram[8192],entry_mpr[8];
                        memcpy(entry_ram,ram,sizeof entry_ram);
                        memcpy(entry_mpr,bus.mpr,sizeof entry_mpr);
                        for(unsigned valid=0;valid<2;valid++) {
                            memcpy(ram,entry_ram,sizeof entry_ram);
                            memcpy(bus.mpr,entry_mpr,sizeof entry_mpr);
                            cpu=entry_cpu; state=entry_state;
                            ram[0]=0x68; ram[0x40]=0; ram[0x41]=0;
                            ram[0x2d]=(uint8_t)(valid?2:0);
                            ram[0x2e]=(uint8_t)(valid?2:0);
                            ram[0x2a]=0; ram[0x2b]=0x60; ram[0x2c]=0;
                            /* Reject a changed source instruction as well as a bad frame. */
                            unsigned code_index=5u*8192u+(0xcdaeu&8191u);
                            cd[code_index]^=1;
                            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                                ==THERON_MAIN_INIT_INVALID);
                            cd[code_index]^=1;
                            ram[0x1f7]^=1;
                            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                                ==THERON_MAIN_INIT_INVALID);
                            ram[0x1f7]^=1;
                            unsigned gates=0,projections=0,lookups=0,steps=0;
                            while(cpu.pc!=0xccef && cpu.pc!=0xce15 && steps++<2000) {
                                if(cpu.pc==0x50f6) ++gates;
                                if(cpu.pc==0x506f) ++projections;
                                if(cpu.pc==0x50cc) ++lookups;
                                uint16_t pc=cpu.pc;
                                TheronV1NativeMainInitResult z=theron_v1_native_main_init_step(
                                    &source,&state,&bus,&cpu,&cycles);
                                if(z!=THERON_MAIN_INIT_STEP)
                                    fprintf(stderr,"US CDAE failed pc=%04x sp=%02x step=%u\n",pc,cpu.sp,steps);
                                assert(z==THERON_MAIN_INIT_STEP && cycles);
                            }
                            assert(steps<2000 && gates>=1 && (valid ? lookups>0 : !lookups));
                            if(!valid && cpu.pc==0xce15u) {
                                TheronV1ColdCpu ce_cpu=cpu;
                                TheronV1NativeMainInit ce_state=state;
                                uint8_t ce_ram[8192],ce_mpr[8];
                                memcpy(ce_ram,ram,sizeof ce_ram);
                                memcpy(ce_mpr,bus.mpr,sizeof ce_mpr);
                                const uint8_t vectors[][3]={
                                    {0,0,0},{0x80,0,0},{0x80,1,1},
                                    {0x80,2,1},{0x80,5,1},{0xc0,0,1},{0xc0,5,0},{0x20,0,1}
                                };
                                for(unsigned t=0;t<sizeof vectors/sizeof vectors[0];t++) {
                                    memcpy(ram,ce_ram,sizeof ce_ram);
                                    memcpy(bus.mpr,ce_mpr,sizeof ce_mpr);
                                    cpu=ce_cpu; state=ce_state;
                                    ram[0xb4]=vectors[t][0]; ram[0xb5]=vectors[t][1];
                                    ram[0xda]=vectors[t][2];
                                    unsigned j=0;
                                    while(cpu.pc!=0xceec && cpu.pc!=0xcefc &&
                                          cpu.pc!=0xce7e && cpu.pc!=0xce87 &&
                                          cpu.pc!=0xce97 && cpu.pc!=0xce9e &&
                                          cpu.pc!=0xceb9 && cpu.pc!=0x457e && j++<300) {
                                        uint16_t pc=cpu.pc;
                                        TheronV1NativeMainInitResult z=theron_v1_native_main_init_step(
                                            &source,&state,&bus,&cpu,&cycles);
                                        if(z!=THERON_MAIN_INIT_STEP)
                                            fprintf(stderr,"US CE15 failed %04x vector=%u\n",pc,t);
                                        assert(z==THERON_MAIN_INIT_STEP && cycles);
                                    }
                                    assert(j<300);
                                }
                                memcpy(ram,ce_ram,sizeof ce_ram);
                                memcpy(bus.mpr,ce_mpr,sizeof ce_mpr);
                                cpu=ce_cpu; state=ce_state;
                            }
                            fprintf(stderr,"US CDAE exit %04x gates=%u projections=%u lookups=%u steps=%u\n",
                                cpu.pc,gates,projections,lookups,steps);
                        }
                        /* The first special tile jumps to $CCEF. The second
                         * enters the distinct $5D7D refresh call. */
                        for(unsigned second=0;second<2;second++) {
                            memcpy(ram,entry_ram,sizeof entry_ram);
                            memcpy(bus.mpr,entry_mpr,sizeof entry_mpr);
                            cpu=entry_cpu; state=entry_state;
                            cpu.pc=second?0xcdef:0xcdb9;
                            cpu.a=0x60; ram[0xb8]=2;
                            uint16_t exit_pc=second?0x5d7d:0xccef;
                            for(unsigned j=0;j<20 && cpu.pc!=exit_pc;j++)
                                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                                    ==THERON_MAIN_INIT_STEP && cycles);
                            assert(cpu.pc==exit_pc);
                            if(second) assert(ram[0x1f5]==0x05 && ram[0x1f6]==0xce);
                            if(!second) {
                                unsigned at=5u*8192u+(0xccefu&8191u);
                                cd[at]^=1;
                                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                                    ==THERON_MAIN_INIT_INVALID);
                                cd[at]^=1;
                            }
                            for(unsigned j=0;j<20 && cpu.pc!=0x5d87u;j++)
                                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                                    ==THERON_MAIN_INIT_STEP && cycles);
                            assert(cpu.pc==0x5d87u && ram[0x36]==0xff && ram[0x37]==0xff);
                            assert(cpu.sp==(second?0xf4u:0xf3u));
                            ram[second?0x1f5:0x1f4]^=1;
                            cpu.pc=0x5d84u;
                            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                                ==THERON_MAIN_INIT_INVALID);
                            ram[second?0x1f5:0x1f4]^=1;

                        }
                        memcpy(ram,entry_ram,sizeof entry_ram);
                        memcpy(bus.mpr,entry_mpr,sizeof entry_mpr);
                        cpu=entry_cpu; state=entry_state;
                    }
                } else {
                    const uint16_t tail[]={0xcd94,0xcd95,0xcd97};
                    for(unsigned j=0;j<sizeof tail/sizeof tail[0];j++) {
                        assert(cpu.pc==tail[j]);
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                            ==THERON_MAIN_INIT_STEP && cycles);
                    }
                    assert(cpu.pc==0x45e3u && state.inner && state.next_pc==0xcd9cu);
                    TheronV1NativeMainInitResult r=THERON_MAIN_INIT_STEP;
                    for(unsigned j=0;j<80 && r==THERON_MAIN_INIT_STEP && cpu.pc!=0xdcdbu;j++)
                        r=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                    assert(r==THERON_MAIN_INIT_STEP && cpu.pc==0xdcdbu &&
                           state.target==0xdcdbu && bus.mpr[6]==0x6eu);
                    TheronV1ColdCpu rectangle=cpu;
                    TheronV1NativeMainInit rect_state=state;
                    ram[0x1f1]^=1u;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_INVALID);
                    ram[0x1f1]^=1u;
                    for(unsigned j=0;j<1000 && cpu.pc!=0xdcf6u;j++) {
                        uint16_t pc=cpu.pc; uint8_t sp=cpu.sp;
                        uint8_t copied[4];
                        if(pc==0xdcedu) memcpy(copied,ram+0x1au,4);
                        TheronV1NativeMainInitResult result=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                        if(result!=THERON_MAIN_INIT_STEP) fprintf(stderr,"rectangle failed pc=%04x sp=%02x target=%04x next=%04x\n",pc,sp,state.target,state.next_pc);
                        if(result!=THERON_MAIN_INIT_STEP) {
                            uint8_t q;
                            fprintf(stderr,"mpr2=%02x mpr6=%02x saved=%02x inner_saved=%02x stack=",bus.mpr[2],bus.mpr[6],state.saved_mpr,state.inner_saved_mpr);
                            for(unsigned i=0xf1;i<=0xff;i++) {
                                theron_v1_scene_cold_bus_read(&bus,0x2100u+i,&q); fprintf(stderr,"%02x ",q);
                            }
                            fprintf(stderr," code=");
                            for(unsigned i=0;i<34;i++) {
                                theron_v1_scene_cold_bus_read(&bus,0xdcdbu+i,&q); fprintf(stderr,"%02x ",q);
                            }
                            fprintf(stderr,"\n");
                        }
                        assert(result==THERON_MAIN_INIT_STEP && cycles);
                        if(pc==0xdcedu) assert(cycles==41u && !memcmp(ram+0x0du,copied,4));
                    }
                    assert(cpu.pc==0xdcf6u && cpu.sp==0xefu);
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_STEP && cpu.pc==0x45e3u &&
                        state.next_pc==0xdcfbu && state.inner_saved_mpr==0x6eu);
                    TheronV1NativeMainInitResult nested=THERON_MAIN_INIT_STEP;
                    for(unsigned j=0;j<300 && nested==THERON_MAIN_INIT_STEP;j++) {
                        nested=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                    }
                    assert(nested==THERON_MAIN_INIT_FAR_CHILD && cpu.pc==0xd2cau &&
                           state.external_resume_pc==0x4628u && bus.mpr[6]==0x6au);
                    for(unsigned j=0;j<100000 && cpu.pc!=0xdcfbu;j++) {
                        TheronV1NativeMainInitResult z=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                        assert(z==THERON_MAIN_INIT_STEP && cycles);
                    }
                    assert(cpu.pc==0xdcfbu && state.next_pc==0xcd9cu &&
                           state.target==0xdcdbu && state.inner_saved_mpr==0x6du);
                    uint8_t copy2[2]={ram[0x8a],ram[0x8b]};
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                        ==THERON_MAIN_INIT_STEP && cpu.pc==0xdd02u && cycles==29u &&
                        !memcmp(ram+0x11,copy2,2));
                    /* Resume the outer callee's return contract independently. */
                    state=rect_state; cpu=rectangle;
                    cpu.sp+=2u; cpu.pc=0x4628u;
                    for(unsigned j=0;j<8 && cpu.pc!=0xcd9cu;j++)
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                            ==THERON_MAIN_INIT_STEP && cycles);
                    assert(cpu.pc==0xcd9cu && !state.inner && state.target==0xd342u &&
                           bus.mpr[6]==0x6du && cpu.sp==0xf5u);
                    const uint16_t resume[]={0xcd9c,0xcd9d,0xcd9e};
                    for(unsigned j=0;j<sizeof resume/sizeof resume[0];j++) {
                        assert(cpu.pc==resume[j]);
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
                            ==THERON_MAIN_INIT_STEP && cycles);
                    }
                    assert(cpu.pc==0xcd90u && cpu.sp==0xf6u && cpu.x==1u);
                }
            }

        }
    }
    ram[0x1f9]=0x97; ram[0x1fa]=0xd3;
    ram[0x1f9]^=1;
    cpu=(TheronV1ColdCpu){.pc=0xd3c7,.sp=0xf8};
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    ram[0x1f9]^=1;
    ram[0x1f9]^=1;
    cpu=(TheronV1ColdCpu){.pc=0xd3ae,.sp=0xfa,.p=1};
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    cpu.pc=0xd3af;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_STEP && cpu.pc==0x4628 && cpu.sp==0xfc && cycles==7);
    ram[0x1fb]^=1;
    cd[5u*8192u+0x1363u]^=1;
    cpu=(TheronV1ColdCpu){.pc=0xd34f,.sp=0xfa,.p=1,.a=0x50,.x=1};
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)
        ==THERON_MAIN_INIT_INVALID);
    free(cd); free(ram);
}

/* $6E:D931 follows the separately clocked $D92A TII. Check both
 * coordinate packing paths and the two exits using the original code. */
/* The authentic $5B8F helper is ASL, ASL, STA, TXA, CLC,
 * ADC, TAY, RTS. Its instruction boundaries retain the nested return. */
static void check_us_slot_boundaries(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192));
    assert(scene_media_copy_user(media,size,md5,0x82000u+2u*8192u,cd+2u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6a,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t stack[]={0x67,0x5b,0x02,0xaf,0xc2,0x7d,0x45,0x27,0x46,0x69,0xa6,0x40};
    memcpy(ram+0x1f1,stack,sizeof stack);
    TheronV1NativeMainInit state={.active=true,.target=0xc29a,.saved_mpr=0x69};
    TheronV1ColdCpu cpu={.pc=0x5b8f,.sp=0xf0,.a=0x23,.x=2,.p=1};
    const uint16_t pcs[]={0x5b8f,0x5b90,0x5b91,0x5b93,0x5b94,0x5b95,0x5b97,0x5b98};
    const unsigned times[]={2,2,4,2,2,4,2,7};
    unsigned cycles;
    for(unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
        assert(cpu.pc==pcs[i]);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
        assert(cycles==times[i]);
    }
    assert(cpu.pc==0x5b68 && cpu.sp==0xf2 && cpu.a==0x8e && cpu.y==0x8e &&
           cpu.x==2 && !(cpu.p&1u) && ram[0x8a]==0x8c);
    assert(!memcmp(ram+0x1f3,stack+2,sizeof stack-2));
    cpu=(TheronV1ColdCpu){.pc=0x5b96,.sp=0xf0,.a=0x23,.x=2,.p=1};
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    free(cd); free(ram);
}

static void check_us_visibility_coordinates(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    memcpy(ram+0x1fb,frame,sizeof frame);
    for(unsigned i=0;i<4;i++) {
        ram[0xb7]=(uint8_t)(i&1u ? 0xc3u : 0x83u);
        ram[0xb8]=(uint8_t)(i&1u);
        ram[0xdfa]=(uint8_t)(i==0 ? 1u : 2u);
        ram[0x978]=ram[0x97c]=0;
        if(i==2) ram[0x978]=1;
        if(i==3) ram[0x97c]=1;
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xd931,.sp=0xfa,.p=3};
        unsigned cycles=0;
        ram[0x1fb]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        ram[0x1fb]^=1;
        for(unsigned j=0;j<40 && cpu.pc!=0xdc59 && cpu.pc!=0xd969;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        assert(cpu.pc==(i<2 ? 0xdc59 : 0xd969));
        assert(ram[0xb5]==(i&1u ? 0x70u : 0x20u));
        assert(ram[0xb6]==0 && ram[0xb7]==0 && !memcmp(ram+0x1fb,frame,sizeof frame));
    }
    TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
    TheronV1ColdCpu cpu={.pc=0xd931,.sp=0xfa,.p=3};
    unsigned cycles;
    cd[6u*8192u+0x192au]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    free(cd); free(ram);
}

/* $6E:D969 compares the two coordinate pairs before the optional
 * projection calls. The no-call path also updates the occupancy counters. */
static void check_us_visibility_bounds(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    memcpy(ram+0x1fb,frame,sizeof frame);
    for(unsigned i=0;i<3;i++) {
        ram[0x998]=i==1?0:2; ram[0x99c]=i==1?1:0;
        ram[0x9a0]=1; ram[0x9a4]=i==1?1:0;
        ram[0xb7]=0; ram[0xa2c]=1; ram[0xa7c]=0;
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xd969,.sp=0xfa,.p=0};
        unsigned cycles=0;
        ram[0x1fb]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        ram[0x1fb]^=1;
        for(unsigned j=0;j<400 && cpu.pc!=0xda26 && cpu.pc!=0xd977;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        if(i==1) assert(cpu.pc==0xd977 && ram[0x998]==0 && ram[0x99c]==1);
        else {
            assert(cpu.pc==0xda26 && cpu.y==0x50 && ram[0xa2c]==0);
            assert(ram[0x998]==1 && ram[0x99c]==0);
        }
        assert(!memcmp(ram+0x1fb,frame,sizeof frame));
    }
    TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
    TheronV1ColdCpu cpu={.pc=0xd969,.sp=0xfa,.p=0};
    unsigned cycles;
    cd[6u*8192u+0x1969u]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    free(cd); free(ram);
}

/* $6E:DA26 scales the actor bounds and initializes the geometry
 * work area before the separate $DC69 call. */
static void check_us_visibility_scale(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    memcpy(ram+0x1fb,frame,sizeof frame);
    for(unsigned i=0;i<3;i++) {
        memset(ram+0x880,0,0x200);
        ram[0xb7]=0; ram[0x994]=(uint8_t)(i==2 ? 1u : 0u);
        ram[0x9b4]=(uint8_t)(i==1 ? 0x80u : 0u);
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xda26,.sp=0xfa,.p=0};
        unsigned cycles=0;
        ram[0x1fb]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        ram[0x1fb]^=1;
        for(unsigned j=0;j<200 && cpu.pc!=0xdab1 && cpu.pc!=0xdaaau && cpu.pc!=0xdab8;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        assert(cpu.pc==(i==1 ? 0xdaaa : 0xdab1));
        assert(i==2 ? ram[0xb3]>4u : ram[0xb3]==4u);
        assert(!memcmp(ram+0x1fb,frame,sizeof frame));
    }
    TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
    TheronV1ColdCpu cpu={.pc=0xda26,.sp=0xfa,.p=0};
    unsigned cycles;
    cd[6u*8192u+0x1a26u]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    free(cd); free(ram);
}

/* $DC69 adds a signed byte to the live $B1/$B2 coordinate.
 * Its four callers retain an independent return frame. */
static void check_us_visibility_offset(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192));
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    memcpy(ram+0x1fb,frame,sizeof frame);
    /* The geometry tail loads the live coordinates before entering
     * $DD09. The JSR frame belongs above the outer far frame. */
    {
        ram[0xb1]=1; ram[0xb2]=0;
        ram[0x988]=10; ram[0x98c]=0; ram[0x990]=4; ram[0x994]=0;
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdb3d,.sp=0xfa,.p=0,.x=0};
        unsigned cycles;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cpu.pc==0xdb3f);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cpu.pc==0xdb41);
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP &&
               cpu.pc==0xdd09 && cpu.sp==0xf8 && bus.mpr[6]==0x6e && cycles==7);
        assert(ram[0x1f9]==0x43 && ram[0x1fa]==0xdb && !memcmp(ram+0x1fb,frame,sizeof frame));
        bool passed_dd47=false;
        for(unsigned j=0;j<60 && cpu.pc!=0xdb44;j++) {
            unsigned pc=cpu.pc;
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
            if(pc==0xdd47u) {
                assert(bus.mpr[6]==0x6eu && cpu.pc==0xdd4au);
                passed_dd47=true;
            }
        }
        assert(passed_dd47 && cpu.pc==0xdb44 && cpu.sp==0xfa && bus.mpr[6]==0x6e);
    }
    const uint16_t calls[]={0xdaaa,0xdab5,0xdae8,0xdaf3};
    for(unsigned i=0;i<4;i++) for(unsigned sign=0;sign<2;sign++) {
        ram[0xb1]=0x10; ram[0xb2]=0;
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=calls[i],.sp=0xfa,.p=0,.a=sign?0xfau:6u,.x=2,.y=0x50};
        unsigned cycles;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
        assert(cpu.pc==0xdc69 && cpu.sp==0xf8 && cycles==7);
        ram[0x1f9]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        ram[0x1f9]^=1;
        for(unsigned j=0;j<20 && cpu.pc!=calls[i]+3u;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
        assert(cpu.pc==calls[i]+3u && cpu.sp==0xfa && cpu.x==2);
        assert(ram[0xb1]==(sign?0x0au:0x16u) && ram[0xb2]==0);
        assert(!memcmp(ram+0x1fb,frame,sizeof frame));
    }
    TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
    TheronV1ColdCpu cpu={.pc=0xdab1,.sp=0xfa,.p=1,.y=0x50};
    unsigned cycles; ram[0xb9]=6; ram[0xba]=0; ram[0xb1]=0x10; ram[0xb2]=0;
    for(unsigned j=0;j<30 && cpu.pc!=0xdab8;j++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0xdab8 && ram[0xb1]==0x0a && ram[0xb2]==0 && cpu.sp==0xfa);
    free(cd); free(ram);
}

/* $DBEA either returns the visibility mask immediately or visits seven
 * indexed entries using the $5B8F helper and a saved loop index. */
/* $DC16's inline descriptor selects $6A:$D27E. Exercise the
 * nested far frame and the three-byte subtraction through $DC1B. */
/* $DC1B updates the bit mask through three distinct $5BA5 calls,
 * then either loops to $D952 or reaches the next far call at $DC63. */
/* $DC63 selects the $6A:$DBE8 loop. Empty counts return through
 * the far wrapper; nonempty counts retain the saved index at $DA0E. */
/* $DA0E copies three scratch bytes through the inline helper.
 * Empty slots return through $457E; nonempty slots stop at $DA1E. */
static void check_us_visibility_loop_body(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    for(unsigned bank=0;bank<=6;bank++)
        assert(scene_media_copy_user(media,size,md5,0x82000u+bank*8192u,cd+bank*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<2;i++) {
        memset(ram,0,8192); ram[0]=0x68; ram[0xda]=1; ram[0xd6]=2;
        ram[0xbb]=0x31; ram[0xba]=0x42; ram[0xb9]=0x53; ram[0x970]=(uint8_t)i;
        memcpy(ram+0x1fb,frame,sizeof frame);
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdc63,.sp=0xfa,.a=0x17,.y=0x23};
        unsigned cycles; bool copied=false,restored=false;
        for(unsigned j=0;j<300 && cpu.pc!=0xdc68u && cpu.pc!=0xda1eu;j++) {
            if(cpu.pc==0x455cu) {
                copied=true;
                ram[0x1f1]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                ram[0x1f1]^=1;
            }
            if(cpu.pc==0x457eu) restored=true;
            unsigned pc=cpu.pc;
            int result=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
            if(result!=THERON_MAIN_INIT_STEP) fprintf(stderr,"da0e fail i=%u pc=%04x sp=%02x a=%02x y=%02x p=%02x\n",i,pc,cpu.sp,cpu.a,cpu.y,cpu.p);
            assert(result==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(copied && restored==!i);
        if(!i) {
            assert(cpu.pc==0xdc68 && cpu.sp==0xfa && bus.mpr[6]==0x6e && !state.inner);
            assert(ram[0xbb]==0x31 && ram[0xba]==0x42 && ram[0xb9]==0x53 && ram[0xd6]==2);
            assert(!memcmp(ram+0x1fb,frame,sizeof frame));
        } else assert(cpu.pc==0xda1e && bus.mpr[6]==0x6a && state.inner);
    }
    free(cd); free(ram);
}

/* $DA1E calls $5B99, which compares X+1 against $DB. Both
 * predicate outcomes and both $B9 bit-$10 branches retain the outer frame. */
static void check_us_visibility_slot(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    for(unsigned bank=0;bank<=6;bank++)
        assert(scene_media_copy_user(media,size,md5,0x82000u+bank*8192u,cd+bank*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<16;i++) {
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        memset(ram,0,8192);
        ram[0]=0x68; ram[0xda]=1; ram[0x970]=(i&2u?0x10u:0u)|(i&4u?2u:1u);
        ram[0x978]=(i&1u)?1:0; ram[0x0df4]=(i&8u)?0xff:0;
        ram[0xdb]=(i&1u)?1:2;
        memcpy(ram+0x1fb,frame,sizeof frame);
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdc63,.sp=0xfa};
        unsigned cycles; bool predicate=false;
        for(unsigned j=0;j<300 && cpu.pc!=0xda29u && cpu.pc!=0xda6eu;j++) {
            if(cpu.pc==0x5b99u) {
                predicate=true;
                assert(cpu.sp==0xee && ram[0x1ef]==0x20 && ram[0x1f0]==0xda &&
                       ram[0x1f1]==0x7d && ram[0x1f2]==0x45);
                ram[0x1f1]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                ram[0x1f1]^=1;
                cd[0x5b99u&8191u]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                cd[0x5b99u&8191u]^=1;
            }
            int result=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
            if(result!=THERON_MAIN_INIT_STEP) fprintf(stderr,"slot fail i=%u pc=%04x sp=%02x\n",i,cpu.pc,cpu.sp);
            assert(result==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(predicate && cpu.pc==((i&2u)?0xda29u:0xda6eu) && cpu.sp==0xf0u &&
               ram[0xba]==(i&1u) && cpu.y==1u && state.inner && bus.mpr[6]==0x6a);
        assert(!memcmp(ram+0x1fb,frame,sizeof frame));
        unsigned endpoint=(i&2u)?((i&1u)?0xda35u:0xda58u):
            (!(i&1u)?0xdbe2u:((i&4u)?0xdaf1u:0xda8eu));
        for(unsigned j=0;j<40 && cpu.pc!=endpoint;j++) {
            if(cpu.pc==0xda29u || cpu.pc==0xda6eu) {
                unsigned off=2u*8192u+(cpu.pc&8191u);
                cd[off]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                cd[off]^=1;
            }
            int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
            if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"tail fail i=%u pc=%04x sp=%02x p=%02x\n",i,cpu.pc,cpu.sp,cpu.p);
            assert(rc==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(cpu.pc==endpoint && cpu.sp==0xf0 && state.inner && bus.mpr[6]==0x6a);
        if(endpoint==0xda8eu) assert(ram[9]==((i&8u)?0x40u:0xb0u));
        unsigned next=endpoint;
        if(endpoint==0xdbe2u) next=0x457eu;
        else if(endpoint==0xda8eu) next=0x5d99u;
        else if(endpoint==0xdaf1u) {
            /* Exercise each flag branch with the authenticated caller frame. */
            ram[0xb9]=i==4u?2u:(i&8u)?0x20u:((i&1u)?0x40u:0u);
            next=(ram[0xb9]&2u)?0xd974u:(ram[0xb9]&0x20u)?0xdb55u:(ram[0xba]?0xdb6eu:0xdb77u);
        } else continue;
        for(unsigned j=0;j<40 && cpu.pc!=next;j++) {
            int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
            if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"flags fail i=%u pc=%04x sp=%02x\n",i,cpu.pc,cpu.sp);
            assert(rc==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(cpu.pc==next);
        if(next==0x457eu) assert(cpu.sp==0xf2u && ram[0x970]==0);
        if(next==0x5d99u) assert(cpu.sp==0xeeu && ram[0x1ef]==0x90 && ram[0x1f0]==0xda);
        if(next==0xdb55u) assert(cpu.sp==0xefu && ram[0x1f0]==(ram[0xba]?5u:1u));
        if(next==0xdb55u) {
            assert(cpu.sp==0xefu);
            bool copied=false;
            for(unsigned j=0;j<120 && cpu.pc!=0xd6b3u;j++) {
                if(cpu.pc==0x4540u) {
                    copied=true; ram[0x1ee]^=1;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                    ram[0x1ee]^=1;
                }
                int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"d6af copy fail pc=%04x sp=%02x\n",cpu.pc,cpu.sp);
                assert(rc==THERON_MAIN_INIT_STEP && cycles);
            }
            assert(copied && cpu.pc==0xd6b3u && cpu.sp==0xebu);
            ram[0x978]=(i&1u)?1u:0u; ram[0x97c]=0;
            unsigned dest=(i&1u)?0xd6c4u:0xdb52u;
            for(unsigned j=0;j<100 && cpu.pc!=dest;j++) {
                int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"d6af return fail pc=%04x sp=%02x\n",cpu.pc,cpu.sp);
                assert(rc==THERON_MAIN_INIT_STEP && cycles);
            }
            assert(cpu.pc==dest);
            if(dest==0xd6c4u) {
                ram[0]=0x68u; /* Mapper base from the authenticated runtime frame. */
            TheronV1ColdCpu entry=cpu;
                uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
                for(unsigned k=0;k<4;k++) {
                    cpu=entry; memcpy(ram,saved_ram,sizeof saved_ram);
                    ram[0xdb]=k?2u:1u; ram[0xbb]=k==3u?5u:1u;
                    ram[0xdfa]=k==2u?2u:1u;
                    unsigned end=k==0u?0xd6e6u:k==2u?0xd6deu:0x457eu;
                    for(unsigned j=0;j<40 && cpu.pc!=end;j++) {
                        int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                        if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"d6c4 fail pc=%04x sp=%02x k=%u\n",cpu.pc,cpu.sp,k);
                        assert(rc==THERON_MAIN_INIT_STEP && cycles);
                    }
                    assert(cpu.pc==end);
                    if(end==0xd6e6u || end==0xd6deu) {
                        TheronV1ColdCpu projection=cpu;
                        uint8_t projection_ram[8192]; memcpy(projection_ram,ram,sizeof projection_ram);
                        for(unsigned m=0;m<2;m++) {
                            cpu=projection; memcpy(ram,projection_ram,sizeof projection_ram);
                            ram[0xbb]=m?0x1eu:0; ram[0xba]=0;
                            unsigned dest=m?0xd717u:0xd70au;
                            for(unsigned j=0;j<40 && cpu.pc!=dest;j++) {
                                int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                                if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"extent fail pc=%04x sp=%02x\n",cpu.pc,cpu.sp);
                                assert(rc==THERON_MAIN_INIT_STEP && cycles);
                            }
                            assert(cpu.pc==dest && cpu.sp==0xebu);
                            if(dest==0xd70au) {
                                ram[0xc0c]=0x12u; ram[0xc84]=0x34u;
                                for(unsigned h=0;h<30 && cpu.pc!=0xd717u;h++) {
                                    if(cpu.pc==0x5b8fu) {
                                        ram[0x1ea]^=1;
                                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                                        ram[0x1ea]^=1;
                                    }
                                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
                                }
                                assert(cpu.pc==0xd717u && ram[0x36]==0x12u && ram[0x37]==0x34u);
                            }
                            TheronV1ColdCpu bounds=cpu;
                            uint8_t bounds_ram[8192]; memcpy(bounds_ram,ram,sizeof bounds_ram);
                            const uint8_t values[]={0,5,6,9,10,13,14,30};
                            for(unsigned v=0;v<10;v++) {
                                cpu=bounds; memcpy(ram,bounds_ram,sizeof bounds_ram);
                                ram[0x36]=v==8u?0:0xffu; ram[0x37]=v==9u?0:0xffu;
                                ram[0xbb]=values[v%8u]; cpu.x=0;
                                unsigned finish=v>=8u?0xd75du:0xd78cu;
                                for(unsigned h=0;h<70 && cpu.pc!=finish;h++) {
                                    int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                                    if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"bounds fail pc=%04x v=%u\n",cpu.pc,v);
                                    assert(rc==THERON_MAIN_INIT_STEP && cycles);
                                }
                                assert(cpu.pc==finish && cpu.sp==0xebu);
                                if(v==4u || v==5u) assert(ram[0xb6]==(uint8_t)(0x60u+values[v]-10u));
                                if(v==2u || v==3u || v==6u || v==7u) assert(ram[0xb6]==0xffu);
                                if(finish==0xd75du) {
                                    TheronV1ColdCpu query=cpu;
                                    uint8_t query_ram[8192]; memcpy(query_ram,ram,sizeof query_ram);
                                    ram[0x36]=ram[0x37]=0xffu;
                                    for(unsigned q=0;q<35 && cpu.pc!=0xd760u;q++)
                                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
                                    assert(cpu.pc==0xd760u && cpu.a==0xffu && cpu.sp==0xebu);
                                    cpu=query; memcpy(ram,query_ram,sizeof query_ram);
                                    unsigned stop=0x5bd4u;
                                    for(unsigned q=0;q<35 && cpu.pc!=stop;q++) {
                                        int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                                        if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"query fail pc=%04x sp=%02x\n",cpu.pc,cpu.sp);
                                        assert(rc==THERON_MAIN_INIT_STEP && cycles);
                                    }
                                    assert(cpu.pc==stop && cpu.sp==0xe7u);
                                    bool decoded=false;
                                    for(unsigned q=0;q<120 && cpu.pc!=0xd760u;q++) {
                                        if(cpu.pc==0x53f1u) {
                                            decoded=true;
                                            assert(cpu.sp==0xe5u && ram[0x1e6]==0xd6u && ram[0x1e7]==0x5bu);
                                            ram[0x1ea]^=1;
                                            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                                            ram[0x1ea]^=1;
                                        }
                                        int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                                        if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"pair fail pc=%04x sp=%02x\n",cpu.pc,cpu.sp);
                                        assert(rc==THERON_MAIN_INIT_STEP && cycles);
                                    }
                                    assert(decoded && cpu.pc==0xd760u && cpu.a==0xffu && cpu.sp==0xebu);
                                } else {
                                    TheronV1ColdCpu end_bounds=cpu;
                                    uint8_t end_ram[8192]; memcpy(end_ram,ram,sizeof end_ram);
                                    for(unsigned q=0;q<6;q++) {
                                        cpu=end_bounds; memcpy(ram,end_ram,sizeof end_ram);
                                        ram[0xbb]=(uint8_t)(q/2u); ram[0xb5]=(q&1u)?0xffu:0;
                                        ram[0xb9]=(q&1u)?0u:1u;
                                        unsigned stop=(q&1u)?0xd7deu:0xd7a8u;
                                        for(unsigned h=0;h<35 && cpu.pc!=stop;h++) {
                                            int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                                            if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"finish fail pc=%04x q=%u\n",cpu.pc,q);
                                            assert(rc==THERON_MAIN_INIT_STEP && cycles);
                                        }
                                        assert(cpu.pc==stop && cpu.sp==0xebu);
                                        if(stop==0xd7a8u) {
                                            uint8_t mpr3=bus.mpr[3];
                                            TheronV1ColdCpu transfer=cpu;
                                            uint8_t transfer_ram[8192]; memcpy(transfer_ram,ram,sizeof transfer_ram);
                                            for(unsigned k=0;k<2;k++) {
                                                cpu=transfer; memcpy(ram,transfer_ram,sizeof transfer_ram);
                                                assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,mpr3));
                                                ram[0xb5]=k?0x80u:0; ram[0x7a1]=0x57u;
                                                unsigned end=k?0xd7deu:0xd7d2u;
                                                for(unsigned t=0;t<45 && cpu.pc!=end;t++) {
                                                    if(cpu.pc==0x43c2u || cpu.pc==0x44edu) {
                                                        ram[0x1ea]^=1;
                                                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                                                        ram[0x1ea]^=1;
                                                    }
                                                    int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                                                    if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"transfer fail pc=%04x sp=%02x k=%u\n",cpu.pc,cpu.sp,k);
                                                    assert(rc==THERON_MAIN_INIT_STEP && cycles);
                                                }
                                                assert(cpu.pc==end && cpu.sp==0xebu && ram[7]==0x57u &&
                                                       bus.mpr[3]==(uint8_t)(ram[0]+3u));
                                                if(end==0xd7deu) {
                                                    ram[0x1ec]^=1;
                                                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                                                    ram[0x1ec]^=1;
                                                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_FAR_CHILD);
                                                    assert(cpu.pc==0x5cceu && cpu.sp==0xe9u && cycles==7 &&
                                                           state.external_resume_pc==0xd7e1u &&
                                                           ram[0x1ea]==0xe0u && ram[0x1eb]==0xd7u);
                                                }
                                            }
                                            assert(theron_v1_scene_cold_bus_set_mpr(&bus,3,mpr3));
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if(next==0xdb6eu) {
            ram[0]=0x68u; /* Mapper base from the authenticated runtime frame. */
            TheronV1ColdCpu entry=cpu;
            uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
            for(unsigned k=0;k<2;k++) {
                cpu=entry; memcpy(ram,saved_ram,sizeof saved_ram);
                ram[0xdb]=k?1u:2u;
                unsigned end=k?0xd6a8u:0xdb71u;
                bool predicate=false;
                for(unsigned j=0;j<40 && cpu.pc!=end;j++) {
                    if(cpu.pc==0x5b99u) {
                        predicate=true;
                        assert(cpu.sp==0xebu && ram[0x1ec]==0xa4u && ram[0x1ed]==0xd6u);
                        ram[0x1ec]^=1;
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                        ram[0x1ec]^=1;
                    }
                    int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                    if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"d6a1 fail pc=%04x sp=%02x k=%u\n",cpu.pc,cpu.sp,k);
                    assert(rc==THERON_MAIN_INIT_STEP && cycles);
                }
                assert(predicate && cpu.pc==end);
                if(!k) {
                    TheronV1ColdCpu returned=cpu;
                    uint8_t returned_ram[8192]; memcpy(returned_ram,ram,sizeof returned_ram);
                    for(unsigned flags=0;flags<4;flags++) {
                        cpu=returned; memcpy(ram,returned_ram,sizeof returned_ram);
                        ram[0xb9]=(uint8_t)(flags*4u);
                        unsigned dest=(flags&1u)?0xdb93u:(flags&2u)?0xdb9eu:0xdbc6u;
                        for(unsigned j=0;j<40 && cpu.pc!=dest;j++)
                            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
                        assert(cpu.pc==dest && cpu.sp==0xf0u && (ram[0xb9]&0x40u));
                    }
                }
            }
        }

        if(next==0xd974u) {
            assert(cpu.sp==0xeeu && ram[0x1ef]==0xfbu && ram[0x1f0]==0xdau);
            bool copied=false;
            for(unsigned j=0;j<100 && cpu.pc!=0xd978u;j++) {
                if(cpu.pc==0x4540u) {
                    copied=true;
                    ram[0x1ef]^=1;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                    ram[0x1ef]^=1;
                }
                int rc=theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles);
                if(rc!=THERON_MAIN_INIT_STEP) fprintf(stderr,"d974 fail pc=%04x sp=%02x\n",cpu.pc,cpu.sp);
                assert(rc==THERON_MAIN_INIT_STEP && cycles);
            }
            assert(copied && cpu.pc==0xd978u && cpu.sp==0xecu &&
                   ram[0x1ed]==0x7du && ram[0x1ee]==0x45u &&
                   ram[0x1ef]==0xfbu && ram[0x1f0]==0xdau);
            /* The two unsigned extent checks either reach their BSR
             * boundary or complete with both extents empty. */
            ram[0]=0x68u; /* Mapper base from the authenticated runtime frame. */
            TheronV1ColdCpu entry=cpu;
            uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
            for(unsigned k=0;k<3;k++) {
                cpu=entry; memcpy(ram,saved_ram,sizeof saved_ram);
                ram[0x978]=k==1u?1u:0u; ram[0x97c]=0;
                ram[0x988]=k==2u?1u:0u; ram[0x98c]=0;
                unsigned end=k==1u?0xd98au:k==2u?0xd9a0u:0xd9a8u;
                cd[2u*8192u+(0xd978u&8191u)]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                cd[2u*8192u+(0xd978u&8191u)]^=1;
                for(unsigned j=0;j<40 && cpu.pc!=end;j++)
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
                assert(cpu.pc==end && cpu.sp==0xecu);
                if(!k) assert(ram[0x8b4]==0 && ram[0x8b5]==0 && ram[0x8b6]==0);
                if(k) {
                    ram[0xbb]=2; ram[0x97a]=0x12; ram[0x97e]=0x34;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
                    assert(cpu.pc==0xd9d7u && cpu.sp==0xeau && cycles==8 &&
                           ram[0x1eb]==(k==1u?0x8bu:0xa1u) && ram[0x1ec]==0xd9u);
                    ram[0x1eb]^=1;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                    ram[0x1eb]^=1;
                    for(unsigned h=0;h<20 && cpu.pc!=0xd9ecu;h++)
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
                    assert(cpu.pc==0xd9ecu && cpu.sp==0xe9u &&
                           ram[0x14]==0x12u && ram[0x15]==0x34u &&
                           ram[0x16]==0x19u && ram[0x17]==0);
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_FAR_CHILD);
                    assert(cpu.pc==0x59bbu && cpu.sp==0xe7u && state.external_resume_pc==0xd9efu);
                    ram[0x1e8]^=1;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                    ram[0x1e8]^=1;
                    for(unsigned h=0;h<2000 && cpu.pc!=0xd9efu;h++)
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
                    assert(cpu.pc==0xd9efu && cpu.sp==0xe9u &&
                           ram[0x1ea]==(k==1u?0x8bu:0xa1u) && ram[0x1ebu]==0xd9u);
                    assert(theron_v1_native_main_init_us_extent_tii_owns(&state,&bus,&cpu));
                    ram[0x1eb]^=1;
                    assert(!theron_v1_native_main_init_us_extent_tii_owns(&state,&bus,&cpu));
                    ram[0x1eb]^=1;
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                    /* Resume at the clocked TII's documented completion PC. */
                    cpu.pc=0xd9f6u;
                    for(unsigned h=0;h<12 && cpu.pc!=0xda01u;h++)
                        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
                    assert(cpu.pc==0xda01u && cpu.sp==0xeau);
                    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_FAR_CHILD);
                    assert(cpu.pc==0x5abfu && cpu.sp==0xe8u && state.external_resume_pc==0xda04u);


                }

            }
        }


    }
    free(cd); free(ram);
}

static void check_us_visibility_loop(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    for(unsigned bank=0;bank<=6;bank++)
        assert(scene_media_copy_user(media,size,md5,0x82000u+bank*8192u,cd+bank*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<2;i++) {
        memset(ram,0,8192); ram[0]=0x68; ram[0xda]=(uint8_t)i;
        memcpy(ram+0x1fb,frame,sizeof frame);
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdc63,.sp=0xfa,.x=0x44};
        unsigned cycles; bool loop=false;
        for(unsigned j=0;j<100 && cpu.pc!=0xdc68u && cpu.pc!=0xda0eu;j++) {
            if(cpu.pc==0xdbe8u) {
                loop=true;
                assert(bus.mpr[6]==0x6a && state.inner && state.next_pc==0xdc68);
                cd[2u*8192u+(0xdbe8u&8191u)]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                cd[2u*8192u+(0xdbe8u&8191u)]^=1;
            }
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(loop && !memcmp(ram+0x1fb,frame,sizeof frame));
        if(i==0)
            assert(cpu.pc==0xdc68 && cpu.sp==0xfa && bus.mpr[6]==0x6e &&
                   !state.inner && !state.next_pc && state.target==0xd8ef);
        else {
            assert(cpu.pc==0xda0e && cpu.sp==0xf2 && bus.mpr[6]==0x6a && state.inner);
            assert(ram[0x1f3]==0xf0 && ram[0x1f4]==0xdb && ram[0x1f5]==0);
        }
    }
    free(cd); free(ram);
}

static void check_us_visibility_post(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192));
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<5;i++) {
        memset(ram,0,8192);
        memcpy(ram+0x1fb,frame,sizeof frame);
        ram[0x3f]=0x40; ram[0x946]=(uint8_t)(i==2?0x40:1);
        ram[0x962]=0xaa; ram[0xdfb]=(uint8_t)(i==1);
        ram[0xdb]=(uint8_t)(i==4?4:3); ram[0xe0a]=(uint8_t)(i==1 || i==2);
        ram[0xe05]=(uint8_t)(i==2); ram[0xb7]=1; ram[0xda]=(uint8_t)(i==4?3:2);
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdc1b,.sp=0xfa,.a=(uint8_t)(i==0 || i==4?0x40:0x20),.x=2};
        unsigned cycles; bool saw_bit=false;
        for(unsigned j=0;j<100 && cpu.pc!=0xdc63 && cpu.pc!=0xd952;j++) {
            if(cpu.pc==0x5ba5 && !saw_bit) {
                saw_bit=true;
                ram[0x1f9]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                ram[0x1f9]^=1;
            }
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(saw_bit && cpu.sp==0xfa && !memcmp(ram+0x1fb,frame,sizeof frame));
        assert(cpu.pc==(i==4?0xd952:0xdc63));
        assert(ram[0x972]==(i==3?0x0e:i==1 || i==4?2:0x0a));
        assert(ram[0x946]==(i==3?0x40:i==2?0x40:1));
        assert(ram[0x962]==(i==3?0:0xaa));
    }
    free(cd); free(ram);
}

static void check_us_visibility_difference(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    for(unsigned bank=0;bank<=6;bank++)
        assert(scene_media_copy_user(media,size,md5,0x82000u+bank*8192u,cd+bank*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<4;i++) {
        memset(ram,0,8192);
        ram[0]=0x68; /* Far descriptor bank base. */
        memcpy(ram+0x1fb,frame,sizeof frame);
        ram[0x92b]=(uint8_t)(i==0?0x40:0x10); ram[0x7eb]=0x20;
        ram[0x92c]=(uint8_t)(i==1?2:1); ram[0x7ec]=1;
        ram[0x92d]=(uint8_t)(i==3?3:2); ram[0x7ed]=2;
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdc16,.sp=0xfa,.x=2};
        unsigned cycles; bool nested=false;
        for(unsigned j=0;j<100 && cpu.pc!=0xdc1bu;j++) {
            if(cpu.pc==0xd27eu) {
                nested=true;
                assert(bus.mpr[6]==0x6a && state.inner && state.next_pc==0xdc1b);
                cd[2u*8192u+(0xd27eu&8191u)]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                cd[2u*8192u+(0xd27eu&8191u)]^=1;
                ram[0x1f6]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                ram[0x1f6]^=1;
            }
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(nested && cpu.pc==0xdc1b && cpu.sp==0xfa && bus.mpr[6]==0x6e);
        assert(!state.inner && !state.next_pc && state.target==0xd8ef);
        assert(cpu.a==(i==0?0x20:i==1?0xf0:0xff));
        assert(!memcmp(ram+0x1fb,frame,sizeof frame));
    }
    free(cd); free(ram);
}

/* The inline descriptor following $D9CF is consumed by the far wrapper.
 * Its adjusted return is $D9D4, followed by LDX $BB and RTS. */
static void check_us_visibility_nested_return(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192));
    assert(scene_media_copy_user(media,size,md5,0x82000u+2u*8192u,cd+2u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x72,0x70,0x6a,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    TheronV1NativeMainInit state={.active=true,.inner=true,.target=0xdbe8,
        .next_pc=0xdc68,.saved_mpr=0x69,.inner_saved_mpr=0x6e};
    const uint8_t frame[]={0x7d,0x45,0xfb,0xda,0x7d,0x45,0xf0,0xdb,0,
        0x27,0x46,0x6e,0x67,0xdc,0x27,0x46,0x69,0xc6,0x40};
    memcpy(ram+0x1ed,frame,sizeof frame);
    ram[0xbb]=0x23;
    TheronV1ColdCpu cpu={.pc=0xd9d4,.sp=0xec};
    unsigned cycles;
    ram[0x1ed]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    ram[0x1ed]^=1;
    cd[2u*8192u+0x19d4u]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    cd[2u*8192u+0x19d4u]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0xd9d6 && cpu.x==0x23 && cycles==4);
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0x457e && cpu.sp==0xee && cycles==7);
    /* The slot caller saves one byte, unlike the enclosing three-byte loop. */
    ram[0xd6]=4; ram[0x303]=1; ram[0xbb]=0x23;
    for(unsigned i=0;i<30 && cpu.pc!=0x4599;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0x4599 && cd[0x59e]==1);
    ram[0x302]=0x5a;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0x45a0 && cycles==23 && ram[0xbb]==0x5a);
    for(unsigned i=0;i<3 && cpu.pc!=0xdafc;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0xdafc && cpu.sp==0xf0);
    ram[0xba]=0;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0xdafe && cycles==4 && (cpu.p&2u));
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0xdb44 && cycles==4);
    cpu.pc=0xdbc6; ram[0xb9]=0;
    for(unsigned i=0;i<3;i++)
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0xdbe2 && cycles==4);
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    bus.mpr[6]=0x6e;
    state.inner=false; state.next_pc=0; state.target=0xd8ef; state.inner_saved_mpr=0x6e;
    const uint8_t outer[]={0x27,0x46,0x69,0xc6,0x40};
    memcpy(ram+0x1fb,outer,sizeof outer);
    cpu=(TheronV1ColdCpu){.pc=0xdc68,.sp=0xfa};
    ram[0x1fb]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    ram[0x1fb]^=1;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    assert(cpu.pc==0x4628 && cpu.sp==0xfc && cycles==7);
    state.inner=false; state.target=0xd8ef; state.active=true;
    bus.mpr[6]=0x69;
    ram[0x1fe]=0xc6; ram[0x1ff]=0x40;
    cpu=(TheronV1ColdCpu){.pc=0x462f,.sp=0xfd};
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_RETURN);
    assert(cpu.pc==0x40c7 && cpu.sp==0xff && !state.active);





    free(cd); free(ram);
}

static void check_us_visibility_mask(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192));
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<4;i++) {
        memset(ram,0,8192);
        memcpy(ram+0x1fb,frame,sizeof frame);
        ram[0xdfb]=(uint8_t)(i==1); ram[0x92b]=(uint8_t)(i==1 || i==2);
        for(unsigned j=0;j<7;j++) {
            unsigned off=2u+4u*j;
            ram[0x9f4u+off]=5;
            ram[0xa10u+off]=(uint8_t)(j%3u==0?8:j%3u==1?3:5);
        }
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdbea,.sp=0xfa,.x=2};
        unsigned cycles;
        bool helper=false;
        for(unsigned k=0;k<200 && cpu.pc!=0xdc16u;k++) {
            if(cpu.pc==0x5b8fu && !helper) {
                helper=true;
                ram[0x1f8]^=1;
                assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                ram[0x1f8]^=1;
            }
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        }
        assert(cpu.pc==0xdc16u && cpu.sp==0xfa && !memcmp(ram+0x1fb,frame,sizeof frame));
        assert(helper==(i==0 || i==3));
        if(helper) {
            assert(cpu.x==2 && cpu.a==7);
            for(unsigned j=0;j<7;j++) {
                unsigned off=2u+4u*j;
                assert(ram[0x9f4u+off]==(j%3u==0?6u:j%3u==1?4u:5u));
            }
        } else assert(cpu.a==1 && cpu.y==(i==1?1:0));
    }
    free(cd); free(ram);
}

/* $DB93 checks the projected length and prepares the indexed lookup.
 * The two early exits and both shift paths preserve the far frame. */
static void check_us_visibility_index(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<4;i++) {
        memset(ram,0,8192);
        memcpy(ram+0x1fb,frame,sizeof frame);
        ram[0xa06]=0; ram[0xb5]=(uint8_t)(i==0?0x0d:i==1?0x0e:0x0c);
        ram[0x982]=0x80; ram[0x986]=1; ram[0xdfb]=(uint8_t)(i==3);
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdb93,.sp=0xfa,.x=2,.p=1};
        unsigned cycles;
        cd[6u*8192u+(0xdb93u&8191u)]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        cd[6u*8192u+(0xdb93u&8191u)]^=1;
        for(unsigned j=0;j<20 && cpu.pc!=0xdbea && cpu.pc!=0xdbb3;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        assert(cpu.sp==0xfa && !memcmp(ram+0x1fb,frame,sizeof frame));
        assert(cpu.pc==(i<2?0xdbea:0xdbb3));
        if(i>=2) assert(cpu.a==0x0a && ram[0xb9]==(i==3?8:4));
    }
    free(cd); free(ram);
}

/* $DB6A carries the first subtraction into the second coordinate.
 * Exercise both exits and verify the shifts and scratch bytes. */
static void check_us_visibility_projection(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<4;i++) {
        memset(ram,0,8192);
        memcpy(ram+0x1fb,frame,sizeof frame);
        ram[0x97a]=(uint8_t)(i==0?1:0); ram[0x982]=(uint8_t)(i==0?0:1);
        ram[0x97e]=(uint8_t)(i==0?7:0); ram[0x986]=0;
        ram[0x996]=1; ram[0x992]=1;
        ram[0x98a]=0; ram[0x98e]=(uint8_t)(i==2?0xff:0);
        if(i==3) { ram[0x97e]=0; ram[0x986]=0xff; }
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdb6a,.sp=0xfa,.x=2};
        unsigned cycles;
        cd[6u*8192u+(0xdb6au&8191u)]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        cd[6u*8192u+(0xdb6au&8191u)]^=1;
        for(unsigned j=0;j<20 && cpu.pc!=0xdbea && cpu.pc!=0xdb93;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        assert(cpu.sp==0xfa && !memcmp(ram+0x1fb,frame,sizeof frame));
        assert(cpu.pc==(i==2 ? 0xdb93 : 0xdbea));
        if(i!=0 && i!=3) assert(ram[0x8b]==0x80 && ram[0x8a]==0x40);
    }
    free(cd); free(ram);
}

/* $DB44 clamps each signed extent independently after the clip returns.
 * $80..$FB take the stores, while nonnegative and already-clamped values
 * leave both paired coordinates unchanged. */
static void check_us_visibility_clamp(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    const uint8_t values[]={0x00,0x7f,0x80,0xfb,0xfc,0xff};
    for(unsigned i=0;i<sizeof values;i++) {
        memset(ram,0,8192);
        memcpy(ram+0x1fb,frame,sizeof frame);
        ram[0x9b2]=0x13; ram[0x9b6]=values[i];
        ram[0x9ba]=0x25; ram[0x9be]=values[sizeof values-1u-i];
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdb44,.sp=0xfa,.x=2};
        unsigned cycles;
        cd[6u*8192u+(0xdb44u&8191u)]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        cd[6u*8192u+(0xdb44u&8191u)]^=1;
        for(unsigned j=0;j<20 && cpu.pc!=0xdb6au;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP && cycles);
        assert(cpu.pc==0xdb6a && cpu.sp==0xfa && bus.mpr[6]==0x6e);
        bool first=values[i]>=0x80u && values[i]<0xfcu;
        uint8_t second_value=values[sizeof values-1u-i];
        bool second=second_value>=0x80u && second_value<0xfcu;
        assert(ram[0x9b2]==(first?0:0x13) && ram[0x9b6]==(first?0xfc:values[i]));
        assert(ram[0x9ba]==(second?0:0x25) && ram[0x9be]==(second?0xfc:second_value));
        assert(!memcmp(ram+0x1fb,frame,sizeof frame));
    }
    free(cd); free(ram);
}

/* $DD09 clips the coordinate, then calls the $5BA5 bit writer.
 * The negative coordinate branch reaches a distinct far call. */
static void check_us_visibility_clip(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192));
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    memcpy(ram+0x1fb,frame,sizeof frame);
    for(unsigned i=0;i<3;i++) {
        ram[0x988]=(uint8_t)(i==1?0u:10u); ram[0x98c]=0;
        ram[0x990]=4; ram[0x994]=0; ram[0x970]=0x20;
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu cpu={.pc=0xdd09,.sp=0xf8,.p=0,.a=1,.x=(uint8_t)(i==2?255:0),.y=0};
        ram[0x1f9]=0x43; ram[0x1fa]=0xdb;
        unsigned cycles;
        ram[0x1f9]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        ram[0x1f9]^=1;
        for(unsigned j=0;j<60 && cpu.pc!=0xdb44 && cpu.pc!=0xdd3f;j++)
            assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
        if(i==1) {
            assert(cpu.pc==0xdd3f && cpu.sp==0xf7 && ram[0x988]==0 && ram[0x98c]==0);
        } else {
            assert(cpu.pc==0xdb44 && cpu.sp==0xfa);
            if(i==0) assert(ram[0x988]==4 && ram[0x970]==0x22);
        }
        assert(!memcmp(ram+0x1fb,frame,sizeof frame));
    }
    free(cd); free(ram);
}

/* Every active source block rejects a changed instruction. Earlier
 * blocks need not be reread after control has passed into another block. */
static void check_us_visibility_block_auth(const uint8_t *media,size_t size,const char *md5)
{
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(scene_media_copy_user(media,size,md5,0x82000u,cd,8192));
    assert(scene_media_copy_user(media,size,md5,0x82000u+6u*8192u,cd+6u*8192u,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1NativeMainInitSource source;
    assert(theron_v1_native_main_init_read(media,size,md5,&source));
    const uint16_t pcs[]={0xd8ef,0xd931,0xd969,0xda26,0xdab1,0xdc69,0xdd09,0x5ba5};
    const uint16_t starts[]={0xd8ef,0xd92a,0xd969,0xda26,0xdaaa,0xdc69,0xdd09,0x5ba5};
    const uint8_t frame[]={0x27,0x46,0x69,0xc6,0x40};
    for(unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
        memset(ram,0,8192); memcpy(ram+0x1fb,frame,sizeof frame);
        uint8_t sp=0xfa;
        if(i==5) { sp=0xf8; ram[0x1f9]=0xb7; ram[0x1fa]=0xda; }
        if(i==6 || i==7) { sp=0xf8; ram[0x1f9]=0x43; ram[0x1fa]=0xdb; }
        if(i==7) { sp=0xf6; ram[0x1f7]=0x65; ram[0x1f8]=0xdd; }
        TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
        TheronV1ColdCpu initial={.pc=pcs[i],.sp=sp,.p=0};
        TheronV1ColdCpu cpu=initial;
        unsigned cycles;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
        cpu=initial;
        size_t off=(i==7?0u:6u)*8192u+(starts[i]&8191u);
        cd[off]^=1;
        assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
        cd[off]^=1;
    }
    /* A prior block is outside the current instruction's ownership. */
    memcpy(ram+0x1fb,frame,sizeof frame);
    cd[6u*8192u+(0xd8efu&8191u)]^=1;
    TheronV1NativeMainInit state={.active=true,.target=0xd8ef,.saved_mpr=0x69};
    TheronV1ColdCpu cpu={.pc=0xd931,.sp=0xfa,.p=0};
    unsigned cycles;
    assert(theron_v1_native_main_init_step(&source,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
    free(cd); free(ram);
}

static void test(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    if (!jp) { check_us_actor_branch(media,(size_t)len,md5);
        check_us_slot_boundaries(media,(size_t)len,md5);
        check_us_visibility_coordinates(media,(size_t)len,md5);
        check_us_visibility_bounds(media,(size_t)len,md5);
        check_us_visibility_scale(media,(size_t)len,md5);
        check_us_visibility_offset(media,(size_t)len,md5);
        check_us_visibility_loop_body(media,(size_t)len,md5);
        check_us_visibility_slot(media,(size_t)len,md5);
        check_us_visibility_loop(media,(size_t)len,md5);
        check_us_visibility_post(media,(size_t)len,md5);
        check_us_visibility_difference(media,(size_t)len,md5);
        check_us_visibility_nested_return(media,(size_t)len,md5);
        check_us_visibility_mask(media,(size_t)len,md5);
        check_us_visibility_index(media,(size_t)len,md5);
        check_us_visibility_projection(media,(size_t)len,md5);
        check_us_visibility_clamp(media,(size_t)len,md5);
        check_us_visibility_clip(media,(size_t)len,md5);
        check_us_visibility_block_auth(media,(size_t)len,md5); }
    TheronV1NativeMainInitSource s;
    assert(theron_v1_native_main_init_read(media,(size_t)len,md5,&s));
    media[0]^=1;
    assert(!theron_v1_native_main_init_read(media,(size_t)len,md5,&s));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(media,(size_t)len,md5,base+12u*8192u,cd+12u*8192u,8192u));
    assert(scene_media_copy_user(media,(size_t)len,md5,base+5u*8192u,cd+5u*8192u,8192u));
    assert(scene_media_copy_user(media,(size_t)len,md5,base,cd,8192u));
    assert(scene_media_copy_user(media,(size_t)len,md5,base+7u*8192u,cd+7u*8192u,8192u));
    /* Bank $82 is loaded from a later CD extent in each regional image. */
    assert(scene_media_copy_user(media,(size_t)len,md5,jp?0x267800u:0x268000u,
        cd+26u*8192u,8192u));
    media[0]^=1; /* Restore the authenticated source after the negative check. */
    check_nested_c141(media,(size_t)len,md5,jp);
    check_panel_return(media,(size_t)len,md5,jp);
    check_alternate_install(media,(size_t)len,md5,jp);
    free(media);
    memcpy(cd+0x11f,s.main,sizeof s.main);
    memcpy(cd+(s.palette_pc&8191u),s.palette,sizeof s.palette);
    memcpy(cd+(s.mapper_pc&8191u),s.mapper,sizeof s.mapper);
    memcpy(cd+(s.wrapper_pc&8191u),s.wrapper,sizeof s.wrapper);
    memcpy(cd+7u*8192u+0x1570,s.first,sizeof s.first);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x82,0x83,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0]=0x68; ram[0x1fe]=0x5c; ram[0x1ff]=0x40;
    TheronV1ColdCpu cpu={.pc=0x411f,.sp=0xfd,.x=3,.y=4,.p=4};
    TheronV1NativeMainInit state={0};
    unsigned cycles=0,steps=0;
    bool child=false,palette=false,upload=false,writer=false,returned_upload=false,route=false,inner=false;
    for(;steps<20000;++steps) {
        uint16_t pc=cpu.pc;
        TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles);
        if(r==THERON_MAIN_INIT_INVALID) fprintf(stderr,"invalid pc=%04x sp=%02x m3=%02x m6=%02x step=%u\n",pc,cpu.sp,bus.mpr[3],bus.mpr[6],steps);
        assert(r!=THERON_MAIN_INIT_INVALID && cycles && cycles<=8);
        if(pc==0xd570) { child=true; assert(bus.mpr[6]==0x6f); }
        if(pc==s.palette_pc) palette=true;
        if(pc==s.upload_pc) { upload=true; assert(bus.mpr[6]==0x6d && bus.mpr[3]==0x74); }
        if(pc==s.writer_pc) { writer=true; }
        if(pc==s.route_pc) route=true;
        if(pc==s.route_inner_pc) inner=true;
        if(upload && pc==s.wrapper_pc+0x45u) returned_upload=true;
        if(r==THERON_MAIN_INIT_FAR_CHILD) {
            fprintf(stderr,"external %04x return %04x steps %u\n",cpu.pc,state.external_resume_pc,steps);
            assert(cpu.pc==(jp?0x5034:0x5039) && bus.mpr[6]==0x6f &&
                ram[0x3e]==3 && ram[0x29]==3 && route && inner);
            break;
        }
    }
    assert(child && palette && upload && writer && returned_upload);
    cpu.pc=0x411f; cpu.sp=0xfd; cpu.p=4; state=(TheronV1NativeMainInit){0};
    bus.mpr[6]=0x6b; ram[0x61]=1;
    bool nested=false;
    for(unsigned i=0;i<150;++i) {
        TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles);
        assert(r!=THERON_MAIN_INIT_INVALID);
        if(r==THERON_MAIN_INIT_FAR_CHILD) {
            assert(cpu.pc==0xce53 && bus.mpr[6]==0x6f);
            nested=true; break;
        }
    }
    assert(nested);
    /* Execute the VDC setup with the original zero-length transfer. */
    uint8_t saved_mpr[8]; memcpy(saved_mpr,bus.mpr,sizeof saved_mpr);
    TheronV1SceneColdBusStorage saved_storage=bus.storage;
    VdcWrites writes={0};
    storage.write_other=record_vdc_write; storage.other_context=&writes;
    bus.storage=storage; bus.mpr[0]=0xff; bus.mpr[1]=0xf8;
    bus.mpr[2]=0x82; bus.mpr[7]=0;
    memset(ram+0x1e1,0,14);
    ram[0x1e1]=0x3a; ram[0x1e2]=0x46;
    ram[0x1e4]=0xd4; ram[0x1e5]=0x3a;
    ram[0x1eb]=0xb9; ram[0x1ec]=0x44;
    ram[0x1ed]=0x1d; ram[0x1ee]=0x40;
    ram[0]=0xe0; ram[1]=0x47; ram[2]=0x20; ram[3]=0x00;
    ram[6]=0x20; ram[7]=0x00;
    cpu=(TheronV1ColdCpu){.pc=0x466b,.sp=0xe0,.p=4};
    for(unsigned i=0;i<32 && cpu.pc!=0x463b;++i) {
        bool ok=theron_v1_native_stage_466b_step(&bus,&cpu,&cycles);
        if (!ok) fprintf(stderr,"VDC stage failed pc=%04x sp=%02x step=%u\n",cpu.pc,cpu.sp,i);
        assert(ok);
        assert(cycles>0);
    }
    assert(cpu.pc==0x463b && cpu.sp==0xe2 && writes.writes==4);
    assert(writes.ports[0]==0x1fe000u && writes.values[0]==0);
    assert(writes.ports[1]==0x1fe002u && writes.values[1]==0x20);
    assert(writes.ports[2]==0x1fe003u && writes.values[2]==0);
    assert(writes.ports[3]==0x1fe000u && writes.values[3]==2);
    assert(ram[0x5a]==0);
    memcpy(bus.mpr,saved_mpr,sizeof saved_mpr); bus.storage=saved_storage;
    /* Exercise the two immediate CMP and following carry branches in the
     * authenticated $CD73 sprite body, independently of the caller path. */
    memcpy(cd+7u*8192u+(s.sprite_pc&8191u),s.sprite,sizeof s.sprite);
    bus.mpr[6]=0x6f;
    const unsigned offsets[]={25u,29u};
    for(unsigned i=0;i<2;++i) {
        unsigned off=offsets[i];
        assert(s.sprite[off]==0xc9u);
        uint8_t imm=s.sprite[off+1],op=s.sprite[off+2];
        assert(op==0x90u || op==0xb0u);
        assert(imm>0 && imm<255);
        for(unsigned j=0;j<3;++j) {
            uint8_t a=(uint8_t)(imm+j-1u);
            cpu=(TheronV1ColdCpu){.pc=(uint16_t)(s.sprite_pc+off),.sp=0xe0,.a=a,.p=4};
            state=(TheronV1NativeMainInit){.active=true};
            assert(theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
            assert(cycles==2 && cpu.pc==s.sprite_pc+off+2u);
            assert(!!(cpu.p&1u)==(a>=imm) && !!(cpu.p&2u)==(a==imm));
            bool take=op==0x90u ? a<imm : a>=imm;
            uint16_t expected=(uint16_t)(cpu.pc+2u+(take?(int8_t)s.sprite[off+3]:0));
            assert(theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
            assert(cpu.pc==expected && cycles==(take?4u:2u));
        }
    }
    cd[0x11f]^=1; cpu.pc=0x411f; state=(TheronV1NativeMainInit){0};
    assert(theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    /* The far wrapper returns through the adjusted inline descriptor.
     * Direct scene-main callers must yield ownership to the timed caller.
     * Ordinary and nested wrapper returns remain under main-init. */
    {
        const uint16_t callers[]={0x5d8a,0x5d8c,0x407f,0x4089,0x4125,0x418f};
        bus.mpr[2]=0x68; bus.mpr[6]=0x69;
        for(unsigned i=0;i<sizeof callers/sizeof callers[0];i++) {
            uint16_t raw=(uint16_t)(callers[i]-1u);
            ram[0x1fc]=(uint8_t)raw; ram[0x1fd]=(uint8_t)(raw>>8);
            cpu=(TheronV1ColdCpu){.pc=(uint16_t)(s.wrapper_pc+76u),.sp=0xfb};
            state=(TheronV1NativeMainInit){.active=true,.saved_mpr=0x69,.startup=i==5u};
            TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(
                &s,&state,&bus,&cpu,&cycles);
            assert(r==(i<4u || i==5u ? THERON_MAIN_INIT_RETURN : THERON_MAIN_INIT_STEP));
            assert(cpu.pc==callers[i] && cpu.sp==0xfd && cycles==7 && !state.active);
        }
        ram[0x1fc]=0x89; ram[0x1fd]=0x5d;
        cpu=(TheronV1ColdCpu){.pc=(uint16_t)(s.wrapper_pc+76u),.sp=0xfb};
        state=(TheronV1NativeMainInit){.active=true,.inner=true,.saved_mpr=0x69};
        assert(theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_STEP);
        assert(cpu.pc==0x5d8a && state.active && !state.inner);
    }
    free(ram); free(cd); printf("PASS %s main init\n",jp?"JP":"US");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if(!jp && !us) return 77;
    if(jp) test(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if(us) test(us,THERON_TRACK02_MD5_US_BIN,false);
    return 0;
}
