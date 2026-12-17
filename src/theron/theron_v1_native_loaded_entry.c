#include "theron_v1_native_loaded_entry.h"

static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
TheronV1LoadedEntryResult theron_v1_native_loaded_entry_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x78,0xa2,0xff,0x9a,0xad,0xf5,0xff,0x1a,
        0x53,0x08,0x1a,0x1a,0x1a,0x53,0x10,0x48,0x58,0x20,0x00,0x80};
    uint8_t v;
    if (!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || b->mpr[7]!=0 ||
        (cpu->p&0x28u)) return THERON_LOADED_ENTRY_INVALID;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4000u+i),&v) ||
            v!=code[i]) return THERON_LOADED_ENTRY_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0x4000: c.p|=4u; ++c.pc; n=2; break;
    case 0x4001: c.x=0xff; nz(&c,c.x); c.pc=0x4003; n=2; break;
    case 0x4003: c.sp=c.x; ++c.pc; n=2; break;
    case 0x4004:
        /* System Card 3 $FFF5, also used by the earlier bank setup. */
        c.a=0x80; nz(&c,c.a); c.pc=0x4007; n=5; break;
    case 0x4007: case 0x400a: case 0x400b: case 0x400c:
        ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4008: case 0x400d:
        if (c.a!=(c.pc==0x4008 ? 0x81u : 0x84u) ||
            !theron_v1_scene_cold_bus_set_mpr(b,c.pc==0x4008 ? 3u : 4u,c.a))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc+=2; n=5; break;
    case 0x400f: if (!push(b,&c,c.a)) return THERON_LOADED_ENTRY_INVALID;
        ++c.pc; n=3; break;
    case 0x4010: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0x4011:
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 ||
            !theron_v1_scene_cold_bus_read(b,0x8000,&v) || v!=0x20 ||
            !theron_v1_scene_cold_bus_read(b,0x8001,&v) || v!=0x4b ||
            !theron_v1_scene_cold_bus_read(b,0x8002,&v) || v!=0x80 ||
            !push(b,&c,0x40) || !push(b,&c,0x13)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x8000; *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_CALL;
    case 0x8000:
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 ||
            !theron_v1_scene_cold_bus_read(b,0x8000,&v) || v!=0x20 ||
            !theron_v1_scene_cold_bus_read(b,0x8001,&v) || v!=0x4b ||
            !theron_v1_scene_cold_bus_read(b,0x8002,&v) || v!=0x80 ||
            !push(b,&c,0x80) || !push(b,&c,0x02))
            return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x804b; n=7; break;
    case 0x804b: case 0x804c: case 0x804e:
    case 0x8050: case 0x8052: case 0x8053: {
        static const uint8_t setup[]={0x78,0x64,0xf5,0x77,0xf3,0x67,0xf3,0x58,0x60};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof setup;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x804bu+i),&v) ||
                v!=setup[i]) return THERON_LOADED_ENTRY_INVALID;
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x02 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
        switch (c.pc) {
        case 0x804b: c.p|=4u; ++c.pc; n=2; break;
        case 0x804c:
            if (!theron_v1_scene_cold_bus_write(b,0x20f5,0)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x804e; n=4; break;
        case 0x804e: case 0x8050:
            if (!theron_v1_scene_cold_bus_read(b,0x20f3,&v) ||
                !theron_v1_scene_cold_bus_write(b,0x20f3,
                    (uint8_t)(v & (c.pc==0x804e ? 0x7fu : 0xbfu))))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=7; break;
        case 0x8052: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
        default:
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x8003;
            n=7; break;
        }
        break;
    }
    case 0x8003: case 0x823f: case 0x8242: {
        static const uint8_t call[]={0x20,0x3f,0x82};
        static const uint8_t body[]={0x9c,0x01,0x08,0x60};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8003u+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof body;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x823fu+i),&v) ||
                v!=body[i]) return THERON_LOADED_ENTRY_INVALID;
        if (c.pc==0x8003) {
            if (!push(b,&c,0x80) || !push(b,&c,0x05)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x823f; n=7;
        } else {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                lo!=0x05 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
            if (c.pc==0x823f) {
                if (!theron_v1_scene_cold_bus_write(b,0x0801,0)) return THERON_LOADED_ENTRY_INVALID;
                c.pc=0x8242; n=5;
            } else {
                c.sp=(uint8_t)(c.sp+2u); c.pc=0x8006;
                *cpu=c; *cycles=7; return THERON_LOADED_ENTRY_RETURN;
            }
        }
        break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
