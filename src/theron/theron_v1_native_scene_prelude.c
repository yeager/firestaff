#include "theron_v1_native_scene_prelude.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x50524539)
static const uint8_t prelude[]={
    0xa5,0x40,0x18,0x65,0x41,0x18,0x65,0x3f,0x29,0x01,0x85,0x28,
    0xf3,0x1d,0x41,0x0f,0x27,0x06,0x00,0xa9,0xdf,
    0x8d,0x15,0x27,0x8d,0x16,0x27,0x8d,0x17,0x27,
    0x8d,0x18,0x27,0x8d,0x19,0x27,0x8d,0x1a,0x27,
    0x9c,0xbe,0x27,0xa9,0x08,0x20,0xfb,0x44,0x20,0x00,0xa0
};
static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
_Static_assert(sizeof prelude==0x32,"prelude length");
bool theron_v1_native_scene_prelude_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeScenePreludeSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    uint16_t mapper_pc=jp ? 0x44fbu : 0x4501u;
    uint8_t expected[sizeof prelude];
    memcpy(expected,prelude,sizeof expected);
    expected[0x2d]=(uint8_t)mapper_pc;
    expected[0x2e]=(uint8_t)(mapper_pc>>8);
    TheronV1NativeScenePreludeSource s={0};
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u+0x97u,s.prelude,sizeof s.prelude) ||
        !scene_media_copy_user(track,n,md5,base+(mapper_pc&0x1fffu),s.mapper,sizeof s.mapper) ||
        !scene_media_copy_user(track,n,md5,base+8u*8192u+0xcbu,s.tail,sizeof s.tail) ||
        memcmp(s.prelude,expected,sizeof expected) || memcmp(s.mapper,mapper,sizeof mapper) ||
        s.tail[0]!=0x8eu || s.tail[0xec]!=0x73u ||
        s.tail[0xed]!=0x7fu || s.tail[0xee]!=0x28u ||
        s.tail[0xef]!=0x83u || s.tail[0xf0]!=0x28u ||
        s.tail[0xf1]!=0x14u || s.tail[0xf2]!=0 || s.tail[0xf3]!=0x20u)
        return false;
    s.mapper_pc=mapper_pc; s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
TheronV1NativeScenePreludeResult theron_v1_native_scene_prelude_step(
    const TheronV1NativeScenePreludeSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[5]!=0x70u)
        return THERON_NATIVE_SCENE_PRELUDE_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi;
    unsigned n=0;
    bool in_mapper=c.pc>=s->mapper_pc && c.pc<s->mapper_pc+10u;
    if (in_mapper) {
        if (!matches(b,s->mapper_pc,s->mapper,sizeof s->mapper))
            return THERON_NATIVE_SCENE_PRELUDE_INVALID;
    } else if (c.pc<0xa097u || c.pc>0xa0c9u ||
        !matches(b,0xa097,s->prelude,sizeof s->prelude))
        return THERON_NATIVE_SCENE_PRELUDE_INVALID;
#define REQUIRE(x) do { if (!(x)) return THERON_NATIVE_SCENE_PRELUDE_INVALID; } while (0)
    uint16_t op_pc=in_mapper ? (uint16_t)(0x44fbu+c.pc-s->mapper_pc) : c.pc;
    switch (op_pc) {
    case 0xa097: case 0xa099: case 0xa09a: case 0xa09c: case 0xa09d:
    case 0xa09f: case 0xa0a1:
        if (c.pc==0xa097 || c.pc==0xa09a || c.pc==0xa09d) {
            REQUIRE(rd(b,(uint16_t)(0x2000u| (c.pc==0xa097 ? 0x40u : c.pc==0xa09a ? 0x41u : 0x3fu)),&v));
            if (c.pc==0xa097) { c.a=v; nz(&c,v); } else adc(&c,v);
            c.pc+=2; n=4;
        } else if (c.pc==0xa099 || c.pc==0xa09c) {
            c.p&=(uint8_t)~1u; ++c.pc; n=2;
        } else if (c.pc==0xa09f) {
            c.a&=1u; nz(&c,c.a); c.pc+=2; n=2;
        } else {
            REQUIRE(wr(b,0x2028,c.a)); c.pc+=2; n=4;
        }
        break;
    case 0xa0a3:
        REQUIRE(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned i=0;i<6;i++) {
            REQUIRE(rd(b,(uint16_t)(0x411du+(i&1u)),&v));
            REQUIRE(wr(b,(uint16_t)(0x270fu+i),v));
        }
        REQUIRE(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        c.pc=0xa0aa; n=53; break;
    case 0xa0aa: c.a=0xdf; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa0ac: case 0xa0af: case 0xa0b2: case 0xa0b5: case 0xa0b8: case 0xa0bb:
        REQUIRE(wr(b,(uint16_t)(0x2715u+(c.pc-0xa0acu)/3u),c.a));
        c.pc+=3; n=5; break;
    case 0xa0be: REQUIRE(wr(b,0x27be,0)); c.pc+=3; n=5; break;
    case 0xa0c1: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xa0c3:
        REQUIRE(push(b,&c,0xa0) && push(b,&c,0xc5)); c.pc=s->mapper_pc; n=7; break;
    case 0x44fb: REQUIRE(push(b,&c,(uint8_t)(c.p|0x10u))); ++c.pc; n=3; break;
    case 0x44fc: REQUIRE(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x44fd: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44fe:
        REQUIRE(rd(b,0x2000,&v)); adc(&c,v); c.pc+=2; n=4; break;
    case 0x4500:
        REQUIRE(theron_v1_scene_cold_bus_set_mpr(b,5,c.a)); c.pc+=2; n=5; break;
    case 0x4502: REQUIRE(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x4503: REQUIRE(pop(b,&c,&c.p)); c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 0x4504:
        REQUIRE(pop(b,&c,&lo) && pop(b,&c,&hi) && lo==0xc5 && hi==0xa0);
        c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7; break;
    case 0xa0c6:
        REQUIRE(push(b,&c,0xa0) && push(b,&c,0xc8));
        c.pc=0xa000; n=7; break;
    default: return THERON_NATIVE_SCENE_PRELUDE_INVALID;
    }
#undef REQUIRE
    (void)hi;
    *cpu=c; *cycles=n;
    return c.pc==0xa000u ? THERON_NATIVE_SCENE_PRELUDE_CALL : THERON_NATIVE_SCENE_PRELUDE_STEP;
}

TheronV1NativeScenePreludeResult theron_v1_native_scene_prelude_tail_step(
    const TheronV1NativeScenePreludeSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[5]!=0x70u ||
        !matches(b,0xa0cb,s->tail,sizeof s->tail))
        return THERON_NATIVE_SCENE_PRELUDE_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t op=0,lo=0,hi=0,v=0;
    uint16_t address=0;
#define NEED(x) do { if (!(x)) return THERON_NATIVE_SCENE_PRELUDE_INVALID; } while (0)
    /* Restrict entry to instruction boundaries. Inline $A000 arguments
     * are data, and branches may never enter an operand. */
    switch (c.pc) {
    case 0xa0cb:
    case 0xa0d3:
    case 0xa0db:
    case 0xa0e3:
    case 0xa0eb:
    case 0xa100:
    case 0xa11b:
    case 0xa13c:
    case 0xa152:
    case 0xa165:
    case 0xa175:
    case 0xa18b:
    case 0xa19e:
        op=0x8e; break;
    case 0xa0ce:
    case 0xa0d6:
    case 0xa0de:
    case 0xa0e6:
    case 0xa0fb:
    case 0xa116:
    case 0xa137:
    case 0xa14d:
    case 0xa160:
    case 0xa170:
    case 0xa186:
    case 0xa199:
        op=0x20; break;
    case 0xa0ee:
    case 0xa103:
    case 0xa11e:
    case 0xa13f:
    case 0xa155:
    case 0xa168:
    case 0xa178:
    case 0xa18e:
    case 0xa1a1:
        op=0x8a; break;
    case 0xa0ef:
    case 0xa104:
    case 0xa11f:
    case 0xa140:
    case 0xa156:
    case 0xa169:
    case 0xa179:
    case 0xa18f:
    case 0xa1a2:
        op=0xd0; break;
    case 0xa0f1:
    case 0xa0f6:
    case 0xa106:
    case 0xa10e:
    case 0xa121:
    case 0xa12c:
    case 0xa142:
    case 0xa158:
    case 0xa16b:
    case 0xa17b:
    case 0xa191:
    case 0xa1a4:
        op=0xa9; break;
    case 0xa0f3:
    case 0xa0f8:
    case 0xa108:
    case 0xa10b:
    case 0xa110:
    case 0xa113:
    case 0xa123:
    case 0xa126:
    case 0xa129:
    case 0xa12e:
    case 0xa131:
    case 0xa134:
    case 0xa144:
    case 0xa147:
    case 0xa14a:
    case 0xa15a:
    case 0xa15d:
    case 0xa16d:
    case 0xa17d:
    case 0xa180:
    case 0xa183:
    case 0xa193:
    case 0xa196:
    case 0xa1a6:
    case 0xa1aa:
    case 0xa1ad:
    case 0xa1b0:
    case 0xa1b4:
        op=0x8d; break;
    case 0xa1a9:
        op=0x62; break;
    case 0xa1b3:
        op=0x3a; break;
    case 0xa1b7:
        op=0x73; break;
    case 0xa1be: op=0x20; break;
    default: return THERON_NATIVE_SCENE_PRELUDE_INVALID;
    }
    size_t i=(size_t)(c.pc-0xa0cbu);
    NEED(s->tail[i]==op);
    switch (op) {
    case 0x8e: case 0x8d:
        lo=s->tail[i+1]; hi=s->tail[i+2];
        address=(uint16_t)(lo|((unsigned)hi<<8));
        NEED(wr(b,address,op==0x8e ? c.x : c.a));
        c.pc+=3; n=5; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xd0:
        lo=s->tail[i+1]; c.pc+=2;
        if (!(c.p&2u)) { c.pc=(uint16_t)(c.pc+(int8_t)lo); n=4; }
        else n=2;
        break;
    case 0xa9: c.a=s->tail[i+1]; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x20:
        if (c.pc==0xa1beu) {
            /* The mapping helper has its own owner. No frame has been
             * pushed at this boundary. */
            *cycles=0;
            return THERON_NATIVE_SCENE_PRELUDE_BOUNDARY;
        }
        NEED(s->tail[i+1]==0 && s->tail[i+2]==0xa0);
        address=(uint16_t)(c.pc+2u);
        NEED(push(b,&c,(uint8_t)(address>>8)) && push(b,&c,(uint8_t)address));
        c.pc=0xa000; n=7; break;
    case 0x62: c.a=0; ++c.pc; n=2; break;
    case 0x3a: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x73: {
        /* TII copies sequentially, including when destination overlaps
         * source. IRQs are sampled only after the whole transfer. */
        uint16_t from=(uint16_t)(s->tail[i+1]|((unsigned)s->tail[i+2]<<8));
        uint16_t to=(uint16_t)(s->tail[i+3]|((unsigned)s->tail[i+4]<<8));
        unsigned len=(unsigned)s->tail[i+5]|((unsigned)s->tail[i+6]<<8);
        NEED(len==0x14u);
        /* HuC6280 block moves save Y/A/X on the live stack, including
         * the writes left behind after the registers are restored. */
        NEED(push(b,&c,c.y) && push(b,&c,c.a) && push(b,&c,c.x));
        for (unsigned j=0;j<len;j++) {
            NEED(rd(b,(uint16_t)(from+j),&v));
            NEED(wr(b,(uint16_t)(to+j),v));
        }
        NEED(pop(b,&c,&c.x) && pop(b,&c,&c.a) && pop(b,&c,&c.y));
        c.pc+=7; n=17u+6u*len; break;
    }
    default: return THERON_NATIVE_SCENE_PRELUDE_INVALID;
    }
#undef NEED
    *cpu=c; *cycles=n;
    return c.pc==0xa000u ? THERON_NATIVE_SCENE_PRELUDE_CALL :
        THERON_NATIVE_SCENE_PRELUDE_STEP;
}
