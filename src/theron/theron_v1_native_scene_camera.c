#include "theron_v1_native_scene_camera.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x43414d4e)
static const uint8_t transform[]={
    0x85,0x31,0x86,0x32,0x84,0x33,0xa5,0x2f,0x44,0x18,0xa5,0x31,
    0x1a,0x29,0x03,0x85,0x31,0xa5,0x30,0x44,0x0d,0xa6,0x32,0xa4,0x33,0x60
};
static const uint8_t adjacent[]={
    0xa4,0x31,0x48,0xbe,0x84,0x50,0xf0,0x0a,0x10,0x03,0x49,0xff,
    0x1a,0x18,0x65,0x32,0x85,0x32,0x68,0xbe,0x88,0x50,0xf0,0x0a,
    0x10,0x03,0x49,0xff,0x1a,0x18,0x65,0x33,0x85,0x33,0x60
};
static const uint8_t directions[]={0,1,0,0xff,0xff,0,1,0};
bool theron_v1_native_scene_camera_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneCameraSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    size_t base=jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneCameraSource s={.transform_pc=jp ? 0x506au : 0x506fu};
    uint8_t expected[sizeof adjacent];
    memcpy(expected,adjacent,sizeof expected);
    if (us) { expected[4]=0x89; expected[20]=0x8d; }
    if (!scene_media_copy_user(track,n,md5,base+(s.transform_pc&0x1fffu),
            s.transform,sizeof s.transform) ||
        !scene_media_copy_user(track,n,md5,base+((s.transform_pc+26u)&0x1fffu),
            s.directions,sizeof s.directions) ||
        !scene_media_copy_user(track,n,md5,base+((s.transform_pc+34u)&0x1fffu),
            s.adjacent,sizeof s.adjacent) ||
        memcmp(s.transform,transform,sizeof transform) ||
        memcmp(s.directions,directions,sizeof directions) ||
        memcmp(s.adjacent,expected,sizeof expected)) return false;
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
static void add(TheronV1ColdCpu *c,uint8_t v)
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
TheronV1NativeSceneCameraResult theron_v1_native_scene_camera_step_at(
    const TheronV1NativeSceneCameraSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,uint16_t return_pc)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u ||
        (return_pc!=0xa010u && return_pc!=(s->transform_pc==0x506au ? 0xb01eu : 0xb0a1u)) ||
        !matches(b,s->transform_pc,s->transform,sizeof s->transform) ||
        !matches(b,(uint16_t)(s->transform_pc+26u),s->directions,sizeof s->directions) ||
        !matches(b,(uint16_t)(s->transform_pc+34u),s->adjacent,sizeof s->adjacent))
        return THERON_NATIVE_SCENE_CAMERA_INVALID;
    TheronV1ColdCpu c=*cpu;
    int offset=(int)s->transform_pc-0x506a;
    int pc=(int)c.pc-offset;
    uint8_t v,lo,hi;
    unsigned n=0;
    bool returned=false;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_SCENE_CAMERA_INVALID; } while (0)
#define ZR(z,d) do { REQ(rd(b,(uint16_t)(0x2000u|(z)),&(d))); nz(&c,(d)); } while (0)
    switch (pc) {
    case 0x506a: REQ(wr(b,0x2031,c.a)); c.pc+=2; n=4; break;
    case 0x506c: REQ(wr(b,0x2032,c.x)); c.pc+=2; n=4; break;
    case 0x506e: REQ(wr(b,0x2033,c.y)); c.pc+=2; n=4; break;
    case 0x5070: ZR(0x2f,c.a); c.pc+=2; n=4; break;
    case 0x5072: case 0x507d: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(0x508cu+offset); n=8; break;
    }
    case 0x5074: ZR(0x31,c.a); c.pc+=2; n=4; break;
    case 0x5076: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5077: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5079: REQ(wr(b,0x2031,c.a)); c.pc+=2; n=4; break;
    case 0x507b: ZR(0x30,c.a); c.pc+=2; n=4; break;
    case 0x507f: ZR(0x32,c.x); c.pc+=2; n=4; break;
    case 0x5081: ZR(0x33,c.y); c.pc+=2; n=4; break;
    case 0x5083:
        REQ(pop(b,&c,&lo) && pop(b,&c,&hi) &&
            lo==(uint8_t)(return_pc-1u) && hi==(uint8_t)((return_pc-1u)>>8));
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; returned=true; break;
    case 0x508c: ZR(0x31,c.y); c.pc++; c.pc++; n=4; break;
    case 0x508e: REQ(push(b,&c,c.a)); ++c.pc; n=3; break;
    case 0x508f: case 0x509f:
        REQ(c.y<4u && rd(b,(uint16_t)((pc==0x508f ? 0x5084 : 0x5088)+offset+c.y),&c.x));
        nz(&c,c.x); c.pc+=3; n=5; break;
    case 0x5092: case 0x50a2:
        c.pc=(uint16_t)((c.p&2u) ? (unsigned)((pc==0x5092 ? 0x509e : 0x50ae)+offset) : c.pc+2u);
        n=(c.p&2u) ? 4u : 2u; break;
    case 0x5094: case 0x50a4:
        c.pc=(uint16_t)((c.p&0x80u) ? c.pc+2u : (unsigned)((pc==0x5094 ? 0x5099 : 0x50a9)+offset));
        n=(c.p&0x80u) ? 2u : 4u; break;
    case 0x5096: case 0x50a6: c.a^=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5098: case 0x50a8: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5099: case 0x50a9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x509a: case 0x50aa:
        REQ(rd(b,pc==0x509a ? 0x2032 : 0x2033,&v)); add(&c,v); c.pc+=2; n=4; break;
    case 0x509c: case 0x50ac:
        REQ(wr(b,pc==0x509c ? 0x2032 : 0x2033,c.a)); c.pc+=2; n=4; break;
    case 0x509e: REQ(pop(b,&c,&c.a)); nz(&c,c.a); ++c.pc; n=4; break;
    case 0x50ae:
        REQ(pop(b,&c,&lo) && pop(b,&c,&hi) && hi==(uint8_t)((0x5073+offset)>>8) &&
            (lo==(uint8_t)(0x5073+offset) || lo==(uint8_t)(0x507e + offset)));
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return THERON_NATIVE_SCENE_CAMERA_INVALID;
    }
#undef ZR
#undef REQ
    *cpu=c; *cycles=n;
    return returned ? THERON_NATIVE_SCENE_CAMERA_RETURN : THERON_NATIVE_SCENE_CAMERA_STEP;
}

TheronV1NativeSceneCameraResult theron_v1_native_scene_camera_step(
    const TheronV1NativeSceneCameraSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{ return theron_v1_native_scene_camera_step_at(s,b,cpu,cycles,0xa010u); }
