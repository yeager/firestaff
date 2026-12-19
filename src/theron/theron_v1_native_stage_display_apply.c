#include "theron_v1_native_stage_display_apply.h"
#include "theron_v1_scene_media_internal.h"

#define TAG UINT32_C(0x44415050)
typedef struct {
    uint16_t entry,copy,next,third,fourth,table,previous,caller,outer;
} Layout;
static Layout layout(bool jp)
{
    return jp ? (Layout){0x51b3,0x5c77,0x5d0e,0x5d32,0x5ca7,0x5ca2,
                          0x51db,0x50c5,0x5027}
              : (Layout){0x517d,0x5bf5,0x5c8c,0x5cb0,0x5c25,0x5c20,
                          0x51a5,0x509f,0x5020};
}
static void code(Layout l,uint8_t entry[12],uint8_t copy[17])
{
    const uint16_t calls[]={l.copy,l.next,l.third,l.fourth};
    for (unsigned i=0;i<4;i++) {
        entry[3*i]=0x20; entry[3*i+1]=(uint8_t)calls[i];
        entry[3*i+2]=(uint8_t)(calls[i]>>8);
    }
    static const uint8_t template[]={0xa0,4,0x82,0xbd,0,0x5c,0x9d,0x8b,
        0x4f,0xe8,0x88,0xd0,0xf6,0x9c,0xd1,0x4f,0x60};
    memcpy(copy,template,sizeof template); copy[4]=(uint8_t)l.table;
}
static bool media_matches(const uint8_t *track,size_t n,const char *md5,
    size_t base,uint16_t pc,const uint8_t *code,size_t len)
{
    uint8_t buf[32];
    return len<=sizeof buf && scene_media_copy_user(track,n,md5,base+pc,buf,len)
        && !memcmp(buf,code,len);
}
bool theron_v1_native_stage_display_apply_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeStageDisplayApplySource *out)
{
    if (!track || !md5 || !out || !theron_v1_track02_raw_bytes_match_md5(track,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    Layout l=layout(jp); size_t base=jp ? 0x25f800u : 0x260000u;
    uint8_t entry[12],copy[17]; code(l,entry,copy);
    if (!media_matches(track,n,md5,base,l.entry,entry,sizeof entry) ||
        !media_matches(track,n,md5,base,l.copy,copy,sizeof copy)) return false;
    *out=(TheronV1NativeStageDisplayApplySource){jp,TAG}; return true;
}
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t ret)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        lo==(uint8_t)ret && hi==(uint8_t)(ret>>8);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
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
    ++c->sp;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),&lo)) return false;
    ++c->sp;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
bool theron_v1_native_stage_display_apply_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    if (!b || !b->bound || b->mpr[2]!=0x80u || !c) return false;
    Layout l=layout(jp);
    bool main=c->pc==l.entry || c->pc==(uint16_t)(l.entry+3u);
    bool body=c->pc>=l.copy && c->pc<l.copy+17u;
    unsigned depth=body ? 2u : 0u;
    return (main || body) && (!body || frame(b,c->sp,0,(uint16_t)(l.entry+2u))) &&
        frame(b,c->sp,depth,l.previous) && frame(b,c->sp,depth+4u,l.caller) &&
        frame(b,c->sp,depth+6u,l.outer);
}
TheronV1NativeStageDisplayApplyResult theron_v1_native_stage_display_apply_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!theron_v1_native_stage_display_apply_owns(b,cpu,jp) ||
        !cpu || !cycles || (cpu->p&0x28u)) return THERON_STAGE_DISPLAY_APPLY_INVALID;
    Layout l=layout(jp); uint8_t entry[12],copy[17]; code(l,entry,copy);
    if (!matches(b,l.entry,entry,sizeof entry) || !matches(b,l.copy,copy,sizeof copy))
        return THERON_STAGE_DISPLAY_APPLY_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool main=c.pc==l.entry || c.pc==(uint16_t)(l.entry+3u);
    bool body=c.pc>=l.copy && c.pc<l.copy+sizeof copy;
    unsigned depth=body ? 2u : 0u;
    if ((!main && !body) ||
        (body && !frame(b,c.sp,0,(uint16_t)(l.entry+2u))) ||
        !frame(b,c.sp,depth,l.previous) ||
        !frame(b,c.sp,depth+4u,l.caller) || !frame(b,c.sp,depth+6u,l.outer))
        return THERON_STAGE_DISPLAY_APPLY_INVALID;
    unsigned n=0; uint8_t v;
    TheronV1NativeStageDisplayApplyResult result=THERON_STAGE_DISPLAY_APPLY_STEP;
#define REQUIRE(x) do { if (!(x)) return THERON_STAGE_DISPLAY_APPLY_INVALID; } while (0)
    if (main) {
        if (c.pc==l.entry) { REQUIRE(call(b,&c,l.copy)); n=7; }
        else { REQUIRE(call(b,&c,l.next)); n=7; result=THERON_STAGE_DISPLAY_APPLY_CALL; }
    } else switch (c.pc-l.copy) {
    case 0: c.y=4; nz(&c,c.y); c.pc+=2; n=2; break;
    case 2: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags */
    case 3:
        REQUIRE(theron_v1_scene_cold_bus_read(b,(uint16_t)(l.table+c.x),&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 6:
        REQUIRE(theron_v1_scene_cold_bus_write(b,(uint16_t)(0x4f8bu+c.x),c.a));
        c.pc+=3; n=5; break;
    case 9: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 10: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 11:
        c.pc=(uint16_t)((c.p&2u) ? c.pc+2u : l.copy+3u);
        n=(c.p&2u) ? 2u : 4u; break;
    case 13:
        REQUIRE(theron_v1_scene_cold_bus_write(b,0x4fd1,0)); c.pc+=3; n=5; break;
    case 16: REQUIRE(rts(b,&c)); n=7; break;
    default: return THERON_STAGE_DISPLAY_APPLY_INVALID;
    }
#undef REQUIRE
    (void)v;
    *cpu=c; *cycles=n; return result;
}
TheronV1NativeStageDisplayApplyResult theron_v1_native_stage_display_apply_step(
    const TheronV1NativeStageDisplayApplySource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG) return THERON_STAGE_DISPLAY_APPLY_INVALID;
    return theron_v1_native_stage_display_apply_mapped_step(s->jp,b,cpu,cycles);
}
