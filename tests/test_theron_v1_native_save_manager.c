#include "theron_v1_native_save_manager.h"
#include "theron_v1_syscard_cd_context.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],initial[8192],backup[2048];
static void load(const char *p,uint8_t *b,size_t n)
{
    FILE *f=fopen(p,"rb"); assert(f && fread(b,1,n,f)==n && fgetc(f)==EOF); fclose(f);
}
/* JP is read from the original raw Track 02. US uses the captured
 * resident page. Both are authenticated before execution. */
static void load_page(const char *path,bool jp)
{
    uint8_t *page=cd+5u*8192u;
    if (!jp) load(path,page,8192);
    else {
        FILE *f=fopen(path,"rb"); assert(f);
        for(unsigned sector=0;sector<4;sector++) {
            long at=(long)(0x8b800u/2048u+sector)*2352L+16L;
            assert(!fseek(f,at,SEEK_SET) && fread(page+sector*2048u,1,2048,f)==2048);
        }
        fclose(f);
    }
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
static void run(const char *page,const char *memory,unsigned ordinal,unsigned slot,bool failed,bool jp)
{
    load_page(page,jp); load(memory,initial,8192);
    assert(fnv(cd+5u*8192u,8192)==(jp ? 0xe90b6a21u : 0xdaf6d922u));
    assert(fnv(initial,8192)==0xe56c4c43u);
    memcpy(ram,initial,sizeof ram);
    /* Vary only the bounded source inputs for the original branches. */
    ram[0x67c]=(uint8_t)ordinal; ram[jp?0xdfc:0xdfd]=0; cd[jp?0x2b5:0x2b8]=(uint8_t)slot;
    uint8_t before[8192]; memcpy(before,ram,sizeof before);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    unsigned delta=jp ? 0x1b2u : 0u;
    TheronV1ColdCpu cpu={.pc=(uint16_t)(0xde21u-delta),.sp=0xff};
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
            if (calls<2) assert(ram[0xf8]==(jp?0x4d:0xff) && ram[0xf9]==(jp?0xdc:0xdd) &&
                ram[0xfa]==0x7c && ram[0xfb]==0x26 && ram[0xfc]==0x86 &&
                ram[0xfd]==0 && ram[0xfe]==(uint8_t)offset &&
                ram[0xff]==(uint8_t)(offset>>8));
            if (calls++==0) {
                /* LDY $42B5; LDA $DC46,Y / $DC49,Y
                 * (JP addresses, US +$1B2) selects the original table. */
                unsigned table=5u*8192u+((0xddf8u-delta)-0xc000u);
                assert(cd[jp?0x2b5u:0x2b8u]==slot);
                assert(ram[0xfe]==cd[table+slot] && ram[0xff]==cd[table+3u+slot]);
                assert(pc+delta==0xde69 && cpu.pc==0xe04e);
                return_call(&cpu,(uint16_t)(0xde6bu-delta),failed ? 1 : 0);
            } else if (calls==2) {
                assert(pc+delta==0xdef8 && cpu.pc==0xe051 && cpu.sp==0xfd);
                assert(ram[0x67c]==(uint8_t)((failed ? 0u : ordinal)|(1u<<ordinal)));
                for(unsigned i=0;i<6;i++) {
                    unsigned j=i/2u*16u;
                    assert(ram[0x67d+i]==before[(i&1u ? 0x984u : 0x980u)+j-(jp?1u:0u)]);
                }
                for(unsigned i=0;i<7;i++) assert(ram[0x683+i]==before[0xa10u+4u*i-(jp?1u:0u)]);
                const unsigned base[]={0xa2c,0xa7c,0xacc,0xb1c,0xb6c,0xbbc};
                for(unsigned col=0;col<6;col++) for(unsigned i=0;i<20;i++)
                    assert(ram[0x68a+20u*col+i]==before[base[col]+4u*i-(jp?1u:0u)]);
                return_call(&cpu,(uint16_t)(0xdefau-delta),0);
            } else {
                assert(calls==3 && pc+delta==0xdf26 && cpu.pc==0xe009 && cpu.sp==0xfc);
                assert(ram[0xf8]==4 && ram[0xfa]==0 && ram[0xfb]==0x40 &&
                    ram[0xfc]==0 && ram[0xfd]==3 && ram[0xfe]==(uint8_t)(0xc7+4u*ordinal) && ram[0xff]==1);
                assert(theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                assert(theron_v1_syscard_cd_service_context(&bus,cpu.sp,0));
                assert(theron_v1_syscard_cd_service_context(&bus,(uint8_t)(cpu.sp-2u),2));
                /* Neither a forged return nor a changed call can claim BIOS ownership. */
                ram[0x1fdu]^=1;
                assert(!theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                ram[0x1fdu]^=1;
                cd[5u*8192u+((0xdf26u-delta)-0xc000u)]^=1;
                assert(!theron_v1_syscard_cd_service_context(&bus,cpu.sp,0));
                cd[5u*8192u+((0xdf26u-delta)-0xc000u)]^=1;
                bus.mpr[6]=0x6c;
                assert(!theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                bus.mpr[6]=0x6d;
                ram[0xf8]^=1;
                assert(!theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                ram[0xf8]^=1;
                return_call(&cpu,(uint16_t)(0xdf28u-delta),0);
                assert(theron_v1_native_save_manager_step(&bus,&cpu,&n)==THERON_SAVE_MANAGER_STEP);
                assert(n==4 && cpu.pc+delta==0xdf2a && cpu.sp==0xff && cpu.a==ordinal);
                /* The real continuation jumps to the freshly loaded
                 * sector at $4000, retaining the caller's stack. */
                assert(theron_v1_native_save_manager_step(&bus,&cpu,&n)==THERON_SAVE_MANAGER_STEP);
                assert(n==4 && cpu.pc==0x4000 && cpu.sp==0xff);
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
static void special(const char *page,const char *memory,uint8_t old,uint8_t selector,bool jp)
{
    load_page(page,jp); load(memory,ram,8192);
    ram[0x67c]=old; ram[jp?0xdfc:0xdfd]=selector;
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    unsigned delta=jp ? 0x1b2u : 0u;
    TheronV1ColdCpu c={.pc=(uint16_t)(0xde21u-delta),.sp=0xff};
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
            assert(pc+delta==0xdf26 && c.pc==0xe009 && c.sp==0xfc);
            assert(ram[0xf8]==4 && ram[0xfa]==0 && ram[0xfb]==0x40 &&
                ram[0xfc]==0 && ram[0xfd]==hi && ram[0xfe]==lo && ram[0xff]==1);
            assert(theron_v1_native_save_manager_cd_request(&bus,c.sp));
            /* Corrupt every descriptor byte independently, and the saved
             * source value, before accepting any BIOS side effects. */
            for(unsigned j=0xf8;j<=0xff;j++) {
                if(j==0xf9 || j==0xf7) continue; /* unused high command byte */
                ram[j]^=1;
                if(j!=0xf9 && j!=0xf7)
                    assert(!theron_v1_native_save_manager_cd_request(&bus,c.sp));
                ram[j]^=1;
            }
            ram[0x1ff]^=1;
            if(!selector) assert(!theron_v1_native_save_manager_cd_request(&bus,c.sp));
            ram[0x1ff]^=1;
            return_call(&c,(uint16_t)(0xdf28u-delta),0);
            assert(theron_v1_native_save_manager_step(&bus,&c,&n)==THERON_SAVE_MANAGER_STEP);
            assert(n==4 && c.pc+delta==0xdf2a && c.sp==0xff && c.a==value && ram[0x67c]==old);
            return;
        }
    }
    assert(!"instruction limit");
}
int main(void)
{
    const char *p=getenv("FIRESTAFF_THERON_SAVE_MANAGER_PAGE");
    const char *m=getenv("FIRESTAFF_THERON_AKUTUBA_MAIN_RAM");
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if (!p || !m || !jp) return 77;
    /* The original US RAM capture supplies controlled input values for
     * both regional code paths. JP addresses come from its own track. */
    for(unsigned region=0;region<2;region++) {
        const char *page=region ? jp : p;
        for(unsigned o=0;o<6;o++) for(unsigned slot=1;slot<=3;slot++)
            for(unsigned f=0;f<2;f++) run(page,m,o,slot,f!=0,region!=0);
        special(page,m,6,0,region!=0); special(page,m,0x7f,0,region!=0);
        for(unsigned v=0;v<256;v++) {
            if ((v&0x7fu)>=6u) special(page,m,(uint8_t)v,0,region!=0);
            special(page,m,(uint8_t)v,1,region!=0);
        }
    }
    reject(p,m);
    puts("DMS-SG.001 original serializer paths and boundaries passed"); return 0;
}
