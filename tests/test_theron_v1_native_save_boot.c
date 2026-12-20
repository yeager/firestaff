#include "theron_v1_native_save_boot.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_exec.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
static uint8_t rom[THERON_COLD_BUS_ROM_BYTES];
static bool have_rom;
typedef struct { unsigned count[6],vdc[4]; } PostIo;
static bool post_io(void *context,uint32_t physical,uint8_t value)
{
    PostIo *io=context;
    if((physical>>13)!=0xffu) return false;
    unsigned a=physical&8191u;
    if(a<4u) { ++io->vdc[a]; return true; }
    if(a>=0x402u && a<=0x405u && value==0) { ++io->count[a-0x400u]; return true; }
    return false;
}

static void run(const char *path,unsigned slot,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned sector=slot==6 ? 0 : 4+4*slot;
    assert(!fseek(f,(long)((jp?224u:225u)+0x3c3u+sector)*2352L+16L,SEEK_SET));
    assert(fread(cd+24u*8192u,1,2048,f)==2048); fclose(f);
    memset(ram,0x55,sizeof ram);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .system_rom=have_rom ? rom : NULL,.rom_size=have_rom ? sizeof rom : 0};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu c={.pc=0x4000,.sp=0xe7,.a=0x71,.x=0x23,.y=0x45,.p=0x83};
    unsigned total=0,n=0;
    for(unsigned i=0;i<8;i++) {
        unsigned cycles=999;
        uint16_t pc=c.pc;
        TheronV1SaveBootResult r=theron_v1_native_save_boot_step(&bus,&c,&cycles);
        if(r==THERON_SAVE_BOOT_INVALID)
            fprintf(stderr,"save boot slot=%u pc=%04x p=%02x step=%u\n",slot,pc,c.p,i);
        assert(r!=THERON_SAVE_BOOT_INVALID);
        if(r==THERON_SAVE_BOOT_TII) {
            assert(slot==6 && c.pc==0x4002 && cycles==0 && ram[0]==0);
            /* The transfer is owned by the shared timed block-transfer
             * scheduler. Model its completed state for this prefix test. */
            for(unsigned j=0;j<15;j++) ram[j+1]=ram[j];
            c.pc=0x4009; total+=17+6*15; continue;
        }
        total+=cycles;
        if(r==THERON_SAVE_BOOT_FADE) {
            assert(c.pc==0xe02d && c.sp==0xe5 && ram[0x1e6]==(slot==6?0x11:0x0d) &&
                   ram[0x1e7]==0x40 && ram[0x700]==(slot==6?8:9));
            if(slot!=6) assert(ram[0x701]==slot);
            assert(total==(slot==6 ? 4+107+2+5+2+7 : 2+5+2+5+2+7));
            assert(c.a==0 && c.x==0x23 && c.y==0x45);
            /* Complete the fade's RTS at the authentic caller. */
            c.pc=slot==6 ? 0x4012 : 0x400e; c.sp=0xe7;
            for(unsigned j=0;j<3;j++) {
                unsigned ncycles=0;
                TheronV1SaveBootResult q=theron_v1_native_save_boot_step(&bus,&c,&ncycles);
                assert(ncycles==(j==0 ? 2u : j==1 ? 4u : 7u));
                if(j<2) assert(q==THERON_SAVE_BOOT_STEP);
                else assert(q==THERON_SAVE_BOOT_PSG);
            }
            assert(c.pc==0xe0d8 && c.sp==0xe5 && ram[0xff]==1 &&
                ram[0x1e6]==(slot==6 ? 0x18 : 0x14) && ram[0x1e7]==0x40);
            assert(theron_v1_native_save_boot_psg_caller(&bus,slot==6 ? 0x4018 : 0x4014));
            assert(!theron_v1_native_save_boot_psg_caller(&bus,slot==6 ? 0x4014 : 0x4018));
            n++; break;
        }
    }
    assert(n==1);
    PostIo io={0};
    bus.storage.write_other=post_io; bus.storage.other_context=&io;
    c=(TheronV1ColdCpu){.pc=slot==6 ? 0x4019 : 0x4015,.sp=0xff,.p=0x84};
    uint16_t post=c.pc;
    unsigned post_steps=0;
    while(c.pc!=(uint16_t)(post+0x2bu) && post_steps++<4000u) {
        unsigned cycles=0;
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&cycles) && cycles);
    }
    assert(post_steps<4000u && c.sp==0xff && c.x==0 && c.y==0 && (c.p&2u));
    assert(io.vdc[0]==1 && io.vdc[2]==1 && io.vdc[3]==1);
    assert(io.count[2]==1 && io.count[3]==1 && io.count[4]==512 && io.count[5]==512);
    assert((ram[0xf3]&0xc0u)==0 && ram[0xf5]==0);
    unsigned cycles=0;
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&cycles) && cycles==7 &&
           c.pc==0xe05a && c.sp==0xfd && ram[0x1fe]==(uint8_t)(post+45u) && ram[0x1ff]==0x40);
    static const uint16_t pcs[]={0xf02d,0xf030,0xf033,0,0,0};
    for(unsigned i=0;i<6;i++) {
        if(i==0) {
            uint8_t old=ram[0x1fe]; ram[0x1fe]^=1;
            TheronV1ColdCpu before=c; unsigned untouched=123;
            assert(!theron_v1_native_save_boot_post_step(&bus,&c,&untouched));
            assert(!memcmp(&c,&before,sizeof c) && untouched==123); ram[0x1fe]=old;
        }
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&cycles));
        if(i<3) assert(c.pc==pcs[i]);
        assert(cycles==(i==0 ? 4u : i==1 || i==2 ? 5u : i==3 ? 7u : 2u));
    }
    assert(c.pc==post+50u && c.sp==0xff && c.x==3 && c.y==0 && (c.p&3u)==3u);
    uint16_t target=slot==6 ? 0x4141 : 0x413d;
    unsigned ncycles=0;
    uint16_t wrapper=slot==6 ? 0x40e1 : 0x40dd;
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           ncycles==7 && c.pc==wrapper && c.sp==0xfd);
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           ncycles==7 && c.pc==target && c.sp==0xfb &&
           ram[0x1fc]==(uint8_t)(wrapper+2u) && ram[0x1fd]==0x40);
    for(unsigned i=0;i<35u;i++) {
        uint8_t *p=cd+24u*8192u+(target-0x4000u)+i,old=*p;
        *p^=1u; TheronV1ColdCpu before=c; unsigned untouched=123;
        assert(!theron_v1_native_save_boot_post_step(&bus,&c,&untouched));
        assert(!memcmp(&c,&before,sizeof c) && untouched==123); *p=old;
    }
    for(unsigned i=0;i<16u;i++) {
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles));
        assert(ncycles==(i&1u ? 4u : 2u));
    }
    assert(c.pc==target+32u && ram[0xfd]==1 && ram[0xfe]==0 && ram[0xff]==0);
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           ncycles==7 && c.pc==0xe04e && c.sp==0xf9 &&
           ram[0x1fa]==(uint8_t)(target+34u) && ram[0x1fb]==0x41);
    assert(theron_v1_native_save_boot_bm_caller(&bus,&c));
    for(unsigned i=0;i<6u;i++) {
        uint8_t old=ram[0x1fa+i]; ram[0x1fa+i]^=1u;
        assert(!theron_v1_native_save_boot_bm_caller(&bus,&c)); ram[0x1fa+i]=old;
    }
    /* Simulate the BIOS returning to the real inner JSR frame. */
    c.pc=target+35u; c.sp=0xfb; c.a=0;
    for(unsigned i=0;i<6u;i++)
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles));
    assert(c.pc==(uint16_t)(post+53u) && c.sp==0xff && !(c.p&1u));
    unsigned untouched=123; TheronV1ColdCpu stopped=c;
    for(unsigned mode=0;mode<(have_rom ? 2u : 1u);mode++) {
        const uint8_t *saved_rom=bus.storage.system_rom;
        size_t saved_size=bus.storage.rom_size;
        TheronV1ColdCpu saved_cpu=c;
        uint8_t saved_mpr3=bus.mpr[3];
        if(mode || !have_rom) { bus.storage.system_rom=NULL; bus.storage.rom_size=0; }
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) && ncycles==5);
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) && ncycles==5);
        assert(c.pc==post+58u && bus.mpr[3]==0x80u);
        unsigned length=0;
        assert(theron_v1_native_save_boot_tii(&bus,&c,&length));
        assert(length==(slot==6 ? 0xe1u : 0xddu));
        for(unsigned i=0;i<11u;i++) {
            uint8_t *p=cd+24u*8192u+(post+53u-0x4000u)+i,old=*p;
            *p^=1u; unsigned unchanged=123;
            assert(!theron_v1_native_save_boot_tii(&bus,&c,&unchanged) && unchanged==123);
            *p=old;
        }
        bus.mpr[3]^=1u;
        assert(!theron_v1_native_save_boot_tii(&bus,&c,&length));
        bus.mpr[3]^=1u;
        /* Separate the copied destination from the source for mutation checks. */
        memcpy(cd+25u*8192u,cd+24u*8192u,8192u);
        bus.mpr[2]=0x81;
        for(unsigned i=0;i<length;i++) {
            uint8_t v;
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4000u+i),&v));
            assert(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x6000u+i),v));
        }
        c.pc=post+65u;
        bool done=false;
        for(unsigned i=0;i<0x6bu;i++) {
            uint8_t *p=cd+24u*8192u+i,old=*p;
            *p^=1u; TheronV1ColdCpu before=c; unsigned untouched=123;
            assert(!theron_v1_native_save_boot_map(&bus,&c,&untouched,&done));
            assert(!memcmp(&c,&before,sizeof c) && untouched==123); *p=old;
        }
        for(unsigned i=0;i<9u;i++) {
            assert(theron_v1_native_save_boot_map(&bus,&c,&ncycles,&done));
            assert(ncycles==((i&1u)?2u:5u) && done==(i==8u));
        }
        assert(c.pc==post+79u && c.sp==0xff && bus.mpr[2]==0x80u &&
            bus.mpr[3]==0x81u && bus.mpr[4]==0x82u &&
            bus.mpr[5]==0x83u && bus.mpr[6]==0x84u && c.a==0x84u);
        uint8_t expected[4];
        uint16_t table=slot==6 ? 0x40da : 0x40d6;
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(table+i),&expected[i]));
        bool service=false;
        for(unsigned i=0;i<20u;i++) {
            assert(theron_v1_native_save_boot_cd(&bus,&c,&ncycles,&service));
            assert(service==(i==19u));
        }
        assert(c.pc==0xe009 && c.sp==0xfb &&
            ram[0x1fc]==(uint8_t)(post+180u) && ram[0x1fd]==0x40 &&
            ram[0x1fe]==(uint8_t)(post+80u) && ram[0x1ff]==0x40);
        assert(ram[0xf8]==expected[3] && ram[0xfc]==expected[0] &&
            ram[0xfe]==expected[1] && ram[0xfd]==expected[2] &&
            ram[0xfa]==0 && ram[0xfb]==0x30 && ram[0xff]==1);
        assert(theron_v1_syscard_cd_save_boot_context(&bus,c.sp,0));
        for(unsigned i=0;i<4u;i++) {
            uint8_t old=ram[0x1fc+i]; ram[0x1fc+i]^=1u;
            assert(!theron_v1_syscard_cd_save_boot_context(&bus,c.sp,0));
            ram[0x1fc+i]=old;
        }
        unsigned initcycles=0;
        assert(theron_v1_syscard_cd_init_step(&bus,&c,&initcycles)==THERON_CD_INIT_STEP &&
               c.pc==0xec05 && initcycles==4);
        /* Simulate the CD service returning with the BSR frame retained. */
        c.pc=(uint16_t)(post+181u); c.sp=0xfd; c.a=0;
        assert(theron_v1_syscard_cd_save_boot_return(&bus,c.sp,c.pc));
        for(unsigned i=0;i<4u;i++) {
            unsigned next=0;
            assert(theron_v1_native_save_boot_cd_return(&bus,&c,&ncycles,&next));
            assert(next==(i==3u ? 2u : 0u));
        }
        assert(c.pc==post+101u && c.sp==0xff);
        c.pc=(uint16_t)(post+181u); c.sp=0xfd; c.a=1;
        unsigned next=0;
        assert(theron_v1_native_save_boot_cd_return(&bus,&c,&ncycles,&next));
        assert(theron_v1_native_save_boot_cd_return(&bus,&c,&ncycles,&next) &&
            next==1u && c.pc==post+142u && c.sp==0xfd);
        /* Successful retry exits the BSR, then the first descriptor calls
         * CD_EXEC directly. The destination can overwrite the caller. */
        c.pc=(uint16_t)(post+101u); c.sp=0xff;
        uint8_t first_expected[4];
        uint16_t first_table=slot==6 ? 0x40d3u : 0x40cfu;
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(first_table+i),&first_expected[i]));
        for(unsigned i=0;i<18u;i++) {
            assert(theron_v1_native_save_boot_cd(&bus,&c,&ncycles,&service));
            assert(!service);
        }
        assert(theron_v1_native_save_boot_cd(&bus,&c,&ncycles,&service) && service);
        assert(c.pc==0xe00f && c.sp==0xfd && ram[0x1fe]==(uint8_t)(post+139u) &&
            ram[0x1ff]==0x40 && ram[0xfa]==0 && ram[0xfb]==0x40 && ram[0xff]==1 &&
            ram[0xfc]==first_expected[0] && ram[0xfe]==first_expected[1] &&
            ram[0xfd]==first_expected[2] && ram[0xf8]==first_expected[3]);
        assert(theron_v1_syscard_cd_save_exec_frame(&bus,c.sp,0));
        for(unsigned i=0;i<2;i++) {
            ram[0x1fe + i]^=1u;
            assert(!theron_v1_syscard_cd_save_exec_frame(&bus,c.sp,0));
            ram[0x1fe + i]^=1u;
        }
        for(unsigned i=0;i<7u;i++) {
            TheronV1CdExecResult r=theron_v1_syscard_cd_exec_step(&bus,&c,&ncycles);
            assert(r==(i==6u ? THERON_CD_EXEC_READ : THERON_CD_EXEC_STEP));
        }
        assert(c.pc==0xec05 && c.sp==0xfb && ram[0x1fc]==0xf7 && ram[0x1fd]==0xeb);
        /* Simulate the read completing after replacing the caller code. */
        uint8_t *caller=cd+24u*8192u+(post+137u-0x4000u),old=*caller;
        *caller^=1u; c.pc=0xebf8; c.sp=0xfd; c.a=0;
        for(unsigned i=0;i<5u;i++) {
            TheronV1CdExecResult r=theron_v1_syscard_cd_exec_step(&bus,&c,&ncycles);
            assert(r==(i==4u ? THERON_CD_EXEC_JUMP : THERON_CD_EXEC_STEP));
        }
        assert(c.pc==0x4000 && c.sp==0xff); *caller=old;
        bus.mpr[2]=0x80; bus.mpr[4]=0x82; bus.mpr[5]=0x83; bus.mpr[6]=0x6d;
        bus.storage.system_rom=saved_rom; bus.storage.rom_size=saved_size;
        bus.mpr[3]=saved_mpr3; c=saved_cpu;
    }
    for(unsigned i=0;i<0x35u;i++) {
        uint8_t *p=cd+24u*8192u+(post-0x4000u)+i,old=*p;
        *p^=1u; c=(TheronV1ColdCpu){.pc=post,.sp=0xff}; stopped=c;
        assert(!theron_v1_native_save_boot_post_step(&bus,&c,&untouched));
        assert(!memcmp(&c,&stopped,sizeof c) && untouched==123); *p=old;
    }
    unsigned base=slot==6 ? 0x12u : 0x0eu;
    uint16_t raw=(uint16_t)(0x4000u+base+6u);
    for(unsigned i=0;i<7;i++) {
        uint8_t *p=cd+24u*8192u+base+i,old=*p;
        *p^=0x80;
        assert(!theron_v1_native_save_boot_psg_caller(&bus,raw));
        TheronV1ColdCpu before={.pc=(uint16_t)(0x4000u+base),.sp=0xe7},bad=before;
        unsigned cycles=123;
        assert(theron_v1_native_save_boot_step(&bus,&bad,&cycles)==THERON_SAVE_BOOT_INVALID);
        assert(!memcmp(&bad,&before,sizeof bad) && cycles==123);
        *p=old;
    }
    /* Every byte of the actual entry must be checked before modifying CPU. */
    unsigned len=slot==6?17:14;
    for(unsigned i=0;i<len;i++) {
        uint8_t *p=cd+24u*8192u+i,old=*p;
        *p^=0x80;
        TheronV1ColdCpu before={.pc=0x4000,.sp=0xe7},bad=before;
        unsigned cycles=123;
        assert(theron_v1_native_save_boot_step(&bus,&bad,&cycles)==THERON_SAVE_BOOT_INVALID);
        assert(!memcmp(&bad,&before,sizeof bad) && cycles==123);
        *p=old;
    }
    bus.mpr[6]=0x6c;
    c=(TheronV1ColdCpu){.pc=0x4000,.sp=0xff};
    assert(theron_v1_native_save_boot_step(&bus,&c,&n)==THERON_SAVE_BOOT_INVALID);
}
int main(int argc,char **argv)
{
    if(argc!=3) return 77;
    const char *syscard=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if(syscard) {
        FILE *f=fopen(syscard,"rb"); assert(f && !fseek(f,0,SEEK_END));
        long size=ftell(f);
        assert(size==(long)sizeof rom || size==(long)sizeof rom+512L);
        assert(!fseek(f,size-(long)sizeof rom,SEEK_SET) && fread(rom,1,sizeof rom,f)==sizeof rom);
        fclose(f); have_rom=true;
    }
    for(unsigned slot=0;slot<=6;slot++) run(argv[1],slot,strcmp(argv[2],"jp")==0);
    puts("original save boot prefixes: PASS");
    return 0;
}
