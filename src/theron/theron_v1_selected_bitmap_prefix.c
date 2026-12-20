#include "theron_v1_selected_source_match.h"
#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>

#define TAG UINT32_C(0x53425031)
static const uint8_t helper[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,
 0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,
 0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
bool theron_v1_selected_bitmap_read(const uint8_t *track,size_t n,const char *md5,
    TheronV1SelectedBitmapSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=jp?0x81800u:0x82000u;
    TheronV1SelectedBitmapSource s={.jp=jp};
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u+
            ((jp?0xb920u:0xb9a3u)&8191u),s.surface,sizeof s.surface) ||
        !scene_media_copy_user(track,n,md5,base+((jp?0x5981u:0x5983u)&8191u),
            s.helper,sizeof s.helper)) return false;
    const uint8_t expected[]={0x73,0xa7,0x20,jp?0x2c:0x09,0x2f,0x15,0x00,
        0x20,jp?0x81:0x83,0x59};
    if (memcmp(s.surface,expected,sizeof expected) || memcmp(s.helper,helper,sizeof helper))
        return false;
    const uint8_t body[]={0x86,0xb7,0x84,0xbb,0xa0,0x03,0xb1,0x01,
        0x85,0xba,0xc8,0xb1,0x01,0xf0,0x4c,0x85,0xb9,0xc8,0xb1,0x01,
        0xf0,0x45,0x85,0xb8,0xc8,0x20,jp?0xc3:0x46,jp?0xb8:0xb9};
    const uint8_t rect[]={0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd,
        jp?0x42:0x48,0x48,0x64,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,
        0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x85,0xb2,0x60};
    if (!scene_media_copy_user(track,n,md5,base+8u*8192u+
            ((jp?0xb92au:0xb9adu)&8191u),s.body,sizeof s.body) ||
        !scene_media_copy_user(track,n,md5,base+8u*8192u+
            ((jp?0xb8c3u:0xb946u)&8191u),s.rectangle_surface,sizeof s.rectangle_surface) ||
        memcmp(s.body,body,sizeof body) || memcmp(s.rectangle_surface,rect,sizeof rect))
        return false;
    s.tag=TAG; *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t expected)
{ uint8_t v; return rd(b,a,&v) && v==expected; }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
/* The outer frames remain at fixed stack addresses through the inline
 * trampoline. $E0/$E1 are reused for the saved $01/$02 pointer. */
uint16_t theron_v1_selected_bitmap_ground_return(TheronV1SceneColdMappedBus *b,bool jp)
{
    const uint8_t outer[]={
        jp?0x77:0x7d,0x45,jp?0x10:0x1e,0xc8,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,jp?0x77:0x7d,0x45,
        jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    uint16_t first=jp?0xc745u:0xc753u, second=jp?0xc74fu:0xc75du;
    if (!b || !selected_source_matches(b,0x21e8u,outer,sizeof outer)) return 0;
    if (eq(b,0x21e6u,(uint8_t)first) && eq(b,0x21e7u,(uint8_t)(first>>8))) return first;
    if (eq(b,0x21e6u,(uint8_t)second) && eq(b,0x21e7u,(uint8_t)(second>>8))) return second;
    return 0;
}
unsigned theron_v1_selected_bitmap_stack_offset(TheronV1SceneColdMappedBus *b,bool jp)
{
    if (theron_v1_selected_bitmap_second_frame(b,jp)) return 6u;
    return theron_v1_selected_bitmap_ground_return(b,jp)?4u:0u;
}
uint16_t theron_v1_selected_bitmap_caller(TheronV1SceneColdMappedBus *b,bool jp)
{
    if (theron_v1_selected_bitmap_second_frame(b,jp)) return jp?0xc871u:0xc87fu;
    return theron_v1_selected_bitmap_stack_offset(b,jp) ?
        (jp?0x4997u:0x499du) : (jp?0xc800u:0xc80eu);
}
bool theron_v1_selected_bitmap_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    if (!b) return false;
    const uint8_t expected[]={jp?0x21:0x27,0x46,0x6b,jp?0x2b:0x31,0x49,
      jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
      jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
      jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
      jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    if (theron_v1_selected_bitmap_stack_offset(b,jp))
        return eq(b,0x4036u,jp?0x4a:0x50);
    return selected_source_matches(b,0x21e2u,expected,sizeof expected) &&
        eq(b,0x4036u,jp?0x4a:0x50);
}
bool theron_v1_selected_bitmap_step(const TheronV1SelectedBitmapSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        b->mpr[5]!=0x70 || b->mpr[6]!=0x6b || !theron_v1_selected_bitmap_frame(b,s->jp)) return false;
    uint16_t surface=s->jp?0xb920:0xb9a3, helper_pc=s->jp?0x5981:0x5983;
    for (unsigned i=0;i<sizeof s->surface;i++)
        if (!eq(b,(uint16_t)(surface+i),s->surface[i])) return false;
    for (unsigned i=0;i<sizeof s->helper;i++)
        if (!eq(b,(uint16_t)(helper_pc+i),s->helper[i])) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
    unsigned shift=theron_v1_selected_bitmap_stack_offset(b,s->jp);
    uint16_t caller=theron_v1_selected_bitmap_caller(b,s->jp);
    /* At the selected call, the bitmap JSR consumes two bytes. The
     * argument helper replaces that return with the saved $01/$02. */
    if (c.pc==surface) {
        if (c.sp!=0xdfu+shift || !eq(b,(uint16_t)(0x21e0u+shift),(uint8_t)caller) ||
            !eq(b,(uint16_t)(0x21e1u+shift),(uint8_t)(caller>>8))) return false;
        uint8_t copy[21];
        for (unsigned i=0;i<21;i++) if (!rd(b,(uint16_t)(0x20a7u+i),&copy[i])) return false;
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<21;i++) if (!wr(b,(uint16_t)(0x2f2cu+i),copy[i])) return false;
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc+=7; n=143;
    } else if (c.pc==surface+7u) {
        if (c.sp!=0xdfu+shift || !push(b,&c,(uint8_t)((surface+9u)>>8)) ||
            !push(b,&c,(uint8_t)(surface+9u))) return false;
        c.pc=helper_pc; n=7;
    } else if (c.pc>=helper_pc && c.pc<helper_pc+sizeof helper) {
        unsigned off=c.pc-helper_pc;
        switch (off) {
        case 0: if (c.sp!=0xddu+shift || !pop(b,&c,&c.x) || c.x!=(uint8_t)(surface+9u)) return false;
            nz(&c,c.x); ++c.pc; n=4; break;
        case 1: if (!pop(b,&c,&c.y) || c.y!=(uint8_t)(surface>>8)) return false;
            nz(&c,c.y); ++c.pc; n=4; break;
        case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
        case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 6: if (!wr(b,0x2003,c.x)) return false; c.pc+=2; n=4; break;
        case 8: if (!wr(b,0x2004,c.y)) return false; c.pc+=2; n=4; break;
        case 10: if (!rd(b,0x2001,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
        case 12: if (!rd(b,0x2002,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
        case 14: case 17:
            if (!pop(b,&c,&c.a)) return false;
            nz(&c,c.a); ++c.pc; n=4; break;
        case 15: if (!wr(b,0x2001,c.a)) return false; c.pc+=2; n=4; break;
        case 18: if (!wr(b,0x2002,c.a)) return false; c.pc+=2; n=4; break;
        case 20: if (!push(b,&c,c.y)) return false; ++c.pc; n=3; break;
        case 21: if (!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
        case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 24: case 28:
            if (!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 31: if (!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi) ||
                (uint16_t)(lo|((unsigned)hi<<8))!=surface+10u) return false;
            c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
        default: return false;
        }
    } else return false;
    *cpu=c; *cycles=n; return true;
}
