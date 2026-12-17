#include "theron_v1_startup_palette_next.h"
#include "theron_v1_scene_media_internal.h"
#define NEXT_TAG UINT32_C(0x504e5831)
bool theron_v1_startup_palette_next_source_read(const uint8_t *raw,size_t size,
    const char *md5,TheronV1StartupPaletteNextSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    if(!out || (!jp && !us) || !theron_v1_track02_raw_bytes_match_md5(raw,size,md5))
        return false;
    TheronV1StartupPaletteNextSource s={.tag=NEXT_TAG,.jp=jp};
    if(!scene_media_copy_user(raw,size,md5,(jp?0x81800u:0x82000u)+5u*8192u+
        (0xd637u&8191u),s.code,sizeof s.code)) return false;
    static const uint8_t expected[]={
        0xf3,0x1d,0x41,0xbc,0x28,0x20,0x00,0xa9,0x20,0x85,0xd1,
        0xa9,0x10,0x85,0xd3,0x20,0x26,0x45
    };
    uint8_t code[sizeof expected]; memcpy(code,expected,sizeof code);
    code[16]=jp?0x26u:0x2cu;
    if(sizeof code!=sizeof s.code || memcmp(code,s.code,sizeof code)) return false;
    *out=s; return true;
}
static void nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t v)
{
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),v); --c->core.sp;
}
static uint8_t pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    ++c->core.sp; return b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
}
TheronV1StartupPaletteNextResult theron_v1_startup_palette_next_step(
    const TheronV1StartupPaletteNextSource *s,TheronV1StartupPaletteNext *st,
    TheronV1SystemIrq1Cpu *c,const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b)
{
    if(!s || s->tag!=NEXT_TAG || !st || !c || !mpr || mpr[2]!=0x68u ||
       mpr[6]!=0x6du || (c->core.p&0x20u) || !b || !b->peek || !b->read || !b->write)
        return THERON_START_PNEXT_INVALID;
    if((!st->active && (st->next_pc || c->core.pc!=0xd637u)) ||
       (st->active && st->next_pc!=c->core.pc)) return THERON_START_PNEXT_INVALID;
    unsigned off=(uint16_t)(c->core.pc-0xd637u);
    if(off>=sizeof s->code) return THERON_START_PNEXT_INVALID;
    for(unsigned i=0;i<sizeof s->code;++i)
        if(b->peek(b->context,(uint16_t)(0xd637u+i))!=s->code[i])
            return THERON_START_PNEXT_INVALID;
    unsigned len=1;
    switch(off) {
    case 0:
        /* HuC6280 TAI: source alternates, destination increments.
         * Save/restore registers through the actual stack. */
        push(c,b,c->y); push(c,b,c->a); push(c,b,c->x);
        for(unsigned i=0;i<32u;++i) {
            uint8_t v=b->read(b->context,(uint16_t)(0x411du+(i&1u)));
            b->write(b->context,(uint16_t)(0x28bcu+i),v);
        }
        c->x=pull(c,b); c->a=pull(c,b); c->y=pull(c,b); len=7; break;
    case 7: case 11:
        c->a=s->code[off+1u]; nz(c,c->a); len=2; break;
    case 9: case 13:
        b->write(b->context,(uint16_t)(0x2000u|s->code[off+1u]),c->a); len=2; break;
    case 15: {
        uint16_t ret=(uint16_t)(c->core.pc+2u);
        push(c,b,(uint8_t)(ret>>8u)); push(c,b,(uint8_t)ret);
        c->core.pc=(uint16_t)(s->code[16]|((uint16_t)s->code[17]<<8u));
        *st=(TheronV1StartupPaletteNext){0}; return THERON_START_PNEXT_WAIT;
    }
    default: return THERON_START_PNEXT_INVALID;
    }
    c->core.pc=(uint16_t)(c->core.pc+len);
    st->next_pc=c->core.pc; st->active=true; return THERON_START_PNEXT_STEP;
}
