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
                n=7;
            }
        }
        break;
    }
    case 0x8006: {
        static const uint8_t call[]={0x20,0x0e,0x82};
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8006u+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84 ||
            !push(b,&c,0x80) || !push(b,&c,0x08)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x820e; n=7; break;
    }
    case 0x820e: case 0x8210: case 0x8211: case 0x8213: case 0x8214:
    case 0x8215: case 0x8217: case 0x8219: case 0x821b: case 0x821d:
    case 0x821f: case 0x8221: case 0x8223: case 0x8225: case 0x8227:
    case 0x8228: case 0x822a: case 0x822c: case 0x822e: case 0x8230:
    case 0x8232: case 0x8234: case 0x8236: case 0x8238: case 0x823a:
    case 0x823c: case 0x823e: {
        static const uint8_t code[]={0xa0,0x64,0x82,0x74,0x00,0xe8,0x88,0xd0,
            0xfa,0xa9,0x80,0x85,0x00,0xa9,0x27,0x85,0x01,0xa9,0x80,
            0x85,0x02,0xa9,0x00,0x85,0x03,0x62,0x92,0x00,0xe6,0x00,
            0xd0,0x02,0xe6,0x01,0xa5,0x02,0xd0,0x02,0xc6,0x03,0xc6,
            0x02,0xa5,0x02,0x05,0x03,0xd0,0xe9,0x60};
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84) return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof code;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x820eu+i),&v) ||
                v!=code[i]) return THERON_LOADED_ENTRY_INVALID;
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
            lo!=0x08 || hi!=0x80) return THERON_LOADED_ENTRY_INVALID;
        switch (c.pc) {
        case 0x820e: c.y=0x64; nz(&c,c.y); c.pc=0x8210; n=2; break;
        case 0x8210: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
        case 0x8211:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|c.x),0))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x8213; n=4; break;
        case 0x8213: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0x8214: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x8215:
            c.pc=(c.p&2u) ? 0x8217 : 0x8211; n=(c.p&2u) ? 2 : 4; break;
        case 0x8217: case 0x821b: case 0x821f: case 0x8223:
            c.a=c.pc==0x8217 || c.pc==0x821f ? 0x80 : c.pc==0x821b ? 0x27 : 0;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x8219: case 0x821d: case 0x8221: case 0x8225:
            if (!theron_v1_scene_cold_bus_write(b,
                (uint16_t)(0x2000u+(c.pc-0x8219u)/4u),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc+=2; n=4; break;
        case 0x8227: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
        case 0x8228:
            if (!theron_v1_scene_cold_bus_read(b,0x2000,&lo) ||
                !theron_v1_scene_cold_bus_read(b,0x2001,&hi) ||
                (hi!=0x27 || lo<0x80) ||
                !theron_v1_scene_cold_bus_write(b,(uint16_t)(lo|((uint16_t)hi<<8)),c.a))
                return THERON_LOADED_ENTRY_INVALID;
            c.pc=0x822a; n=7; break;
        case 0x822a: case 0x822e: case 0x8234: case 0x8236: {
            uint16_t a=c.pc==0x822a ? 0x2000 : c.pc==0x822e ? 0x2001 :
                c.pc==0x8234 ? 0x2003 : 0x2002;
            if (!theron_v1_scene_cold_bus_read(b,a,&v)) return THERON_LOADED_ENTRY_INVALID;
            v=(uint8_t)(v+(c.pc<0x8234 ? 1u : 255u));
            if (!theron_v1_scene_cold_bus_write(b,a,v)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,v); c.pc+=2; n=6; break;
        }
        case 0x822c:
            c.pc=(c.p&2u) ? 0x822e : 0x8230; n=(c.p&2u) ? 2 : 4; break;
        case 0x8230: case 0x8238:
            if (!theron_v1_scene_cold_bus_read(b,0x2002,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x8232:
            c.pc=(c.p&2u) ? 0x8234 : 0x8236; n=(c.p&2u) ? 2 : 4; break;
        case 0x823a:
            if (!theron_v1_scene_cold_bus_read(b,0x2003,&v)) return THERON_LOADED_ENTRY_INVALID;
            c.a|=v; nz(&c,c.a); c.pc=0x823c; n=4; break;
        case 0x823c:
            c.pc=(c.p&2u) ? 0x823e : 0x8227; n=(c.p&2u) ? 2 : 4; break;
        default:
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x8009;
            n=7; break;
        }
        break;
    }
    case 0x8030: *cycles=0; return THERON_LOADED_ENTRY_RETURN;
    case 0x8009: {
        static const uint8_t call[]={0x20,0x2b,0x80};
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x8009u+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        if (!push(b,&c,0x80) || !push(b,&c,0x0b)) return THERON_LOADED_ENTRY_INVALID;
        c.pc=0x802b; n=7; break;
    }
    case 0x802b: case 0x802d: case 0xe06c: case 0xe272: case 0xe274:
    case 0xe275: case 0xe277: case 0xe27a: case 0xe27d: case 0xe27e:
    case 0xe281: case 0xe284: case 0xe286: case 0xe288: case 0xe28b:
    case 0xe28e: case 0xe291: {
        static const uint8_t call[]={0xa9,0x00,0x20,0x6c,0xe0};
        static const uint8_t body[]={0x29,0x8f,0xa8,0xa9,0x70,0x2d,0x42,
            0x22,0x8d,0x42,0x22,0x98,0x0d,0x42,0x22,0x8d,0x42,0x22,
            0xa9,0x09,0x85,0xf7,0x8d,0x00,0x00,0xad,0x42,0x22,0x8d,0x02,0x00,0x60};
        /* System Card 3 $E06C -> $E272 is translated without a ROM.
         * Verify the pinned bytes separately in the source verifier. */
        if (b->mpr[3]!=0x81 || b->mpr[4]!=0x84)
            return THERON_LOADED_ENTRY_INVALID;
        for (unsigned i=0;i<sizeof call;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x802bu+i),&v) ||
                v!=call[i]) return THERON_LOADED_ENTRY_INVALID;
        if (b->storage.system_rom) {
            uint8_t jumps[]={0x4c,0x72,0xe2};
            for (unsigned i=0;i<sizeof jumps;i++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xe06cu+i),&v) ||
                    v!=jumps[i]) return THERON_LOADED_ENTRY_INVALID;
            for (unsigned i=0;i<sizeof body;i++)
                if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xe272u+i),&v) ||
                    v!=body[i]) return THERON_LOADED_ENTRY_INVALID;
        }
        if (c.pc>=0xe06c) {
            uint8_t lo,hi;
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                lo!=(c.pc==0xe06c || c.pc>=0xe272 ? 0x2fu : 0x0bu) || hi!=0x80)
                return THERON_LOADED_ENTRY_INVALID;
        }
        switch (c.pc) {
        case 0x802b: c.a=0; nz(&c,c.a); c.pc=0x802d; n=2; break;
        case 0x802d:
            if (!push(b,&c,0x80) || !push(b,&c,0x2f)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe06c; n=7; break;
        case 0xe06c: c.pc=0xe272; n=4; break;
        case 0xe272: c.a&=0x8f; nz(&c,c.a); c.pc=0xe274; n=2; break;
        case 0xe274: c.y=c.a; nz(&c,c.y); c.pc=0xe275; n=2; break;
        case 0xe275: c.a=0x70; nz(&c,c.a); c.pc=0xe277; n=2; break;
        case 0xe277:
            if (!theron_v1_scene_cold_bus_read(b,0x2242,&v)) return THERON_LOADED_ENTRY_INVALID;
            c.a&=v; nz(&c,c.a); c.pc=0xe27a; n=5; break;
        case 0xe27a: case 0xe281:
            if (!theron_v1_scene_cold_bus_write(b,0x2242,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=c.pc==0xe27a ? 0xe27d : 0xe284; n=5; break;
        case 0xe27d: c.a=c.y; nz(&c,c.a); c.pc=0xe27e; n=2; break;
        case 0xe27e:
            if (!theron_v1_scene_cold_bus_read(b,0x2242,&v)) return THERON_LOADED_ENTRY_INVALID;
            c.a|=v; nz(&c,c.a); c.pc=0xe281; n=5; break;
        case 0xe284: c.a=9; nz(&c,c.a); c.pc=0xe286; n=2; break;
        case 0xe286:
            if (!theron_v1_scene_cold_bus_write(b,0x20f7,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe288; n=4; break;
        case 0xe288:
            if (!theron_v1_scene_cold_bus_write(b,0,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe28b; n=5; break;
        case 0xe28b:
            if (!theron_v1_scene_cold_bus_read(b,0x2242,&c.a)) return THERON_LOADED_ENTRY_INVALID;
            nz(&c,c.a); c.pc=0xe28e; n=5; break;
        case 0xe28e:
            if (!theron_v1_scene_cold_bus_write(b,2,c.a)) return THERON_LOADED_ENTRY_INVALID;
            c.pc=0xe291; n=5; break;
        default:
            c.sp=(uint8_t)(c.sp+2u); c.pc=0x8030;
            n=7; break;
        }
        break;
    }
    default: return THERON_LOADED_ENTRY_INVALID;
    }
    *cpu=c; *cycles=n; return THERON_LOADED_ENTRY_STEP;
}
