#include "theron_v1_selected_source_match.h"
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
/* The glyph far caller enters the same bitmap body with its saved
 * mapper and return chain below the saved X/Y. */
bool theron_v1_selected_bitmap_second_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[3]!=0x6b || b->mpr[5]!=0x70 ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
    const uint8_t frame[]={
        jp?0x77:0x7d,0x45,jp?0x1c:0x2a,0xc8,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,jp?0x77:0x7d,0x45,
        jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        jp?0x04:0x07,0x42,0x3f,0x40};
    uint16_t caller=jp?0xc871:0xc87f;
    const uint8_t call[]={0x20,jp?0x20:0xa3,0xb9};
    return eq(b,0x4036,jp?0x4a:0x50) &&
        selected_source_matches(b,0x21e8,frame,sizeof frame) &&
        selected_source_matches(b,(uint16_t)(caller-2u),call,sizeof call);
}
bool theron_v1_selected_bitmap_glyph_frame(TheronV1SceneColdMappedBus *b,bool jp,uint8_t *anchor)
{
    if (!b || !b->bound || !jp || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[6]!=0x6d || b->mpr[7]!=0)
        return false;
    /* The selected-list nested glyph retains a further far frame. Its
     * saved MPR5 is $71, and the bitmap's inline helper may overwrite
     * the two JSR bytes immediately below it. */
    if (b->mpr[5]==0x70 || b->mpr[5]==0x71) {
        const uint8_t nested[]={0x71,0x21,0x46,0x6a,0xed,0x5d,0x17,0xa4,
            0x2e,0xa1};
        const uint8_t outer[]={0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,
            0x69,0x04,0x42,0x3f,0x40};
        if (eq(b,0x4036,0x4a) && selected_source_matches(b,0x21de,nested,3) &&
            (eq(b,0x21e1,0x6a) || eq(b,0x21e1,0x6c)) &&
            selected_source_matches(b,0x21e2,nested+4,sizeof nested-4u) &&
            eq(b,0x21ea,0xaa) && eq(b,0x21eb,0xa4) &&
            eq(b,0x21ed,0x1b) && eq(b,0x21ee,0x5e) &&
            selected_source_matches(b,0x21f3,outer,sizeof outer)) {
            *anchor=0xdb; return true;
        }
    }
    /* The live glyph saves MPR5 above the complete nested caller chain.
     * The inline helper reuses the two JSR bytes below the saved mapper. */
    if ((b->mpr[5]==0x70 || b->mpr[5]==0x71) && eq(b,0x4036,0x4a)) {
        const uint8_t head[]={0x71,0x21,0x46,0x6c,0xed,0x5d,0x17,0xa4,0x2e,0xa1};
        const uint8_t tail[]={0x77,0x45,0x5c,0xd1,0x77,0x45,0x21,0x46,0x6a,
            0x30,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
            0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        if (selected_source_matches(b,0x21cd,head,sizeof head) &&
            eq(b,0x21d9,0xaa) && eq(b,0x21da,0xa4) &&
            eq(b,0x21dc,0x54) && eq(b,0x21dd,0x5e) &&
            selected_source_matches(b,0x21e4,tail,sizeof tail)) {
            *anchor=0xcau; return true;
        }
    }
    if (b->mpr[5]!=0x70) return false;
    /* Direct selected $CE16 caller retains the $6A far frame below
     * the saved $70 mapping. The glyph's JSR $B920 pushed $DA3A. */
    const uint8_t direct[]={0x3a,0xda,0x70,0x21,0x46,0x6a,0xed,0x5d,
        0x18,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,
        0x04,0x42,0x3f,0x40};
    if (eq(b,0x4036,0x4a) &&
        selected_source_matches(b,0x21e9,direct,sizeof direct)) {
        *anchor=0xe8; return true;
    }
    /* The rectangle helper at $59A3 has its own saved jump target.
     * Once it restores $01/$02, only $03/$04 and the outer frame
     * identify the glyph continuation. */
    if (eq(b,0x4036,0x4a) &&
        selected_source_matches(b,0x21eb,direct+2,sizeof direct-2u) &&
        ((eq(b,0x2003,0x40) && eq(b,0x2004,0xda)) ||
         (eq(b,0x2003,0x48) && eq(b,0x2004,0xda))) &&
        eq(b,0xda40,0x20) && eq(b,0xda41,0x20) && eq(b,0xda42,0xb9)) {
        *anchor=0xe8; return true;
    }
    /* $5981 consumes the $B927 and $DA38 JSR frames, then
     * PHY/PHX reuse $21E9/$21EA. The saved MPR5 and the complete
     * outer frame survive at $21EB. The saved pointer identifies
     * this continuation after those return bytes are overwritten. */
    if (eq(b,0x4036,0x4a) &&
        selected_source_matches(b,0x21eb,direct+2,sizeof direct-2u)) {
        *anchor=0xe8; return true;
    }
    const uint8_t candidates[]={0xcf,0xd0,0xd2};
    const uint8_t frame[]={0x71,0x21,0x46,0x6b,0xeb,0x5d,0x17,0xa4,
                           0x2e,0xa1};
    for(unsigned i=0;i<sizeof candidates;i++) {
        uint8_t sp=candidates[i];
        unsigned a=0x2100u|(uint8_t)(sp+3u);
        bool match=true;
        for(unsigned j=0;j<sizeof frame;j++)
            if(!eq(b,(uint16_t)(a+j),frame[j])) { match=false; break; }
        if(match && eq(b,(uint16_t)(a+11u),0xaa) &&
                    eq(b,(uint16_t)(a+12u),0xa4)) {
            *anchor=sp; return true;
        }
    }
    return false;
}
bool theron_v1_selected_bitmap_glyph_owns(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,bool jp)
{
    uint8_t anchor;
    if(!cpu || !b || b->mpr[5]!=0x70u || (cpu->p&0x28u) ||
       !theron_v1_selected_bitmap_glyph_frame(b,jp,&anchor) ||
       !eq(b,0x2002,0xda) ||
       !(eq(b,0x2001,0x3a) || (eq(b,0x2001,0x42) &&
          eq(b,0xda40,0x20) && eq(b,0xda41,0x20) && eq(b,0xda42,0xb9)))) return false;
    return (cpu->sp==anchor && cpu->pc>=0xb92a && cpu->pc<=0xb945) ||
           (cpu->sp==(uint8_t)(anchor-2u) && cpu->pc>=0xb8c3 && cpu->pc<=0xb8de);
}
bool theron_v1_selected_bitmap_body_step(const TheronV1SelectedBitmapSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t glyph_sp=0;
    bool glyph=s && theron_v1_selected_bitmap_glyph_owns(b,cpu,s->jp) &&
        theron_v1_selected_bitmap_glyph_frame(b,s->jp,&glyph_sp);
    bool second=s && theron_v1_selected_bitmap_second_frame(b,s->jp);
    unsigned shift=b?theron_v1_selected_bitmap_stack_offset(b,s?s->jp:false):0;
    uint8_t anchor=second?0xe5u:glyph?glyph_sp:(uint8_t)(0xdfu+shift);
    uint16_t caller=second?(s->jp?0xc871u:0xc87fu):
        glyph?(eq(b,0x2001,0x42)?0xda42u:0xda3au):
          (b?theron_v1_selected_bitmap_caller(b,s?s->jp:false):0);
    if (!s || s->tag!=UINT32_C(0x53425031) || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        (!glyph && !second && (b->mpr[5]!=0x70 || b->mpr[6]!=0x6b ||
         !theron_v1_selected_bitmap_frame(b,s->jp))) ||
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
        if (c.sp!=(uint8_t)(anchor-2u) || !eq(b,(uint16_t)(0x2100u|(uint8_t)(anchor-1u)),(uint8_t)ret) ||
            !eq(b,(uint16_t)(0x2100u|anchor),(uint8_t)(ret>>8))) return false;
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
        if (c.sp!=anchor) return false;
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
