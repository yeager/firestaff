#ifndef THERON_V1_NATIVE_SCENE_US_B0A8_H
#define THERON_V1_NATIVE_SCENE_US_B0A8_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_scene_cold_host.h"

static inline bool ub0_code(TheronV1SceneColdMappedBus *b,uint16_t a,
    const uint8_t *code,unsigned n)
{
    uint8_t v;
    for(unsigned i=0;i<n;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+i),&v) || v!=code[i])
            return false;
    return true;
}
static inline bool theron_v1_native_scene_us_b0a8_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,bool called)
{
    static const uint8_t outer[]={0,0,0x2c,0x42,0x76,0x40};
    static const uint8_t call[]={0x20,0x22,0xb3,0xa9,0x07,0x4c,0xa5,0x59};
    static const uint8_t body[]={0xad,0x10,0x27,0x8d,0x1d,0x27,0xad,0x16,
        0x27,0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x21,0x20,0xdf,0xc1};
    static const uint8_t call2[]={0x20,0xeb,0xb3,0xa9,0x07,0x4c,0xa5,0x59};
    static const uint8_t body2[]={0xad,0x13,0x27,0x8d,0x1d,0x27,0xad,0x19,
        0x27,0x8d,0x1e,0x27,0xa5,0x47,0xc9,0,0xd0,0x21,0x20,0xdf,0xc1};
    static const uint8_t call3[]={0x20,0xb4,0xb4,0xa9,0x07,0x4c,0xa5,0x59};
    static const uint8_t body3[]={0xa5,0x47,0xc9,0x00,0xd0,0x17,0x20,0xdf,0xc1};
    bool second=ub0_code(b,0xb0a8,call2,sizeof call2);
    bool third=ub0_code(b,0xb0a8,call3,sizeof call3);
    if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
       b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
       b->mpr[4]<0x68 || b->mpr[4]>0x87 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
       (!second && !third && !ub0_code(b,0xb0a8,call,sizeof call)) ||
       (third ? !ub0_code(b,0xb4b4,body3,sizeof body3) :
        !ub0_code(b,second?0xb3eb:0xb322,second?body2:body,sizeof body)) ||
       (second && !ub0_code(b,0xb400,(const uint8_t[]){0x7b,0x6b,0x12,0,0x50,0x64,0x12},7)) ||
       (third && !ub0_code(b,0xb4bd,(const uint8_t[]){0x75,0x72,0x12,0x81},4)))
        return false;
    if(called && !ub0_code(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),
                           (const uint8_t[]){0xaa,0xb0},2)) return false;
    return ub0_code(b,(uint16_t)(0x2100u|(uint8_t)(sp+(called?3u:1u))),
                    outer,sizeof outer);
}
static inline bool theron_v1_native_scene_us_b0a8_owns(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
    return c && c->pc==0xb0a8 && c->sp==0xf9 && !(c->p&0x28u) &&
        theron_v1_native_scene_us_b0a8_frame(b,c->sp,false);
}
typedef enum { UB0_INVALID, UB0_STEP, UB0_CLIP, UB0_WORK, UB0_DRAW,
    UB0_CALL, UB0_EXIT, UB0_DRAW_RETURN } TheronUsB0Result;
static inline void ub0_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static inline bool ub0_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static inline TheronUsB0Result theron_v1_native_scene_us_b0a8_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!cpu || !cycles || (cpu->p&0x28u)) return UB0_INVALID;
    TheronV1ColdCpu c=*cpu;
    if(c.pc==0xb0a8) {
        if(!theron_v1_native_scene_us_b0a8_owns(b,&c) ||
           !ub0_push(b,&c,0xb0) || !ub0_push(b,&c,0xaa)) return UB0_INVALID;
        c.pc=ub0_code(b,0xb0a9,(const uint8_t[]){0xb4,0xb4},2)?0xb4b4:
             ub0_code(b,0xb0a9,(const uint8_t[]){0xeb,0xb3},2)?0xb3eb:0xb322;
        *cycles=7; *cpu=c; return UB0_STEP;
    }
    unsigned n; uint8_t v,lo,hi; TheronUsB0Result r=UB0_STEP;
    bool second=ub0_code(b,0xb0a9,(const uint8_t[]){0xeb,0xb3},2);
    bool shifted=second && c.pc>=0xb3ebu && c.pc<=0xb431u;
    if(shifted) c.pc=(uint16_t)(c.pc-0xc9u);
    static const uint8_t post[]={0xa5,0x4e,0xa2,0x05,0x20,0xbf,0xad,
        0xa5,0x4f,0xa2,0x07,0x20,0xbf,0xad,0xf0,0x06,0x20,0x2b,0xa6,
        0,0,4,0x60,0xa2,3,0x20,0x32,0xac,0x20,0x0b,0xb0,0xf0,7,
        0x20,0xdf,0xc1,0x97,0x69,0x0f,0x82,0x20,0xb0,0xb0};
    static const uint8_t post2[]={0xa5,0x50,0xa2,0x06,0x20,0xbf,0xad,
        0xa5,0x4f,0xa2,0x09,0x20,0xbf,0xad,0xf0,0x06,0x20,0x2b,0xa6,
        0,0,0x05,0x60,0xa2,0x05,0x20,0x32,0xac,0x20,0x0b,0xb0,
        0xf0,0x07,0x20,0xdf,0xc1,0x97,0x69,0x0f,0x83,0x20,0xb0,0xb0};
    if(c.pc>=0xb33e && c.pc<=0xb366 &&
       !ub0_code(b,second?0xb407:0xb33e,second?post2:post,sizeof post))
        return UB0_INVALID;
    /* The outer caller resumes after the descriptor RTS. */
    if(c.pc==0xb0ab || c.pc==0xb0ad) {
        if(c.sp!=0xf9 || !theron_v1_native_scene_us_b0a8_frame(b,c.sp,false))
            return UB0_INVALID;
        if(c.pc==0xb0ab) { c.a=7; ub0_nz(&c,c.a); c.pc+=2; n=2; }
        else { c.pc=0x59a5; n=4; }
        *cpu=c; *cycles=n; return UB0_STEP;
    }
    if(c.pc>=0x59a5 && c.pc<=0x59b8) {
        static const uint8_t tail[]={0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,
          0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20};
        unsigned d=(unsigned)(c.pc-0x59a5);
        if(!b || !b->bound || b->mpr[2]!=0x68 || b->mpr[5]!=0x70 ||
           b->mpr[6]!=0x69 || !ub0_code(b,0x59a5,tail,sizeof tail) ||
           c.sp!=(d<=13?0xf9:d<=16?0xfa:0xfb) ||
           !ub0_code(b,0x21fc,(const uint8_t[]){0x2c,0x42,0x76,0x40},4))
            return UB0_INVALID;
        switch(d) {
        case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 1: {
            if(!theron_v1_scene_cold_bus_read(b,0x2001,&v)) return UB0_INVALID;
            unsigned sum=(unsigned)c.a+v+(c.p&1u); uint8_t a=c.a; c.a=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
               ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u));
            ub0_nz(&c,c.a); c.pc+=2; n=4; break;
        }
        case 3: case 11: case 14: case 17:
            if(!theron_v1_scene_cold_bus_write(b,d==3?0x2003:d==11?0x2004:
                d==14?0x2001:0x2002,c.a)) return UB0_INVALID;
            c.pc+=2; n=4; break;
        case 5: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
        case 7:
            if(!theron_v1_scene_cold_bus_read(b,0x2002,&v) ||
               !theron_v1_scene_cold_bus_write(b,0x2002,++v)) return UB0_INVALID;
            ub0_nz(&c,v); c.pc+=2; n=6; break;
        case 9:
            if(!theron_v1_scene_cold_bus_read(b,0x2002,&c.a)) return UB0_INVALID;
            ub0_nz(&c,c.a); c.pc+=2; n=4; break;
        case 13: case 16:
            ++c.sp;
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&c.a))
                return UB0_INVALID;
            ub0_nz(&c,c.a); ++c.pc; n=4; break;
        case 19:
            if(!theron_v1_scene_cold_bus_read(b,0x2003,&lo) ||
               !theron_v1_scene_cold_bus_read(b,0x2004,&hi)) return UB0_INVALID;
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; r=UB0_EXIT; break;
        default: return UB0_INVALID;
        }
        *cpu=c; *cycles=n; return r;
    }
    if(c.sp!=0xf7 || !theron_v1_native_scene_us_b0a8_frame(b,c.sp,true))
        return UB0_INVALID;
    switch(c.pc) {
    case 0xb322: case 0xb328:
        if(!theron_v1_scene_cold_bus_read(b,c.pc==0xb322?(second?0x2713:0x2710):
            (second?0x2719:0x2716),&c.a))
            return UB0_INVALID;
        ub0_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xb325: case 0xb32b:
        if(!theron_v1_scene_cold_bus_write(b,c.pc==0xb325?0x271d:0x271e,c.a))
            return UB0_INVALID;
        c.pc+=3; n=5; break;
    case 0xb32e:
        if(!theron_v1_scene_cold_bus_read(b,0x2047,&c.a)) return UB0_INVALID;
        ub0_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xb330:
        v=c.a; c.p=(uint8_t)(c.p|1u); ub0_nz(&c,v); c.pc+=2; n=2; break;
    case 0xb332:
        if(!(c.p&2u)) { c.pc=0xb355; n=4; r=UB0_WORK; }
        else { c.pc+=2; n=2; }
        break;
    case 0xb334:
        if(!ub0_push(b,&c,0xb3) || !ub0_push(b,&c,second?0xff:0x36))
            return UB0_INVALID;
        c.pc=0xc1df; n=7; r=UB0_CLIP; break;
    /* $B33E follows the inline clip's adjusted return address. */
    case 0xb33e: case 0xb345:
        if(!theron_v1_scene_cold_bus_read(b,c.pc==0xb33e?(second?0x2050:0x204e):0x204f,&c.a))
            return UB0_INVALID;
        ub0_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xb340: case 0xb347: case 0xb355:
        c.x=c.pc==0xb340?(second?6:5):c.pc==0xb347?(second?9:7):(second?5:3);
        ub0_nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xb342: case 0xb349: case 0xb34e: case 0xb357:
    case 0xb35a: case 0xb35f: case 0xb366: {
        uint16_t at=c.pc, target=at==0xb342 || at==0xb349?0xadbf:
            at==0xb34e?0xa62b:at==0xb357?0xac32:at==0xb35a?0xb00b:
            at==0xb35f?0xc1df:0xb0b0;
        uint16_t ret=(uint16_t)(at+2u+(shifted?0xc9u:0u));
        if(!ub0_push(b,&c,(uint8_t)(ret>>8)) || !ub0_push(b,&c,(uint8_t)ret))
            return UB0_INVALID;
        c.pc=target; n=7;
        r=target==0xadbf?UB0_DRAW:target==0xc1df?UB0_CLIP:UB0_CALL;
        break;
    }
    case 0xb34c: case 0xb35d:
        if(c.p&2u) { c.pc=c.pc==0xb34c?0xb354:0xb366; n=4; }
        else { c.pc+=2; n=2; }
        break;
    case 0xb354:
        ++c.sp;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&lo))
            return UB0_INVALID;
        ++c.sp;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&hi) ||
           lo!=0xaa || hi!=0xb0) return UB0_INVALID;
        c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
    default: return UB0_INVALID;
    }
    if(shifted && c.pc>=0xb322u && c.pc<=0xb368u) c.pc=(uint16_t)(c.pc+0xc9u);
    *cpu=c; *cycles=n; return r;
}
/* $ADBF is called twice by the descriptor's post-clip continuation.
 * The saved X belongs to the nonempty rendering path. */
static inline TheronUsB0Result theron_v1_native_scene_us_b0_draw_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0x29,0xff,0xd0,3,0x4c,0x9e,0xaf,0xda,
        0xc9,0xfa,0xf0,3,0x4c,0xbb,0xae,0x62,0x60};
    if(!b || !cpu || !cycles || (cpu->p&0x28u) ||
       b->mpr[2]!=0x68 || b->mpr[5]!=0x70 || b->mpr[6]!=0x69 ||
       !ub0_code(b,0xadbf,code,15) ||
       !ub0_code(b,0xaf9e,code+15,2)) return UB0_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool saved=c.pc==0xadc7 || c.pc==0xadc9 || c.pc==0xadcb || c.pc==0xadce;
    if(c.sp!=(saved?0xf4:0xf5)) return UB0_INVALID;
    uint16_t at=(uint16_t)(0x2100u|(uint8_t)(c.sp+(saved?2u:1u)));
    bool first=ub0_code(b,at,(const uint8_t[]){0x44,0xb3},2) ||
               ub0_code(b,at,(const uint8_t[]){0x4b,0xb3},2);
    bool second=ub0_code(b,at,(const uint8_t[]){0x0d,0xb4},2) ||
                ub0_code(b,at,(const uint8_t[]){0x14,0xb4},2);
    bool descriptor7=ub0_code(b,0xb0a9,(const uint8_t[]){0x1e,0xb7},2);
    bool descriptor6=ub0_code(b,0xb0a9,(const uint8_t[]){0x51,0xb6},2);
    bool descriptor4=ub0_code(b,0xb0a9,(const uint8_t[]){0x84,0xb5},2);
    bool descriptor3=ub0_code(b,0xb0a9,(const uint8_t[]){0xb4,0xb4},2);
    bool descriptor2=ub0_code(b,0xb0a9,(const uint8_t[]){0xeb,0xb3},2);
    if(descriptor7 ? !(ub0_code(b,at,(const uint8_t[]){0x36,0xb7},2) &&
        ub0_code(b,0xb734,(const uint8_t[]){0x20,0xbf,0xad},3)) :
       descriptor6 ? !(ub0_code(b,at,(const uint8_t[]){0x73,0xb6},2) &&
        ub0_code(b,0xb671,(const uint8_t[]){0x20,0xbf,0xad},3)) :
       descriptor4 ? !(ub0_code(b,at,(const uint8_t[]){0xa6,0xb5},2) &&
        ub0_code(b,0xb5a4,(const uint8_t[]){0x20,0xbf,0xad},3)) :
       descriptor3 ? !(ub0_code(b,at,(const uint8_t[]){0xc7,0xb4},2) &&
        ub0_code(b,0xb4c5,(const uint8_t[]){0x20,0xbf,0xad},3)) :
       descriptor2 ? !(second && ub0_code(b,0xb40b,
        (const uint8_t[]){0x20,0xbf,0xad,0xa5,0x4f,0xa2,0x09,0x20,0xbf,0xad},10)) : !first)
        return UB0_INVALID;
    if(!ub0_code(b,0x21f8,(const uint8_t[]){0xaa,0xb0,0,0,0x2c,0x42,0x76,0x40},8))
        return UB0_INVALID;
    unsigned n; TheronUsB0Result r=UB0_STEP;
    switch(c.pc) {
    case 0xadbf: ub0_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xadc1:
        if(!(c.p&2u)) { c.pc=0xadc6; n=4; } else { c.pc+=2; n=2; } break;
    case 0xadc3: c.pc=0xaf9e; n=4; break;
    case 0xaf9e: c.a=0; ++c.pc; n=2; break;
    case 0xaf9f:
        ++c.sp;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&(uint8_t){0}))
            return UB0_INVALID;
        { uint8_t lo,hi;
          if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&lo))
              return UB0_INVALID;
          ++c.sp;
          if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c.sp),&hi))
              return UB0_INVALID;
          c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u);
        }
        n=7; r=UB0_DRAW_RETURN; break;
    case 0xadc6:
        if(!ub0_push(b,&c,c.x)) return UB0_INVALID;
        ++c.pc; n=3; break;
    case 0xadc7:
        c.p=(uint8_t)((c.p&~1u)|(c.a>=0xfau?1u:0u));
        ub0_nz(&c,(uint8_t)(c.a-0xfau)); c.pc+=2; n=2; break;
    case 0xadc9:
        if(c.p&2u) { c.pc=0xadce; n=4; r=UB0_CALL; }
        else { c.pc+=2; n=2; } break;
    case 0xadcb: c.pc=0xaebb; n=4; r=UB0_CALL; break;
    default: return UB0_INVALID;
    }
    *cpu=c; *cycles=n; return r;
}
#endif
