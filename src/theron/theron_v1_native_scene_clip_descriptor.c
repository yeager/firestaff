#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_scene_descriptor.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x43444531)
bool theron_v1_native_scene_clip_descriptor_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneClipDescriptorSource *out)
{
    TheronV1SceneDescriptorSource verified;
    if (!out || !theron_v1_scene_descriptor_source_read(track,n,md5,&verified))
        return false;
    size_t base=(verified.jp ? 0x81800u : 0x82000u)+8192u+0x247u;
    TheronV1NativeSceneClipDescriptorSource s={.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base,s.code,sizeof s.code)) return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t zp,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,(uint16_t)(0x2000u|zp),&lo) &&
        rd(b,(uint16_t)(0x2000u|(uint8_t)(zp+1u)),&hi) &&
        rd(b,(uint16_t)((lo|((unsigned)hi<<8))+y),v);
}
TheronV1NativeClipDescriptorResult theron_v1_native_scene_clip_descriptor_step(
    const TheronV1NativeSceneClipDescriptorSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68 || b->mpr[6]!=0x69)
        return THERON_NATIVE_CLIP_DESCRIPTOR_INVALID;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_CLIP_DESCRIPTOR_INVALID; } while (0)
    for (unsigned i=0;i<sizeof s->code;++i) {
        uint8_t v; REQ(rd(b,(uint16_t)(0xc247u+i),&v)); REQ(v==s->code[i]);
    }
    TheronV1ColdCpu c=*cpu;
    uint8_t v,lo,hi; unsigned n=0; bool done=false;
#define ZR(z,d) do { REQ(rd(b,(uint16_t)(0x2000u|(z)),&(d))); } while (0)
#define ZW(z,d) REQ(wr(b,(uint16_t)(0x2000u|(z)),(d)))
#define LDIND(z) do { REQ(indirect(b,(z),c.y,&c.a)); nz(&c,c.a); c.pc+=2; n=7; } while (0)
#define INY() do { ++c.y; nz(&c,c.y); ++c.pc; n=2; } while (0)
#define STA(z) do { ZW((z),c.a); c.pc+=2; n=4; } while (0)
#define ASLROT(addr,rot) do { \
    REQ(rd(b,(addr),&v)); lo=(uint8_t)(v<<1); \
    if (rot) lo|=(uint8_t)(c.p&1u); \
    c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,lo); \
    REQ(wr(b,(addr),lo)); c.pc+=3; n=7; \
} while (0)
    switch (c.pc) {
    case 0xc247: ZR(0x98,v); c.pc=(v&8u)?0xc24a:0xc254; n=(v&8u)?6:8; break;
    case 0xc24a: case 0xc24f: case 0xc260: case 0xc26b: case 0xc279:
    case 0xc2a9: case 0xc2ae: case 0xc2b3: case 0xc2b8: case 0xc2bd:
        INY(); break;
    case 0xc24b: case 0xc250: case 0xc261: case 0xc26c: LDIND(1); break;
    case 0xc24d: STA(0xa2); break;
    case 0xc252: STA(0xa3); break;
    case 0xc254: REQ(wr(b,0x2722,0)); c.pc+=3; n=5; break;
    case 0xc257: REQ(wr(b,0x2723,0)); c.pc+=3; n=5; break;
    case 0xc25a: REQ(wr(b,0x2724,0)); c.pc+=3; n=5; break;
    case 0xc25d: ZR(0x98,v); c.pc=(v&0x20u)?0xc260:0xc279; n=(v&0x20u)?6:8; break;
    case 0xc263: REQ(wr(b,0x2722,c.a)); c.pc+=3; n=5; break;
    case 0xc266: c.pc=(c.p&0x80u)?0xc268:0xc26b; n=(c.p&0x80u)?2:4; break;
    case 0xc268: REQ(rd(b,0x2723,&v)); --v; nz(&c,v); REQ(wr(b,0x2723,v)); c.pc+=3; n=7; break;
    case 0xc26e: ZR(0x98,v); c.pc=(v&4u)?0xc276:0xc271; n=(v&4u)?8:6; break;
    case 0xc271: REQ(wr(b,0x2724,c.a)); c.pc+=3; n=5; break;
    case 0xc274: c.pc=0xc279; n=4; break;
    case 0xc276: REQ(wr(b,0x272a,c.a)); c.pc+=3; n=5; break;
    case 0xc27a: REQ(wr(b,0x272b,c.y)); c.pc+=3; n=5; break;
    case 0xc27d: ZR(0x98,v); c.pc=(v&0x10u)?0xc280:0xc292; n=(v&0x10u)?6:8; break;
    case 0xc280: case 0xc286: case 0xc28c: ASLROT(0x2722,false); break;
    case 0xc283: case 0xc289: case 0xc28f: ASLROT(0x2723,true); break;
    case 0xc292: ZR(7,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc294: case 0xc295: case 0xc296:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc297: REQ(wr(b,0x279f,c.a)); c.pc+=3; n=5; break;
    case 0xc29a: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xc29b:
        lo=s->code[0xc29c-0xc247]; hi=s->code[0xc29d-0xc247];
        REQ(rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.x),&c.a));
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xc29e: STA(0x26); break;
    case 0xc2a0: ZW(0x23,0); c.pc+=2; n=4; break;
    case 0xc2a2: ZW(0x24,0); c.pc+=2; n=4; break;
    case 0xc2a4: c.y=0; ++c.pc; n=2; break;
    case 0xc2a5: case 0xc2aa: case 0xc2af: case 0xc2b4: case 0xc2b9: LDIND(0xa0); break;
    case 0xc2a7: STA(0x25); break;
    case 0xc2ac: STA(0x90); break;
    case 0xc2b1: STA(0x91); break;
    case 0xc2b6: STA(0x92); break;
    case 0xc2bb: STA(0x93); break;
    case 0xc2be:
        ++c.sp; REQ(rd(b,(uint16_t)(0x2100u|c.sp),&lo));
        ++c.sp; REQ(rd(b,(uint16_t)(0x2100u|c.sp),&hi));
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; done=true; break;
    default: return THERON_NATIVE_CLIP_DESCRIPTOR_INVALID;
    }
#undef ASLROT
#undef STA
#undef INY
#undef LDIND
#undef ZW
#undef ZR
#undef REQ
    *cpu=c; *cycles=n;
    return done ? THERON_NATIVE_CLIP_DESCRIPTOR_RETURN : THERON_NATIVE_CLIP_DESCRIPTOR_STEP;
}
