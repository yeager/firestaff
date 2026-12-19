#include "theron_v1_native_stage_display_toggle.h"
#include "theron_v1_scene_media_internal.h"

#define TAG UINT32_C(0x44544f47)
typedef struct {
    uint16_t on,off,gfx,scale,field,on_ret,off_ret,helper,caller,previous,outer,root;
} Layout;
static Layout layout(bool jp)
{
    return jp ? (Layout){0x5ca7,0x5cae,0x53e8,0x5237,0x5ca6,0x5c9a,0x5c9f,
                          0x5d10,0x51b8,0x51db,0x50c5,0x5027}
              : (Layout){0x5c25,0x5c2c,0x536e,0x51f9,0x5c24,0x5c18,0x5c1d,
                          0x5c8e,0x5182,0x51a5,0x509f,0x5020};
}
/* $53E8/$536E through the first nested scale call. */
static const uint8_t graphics[]={
    0xad,0xb8,0x4f,0x0a,0xaa,0xad,0xd5,0x4f,0x9d,0xb9,0x4f,0xe8,
    0xad,0xd6,0x4f,0x9d,0xb9,0x4f,0xee,0xb8,0x4f,0xda,0x64,0x0e,
    0x64,0x0f,0xae,0x8e,0x4f,
    0x18,0xa5,0x0e,0x6d,0x8d,0x4f,0x85,0x0e,0x90,0x02,0xe6,0x0f,
    0xca,0xd0,0xf1,0x06,0x0e,0x26,0x0f,0xfa,
    0x18,0xa5,0x0e,0x6d,0xd5,0x4f,0x85,0x0e,0xa5,0x0f,0x6d,0xd6,
    0x4f,0x85,0x0f,0xa5,0x0f,0xc9,0xdf,0x90,0x06,0xd0,0x04,0xa5,
    0x0e,0xc9,0xf0,0x90,0x08,0x9e,0xb9,0x4f,0xca,0x9e,0xb9,0x4f,
    0x60,0x20,0,0
};
_Static_assert(sizeof graphics==89,"graphics length");
static void toggle_code(Layout l,uint8_t out[15])
{
    const uint8_t t[]={0xa9,0xf0,0x8d,0,0,0x80,0x05,0xa9,0xef,0x8d,0,0,
        0x20,0,0};
    memcpy(out,t,sizeof t);
    out[3]=out[10]=(uint8_t)l.field; out[4]=out[11]=(uint8_t)(l.field>>8);
    out[13]=(uint8_t)l.gfx; out[14]=(uint8_t)(l.gfx>>8);
}
static void gfx_code(Layout l,uint8_t out[sizeof graphics])
{
    memcpy(out,graphics,sizeof graphics);
    out[87]=(uint8_t)l.scale; out[88]=(uint8_t)(l.scale>>8);
}
static bool media_matches(const uint8_t *track,size_t n,const char *md5,
    size_t base,uint16_t pc,const uint8_t *code,size_t len)
{
    uint8_t buf[sizeof graphics];
    return len<=sizeof buf && scene_media_copy_user(track,n,md5,base+pc,buf,len)
        && !memcmp(buf,code,len);
}
bool theron_v1_native_stage_display_toggle_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeStageDisplayToggleSource *out)
{
    if (!track || !md5 || !out || !theron_v1_track02_raw_bytes_match_md5(track,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    Layout l=layout(jp); size_t base=jp ? 0x25f800u : 0x260000u;
    uint8_t toggle[15],gfx[sizeof graphics];
    toggle_code(l,toggle); gfx_code(l,gfx);
    if (!media_matches(track,n,md5,base,l.on,toggle,sizeof toggle) ||
        !media_matches(track,n,md5,base,l.gfx,gfx,sizeof gfx)) return false;
    *out=(TheronV1NativeStageDisplayToggleSource){jp,TAG}; return true;
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    /* Both windows are in the mapped CD bank. Preserve byte validity while
     * comparing the contiguous code without a bus read for every byte. */
    if (!b || !b->bound || !p || a<0x4000u || a>=0x6000u || b->mpr[2]!=0x80u ||
        n>0x6000u-a) return false;
    size_t index=(0x80u-0x68u)*8192u+(a&0x1fffu);
    if (b->validity) {
        const uint8_t *known=b->validity->cd_known;
        size_t pos=index,end=index+n;
        while (pos<end && (pos&7u)) {
            if (!(known[pos>>3]&(1u<<(pos&7u)))) return false;
            ++pos;
        }
        while (end-pos>=8u) {
            if (known[pos>>3]!=0xffu) return false;
            pos+=8u;
        }
        while (pos<end) {
            if (!(known[pos>>3]&(1u<<(pos&7u)))) return false;
            ++pos;
        }
    }
    return !memcmp(b->storage.cd_ram+index,p,n);
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
static bool parent(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned d,Layout l)
{
    return (frame(b,sp,d,l.on_ret) || frame(b,sp,d,l.off_ret)) &&
        frame(b,sp,d+2u,l.helper) && frame(b,sp,d+4u,l.caller) &&
        frame(b,sp,d+6u,l.previous) && frame(b,sp,d+10u,l.outer) &&
        frame(b,sp,d+12u,l.root);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t dest)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=dest; return true;
}
static bool rts(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t lo,hi;
    if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void compare(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u)); nz(c,(uint8_t)(c->a-v)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t a=c->a; unsigned sum=a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(a^v)&(a^r)&0x80u) ? 0x40u : 0u)); c->a=r; nz(c,r);
}
bool theron_v1_native_stage_display_toggle_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    if (!b || !b->bound || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 || !c) return false;
    Layout l=layout(jp);
    if (c->pc>=l.on && c->pc<l.on+15u) return parent(b,c->sp,0,l);
    if (c->pc>=l.gfx && c->pc<=l.gfx+86u) {
        unsigned off=c->pc-l.gfx, saved=off>=22u && off<=48u ? 1u : 0u;
        return frame(b,c->sp,saved,(uint16_t)(l.on+14u)) && parent(b,c->sp,saved+2u,l);
    }
    return false;
}
TheronV1NativeStageDisplayToggleResult theron_v1_native_stage_display_toggle_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!theron_v1_native_stage_display_toggle_owns(b,cpu,jp) ||
        !cpu || !cycles || (cpu->p&0x28u))
        return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    Layout l=layout(jp);
    uint8_t toggle[15],gfx[sizeof graphics]; toggle_code(l,toggle); gfx_code(l,gfx);
    if (!matches(b,l.on,toggle,sizeof toggle) || !matches(b,l.gfx,gfx,sizeof gfx))
        return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool in_toggle=c.pc>=l.on && c.pc<l.on+sizeof toggle;
    bool in_gfx=c.pc>=l.gfx && c.pc<=l.gfx+86u;
    unsigned off=(uint16_t)(c.pc-(in_toggle ? l.on : l.gfx));
    if (in_toggle) {
        if (!parent(b,c.sp,0,l)) return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    } else if (in_gfx) {
        unsigned saved=off>=22u && off<=48u ? 1u : 0u;
        if (!frame(b,c.sp,saved,(uint16_t)(l.on+14u)) ||
            !parent(b,c.sp,saved+2u,l)) return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    } else return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    unsigned n=0; uint8_t v;
    TheronV1NativeStageDisplayToggleResult result=THERON_STAGE_DISPLAY_TOGGLE_STEP;
#define REQ(x) do { if (!(x)) return THERON_STAGE_DISPLAY_TOGGLE_INVALID; } while (0)
#define R(a,d) REQ(theron_v1_scene_cold_bus_read(b,(a),&(d)))
#define W(a,v) REQ(theron_v1_scene_cold_bus_write(b,(a),(v)))
    if (in_toggle) switch (off) {
    case 0: c.a=0xf0; nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: case 9: W(l.field,c.a); c.pc+=3; n=5; break;
    case 5: c.pc+=7; n=4; break;
    case 7: c.a=0xef; nz(&c,c.a); c.pc+=2; n=2; break;
    case 12: REQ(call(b,&c,l.gfx)); n=7; break;
    default: return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    } else switch (off) {
    case 0: case 5: case 12:
        R(off==0 ? 0x4fb8 : off==5 ? 0x4fd5 : 0x4fd6,c.a);
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 3: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 4: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 8: case 15: W((uint16_t)(0x4fb9u+c.x),c.a); c.pc+=3; n=5; break;
    case 11: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 18: R(0x4fb8,v); ++v; W(0x4fb8,v); nz(&c,v); c.pc+=3; n=7; break;
    case 21: REQ(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 22: case 24: W(off==22 ? 0x200e : 0x200f,0); c.pc+=2; n=4; break;
    case 26: R(0x4f8e,c.x); nz(&c,c.x); c.pc+=3; n=5; break;
    case 29: case 49: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 30: case 50: case 64: case 72:
        R(0x200e,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 57: R(0x200f,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 32: case 52: case 59:
        R(off==32 ? 0x4f8d : off==52 ? 0x4fd5 : 0x4fd6,v);
        adc(&c,v); c.pc+=3; n=5; break;
    case 35: case 55: W(0x200e,c.a); c.pc+=2; n=4; break;
    case 62: W(0x200f,c.a); c.pc+=2; n=4; break;
    case 37: c.pc=(uint16_t)(l.gfx+((c.p&1u) ? 39u : 41u));
        n=(c.p&1u) ? 2 : 4; break;
    case 39: R(0x200f,v); ++v; W(0x200f,v); nz(&c,v); c.pc+=2; n=6; break;
    case 41: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 42: c.pc=(uint16_t)(l.gfx+((c.p&2u) ? 44u : 29u));
        n=(c.p&2u) ? 2 : 4; break;
    case 44: case 46: {
        uint16_t a=(uint16_t)(0x200eu+(off==46u));
        R(a,v); uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v>>7));
        v=(uint8_t)((v<<1)|(off==46u ? carry : 0u));
        W(a,v); nz(&c,v); c.pc+=2; n=6; break;
    }
    case 48: { uint8_t x; REQ(pop(b,&c,&x)); c.x=x; nz(&c,c.x); ++c.pc; n=4; break; }
    case 66: case 74: compare(&c,off==66 ? 0xdf : 0xf0); c.pc+=2; n=2; break;
    case 68: case 76: {
        bool take=!(c.p&1u);
        c.pc=(uint16_t)(l.gfx+(take ? (off==68 ? 76u : 86u) : off+2u));
        n=take ? 4 : 2; break;
    }
    case 70: c.pc=(uint16_t)(l.gfx+((c.p&2u) ? 72u : 76u));
        n=(c.p&2u) ? 2 : 4; break;
    case 78: case 82: W((uint16_t)(0x4fb9u+c.x),0); c.pc+=3; n=5; break;
    case 81: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 85: REQ(rts(b,&c)); n=7; result=THERON_STAGE_DISPLAY_TOGGLE_RETURN; break;
    case 86: REQ(call(b,&c,l.scale)); n=7; result=THERON_STAGE_DISPLAY_TOGGLE_CALL; break;
    default: return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    }
#undef W
#undef R
#undef REQ
    *cpu=c; *cycles=n; return result;
}
TheronV1NativeStageDisplayToggleResult theron_v1_native_stage_display_toggle_step(
    const TheronV1NativeStageDisplayToggleSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG) return THERON_STAGE_DISPLAY_TOGGLE_INVALID;
    return theron_v1_native_stage_display_toggle_mapped_step(s->jp,b,cpu,cycles);
}
