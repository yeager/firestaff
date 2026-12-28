#ifndef THERON_V1_SCENE_INIT_PLAY_ATTRIBUTE_H
#define THERON_V1_SCENE_INIT_PLAY_ATTRIBUTE_H
#include "theron_v1_scene_cold_host.h"

/* The initializer's selected attribute exit calls $539D while the
 * enclosing $C14A return remains on the stack. */
static inline bool scene_init_play_attribute_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x20,0x9d,0x53,0x85,0xa5,0xa5,0xba,0xc9,0xff,0xd0,0x04,0xa5,0xbb,
        0xc9,0xff,0xd0,0x2d,0x73,0xb4,0x20,0x40,0x20,0x02,0x00
    };
    static const uint8_t reader[]={0xa0,0x03,0xb1,0x3a,0x29,0x80,0x60};
    static const uint8_t next[]={
        0xa5,0xad,0xc9,0x04,0xd0,0x1a,0xa5,0xa5,0xf0,0x05,0xa9,0x11,
        0x20,0x02,0xc7,0xa5,0xae,0x20,0xe7,0x44,0x20,0x4e,0xc1,
        0xa5,0xaf,0x20,0x00,0xc0,0x85,0xa7,0x80,0x2c,0xc9,0x0e,
        0xd0,0x0f,0x20,0x4e,0xc1,0x20,0xc7,0xc0,0x73,0x36,0x20,
        0xba,0x20,0x02,0x00,0x80,0x19,0x20,0xa9,0x53,0xd0,0x14,
        0xa5,0xb6,0xc9,0xfe,0xf0,0x0e
    };
    static const uint8_t next_reader[]={0xa0,0x03,0xb1,0x3a,0x29,0x10,0x60};
    static const uint8_t direction_reader[]={0xa0,0x03,0xb1,0x3a,0x4a,0x4a,0x29,0x03,0x60};
    static const uint8_t facing[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
    static const uint8_t set_facing[]={
        0x29,0x03,0x4a,0x6a,0x6a,0x85,0xc4,0xa5,0x37,0x29,0x3f,0x05,0xc4,0x85,0x37,0x60
    };
    static const uint8_t frame[]={
        0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40
    };
    uint8_t v,lo,hi;
    if (!b || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[1]!=0xf8u ||
        b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu) return false;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xc29eu+i),&v) || v!=code[i])
            return false;
    for (unsigned i=0;i<sizeof reader;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x539du+i),&v) || v!=reader[i])
            return false;
    for (unsigned i=0;i<sizeof next;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xc2dcu+i),&v) || v!=next[i])
            return false;
    for (unsigned i=0;i<sizeof next_reader;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x53a9u+i),&v) || v!=next_reader[i])
            return false;
    for (unsigned i=0;i<sizeof direction_reader;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x53b0u+i),&v) || v!=direction_reader[i])
            return false;
    for (unsigned i=0;i<sizeof facing;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x5104u+i),&v) || v!=facing[i])
            return false;
    for (unsigned i=0;i<sizeof set_facing;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x511au+i),&v) || v!=set_facing[i])
            return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f3u+i),&v) || v!=frame[i])
            return false;
    bool reading=cpu->pc>=0x539du && cpu->pc<=0x53a3u;
    bool reading_next=cpu->pc>=0x53a9u && cpu->pc<=0x53afu;
    bool direction=cpu->pc>=0x53b0u && cpu->pc<=0x53b8u;
    bool face=cpu->pc>=0x5104u && cpu->pc<=0x510bu;
    bool set=cpu->pc>=0x511au && cpu->pc<=0x5129u;
    if (cpu->sp!=((reading || reading_next || direction || face || set)?0xf0u:0xf2u))
        return false;
    if (reading && (!theron_v1_scene_cold_bus_read(b,0x21f1u,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x21f2u,&hi) || lo!=0xa0u || hi!=0xc2u))
        return false;
    if (reading_next && (!theron_v1_scene_cold_bus_read(b,0x21f1u,&lo) ||
        !theron_v1_scene_cold_bus_read(b,0x21f2u,&hi) || lo!=0x11u || hi!=0xc3u))
        return false;
    if ((direction || face || set) &&
        (!theron_v1_scene_cold_bus_read(b,0x21f1u,&lo) ||
         !theron_v1_scene_cold_bus_read(b,0x21f2u,&hi) ||
         lo!=(direction?0x1cu:face?0x21u:0x27u) || hi!=0xc3u)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    switch(c.pc) {
    case 0xc29e:
        if (!theron_v1_scene_cold_bus_write(b,0x21f2u,0xc2u) ||
            !theron_v1_scene_cold_bus_write(b,0x21f1u,0xa0u)) return false;
        c.sp=0xf0; c.pc=0x539d; n=7; break;
    case 0x539d: c.y=3; c.pc+=2; n=2; goto nz_a_y;
    case 0x539f:
        if (!theron_v1_scene_cold_bus_read(b,0x203au,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x203bu,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a))
            return false;
        c.pc+=2; n=7; goto nz_a;
    case 0x53a1: c.a&=0x80u; c.pc+=2; n=2; goto nz_a;
    case 0x53a3: c.sp=0xf2; c.pc=0xc2a1; n=7; break;
    case 0xc2a1:
        if (!theron_v1_scene_cold_bus_write(b,0x20a5u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc2a3: case 0xc2a9:
        if (!theron_v1_scene_cold_bus_read(b,c.pc==0xc2a3u?0x20bau:0x20bbu,&c.a))
            return false;
        c.pc+=2; n=4; goto nz_a;
    case 0xc2a5: case 0xc2ab:
        v=(uint8_t)(c.a-0xffu);
        c.p=(uint8_t)((c.p&~0x83u)|(c.a==0xffu?3u:0u)|(v&0x80u));
        c.pc+=2; n=2; break;
    case 0xc2a7: case 0xc2ad:
        if (!(c.p&2u)) { c.pc=c.pc==0xc2a7u?0xc2adu:0xc2dcu; n=4; }
        else { c.pc+=2; n=2; } break;
    case 0xc2dc:
        if (!theron_v1_scene_cold_bus_read(b,0x20adu,&c.a)) return false;
        c.pc+=2; n=4; goto nz_a;
    case 0xc2de:
        v=(uint8_t)(c.a-4u);
        c.p=(uint8_t)((c.p&~0x83u)|(c.a>=4u?1u:0u)|(c.a==4u?2u:0u)|(v&0x80u));
        c.pc+=2; n=2; break;
    case 0xc2e0:
        c.pc=(c.p&2u)?0xc2e2u:0xc2fcu; n=(c.p&2u)?2u:4u; break;
    case 0xc2fc:
        v=(uint8_t)(c.a-0x0eu);
        c.p=(uint8_t)((c.p&~0x83u)|(c.a>=0x0eu?1u:0u)|(c.a==0x0eu?2u:0u)|(v&0x80u));
        c.pc+=2; n=2; break;
    case 0xc2fe:
        c.pc=(c.p&2u)?0xc300u:0xc30fu; n=(c.p&2u)?2u:4u; break;
    case 0xc30f:
        if (!theron_v1_scene_cold_bus_write(b,0x21f2u,0xc3u) ||
            !theron_v1_scene_cold_bus_write(b,0x21f1u,0x11u)) return false;
        c.sp=0xf0; c.pc=0x53a9; n=7; break;
    case 0x53a9: c.y=3; c.pc+=2; n=2; goto nz_a_y;
    case 0x53ab:
        if (!theron_v1_scene_cold_bus_read(b,0x203au,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x203bu,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a))
            return false;
        c.pc+=2; n=7; goto nz_a;
    case 0x53ad: c.a&=0x10u; c.pc+=2; n=2; goto nz_a;
    case 0x53af: c.sp=0xf2; c.pc=0xc312; n=7; break;
    case 0xc312:
        c.pc=(c.p&2u)?0xc314u:0xc328u; n=(c.p&2u)?2u:4u; break;
    case 0xc314:
        if (!theron_v1_scene_cold_bus_read(b,0x20b6u,&c.a)) return false;
        c.pc+=2; n=4; goto nz_a;
    case 0xc316:
        v=(uint8_t)(c.a-0xfeu);
        c.p=(uint8_t)((c.p&~0x83u)|(c.a>=0xfeu?1u:0u)|(c.a==0xfeu?2u:0u)|(v&0x80u));
        c.pc+=2; n=2; break;
    case 0xc318:
        c.pc=(c.p&2u)?0xc328u:0xc31au; n=(c.p&2u)?4u:2u; break;
    case 0xc31a: case 0xc31f: case 0xc325: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!theron_v1_scene_cold_bus_write(b,0x21f2u,(uint8_t)(ret>>8)) ||
            !theron_v1_scene_cold_bus_write(b,0x21f1u,(uint8_t)ret)) return false;
        c.sp=0xf0; c.pc=c.pc==0xc31au?0x53b0u:c.pc==0xc31fu?0x5104u:0x511au;
        n=7; break;
    }
    case 0x53b0: c.y=3; c.pc+=2; n=2; goto nz_a_y;
    case 0x53b2:
        if (!theron_v1_scene_cold_bus_read(b,0x203au,&lo) ||
            !theron_v1_scene_cold_bus_read(b,0x203bu,&hi) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a))
            return false;
        c.pc+=2; n=7; goto nz_a;
    case 0x53b4: case 0x53b5:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; ++c.pc; n=2; goto nz_a;
    case 0x53b6: c.a&=3; c.pc+=2; n=2; goto nz_a;
    case 0x53b8: c.sp=0xf2; c.pc=0xc31d; n=7; break;
    case 0xc31d:
        if (!theron_v1_scene_cold_bus_write(b,0x20c4,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x5104:
        if (!theron_v1_scene_cold_bus_read(b,0x2037,&c.a)) return false;
        c.pc+=2; n=4; goto nz_a;
    case 0x5106: case 0x5107: case 0x5108: {
        unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        ++c.pc; n=2; goto nz_a;
    }
    case 0x5109: c.a&=3; c.pc+=2; n=2; goto nz_a;
    case 0x510b: c.sp=0xf2; c.pc=0xc322; n=7; break;
    case 0xc322: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xc323:
        if (!theron_v1_scene_cold_bus_read(b,0x20c4,&v)) return false;
        { unsigned sum=c.a+v+(c.p&1u); uint8_t result=(uint8_t)sum;
          c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
            ((~(c.a^v)&(c.a^result)&0x80u)?0x40u:0u)); c.a=result; }
        c.pc+=2; n=4; goto nz_a;
    case 0x511a: c.a&=3; c.pc+=2; n=2; goto nz_a;
    case 0x511c: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; ++c.pc; n=2; goto nz_a;
    case 0x511d: case 0x511e: {
        unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a=(uint8_t)((c.a>>1)|(carry<<7));
        ++c.pc; n=2; goto nz_a;
    }
    case 0x511f:
        if (!theron_v1_scene_cold_bus_write(b,0x20c4,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x5121:
        if (!theron_v1_scene_cold_bus_read(b,0x2037,&c.a)) return false;
        c.pc+=2; n=4; goto nz_a;
    case 0x5123: c.a&=0x3f; c.pc+=2; n=2; goto nz_a;
    case 0x5125:
        if (!theron_v1_scene_cold_bus_read(b,0x20c4,&v)) return false;
        c.a|=v; c.pc+=2; n=4; goto nz_a;
    case 0x5127:
        if (!theron_v1_scene_cold_bus_write(b,0x2037,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x5129: c.sp=0xf2; c.pc=0xc328; n=7; break;
    default: return false;
    }
    goto done;
nz_a_y:
    v=c.y; goto set_nz;
nz_a:
    v=c.a;
set_nz:
    c.p=(uint8_t)((c.p&~0x82u)|(v&0x80u)|(v?0u:2u));
done:
    *cpu=c; *cycles=n; return true;
}

#endif
