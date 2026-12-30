#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_native_save_restore_gate.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
static uint32_t fingerprint(FILE *f)
{
    uint8_t buf[4096]; size_t n; uint32_t h=2166136261u;
    while((n=fread(buf,1,sizeof buf,f))!=0)
        for(size_t i=0;i<n;i++) h=(h^buf[i])*16777619u;
    assert(!ferror(f)); rewind(f); return h;
}

/* Compare the instruction-timed owner with the independently bounded copy
 * owners on the same original code and BRAM-derived work RAM. */
static void differential(TheronV1SceneColdMappedBus *live,bool jp,uint16_t call)
{
    static uint8_t other_ram[8192];
    memcpy(other_ram,ram,sizeof ram);
    TheronV1SceneColdBusStorage storage=live->storage;
    storage.main_ram=other_ram;
    TheronV1SceneColdMappedBus bounded;
    assert(theron_v1_scene_cold_bus_bind(&bounded,&storage,live->mpr,false));
    TheronV1ColdCpu a={.pc=call,.sp=0xf6,.p=0,.a=1,.x=0x65,.y=0x93},b=a;
    unsigned n=0,live_cycles=0,bounded_cycles=0;
    assert(theron_v1_native_startup_bounds_live_step(live,&a,jp,&n));
    live_cycles+=n;
    assert(theron_v1_native_save_restore_gate_begin(&bounded,&b,jp,&n));
    bounded_cycles+=n;
    TheronV1RestoreGateResult r;
    do {
        r=theron_v1_native_save_restore_gate_step(&bounded,&b,jp,&n);
        assert(r!=THERON_RESTORE_GATE_INVALID); bounded_cycles+=n;
    } while(r==THERON_RESTORE_GATE_STEP);
    assert(r==THERON_RESTORE_GATE_COPY);
    for(unsigned phase=0;phase<4;phase++) {
        unsigned steps=0;
        while(a.pc!=b.pc) {
            assert(++steps<2000);
            assert(theron_v1_native_startup_bounds_live_step(live,&a,jp,&n));
            live_cycles+=n;
        }
        assert(live_cycles==bounded_cycles);
        assert(a.pc==b.pc && a.sp==b.sp && a.a==b.a && a.x==b.x &&
               a.y==b.y && a.p==b.p);
        assert(!memcmp(ram,other_ram,sizeof ram));
        if(phase==3) break;
        bool done=false;
        do {
            bool ok=phase==0 ?
                theron_v1_native_save_restore_bounds(&bounded,&b,jp,&n,&done) :
                phase==1 ?
                theron_v1_native_save_restore_bounds_second(&bounded,&b,jp,&n,&done) :
                theron_v1_native_save_restore_bounds_third(&bounded,&b,jp,&n,&done);
            assert(ok); bounded_cycles+=n;
        } while(!done);
        if(phase==2) {
            /* Compare the completed third loop before executing RTS. */
            unsigned steps=0;
            while(a.pc!=b.pc) {
                assert(++steps<2000);
                assert(theron_v1_native_startup_bounds_live_step(live,&a,jp,&n));
                live_cycles+=n;
            }
            assert(live_cycles==bounded_cycles && a.pc==b.pc && a.sp==b.sp &&
                   a.a==b.a && a.x==b.x && a.y==b.y && a.p==b.p);
            assert(!memcmp(ram,other_ram,sizeof ram));
            assert(theron_v1_native_startup_bounds_live_step(live,&a,jp,&n));
            live_cycles+=n;
            assert(theron_v1_native_save_restore_bounds_return(&bounded,&b,jp,&n));
            bounded_cycles+=n;
        }
    }
}

static void run(const char *path,bool jp)
{
    static const unsigned sectors[]={260,388,516,644,772,900,1028};
    FILE *f=fopen(path,"rb"); assert(f);
    assert(fingerprint(f)==(jp?0x17f3431bu:0xbf17446fu));
    uint16_t base=jp?0x4245u:0x4248u,call=jp?0xcbf7u:0xcc0au;
    unsigned gi=base-0x4000u,ci=0x4000u+((call-5u)&0x1fffu);
    uint8_t canonical[91];
    for(unsigned d=0;d<7;d++) {
        unsigned sector=sectors[d]-(jp?1u:0u);
        assert(!fseek(f,(long)sector*2352L+16L+gi,SEEK_SET));
        assert(fread(cd+gi,1,111,f)==111);
        assert(!fseek(f,(long)(sector+9u)*2352L+16L+((call-5u)&0x7ffu),SEEK_SET));
        assert(fread(cd+ci,1,35,f)==35);
        /* Original bank-$68 entry and wrapper for this dungeon. */
        assert(!fseek(f,(long)sector*2352L+16L+0x200L,SEEK_SET));
        assert(fread(cd+0x200,1,0x500,f)==0x500);
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
        TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        memcpy(ram+0x1f7,(const uint8_t[]){jp?0x77:0x7d,0x45,jp?(d==6u?0x24:0x21):0x27,0x46,0x69,
                               jp?0x04:0x07,0x42,0x3f,0x40},9);
        /* Authenticate the entire original loaded target, including the
         * paired trampoline operands used by the seventh JP dungeon. */
        uint16_t target=jp?0xcbbau:0xcbcdu;
        unsigned ti=0x4000u+(target&0x1fffu);
        assert(!fseek(f,(long)(sector+9u)*2352L+16L+(target&0x7ffu),SEEK_SET));
        assert(fread(cd+ti,1,91,f)==91);
        if(!d) memcpy(canonical,cd+ti,sizeof canonical);
        uint8_t bound_code[91];
        memcpy(bound_code,canonical,sizeof bound_code);
        TheronV1ColdCpu target_cpu={.pc=target,.sp=0xf6};
        assert(theron_v1_native_startup_target_code_bind(&bus,&target_cpu,jp,
                                                         bound_code,sizeof bound_code));
        assert(!memcmp(bound_code,cd+ti,sizeof bound_code));
        memcpy(bound_code,canonical,sizeof bound_code);
        cd[ti+87u]^=0xffu;
        assert(!theron_v1_native_startup_target_code_bind(&bus,&target_cpu,jp,
                                                          bound_code,sizeof bound_code));
        assert(!memcmp(bound_code,canonical,sizeof bound_code));
        cd[ti+87u]^=0xffu;
        if(jp && d==6u) {
            uint8_t saved=cd[ti+87u];
            assert(saved==0xe0u);
            cd[ti+87u]=0xddu;
            assert(!theron_v1_native_startup_target_code_bind(&bus,&target_cpu,jp,
                                                              bound_code,sizeof bound_code));
            cd[ti+87u]=saved;
            /* Both directions of a mixed saved-return/wrapper pair fail. */
            ram[0x1f9]=0x21u;
            assert(!theron_v1_native_startup_target_code_bind(&bus,&target_cpu,jp,
                                                              bound_code,sizeof bound_code));
            ram[0x1f9]=0x24u;
            cd[0x201]=0xddu;
            assert(!theron_v1_native_startup_target_code_bind(&bus,&target_cpu,jp,
                                                              bound_code,sizeof bound_code));
            cd[0x201]=0xe0u;
            cd[ti+80u]=0xddu;
            assert(!theron_v1_native_startup_target_code_bind(&bus,&target_cpu,jp,
                                                              bound_code,sizeof bound_code));
            cd[ti+80u]=0xe0u;
        }
        ram[0x1f9]^=1u;
        assert(!theron_v1_native_startup_target_code_bind(&bus,&target_cpu,jp,
                                                          bound_code,sizeof bound_code));
        ram[0x1f9]^=1u;
        memset(ram+0x67c,0,0x90);
        ram[0x67c]=1; ram[0xba]=0xff; ram[0xda]=0;
        const char *bram=getenv("FIRESTAFF_THERON_BRAM_RESTART_US");
        if(bram) {
            FILE *bf=fopen(bram,"rb"); assert(bf);
            assert(fingerprint(bf)==0xbc90dd08u);
            assert(fread(backup,1,sizeof backup,bf)==sizeof backup && fgetc(bf)==EOF);
            fclose(bf);
            memcpy(ram+0x67d,backup+32,6);
            memcpy(ram+0x683,backup+40,7);
            static const unsigned src[]={0x68a,0x69e,0x6b2,0x6c6,0x6da,0x6ee};
            for(unsigned g=0;g<6;g++) memcpy(ram+src[g],backup+100u+20u*g,20);
            differential(&bus,jp,call);
        }
        /* The frame bytes are the loaded target's documented caller frames. */
        const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?(d==6u?0x24:0x21):0x27,0x46,0x69,
                               jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1f7,outer,sizeof outer);
        memset(ram+0x67c,0,0x90);
        ram[0x67c]=1; ram[0xba]=0xff; ram[0xda]=0;
        TheronV1ColdCpu c={.pc=call,.sp=0xf6,.p=0};
        unsigned n=0,steps=0;
        assert(theron_v1_native_startup_bounds_live_owns(&bus,&c,jp));
        assert(theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n));
        assert(n==7 && c.pc==base && c.sp==0xf4);
        while(theron_v1_native_startup_bounds_live_owns(&bus,&c,jp)) {
            assert(++steps<1000);
            assert(theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n));
            assert(n>=2 && n<=7);
        }
        assert(c.pc==call+18u && c.sp==0xf6);
        assert(c.x==0 && c.a==1 && (c.p&0x83u)==3u);
        assert(ram[0xda]==1 && ram[jp?0xdf9:0xdfa]==0);
        /* The other BNE path bypasses CLX and the first far call. */
        c=(TheronV1ColdCpu){.pc=(uint16_t)(call+3u),.sp=0xf6,.x=0x5a};
        ram[0xba]=0x7f; ram[0xda]=1; steps=0;
        while(theron_v1_native_startup_bounds_live_owns(&bus,&c,jp)) {
            assert(++steps<10);
            assert(theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n));
        }
        assert(c.pc==call+25u && c.sp==0xf6 && c.x==0x5a);
        assert(c.a==2 && (c.p&0x83u)==1u && ram[0xda]==2);
        assert(ram[jp?0xdf9:0xdfa]==0x80);
        ram[0xba]=0xff; ram[0xda]=0;
        c=(TheronV1ColdCpu){.pc=call,.sp=0xf6,.p=2};
        assert(!theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n) && !n);
        c.p=0;
        cd[gi+50u]^=1u;
        assert(!theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n) && !n);
        cd[gi+50u]^=1u;
        c.pc=(uint16_t)(call+3u);
        cd[ci+8u+4u]^=1u;
        assert(!theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n) && !n);
        cd[ci+8u+4u]^=1u;
        /* Both trampoline operands must belong to the same source variant. */
        cd[ci+8u+23u]^=0xffu;
        assert(!theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n) && !n);
        cd[ci+8u+23u]^=0xffu;
        c.pc=call;
        ram[0x1f9]^=1u;
        assert(!theron_v1_native_startup_bounds_live_owns(&bus,&c,jp));
        ram[0x1f9]^=1u;
        if(jp && d==6u) {
            ram[0x1f9]=0x21u;
            assert(!theron_v1_native_startup_bounds_live_owns(&bus,&c,jp));
            ram[0x1f9]=0x24u;
            assert(theron_v1_native_startup_bounds_live_step(&bus,&c,jp,&n));
            ram[0x1f9]=0x21u;
            assert(!theron_v1_native_startup_bounds_live_owns(&bus,&c,jp));
            ram[0x1f9]=0x24u;
        }
    }
    fclose(f);
}
int main(void)
{
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if(!us) us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if(!us || !jp || !getenv("FIRESTAFF_THERON_BRAM_RESTART_US")) return 77;
    run(us,false); run(jp,true);
    puts("PASS: live loaded-target caller and bounds, original JP/US media");
    return 0;
}
