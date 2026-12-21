#include "theron_v1_startup_bram_list.h"
#include "theron_v1_native_boot_pointer.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t word)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)word && hi==(uint8_t)(word>>8);
}
bool theron_v1_startup_bram_list_owns(uint16_t pc)
{
    switch (pc) {
    case 0x4335: case 0x4336: case 0x4337: case 0x433a: case 0x433d:
    case 0x4343: case 0x4346: case 0x4347: case 0x4348: case 0x4349:
    case 0x434a: case 0x434c: case 0x434e: case 0x4350: case 0x4352:
    case 0x4354: case 0x4355: case 0x4358: case 0x4359: case 0x435c:
    case 0x435d: case 0x435f: case 0x4361: case 0x4363: case 0x4365:
    case 0x4366: case 0x4369: case 0x436b: case 0x436c: case 0x436d:
    case 0x436f: case 0x4371: case 0x4373: case 0x4375: case 0x4377:
        return true;
    default: return false;
    }
}
bool theron_v1_startup_bram_list_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    /* Original Track 02 bytes at $4335..$4377; the directory work address differs by region. */
    static const uint8_t code[]={0xda,0x5a,0x20,0x6c,0x43,0x20,0x5d,0x43,0x20,0x66,0x43,0x20,0x57,0xe0,0xee,0x79,0x51,0x7a,0xfa,0xc8,0xca,0xf0,0x04,0xc9,0x00,0xf0,0xe5,0xc9,0x00,0xf0,0x01,0x88,0x8c,0x7a,0x51,0x68,0x8d,0x79,0x51,0x60,0xa5,0x00,0x85,0xfa,0xa5,0x01,0x85,0xfb,0x60,0xad,0x79,0x51,0x85,0xf8,0x60,0x18,0xa5,0x00,0x69,0x0c,0x85,0x00,0x90,0x02,0xe6,0x01,0x60};
    static const uint8_t caller[]={0x20,0x17,0x43,0x20,0x78,0x43,0x20,0x6a,0x42};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
        b->mpr[7]!=0 || !theron_v1_startup_bram_list_owns(cpu->pc)) return false;
    uint8_t v,lo_addr,hi_addr;
    if (!rd(b,0x4344,&lo_addr) || !rd(b,0x4345,&hi_addr)) return false;
    bool jp=lo_addr==0xbe && hi_addr==0x4e;
    if (!jp && (lo_addr!=0x79 || hi_addr!=0x51)) return false;
    uint16_t index=jp ? 0x4ebe : 0x5179;
    for (unsigned i=0;i<sizeof code;i++)
        {
        uint16_t a=(uint16_t)(0x4335u+i);
        uint8_t expected=code[i];
        if (jp && (a==0x4344 || a==0x4356 || a==0x435a || a==0x4367)) expected=0xbe;
        if (jp && (a==0x4345 || a==0x4357 || a==0x435b || a==0x4368)) expected=0x4e;
        if (a==0x4356 || a==0x4357) expected=(uint8_t)((index+1u)>>(a==0x4356 ? 0 : 8));
        if (!rd(b,a,&v) || v!=expected) return false;
    }
    for (unsigned i=0;i<sizeof caller;i++)
        if (!rd(b,(uint16_t)(0x42c7u+i),&v) || v!=caller[i]) return false;
    uint16_t pc=cpu->pc;
    bool sub=pc>=0x435d;
    unsigned off=sub ? 5u : pc==0x4335 ? 1u : pc==0x4336 ? 2u :
        pc<=0x4346 ? 3u : pc==0x4347 ? 2u :
        pc<=0x4358 ? 1u : 0u;
    if (sub) {
        uint16_t ret=pc<=0x4365 ? 0x433c : pc<=0x436b ? 0x433f : 0x4339;
        if (!frame(b,cpu->sp,0,ret)) return false;
    }
    if (!frame(b,cpu->sp,off,0x42c9) ||
        !theron_v1_native_stage_root_frame(b,cpu->sp,off)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t lo,hi;
    switch (pc) {
    case 0x4335: if (!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 0x4336: if (!push(b,&c,c.y)) return false; ++c.pc; n=3; break;
    case 0x4337: case 0x433a: case 0x433d: {
        uint16_t ret=(uint16_t)(pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=pc==0x4337 ? 0x436c : pc==0x433a ? 0x435d : 0x4366;
        n=7; break;
    }
    case 0x4343:
        if (!rd(b,index,&v)) return false;
        ++v; nz(&c,v); if (!wr(b,index,v)) return false;
        c.pc+=3; n=7; break;
    case 0x4346: case 0x4347:
        if (!pop(b,&c,&v)) return false;
        if (pc==0x4346) c.y=v; else c.x=v;
        nz(&c,v); ++c.pc; n=4; break;
    case 0x4348: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4349: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x434a: case 0x434e: case 0x4352: {
        bool take=(c.p&2u)!=0;
        c.pc=take ? (pc==0x434a ? 0x4350 : pc==0x434e ? 0x4335 : 0x4355) :
            (uint16_t)(pc+2u); n=take ? 4 : 2; break;
    }
    case 0x434c: case 0x4350:
        c.p|=1u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4354: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4355:
        if (!wr(b,(uint16_t)(index+1u),c.y)) return false;
        c.pc+=3; n=5; break;
    case 0x4358: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x4359: if (!wr(b,index,c.a)) return false; c.pc+=3; n=5; break;
    case 0x435d: case 0x4361: case 0x4366: case 0x436d:
        if (!rd(b,pc==0x4361 ? 0x2001 : pc==0x4366 ? index : 0x2000,&c.a))
            return false;
        nz(&c,c.a); c.pc+=pc==0x4366 ? 3u : 2u; n=pc==0x4366 ? 5 : 4; break;
    case 0x435f: case 0x4363: case 0x4369: case 0x4371:
        if (!wr(b,pc==0x435f ? 0x20fa : pc==0x4363 ? 0x20fb :
            pc==0x4369 ? 0x20f8 : 0x2000,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4365: case 0x436b: case 0x4377: case 0x435c:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        v=(uint8_t)(lo|hi);
        (void)v;
        if ((uint16_t)(lo|((uint16_t)hi<<8))!=
            (pc==0x4365 ? 0x433c : pc==0x436b ? 0x433f :
             pc==0x4377 ? 0x4339 : 0x42c9)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    case 0x436c: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x436f: {
        unsigned sum=(unsigned)c.a+12u+(c.p&1u);
        uint8_t r=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            (((~(c.a^12u)&(c.a^r)&0x80u)!=0) ? 0x40u : 0u));
        c.a=r; nz(&c,r); c.pc+=2; n=2; break;
    }
    case 0x4373: {
        bool take=!(c.p&1u); c.pc=take ? 0x4377 : 0x4375;
        n=take ? 4 : 2; break;
    }
    case 0x4375:
        if (!rd(b,0x2001,&v)) return false;
        ++v; nz(&c,v); if (!wr(b,0x2001,v)) return false;
        c.pc+=2; n=6; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
