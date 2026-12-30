#include "theron_v1_native_save_restore_gate.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
static uint32_t fingerprint(FILE *f)
{
    uint8_t buf[4096]; size_t n; uint32_t h=2166136261u;
    while ((n=fread(buf,1,sizeof buf,f))!=0)
        for (size_t i=0;i<n;i++) h=(h^buf[i])*16777619u;
    assert(!ferror(f)); rewind(f); return h;
}
static void run(const char *track,bool jp)
{
    static const unsigned sectors[]={260,388,516,644,772,900,1028};
    FILE *f=fopen(track,"rb"); assert(f);
    assert(fingerprint(f)==(jp ? 0x17f3431bu : 0xbf17446fu));
    uint16_t base=jp ? 0x4245u : 0x4248u;
    uint16_t caller=jp ? 0xcbf2u : 0xcc05u;
    unsigned gate_index=base-0x4000u;
    unsigned caller_index=0x4000u+(caller&0x1fffu);
    for (unsigned dungeon=0;dungeon<7;dungeon++) {
        unsigned sector=sectors[dungeon]-(jp ? 1u : 0u);
        assert(!fseek(f,(long)sector*2352L+16L+gate_index,SEEK_SET));
        assert(fread(cd+gate_index,1,111,f)==111);
        assert(!fseek(f,(long)(sector+9u)*2352L+16L+(caller&0x7ffu),SEEK_SET));
        assert(fread(cd+caller_index,1,8,f)==8);
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6a,0};
        TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
        const uint8_t values[]={backup[32],backup[32+0x88],0x07,0x81};
        assert(values[0]==1 && values[1]==0);
        for (unsigned k=0;k<4;k++) {
            ram[0x67c]=values[k];
            TheronV1ColdCpu c={.pc=(uint16_t)(caller+5u),.sp=0xa7,.p=1};
            unsigned n=0,total=0;
            assert(theron_v1_native_save_restore_gate_begin(&bus,&c,jp,&n));
            assert(n==7 && c.pc==base && c.sp==0xa5);
            assert(ram[0x1a6]==(uint8_t)(caller+7u) &&
                   ram[0x1a7]==(uint8_t)((caller+7u)>>8));
            TheronV1RestoreGateResult result;
            do {
                result=theron_v1_native_save_restore_gate_step(&bus,&c,jp,&n);
                assert(result!=THERON_RESTORE_GATE_INVALID && n);
                total+=n;
            } while (result==THERON_RESTORE_GATE_STEP);
            if (k==0 || k==3) {
                assert(result==THERON_RESTORE_GATE_COPY && c.pc==base+12u);
                assert(c.a==1 && total==15 && !(c.p&1u));
                assert(!theron_v1_native_save_restore_gate_return(&bus,&c,jp,&n));
                /* Supply original BRAM bytes as controlled work-RAM input.
                 * The copy itself is qualified by the original code and frame. */
                memcpy(ram+0x67d,backup+32,6);
                c.y=(uint8_t)(k==0 ? 0x10 : 0xf0);
                assert(c.y==(uint8_t)(k==0 ? 0x10 : 0xf0));
                for(unsigned j=0;j<3;j++) {
                    bool done=false;
                    assert(theron_v1_native_save_restore_bounds(&bus,&c,jp,&n,&done));
                    assert(n==(j==0 ? 52u : j==1 ? 48u : 46u));
                    assert(done==(j==2));
                    unsigned shift=jp ? 1u : 0u;
                    unsigned off=16u*j;
                    assert(ram[0x978u-shift+off]==backup[32u+2u*j]);
                    assert(ram[0x980u-shift+off]==backup[32u+2u*j]);
                    assert(ram[0x97cu-shift+off]==backup[33u+2u*j]);
                    assert(ram[0x984u-shift+off]==backup[33u+2u*j]);
                    assert(c.x==2u*j+2u && c.y==16u*(j+1u) && c.a==c.y);
                    assert((c.p&0xc3u)==(j==2 ? 3u : 0x80u));
                    assert(c.pc==base+(j==2 ? 43u : 14u));
                }
                memcpy(ram+0x683,backup+40,7);
                for(unsigned j=0;j<7;j++) {
                    bool done=false;
                    assert(theron_v1_native_save_restore_bounds_second(&bus,&c,jp,&n,&done));
                    assert(n==(j==0 ? 35u : j==6 ? 29u : 31u));
                    assert(done==(j==6));
                    assert(ram[0x9f4u-(jp ? 1u : 0u)+4u*j]==backup[40u+j]);
                    assert(ram[0xa10u-(jp ? 1u : 0u)+4u*j]==backup[40u+j]);
                    assert(c.x==j+1u && c.y==4u*(j+1u) && c.a==backup[40u+j]);
                    assert(c.pc==base+(j==6 ? 63u : 45u));
                    assert((c.p&0x83u)==(j==6 ? 3u : 0x80u));
                }
                assert((c.p&0x83u)==3u);
                static const unsigned src[]={0x68a,0x69e,0x6b2,0x6c6,0x6da,0x6ee};
                static const unsigned dst[]={0xa2c,0xa7c,0xacc,0xb1c,0xb6c,0xbbc};
                for(unsigned g=0;g<6;g++)
                    memcpy(ram+src[g],backup+100u+20u*g,20);
                for(unsigned j=0;j<20;j++) {
                    bool done=false;
                    assert(theron_v1_native_save_restore_bounds_third(&bus,&c,jp,&n,&done));
                    assert(n==(j==0 ? 80u : j==19 ? 74u : 76u));
                    assert(done==(j==19));
                    for(unsigned g=0;g<6;g++)
                        assert(ram[dst[g]-(jp ? 1u : 0u)+4u*j]==backup[100u+20u*g+j]);
                    assert(c.x==j+1u && c.y==4u*(j+1u) &&
                           c.a==backup[100u+100u+j]);
                    assert(c.pc==base+(j==19 ? 110u : 65u));
                    assert((c.p&0x83u)==(j==19 ? 3u : 0x80u));
                }
                assert(theron_v1_native_save_restore_bounds_return(&bus,&c,jp,&n));
                assert(n==7 && c.pc==caller+8u && c.sp==0xa7);
            } else {
                assert(result==THERON_RESTORE_GATE_RETURN && c.pc==base+11u);
                assert(total==(k==1 ? 9u : 13u));
                assert(theron_v1_native_save_restore_gate_return(&bus,&c,jp,&n));
                assert(n==7 && c.pc==caller+8u && c.sp==0xa7);
            }
        }
        TheronV1ColdCpu c={.pc=(uint16_t)(caller+5u),.sp=0xa7},before=c;
        unsigned n=123;
        cd[caller_index]^=1u;
        assert(!theron_v1_native_save_restore_gate_begin(&bus,&c,jp,&n));
        assert(!n && !memcmp(&c,&before,sizeof c)); cd[caller_index]^=1u;
        cd[gate_index]^=1u;
        assert(!theron_v1_native_save_restore_gate_begin(&bus,&c,jp,&n));
        cd[gate_index]^=1u;
        for (unsigned i=0;i<3;i++) {
            unsigned page=(unsigned[]){1,2,6}[i]; uint8_t saved=bus.mpr[page];
            bus.mpr[page]^=1u;
            assert(!theron_v1_native_save_restore_gate_begin(&bus,&c,jp,&n));
            bus.mpr[page]=saved;
        }
        c.p=8;
        assert(!theron_v1_native_save_restore_gate_begin(&bus,&c,jp,&n));
        c.p=2; /* The caller branches around JSR when the preceding LDA is zero. */
        assert(!theron_v1_native_save_restore_gate_begin(&bus,&c,jp,&n));
        c=before;
        assert(theron_v1_native_save_restore_gate_begin(&bus,&c,jp,&n));
        ram[0x1a6]^=1u; before=c;
        assert(theron_v1_native_save_restore_gate_step(&bus,&c,jp,&n)==THERON_RESTORE_GATE_INVALID);
        ram[0x1a6]^=1u;
        bool done=true;
        c.pc=base+12u; before=c;
        cd[gate_index+25u]^=1u;
        assert(!theron_v1_native_save_restore_bounds(&bus,&c,jp,&n,&done));
        assert(!n && !done && !memcmp(&c,&before,sizeof c));
        cd[gate_index+25u]^=1u;
        c.pc=base+43u; before=c;
        cd[gate_index+48u]^=1u;
        assert(!theron_v1_native_save_restore_bounds_second(&bus,&c,jp,&n,&done));
        assert(!n && !done && !memcmp(&c,&before,sizeof c));
        cd[gate_index+48u]^=1u;
        c.pc=base+63u; before=c;
        cd[gate_index+80u]^=1u;
        assert(!theron_v1_native_save_restore_bounds_third(&bus,&c,jp,&n,&done));
        assert(!n && !done && !memcmp(&c,&before,sizeof c));
        cd[gate_index+80u]^=1u;
        ram[0x1a6]^=1u;
        assert(!theron_v1_native_save_restore_bounds_third(&bus,&c,jp,&n,&done));
        assert(!n && !done && !memcmp(&c,&before,sizeof c));
    }
    fclose(f);
}
int main(void)
{
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!us) us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *bram=getenv("FIRESTAFF_THERON_BRAM_RESTART_US");
    if (!us || !jp || !bram) return 77;
    FILE *f=fopen(bram,"rb"); assert(f);
    assert(fingerprint(f)==0xbc90dd08u);
    assert(fread(backup,1,sizeof backup,f)==sizeof backup && fgetc(f)==EOF);
    fclose(f); run(us,false); run(jp,true);
    puts("PASS: original JP/US restore JSR, gate and RTS, all seven copies");
    return 0;
}
