#include "theron_v1_native_scene_row_call.h"
#include "theron_v1_scene_row_callback.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x524f5731)
bool theron_v1_native_scene_row_call_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneRowCallSource *out)
{
    TheronV1SceneRowCallbackSource verified;
    if (!out || !theron_v1_scene_row_callback_source_read(track,n,md5,&verified)) return false;
    size_t base=verified.jp ? 0x81800u : 0x82000u;
    TheronV1NativeSceneRowCallSource s={.trampoline_pc=verified.jp ? 0x45ddu : 0x45e3u,.tag=TAG};
    if (!scene_media_copy_user(track,n,md5,base+8192u+0x525u,s.loop,sizeof s.loop) ||
        !scene_media_copy_user(track,n,md5,base+(s.trampoline_pc&0x1fffu),s.trampoline,sizeof s.trampoline) ||
        !scene_media_copy_user(track,n,md5,base+5u*8192u+0x164du,s.pre,sizeof s.pre) ||
        !scene_media_copy_user(track,n,md5,base+5u*8192u+0x1657u,s.callback,sizeof s.callback))
        return false;
    *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool fetch(const TheronV1NativeSceneRowCallSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint16_t pc=c->pc; uint8_t e;
    if (pc>=0xc525u && pc<0xc52eu) e=s->loop[pc-0xc525u];
    else if (pc>=s->trampoline_pc && pc<s->trampoline_pc+sizeof s->trampoline)
        e=s->trampoline[pc-s->trampoline_pc];
    else if (pc>=0xd64du && pc<0xd657u) e=s->pre[pc-0xd64du];
    else if (pc>=0xd657u && pc<0xd657u+sizeof s->callback) e=s->callback[pc-0xd657u];
    else return false;
    if (!rd(b,pc,v)) return false;
    bool patch=pc==s->trampoline_pc+0x43u || pc==s->trampoline_pc+0x44u;
    if (!patch && *v!=e) return false;
    ++c->pc; return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u ? 1u : 0u)|
        ((~(c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
TheronV1NativeRowCallResult theron_v1_native_scene_row_call_step(
    const TheronV1NativeSceneRowCallSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[2]!=0x68 ||
        (b->mpr[6]!=0x69 && b->mpr[6]!=0x6d &&
         !(b->mpr[6]==0x6f &&
           ((cpu->sp==0xf2u && cpu->pc>=0x461bu && cpu->pc<=0x4624u) ||
            (cpu->sp==0xf3u && (cpu->pc==0x4625u || cpu->pc==0x4627u)))))) return THERON_NATIVE_ROW_CALL_INVALID;
    if (b->mpr[6]==0x6f) {
        uint8_t target=0;
        if(!rd(b,0x21f6,&target)) return THERON_NATIVE_ROW_CALL_INVALID;
        if(target==0xc4u) {
            uint8_t lo,hi;
            if(b->mpr[4]!=0x7bu || b->mpr[3]!=0x74u ||
               !rd(b,0xb026,&lo) || !rd(b,0xb027,&hi) || lo!=0x9bu || hi!=0xb6u ||
               !rd(b,0xb6c2,&lo) || !rd(b,0xb6c3,&hi) || lo!=0x20u || hi!=0x88u)
                return THERON_NATIVE_ROW_CALL_INVALID;
        }
        if(target==0xf9u) {
            uint8_t lo,hi;
            if(b->mpr[4]!=0x7bu || b->mpr[3]!=0x74u ||
               !rd(b,0xb026,&lo) || !rd(b,0xb027,&hi) || lo!=0xceu || hi!=0xb5u ||
               !rd(b,0xb5f7,&lo) || !rd(b,0xb5f8,&hi) || lo!=0x20u || hi!=0x88u)
                return THERON_NATIVE_ROW_CALL_INVALID;
        }
        if(target==0x2cu) {
            uint8_t lo,hi;
            if(b->mpr[4]!=0x7bu || b->mpr[3]!=0x74u ||
               !rd(b,0xb026,&lo) || !rd(b,0xb027,&hi) || lo!=1u || hi!=0xb5u)
                return THERON_NATIVE_ROW_CALL_INVALID;
        }
        if(target==0xd0u) {
            uint8_t lo,hi;
            if(b->mpr[4]!=0x7au || (b->mpr[3]!=0x79u && b->mpr[3]!=0x74u) ||
               !rd(b,0xb026,&lo) || !rd(b,0xb027,&hi) || lo!=0xceu || hi!=0xb7u)
                return THERON_NATIVE_ROW_CALL_INVALID;
        }
        static const uint8_t frame[]={0x69,0x97,0xaf,0x77,0xb7,0x27,0xb0,0,0,0x29,0x42,0x76,0x40};
        for(unsigned i=0;i<sizeof frame;i++) {
            uint8_t v;
            if(!rd(b,(uint16_t)(0x21f3u+i),&v) ||
               v!=(i==3u && (target==0xd0u || target==0x2cu || target==0xf9u || target==0xc4u)?target:
                    i==4u && target==0xc4u?0xb6u:
                    i==4u && (target==0x2cu || target==0xf9u)?0xb5u:frame[i]))
                return THERON_NATIVE_ROW_CALL_INVALID;
        }
    }
#define REQ(x) do { if (!(x)) return THERON_NATIVE_ROW_CALL_INVALID; } while (0)
    TheronV1ColdCpu c=*cpu;
    uint8_t op,l=0,h=0,v=0; uint16_t a=0; unsigned n=0; bool far=false;
#define F() REQ(fetch(s,b,&c,&l))
#define ABS() do { F(); REQ(fetch(s,b,&c,&h)); a=(uint16_t)(l|((unsigned)h<<8)); } while (0)
#define ZP() do { F(); a=(uint16_t)(0x2000u|l); } while (0)
#define READ() REQ(rd(b,a,&v))
#define BR(cond) do { F(); bool take=(cond); if (take) c.pc=(uint16_t)(c.pc+(int8_t)l); n=take?4:2; } while (0)
    REQ(fetch(s,b,&c,&op));
    if ((op&15u)==15u) {
        ZP(); READ(); REQ(fetch(s,b,&c,&l));
        bool take=!!(v&(1u<<((op>>4)&7u)))==!!(op&0x80u);
        if (take) c.pc=(uint16_t)(c.pc+(int8_t)l);
        n=take?8:6;
    } else switch (op) {
    case 0x44: { F(); uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret));
        c.pc=(uint16_t)(c.pc+(int8_t)l); n=8; break; }
    case 0x03: case 0x13: case 0x23: {
        F(); unsigned port=op==0x03 ? 0u : op==0x13 ? 2u : 3u;
        REQ(b->storage.write_other && b->storage.write_other(b->storage.other_context,0x1fe000u+port,l)); n=4; break; }
    case 0x20: {
        ABS();
        bool patched=c.pc==(uint16_t)(s->trampoline_pc+0x45u);
        REQ(a==s->trampoline_pc || a==0xd657u || (patched && a>=0x4000u && a<0xe000u));
        far=patched && a!=0xd657u;
        uint16_t ret=(uint16_t)(c.pc-1u);
        REQ(push(b,&c,(uint8_t)(ret>>8)) && push(b,&c,(uint8_t)ret)); c.pc=a; n=7; break;
    }
    case 0x4c: ABS(); REQ(a==0xc721u); c.pc=a; n=4; break;
    case 0x60: REQ(pop(b,&c,&l) && pop(b,&c,&h)); c.pc=(uint16_t)((l|((unsigned)h<<8))+1u); n=7; break;
    case 0x48: REQ(push(b,&c,c.a)); n=3; break;
    case 0x5a: REQ(push(b,&c,c.y)); n=3; break;
    case 0x68: REQ(pop(b,&c,&c.a)); nz(&c,c.a); n=4; break;
    case 0x7a: REQ(pop(b,&c,&c.y)); nz(&c,c.y); n=4; break;
    case 0x18: c.p&=(uint8_t)~1u; n=2; break;
    case 0x42: v=c.a; c.a=c.y; c.y=v; n=3; break;
    case 0x43:
        F(); REQ(l==0x40); c.a=b->mpr[6]; n=4; break;
    case 0x53:
        F(); REQ(l==0x40); REQ(theron_v1_scene_cold_bus_set_mpr(b,6,c.a)); n=5; break;
    case 0x4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); n=2; break;
    case 0x0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); n=2; break;
    case 0x62: c.a=0; n=2; break;
    case 0x82: c.x=0; n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); n=2; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); n=2; break;
    case 0xd0: BR(!(c.p&2u)); break;
    case 0xf0: BR(c.p&2u); break;
    case 0x80: BR(true); break;
    case 0xa0: F(); c.y=l; nz(&c,c.y); n=2; break;
    case 0xa2: F(); c.x=l; nz(&c,c.x); n=2; break;
    case 0xa9: F(); c.a=l; nz(&c,c.a); n=2; break;
    case 0x29: F(); c.a&=l; nz(&c,c.a); n=2; break;
    case 0x09: F(); c.a|=l; nz(&c,c.a); n=2; break;
    case 0x69: F(); adc(&c,l); n=2; break;
    case 0x65: ZP(); READ(); adc(&c,v); n=4; break;
    case 0xc9: F(); c.p=(uint8_t)((c.p&~1u)|(c.a>=l)); nz(&c,(uint8_t)(c.a-l)); n=2; break;
    case 0xe0: F(); c.p=(uint8_t)((c.p&~1u)|(c.x>=l)); nz(&c,(uint8_t)(c.x-l)); n=2; break;
    case 0xa4: ZP(); READ(); c.y=v; nz(&c,c.y); n=4; break;
    case 0xa5: ZP(); READ(); c.a=v; nz(&c,c.a); n=4; break;
    case 0x85: ZP(); REQ(wr(b,a,c.a)); n=4; break;
    case 0x84: ZP(); REQ(wr(b,a,c.y)); n=4; break;
    case 0xc6: ZP(); READ(); --v; nz(&c,v); REQ(wr(b,a,v)); n=6; break;
    case 0xad: ABS(); READ(); c.a=v; nz(&c,c.a); n=5; break;
    case 0xbd: ABS(); a=(uint16_t)(a+c.x); READ(); c.a=v; nz(&c,c.a); n=5; break;
    case 0x8d: ABS(); REQ(wr(b,a,c.a)); n=5; break;
    case 0x9d: ABS(); a=(uint16_t)(a+c.x); REQ(wr(b,a,c.a)); n=5; break;
    case 0x9c: ABS(); REQ(wr(b,a,0)); n=5; break;
    case 0xb1: {
        F(); uint8_t lo,hi;
        REQ(rd(b,(uint16_t)(0x2000u|l),&lo) &&
            rd(b,(uint16_t)(0x2000u|(uint8_t)(l+1u)),&hi) &&
            rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a));
        nz(&c,c.a); n=7; break;
    }
    default: return THERON_NATIVE_ROW_CALL_INVALID;
    }
#undef BR
#undef READ
#undef ZP
#undef ABS
#undef F
#undef REQ
    *cpu=c; *cycles=n;
    return far ? THERON_NATIVE_ROW_CALL_FAR : c.pc==0xc522u ? THERON_NATIVE_ROW_CALL_TILE :
        c.pc==0xc52eu ? THERON_NATIVE_ROW_CALL_RETURN : THERON_NATIVE_ROW_CALL_STEP;
}
