#include "theron_v1_native_scene_a000.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x4130304e)
static const uint8_t helper[]={
    0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,0xa6,
    0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,
    0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20
};
bool theron_v1_native_scene_a000_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneA000Source *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneA000Source s={.helper_pc=jp ? 0x5981u : 0x5983u,
        .camera_pc=jp ? 0x506au : 0x506fu};
    uint8_t entry[]={0x20,0,0,0x86,0x2f,0x84,0x30,0xa6,0x40,0xa4,0x41,
        0xa5,0x3f,0x20,0,0,0x20,0,0,0x29,0xe0,0xaa,0xa9,0x03,0x4c,0,0};
    uint16_t tile=jp ? 0x50f1u : 0x50f6u,ret=jp ? 0x59a3u : 0x59a5u;
    entry[1]=(uint8_t)s.helper_pc; entry[2]=(uint8_t)(s.helper_pc>>8);
    entry[14]=(uint8_t)s.camera_pc; entry[15]=(uint8_t)(s.camera_pc>>8);
    entry[17]=(uint8_t)tile; entry[18]=(uint8_t)(tile>>8);
    entry[25]=(uint8_t)ret; entry[26]=(uint8_t)(ret>>8);
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u,s.entry,sizeof s.entry) ||
        !scene_media_copy_user(track,n,md5,base+(s.helper_pc&0x1fffu),
            s.inline_helper,sizeof s.inline_helper) ||
        memcmp(s.entry,entry,sizeof entry) ||
        memcmp(s.inline_helper,helper,sizeof helper)) return false;
    s.tag=TAG; *out=s; return true;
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
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool matches(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++) {
        uint8_t v;
        if (!rd(b,(uint16_t)(a+i),&v) || v!=p[i]) return false;
    }
    return true;
}
static bool indirect_y(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
        rd(b,(uint16_t)((((unsigned)hi<<8)|lo)+y),v);
}
TheronV1NativeSceneA000Result theron_v1_native_scene_a000_step(
    const TheronV1NativeSceneA000Source *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u || b->mpr[5]!=0x70u ||
        !matches(b,0xa000,s->entry,sizeof s->entry) ||
        !matches(b,s->helper_pc,s->inline_helper,sizeof s->inline_helper))
        return THERON_NATIVE_SCENE_A000_INVALID;
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi,v;
    unsigned n=0;
    bool in_helper=c.pc>=s->helper_pc && c.pc<s->helper_pc+sizeof helper;
    uint16_t op=in_helper ? (uint16_t)(0x5981u+c.pc-s->helper_pc) : c.pc;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_SCENE_A000_INVALID; } while (0)
    switch (op) {
    case 0xa000:
        REQ(rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) &&
            rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi));
        /* Return addresses of the thirteen JSR $A000 instructions in the
         * authenticated $A097..$A1A7 scene setup. The helper uses this
         * frame to read the two inline arguments. */
        {
            static const uint16_t returns[]={0xa0c8,0xa0d0,0xa0d8,0xa0e0,
                0xa0e8,0xa0fd,0xa118,0xa139,0xa14f,0xa162,0xa172,0xa188,0xa19b};
            uint16_t address=(uint16_t)(lo|((unsigned)hi<<8));
            bool valid=false;
            for (size_t i=0;i<sizeof returns/sizeof returns[0];i++)
                if (returns[i]==address) valid=true;
            REQ(valid);
        }
        REQ(push(b,&c,0xa0) && push(b,&c,0x02));
        c.pc=s->helper_pc; n=7; break;
    case 0x5981: REQ(pop(b,&c,&c.x)); nz(&c,c.x); ++c.pc; n=4; break;
    case 0x5982: REQ(pop(b,&c,&c.y)); nz(&c,c.y); ++c.pc; n=4; break;
    case 0x5983: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x5984: c.pc+=(c.p&2u) ? 2u : 3u; n=(c.p&2u) ? 2u : 4u; break;
    case 0x5986: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5987: REQ(wr(b,0x2003,c.x)); c.pc+=2; n=4; break;
    case 0x5989: REQ(wr(b,0x2004,c.y)); c.pc+=2; n=4; break;
    case 0x598b: REQ(rd(b,0x2001,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0x598d: REQ(rd(b,0x2002,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x598f: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x5990: REQ(wr(b,0x2001,c.a)); c.pc+=2; n=4; break;
    case 0x5992: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x5993: REQ(wr(b,0x2002,c.a)); c.pc+=2; n=4; break;
    case 0x5995: REQ(push(b,&c,c.y)); ++c.pc; n=3; break;
    case 0x5996: REQ(push(b,&c,c.x)); ++c.pc; n=3; break;
    case 0x5997: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x5999: REQ(indirect_y(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x599b: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x599c: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x599d: REQ(indirect_y(b,c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x599f: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x59a0:
        REQ(rd(b,0x2003,&lo) && rd(b,0x2004,&hi));
        c.pc=(uint16_t)(lo|((unsigned)hi<<8)); REQ(c.pc==0xa003u); n=7; break;
    case 0xa003: REQ(wr(b,0x202f,c.x)); c.pc+=2; n=4; break;
    case 0xa005: REQ(wr(b,0x2030,c.y)); c.pc+=2; n=4; break;
    case 0xa007: REQ(rd(b,0x2040,&c.x)); nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xa009: REQ(rd(b,0x2041,&c.y)); nz(&c,c.y); c.pc+=2; n=4; break;
    case 0xa00b: REQ(rd(b,0x203f,&c.a)); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xa00d:
        REQ(push(b,&c,0xa0) && push(b,&c,0x0f));
        c.pc=s->camera_pc; n=7; break;
    case 0xa010:
        REQ(push(b,&c,0xa0) && push(b,&c,0x12));
        c.pc=(uint16_t)(s->camera_pc+0x87u); n=7; break;
    default: return THERON_NATIVE_SCENE_A000_INVALID;
    }
#undef REQ
    (void)v;
    *cpu=c; *cycles=n;
    if (c.pc==s->camera_pc) return THERON_NATIVE_SCENE_A000_CALL;
    if (c.pc==s->camera_pc+0x87u) return THERON_NATIVE_SCENE_A000_TILE_CALL;
    return THERON_NATIVE_SCENE_A000_STEP;
}
