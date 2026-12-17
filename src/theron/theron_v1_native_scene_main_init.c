#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x4d494e31)
static bool code(const uint8_t *t,size_t n,const char *md5,size_t base,
    unsigned bank,unsigned pc,uint8_t *out,size_t len)
{
    return scene_media_copy_user(t,n,md5,base+(bank-0x68u)*8192u+(pc&8191u),out,len);
}
bool theron_v1_native_main_init_read(const uint8_t *t,size_t n,const char *md5,
    TheronV1NativeMainInitSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(t,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    TheronV1NativeMainInitSource s={.wrapper_pc=jp?0x45dd:0x45e3,
        .palette_pc=jp?0x4f6e:0x4f73,.mapper_pc=jp?0x44e7:0x44ed};
    size_t base=jp?0x81800u:0x82000u;
    if (!code(t,n,md5,base,0x68,0x411f,s.main,sizeof s.main) ||
        !code(t,n,md5,base,0x68,s.wrapper_pc,s.wrapper,sizeof s.wrapper) ||
        !code(t,n,md5,base,0x6f,0xd570,s.first,sizeof s.first) ||
        !code(t,n,md5,base,0x68,s.palette_pc,s.palette,sizeof s.palette) ||
        !code(t,n,md5,base,0x68,s.mapper_pc,s.mapper,sizeof s.mapper)) return false;
    uint8_t expected[]={0xda,0x20,0,0x45,0x70,0xf5,0xfa,0x86,0x3e,0xa9,0xff,
        0x85,0x29,0x20,0,0,0x20,0,0x45,0,0,0x20,0,0x45,0x7f,0xf5,
        0x20,0,0x45,0xcd,0x41,0x60};
    expected[2]=expected[17]=expected[22]=expected[27]=(uint8_t)s.wrapper_pc;
    expected[14]=(uint8_t)s.palette_pc; expected[15]=0x4f;
    expected[19]=jp?0xfc:0xae; expected[20]=jp?0xbb:0xbd;
    static const uint8_t first[]={0x82,0xa5,0x61,0xf0,0x09,0xda,0x8a,0x20,
        0x53,0xce,0xfa,0xe8,0x80,0xf3,0x60};
    if (memcmp(s.main,expected,sizeof expected) || memcmp(s.first,first,sizeof first) ||
        s.palette[0]!=0xe4 || s.palette[1]!=0x29 || s.palette[2]!=0xf0 ||
        s.palette[3]!=0x34 || s.palette[6]!=0x20 ||
        s.palette[7]!=(uint8_t)s.mapper_pc || s.palette[8]!=0x44 ||
        s.palette[0x22]!=0x20 || s.palette[0x38]!=0x60 ||
        s.palette[0x39]!=0x29 || s.palette[0x43]!=0x60 ||
        memcmp(s.mapper,(const uint8_t[]){0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60},10) ||
        s.wrapper[0]!=0x85 || s.wrapper[0x42]!=0x20 ||
        s.wrapper[0x45]!=0x85 || s.wrapper[0x4a]!=0xa5 ||
        s.main[0x1a]!=0x20) return false;
    /* Final inline descriptor and RTS are read separately below. */
    s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool match(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for(size_t i=0;i<n;++i) {
        uint8_t v;
        if(!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if(!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if(!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); return true;
}
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x20d4,&lo) && rd(b,0x20d5,&hi) &&
        rd(b,(uint16_t)(((unsigned)hi<<8|lo)+y),v);
}
TheronV1NativeMainInitResult theron_v1_native_main_init_step(
    const TheronV1NativeMainInitSource *s,TheronV1NativeMainInit *state,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
#define NEED(x) do { if(!(x)) return THERON_MAIN_INIT_INVALID; } while(0)
    NEED(s && s->tag==TAG && state && b && b->bound && cpu && cycles &&
        !(cpu->p&0x28u) && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && b->mpr[7]==0);
    TheronV1ColdCpu c=*cpu;
    TheronV1NativeMainInit f=*state;
    unsigned n=0;
    uint8_t v,lo,hi;
    TheronV1NativeMainInitResult result=THERON_MAIN_INIT_STEP;
    if(c.pc>=0x411f && c.pc<=0x413e) {
        NEED(match(b,0x411f,s->main,sizeof s->main));
        switch(c.pc-0x411f) {
        case 0: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 1: case 16: case 21: case 26:
            NEED(!f.active); f.active=true; f.saved_mpr=b->mpr[6];
            NEED(call(b,&c,s->wrapper_pc)); n=7; break;
        case 6: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 7: NEED(wr(b,0x203e,c.x)); c.pc+=2; n=4; break;
        case 9: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 11: NEED(wr(b,0x2029,c.a)); c.pc+=2; n=4; break;
        case 13: NEED(call(b,&c,s->palette_pc)); n=7; break;
        case 31: NEED(rts(b,&c)); n=7; result=THERON_MAIN_INIT_RETURN; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->palette_pc && c.pc<s->palette_pc+sizeof s->palette) {
        NEED(match(b,s->palette_pc,s->palette,sizeof s->palette));
        unsigned off=(uint16_t)(c.pc-s->palette_pc);
        switch(off) {
        case 0:
            NEED(rd(b,0x2029,&v));
            c.p=(uint8_t)((c.p&~1u)|(c.x>=v?1u:0u));
            nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
        case 2: c.pc+=(c.p&2u)?0x36u:2u; n=(c.p&2u)?4:2; break;
        case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
        case 6: NEED(call(b,&c,s->mapper_pc)); n=7; break;
        case 9: NEED(wr(b,0x2029,c.x)); c.pc+=2; n=4; break;
        case 11: case 16: case 24: case 29: case 41: case 49: {
            uint16_t addr=(uint16_t)(s->palette[off+1]|((unsigned)s->palette[off+2]<<8));
            NEED(rd(b,(uint16_t)(addr+c.x),&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 14: case 19: case 27: case 37: case 47: case 54:
            NEED(wr(b,(uint16_t)(0x2000u|s->palette[off+1]),c.a)); c.pc+=2; n=4; break;
        case 21: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 22: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 23: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 32: c.y=0x0c; nz(&c,c.y); c.pc+=2; n=2; break;
        case 34: NEED(call(b,&c,(uint16_t)(s->palette_pc+0x39u))); n=7; break;
        case 39: NEED(wr(b,0x202c,c.y)); c.pc+=2; n=4; break;
        case 44: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 45: case 52: adc(&c,s->palette[off+1]); c.pc+=2; n=2; break;
        case 56: NEED(rts(b,&c)); n=7; break;
        case 57: c.a&=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 59: c.pc+=(c.p&0x80u)?2u:8u; n=(c.p&0x80u)?2:4; break;
        case 61: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 62: c.p|=1; ++c.pc; n=2; break;
        case 63: adc(&c,(uint8_t)~0x20u); c.pc+=2; n=2; break;
        case 65: c.pc=(uint16_t)(s->palette_pc+0x39u); n=4; break;
        case 67: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->mapper_pc && c.pc<s->mapper_pc+sizeof s->mapper) {
        NEED(match(b,s->mapper_pc,s->mapper,sizeof s->mapper));
        switch(c.pc-s->mapper_pc) {
        case 0: NEED(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
        case 1: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 5: NEED(theron_v1_scene_cold_bus_set_mpr(b,3,c.a)); c.pc+=2; n=5; break;
        case 7: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 8: NEED(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc>=s->wrapper_pc && c.pc<=s->wrapper_pc+0x4cu) {
        NEED(f.active && match(b,s->wrapper_pc,s->wrapper,sizeof s->wrapper));
        unsigned off=(uint16_t)(c.pc-s->wrapper_pc);
        switch(off) {
        case 0: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 2: NEED(wr(b,0x20d9,c.y)); c.pc+=2; n=4; break;
        case 4: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 5: NEED(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
        case 6: NEED(wr(b,0x20d4,c.a)); c.pc+=2; n=4; break;
        case 8: NEED(wr(b,0x20d5,c.y)); c.pc+=2; n=4; break;
        case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 11: adc(&c,2); c.pc+=2; n=2; break;
        case 13: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
        case 14: adc(&c,0); c.pc+=2; n=2; break;
        case 16: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 17: NEED(push(b,&c,c.y)); ++c.pc; n=3; break;
        case 18: c.a=b->mpr[6]; nz(&c,c.a); c.pc+=2; n=4; break;
        case 20: NEED(push(b,&c,c.a)); ++c.pc; n=3; break;
        case 21: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 23: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 25: f.target=c.a; c.pc+=3; n=5; break;
        case 28: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 29: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 31: c.a&=0x1f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 33: c.a|=0xc0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 35: f.target=(uint16_t)((f.target&0xffu)|((unsigned)c.a<<8)); c.pc+=3; n=5; break;
        case 38: NEED(indirect(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
        case 40: case 41: case 42: case 43: case 44:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 45: c.pc+=(c.p&2u)?2u:12u; n=(c.p&2u)?2u:4u; break;
        case 47: c.a=(uint8_t)(f.target>>8); nz(&c,c.a); c.pc+=3; n=5; break;
        case 50: c.a&=0x7f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 52: f.target=(uint16_t)((f.target&255u)|((unsigned)c.a<<8)); c.pc+=3; n=5; break;
        case 55: c.pc+=7; n=4; break;
        case 57: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 58: NEED(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
        case 60: NEED(theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 62: NEED(rd(b,0x20d9,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
        case 64: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 66:
            NEED(call(b,&c,f.target)); n=7;
            if(f.target!=0xd570u) result=THERON_MAIN_INIT_FAR_CHILD;
            break;
        case 69: NEED(wr(b,0x20d8,c.a)); c.pc+=2; n=4; break;
        case 71: NEED(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 72: NEED(c.a==f.saved_mpr && theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); c.pc+=2; n=5; break;
        case 74: NEED(rd(b,0x20d8,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 76: NEED(rts(b,&c)); f.active=false; n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else if(c.pc==0xd570 || c.pc==0xd571 || c.pc==0xd573 || c.pc==0xd575 ||
        c.pc==0xd576 || c.pc==0xd577 || c.pc==0xd57a || c.pc==0xd57b ||
        c.pc==0xd57d || c.pc==0xd57e) {
        NEED(f.active && b->mpr[6]==0x6f && match(b,0xd570,s->first,sizeof s->first));
        switch(c.pc) {
        case 0xd570: c.x=0; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd571: NEED(rd(b,0x2061,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd573: c.pc+=(c.p&2u)?11u:2u; n=(c.p&2u)?4u:2u; break;
        case 0xd575: NEED(push(b,&c,c.x)); ++c.pc; n=3; break;
        case 0xd576: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xd577: NEED(call(b,&c,0xce53)); n=7; result=THERON_MAIN_INIT_FAR_CHILD; break;
        case 0xd57a: NEED(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
        case 0xd57b: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd57d: c.pc=0xd571; n=4; break;
        case 0xd57e: NEED(rts(b,&c)); n=7; break;
        default: return THERON_MAIN_INIT_INVALID;
        }
    } else {
        /* A far callee returned to the instruction after the wrapper JSR.
         * Its address is outside the first child and is owned by the caller. */
        return THERON_MAIN_INIT_INVALID;
    }
    NEED(n);
    if(c.pc==0 && !f.active) return THERON_MAIN_INIT_INVALID;
    (void)lo; (void)hi;
    *cpu=c; *state=f; *cycles=n; return result;
#undef NEED
}
