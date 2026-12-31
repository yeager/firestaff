/* US $C2A9 selected-slot continuation, retaining the nested scene frame. */
static void us_nested_tail_cmp(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v));
}
static bool us_nested_tail_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
    static const uint8_t frame[]={0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0x78,0xc5,
        0x4d,0xc1,0x7d,0x45,0x27,0x46,0x6d,0x8b,0x5d};
    return match(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),frame,sizeof frame);
}
static bool us_nested_pose_tail(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0xa5,0x54,0xc9,0xff,0xd0,0x42,0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,
        0xf0,0x58,0x20,0x11,0x51,0x85,0xb3,0xc9,0x04,0xd0,0x04,0x87,0xb8,0x80,0x22,0xc9,
        0x02,0xd0,0x13,0xa5,0xbb,0xc9,0xff,0xd0,0x18,0xa5,0xad,0xf0,0x14,0xa5,0xac,0xd0,
        0x10,0x20,0xdd,0xc4,0x80,0x0b,0xc9,0x05,0x90,0x07,0xc9,0x0e,0xb0,0x03,0x20,0xcd,
        0xc4,0x20,0x7e,0x51,0x80,0xc0,0x80,0x22,0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x16,0x20,0x09,0x51,0xc5,0x54,0xd0,0x0a,0x20,0x11,0x51,0xc9,0x05,
        0x90,0x03,0x20,0xcd,0xc4,0x20,0x7e,0x51,0x80,0xde};
    static const uint8_t face[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
    static const uint8_t dir[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
       b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    TheronV1ColdCpu c=*cpu;
    bool helper=c.pc>=0x5109u && c.pc<=0x5117u;
    if(!us_nested_tail_frame(b,(uint8_t)(c.sp+(helper?2u:0u))) ||
       !match(b,0xc2a9u,code,sizeof code) || !match(b,0x5109u,face,sizeof face) ||
       !match(b,0x5111u,dir,sizeof dir) ||
       (helper && !pair_stack(b,c.sp,1,0xc2bdu) &&
        !pair_stack(b,c.sp,1,0xc2ffu) && !pair_stack(b,c.sp,1,0xc306u))) return false;
    unsigned n; uint8_t lo,hi;
    switch(c.pc) {
    case 0xc2a9: case 0xc2af: case 0xc2b5: case 0xc2f1: case 0xc2f7:
    case 0x5109: case 0x5111:
        if(!rd(b,c.pc==0xc2a9u?0x2054u:(c.pc==0xc2afu || c.pc==0xc2f1u)?0x2036u:0x2037u,&c.a))
            return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc2ab: case 0xc2b1: case 0xc2b7: case 0xc2f3: case 0xc2f9:
        us_nested_tail_cmp(&c,c.pc==0xc2abu || c.pc==0xc2b7u || c.pc==0xc2f9u?0xffu:0xfeu);
        c.pc+=2; n=2; break;
    case 0xc2ad: case 0xc2b3: case 0xc2b9: case 0xc2f5: case 0xc2fb: case 0xc302: {
        bool z=(c.p&2u)!=0, take;
        uint16_t dest;
        switch(c.pc) {
        case 0xc2ad: take=!z; dest=0xc2f1; break;
        case 0xc2b3: take=!z; dest=0xc2b9; break;
        case 0xc2b9: take=z; dest=0xc313; break;
        case 0xc2f5: take=!z; dest=0xc2fb; break;
        case 0xc2fb: take=z; dest=0xc313; break;
        default: take=!z; dest=0xc30e; break;
        }
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
    }
    case 0xc2bb: case 0xc2fd: case 0xc304: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xc2fdu?0x5109u:0x5111u; n=7; break; }
    case 0xc2be:
        if(!wr(b,0x20b3u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc2c0: case 0xc2c8: case 0xc2ce: case 0xc2df: case 0xc2e3: case 0xc307:
        us_nested_tail_cmp(&c,c.pc==0xc2c0u?4u:c.pc==0xc307u?5u:
            c.pc==0xc2c8u?2u:c.pc==0xc2ceu?0xffu:c.pc==0xc2dfu?5u:0x0eu);
        c.pc+=2; n=2; break;
    case 0xc2c2: case 0xc2ca: case 0xc2d0: case 0xc2d4: case 0xc2d8:
    case 0xc2e1: case 0xc2e5: case 0xc309: {
        bool z=(c.p&2u)!=0, carry=(c.p&1u)!=0, take;
        uint16_t dest;
        switch(c.pc) {
        case 0xc2c2: take=!z; dest=0xc2c8; break;
        case 0xc2ca: take=!z; dest=0xc2df; break;
        case 0xc2d0: take=!z; dest=0xc2ea; break;
        case 0xc2d4: take=z; dest=0xc2ea; break;
        case 0xc2d8: take=!z; dest=0xc2ea; break;
        case 0xc2e1: take=!carry; dest=0xc2ea; break;
        case 0xc2e5: take=carry; dest=0xc2ea; break;
        default: take=carry; dest=0xc30e; break;
        }
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
    }
    case 0xc2c4: {
        uint8_t v;
        if(!rd(b,0x20b8u,&v)||!wr(b,0x20b8u,(uint8_t)(v|1u))) return false;
        c.pc+=2; n=7; break; }
    case 0xc2c6: c.pc=0xc2eau; n=4; break;
    case 0xc2cc: case 0xc2d2: case 0xc2d6:
        if(!rd(b,c.pc==0xc2ccu?0x20bbu:c.pc==0xc2d2u?0x20adu:0x20acu,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc2ea: case 0xc30e: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x517eu; n=7; break; }
    case 0xc2ed: c.pc=0xc2afu; n=4; break;
    case 0xc311: c.pc=0xc2f1u; n=4; break;
    case 0xc300:
        if(!rd(b,0x2054u,&lo)) return false;
        us_nested_tail_cmp(&c,lo); c.pc+=2; n=4; break;
    case 0x510b: case 0x510c: case 0x510d: {
        unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x510e: case 0x5113: c.a&=c.pc==0x510eu?3u:0x3cu;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5115: case 0x5116:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5110: case 0x5117:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
static bool us_nested_pose_pointer(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x0c,0x44,0xbb,0xc2,0xb1,0x3a,0x85,0x36,0xc8,
        0xb1,0x3a,0x85,0x37,0x60};
    if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
       b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
       !us_nested_tail_frame(b,(uint8_t)(cpu->sp+2u)) ||
       (!pair_stack(b,cpu->sp,1,0xc2ecu) && !pair_stack(b,cpu->sp,1,0xc310u)) ||
       !match(b,0x517eu,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
    switch(c.pc) {
    case 0x517e: case 0x5184:
        if(!rd(b,c.pc==0x517eu?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5180: case 0x5186: us_nested_tail_cmp(&c,c.pc==0x5180u?0xfeu:0xffu);
        c.pc+=2; n=2; break;
    case 0x5182: case 0x5188: {
        bool take=c.pc==0x5182u?!(c.p&2u):!!(c.p&2u);
        c.pc=take?(c.pc==0x5182u?0x5188u:0x5196u):(uint16_t)(c.pc+2u);
        n=take?4:2; break; }
    case 0x518a:
        if(!push(b,&c,0x51u)||!push(b,&c,0x8bu)) return false;
        c.pc=0x5147u; n=8; break;
    case 0x518c: c.y=0; ++c.pc; n=2; break;
    case 0x518d: case 0x5192:
        if(!rd(b,0x203au,&lo)||!rd(b,0x203bu,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x518f: case 0x5194:
        if(!wr(b,c.pc==0x518fu?0x2036u:0x2037u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x5191: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5196:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        { unsigned raw=lo|((unsigned)hi<<8);
          if(raw!=0xc2ecu && raw!=0xc310u && raw!=0xc4bcu) return false;
          c.pc=(uint16_t)(raw+1u); } n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
/* $5147 is called by the US $517E pointer reader. */
static bool us_nested_pose_builder(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
       b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
       !match(b,0x5147u,(const uint8_t[]){0x20,0x11,0x51,0xaa,0xa9,0x0c,0x20,0xed,0x44,
          0xda,0xbd,0xb7,0x69,0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,
          0x29,0x03,0x85,0x15,0x20,0xbb,0x59},30) ||
       !match(b,0x5165u,(const uint8_t[]){0xfa,0xbd,0xc7,0x69,0x18,0x65,0x1a,0x85,0x3a,
          0xbd,0xd7,0x69,0x65,0x1b,0x85,0x3b,0xbd,0xe7,0x69,0x85,0x3c,0x20,0xed,0x44,0x60},25) ||
       !match(b,0x5111u,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7) ||
       !match(b,0x44edu,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60},10))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned o=(uint16_t)(c.pc-0x5147u),l=(uint16_t)(c.pc-0x5111u),
             m=(uint16_t)(c.pc-0x44edu),depth,n;
    bool builder=o==0u || o==3u || o==4u || o==6u || o==9u || o==10u ||
        o==13u || o==15u || o==17u || o==19u || o==21u || o==23u || o==25u ||
        o==27u || o==30u || o==31u || o==34u || o==35u || o==37u ||
        o==39u || o==42u || o==44u || o==46u || o==49u || o==51u || o==54u;
    bool leaf=l==0u || l==2u || l==4u || l==5u || l==6u;
    bool map=m==0u || m==1u || m==2u || m==3u || m==5u || m==7u || m==8u || m==9u;
    if(builder) depth=o>=10u && o<=30u?1u:0u;
    else if(leaf) depth=2u;
    else if(map) depth=m==0u || m==9u?2u:m==1u || m==8u?3u:4u;
    else return false;
    uint8_t d=(uint8_t)(c.sp+depth);
    if(!pair_stack(b,d,1,0x518bu) ||
       (!pair_stack(b,d,3,0xc2ecu) && !pair_stack(b,d,3,0xc310u)) ||
       !us_nested_tail_frame(b,(uint8_t)(d+4u)) ||
       (leaf && !pair_stack(b,c.sp,1,0x5149u)) ||
       (map && !pair_stack(b,(uint8_t)(c.sp+depth-2u),1,0x514fu) &&
        !pair_stack(b,(uint8_t)(c.sp+depth-2u),1,0x517cu))) return false;
    uint8_t v,lo,hi;
    if(builder) switch(o) {
    case 0: case 6: case 51: { uint16_t ret=c.pc+2u;
        if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=o==0u?0x5111u:0x44edu; n=7; break; }
    case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 9: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 10: if(!rd(b,(uint16_t)(0x69b7u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 13: case 15: case 19: case 25:
        if(!wr(b,(uint16_t)(0x2000u+(o==13u?0x16u:o==15u?0x17u:o==19u?0x14u:0x15u)),
            o==15u?0u:c.a)) return false;
        c.pc+=2; n=4; break;
    case 17: case 21: if(!rd(b,o==17u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 23: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 30: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 31: case 39: case 46: {
        uint16_t base=o==31u?0x69c7u:o==39u?0x69d7u:0x69e7u;
        if(!rd(b,(uint16_t)(base+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break; }
    case 34: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 35: case 42:
        if(!rd(b,o==35u?0x201au:0x201bu,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 37: case 44: case 49:
        if(!wr(b,o==37u?0x203au:o==44u?0x203bu:0x203cu,c.a)) return false;
        c.pc+=2; n=4; break;
    case 54: if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=
        0x518bu) return false;
        c.pc=0x518cu; n=7; break;
    case 27: { uint16_t ret=c.pc+2u;
        if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x59bbu; n=7; break; }
    default: return false;
    } else if(leaf) switch(l) {
    case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 6: if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=0x5149u) return false;
        c.pc=0x514au; n=7; break;
    default: return false;
    } else switch(m) {
    case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 9: {
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
        if(raw!=0x514fu && raw!=0x517cu) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The type reader returns to $C350. Dispatch through the original JP table. */

/* $C313 copies the selected pose coordinates before choosing the draw or
 * square-builder call. The nested scene owns the same return as $C2A9. */
static bool us_nested_pose_postcopy(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x73,0xa8,0x20,0x36,0x20,0x02,0x00,
        0xa5,0xad,0xf0,0x0d,0xa5,0xbb,0xc9,0xff,0xf0,0x07,0xa6,0xaf,0xa4,
        0xae,0x20,0xbd,0x5d,0xa6,0xaf,0xa4,0xae,0x20,0x39,0x50,0xa5,
        0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xd0,0x03,0x4c,0xc0,0xc4};
    if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
       b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
       !us_nested_tail_frame(b,cpu->sp) || !match(b,0xc313u,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
    switch(c.pc) {
    case 0xc313:
        for(unsigned i=0;i<2;i++)
            if(!rd(b,(uint16_t)(0x20a8u+i),&v) || !wr(b,(uint16_t)(0x2036u+i),v)) return false;
        c.pc+=7; n=29; break;
    case 0xc31a: case 0xc31e: case 0xc332: case 0xc338:
        if(!rd(b,c.pc==0xc31au?0x20adu:c.pc==0xc31eu?0x20bbu:
            c.pc==0xc332u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc320: case 0xc334: case 0xc33a:
        us_nested_tail_cmp(&c,c.pc==0xc334u?0xfeu:0xffu); c.pc+=2; n=2; break;
    case 0xc31c: case 0xc322: case 0xc336: case 0xc33c: {
        bool z=(c.p&2u)!=0, take=(c.pc==0xc31cu || c.pc==0xc322u)?z:!z;
        uint16_t dest=c.pc==0xc31cu || c.pc==0xc322u?0xc32bu:
            c.pc==0xc336u?0xc33cu:0xc341u;
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc324: case 0xc326: case 0xc32b: case 0xc32d:
        if(!rd(b,(c.pc==0xc324u || c.pc==0xc32bu)?0x20afu:0x20aeu,&v)) return false;
        if(c.pc==0xc324u || c.pc==0xc32bu) c.x=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0xc328: case 0xc32f:
        if(!call(b,&c,c.pc==0xc328u?0x5dbdu:0x5039u)) return false;
        n=7; break;
    case 0xc33e: c.pc=0xc4c0u; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
