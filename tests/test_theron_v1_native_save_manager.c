#include "theron_v1_native_save_manager.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],initial[8192],backup[2048];
static void load(const char *p,uint8_t *b,size_t n)
{
    FILE *f=fopen(p,"rb"); assert(f && fread(b,1,n,f)==n && fgetc(f)==EOF); fclose(f);
}
static uint32_t fnv(const uint8_t *p,size_t n)
{ uint32_t h=2166136261u; while(n--) h=(h^*p++)*16777619u; return h; }
/* The BIOS call is an explicit boundary. Return only the authentic JSR
 * frame here; the separate BM tests own its actual hardware behavior. */
static void return_call(TheronV1ColdCpu *c,uint16_t raw,uint8_t result)
{
    uint8_t lo=ram[0x100u|++c->sp],hi=ram[0x100u|++c->sp];
    assert((uint16_t)(lo|((uint16_t)hi<<8))==raw);
    c->pc=(uint16_t)(raw+1); c->a=result;
}
/* HuC6280 instruction timings for the authenticated path. */
static unsigned expected_cycles(uint8_t op,uint16_t pc,uint16_t next)
{
    switch(op) {
    case 0xad: case 0xae: case 0xac: case 0xbd: case 0xb9:
    case 0x8d: case 0x9d: case 0x9c: case 0x0d: return 5;
    case 0x85: case 0x64: case 0x86: case 0x84: case 0x4c: return 4;
    case 0x48: return 3;
    case 0x68: return 4;
    case 0x20: return 7;
    case 0xf0: case 0x90: return next==(uint16_t)(pc+2u) ? 2 : 4;
    default: return 2;
    }
}
static void run(const char *page,const char *memory,unsigned ordinal,unsigned slot,bool failed)
{
    load(page,cd+5u*8192u,8192); load(memory,initial,8192);
    assert(fnv(cd+5u*8192u,8192)==0xdaf6d922u);
    assert(fnv(initial,8192)==0xe56c4c43u);
    memcpy(ram,initial,sizeof ram);
    /* Vary only the bounded source inputs for the original branches. */
    ram[0x67c]=(uint8_t)ordinal; ram[0xdfd]=0; cd[0x2b8]=(uint8_t)slot;
    uint8_t before[8192]; memcpy(before,ram,sizeof before);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0xde21,.sp=0xff};
    unsigned calls=0,steps=0,total=0;
    for (;steps<3000;steps++) {
        unsigned n=0; uint16_t pc=cpu.pc;
        TheronV1SaveManagerResult r=theron_v1_native_save_manager_step(&bus,&cpu,&n);
        if(!n || r==THERON_SAVE_MANAGER_INVALID || r==THERON_SAVE_MANAGER_BOUNDARY)
            fprintf(stderr,"serializer step=%u pc=%04x next=%04x r=%d n=%u x=%02x y=%02x a=%02x p=%02x sp=%02x ordinal=%u slot=%u failed=%d\n",steps,pc,cpu.pc,r,n,cpu.x,cpu.y,cpu.a,cpu.p,cpu.sp,ordinal,slot,failed);
        assert(n && r!=THERON_SAVE_MANAGER_INVALID && r!=THERON_SAVE_MANAGER_BOUNDARY);
        uint8_t op=cd[5u*8192u+(pc-0xc000u)];
        assert(n==expected_cycles(op,pc,cpu.pc));
        total+=n;
        if (r==THERON_SAVE_MANAGER_CALL) {
            assert(n==7);
            unsigned offset=(slot-1u)*0x88u;
            if (calls<2) assert(ram[0xf8]==0xff && ram[0xf9]==0xdd &&
                ram[0xfa]==0x7c && ram[0xfb]==0x26 && ram[0xfc]==0x86 &&
                ram[0xfd]==0 && ram[0xfe]==(uint8_t)offset &&
                ram[0xff]==(uint8_t)(offset>>8));
            if (calls++==0) {
                assert(pc==0xde69 && cpu.pc==0xe04e);
                return_call(&cpu,0xde6b,failed ? 1 : 0);
            } else if (calls==2) {
                assert(pc==0xdef8 && cpu.pc==0xe051 && cpu.sp==0xfd);
                assert(ram[0x67c]==(uint8_t)((failed ? 0u : ordinal)|(1u<<ordinal)));
                for(unsigned i=0;i<6;i++) {
                    unsigned j=i/2u*16u;
                    assert(ram[0x67d+i]==before[(i&1u ? 0x984u : 0x980u)+j]);
                }
                for(unsigned i=0;i<7;i++) assert(ram[0x683+i]==before[0xa10u+4u*i]);
                const unsigned base[]={0xa2c,0xa7c,0xacc,0xb1c,0xb6c,0xbbc};
                for(unsigned col=0;col<6;col++) for(unsigned i=0;i<20;i++)
                    assert(ram[0x68a+20u*col+i]==before[base[col]+4u*i]);
                return_call(&cpu,0xdefa,0);
            } else {
                assert(calls==3 && pc==0xdf26 && cpu.pc==0xe009 && cpu.sp==0xfc);
                assert(ram[0xf8]==4 && ram[0xfa]==0 && ram[0xfb]==0x40 &&
                    ram[0xfc]==0 && ram[0xfd]==3 && ram[0xfe]==(uint8_t)(0xc7+4u*ordinal) && ram[0xff]==1);
                return_call(&cpu,0xdf28,0);
                assert(theron_v1_native_save_manager_step(&bus,&cpu,&n)==THERON_SAVE_MANAGER_STEP);
                assert(n==4 && cpu.pc==0xdf2a && cpu.sp==0xff && cpu.a==ordinal);
                assert(theron_v1_native_save_manager_step(&bus,&cpu,&n)==THERON_SAVE_MANAGER_INVALID && !n);
                assert(total>1000); return;
            }
        }
    }
    assert(!"instruction limit");
}
static void reject(const char *page,const char *memory)
{
    load(page,cd+5u*8192u,8192); load(memory,ram,8192);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus b; assert(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
    TheronV1ColdCpu c={.pc=0xde21,.sp=0xff}; unsigned n;
    cd[5u*8192u+0x1e21]^=1;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_INVALID && !n);
    cd[5u*8192u+0x1e21]^=1; c.p=8;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_INVALID);
    c.p=0; c.pc=0xde2c; c.x=1;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_STEP && n==2 && c.pc==0xde2e);
    c.pc=0xde3a; c.p=1;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_STEP && n==2 && c.pc==0xde3c);
    cd[5u*8192u+0x1efb]^=1; c.pc=0xde21;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_INVALID && !n);
    cd[5u*8192u+0x1efb]^=1;
    cd[5u*8192u+0x1f0f]^=1;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_INVALID && !n);
    cd[5u*8192u+0x1f0f]^=1;
    c.pc=0xde5c; cd[0x2b8]=0;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_BOUNDARY && !n);
    c.pc=0xde22;
    assert(theron_v1_native_save_manager_step(&b,&c,&n)==THERON_SAVE_MANAGER_INVALID);
}
/* The special and nonzero-selector paths skip the two BM calls. */
static void special(const char *page,const char *memory,uint8_t old,uint8_t selector)
{
    load(page,cd+5u*8192u,8192); load(memory,ram,8192);
    ram[0x67c]=old; ram[0xdfd]=selector;
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu c={.pc=0xde21,.sp=0xff};
    for(unsigned i=0;i<80;i++) {
        unsigned n=0; uint16_t pc=c.pc;
        TheronV1SaveManagerResult r=theron_v1_native_save_manager_step(&bus,&c,&n);
        assert(n && r!=THERON_SAVE_MANAGER_INVALID && r!=THERON_SAVE_MANAGER_BOUNDARY);
        assert(n==expected_cycles(cd[5u*8192u+(pc-0xc000u)],pc,c.pc));
        if(r==THERON_SAVE_MANAGER_CALL) {
            uint8_t value=selector ? old : (uint8_t)(old&0x7f);
            unsigned sum=4u*value;
            uint8_t lo=(uint8_t)(sum+0xc7u),hi=(uint8_t)(3u+(((uint8_t)sum+0xc7u)>>8));
            if(selector) { lo=0xc3; hi=3; }
            assert(pc==0xdf26 && c.pc==0xe009 && c.sp==0xfc);
            assert(ram[0xf8]==4 && ram[0xfa]==0 && ram[0xfb]==0x40 &&
                ram[0xfc]==0 && ram[0xfd]==hi && ram[0xfe]==lo && ram[0xff]==1);
            return_call(&c,0xdf28,0);
            assert(theron_v1_native_save_manager_step(&bus,&c,&n)==THERON_SAVE_MANAGER_STEP);
            assert(n==4 && c.pc==0xdf2a && c.sp==0xff && c.a==value && ram[0x67c]==old);
            return;
        }
    }
    assert(!"instruction limit");
}
int main(void)
{
    const char *p=getenv("FIRESTAFF_THERON_SAVE_MANAGER_PAGE");
    const char *m=getenv("FIRESTAFF_THERON_AKUTUBA_MAIN_RAM");
    if (!p || !m) return 77;
    for(unsigned o=0;o<6;o++) for(unsigned s=1;s<=3;s++)
        for(unsigned f=0;f<2;f++) run(p,m,o,s,f!=0);
    special(p,m,6,0); special(p,m,0x7f,0); special(p,m,0x86,0);
    special(p,m,0x86,1); special(p,m,0xff,0xff);
    reject(p,m);
    puts("DMS-SG.001 original serializer paths and boundaries passed"); return 0;
}
