#include "theron_v1_startup_object.h"
#include "theron_v1_startup_reference_d663.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool at(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned n,uint8_t v)
{
    uint8_t x;
    return rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+n)),&x) && x==v;
}
static bool word(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned n,uint16_t v)
{ return at(b,sp,n,(uint8_t)v) && at(b,sp,n+1u,(uint8_t)(v>>8)); }
static bool frame(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp,unsigned n,bool geometry)
{
    uint16_t outer=jp?0x4621u:0x4627u, tramp=jp?0x4577u:0x457du;
    if (!word(b,sp,n,outer) || !at(b,sp,n+2u,0x6a)) return false;
    /* The low-JP bitmap calls $D695 with X saved over $DB5D.
     * Its outer scene frame differs from the selected object frame. */
    if (jp && !geometry && word(b,sp,n+3u,0xd699u) &&
        at(b,sp,n+6u,0x5d) && at(b,sp,n+7u,0xdb) &&
        (uint8_t)(sp+n+8u)==0xefu) {
        static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
            0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        for(unsigned i=0;i<sizeof outer;i++)
            if (!at(b,sp,n+8u+i,outer[i])) return false;
        return true;
    }
    /* The selected $D663/$D676 calls $5D9D/$5D9F, whose
     * $6C:$D3FD target retains both selected-scene return words. */
    if (word(b,sp,n+3u,jp?0x5da1u:0x5da3u) &&
        word(b,sp,n+5u,jp?0xd665u:0xd678u) &&
        theron_v1_startup_reference_d663_frame(b,sp,n+6u,jp))
        return true;
    /* The selected-scene arithmetic routine calls the same $5D9D
     * trampoline. Its return is directly above the selected-scene frame. */
    if (!geometry && word(b,sp,n+3u,jp?0xd665u:0xd678u))
        return theron_v1_startup_reference_d663_frame(b,sp,n+4u,jp);
    if (!geometry && word(b,sp,n+3u,jp?0xd699u:0xd6acu) &&
        theron_v1_startup_reference_d663_frame(b,sp,n+5u,jp))
        return true; /* Saved X below the second far return. */
    if (!word(b,sp,n+3u,geometry?(jp?0x5da1u:0x5da3u):(jp?0xd699u:0xd6acu)))
        return false;
    n+=5u;
    if (geometry) {
        bool cf57=word(b,sp,n+5u,0xcf5bu);
        if (!word(b,sp,n,cf57?(jp?0xd665u:0xd678u):(jp?0xd678u:0xd68bu)))
            return false;
        n+=2u;
    } else ++n; /* PHX saved X in the parent */
    if ((uint8_t)(sp+n)!=0xebu) return false;
    return word(b,sp,n,outer) && at(b,sp,n+2u,0x6d) &&
        (word(b,sp,n+3u,0xcf31u) || word(b,sp,n+3u,0xcf5bu)) && word(b,sp,n+5u,tramp) &&
        word(b,sp,n+7u,outer) && at(b,sp,n+9u,0x6a) &&
        word(b,sp,n+10u,jp?0xcc0du:0xcc20u) &&
        word(b,sp,n+12u,tramp) && word(b,sp,n+14u,outer) &&
        at(b,sp,n+16u,0x69) && word(b,sp,n+17u,jp?0x4204u:0x4207u) &&
        word(b,sp,n+19u,0x403fu);
}
bool theron_v1_startup_object_low_jp_frame(TheronV1SceneColdMappedBus *b)
{
    return b && b->bound && b->mpr[2]==0x68 && b->mpr[6]==0x6c &&
        frame(b,true,0xe6u,1u,false);
}
bool theron_v1_startup_object_direction_helper_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,bool jp)
{
    return b && b->bound && b->mpr[2]==0x68 && b->mpr[6]==0x6c &&
        word(b,sp,1,0xd2efu) && frame(b,jp,sp,3,false);
}
static bool hash(TheronV1SceneColdMappedBus *b,uint16_t a,unsigned len,uint32_t expected)
{
    uint32_t h=UINT32_C(2166136261); uint8_t v;
    for (unsigned i=0;i<len;i++) {
        if (!rd(b,(uint16_t)(a+i),&v)) return false;
        h=(h^v)*UINT32_C(16777619);
    }
    return h==expected;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v)); nz(c,(uint8_t)(c->a-v)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return rd(b,(uint16_t)(0x2100u|++c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dst)
{
    uint16_t raw=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
    c->pc=dst; return true;
}
static bool ret(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t l,h;
    if (!pop(b,c,&l) || !pop(b,c,&h)) return false;
    c->pc=(uint16_t)((l|((uint16_t)h<<8))+1u); return true;
}


/* $D2F8 preserves X across the far call and the coordinate comparison.
 * The inline-copy trampoline's $4577/$457D return is still below X. */
static bool direction_saved(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp,
    unsigned off)
{
    return word(b,sp,off+1u,jp?0x4577u:0x457du) &&
        frame(b,jp,sp,off+3u,false);
}
static void subtract(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t inv=(uint8_t)~v, a=c->a;
    unsigned sum=(unsigned)a+inv+(c->p&1u);
    c->a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(a^inv)&(a^c->a)&0x80u)?0x40u:0u));
    nz(c,c->a);
}
static TheronV1StartupObjectResult direction_tail(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    TheronV1ColdCpu c=*cpu;
    bool child=c.pc==(jp?0x43bfu:0x43c2u) ||
        c.pc==(jp?0x43c2u:0x43c5u) || c.pc==(jp?0x43c4u:0x43c7u);
    if (!hash(b,0xd2f8,99,jp?UINT32_C(0x7ed39d89):UINT32_C(0x59d71038)))
        return THERON_START_OBJECT_INVALID;
    if (child) {
        if ((c.sp!=0xdfu && c.sp!=0xddu && c.sp!=0xe5u && c.sp!=0xe3u) || !word(b,c.sp,1,0xd312u) ||
            !direction_saved(b,jp,c.sp,3u) ||
            !hash(b,jp?0x43bf:0x43c2,6,UINT32_C(0x44b339a4)))
            return THERON_START_OBJECT_INVALID;
    } else {
        bool initial=c.pc==0xd2f8u;
        if ((c.sp!=(initial?0xe2u:0xe1u) && c.sp!=(initial?0xe0u:0xdfu) &&
             c.sp!=(initial?0xe8u:0xe7u) && c.sp!=(initial?0xe6u:0xe5u) &&
             c.sp!=(initial?0xe4u:0xe3u)) ||
            !direction_saved(b,jp,c.sp,initial?0u:1u))
            return THERON_START_OBJECT_INVALID;
    }
#define G(x) do { if (!(x)) return THERON_START_OBJECT_INVALID; } while (0)
    unsigned n;
    uint8_t v;
    TheronV1StartupObjectResult result=THERON_START_OBJECT_STEP;
    if (child) {
        unsigned off=(uint16_t)(c.pc-(jp?0x43bfu:0x43c2u));
        if (off==0u) { G(rd(b,0x27a1,&c.a)); nz(&c,c.a); c.pc+=3; n=5; }
        else if (off==3u) { G(wr(b,0x2007,c.a)); c.pc+=2; n=4; }
        else if (off==5u) { G(ret(b,&c)); n=7; }
        else return THERON_START_OBJECT_INVALID;
        *cpu=c; *cycles=n; return THERON_START_OBJECT_STEP;
    }
    switch (c.pc) {
    case 0xd2f8: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0xd2f9: case 0xd2fe: {
        uint16_t base=(uint16_t)((jp?0x29bfu:0x29c0u)+(c.pc==0xd2feu?4u:0u));
        G(rd(b,(uint16_t)(base+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0xd2fc: case 0xd301:
        G(wr(b,c.pc==0xd2fcu?0x20ba:0x20bb,c.a)); c.pc+=2; n=4; break;
    case 0xd303: { uint8_t t=c.x; c.x=c.y; c.y=t; ++c.pc; n=3; break; }
    case 0xd304:
        /* The bank-qualified far gateway owns this JSR and its descriptor. */
        n=0; result=THERON_START_OBJECT_BOUNDARY; break;
    case 0xd309: case 0xd321:
        /* TII $20BA->$208A or $20B8->$2016, respectively. */
        G(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<2;i++) {
            G(rd(b,(uint16_t)((c.pc==0xd309u?0x20bau:0x20b8u)+i),&v) &&
              wr(b,(uint16_t)((c.pc==0xd309u?0x208au:0x2016u)+i),v));
        }
        G(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        c.pc+=7; n=29; break;
    case 0xd310: G(call(b,&c,jp?0x43bf:0x43c2)); n=7; break;
    case 0xd313: case 0xd317:
        G(rd(b,c.pc==0xd313u?0x20b8:0x20b9,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd315: G(rd(b,0x20ba,&v));
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,(uint8_t)(c.a-v));
        c.pc+=2; n=4; break;
    case 0xd319: G(rd(b,0x20bb,&v)); subtract(&c,v); c.pc+=2; n=4; break;
    case 0xd31b:
        if (c.p&1u) { c.pc=0xd321; n=4; } else { c.pc+=2; n=2; } break;
    case 0xd31d: c.a=0xc0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd31f: c.pc=0xd354; n=4; break;
    case 0xd328: case 0xd32c: c.a=c.pc==0xd328u?5:0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd32a: case 0xd32e:
        G(wr(b,c.pc==0xd32au?0x2014:0x2015,c.a)); c.pc+=2; n=4; break;
    case 0xd330: case 0xd358:
        /* The $59B9/$59BB and $5E3A/$5E60 callees remain unowned. */
        n=0; result=THERON_START_OBJECT_BOUNDARY; break;
    case 0xd354: c.a|=1u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd356: G(wr(b,0x2009,c.a)); c.pc+=2; n=4; break;
    default: return THERON_START_OBJECT_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return result;
}

/* The selected object type-six path calls the shared $54AB/$54AD
 * direction calculation with a saved X above its far-call frame. */
static bool direction_index_frame(TheronV1SceneColdMappedBus *b,bool jp,
    uint8_t sp,unsigned off)
{
    return word(b,sp,off+1u,0xd42au) &&
        frame(b,jp,sp,off+4u,false);
}
static TheronV1StartupObjectResult direction_index(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    uint16_t base=jp?0x54abu:0x54adu, field=jp?0x5262u:0x5267u;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc>=field && c.pc<=field+7u;
    unsigned off=(uint16_t)(c.pc-(sub?field:base));
    if (!hash(b,base,35,jp?UINT32_C(0xe8f3e277):UINT32_C(0x3ba46faf)) ||
        !hash(b,field,8,jp?UINT32_C(0x6a94622c):UINT32_C(0x335b7325)))
        return THERON_START_OBJECT_INVALID;
    if (sub) {
        if (c.sp!=0xe4u || !word(b,c.sp,1u,(uint16_t)(base+2u)) ||
            !direction_index_frame(b,jp,c.sp,2u)) return THERON_START_OBJECT_INVALID;
    } else if (c.sp!=0xe6u || !direction_index_frame(b,jp,c.sp,0u))
        return THERON_START_OBJECT_INVALID;
#define G(x) do { if (!(x)) return THERON_START_OBJECT_INVALID; } while (0)
    unsigned n=0; uint8_t v;
    TheronV1StartupObjectResult r=THERON_START_OBJECT_STEP;
    if (sub) {
        switch (off) {
        case 0: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 2:
            G(call(b,&c,jp?0x51c5u:0x51cau)); n=7;
            r=THERON_START_OBJECT_CALL; break;
        case 5: c.a&=0x7fu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 7: G(ret(b,&c)); n=7; break;
        default: return THERON_START_OBJECT_INVALID;
        }
    } else switch (off) {
    case 0: G(call(b,&c,field)); n=7; break;
    case 3: G(wr(b,0x2014,c.a)); c.pc+=2; n=4; break;
    case 5: G(wr(b,0x2015,0)); c.pc+=2; n=4; break;
    case 7: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 8: G(rd(b,0x2015,&v)); {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)((v<<1)|carry); G(wr(b,0x2015,v)); nz(&c,v);
        c.pc+=2; n=6; break;
    }
    case 10: case 19: case 25: {
        if (off==10) G(rd(b,0x2014,&v));
        else v=off==19?(jp?0xb1u:0x34u):0x99u;
        uint8_t old=c.a; unsigned sum=(unsigned)old+v+(c.p&1u);
        c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
          ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
        nz(&c,c.a); c.pc+=2; n=off==10?4:2; break;
    }
    case 12: case 21: case 27:
        G(wr(b,off==27?0x2015:0x2014,c.a)); c.pc+=2; n=4; break;
    case 14: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2:4; break;
    case 16: G(rd(b,0x2015,&v)); ++v; G(wr(b,0x2015,v)); nz(&c,v);
        c.pc+=2; n=6; break;
    case 18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 23: G(rd(b,0x2015,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 29: c.a=0x0b; nz(&c,c.a); c.pc+=2; n=2; break;
    case 31:
        /* $44F1/$44F7 changes MPR4. Hand off after the real JSR. */
        G(call(b,&c,jp?0x44f1u:0x44f7u)); n=7;
        r=THERON_START_OBJECT_CALL; break;
    case 34: G(ret(b,&c)); n=7; r=THERON_START_OBJECT_RETURN; break;
    default: return THERON_START_OBJECT_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return r;
}

TheronV1StartupObjectResult theron_v1_startup_object_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[6]!=0x6c || b->mpr[7]!=0) return THERON_START_OBJECT_INVALID;
    uint8_t region;
    if (!rd(b,0x4036,&region) || region!=(jp?0x4a:0x50))
        return THERON_START_OBJECT_INVALID;
    if ((cpu->pc>=(jp?0x54abu:0x54adu) && cpu->pc<=(jp?0x54cdu:0x54cfu)) ||
        (cpu->pc>=(jp?0x5262u:0x5267u) && cpu->pc<=(jp?0x5269u:0x526eu)))
        return direction_index(b,cpu,cycles,jp);
    if ((cpu->pc>=0xd2f8u && cpu->pc<=0xd358u) ||
        cpu->pc==(jp?0x43bfu:0x43c2u) || cpu->pc==(jp?0x43c2u:0x43c5u) ||
        cpu->pc==(jp?0x43c4u:0x43c7u))
        return direction_tail(b,cpu,cycles,jp);
    TheronV1ColdCpu c=*cpu;
    bool index=c.pc>=(jp?0x510cu:0x5111u) &&
        c.pc<=(jp?0x5112u:0x5117u);
    bool direction=c.pc==0xd2edu || c.pc==0xd2f1u || c.pc==0xd2f8u;
    bool saved_x=c.pc>=0xd40du && c.pc<0xd4b9u;
    if (index) {
        if ((c.sp!=0xe0u && c.sp!=0xdeu && c.sp!=0xe8u && c.sp!=0xe6u) || !word(b,c.sp,1,0xd411u) ||
            !(frame(b,jp,c.sp,4,true) || (c.sp==0xe8u && frame(b,jp,c.sp,4,false))) ||
            !hash(b,jp?0x510c:0x5111,7,UINT32_C(0x702ea53c)))
            return THERON_START_OBJECT_INVALID;
    } else if (direction) {
        bool before=c.pc==0xd2edu;
        if ((c.sp!=(before?0xe4u:0xe2u) && c.sp!=(before?0xe2u:0xe0u) &&
             c.sp!=(before?0xeau:0xe8u) && c.sp!=(before?0xe8u:0xe6u) &&
             c.sp!=(before?0xe6u:0xe4u)) ||
            (!before && !word(b,c.sp,1,jp?0x4577u:0x457du)) ||
            !frame(b,jp,c.sp,before?1u:3u,false) ||
            !hash(b,0xd2ed,11,jp?UINT32_C(0xd9c43cab):UINT32_C(0x9642e011)))
            return THERON_START_OBJECT_INVALID;
    } else {
        if ((c.sp!=(saved_x?0xe2u:0xe3u) && c.sp!=(saved_x?0xe0u:0xe1u) &&
             !(c.sp==(saved_x?0xeau:0xebu) && frame(b,jp,c.sp,saved_x?2u:1u,false)) &&
             !(c.sp==(saved_x?0xe8u:0xe9u) && frame(b,jp,c.sp,saved_x?2u:1u,true))) ||
            !(frame(b,jp,c.sp,saved_x?2u:1u,true) ||
              frame(b,jp,c.sp,saved_x?2u:1u,false)) ||
            !hash(b,0xd3fd,53,jp?UINT32_C(0xd191002f):UINT32_C(0xd82ba116)) ||
            !hash(b,0xd4b6,4,UINT32_C(0x5f1b0e42)))
            return THERON_START_OBJECT_INVALID;
    }
#define G(x) do { if (!(x)) return THERON_START_OBJECT_INVALID; } while (0)
    unsigned n; uint8_t l,h;
    TheronV1StartupObjectResult r=THERON_START_OBJECT_STEP;
    if (index) {
        unsigned off=(uint16_t)(c.pc-(jp?0x510cu:0x5111u));
        switch (off) {
        case 0: G(rd(b,0x2037,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 4: case 5:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 6: G(ret(b,&c)); n=7; break;
        default: return THERON_START_OBJECT_INVALID;
        }
        *cpu=c; *cycles=n; return THERON_START_OBJECT_STEP;
    }
    switch(c.pc) {
    case 0xd3fd: /* LDA $36 */
        G(rd(b,0x2036,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd3ff: case 0xd405: cmp(&c,0xff); c.pc+=2; n=2; break;
    case 0xd401: case 0xd407: {
        bool take=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xd401u?4u:3u):0u));
        n=take?4:2; break;
    }
    case 0xd403: G(rd(b,0x2037,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd409: c.a=0; ++c.pc; n=2; break;
    case 0xd40a: c.y=0; ++c.pc; n=2; break;
    case 0xd40b: G(ret(b,&c)); n=7; r=THERON_START_OBJECT_RETURN; break;
    case 0xd40c: G(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0xd40d: G(wr(b,0x208b,0)); c.pc+=2; n=4; break;
    case 0xd40f: G(call(b,&c,jp?0x510c:0x5111)); n=7; break;
    case 0xd412: G(wr(b,0x208a,c.a)); c.pc+=2; n=4; break;
    case 0xd414: G(rd(b,0x208a,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xd416: case 0xd424: cmp(&c,c.pc==0xd416?5:6); c.pc+=2; n=2; break;
    case 0xd418: case 0xd426: {
        bool take=!(c.p&2u);
        c.pc=(uint16_t)(c.pc+2u+(take?10u:0u)); n=take?4:2; break;
    }
    case 0xd41a: case 0xd428:
        G(call(b,&c,c.pc==0xd41a?(jp?0x5488:0x548a):(jp?0x54ab:0x54ad)));
        n=7; r=THERON_START_OBJECT_CALL; break;
    case 0xd41d: case 0xd42b: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xd41f: case 0xd42d:
        G(rd(b,0x2014,&l) && rd(b,0x2015,&h) &&
          rd(b,(uint16_t)((l|((uint16_t)h<<8))+c.y),&c.a));
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xd421: case 0xd42f: c.pc=0xd4b6; n=4; break;
    case 0xd432: /* Remaining type branches are separate owners. */
        r=THERON_START_OBJECT_BOUNDARY; n=0; break;
    case 0xd4b6: G(rd(b,0x208b,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0xd4b8: G(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 0xd4b9: G(ret(b,&c)); n=7; r=THERON_START_OBJECT_RETURN; break;
    case 0xd2ed:
        G(call(b,&c,jp?0x453a:0x4540)); n=7; r=THERON_START_OBJECT_CALL; break;
    case 0xd2f1:
        /* TII $2036,$20B6,$0002 preserves A/X/Y and flags. */
        G(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<2;i++) {
            G(rd(b,(uint16_t)(0x2036u+i),&l) && wr(b,(uint16_t)(0x20b6u+i),l));
        }
        G(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        c.pc+=7; n=29; break;
    case 0xd2f8: r=THERON_START_OBJECT_BOUNDARY; n=0; break;
    default: return THERON_START_OBJECT_INVALID;
    }
#undef G
    *cpu=c; *cycles=n; return r;
}
