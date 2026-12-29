#include "theron_v1_native_scene_reference.h"
#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_scene_tile_lookup.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Optional private trace, first authenticated by
 * verify_theron_us_scene_dispatch_source.py. The two calls only write
 * stack RAM, so no uncaptured gameplay RAM is used as an input. */
static void us_observed_calls(const TheronV1NativeSceneReferenceSource *source,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram,const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    char line[1024];
    TheronV1ColdCpu observed[3]={{0}};
    unsigned found=0;
    while (fgets(line,sizeof line,f)) {
        unsigned window,step,pc,physical,op,o1,o2,a,x,y,p,sp;
        int n=sscanf(line,"theron_c852_instruction window=%u step=%u logical_pc=%x "
            "physical_pc=%x opcode=%x operand1=%x operand2=%x a=%x x=%x y=%x p=%x s=%x",
            &window,&step,&pc,&physical,&op,&o1,&o2,&a,&x,&y,&p,&sp);
        if (n!=12 || window!=0 || step<7 || step>9) continue;
        assert(step==7u+found);
        observed[found++]=(TheronV1ColdCpu){.pc=pc,.a=a,.x=x,.y=y,.p=p,.sp=sp};
        if (found==3) break;
    }
    fclose(f); assert(found==3);
    assert(observed[0].pc==0x5039 && observed[1].pc==0x5040 &&
        observed[2].pc==0x4fc7);
    const uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x79,0x70,0x6e,0};
    memcpy(bus->mpr,mpr,sizeof mpr);
    TheronV1ColdCpu cpu=observed[0];
    for (unsigned i=0;i<2;i++) {
        unsigned cycles=0;
        assert(theron_v1_native_scene_reference_step(source,bus,&cpu,&cycles)==
            THERON_NATIVE_REFERENCE_STEP);
        assert(cycles==(i?7u:8u));
        assert(cpu.pc==observed[i+1].pc && cpu.a==observed[i+1].a &&
            cpu.x==observed[i+1].x && cpu.y==observed[i+1].y &&
            cpu.p==observed[i+1].p && cpu.sp==observed[i+1].sp);
    }
    assert(ram[0x100u+(uint8_t)(cpu.sp+1u)]==0x42u &&
        ram[0x100u+(uint8_t)(cpu.sp+2u)]==0x50u &&
        ram[0x100u+(uint8_t)(cpu.sp+3u)]==0x3au &&
        ram[0x100u+(uint8_t)(cpu.sp+4u)]==0x50u);
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneReferenceSource s;
    TheronV1NativeSceneTileHelperSource tile;
    TheronV1NativeSceneTileLookupSource lookup;
    assert(theron_v1_native_scene_tile_lookup_read(track,(size_t)len,md5,&lookup));
    assert(theron_v1_native_scene_reference_read(track,(size_t)len,md5,&s));
    assert(theron_v1_native_scene_tile_helper_read(track,(size_t)len,md5,&tile));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    for (unsigned bank=0;bank<32;bank++)
        assert(scene_media_copy_user(track,(size_t)len,md5,
            (jp?0x81800u:0x82000u)+8192u*bank,cd+8192u*bank,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    if (!jp && getenv("FIRESTAFF_THERON_US_SCENE_DISPATCH_TRACE"))
        us_observed_calls(&s,&bus,ram,getenv("FIRESTAFF_THERON_US_SCENE_DISPATCH_TRACE"));
    const uint8_t vals[]={0,1,7,45,46,0x80,0xff};
    for (unsigned i=0;i<sizeof vals;i++) for (unsigned j=0;j<sizeof vals;j++) {
        /* Complete one live path per region; other valid coordinates
         * stop at lookup until their corresponding map state is supplied. */
        bool complete=!i && !j;
        memset(ram,0,8192); bus.mpr[3]=0x69; bus.mpr[4]=0x6a; ram[0]=0x68;
        ram[0x34]=0; ram[0x35]=0x60; ram[0x2a]=0; ram[0x2b]=0x60; ram[0x2c]=8; ram[0x2d]=45; ram[0x2e]=46; ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        /* One complete path uses the startup caller's real return frame. */
        bus.mpr[6]=complete?0x6a:0x69;
        if (complete) {
            const uint8_t frame[] = {jp?0x31:0x44,0xcc,jp?0x77:0x7d,0x45,
                jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
            memcpy(ram+0x1f5,frame,sizeof frame);
        }
        TheronV1ColdCpu cpu={.pc=s.entry_pc,.x=vals[i],.y=vals[j],
            .sp=complete?0xf4:0xee};
        TheronV1NativeSceneReferenceResult r=THERON_NATIVE_REFERENCE_STEP;
        unsigned n=0,steps=0,lookups=0,mappers=0; bool in_lookup=false;
        while (r==THERON_NATIVE_REFERENCE_STEP && steps++<20000) {
            uint16_t pc=cpu.pc;
            if (pc>=tile.trampoline_pc && pc<tile.trampoline_pc+sizeof tile.trampoline) {
                TheronV1NativeSceneTileHelperResult tr=theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n);
                assert(tr==THERON_NATIVE_TILE_HELPER_STEP && n);
            } else if (in_lookup) {
                TheronV1NativeSceneTileLookupResult lr=theron_v1_native_scene_tile_lookup_step(&lookup,&bus,&cpu,&n);
                assert(lr!=THERON_NATIVE_TILE_LOOKUP_INVALID && n);
                if (lr==THERON_NATIVE_TILE_LOOKUP_RETURN) { ++lookups; in_lookup=false; }
            } else {
                r=theron_v1_native_scene_reference_step(&s,&bus,&cpu,&n);
                if (r==THERON_NATIVE_REFERENCE_MAPPER) {
                    uint16_t ret=(uint16_t)((ram[0x100u+(uint8_t)(cpu.sp+1u)] |
                        ((unsigned)ram[0x100u+(uint8_t)(cpu.sp+2u)]<<8))+1u);
                    unsigned k=0;
                    while (cpu.pc!=ret && k++<20) {
                        TheronV1NativeSceneTileLookupResult mr=theron_v1_native_scene_tile_lookup_step(&lookup,&bus,&cpu,&n);
                        assert(mr==THERON_NATIVE_TILE_LOOKUP_STEP && n);
                    }
                    assert(cpu.pc==ret); ++mappers; r=THERON_NATIVE_REFERENCE_STEP;
                } else if (r==THERON_NATIVE_REFERENCE_LOOKUP || r==THERON_NATIVE_REFERENCE_TRAMPOLINE) {
                    if (r==THERON_NATIVE_REFERENCE_LOOKUP && !complete) break;
                    if (r==THERON_NATIVE_REFERENCE_LOOKUP) in_lookup=true;
                    r=THERON_NATIVE_REFERENCE_STEP;
                }
                if (r==THERON_NATIVE_REFERENCE_INVALID) fprintf(stderr,"bad full ref %04x x%02x y%02x\n",pc,vals[i],vals[j]);
                assert(r!=THERON_NATIVE_REFERENCE_INVALID && n);
            }
        }
        if (complete) {
            assert(r==THERON_NATIVE_REFERENCE_RETURN && cpu.pc==(jp?0xcc32:0xcc45) &&
                cpu.sp==0xf6);
            assert(lookups && (!jp || mappers));
        } else if (vals[i]>=45 || vals[j]>=46) {
            assert(r==THERON_NATIVE_REFERENCE_RETURN && cpu.pc==0x9000 &&
                cpu.sp==0xf0 && cpu.x==0xfe && cpu.y==0xff);
        } else {
            assert(r==THERON_NATIVE_REFERENCE_LOOKUP && cpu.pc==s.lookup_pc);
        }
    }
    /* The bank query preserves P and returns MPR3 minus $2000's
     * bank base in A, using the live JSR frame. */
    for (unsigned bank=0x68;bank<=0x87;bank++) {
        ram[0]=0x68; bus.mpr[3]=(uint8_t)bank;
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.bank_query_pc,.p=0x45,.sp=0xee,.x=3,.y=4};
        TheronV1NativeSceneReferenceResult r=THERON_NATIVE_REFERENCE_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_REFERENCE_STEP && cpu.pc!=0x9000 && steps++<10)
            r=theron_v1_native_scene_reference_step(&s,&bus,&cpu,&n);
        if (r!=THERON_NATIVE_REFERENCE_STEP || cpu.pc!=0x9000) fprintf(stderr,"bank %x r%d pc%04x sp%02x n%u\n",bank,r,cpu.pc,cpu.sp,steps);
        assert(r==THERON_NATIVE_REFERENCE_STEP && cpu.pc==0x9000 && cpu.sp==0xf0);
        assert(cpu.a==bank-0x68 && cpu.p==0x45 && cpu.x==3 && cpu.y==4);
        assert(bus.mpr[3]==bank);
    }
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live scene reference bounds and trampoline"); return 0;
}
