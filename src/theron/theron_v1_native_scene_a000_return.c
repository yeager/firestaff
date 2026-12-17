#include "theron_v1_native_scene_a000_return.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x41305254)
static const uint8_t helper[]={
    0x18,0x65,0x01,0x85,0x03,0x90,0x02,0xe6,0x02,0xa5,0x02,
    0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,0x6c,0x03,0x20
};
_Static_assert(sizeof helper==22,"return helper size");
bool theron_v1_native_scene_a000_return_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneA000ReturnSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneA000ReturnSource s={.tile_pc=jp ? 0x50f1u : 0x50f6u,
        .helper_pc=jp ? 0x59a3u : 0x59a5u};
    uint8_t expected[]={0x20,0,0,0x29,0xe0,0xaa,0xa9,0x03,0x4c,0,0};
    expected[1]=(uint8_t)s.tile_pc; expected[2]=(uint8_t)(s.tile_pc>>8);
    expected[9]=(uint8_t)s.helper_pc; expected[10]=(uint8_t)(s.helper_pc>>8);
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u+0x10u,s.entry,sizeof s.entry) ||
        !scene_media_copy_user(track,n,md5,base+(s.helper_pc&0x1fffu),s.helper,sizeof s.helper) ||
        memcmp(s.entry,expected,sizeof expected) || memcmp(s.helper,helper,sizeof helper))
        return false;
    s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }

TheronV1NativeA000ReturnResult theron_v1_native_scene_a000_return_step(
    const TheronV1NativeSceneA000ReturnSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[5]!=0x70u ||
        !matches(b,0xa010,s->entry,sizeof s->entry) ||
        !matches(b,s->helper_pc,s->helper,sizeof s->helper))
        return THERON_NATIVE_A000_RETURN_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t v=0,lo=0,hi=0;
    TheronV1NativeA000ReturnResult result=THERON_NATIVE_A000_RETURN_STEP;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_A000_RETURN_INVALID; } while (0)
    if (c.pc>=0xa010u && c.pc<=0xa018u) {
        switch (c.pc) {
        case 0xa010:
            REQ(push(b,&c,0xa0) && push(b,&c,0x12));
            c.pc=s->tile_pc; n=7; result=THERON_NATIVE_A000_RETURN_TILE; break;
        case 0xa013: c.a&=0xe0u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xa015: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xa016: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xa018: c.pc=s->helper_pc; n=4; break;
        default: return THERON_NATIVE_A000_RETURN_INVALID;
        }
    } else {
        int pc=(int)c.pc-(int)s->helper_pc+0x59a3;
        switch (pc) {
        case 0x59a3: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x59a4: {
            REQ(rd(b,0x2001,&v));
            unsigned sum=c.a+v+(c.p&1u);
            uint8_t value=(uint8_t)sum;
            c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
                ((~(c.a^v)&(c.a^value)&0x80u) ? 0x40u : 0u));
            c.a=value; nz(&c,c.a); c.pc+=2; n=4; break;
        }
        case 0x59a6: REQ(wr(b,0x2003,c.a)); c.pc+=2; n=4; break;
        case 0x59a8:
            if (!(c.p&1u)) { c.pc+=4; n=4; } else { c.pc+=2; n=2; }
            break;
        case 0x59aa:
            REQ(rd(b,0x2002,&v)); ++v; REQ(wr(b,0x2002,v));
            nz(&c,v); c.pc+=2; n=6; break;
        case 0x59ac: REQ(rd(b,0x2002,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x59ae: REQ(wr(b,0x2004,c.a)); c.pc+=2; n=4; break;
        case 0x59b0: case 0x59b3:
            REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
        case 0x59b1: case 0x59b4:
            REQ(wr(b,pc==0x59b1 ? 0x2001u : 0x2002u,c.a));
            c.pc+=2; n=4; break;
        case 0x59b6:
            REQ(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7;
            result=THERON_NATIVE_A000_RETURN_DONE; break;
        default: return THERON_NATIVE_A000_RETURN_INVALID;
        }
    }
#undef REQ
    *cpu=c; *cycles=n; return result;
}
