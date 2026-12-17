#include "theron_v1_native_scene_tile_helper.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTileHelperSource s;
    assert(theron_v1_native_scene_tile_helper_read(track,(size_t)len,md5,&s));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t vals[]={0,1,0x7f,0x80,0xff};
    for (unsigned k=0;k<sizeof vals;k++) {
        memset(ram,0,8192);
        for (unsigned i=0;i<6;i++) ram[0xbb-i]=(uint8_t)(0x51u+i);
        ram[0xd6]=vals[k]; ram[0x4d]=ram[0x4e]=ram[0x4f]=ram[0x50]=0xff;
        TheronV1ColdCpu cpu={.pc=s.entry_pc,.a=0x93,.x=0x12,.y=0x74,.sp=0xee,.p=0};
        unsigned cycles=0,steps=0,tdd=0;
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<100) {
            uint16_t pc=cpu.pc;
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID) fprintf(stderr,"invalid %04x sp %02x\n",pc,cpu.sp);
            assert(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles);
            if (cycles>20u) { assert(cycles==53u); ++tdd; }
        }
        assert(r==THERON_NATIVE_TILE_HELPER_CALL && cpu.pc==s.next_pc && cpu.sp==0xea);
        assert(cpu.a==0x93 && cpu.x==0x12 && cpu.y==0x74 && tdd==1);
        assert(!ram[0x4d] && !ram[0x4e] && !ram[0x4f] && !ram[0x50]);
        assert(ram[0xd6]==(uint8_t)(vals[k]+7u));
        unsigned dst=0x300u+(uint8_t)(vals[k]+7u-(vals[k]>=249u ? 1u : 2u));
        for (unsigned i=0;i<6;i++) assert(ram[dst-i]==(uint8_t)(0x51u+i));
        /* The reference owner returns to the helper's LDX/LDY/JSR.
         * Supply its live register result and consume that real frame. */
        uint8_t lo=ram[0x100u+(uint8_t)(cpu.sp+1u)];
        uint8_t hi=ram[0x100u+(uint8_t)(cpu.sp+2u)];
        cpu.sp+=2; cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
        ram[0x42]=0x23; ram[0x43]=0x34; ram[0x3f]=(uint8_t)(k&3u);
        r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<20)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_TILE_HELPER_GATE && cpu.pc==s.gate_pc &&
            cpu.sp==0xea && cpu.x==0x23 && cpu.y==0x34);
        lo=ram[0x100u+(uint8_t)(cpu.sp+1u)]; hi=ram[0x100u+(uint8_t)(cpu.sp+2u)];
        cpu.sp+=2; cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
        cpu.a=vals[k]; r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<30)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_TILE_HELPER_FAMILY && cpu.pc==s.entry_pc+44u);
        assert(cpu.sp==0xec && ram[0x48]==(vals[k]&0x1fu) &&
            ram[0x47]==(vals[k]&0xe0u) &&
            ram[0xb9]==((((unsigned)vals[k]>>3)^ram[0x3f])&1u));
    }
    for (unsigned facing=0;facing<4;facing++) for (unsigned tile=0;tile<256;tile++) {
        memset(ram,0,8192);
        ram[0x48]=(uint8_t)(tile&0x1fu); ram[0x47]=(uint8_t)(tile&0xe0u);
        ram[0xb9]=(uint8_t)(((tile>>3)^facing)&1u); ram[0x3f]=(uint8_t)facing;
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.entry_pc+44u),.a=ram[0x47],.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<40)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        if (ram[0x47]) assert(r==THERON_NATIVE_TILE_HELPER_DISPATCH && cpu.pc==s.family_pc);
        else {
            if (r!=THERON_NATIVE_TILE_HELPER_OPEN)
                fprintf(stderr,"family invalid tile=%02x face=%u pc=%04x r=%d\n",tile,facing,cpu.pc,r);
            assert(r==THERON_NATIVE_TILE_HELPER_OPEN && cpu.pc==s.entry_pc+136u);
            assert(ram[0xb6]==(ram[0x48] & (1u<<((4u-facing)&3u))));
            assert(ram[0xb7]==(ram[0x48] & (1u<<((5u-facing)&3u))));
            assert(ram[0xb8]==(ram[0x48] & (1u<<((6u-facing)&3u))));
            assert(!ram[0x7ab]);
        }
    }
    for (unsigned family=0;family<8;family++) for (unsigned low=0;low<32;low++)
        for (unsigned b9=0;b9<2;b9++) {
        memset(ram,0,8192);
        ram[0x47]=(uint8_t)(family<<5); ram[0x48]=(uint8_t)low;
        ram[0xb9]=(uint8_t)b9; ram[0x3f]=2;
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.entry_pc+44u),.a=ram[0x47],.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while ((r==THERON_NATIVE_TILE_HELPER_STEP || r==THERON_NATIVE_TILE_HELPER_FAMILY ||
                r==THERON_NATIVE_TILE_HELPER_DISPATCH) && steps++<100)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        if (r==THERON_NATIVE_TILE_HELPER_INVALID)
            fprintf(stderr,"dispatch invalid family=%u low=%u b9=%u pc=%04x\n",family,low,b9,cpu.pc);
        assert(r==THERON_NATIVE_TILE_HELPER_OPEN || r==THERON_NATIVE_TILE_HELPER_ROUTE ||
            r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL);
        if (r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL) {
            assert(cpu.sp<=0xec);
            continue;
        }
        unsigned offset=(unsigned)(cpu.pc-s.entry_pc);
        if (!family || (family==6 && !(low&4u))) assert(r==THERON_NATIVE_TILE_HELPER_OPEN);
        else if (family==2 || family==5) assert(offset==0x166u);
        else if (family==3 || (family==4 && !b9)) assert(offset==0x1c6u);
        else if (family==7) assert(offset==0x1deu);
        else assert(offset==0x166u);
    }
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live scene tile helper"); return 0;
}
