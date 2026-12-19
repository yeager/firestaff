#include "theron_v1_native_stage_display_wait.h"
#include "theron_v1_scene_media_internal.h"

#define TAG UINT32_C(0x44574149)
typedef struct {
    uint16_t main,helper,on,off,follow,caller,previous,outer,root;
} Layout;
static Layout layout(bool jp)
{
    return jp ? (Layout){0x5d0e,0x5c88,0x5ca7,0x5cae,0x5d21,
                          0x51b8,0x51db,0x50c5,0x5027}
              : (Layout){0x5c8c,0x5c06,0x5c25,0x5c2c,0x5c9f,
                          0x5182,0x51a5,0x509f,0x5020};
}
static void code(Layout l,uint8_t main[11],uint8_t helper[26])
{
    const uint8_t m[]={0x20,0,0,0xf0,0x03,0x20,0,0,0x20,0x63,0xe0};
    const uint8_t h[]={0xce,0xd1,0x4f,0xf0,0x01,0x60,0xad,0xd2,0x4f,
        0x49,0x01,0x8d,0xd2,0x4f,0xf0,0x05,0x20,0,0,0x62,0x60,
        0x20,0,0,0x62,0x60};
    memcpy(main,m,sizeof m); memcpy(helper,h,sizeof h);
    main[1]=(uint8_t)l.helper; main[2]=(uint8_t)(l.helper>>8);
    main[6]=(uint8_t)l.follow; main[7]=(uint8_t)(l.follow>>8);
    helper[17]=(uint8_t)l.on; helper[18]=(uint8_t)(l.on>>8);
    helper[22]=(uint8_t)l.off; helper[23]=(uint8_t)(l.off>>8);
}
static bool media_matches(const uint8_t *track,size_t n,const char *md5,
    size_t base,uint16_t pc,const uint8_t *code,size_t len)
{
    uint8_t buf[32];
    return len<=sizeof buf && scene_media_copy_user(track,n,md5,base+pc,buf,len)
        && !memcmp(buf,code,len);
}
bool theron_v1_native_stage_display_wait_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeStageDisplayWaitSource *out)
{
    if (!track || !md5 || !out || !theron_v1_track02_raw_bytes_match_md5(track,n,md5))
        return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    Layout l=layout(jp); size_t base=jp ? 0x25f800u : 0x260000u;
    uint8_t main[11],helper[26]; code(l,main,helper);
    if (!media_matches(track,n,md5,base,l.main,main,sizeof main) ||
        !media_matches(track,n,md5,base,l.helper,helper,sizeof helper)) return false;
    *out=(TheronV1NativeStageDisplayWaitSource){jp,TAG}; return true;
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
    uint8_t lo,hi; ++c->sp;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),&lo)) return false;
    ++c->sp;
    if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),&hi)) return false;
    c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
bool theron_v1_native_stage_display_wait_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    if (!b || !b->bound || b->mpr[2]!=0x80u || !c) return false;
    Layout l=layout(jp);
    bool main=c->pc>=l.main && c->pc<l.main+11u;
    bool helper=c->pc>=l.helper && c->pc<l.helper+26u;
    unsigned depth=helper ? 2u : 0u;
    return (main || helper) && (!helper || frame(b,c->sp,0,(uint16_t)(l.main+2u))) &&
        frame(b,c->sp,depth,l.caller) && frame(b,c->sp,depth+2u,l.previous) &&
        frame(b,c->sp,depth+6u,l.outer) && frame(b,c->sp,depth+8u,l.root);
}
TheronV1NativeStageDisplayWaitResult theron_v1_native_stage_display_wait_mapped_step(
    bool jp,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!theron_v1_native_stage_display_wait_owns(b,cpu,jp) ||
        !cpu || !cycles || (cpu->p&0x28u)) return THERON_STAGE_DISPLAY_WAIT_INVALID;
    Layout l=layout(jp); uint8_t main[11],helper[26]; code(l,main,helper);
    if (!matches(b,l.main,main,sizeof main) || !matches(b,l.helper,helper,sizeof helper))
        return THERON_STAGE_DISPLAY_WAIT_INVALID;
    TheronV1ColdCpu c=*cpu;
    bool in_main=c.pc>=l.main && c.pc<l.main+sizeof main;
    bool in_helper=c.pc>=l.helper && c.pc<l.helper+sizeof helper;
    unsigned depth=in_helper ? 2u : 0u;
    if ((!in_main && !in_helper) ||
        (in_helper && !frame(b,c.sp,0,(uint16_t)(l.main+2u))) ||
        !frame(b,c.sp,depth,l.caller) || !frame(b,c.sp,depth+2u,l.previous) ||
        !frame(b,c.sp,depth+6u,l.outer) || !frame(b,c.sp,depth+8u,l.root))
        return THERON_STAGE_DISPLAY_WAIT_INVALID;
    unsigned n=0; uint8_t v;
    TheronV1NativeStageDisplayWaitResult result=THERON_STAGE_DISPLAY_WAIT_STEP;
#define REQUIRE(x) do { if (!(x)) return THERON_STAGE_DISPLAY_WAIT_INVALID; } while (0)
#define READ(addr,dst) REQUIRE(theron_v1_scene_cold_bus_read(b,(addr),&(dst)))
#define WRITE(addr,val) REQUIRE(theron_v1_scene_cold_bus_write(b,(addr),(val)))
    if (in_main) switch (c.pc-l.main) {
    case 0: REQUIRE(call(b,&c,l.helper)); n=7; break;
    case 3: c.pc+=(c.p&2u) ? 5u : 2u; n=(c.p&2u) ? 4u : 2u; break;
    case 5: REQUIRE(call(b,&c,l.follow)); n=7; result=THERON_STAGE_DISPLAY_WAIT_CALL; break;
    case 8: REQUIRE(call(b,&c,0xe063)); n=7; result=THERON_STAGE_DISPLAY_WAIT_CALL; break;
    default: return THERON_STAGE_DISPLAY_WAIT_INVALID;
    } else switch (c.pc-l.helper) {
    case 0: READ(0x4fd1,v); --v; WRITE(0x4fd1,v); nz(&c,v); c.pc+=3; n=7; break;
    case 3: c.pc+=(c.p&2u) ? 3u : 2u; n=(c.p&2u) ? 4u : 2u; break;
    case 5: REQUIRE(rts(b,&c)); n=7; break;
    case 6: READ(0x4fd2,c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 9: c.a^=1u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 11: WRITE(0x4fd2,c.a); c.pc+=3; n=5; break;
    case 14: c.pc+=(c.p&2u) ? 7u : 2u; n=(c.p&2u) ? 4u : 2u; break;
    case 16: REQUIRE(call(b,&c,l.on)); n=7; result=THERON_STAGE_DISPLAY_WAIT_CALL; break;
    case 21: REQUIRE(call(b,&c,l.off)); n=7; result=THERON_STAGE_DISPLAY_WAIT_CALL; break;
    default: return THERON_STAGE_DISPLAY_WAIT_INVALID;
    }
#undef WRITE
#undef READ
#undef REQUIRE
    *cpu=c; *cycles=n; return result;
}
TheronV1NativeStageDisplayWaitResult theron_v1_native_stage_display_wait_step(
    const TheronV1NativeStageDisplayWaitSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG) return THERON_STAGE_DISPLAY_WAIT_INVALID;
    return theron_v1_native_stage_display_wait_mapped_step(s->jp,b,cpu,cycles);
}
