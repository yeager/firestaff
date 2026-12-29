/* US selected-slot address builder after the square's inline restore. */
static bool us_slot_square_builder(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x44,0x05,0x86,0x36,0x84,0x37,0x60,0x20,0xc7,0x4f,0xe0,0xff,0xd0,0x09,0xc0,0xff,0xd0,0x05,0xa2,0xfe,0xa0,0xff,0x60,0x8a,0x0a,0xaa,0x98,0x2a,0xa8,0x8a,0x18,0x69,0x31,0x85,0x3a,0x98,0x69,0x70,0x85,0x3b,0xa9,0x0c,0x20,0xed,0x44,0xc2,0xb1,0x3a,0xaa,0xc8,0xb1,0x3a,0xa8,0x60};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !bytes(b,0x5039u,code,sizeof code) || !bytes(b,0x44edu,mapper,sizeof mapper))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned depth=0, n; uint8_t lo,hi,v,bank;
    if (c.pc>=0x44edu && c.pc<=0x44f6u) {
        unsigned extra=(c.pc==0x44edu || c.pc==0x44f6u)?0u:
            (c.pc==0x44eeu || c.pc==0x44f5u)?1u:2u;
        if (!word(b,pose_stack(c.sp,extra+1u),0x5065u)) return false;
        depth=extra+2u;
    } else if (c.pc<0x503bu || c.pc>0x506eu || (c.pc>0x503fu && c.pc<0x5043u)) return false;
    bool stores=c.pc>=0x503bu && c.pc<=0x503fu;
    uint8_t anchor=(uint8_t)(c.sp+depth-(stores?2u:0u));
    if (anchor!=(far->entry_sp==0xeeu?0xe5u:0xdeu) ||
        !word(b,pose_stack(anchor,1),0x503au) ||
        !(word(b,pose_stack(anchor,3),0xc2a8u) ||
          (word(b,pose_stack(anchor,3),0xc331u) &&
           bytes(b,0xc32fu,(const uint8_t[]){0x20,0x39,0x50},3))) ||
        !word(b,pose_stack(anchor,5),0x457du) ||
        !word(b,pose_stack(anchor,7),0x4627u) ||
        !rd(b,pose_stack(anchor,9),&bank) || bank!=0x6eu ||
        !word(b,pose_stack(anchor,10),0x5d50u) ||
        !word(b,pose_stack(anchor,12),far->entry_sp==0xeeu?0xc5e2u:0xc578u))
        return false;
#define BR(a,d) do { if(!rd(b,(a),&(d))) return false; } while(0)
#define BW(a,d) do { if(!wr(b,(a),(d))) return false; } while(0)
    switch(c.pc) {
    case 0x503b: case 0x503d:
        BW(c.pc==0x503bu?0x2036u:0x2037u,c.pc==0x503bu?c.x:c.y);
        c.pc+=2; n=4; break;
    case 0x503f:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        { uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
          if(raw!=0xc2a8u && raw!=0xc331u) return false;
          c.pc=(uint16_t)(raw+1u); } n=7; break;
    case 0x5043: cmp(&c,c.x,0xffu); c.pc+=2; n=2; break;
    case 0x5047: cmp(&c,c.y,0xffu); c.pc+=2; n=2; break;
    case 0x5045: case 0x5049: {
        bool take=!(c.p&2u); c.pc=take?0x5050u:(uint16_t)(c.pc+2u); n=take?4u:2u; break; }
    case 0x504b: c.x=0xfe; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x504d: c.y=0xff; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x504f: case 0x506e:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=0x3au||hi!=0x50u) return false;
        c.pc=0x503bu; n=7; break;
    case 0x5050: case 0x5056: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5051: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5052: case 0x5069: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x5053: case 0x505c: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5054: { unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x5055: case 0x506d: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5057: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5058: adc(&c,0x31u); c.pc+=2; n=2; break;
    case 0x505d: adc(&c,0x70u); c.pc+=2; n=2; break;
    case 0x505a: case 0x505f: BW(c.pc==0x505au?0x203au:0x203bu,c.a);
        c.pc+=2; n=4; break;
    case 0x5061: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5063: if(!push(b,&c,0x50u)||!push(b,&c,0x65u)) return false;
        c.pc=0x44edu; n=7; break;
    case 0x5066: c.y=0; ++c.pc; n=2; break;
    case 0x5067: case 0x506b:
        BR(0x203a,lo); BR(0x203b,hi); BR((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a);
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x506a: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x44ed: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 0x44ee: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44f0: BR(0x2000,v); adc(&c,v); c.pc+=2; n=4; break;
    case 0x44f2: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44f4: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44f5: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u;
        ++c.pc; n=4; break;
    case 0x44f6: if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=0x65u||hi!=0x50u) return false;
        c.pc=0x5066u; n=7; break;
    default: return false;
    }
#undef BR
#undef BW
    *cpu=c; *cycles=n; return true;
}
