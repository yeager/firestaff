#include "theron_v1_native_joy_call.h"
#include <string.h>
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static const uint8_t startup_syscard_code[]={
    0xa9,0x01,0x8d,0x00,0x10,0xa9,0x03,0x8d,0x00,0x10,0xc2,0xa9,0x01,0x8d,0x00,0x10,0x48,0x68,0xea,0xea,0xb9,0x28,0x22,0x99,0x32,0x22,0xad,0x00,0x10,0x0a,0x0a,0x0a,0x0a,0x99,0x28,0x22,0x9c,0x00,0x10,0x48,0x68,0xea,0xea,0xad,0x00,0x10,0x29,0x0f,0x19,0x28,0x22,0x49,0xff,0x99,0x28,0x22,0x59,0x32,0x22,0x39,0x28,0x22,0x99,0x2d,0x22,0xc8,0xc0,0x05,0x90,0xc5,0xc2,0xad,0x27,0x22,0x39,0x04,0xe5,0xf0,0x15,0xb9,0x2d,0x22,0xc9,0x04,0xd0,0x0e,0xb9,0x28,0x22,0xc9,0x0c,0xd0,0x07,0xa9,0x80,0x85,0xe7,0x6c,0x84,0x22,0xc8,0xc0,0x05,0x90,0xde,0x60
};
static unsigned startup_syscard_length(uint8_t op)
{
    switch (op) {
    case 0xa9: case 0x29: case 0x49: case 0xc0: case 0xc9: case 0x85:
    case 0x90: case 0xf0: case 0xd0: return 2;
    case 0x8d: case 0xb9: case 0x99: case 0xad: case 0x9c: case 0x19:
    case 0x59: case 0x39: case 0x6c: return 3;
    case 0xc2: case 0x48: case 0x68: case 0xea: case 0x0a: case 0xc8:
    case 0x60: return 1;
    default: return 0;
    }
}

bool theron_v1_native_joy_call_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t pad_masks[]={1,2,4,8,16};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x20u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0) return false;
    if (b->storage.system_rom &&
        (memcmp(b->storage.system_rom+0x504,pad_masks,sizeof pad_masks) ||
         b->storage.system_rom[0x63]!=0x4c || b->storage.system_rom[0x64]!=0x9a ||
         b->storage.system_rom[0x65]!=0xe4 ||
         memcmp(b->storage.system_rom+0x49a,startup_syscard_code,sizeof startup_syscard_code)))
        return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n;
    if (c.pc==0xe063) {
        uint8_t x,y;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&x) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&y) ||
             !((x==0x64 && y==0x48) || (x==0xd1 && y==0x40) || (x==0x43 && y==0x6e) ||
               (x==0xbc && y==0x6d) ||
               (y==0x75 && (x==0x69 || x==0x67 || x==0x78 || x==0x76 ||
                             x==0x87 || x==0x85)) ||
               (x==0x37 && y==0x5d) || (x==0xb5 && y==0x5c) ||
               (x==0x18 && y==0x5d) || (x==0x96 && y==0x5c) ||
               (x==0x49 && y==0x50) || (x==0x42 && y==0x50) ||
               (x==0x58 && y==0x75) || (x==0x56 && y==0x75))) return false;
        c.pc=0xe49a; n=4;
    } else {
        if (c.pc<0xe49a || c.pc>0xe503) return false;
        unsigned i=0;
        while (i<sizeof startup_syscard_code && 0xe49au+i<c.pc) {
            unsigned len=startup_syscard_length(startup_syscard_code[i]);
            if (!len) return false;
            i+=len;
        }
        if (i>=sizeof startup_syscard_code || 0xe49au+i!=c.pc) return false;
        uint8_t op=startup_syscard_code[i];
        if (op==0x6c) return false;
        unsigned len=startup_syscard_length(op);
        uint16_t addr=len==3 ? (uint16_t)(startup_syscard_code[i+1u]|
            ((uint16_t)startup_syscard_code[i+2u]<<8)) : 0;
        uint8_t imm=len==2 ? startup_syscard_code[i+1u] : 0;
        uint16_t next=(uint16_t)(c.pc+len);
        switch (op) {
        case 0xa9: c.a=imm; nz(&c,c.a); n=2; break;
        case 0xc2: c.y=0; n=2; break; /* CLY preserves flags */
        case 0x8d: case 0x99: case 0x9c:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(addr+(op==0x99 ? c.y : 0u)),
                    op==0x9c ? 0 : c.a)) return false;
            n=5; break;
        case 0xad: case 0xb9: case 0x19: case 0x59: case 0x39:
            if (addr==0xe504 && op==0x39) {
                if (c.y>=sizeof pad_masks) return false;
                v=pad_masks[c.y];
            } else if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(addr+(op==0xad ? 0u : c.y)),&v))
                return false;
            c.a=op==0xad || op==0xb9 ? v : op==0x19 ? (uint8_t)(c.a|v) :
                op==0x59 ? (uint8_t)(c.a^v) : (uint8_t)(c.a&v);
            nz(&c,c.a); n=5; break;
        case 0x29: case 0x49:
            c.a=op==0x29 ? (uint8_t)(c.a&imm) : (uint8_t)(c.a^imm);
            nz(&c,c.a); n=2; break;
        case 0x85:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|imm),c.a))
                return false;
            n=4; break;
        case 0x0a:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)(c.a<<1);
            nz(&c,c.a); n=2; break;
        case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
        case 0xc0: case 0xc9: {
            uint8_t x=op==0xc0 ? c.y : c.a;
            c.p=(uint8_t)((c.p&~1u)|(x>=imm ? 1u : 0u));
            nz(&c,(uint8_t)(x-imm)); n=2; break;
        }
        case 0x90: case 0xf0: case 0xd0: {
            bool take=op==0x90 ? !(c.p&1u) : op==0xf0 ? (c.p&2u)!=0 : !(c.p&2u);
            if (take) next=(uint16_t)(next+(int8_t)imm);
            n=take ? 4 : 2; break;
        }
        case 0x48:
            if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),c.a))
                return false;
            --c.sp; n=3; break;
        case 0x68:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&c.a))
                return false;
            ++c.sp; nz(&c,c.a); n=4; break;
        case 0xea: n=2; break;
        case 0x60:
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
                !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi) ||
                ((uint16_t)(lo|((uint16_t)hi<<8))!=0x4864 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x40d1 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x6e43 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x6dbc &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7569 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7567 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7578 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7576 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7587 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7585 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x5d37 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x5cb5 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x5d18 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x5c96 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x5049 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x5042 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7558 &&
                 (uint16_t)(lo|((uint16_t)hi<<8))!=0x7556))
                return false;
            c.sp=(uint8_t)(c.sp+2u); next=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
        default: return false;
        }
        c.pc=next;
    }
    *cpu=c; *cycles=n; return true;
}
