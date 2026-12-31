/* US $4FC7 nested square walk. The $457D inline return precedes
 * the $5042/$503A/$C2A8 caller frame. */
static uint16_t square_stack(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool square_word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{ return pair_eq(b,a,(uint8_t)v) &&
    pair_eq(b,(uint16_t)(0x2100u|(uint8_t)(a+1u)),(uint8_t)(v>>8)); }
static bool us_nested_square_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    static const uint8_t frame[]={0x7d,0x45,0x42,0x50,0x3a,0x50,0xa8,0xc2,0x7d,0x45,
        0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
    return match(b,square_stack(sp,1),frame,sizeof frame);
}
/* US selected-slot square lookup after the two $4FC7 predicates.
 * The caller frame is the $5039 BSR and $5040 JSR, not the JP layout. */
static bool us_nested_square_post(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t main_code[]={0xb0,0x10,0x44,0xef,0xb0,0x0c,0x84,0xb9,0x20,0xcc,0x50,0xc2,0xb1,0x14,0x29,0x10,0xd0,0x05,0xa2,0xff,0xa0,0xff,0x60,0xa9,0x0c,0x20,0xed,0x44,0x8a,0x0a,0xa8,0xb1,0x34,0x85,0xba,0xc8,0xb1,0x34,0x85,0xbb,0xc2,0x20,0xcc,0x50,0xa4,0x14,0x64,0x14,0xa5,0xb9,0xf0,0x25,0xb1,0x14,0x29,0x10,0xf0,0x06,0xe6,0xba,0xd0,0x02,0xe6,0xbb,0xc6,0xb9,0xc8,0xd0,0xeb,0xe6,0x15,0x10,0xe7,0xa5,0x15,0x38,0xe9,0x20,0x85,0x15,0x20,0x15,0x45,0x1a,0x20,0xed,0x44,0x80,0xd7,0xa6,0xba,0xa4,0xbb,0x60};
    static const uint8_t address_code[]={0xda,0x84,0x33,0x8a,0x0a,0xa8,0xa5,0x2c,0x20,0xed,0x44,0xb1,0x2a,0xaa,0xc8,0xb1,0x2a,0xa8,0x8a,0x18,0x65,0x33,0xaa,0x90,0x01,0xc8,0xa5,0x2c,0x42,0x20,0xac,0x4f,0x86,0x14,0x85,0x15,0x98,0x20,0xed,0x44,0xfa,0x60};
    static const uint8_t mapper_code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    static const uint8_t adjust_code[]={0x29,0xff,0x10,0x06,0xc8,0x38,0xe9,0x20,0x80,0xf6,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !match(b,0x4fcdu,main_code,sizeof main_code) ||
        !match(b,0x50ccu,address_code,sizeof address_code) ||
        !match(b,0x44edu,mapper_code,sizeof mapper_code) ||
        !match(b,0x4facu,adjust_code,sizeof adjust_code)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned depth=0, n=0;
    uint16_t ret=0, parent=0;
    uint8_t lo,hi,v;
    static const uint8_t bank_code[]={0x08,0x43,0x08,0x80,0x0d,0x08,0x43,0x10,
        0x80,0x08,0x08,0x43,0x20,0x80,0x03,0x08,0x43,0x40,0x38,0xe5,0x00,0x28,0x60};
    if (c.pc>=0x4515u && c.pc<=0x452bu) {
        if (!match(b,0x4515u,bank_code,sizeof bank_code)) return false;
        unsigned extra=(c.pc==0x4515u || c.pc==0x452bu)?0u:1u;
        if (!square_word(b,square_stack(c.sp,extra+1u),0x501fu)) return false;
        depth=extra+2u;
    } else if (c.pc>=0x50ccu && c.pc<=0x50f5u) {
        depth=(c.pc==0x50ccu || c.pc==0x50f5u)?2u:3u;
        ret=0xffffu;
    } else if (c.pc>=0x44edu && c.pc<=0x44f6u) {
        unsigned extra=(c.pc==0x44edu || c.pc==0x44f6u)?0u:(c.pc==0x44eeu || c.pc==0x44f5u)?1u:2u;
        if (!rd(b,square_stack(c.sp,extra+1u),&lo) ||
            !rd(b,square_stack(c.sp,extra+2u),&hi)) return false;
        ret=(uint16_t)(lo|((unsigned)hi<<8));
        if (ret!=0x4fe8u && ret!=0x5023u && ret!=0x50d6u && ret!=0x50f3u) return false;
        depth=extra+((ret==0x4fe8u || ret==0x5023u)?2u:5u);
        parent=ret; ret=0;
    } else if (c.pc>=0x4facu && c.pc<=0x4fb6u) {
        depth=5u; ret=0x50ebu; parent=0xffffu;
    } else if (c.pc<0x4fcdu || c.pc>0x502au) return false;
    uint8_t anchor=(uint8_t)(c.sp+depth);
    if (anchor!=0xdau || !us_nested_square_frame(b,anchor)) return false;
    if (ret==0xffffu || parent==0xffffu || parent==0x50d6u || parent==0x50f3u) {
        uint16_t a=(uint16_t)(anchor-2u);
        if (!square_word(b,square_stack(a,1),0x4fd7u) && !square_word(b,square_stack(a,1),0x4ff8u))
            return false;
    }
    if (ret==0x50ebu && !square_word(b,square_stack(c.sp,1),0x50ebu)) return false;
    if (parent) {
        unsigned off=(c.pc>=0x44edu && c.pc<=0x44f6u)?
            ((c.pc==0x44edu || c.pc==0x44f6u)?0u:(c.pc==0x44eeu || c.pc==0x44f5u)?1u:2u):0u;
        uint16_t expected=parent==0xffffu?0x50ebu:parent;
        if (!square_word(b,square_stack(c.sp,off+1u),expected)) return false;
    }
#define UREAD(a,d) do { if(!rd(b,(a),&(d))) return false; } while(0)
#define UWRITE(a,d) do { if(!wr(b,(a),(d))) return false; } while(0)
#define UCALL(dst) do { uint16_t r=(uint16_t)(c.pc+2u); \
    if(!push(b,&c,(uint8_t)(r>>8)) || !push(b,&c,(uint8_t)r)) return false; \
    c.pc=(dst); n=7; } while(0)
    switch(c.pc) {
    case 0x4fcd: case 0x4fd1: {
        bool take=!!(c.p&1u); c.pc=take?0x4fdfu:(uint16_t)(c.pc+2u); n=take?4u:2u; break; }
    case 0x4fcf: UCALL(0x4fc0u); break;
    case 0x4fd3: UWRITE(0x20b9,c.y); c.pc+=2; n=4; break;
    case 0x4fd5: UCALL(0x50ccu); break;
    case 0x4fd8: c.y=0; ++c.pc; n=2; break;
    case 0x4fd9: case 0x4fec: case 0x4ff1: case 0x5001:
        UREAD((c.pc==0x4fd9u || c.pc==0x5001u)?0x2014u:0x2034u,lo);
        UREAD((c.pc==0x4fd9u || c.pc==0x5001u)?0x2015u:0x2035u,hi);
        UREAD((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a);
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4fdb: case 0x5003: c.a&=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fdd: { bool take=!(c.p&2u); c.pc=take?0x4fe4u:0x4fdfu; n=take?4u:2u; break; }
    case 0x4fdf: c.x=0xff; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x4fe1: c.y=0xff; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x4fe3:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        { unsigned r=lo|((unsigned)hi<<8); if(r!=0x457du) return false;
          c.pc=(uint16_t)(r+1u); } n=7; break;
    case 0x4fe4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fe6: case 0x50d4: case 0x50f1: UCALL(0x44edu); break;
    case 0x4fe9: case 0x50cf: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4fea: case 0x50d0:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4feb: case 0x50d1: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4fee: case 0x4ff3: case 0x50ec: case 0x50ee:
        UWRITE(c.pc==0x4feeu?0x20bau:c.pc==0x4ff3u?0x20bbu:
               c.pc==0x50ecu?0x2014u:0x2015u,c.pc==0x50ecu?c.x:c.a);
        c.pc+=2; n=4; break;
    case 0x4ff0: case 0x50da: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4ff5: c.y=0; c.pc+=2; n=2; break;
    case 0x4ff6: UCALL(0x50ccu); break;
    case 0x4ff9: UREAD(0x2014,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x4ffb: UWRITE(0x2014,0); c.pc+=2; n=4; break;
    case 0x4ffd: UREAD(0x20b9,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4fff: { bool take=!!(c.p&2u); c.pc=take?0x5026u:0x5001u; n=take?4u:2u; break; }
    case 0x5005: { bool take=!!(c.p&2u); c.pc=take?0x500du:0x5007u; n=take?4u:2u; break; }
    case 0x5007: case 0x500b: case 0x5012: {
        uint16_t a=c.pc==0x5007u?0x20bau:c.pc==0x500bu?0x20bbu:0x2015u;
        UREAD(a,v); ++v; nz(&c,v); UWRITE(a,v); c.pc+=2; n=6; break; }
    case 0x5009: case 0x5010: case 0x5014: {
        bool take=c.pc==0x5014u?!(c.p&0x80u):c.pc==0x5009u || c.pc==0x5010u?!(c.p&2u):true;
        uint16_t dst=c.pc==0x5009u?0x500du:c.pc==0x5010u?0x4ffdu:
            c.pc==0x5014u?0x4ffdu:0x4ffdu;
        c.pc=take?dst:(uint16_t)(c.pc+2u); n=take?4u:2u; break; }
    case 0x500d: UREAD(0x20b9,v); --v; nz(&c,v); UWRITE(0x20b9,v); c.pc+=2; n=6; break;
    case 0x500f: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5016: UREAD(0x2015,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5018: c.p|=1u; ++c.pc; n=2; break;
    case 0x5019: adc(&c,0xdfu); c.pc+=2; n=2; break;
    case 0x501b: UWRITE(0x2015,c.a); c.pc+=2; n=4; break;
    case 0x501d: UCALL(0x4515u); break;
    case 0x5020: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5021: UCALL(0x44edu); break;
    case 0x5024: c.pc=0x4ffdu; n=4; break;
    case 0x5026: UREAD(0x20ba,c.x); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x5028: UREAD(0x20bb,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x502a:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        { unsigned r=lo|((unsigned)hi<<8); if(r!=0x457du) return false;
          c.pc=(uint16_t)(r+1u); } n=7; break;
    case 0x50cc: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 0x50cd: UWRITE(0x2033,c.y); c.pc+=2; n=4; break;
    case 0x50d2: case 0x50e6: UREAD(0x202c,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x50d7: case 0x50db:
        UREAD(0x202a,lo); UREAD(0x202b,hi);
        UREAD((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a);
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x50d9: case 0x50e2: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x50dd: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50de: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50df: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x50e0: UREAD(0x2033,v); adc(&c,v); c.pc+=2; n=4; break;
    case 0x50e3: { bool take=!!(c.p&1u); c.pc=take?0x50e5u:0x50e6u; n=take?4u:2u; break; }
    case 0x50e5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50e8: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
    case 0x50e9: UCALL(0x4facu); break;
    case 0x50f0: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50f4: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 0x50f5:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        { unsigned r=lo|((unsigned)hi<<8); if(r!=0x4fd7u && r!=0x4ff8u) return false;
          c.pc=(uint16_t)(r+1u); } n=7; break;
    case 0x4fac: c.a&=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fae: { bool take=!(c.p&0x80u); c.pc=take?0x4fb6u:0x4fb0u; n=take?4u:2u; break; }
    case 0x4fb0: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4fb1: c.p|=1u; ++c.pc; n=2; break;
    case 0x4fb2: adc(&c,0xdfu); c.pc+=2; n=2; break;
    case 0x4fb4: c.pc=0x4facu; n=4; break;
    case 0x4fb6:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xebu || hi!=0x50u) return false;
        c.pc=0x50ecu; n=7; break;
    case 0x44ed: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 0x44ee: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44f0: UREAD(0x2000,v); adc(&c,v); c.pc+=2; n=4; break;
    case 0x44f2: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false; c.pc+=2; n=5; break;
    case 0x44f4: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44f5: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u;
        ++c.pc; n=4; break;
    case 0x4515: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
        ++c.pc; n=3; break;
    case 0x4516: c.a=b->mpr[3]; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4518: c.pc=0x4527u; n=4; break;
    case 0x4527: c.p|=1u; ++c.pc; n=2; break;
    case 0x4528: UREAD(0x2000,v); adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
    case 0x452a: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u;
        ++c.pc; n=4; break;
    case 0x452b:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x1fu || hi!=0x50u) return false;
        c.pc=0x5020u; n=7; break;
    case 0x44f6:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        { unsigned r=lo|((unsigned)hi<<8); if(r!=0x4fe8u && r!=0x5023u && r!=0x50d6u && r!=0x50f3u) return false;
          c.pc=(uint16_t)(r+1u); } n=7; break;
    default: return false;
    }
#undef UREAD
#undef UWRITE
#undef UCALL
    if (!n) return false;
    *cpu=c; *cycles=n; return true;
}
