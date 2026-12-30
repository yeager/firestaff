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

static void test(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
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
