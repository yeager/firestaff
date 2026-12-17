#include "theron_v1_native_scene_tile_helper.h"
#include "theron_v1_native_scene_tile_lookup.h"
#include "theron_v1_native_scene_clip_finish.h"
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
            r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL || r==THERON_NATIVE_TILE_HELPER_TYPE_CALL);
        if (r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL || r==THERON_NATIVE_TILE_HELPER_TYPE_CALL) {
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
    for (unsigned route=0;route<3;route++) for (unsigned empty=0;empty<2;empty++) {
        memset(ram,0,8192);
        ram[0x36]=empty ? 0xfeu : 0u; ram[0x37]=empty ? 0xffu : 0u;
        uint16_t off=route==0 ? 136u : route==1 ? 0x166u : 0x1c6u;
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.entry_pc+off),.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r!=THERON_NATIVE_TILE_HELPER_FAMILY_CALL && r!=THERON_NATIVE_TILE_HELPER_OPEN_CALL &&
            r!=THERON_NATIVE_TILE_HELPER_TYPE_CALL &&
            r!=THERON_NATIVE_TILE_HELPER_SCAN_RETURN && steps++<40) {
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID)
                fprintf(stderr,"scan invalid route=%u empty=%u pc=%04x\n",route,empty,cpu.pc);
            assert(r!=THERON_NATIVE_TILE_HELPER_INVALID && n);
            if (cpu.pc==s.entry_pc+0x1deu) break;
        }
        assert(steps<40);
        if (!empty) assert((r==THERON_NATIVE_TILE_HELPER_FAMILY_CALL ||
            r==THERON_NATIVE_TILE_HELPER_TYPE_CALL || r==THERON_NATIVE_TILE_HELPER_OPEN_CALL) && cpu.sp==0xec);
        else if (route==0) assert(r==THERON_NATIVE_TILE_HELPER_OPEN_CALL);
        else assert(cpu.pc==s.entry_pc+0x1deu || r==THERON_NATIVE_TILE_HELPER_SCAN_RETURN);
    }
    for (unsigned x=0;x<256;x++) for (unsigned empty=0;empty<2;empty++) {
        memset(ram,0,8192); memcpy(ram+0x1cd0,s.sprite_clear,sizeof s.sprite_clear);
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.sprite_clear_pc,.a=empty ? 0xffu : 1u,
            .x=(uint8_t)x,.y=0x5a,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<20)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        unsigned zp=jp ? 0xe7au : 0xe7bu;
        assert(ram[0xbb]==x && ram[0xba]==(empty ? 0xffu : 1u) &&
            ram[0xb9]==(uint8_t)(x+2u) && ram[zp+(uint8_t)(x+2u)]==0xff);
        if (empty) assert(r==THERON_NATIVE_TILE_HELPER_SPRITE_RETURN &&
            cpu.pc==0x9000 && cpu.sp==0xf0);
        else assert(r==THERON_NATIVE_TILE_HELPER_SPRITE_NESTED &&
            cpu.pc==(jp ? 0x5dd3u : 0x5dd5u) && cpu.sp==0xec);
    }
    for (unsigned lo=0;lo<256;lo++) for (unsigned carry=0;carry<2;carry++) {
        memset(ram,0,8192);
        unsigned zp=jp ? 0x934u : 0x935u;
        ram[zp]=0x81; ram[zp+1]=0x82; ram[zp+2]=0x12;
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.position_pc,.a=(uint8_t)lo,.x=0x5a,
            .y=carry ? 0xffu : 0,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<12)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        unsigned low=lo+0x81u, high=(carry ? 0xffu : 0u)+0x82u+(low>>8);
        assert(r==THERON_NATIVE_TILE_HELPER_POSITION_RETURN && cpu.pc==0x9000 &&
            cpu.sp==0xf0 && cpu.a==(uint8_t)high && ram[zp]==(uint8_t)low &&
            ram[zp+1]==(uint8_t)high && ram[zp+2]==(uint8_t)(0x12u-(high>>8)) &&
            ram[zp+3]==0x5a);
    }
    for (unsigned packed=0;packed<2;packed++) for (unsigned type=0;type<16;type++) {
        memset(ram,0,8192); ram[0]=0x68; ram[0x36]=0x23; ram[0x37]=(uint8_t)(type<<2);
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f; bus.mpr[3]=0x69;
        size_t base=jp ? 0x81800u : 0x82000u;
        assert(scene_media_copy_user(track,(size_t)len,md5,base,cd,262144));
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.split_pc+(packed ? 28u : 23u)),.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0; uint8_t low=0,high=0; bool sampled=false;
        while (steps++<3000) {
            if (cpu.pc==s.split_pc+6u) {
                uint16_t a=(uint16_t)((ram[0x3a]|((unsigned)ram[0x3b]<<8))+cpu.y);
                assert(theron_v1_scene_cold_bus_read(&bus,a,&low)); high=cpu.x; sampled=true;
            }
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
            if (r==THERON_NATIVE_TILE_HELPER_SPLIT_RETURN) break;
            assert(r==THERON_NATIVE_TILE_HELPER_STEP || r==THERON_NATIVE_TILE_HELPER_READER_CALL ||
                r==THERON_NATIVE_TILE_HELPER_READER_BUILDER || r==THERON_NATIVE_TILE_HELPER_TYPE_RETURN ||
                r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN || r==THERON_NATIVE_TILE_HELPER_READER_RETURN);
        }
        assert(sampled && r==THERON_NATIVE_TILE_HELPER_SPLIT_RETURN && cpu.pc==0x9000 && cpu.sp==0xf0);
        if (packed) assert(cpu.a==(uint8_t)((high<<1)|(low>>7)) && cpu.x==(high>>7));
        else assert(cpu.a==(low&0x7fu));
    }
    for (unsigned v=0;v<256;v++) {
        memset(ram,0,8192); ram[0x3a]=0; ram[0x3b]=0x22; ram[0x202]=(uint8_t)v;
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.bit_pc,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<8)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        assert(r==THERON_NATIVE_TILE_HELPER_BIT_RETURN && cpu.pc==0x9000 &&
            cpu.sp==0xf0 && cpu.y==2 && cpu.a==(v&1u));
    }
    for (unsigned inner=0;inner<2;inner++) for (unsigned type=0;type<16;type++) {
        memset(ram,0,8192); ram[0]=0x68; ram[0x36]=0x23; ram[0x37]=(uint8_t)(type<<2);
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f; bus.mpr[3]=0x69;
        size_t base=jp ? 0x81800u : 0x82000u;
        assert(scene_media_copy_user(track,(size_t)len,md5,base,cd,262144));
        TheronV1ColdCpu cpu={.pc=inner ? s.reader_inner_pc : s.reader_pc,.a=5,.x=0x39,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0; uint8_t expected=0; bool sampled=false;
        while (steps++<3000) {
            if (cpu.pc==s.reader_inner_pc+7u) {
                uint16_t a=(uint16_t)((ram[0x3a]|((unsigned)ram[0x3b]<<8))+cpu.y);
                assert(theron_v1_scene_cold_bus_read(&bus,a,&expected)); sampled=true;
            }
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
            if (r==THERON_NATIVE_TILE_HELPER_READER_RETURN && cpu.sp==0xf0) break;
            assert(r==THERON_NATIVE_TILE_HELPER_STEP || r==THERON_NATIVE_TILE_HELPER_TYPE_RETURN ||
                r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN || r==THERON_NATIVE_TILE_HELPER_READER_RETURN ||
                r==THERON_NATIVE_TILE_HELPER_READER_BUILDER);
        }
        assert(sampled && r==THERON_NATIVE_TILE_HELPER_READER_RETURN && cpu.pc==0x9000 &&
            cpu.sp==0xf0 && cpu.x==0x39 && cpu.y==5 &&
            cpu.a==(inner ? expected : expected>>4));
    }
    for (unsigned type=0;type<16;type++) {
        memset(ram,0,8192); ram[0]=0x68; ram[0x36]=0x23; ram[0x37]=(uint8_t)(type<<2);
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        unsigned bank=12u*8192u;
        unsigned table=jp ? 0x9e3u : 0x9b7u;
        size_t base=jp ? 0x81800u : 0x82000u;
        assert(scene_media_copy_user(track,(size_t)len,md5,base+bank,cd+bank,8192));
        uint8_t expected=cd[bank+table+0x30u+type];
        bus.mpr[3]=0x69;
        TheronV1ColdCpu cpu={.pc=s.builder_pc,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while ((r==THERON_NATIVE_TILE_HELPER_STEP || r==THERON_NATIVE_TILE_HELPER_TYPE_RETURN) &&
            steps++<2000) r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        if (r!=THERON_NATIVE_TILE_HELPER_BUILDER_RETURN)
            fprintf(stderr,"builder r=%d pc=%04x type=%u steps=%u\n",r,cpu.pc,type,steps);
        assert(r==THERON_NATIVE_TILE_HELPER_BUILDER_RETURN && cpu.pc==0x9000 && cpu.sp==0xf0);
        assert(ram[0x3c]==expected && bus.mpr[3]==(uint8_t)(0x68u+expected));
    }
    for (unsigned sentinel=0;sentinel<2;sentinel++) {
        memset(ram,0,8192);
        ram[0x36]=sentinel ? 0xfeu : 0x11u; ram[0x37]=sentinel ? 0xffu : 0;
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.pointer_pc,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<12)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        if (sentinel) {
            assert(r==THERON_NATIVE_TILE_HELPER_POINTER_RETURN && cpu.pc==0x9000 && cpu.sp==0xf0);
        } else {
            assert(r==THERON_NATIVE_TILE_HELPER_POINTER_MAP && cpu.pc==(jp ? 0x5142u : 0x5147u) && cpu.sp==0xec);
            /* Supply the mapper's live output and consume its real return frame. */
            ram[0x3a]=0; ram[0x3b]=0x22; ram[0x200]=0x5a; ram[0x201]=0xa5;
            uint8_t lo=ram[0x100u+(uint8_t)(cpu.sp+1u)];
            uint8_t hi=ram[0x100u+(uint8_t)(cpu.sp+2u)];
            cpu.sp+=2; cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
            r=THERON_NATIVE_TILE_HELPER_STEP; steps=0;
            while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<12)
                r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
            assert(r==THERON_NATIVE_TILE_HELPER_POINTER_RETURN && cpu.pc==0x9000 &&
                cpu.sp==0xf0 && ram[0x36]==0x5a && ram[0x37]==0xa5 && cpu.y==1);
        }
    }
    for (unsigned add=0;add<2;add++) for (unsigned a=0;a<256;a++)
        for (unsigned x=0;x<256;x+=17) {
        memset(ram,0,8192);
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.direction_pc+8u*add),
            .a=(uint8_t)a,.x=(uint8_t)x,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<8)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        assert(r==THERON_NATIVE_TILE_HELPER_DIRECTION_RETURN && cpu.pc==0x9000 &&
            cpu.sp==0xf0 && cpu.a==((add ? a+x : a-x)&3u) && ram[0xc4]==x);
    }
    for (unsigned value=0;value<256;value++) {
        memset(ram,0,8192);
        ram[0x37]=(uint8_t)value; ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.type_pc,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<8)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        assert(r==THERON_NATIVE_TILE_HELPER_TYPE_RETURN && cpu.pc==0x9000 &&
            cpu.sp==0xf0 && cpu.a==((value&0x3cu)>>2u));
    }
    TheronV1NativeSceneTileLookupSource lookup;
    assert(theron_v1_native_scene_tile_lookup_read(track,(size_t)len,md5,&lookup));
    for (unsigned mask=0;mask<8;mask++) {
        memset(ram,0,8192); ram[0]=0x68;
        ram[0x3f]=2; ram[0x43]=12;
        ram[0xb6]=mask&1u; ram[0xb7]=mask&2u; ram[0xb8]=mask&4u;
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f; bus.mpr[3]=0x69;
        TheronV1ColdCpu cpu={.pc=s.open_scan_pc,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<60) {
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
            if (r==THERON_NATIVE_TILE_HELPER_OPEN_MAPPER) {
                uint16_t ret=(uint16_t)((ram[0x100u+(uint8_t)(cpu.sp+1u)] |
                    ((unsigned)ram[0x100u+(uint8_t)(cpu.sp+2u)]<<8))+1u);
                unsigned k=0;
                while (cpu.pc!=ret && k++<20)
                    assert(theron_v1_native_scene_tile_lookup_step(&lookup,&bus,&cpu,&n)==THERON_NATIVE_TILE_LOOKUP_STEP);
                assert(cpu.pc==ret); r=THERON_NATIVE_TILE_HELPER_STEP;
            }
        }
        assert(steps<60);
        if (mask) assert(r==THERON_NATIVE_TILE_HELPER_OPEN_NESTED);
        else assert(r==THERON_NATIVE_TILE_HELPER_OPEN_RETURN && cpu.pc==0x9000 &&
            cpu.sp==0xf0 && ram[0x3f]==2 && ram[0x43]==12);
    }
    TheronV1NativeSceneClipFinishSource finish;
    assert(theron_v1_native_scene_clip_finish_read(track,(size_t)len,md5,&finish));
    for (unsigned facing=0;facing<4;facing++) for (unsigned x=0;x<256;x++) {
        memset(ram,0,8192); ram[0x3f]=(uint8_t)facing; ram[0x29]=2;
        cd[8192u+((jp ? 0x6935u : 0x6909u)&8191u)+2u]=0x5a;
        bus.mpr[3]=0x69;
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.open_scan_pc+56u),.x=(uint8_t)x,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<30) {
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
            if (r==THERON_NATIVE_TILE_HELPER_OPEN_MULTIPLY) {
                uint16_t ret=(uint16_t)((ram[0x100u|(uint8_t)(cpu.sp+1u)] |
                    ((unsigned)ram[0x100u|(uint8_t)(cpu.sp+2u)]<<8))+1u);
                unsigned k=0;
                while (cpu.pc!=ret && k++<200)
                    assert(theron_v1_native_scene_clip_finish_step(&finish,&bus,&cpu,&n)==THERON_NATIVE_CLIP_FINISH_STEP);
                assert(cpu.pc==ret); r=THERON_NATIVE_TILE_HELPER_STEP;
            }
        }
        assert(r==THERON_NATIVE_TILE_HELPER_OPEN_TAIL && cpu.pc==(jp ? 0x5764u : 0x5766u));
        assert(cpu.sp==0xee && ram[0x43]==(uint8_t)((facing+1u)*x));
        assert(cpu.a==0x5a && cpu.x==0x1e);
    }
    for (unsigned x=0;x<8;x++) for (unsigned y=0;y<8;y++) {
        memset(ram,0,8192); ram[0x42]=(uint8_t)x; ram[0x43]=(uint8_t)y;
        ram[0x29]=2; ram[0x2d]=0x31; ram[0x2e]=0x72;
        TheronV1ColdCpu cpu={.pc=s.kernel_pc,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0,tdd=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<200) {
            uint16_t pc=cpu.pc;
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID)
                fprintf(stderr,"kernel invalid x=%u y=%u pc=%04x\n",x,y,pc);
            if (n>20) ++tdd;
        }
        assert(r==THERON_NATIVE_TILE_HELPER_KERNEL_CALL &&
            cpu.pc==(jp ? 0x570du : 0x570fu) && cpu.sp==0xea && tdd==1);
    }
    memset(ram,0,8192);
    ram[0x36]=0x12; ram[0x37]=0x34; ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
    TheronV1ColdCpu clear={.pc=s.projection_pc,.sp=0xee};
    TheronV1NativeSceneTileHelperResult cr=THERON_NATIVE_TILE_HELPER_STEP;
    unsigned n=0,steps=0;
    while (cr==THERON_NATIVE_TILE_HELPER_STEP && steps++<8)
        cr=theron_v1_native_scene_tile_helper_step(&s,&bus,&clear,&n);
    assert(cr==THERON_NATIVE_TILE_HELPER_PROJECT_RETURN && clear.pc==0x9000 &&
        clear.sp==0xf0 && ram[0x4b]==0x12 && ram[0x4c]==0x34);
    for (unsigned a=0;a<32;a++) for (unsigned b=0;b<32;b++) {
        memset(ram,0,8192);
        unsigned first=(a*1879u+0x8000u)&65535u, second=(b*239u+0x7000u)&65535u;
        ram[0xb8]=(uint8_t)first; ram[0xb9]=(uint8_t)(first>>8);
        ram[0xb6]=(uint8_t)second; ram[0xb7]=(uint8_t)(second>>8);
        TheronV1ColdCpu cpu={.pc=(uint16_t)(s.projection_pc+8u),.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<1000)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        if (r==THERON_NATIVE_TILE_HELPER_INVALID)
            fprintf(stderr,"project invalid a=%u b=%u pc=%04x\n",a,b,cpu.pc);
        assert(r==THERON_NATIVE_TILE_HELPER_PROJECT_DIVIDE && cpu.sp==0xec);
        uint16_t p=(uint16_t)((uint16_t)(first*0x7ab9u)>>1u);
        uint16_t dividend=(uint16_t)((uint16_t)(p+(uint16_t)(second*11u)+8u)>>2u);
        assert(cpu.x==(uint8_t)dividend && cpu.y==(uint8_t)(dividend>>8));
    }
    const uint16_t dividends[]={0,1,29,30,31,255,256,1023,16383,32767};
    for (unsigned divisor=0;divisor<256;divisor++)
        for (unsigned j=0;j<sizeof dividends/sizeof dividends[0];j++) {
        memset(ram,0,8192); ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        uint16_t dividend=dividends[j];
        TheronV1ColdCpu cpu={.pc=s.divide_pc,.a=(uint8_t)divisor,
            .x=(uint8_t)dividend,.y=(uint8_t)(dividend>>8),.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<2000)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        if (r!=THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN)
            fprintf(stderr,"divide invalid d=%u v=%u pc=%04x r=%d\n",divisor,dividend,cpu.pc,r);
        assert(r==THERON_NATIVE_TILE_HELPER_DIVIDE_RETURN && cpu.pc==0x9000 && cpu.sp==0xf0);
        unsigned quotient=divisor ? dividend/divisor : 0u;
        assert((cpu.x|((unsigned)cpu.y<<8))==quotient);
        if (divisor) assert(ram[0x0b]==dividend%divisor);
    }
    for (unsigned v=0;v<256;v++) {
        memset(ram,0,8192); ram[0x37]=(uint8_t)v;
        ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.facing_pc,.sp=0xee};
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<8)
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&n);
        assert(r==THERON_NATIVE_TILE_HELPER_FACING_RETURN && cpu.pc==0x9000 &&
            cpu.sp==0xf0 && cpu.a==((v>>6)&3u));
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
