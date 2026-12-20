#include "theron_v1_selected_bitmap_prefix.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    return rd(b,0x2001,&lo) && rd(b,0x2002,&hi) &&
        rd(b,(uint16_t)((lo|((unsigned)hi<<8))+y),v);
}
bool theron_v1_selected_bitmap_body_step(const TheronV1SelectedBitmapSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned shift=b?theron_v1_selected_bitmap_stack_offset(b,s?s->jp:false):0;
    uint16_t caller=b?theron_v1_selected_bitmap_caller(b,s?s->jp:false):0;
    if (!s || s->tag!=UINT32_C(0x53425031) || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[5]!=0x70 || b->mpr[6]!=0x6b ||
        !theron_v1_selected_bitmap_frame(b,s->jp) ||
        !eq(b,0x2001,(uint8_t)caller) || !eq(b,0x2002,(uint8_t)(caller>>8))) return false;
    uint16_t base=s->jp?0xb92a:0xb9ad, rect=s->jp?0xb8c3:0xb946;
    for (unsigned i=0;i<sizeof s->body;i++)
        if (!eq(b,(uint16_t)(base+i),s->body[i])) return false;
    for (unsigned i=0;i<sizeof s->rectangle_surface;i++)
        if (!eq(b,(uint16_t)(rect+i),s->rectangle_surface[i])) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
    bool in_rect=c.pc>=rect && c.pc<rect+sizeof s->rectangle_surface;
    if (in_rect) {
        uint16_t ret=(uint16_t)(base+27u);
        if (c.sp!=0xddu+shift || !eq(b,(uint16_t)(0x21deu+shift),(uint8_t)ret) ||
            !eq(b,(uint16_t)(0x21dfu+shift),(uint8_t)(ret>>8))) return false;
        switch ((unsigned)(c.pc-rect)) {
        case 0:
            if (!rd(b,0x2007,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: case 3: case 4: case 13: case 16: case 19: case 22:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 5: if (!wr(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
        case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 8: {
            uint16_t table=s->jp?0x4842:0x4848;
            if (!rd(b,(uint16_t)(table+c.x),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        }
        case 11: if (!wr(b,0x20b3,0)) return false; c.pc+=2; n=4; break;
        case 14: case 17: case 20: case 23:
            if (!rd(b,0x20b3,&v)) return false;
            { uint8_t result=(uint8_t)((v<<1)|(c.p&1u));
              c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,result);
              if (!wr(b,0x20b3,result)) return false; }
            c.pc+=2; n=6; break;
        case 25: if (!wr(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
        case 27: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                (uint16_t)(lo|((unsigned)hi<<8))!=ret) return false;
            c.pc=(uint16_t)(ret+1u); n=7; break;
        }
        default: return false;
        }
    } else {
        if (c.sp!=0xdfu+shift) return false;
        switch ((unsigned)(uint16_t)(c.pc-base)) {
        case 0: if (!wr(b,0x20b7,c.x)) return false; c.pc+=2; n=4; break;
        case 2: if (!wr(b,0x20bb,c.y)) return false; c.pc+=2; n=4; break;
        case 4: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
        case 6: case 11: case 18:
            if (!indirect(b,c.y,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 8: case 15: case 22: {
            uint16_t a=(uint16_t)(0x2000u|s->body[(uint16_t)(c.pc-base)+1u]);
            if (!wr(b,a,c.a)) return false;
            c.pc+=2; n=4; break;
        }
        case 10: case 17: case 24: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 13: case 20:
            if (c.p&2u) { c.pc=(uint16_t)(c.pc+2u+(int8_t)s->body[(uint16_t)(c.pc-base)+1u]); n=4; }
            else { c.pc+=2; n=2; }
            break;
        case 25: {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=rect; n=7; break;
        }
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}
