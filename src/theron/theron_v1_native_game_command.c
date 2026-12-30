#include "theron_v1_startup_slot.h"
#include "theron_v1_startup_5b60.h"
#include "theron_v1_startup_low_us_draw.h"
#include "theron_v1_startup_us_d1f2.h"

#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_ground_cont_renderer.h"
#include "theron_v1_startup_extra_glyph.h"
#include "theron_v1_startup_cf91.h"
#include "theron_v1_startup_reference_scene_entry.h"
#include "theron_v1_startup_object.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t dispatch[]={0x20,0xb0,0xd3};
static const uint8_t jump[]={0x4c,0x87,0xcd};
static const uint8_t store[]={0x85,0xbb};
static const uint8_t helper[]={0x85,0xd8,0x84,0xd9,0x68,0x18,0x69,0x01,
    0x85,0xd4,0x68,0x69,0x00,0x85,0xd5,0xa9,0x45,0x48,0xa9,0x77,0x48,
    0xa5,0xd5,0x48,0xa5,0xd4,0x48,0xc2,0xb1,0xd4,0x8d,0x71,0x45,
    0x38,0x65,0xd6,0x85,0xd6,0xa8,0xe9,0x01,0x8d,0x6f,0x45,0xad,
    0x71,0x45,0x99,0xff,0x22,0xc3,0xbb,0x20,0x00,0x23,0x00,0x00,
    0xa4,0xd9,0xa5,0xd8,0x60};
/* Tile result classification immediately after the $C23F call. */
static const uint8_t command_attribute[]={0xa0,0x05,0xb1,0x3a,0x60};
static const uint8_t command_exit[]={0xa5,0xad,0xc9,0x04,0xd0,0x3f};
static const uint8_t post_type[]={
    0xc9,0x01,0xd0,0x09,0xa6,0xad,0xe0,0x04,0xf0,0x03,
    0x4c,0x46,0xc4,0xa6,0xb3,0xe0,0x03,0xf0,0x07,0x25,0xb3,
    0xd0,0x03,0x4c,0x46,0xc4
};
static const uint8_t command_type[]={
    0xa0,0x03,0xb1,0x3a,0x4a,0x4a,0x4a,0x4a,0x4a,0x29,0x03,0x60
};
static const uint8_t post_gate[]={
    0xaa,0x29,0xe0,0xc9,0xa0,0xf0,0x03,0x4c,0x32,0xc3,
    0x8a,0x29,0x08,0xd0,0x03,0x4c,0x46,0xc4,0xa6,0xb4,0xa4,0xb5
};
static const uint8_t after_copy[]={
    0xa9,0x02,0x85,0xb3,0xa5,0xdb,0xd0,0x07,0xad,0xfa,0x2d,0xd0,
    0x02,0xe6,0xa9,0xa5,0x3f,0x85,0xb1,0x80,0x10,0xa5,0xad,0xc9,
    0x04,0xd0,0x06,0xa9,0x01,0x85,0xb3,0x80,0x04,0xa9,0x03,0x85,
    0xb3,0xa5,0xad,0xc9,0x0e,0xd0,0x05,0x20,0x32,0x53,0x85,0x31,
    0xa9,0xe8,0x85,0xb8,0xa9,0x03,0x85,0xb9,0xa6,0xb4,0xa4,0xb5,0x20,0xf1,0x50};
static void regional_helper(uint8_t *p,bool jp)
{
    memcpy(p,helper,sizeof helper);
    if (!jp) { p[0x13]=0x7d; p[0x1f]=0x77; p[0x2a]=0x75; p[0x2d]=0x77; }
}
static void regional_after(uint8_t *p,bool jp)
{
    memcpy(p,after_copy,sizeof after_copy);
    if (!jp) { p[9]=0xfb; p[44]=0x37; p[61]=0xf6; }
}
static const uint8_t command_tail[]={
    0x82,0xe4,0xda,0xb0,0x0c,0xda,0xa9,0x03,0x20,0xdd,0x45,
    0xdb,0xdc,0xfa,0xe8,0x80,0xf0,0xa5,0xbb,0x38,0xe9,0x03,
    0x85,0xb8,0x18,0x69,0x02,0xaa,0x20,0x71,0x4d};
static void regional_tail(uint8_t *p,bool jp)
{
    memcpy(p,command_tail,sizeof command_tail);
    if (!jp) { p[9]=0xe3; p[29]=0x70; }
}
static const uint8_t builder_post_first[]={
    0xa0,0x04,0xb1,0x3a,0x85,0xb8,0xa9,0x0c,0x20,0xe7,0x44};
static const uint8_t builder_post_second[]={
    0xa0,0x04,0xb1,0x3a,0x85,0xb9,0xa9,0x02,0x85,0x8b,
    0xac,0xc7,0xca,0xb9,0xc7,0xca,0x85,0x8a,0xa5,0xb9,
    0xa6,0xbb,0xa4,0xba,0x20,0x8f,0xcf};
static void builder_post_code(uint8_t *code,bool jp)
{
    memcpy(code,builder_post_first,sizeof builder_post_first);
    if (!jp) code[9]=0xed;
}
static const uint8_t copy[]={0x73,0xb4,0x20,0x40,0x20,0x02,0x00};

static bool media(const uint8_t *track,size_t n,const char *md5,
    unsigned bank,unsigned pc,const uint8_t *expected,size_t len)
{
    uint8_t actual[80];
    size_t off=(scene_media_jp(md5)?0x81800u:0x82000u)+
        (bank-0x68u)*8192u+(pc&8191u);
    return len<=sizeof actual && scene_media_copy_user(track,n,md5,off,actual,len) &&
        !memcmp(actual,expected,len);
}
bool theron_v1_native_game_command_source(const uint8_t *track,size_t n,const char *md5)
{
    if (!track || !md5 ||
        (!scene_media_jp(md5) && strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
         !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    const uint8_t far[]={0x20,scene_media_jp(md5)?0x3a:0x40,0x45,0x09,0x87,0x3d,
        0x85,0xbb};
    uint8_t hc[sizeof helper], ac[sizeof after_copy], tc[sizeof command_tail];
    bool jp=scene_media_jp(md5);
    regional_helper(hc,jp); regional_after(ac,jp); regional_tail(tc,jp);
    uint8_t post_first[sizeof builder_post_first]; builder_post_code(post_first,jp);
    const uint8_t call_reference[]={0x20,jp?0x2f:0x34,0x50};
    const uint8_t reference_wrapper[]={0x44,0x03,0x4c,jp?0x42:0x47,0x51};
    const uint8_t call_type[]={0x85,0xae,0x20,jp?0x91:0x93,0x53};
    const uint8_t call_attribute[]={0x20,jp?0xa4:0xa6,0x53};
    return media(track,n,md5,0x6e,0xc435,(const uint8_t[]){0xc6,0xb8,0xa5,0xb8,0xc9,0xff,0xd0,0x02,0xc6,0xb9,0x05,0xb9,0xf0,0x03,0x4c,0x3b,0xc2},17) &&
        media(track,n,md5,0x6e,0xc328,(const uint8_t[]){0xa5,0xa6,0xf0,0x03,0x4c,0x46,0xc4,0x4c,0x35,0xc4},10) &&
        media(track,n,md5,0x6e,0xc27a,call_attribute,sizeof call_attribute) &&
        media(track,n,md5,0x6e,0xc446,command_exit,sizeof command_exit) &&
        media(track,n,md5,0x68,jp?0x53a4:0x53a6,command_attribute,sizeof command_attribute) &&
        media(track,n,md5,0x6e,0xc260,post_type,sizeof post_type) &&
        media(track,n,md5,0x6e,0xc25b,call_type,sizeof call_type) &&
        media(track,n,md5,0x68,jp?0x5391:0x5393,command_type,sizeof command_type) &&
        media(track,n,md5,0x6e,0xc258,call_reference,sizeof call_reference) &&
        media(track,n,md5,0x68,jp?0x502f:0x5034,reference_wrapper,sizeof reference_wrapper) &&
        media(track,n,md5,0x6e,0xc242,post_gate,sizeof post_gate) &&
        media(track,n,md5,0x6d,0xcd8f,tc,sizeof tc) &&
        media(track,n,md5,0x68,jp?0x532c:0x5331,(const uint8_t[]){0xa9,0x06,0x20,jp?0xc5:0xca,0x51,0x60,0x44,0xf8},8) &&
        media(track,n,md5,0x68,jp?0x51c5:0x51ca,(const uint8_t[]){0x48,0xda,0x20,jp?0x42:0x47,0x51,0xfa,0x7a,0xb1,0x3a,0x60},10) &&
        media(track,n,md5,0x68,jp?0x5334:0x5339,(const uint8_t[]){0xa8,0x20,jp?0x91:0x93,0x5d,0xa0,0x09,0xb1,0xbc,0x29,0x0c,0x4a,0x4a,0x60},13) &&
        media(track,n,md5,0x68,jp?0x5d91:0x5d93,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0xc5,0xa9,0x60},6) &&
        media(track,n,md5,0x68,jp?0x5332:0x5337,(const uint8_t[]){0x44,0xf8,0xa8,0x20},4) &&
        media(track,n,md5,0x68,jp?0x453a:0x4540,hc,sizeof hc) &&
        media(track,n,md5,0x6e,0xc203,ac,sizeof ac) &&
        media(track,n,md5,0x6d,0xd395,dispatch,sizeof dispatch) &&
        media(track,n,md5,0x6d,0xd3cb,jump,sizeof jump) &&
        media(track,n,md5,0x6d,0xcd87,far,sizeof far) &&
        media(track,n,md5,0x6d,0xcd8d,store,sizeof store) &&
        media(track,n,md5,0x6f,0xdac9,(const uint8_t[]){0x73,0x36,0x20,0xba,0x20,0x02,0x00,0x73,0xcd,0x27,0x36,0x20,0x02,0x00,0x20,jp?0x42:0x47,0x51},17) &&
        media(track,n,md5,0x6f,0xd08c,(const uint8_t[]){0x20,jp?0x42:0x47,0x51},3) &&
        media(track,n,md5,0x6f,0xdadau,post_first,sizeof post_first) &&
        media(track,n,md5,0x6f,0xd08fu,builder_post_second,sizeof builder_post_second) &&
        media(track,n,md5,0x6e,0xc1fc,copy,sizeof copy) &&
        media(track,n,md5,0x6e,0xc2af,copy,sizeof copy);
}

bool theron_v1_native_game_command_owns(const TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    if (!b || !b->bound || b->mpr[1]!=0xf8u) return false;
    return (b->mpr[6]==0x6du && (pc==0xd395u || pc==0xd3cbu ||
        pc==0xcd87u || pc==0xcd8bu || pc==0xcd8du ||
        (b->mpr[2]==0x68u && (pc==0xcd8fu || pc==0xcd90u || pc==0xcd92u ||
        pc==0xcd94u || pc==0xcd95u || pc==0xcd97u || pc==0xcd9cu ||
        pc==0xcd9du || pc==0xcd9eu || pc==0xcda0u || pc==0xcda2u ||
        pc==0xcda3u || pc==0xcda5u || pc==0xcda7u || pc==0xcda8u ||
        pc==0xcdaau || pc==0xcdabu)))) ||
        (b->mpr[6]==0x6eu && (pc==0xcadau || pc==0xcadcu || pc==0xcadeu ||
        pc==0xcae1u || pc==0xcae3u || pc==0xcae6u ||
        pc==0xcae8u || pc==0xcaeau || pc==0xcaecu || pc==0xcaeeu ||
        pc==0xcaefu || pc==0xcaf1u || pc==0xcaf3u || pc==0xcaf5u ||
        pc==0xcaf7u || pc==0xcafau || pc==0xcafbu || pc==0xcafdu ||
        pc==0xcaffu || pc==0xcb01u || pc==0xcb02u || pc==0xcb04u ||
        pc==0xcb06u || pc==0xcb08u || pc==0xcb0au || pc==0xcb0du ||
        pc==0xcb0fu || (pc>=0xcb11u && pc<0xcb46u) ||
        (pc>=0xcbaau && pc<0xcbdfu) || (pc>=0xcbe1u && pc<0xcbebu) ||
        pc==0xc1f4u || pc==0xc1f6u || pc==0xc1f8u || pc==0xc1fau || pc==0xc1fcu || pc==0xc328u || pc==0xc32au || pc==0xc32cu || pc==0xc32fu || pc==0xc435u || pc==0xc437u || pc==0xc439u ||
         pc==0xc43bu || pc==0xc43du || pc==0xc43fu || pc==0xc441u ||
         pc==0xc443u || (b->mpr[2]==0x68u &&
        (pc==0xc2afu || (pc>=0xc2b6u && pc<=0xc2d5u) || pc==0xc2dau ||
         pc==0xc70cu || pc==0xc70eu || pc==0xc710u || pc==0xc712u || pc==0xc715u ||
         pc==0x5d62u || pc==0x5d64u || pc==0x5d67u || pc==0x5d69u ||
         (pc>=0x53a9u && pc<=0x53bau) ||
         (pc>=0x44e7u && pc<=0x44f6u))) || (pc>=0xc203u && pc<=0xc23fu) ||
        (pc>=0xc242u && pc<=0xc258u) ||
        (b->mpr[2]==0x68u && (pc==0x5332u || pc==0x5337u ||
            pc==0x532cu || pc==0x532eu || pc==0x5331u ||
            pc==0x5336u || (pc>=0x51c5u && pc<=0x51ceu) ||
            (pc>=0x51cau && pc<=0x51d3u) ||
            (pc>=0x5334u && pc<=0x5341u) ||
            (pc>=0x5339u && pc<=0x5346u) ||
            pc==0x5d91u || pc==0x5d96u || pc==0x5d93u || pc==0x5d98u))));
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool bytes(TheronV1SceneColdMappedBus *b,uint16_t pc,const uint8_t *p,size_t n)
{
    uint8_t v;
    for (size_t i=0;i<n;++i) if (!rd(b,(uint16_t)(pc+i),&v) || v!=p[i]) return false;
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u); uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u)); c->a=r; nz(c,r);
}
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v?1u:0u)); nz(c,(uint8_t)(a-v)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }

/* The selected $6B:$C7C6/$C7D4 inline helper retains the
 * $CE07/$CE1A far frame and the selected reference-exit frame. */
static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v);
/* The selected draw target retains the outer $D018 gateway frame. */
static bool selected_draw_outer(TheronV1SceneColdMappedBus *b,bool jp)
{
    uint8_t v;
    return b && b->bound && b->mpr[6]==0x6eu &&
        word(b,0x21d7u,jp?0x4621u:0x4627u) &&
        rd(b,0x21d9u,&v) && v==0x6fu &&
        word(b,0x21dau,0xd01cu) &&
        word(b,0x21dcu,jp?0x4577u:0x457du) &&
        (word(b,0x21deu,0xd0a9u) || word(b,0x21deu,0xd107u));
}

static bool selected_c7_helper_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    uint8_t v;
    return b->mpr[6]==0x6bu &&
        rd(b,0x4036u,&v) && v==(jp?0x4au:0x50u) &&
        word(b,0x21eeu,jp?0x4621u:0x4627u) &&
        rd(b,0x21f0u,&v) && v==0x6au &&
        word(b,0x21f1u,jp?0xce0bu:0xce1eu) &&
        word(b,0x21f3u,jp?0x4577u:0x457du) &&
        word(b,0x21f5u,jp?0xcca9u:0xccbcu) &&
        word(b,0x21f7u,jp?0x4577u:0x457du) &&
        word(b,0x21f9u,jp?0x4621u:0x4627u) &&
        rd(b,0x21fbu,&v) && v==0x69u &&
        word(b,0x21fcu,jp?0x4204u:0x4207u) && word(b,0x21feu,0x403fu);
}

bool theron_v1_native_game_command_helper_owns(
    const TheronV1SceneColdMappedBus *b,uint16_t pc,bool jp)
{
    if (!b || !b->bound || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        (b->mpr[6]!=0x6au && b->mpr[6]!=0x6cu && b->mpr[6]!=0x6bu && b->mpr[6]!=0x6du && b->mpr[6]!=0x6eu && b->mpr[6]!=0x6fu)) return false;
    unsigned base=jp?0x453au:0x4540u;
    if (pc<base || pc>=base+sizeof helper) return false;
    unsigned off=pc-base;
    switch (off) {
    case 0: case 2: case 4: case 5: case 6: case 8: case 10:
    case 11: case 13: case 15: case 17: case 18: case 20:
    case 21: case 23: case 24: case 26: case 27: case 28:
    case 30: case 33: case 34: case 36: case 38: case 39:
    case 41: case 44: case 47: case 50: case 57: case 59: case 61:
        return true;
    default: return false;
    }
}

/* The selected command far call retains the slot's outer stack below
 * the $4621/$4627 trampoline. The source bank is now $6F. */
static int command_far_kind(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t v;
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
    b->mpr[6]!=0x6f || b->mpr[7]!=0 ||
    !rd(b,0x4036,&v) || v!=(jp?0x4a:0x50) ||
    !word(b,0x21e2,jp?0x4621:0x4627) ||
    !rd(b,0x21e4,&v) || v!=0x6e ||
    !word(b,0x21eb,jp?0x4621:0x4627) ||
    !rd(b,0x21ed,&v) || v!=0x6a ||
    !word(b,0x21ee,jp?0x5d8f:0x5d91) ||
    !word(b,0x21f0,jp?0xcdbc:0xcdcf) ||
    !word(b,0x21f3,jp?0x4577:0x457d) ||
    !word(b,0x21f5,jp?0xcca9:0xccbc) ||
    !word(b,0x21f7,jp?0x4577:0x457d) ||
    !word(b,0x21f9,jp?0x4621:0x4627) ||
    !rd(b,0x21fb,&v) || v!=0x69 ||
    !word(b,0x21fc,jp?0x4204:0x4207) || !word(b,0x21fe,0x403f)) return -1;
 for(unsigned i=0;i<2;i++) {
  uint16_t pc=i?0xc466:0xc458;
  if(word(b,0x21e5,i?0xc46a:0xc45c) &&
     bytes(b,i?0xd07f:0xdac3,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,
        i?0x03:0x04,i?0x86:0x85},5)) {
   (void)pc;
   return (int)i;
  }
 }
 if (!jp && word(b,0x21e5u,0xc478u) &&
     bytes(b,0xd0b0u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x0f,0x73,0x36,0x20,0xb9},8))
  return 2;
 return -1;
}
bool theron_v1_native_game_command_far_target_frame(TheronV1SceneColdMappedBus *b,bool jp)
{ return command_far_kind(b,jp)>=0; }

static bool word(TheronV1SceneColdMappedBus *b,uint16_t a,uint16_t v)
{
 return bytes(b,a,(const uint8_t[]){(uint8_t)v,(uint8_t)(v>>8)},2);
}

/* The selected postcopy calls the same builder with a $C331 return.
 * Accept that return only with the complete original far frame beneath it. */
static bool jp_slot_builder_root(TheronV1SceneColdMappedBus *b,unsigned shift)
{
    return word(b,(uint16_t)(0x21e1u+shift),0xc2a8u) ||
        (shift==7u && word(b,0x21e8u,0xc331u) &&
         bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9));
}
static unsigned jp_slot_builder_shift(TheronV1SceneColdMappedBus *b)
{
    return word(b,0x21efu,0x5d4eu) && word(b,0x21f1u,0xc5e2u) &&
        (word(b,0x21e8u,0xc2a8u) || word(b,0x21e8u,0xc331u)) ? 7u:0u;
}
static uint16_t jp_slot_builder_return(TheronV1SceneColdMappedBus *b,unsigned shift)
{
    return shift==7u && jp_slot_builder_root(b,shift) && word(b,0x21e8u,0xc331u)
        ? 0xc331u:0xc2a8u;
}

/* $D7D7/$D7EA has one inline bank byte. The following $85,$BB
 * is STA $BB, and the saved context is a seven-byte RAM transfer. */
bool theron_v1_native_game_command_reference_gateway_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    uint8_t v;
    uint16_t caller=jp?0xd7d7u:0xd7eau, selected=jp?0xcc92u:0xcca5u;
    return b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[3]>=0x68u && b->mpr[3]<=0x87u && b->mpr[6]==0x6au &&
        b->mpr[7]==0 && rd(b,0x4036,&v) && v==(jp?0x4a:0x50) &&
        bytes(b,caller,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x07,0x85,0xbb},6) &&
        bytes(b,selected,(const uint8_t[]){0x20,(uint8_t)caller,(uint8_t)(caller>>8)},3) &&
        word(b,0x21f5u,(uint16_t)(selected+2u)) &&
        word(b,0x21f7u,jp?0x4577u:0x457du) &&
        word(b,0x21f9u,jp?0x4621u:0x4627u) &&
        rd(b,0x21fbu,&v) && v==0x69u &&
        word(b,0x21fcu,jp?0x4204u:0x4207u) && word(b,0x21feu,0x403fu);
}

bool theron_v1_native_game_command_reference_exit_frame(
    TheronV1SceneColdMappedBus *b,bool jp)
{
    uint8_t v;
    return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
        b->mpr[6]==0x6a && b->mpr[7]==0 &&
        rd(b,0x4036,&v) && v==(jp?0x4a:0x50) &&
        bytes(b,jp?0xcc9au:0xccadu,(const uint8_t[]){0xad,jp?0xfb:0xfc,0x2e,
            0xd0,0x06,0xa6,0xba,0x20,0x02,0xc0,0x60,0xa9,0xa0,0x20,
            jp?0x3f:0x52,0xcd,0x60},17) &&
        bytes(b,jp?0xcd3fu:0xcd52u,(const uint8_t[]){0x20,jp?0x3a:0x40,
            0x45,0x03,0x85,0xbb,0xa5},7) &&
        word(b,0x21f5u,jp?0xcca9u:0xccbcu) &&
        word(b,0x21f7u,jp?0x4577u:0x457du) &&
        word(b,0x21f9u,jp?0x4621u:0x4627u) &&
        rd(b,0x21fbu,&v) && v==0x69 &&
        word(b,0x21fcu,jp?0x4204u:0x4207u) && word(b,0x21feu,0x403fu);
}

bool theron_v1_native_game_command_slot_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t v;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[3]>=0x68 && b->mpr[3]<=0x87 &&
  b->mpr[6]==0x6e && b->mpr[7]==0 &&
  rd(b,0x4036,&v) && v==(jp?0x4a:0x50) &&
  bytes(b,jp?0x5d8bu:0x5d8du,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x9a,0xca,0x60},6) &&
  bytes(b,0xca9au,(const uint8_t[]){0x64,0x38,0x64,0x39,0x20,jp?0x3a:0x40,0x45,0x09},8) &&
  word(b,0x21ebu,jp?0x4621u:0x4627u) && rd(b,0x21edu,&v) && v==0x6a &&
  word(b,0x21eeu,jp?0x5d8fu:0x5d91u) && word(b,0x21f0u,jp?0xcdbcu:0xcdcfu) &&
  word(b,0x21f3u,jp?0x4577u:0x457du) &&
  word(b,0x21f5u,jp?0xcca9u:0xccbcu) &&
  word(b,0x21f7u,jp?0x4577u:0x457du) &&
  word(b,0x21f9u,jp?0x4621u:0x4627u) && rd(b,0x21fbu,&v) && v==0x69 &&
  word(b,0x21fcu,jp?0x4204u:0x4207u) && word(b,0x21feu,0x403fu);
}
bool theron_v1_native_game_command_builder_post_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 int kind=command_far_kind(b,jp);
 if(kind<0 || !cpu || !cycles || cpu->sp!=0xdfu || (cpu->p&0x28u)) return false;
 uint8_t first[sizeof builder_post_first];
 builder_post_code(first,jp);
 const uint8_t *code=kind?builder_post_second:first;
 unsigned size=kind?sizeof builder_post_second:sizeof first;
 uint16_t base=kind?0xd08fu:0xdadau;
 unsigned off=(uint16_t)(cpu->pc-base);
 if(off>=size || !bytes(b,base,code,size)) return false;
 TheronV1ColdCpu c=*cpu;
 uint8_t lo,hi,v; unsigned n;
 switch(off) {
 case 0: c.y=4; nz(&c,c.y); c.pc+=2; n=2; break;
 case 2:
  if(!rd(b,0x203a,&lo) || !rd(b,0x203b,&hi) ||
     !rd(b,(uint16_t)((lo|((uint16_t)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 4:
  if(!wr(b,kind?0x20b9u:0x20b8u,c.a)) return false;
  c.pc+=2; n=4; break;
 case 6: c.a=kind?2u:12u; nz(&c,c.a); c.pc+=2; n=2; break;
 case 8:
  if(kind) {
   if(!wr(b,0x208b,c.a)) return false;
   c.pc+=2; n=4; break;
  }
  /* The first caller enters the MPR3 mapper. */
  if(!push(b,&c,(uint8_t)((c.pc+2u)>>8)) || !push(b,&c,(uint8_t)(c.pc+2u)))
   return false;
  c.pc=jp?0x44e7u:0x44edu; n=7; break;
 case 10:
  if(!kind || !rd(b,0xcac7,&c.y)) return false;
  nz(&c,c.y); c.pc+=3; n=5; break;
 case 13:
  if(!kind || !rd(b,(uint16_t)(0xcac7u+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 16:
  if(!kind || !wr(b,0x208a,c.a)) return false;
  c.pc+=2; n=4; break;
 case 18: case 20: case 22:
  if(!kind || !rd(b,off==18?0x20b9u:off==20?0x20bbu:0x20bau,&v))
   return false;
  if(off==18) c.a=v;
  else if(off==20) c.x=v;
  else c.y=v;
  nz(&c,v); c.pc+=2; n=4; break;
 case 24:
  if(!kind || !push(b,&c,(uint8_t)((c.pc+2u)>>8)) ||
     !push(b,&c,(uint8_t)(c.pc+2u))) return false;
  c.pc=0xcf8fu; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_game_command_far_transfer_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,bool jp,unsigned ratio)
{
 if(!t || t->active || !cpu || (cpu->p&0x28u) ||
    (cpu->pc!=0xdac9u && cpu->pc!=0xdad0u) || cpu->sp!=0xdfu ||
    (ratio!=3u && ratio!=12u) || command_far_kind(b,jp)!=0 ||
    !word(b,0x21e0u,jp?0x4577u:0x457du) ||
    !bytes(b,0xdac9u,(const uint8_t[]){0x73,0x36,0x20,0xba,0x20,0x02,0x00,
       0x73,0xcd,0x27,0x36,0x20,0x02,0x00,0x20,jp?0x42:0x47,0x51},17)) return false;
 uint16_t src=cpu->pc==0xdac9u ? 0x2036u : 0x27cdu;
 uint16_t dst=cpu->pc==0xdac9u ? 0x20bau : 0x2036u;
 uint8_t v;
 for(unsigned i=0;i<2;i++)
  if(!rd(b,(uint16_t)(src+i),&v) || !rd(b,(uint16_t)(dst+i),&v)) return false;
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,
     .len=2,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}

bool theron_v1_native_game_command_far_target_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 int kind=command_far_kind(b,jp);
 if(kind<0 || !cpu || !cycles || (cpu->p&0x28u)) return false;
 uint16_t base=kind?0xd07fu:0xdac3u;
 const uint8_t first[]={0x20,jp?0x3a:0x40,0x45,kind?0x03:0x04,kind?0x86:0x85};
 if(!bytes(b,base,first,sizeof first)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(c.pc==base) {
  if(c.sp!=0xe1u) return false;
  uint16_t raw=(uint16_t)(base+2u);
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=jp?0x453a:0x4540; n=7;
 } else {
  if(c.sp!=0xdfu || !word(b,0x21e0u,jp?0x4577u:0x457du)) return false;
  if((!kind && c.pc==0xdad7u) || (kind && c.pc==0xd08cu)) {
   /* The selected source JSR enters the existing bank-$68 tile builder.
    * Its own mapper/return remains a separate owner. */
   if(!bytes(b,c.pc,(const uint8_t[]){0x20,jp?0x42:0x47,0x51},3)) return false;
   uint16_t raw=(uint16_t)(c.pc+2u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=jp?0x5142u:0x5147u; n=7;
  } else if(!kind) {
   if(c.pc!=0xdac7u || !bytes(b,0xdac7u,(const uint8_t[]){0x85,0xb9},2) ||
      !wr(b,0x20b9u,c.a)) return false;
   c.pc=0xdac9u; n=4; /* The following TII remains a separate timed owner. */
  } else {
   const uint8_t code[]={0x86,0xbb,0x84,0xba,0xad,0xc7,0xca,0xf0,0x23,
      0x20,jp?0x42:0x47,0x51};
   if(!bytes(b,0xd083u,code,sizeof code)) return false;
   switch(c.pc) {
   case 0xd083: if(!wr(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
   case 0xd085: if(!wr(b,0x20ba,c.y)) return false; c.pc+=2; n=4; break;
   case 0xd087: if(!rd(b,0xcac7,&c.a)) return false;
    nz(&c,c.a); c.pc+=3; n=5; break;
   case 0xd08a:
    if(c.p&2u) { c.pc=0xd0af; n=4; } else { c.pc=0xd08c; n=2; }
    break;
   case 0xd0af:
    if(!bytes(b,0xd0af,(const uint8_t[]){0x60},1) ||
       !pop(b,&c,&lo) || !pop(b,&c,&hi) ||
       (uint16_t)(lo|((uint16_t)hi<<8))!=(jp?0x4577u:0x457du)) return false;
    c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
   default: return false; /* $D08C is a separate mapper call. */
   }
  }
 }
 (void)v;
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_game_command_slot_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !theron_v1_native_game_command_slot_frame(b,jp)) return false;
 /* Resolve the matched slot into the ground descriptor. Two mapper
  * calls preserve the original accumulator and status on return. */
 if(cpu->pc>=0xcbc2u && cpu->pc<0xcbdfu) {
  const uint8_t code[]={0xa5,0xb9,0x20,jp?0xe7:0xed,0x44,0xa0,0x00,
   0xb1,0xb7,0xaa,0xc8,0xb1,0xb7,0xa8,0xa9,0x0c,0x20,jp?0xe7:0xed,0x44,
   0x98,0xa0,0x01,0x91,0x3a,0x88,0x8a,0x91,0x3a,0x4c,0x70,0xcc};
  unsigned off=cpu->pc-0xcbc2u,len=1;
  switch(cpu->pc) {
  case 0xcbc2: case 0xcbc7: case 0xcbc9: case 0xcbcd:
  case 0xcbd0: case 0xcbd6: case 0xcbd8: case 0xcbdc: len=2; break;
  case 0xcbc4: case 0xcbd2: case 0xcbde: len=3; break;
  case 0xcbcb: case 0xcbcc: case 0xcbcf: case 0xcbd5:
  case 0xcbda: case 0xcbdb: break;
  default: return false;
  }
  /* The following JMP is the handoff to $CC70. */
  if(cpu->sp!=0xe6u || off+len>sizeof code || !bytes(b,cpu->pc,code+off,len))
   return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
  switch(c.pc) {
  case 0xcbc2: if(!rd(b,0x20b9u,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcbc4: case 0xcbd2: {
   uint16_t raw=(uint16_t)(c.pc+2u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=jp?0x44e7u:0x44edu; n=7; break;
  }
  case 0xcbc7: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xcbc9: case 0xcbcd:
   if(!rd(b,0x20b7u,&lo) || !rd(b,0x20b8u,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xcbcb: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 0xcbcc: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcbcf: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcbdb: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcbd0: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcbd5: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcbd6: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xcbd8: case 0xcbdc:
   if(!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
      !wr(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a)) return false;
   c.pc+=2; n=7; break;
  case 0xcbda: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcbde: c.pc=0xcc70u; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if(cpu->pc>=0xcbe1u && cpu->pc<0xcbebu) {
  const uint8_t code[]={0xc2,0xb1,0x3a,0x85,0x38,0xc8,0xb1,0x3a,0x85,0x39};
  unsigned off=cpu->pc-0xcbe1u,len=cpu->pc==0xcbe1u || cpu->pc==0xcbe6u?1u:2u;
  if(cpu->sp!=0xe6u || off+len>sizeof code || !bytes(b,cpu->pc,code+off,len))
   return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
  switch(c.pc) {
  case 0xcbe1: c.y=0; ++c.pc; n=2; break;
  case 0xcbe2: case 0xcbe7:
   if(!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xcbe4: case 0xcbe9:
   if(!wr(b,c.pc==0xcbe4u?0x2038u:0x2039u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xcbe6: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* A second square call uses the same source with a different
  * return address. The following instructions write the bitmap and
  * prepare the next drawing call. */
 if(cpu->pc>=0xcb11u && cpu->pc<0xcb46u) {
  const uint8_t code[]={
   0x20,jp?0xc7:0xcc,0x50,0xc2,0xb1,0x14,0x29,0xef,0x91,0x14,
   0xa5,0x3a,0x8d,jp?0x3b:0x3d,0x5b,0x18,0x69,0x02,0x8d,jp?0x39:0x3b,0x5b,
   0xa5,0x3b,0x8d,jp?0x3c:0x3e,0x5b,0x69,0x00,0x8d,jp?0x3a:0x3c,0x5b,
   0xa9,0x0c,0x20,jp?0xe7:0xed,0x44,0xa9,0x6e,0x38,0xe5,0xb5,
   0xaa,0xa9,0x02,0xe5,0xb6,0xa8,0x8a,0x0a,0xaa,0x98,0x2a,0xa8};
  unsigned off=cpu->pc-0xcb11u,len=1;
  switch(cpu->pc) {
  case 0xcb11: case 0xcb1d: case 0xcb23: case 0xcb28:
  case 0xcb2d: case 0xcb32: len=3; break;
  case 0xcb15: case 0xcb17: case 0xcb19: case 0xcb1b:
  case 0xcb21: case 0xcb26: case 0xcb2b: case 0xcb30:
  case 0xcb35: case 0xcb38: case 0xcb3b: case 0xcb3d: len=2; break;
  case 0xcb14: case 0xcb20: case 0xcb3a: case 0xcb3f:
  case 0xcb37: case 0xcb40: case 0xcb41: case 0xcb42: case 0xcb43:
  case 0xcb44: case 0xcb45: break;
  default: return false;
  }
  if(cpu->sp!=0xe6u || off+len>sizeof code || !bytes(b,cpu->pc,code+off,len))
   return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v,carry;
  switch(c.pc) {
  case 0xcb11:
   if(!push(b,&c,0xcbu) || !push(b,&c,0x13u)) return false;
   c.pc=jp?0x50c7u:0x50ccu; n=7; break;
  case 0xcb14: c.y=0; ++c.pc; n=2; break; /* CLY */
  case 0xcb15:
   if(!rd(b,0x2014u,&lo) || !rd(b,0x2015u,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xcb17: c.a&=0xefu; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcb19:
   if(!rd(b,0x2014u,&lo) || !rd(b,0x2015u,&hi) ||
      !wr(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a)) return false;
   c.pc+=2; n=7; break;
  case 0xcb1b: case 0xcb26:
   if(!rd(b,c.pc==0xcb1bu?0x203au:0x203bu,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcb1d: case 0xcb23: case 0xcb28: case 0xcb2d: {
   uint16_t addr=c.pc==0xcb1du?0x5b3bu:c.pc==0xcb23u?0x5b39u:
       c.pc==0xcb28u?0x5b3cu:0x5b3au;
   if(!wr(b,(uint16_t)(addr+(jp?0u:2u)),c.a)) return false;
   c.pc+=3; n=5; break;
  }
  case 0xcb20: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0xcb21: case 0xcb2b: adc(&c,c.pc==0xcb21u?2:0); c.pc+=2; n=2; break;
  case 0xcb30: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcb32:
   if(!push(b,&c,0xcbu) || !push(b,&c,0x34u)) return false;
   c.pc=jp?0x44e7u:0x44edu; n=7; break;
  case 0xcb35: c.a=0x6e; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcb37: c.p|=1u; ++c.pc; n=2; break;
  case 0xcb38: case 0xcb3d:
   if(!rd(b,c.pc==0xcb38u?0x20b5u:0x20b6u,&v)) return false;
   adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
  case 0xcb3a: case 0xcb42: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 0xcb3b: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcb3f: case 0xcb45: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcb40: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcb41:
   c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
   nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcb43: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
  case 0xcb44:
   carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
   c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; n=2; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* Recheck the ground descriptor after a sentinel or ground mismatch.
  * The two exits are the original $CBC2 and $CBE1 paths. */
 if(cpu->pc>=0xcbaau && cpu->pc<0xcbc2u) {
  const uint8_t code[]={0xa9,0x0c,0x20,jp?0xe7:0xed,0x44,0xc2,
    0xb1,0x3a,0xc5,0x36,0xd0,0x09,0xc8,0xb1,0x3a,0x29,0x3f,
    0xc5,0x37,0xf0,0x03,0x4c,0xe1,0xcb};
  unsigned off=cpu->pc-0xcbaau,len=2;
  switch(cpu->pc) {
  case 0xcbaf: case 0xcbb6: len=1; break;
  case 0xcbac: case 0xcbbf: len=3; break;
  case 0xcbaa: case 0xcbb0: case 0xcbb2: case 0xcbb4:
  case 0xcbb7: case 0xcbb9: case 0xcbbb: case 0xcbbd: break;
  default: return false;
  }
  if(cpu->sp!=0xe6u || off+len>sizeof code || !bytes(b,cpu->pc,code+off,len))
   return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
  switch(c.pc) {
  case 0xcbaa: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcbac:
   if(!push(b,&c,0xcbu) || !push(b,&c,0xaeu)) return false;
   c.pc=jp?0x44e7u:0x44edu; n=7; break;
  case 0xcbaf: c.y=0; ++c.pc; n=2; break;
  case 0xcbb0: case 0xcbb7:
   if(!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xcbb2: case 0xcbbb:
   if(!rd(b,c.pc==0xcbb2u?0x2036u:0x2037u,&v)) return false;
   cmp(&c,c.a,v); c.pc+=2; n=4; break;
  case 0xcbb4:
   if(!(c.p&2u)) { c.pc=0xcbbfu; n=4; } else { c.pc+=2; n=2; } break;
  case 0xcbb6: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcbb9: c.a&=0x3fu; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcbbd:
   if(c.p&2u) { c.pc=0xcbc2u; n=4; } else { c.pc+=2; n=2; } break;
  case 0xcbbf: c.pc=0xcbe1u; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* Compare the selected slot's two sentinel bytes and the ground
  * descriptor. The second mapper call is separately clocked. */
 if(cpu->pc>=0xcae6u && cpu->pc<0xcb11u) {
  const uint8_t code[]={
   0xa0,0x00,0xb1,0xb7,0xc9,0xfe,0xd0,0x1c,0xc8,0xb1,0xb7,
   0xc9,0xff,0xd0,0x15,0xa9,0x0c,0x20,jp?0xe7:0xed,0x44,
   0xc2,0xb1,0x3a,0xc5,0x36,0xd0,0x09,0xc8,0xb1,0x3a,
   0x29,0x3f,0xc5,0x37,0xf0,0x03,0x4c,0xaa,0xcb,
   0xa6,0xba,0xa4,0xbb};
  unsigned off=cpu->pc-0xcae6u,len=1;
  switch(cpu->pc) {
  case 0xcae6: case 0xcae8: case 0xcaea: case 0xcaec:
  case 0xcaef: case 0xcaf1: case 0xcaf3: case 0xcaf5:
  case 0xcafb: case 0xcafd: case 0xcaff: case 0xcb02:
  case 0xcb04: case 0xcb06: case 0xcb08: case 0xcb0d: case 0xcb0f:
   len=2; break;
  case 0xcaf7: case 0xcb0a: len=3; break;
  case 0xcaee: case 0xcafa: case 0xcb01: break;
  default: return false;
  }
  if(cpu->sp!=0xe6u || off+len>sizeof code ||
     !bytes(b,cpu->pc,code+off,len)) return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
  switch(c.pc) {
  case 0xcae6: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xcae8: case 0xcaef: case 0xcafb: case 0xcb02: {
   uint16_t zp=c.pc==0xcae8u || c.pc==0xcaefu?0x20b7u:0x203au;
   if(!rd(b,zp,&lo) || !rd(b,(uint16_t)(zp+1u),&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  }
  case 0xcaea: case 0xcaf1:
   cmp(&c,c.a,c.pc==0xcaeau?0xfeu:0xffu); c.pc+=2; n=2; break;
  case 0xcaec: case 0xcaf3: case 0xcaff:
   if(!(c.p&2u)) { c.pc=0xcb0au; n=4; } else { c.pc+=2; n=2; }
   break;
  case 0xcaee: case 0xcb01: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcaf5: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcaf7:
   if(!push(b,&c,0xcau) || !push(b,&c,0xf9u)) return false;
   c.pc=jp?0x44e7u:0x44edu; n=7; break;
  case 0xcafa: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags */
  case 0xcafd: case 0xcb06:
   if(!rd(b,c.pc==0xcafdu?0x2036u:0x2037u,&v)) return false;
   cmp(&c,c.a,v); c.pc+=2; n=4; break;
  case 0xcb04: c.a&=0x3fu; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcb08:
   if(c.p&2u) { c.pc=0xcb0du; n=4; } else { c.pc+=2; n=2; }
   break;
  case 0xcb0a: c.pc=0xcbaau; n=4; break;
  case 0xcb0d: case 0xcb0f:
   if(!rd(b,c.pc==0xcb0du?0x20bau:0x20bbu,&v)) return false;
   if(c.pc==0xcb0du) c.x=v; else c.y=v;
   nz(&c,v); c.pc+=2; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The selected slot's ground lookup returns here. The following
  * mapper call uses the original saved slot frame. */
 if(cpu->pc==0xcae1u || cpu->pc==0xcae3u) {
  const uint8_t code[]={0xa5,0xb9,0x20,jp?0xe7:0xed,0x44};
  if(cpu->sp!=0xe6u || !bytes(b,0xcae1u,code,sizeof code)) return false;
  TheronV1ColdCpu c=*cpu; unsigned n;
  if(c.pc==0xcae1u) {
   if(!rd(b,0x20b9u,&c.a)) return false;
   nz(&c,c.a); c.pc=0xcae3u; n=4;
  } else {
   if(!push(b,&c,0xcau) || !push(b,&c,0xe5u)) return false;
   c.pc=jp?0x44e7u:0x44edu; n=7;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* Direct selected-slot ground lookup after the square routine. */
 if(cpu->pc==0xcadau || cpu->pc==0xcadcu || cpu->pc==0xcadeu) {
  const uint8_t code[]={0x86,0xb5,0x84,0xb6,0x20,jp?0x4b:0x50,0x50};
  if(cpu->sp!=0xe6u || !bytes(b,0xcadau,code,sizeof code)) return false;
  TheronV1ColdCpu c=*cpu; unsigned n;
  if(c.pc==0xcadau || c.pc==0xcadcu) {
   if(!wr(b,c.pc==0xcadau?0x20b5u:0x20b6u,c.pc==0xcadau?c.x:c.y)) return false;
   c.pc+=2u; n=4;
  } else {
   if(!push(b,&c,0xcau) || !push(b,&c,0xe0u)) return false;
   c.pc=jp?0x504bu:0x5050u; n=7;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* The alternate slot path calls the original pointer reader. Its
  * nonempty branch hands off to the existing tile builder. */
 uint16_t pointer=jp?0x5179u:0x517eu;
 if(cpu->pc>=pointer && cpu->pc<=pointer+24u) {
  bool nested=cpu->sp==0xe3u && word(b,0x21e4u,0xcc4du);
  if(!(nested || (cpu->sp==0xe4u && word(b,0x21e5u,0xcbfbu))) ||
     !word(b,0x21e9u,jp?0x4577u:0x457du)) return false;
  uint32_t ph=UINT32_C(2166136261); uint8_t v;
  for(unsigned i=0;i<25u;i++) {
   if(!rd(b,(uint16_t)(pointer+i),&v)) return false;
   ph=(ph^v)*UINT32_C(16777619);
  }
  if(ph!=UINT32_C(0xf324c6ab)) return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
  switch(c.pc-pointer) {
  case 0: case 6:
   if(!rd(b,c.pc==pointer?0x2036u:0x2037u,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 8: cmp(&c,c.a,c.pc==pointer+2u?0xfeu:0xffu); c.pc+=2; n=2; break;
  case 4: case 10: {
   bool take=c.pc==pointer+4u?!(c.p&2u):!!(c.p&2u);
   c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==pointer+4u?4u:12u):0u));
   n=take?4:2; break;
  }
  case 12: {
   uint16_t raw=(uint16_t)(pointer+13u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=jp?0x5142u:0x5147u; n=8; break;
  }
  case 14: c.y=0; ++c.pc; n=2; break;
  case 15: case 20:
   if(!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 17: case 22:
   if(!wr(b,c.pc==pointer+17u?0x2036u:0x2037u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 19: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 24:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   unsigned raw=lo|((unsigned)hi<<8);
   if(raw!=(nested?0xcc4du:0xcbfbu)) return false;
   c.pc=(uint16_t)(raw+1u); n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 uint32_t hash=UINT32_C(2166136261); uint8_t v,lo,hi;
 for(unsigned i=0;i<48;i++) {
  if(!rd(b,(uint16_t)(0xca9au+i),&v)) return false;
  hash=(hash^v)*UINT32_C(16777619);
 }
 if(hash!=(jp?UINT32_C(0x546d9eaf):UINT32_C(0x54fd7d8c))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 uint16_t mapper=jp?0x44e7u:0x44edu;
 if(c.pc>=mapper && c.pc<=mapper+9u) {
  static const uint8_t code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
  if(!bytes(b,mapper,code,sizeof code) ||
     !(word(b,0x21e5u,0xcc51u) || word(b,0x21e5u,0xcc74u)) ||
     !word(b,0x21e9u,jp?0x4577u:0x457du)) return false;
  unsigned off=c.pc-mapper;
  unsigned sp=off==0u || off==9u?0xe4u:off==1u || off==8u?0xe3u:0xe2u;
  if(c.sp!=sp) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!rd(b,0x2000u,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   { unsigned raw=lo|((unsigned)hi<<8);
     if(raw!=0xcc51u && raw!=0xcc74u) return false;
     c.pc=(uint16_t)(raw+1u); }
   n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if(c.pc>=0xcc3cu && c.pc<=0xcc7eu) {
  if(!word(b,0x21e9u,jp?0x4577u:0x457du)) return false;
  uint32_t hash=UINT32_C(2166136261);
  for(unsigned i=0;i<68u;i++) {
   if(!rd(b,(uint16_t)(0xcc3cu+i),&v)) return false;
   hash=(hash^v)*UINT32_C(16777619);
  }
  if(hash!=(jp?UINT32_C(0x31c526ca):UINT32_C(0x6554198a))) return false;
  unsigned sp=(c.pc==0xcc3du || c.pc==0xcc44u || c.pc==0xcc4bu || c.pc==0xcc4eu)?0xe5u:0xe6u;
  if(c.sp!=sp) return false;
  switch(c.pc) {
  case 0xcc3c: if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
  case 0xcc3d: case 0xcc44: case 0xcc5d: case 0xcc69: {
   uint16_t src=c.pc==0xcc44u?0x20b3u:c.pc==0xcc5du?0x20b5u:0x203au;
   uint16_t dst=c.pc==0xcc44u || c.pc==0xcc5du?0x2036u:0x20b7u;
   uint8_t x,a,y;
   if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
   for(unsigned i=0;i<2u;i++)
    if(!rd(b,(uint16_t)(src+i),&v) || !wr(b,(uint16_t)(dst+i),v)) return false;
   if(!pop(b,&c,&x) || !pop(b,&c,&a) || !pop(b,&c,&y)) return false;
   c.x=x; c.a=a; c.y=y; c.pc+=7; n=29; break;
  }
  case 0xcc4b: case 0xcc4f: case 0xcc64: case 0xcc72: {
   uint16_t raw=(uint16_t)(c.pc+2u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=c.pc==0xcc4bu?pointer:c.pc==0xcc64u?(jp?0x5142u:0x5147u):mapper;
   n=7; break;
  }
  case 0xcc4e: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 0xcc52: case 0xcc75: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xcc54: case 0xcc59: case 0xcc70:
   if(!rd(b,c.pc==0xcc54u?0x2036u:c.pc==0xcc59u?0x2037u:0x20b9u,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcc56: case 0xcc5b: case 0xcc79: case 0xcc7e:
   if(!rd(b,0x20b7u,&lo) || !rd(b,0x20b8u,&hi) ||
      !wr(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a)) return false;
   c.pc+=2; n=7; break;
  case 0xcc58: case 0xcc7b: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xcc67: if(!wr(b,0x20b9u,c.a)) return false; c.pc+=2; n=4; break;
  case 0xcc77: case 0xcc7c:
   c.a=c.pc==0xcc77u?0xfeu:0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 if(c.pc==0xcbebu || c.pc==0xcbf2u || c.pc==0xcbf9u) {
  if(c.sp!=0xe6u || !word(b,0x21e9u,jp?0x4577u:0x457du)) return false;
  uint32_t bh=UINT32_C(2166136261);
  for(unsigned i=0;i<17u;i++) {
   if(!rd(b,(uint16_t)(0xcbebu+i),&v)) return false;
   bh=(bh^v)*UINT32_C(16777619);
  }
  if(bh!=(jp?UINT32_C(0x53025342):UINT32_C(0x62fa1dad))) return false;
  if(c.pc==0xcbf9u) {
   if(!push(b,&c,0xcbu) || !push(b,&c,0xfbu)) return false;
   c.pc=pointer; n=7;
  } else {
   uint16_t src=c.pc==0xcbebu?0x2036u:0x2038u;
   uint16_t dst=c.pc==0xcbebu?0x20b5u:0x2036u;
   uint8_t x,a,y;
   if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
   for(unsigned i=0;i<2u;i++)
    if(!rd(b,(uint16_t)(src+i),&v) || !wr(b,(uint16_t)(dst+i),v)) return false;
   if(!pop(b,&c,&x) || !pop(b,&c,&a) || !pop(b,&c,&y)) return false;
   c.x=x; c.a=a; c.y=y; c.pc+=7; n=29;
  }
  *cpu=c; *cycles=n; return true;
 }
 /* Resume the slot comparison after the original pointer reader.
  * The alternative exits are the sentinel handler, the pointer loop,
  * and the tile builder. */
 if(cpu->pc>=0xcbfcu && cpu->pc<=0xcc39u) {
  if(cpu->sp!=0xe6u || !word(b,0x21e9u,jp?0x4577u:0x457du)) return false;
  uint32_t hash=UINT32_C(2166136261); uint8_t v;
  for(unsigned i=0;i<64u;i++) {
   if(!rd(b,(uint16_t)(0xcbfcu+i),&v)) return false;
   hash=(hash^v)*UINT32_C(16777619);
  }
  if(hash!=(jp?UINT32_C(0xe4635efa):UINT32_C(0x0856cbb3))) return false;
  switch(c.pc) {
  case 0xcbfc: case 0xcc02: case 0xcc0a: case 0xcc10:
  case 0xcc16: case 0xcc1c:
   if(!rd(b,c.pc==0xcc02u || c.pc==0xcc10u || c.pc==0xcc1cu?0x2037u:0x2036u,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcbfe: case 0xcc06:
   if(!rd(b,c.pc==0xcbfeu?0x20b5u:0x20b6u,&v)) return false;
   cmp(&c,c.a,v); c.pc+=2; n=4; break;
  case 0xcc04: c.a&=0x3fu; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xcc0c: case 0xcc12: case 0xcc18: case 0xcc1e:
   cmp(&c,c.a,c.pc==0xcc0cu?0xfeu:0xffu); c.pc+=2; n=2; break;
  case 0xcc00: case 0xcc08: case 0xcc0e: case 0xcc14:
  case 0xcc1a: case 0xcc20: {
   bool equal=c.pc==0xcc08u || c.pc==0xcc14u || c.pc==0xcc20u;
   bool take=equal?!!(c.p&2u):!(c.p&2u);
   uint16_t dest=c.pc==0xcc00u?0xcc0au:c.pc==0xcc08u?0xcc2bu:
       c.pc==0xcc0eu?0xcc14u: c.pc==0xcc1au?0xcc20u:0xcc70u;
   c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
  }
  case 0xcc22: case 0xcc2b: case 0xcc32: {
   uint16_t src=c.pc==0xcc32u?0x2038u:0x2036u;
   uint16_t dst=c.pc==0xcc22u?0x2038u:c.pc==0xcc2bu?0x20b3u:0x2036u;
   uint8_t x,a,y;
   if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
   for(unsigned i=0;i<2u;i++)
    if(!rd(b,(uint16_t)(src+i),&v) || !wr(b,(uint16_t)(dst+i),v)) return false;
   if(!pop(b,&c,&x) || !pop(b,&c,&a) || !pop(b,&c,&y)) return false;
   c.x=x; c.a=a; c.y=y; c.pc+=7; n=29; break;
  }
  case 0xcc29: c.pc=0xcbf9u; n=4; break;
  case 0xcc39:
   if(!push(b,&c,0xccu) || !push(b,&c,0x3bu)) return false;
   c.pc=jp?0x5142u:0x5147u; n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 unsigned sp=c.pc<=0xca9eu?0xeau:c.pc<=0xcaa7u?
     (c.pc<=0xcaa4u?0xe8u:0xe7u):
     c.pc>=0xcc80u && c.pc<=0xcc86u?
       (c.pc==0xcc80u?0xe6u:c.pc<=0xcc83u?0xe7u:0xe8u):0xe6u;
 if(c.sp!=sp) return false;
 if(c.pc>=0xcaa2u &&
    (!word(b,0x21e9u,jp?0x4577u:0x457du))) return false;
 switch(c.pc) {
 case 0xca9a: case 0xca9c:
  if(!wr(b,c.pc==0xca9au?0x2038u:0x2039u,0)) return false;
  c.pc+=2; n=4; break;
 case 0xca9e:
  if(!push(b,&c,0xcau) || !push(b,&c,0xa0u)) return false;
  c.pc=jp?0x453au:0x4540u; n=7; break;
 case 0xcaa2: case 0xcaa5: case 0xcaa8: case 0xcaae: case 0xcabb:
  if(!rd(b,c.pc==0xcaa2u || c.pc==0xcaa8u?0x2036u:0x2037u,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcaa4: case 0xcaa7:
  if(!push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0xcaaa: case 0xcab0: cmp(&c,c.a,c.pc==0xcaaau?0xfeu:0xffu);
  c.pc+=2; n=2; break;
 case 0xcaac: case 0xcab2: case 0xcac2: {
  bool take=c.pc==0xcac2u?!(c.p&0x80u):!(c.p&2u);
  unsigned delta=c.pc==0xcaacu?4u:3u;
  c.pc=(uint16_t)(c.pc+2u+(take?delta:0u)); n=take?4:2; break;
 }
 case 0xcab4: c.pc=0xcc80u; n=4; break;
 case 0xcab7: case 0xcab9:
  if(!wr(b,c.pc==0xcab7u?0x20bau:0x20bbu,c.pc==0xcab7u?c.x:c.y)) return false;
  c.pc+=2; n=4; break;
 case 0xcabd: c.a&=0x3fu; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcabf: if(!wr(b,0x2037u,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcac1: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcac4: c.pc=0xcbebu; n=4; break;
 case 0xcac7:
  /* Original JSR to the tile builder; the callee is a separate owner. */
  if(!push(b,&c,0xcau) || !push(b,&c,0xc9u)) return false;
  c.pc=jp?0x5142u:0x5147u; n=7; break;
 case 0xcaca: case 0xcacc: case 0xcad3: case 0xcad5: case 0xcad7: {
  /* $5142/$5147 returns here with the saved slot pointer still on
   * the stack. The original copies $3A/$3B before the ground lookup. */
  const uint8_t tail[]={0x85,0xb9,0x73,0x3a,0x20,0xb7,0x20,0x02,0x00,
      0xa6,0xba,0xa4,0xbb,0x20,jp?0xc2:0xc7,0x4f};
  if(c.sp!=0xe6u || !bytes(b,0xcacau,tail,sizeof tail)) return false;
  if(c.pc==0xcacau) {
   if(!wr(b,0x20b9u,c.a)) return false;
   c.pc=0xcaccu; n=4;
  } else if(c.pc==0xcaccu) {
   uint8_t x,a,y;
   if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
   for(unsigned i=0;i<2u;i++)
    if(!rd(b,(uint16_t)(0x203au+i),&v) ||
       !wr(b,(uint16_t)(0x20b7u+i),v)) return false;
   if(!pop(b,&c,&x) || !pop(b,&c,&a) || !pop(b,&c,&y)) return false;
   c.x=x; c.a=a; c.y=y; c.pc=0xcad3u; n=29;
  } else if(c.pc==0xcad3u || c.pc==0xcad5u) {
   if(!rd(b,c.pc==0xcad3u?0x20bau:0x20bbu,&v)) return false;
   if(c.pc==0xcad3u) c.x=v; else c.y=v;
   nz(&c,v); c.pc+=2u; n=4;
  } else {
   if(!push(b,&c,0xcau) || !push(b,&c,0xd9u)) return false;
   c.pc=jp?0x4fc2u:0x4fc7u; n=7;
  }
  break;
 }
 case 0xcc80: case 0xcc81: case 0xcc83: case 0xcc84: case 0xcc86: {
  const uint8_t restore[]={0x68,0x85,0x37,0x68,0x85,0x36,0x60};
  if(!bytes(b,0xcc80u,restore,sizeof restore)) return false;
  if(c.pc==0xcc80u || c.pc==0xcc83u) {
   if(!pop(b,&c,&c.a)) return false;
   nz(&c,c.a); ++c.pc; n=4;
  } else if(c.pc==0xcc81u || c.pc==0xcc84u) {
   if(!wr(b,c.pc==0xcc81u?0x2037u:0x2036u,c.a)) return false;
   c.pc+=2; n=4;
  } else {
   uint8_t low,high;
   if(!pop(b,&c,&low) || !pop(b,&c,&high)) return false;
   if((unsigned)(low|((unsigned)high<<8))!=(jp?0x4577u:0x457du)) return false;
   c.pc=(uint16_t)((low|((unsigned)high<<8))+1u); n=7;
  }
  break;
 }
 default: return false;
 }
 (void)v; (void)lo; (void)hi;
 *cpu=c; *cycles=n; return true;
}

static uint16_t pose_stack(uint8_t sp,unsigned off);
/* The pose draw uses the same inline trampoline as the scene renderer. */
static bool pose_saved_bank(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{ uint8_t v; return rd(b,pose_stack(sp,off),&v) && v==0x6e; }
static bool pose_draw_helper_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,
                                    bool jp,bool final)
{
    uint16_t draw=jp?0xdbfau:0xdc0du, target=jp?0xd8ecu:0xd8ffu;
    unsigned n=final?5u:3u;
    return b->mpr[2]==0x68 && b->mpr[6]==0x6a &&
        bytes(b,draw,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x04},4) &&
        word(b,pose_stack(sp,1),draw+(final?3u:2u)) &&
        (!final || word(b,pose_stack(sp,3),jp?0x4577u:0x457du)) &&
        word(b,pose_stack(sp,n),target+49u) &&
        word(b,pose_stack(sp,n+2u),jp?0x4621u:0x4627u) &&
        word(b,pose_stack(sp,n+5u),0xc2d9u) &&
        pose_saved_bank(b,sp,n+4u);
}
/* The JP third bitmap descriptor retains the direct outline frame beneath
 * its separate bank-$6C inline helper. */
static bool jp_d13f_helper_frame(TheronV1SceneColdMappedBus *b)
{
    static const uint8_t outer[]={0x21,0x46,0x6a,0x30,0xdb,0x77,0x45,
        0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,
        0x04,0x42,0x3f,0x40};
    if (!b || !b->bound || b->mpr[6]!=0x6cu || b->mpr[2]!=0x68u ||
        b->mpr[5]!=0x70u || !bytes(b,0x4036,(const uint8_t[]){0x4a},1) ||
        !bytes(b,0xd13f,(const uint8_t[]){0x20,0x3a,0x45,0x01,0x86,0xbb},6))
        return false;
    return bytes(b,0x21ea,outer,sizeof outer);
}
/* The second selected US display keeps its BSR at $21E6 and
 * the enclosing caller from $21E8 after the $D15C return was consumed. */
static bool us_selected_setup_helper_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,
  0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,
  0x69,0x07,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
  b->mpr[5]==0x70u && b->mpr[6]==0x6cu && b->mpr[7]==0 &&
  bytes(b,0x21e8u,outer,sizeof outer) &&
  (word(b,0x21e6u,0xd184u) || word(b,0x21e6u,0xd19eu)) &&
  bytes(b,0xd1a6u,(const uint8_t[]){0x20,0x40,0x45,0x02,0x0a,0x0a},6);
}
static bool us_d1a6_helper_frame(TheronV1SceneColdMappedBus *b)
{
    return lusdt_frame(b,false) &&
        word(b,0x21e6u,0xd15cu) && word(b,0x21e8u,0x457du) &&
        bytes(b,0xd1a6u,(const uint8_t[]){0x20,0x40,0x45,0x02,0x0a,0x0a},6);
}
static bool jp_d1a6_helper_frame(TheronV1SceneColdMappedBus *b)
{
    return jp_d13f_helper_frame(b) &&
        word(b,0x21e6u,0xd15cu) && word(b,0x21e8u,0x4577u) &&
        bytes(b,0xd1a6u,(const uint8_t[]){0x20,0x3a,0x45,0x02,0x0a,0x0a},6);
}
/* The selected JP coordinate setup retains a BSR frame below the
 * inline helper. The outer frame is one of the two source-owned callers. */
static bool jp_selected_setup_helper_frame(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t direct[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 static const uint8_t nested[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
  0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
  0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
  b->mpr[2]==0x68 && b->mpr[5]==0x70 && b->mpr[6]==0x6c && b->mpr[7]==0 &&
  bytes(b,0x4036,(const uint8_t[]){0x4a},1) &&
  (bytes(b,0x21e8,direct,sizeof direct) || bytes(b,0x21e8,nested,sizeof nested)) &&
  bytes(b,0xd1a6,(const uint8_t[]){0x20,0x3a,0x45,0x02},4) &&
  (word(b,0x21e6,0xd184) || word(b,0x21e6,0xd19e));
}
/* The $C6AB caller leaves a distinct local return below the inline
 * gateway. The prepared form has consumed the original $C12E return. */
static bool low_wait_inline_frame(TheronV1SceneColdMappedBus *b,bool prepared)
{
 static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
     0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
 uint8_t v;
 return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
  b->mpr[5]==0x70u && b->mpr[6]==0x6au && b->mpr[7]==0 &&
  word(b,prepared?0x21e5u:0x21e7u,prepared?0xc12fu:0xc12eu) &&
  (!prepared || word(b,0x21e7u,0x4577u)) &&
  word(b,0x21e9u,0xc63fu) && word(b,0x21ebu,0xc6adu) &&
  word(b,0x21edu,0xdbacu) && bytes(b,0x21efu,outer,sizeof outer) &&
  rd(b,0x4036u,&v) && v==0x4au &&
  bytes(b,0xc6abu,(const uint8_t[]){0x20,0x3d,0xc6},3) &&
  bytes(b,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) &&
  bytes(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4);
}

/* A $DBD3 far call enters $CC85 with its own $4627/$6A frame.
 * The inline helper consumes the JSR word, then RTS returns to $4628. */
bool theron_v1_native_game_command_us_cc85_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned depth)
{
 static const uint8_t frame[]={0x27,0x46,0x6a,0xd7,0xdb,0x7d,0x45,0x6f,0xce,
  0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
 uint8_t v;
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[5]!=0x70 || b->mpr[6]!=0x6b ||
    b->mpr[7]!=0 || !rd(b,0x4036,&v) || v!=0x50 ||
    !bytes(b,0xcc85,(const uint8_t[]){0x20,0x40,0x45,0x04,0x86,0xbb},6)) return false;
 static const uint8_t scan[]={0x27,0x46,0x6a,0x5d,0xdc,0x7d,0x45,0x30,0xd9,
  0x27,0x46,0x6e,0xd9,0xc2,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,
  0x0c,0x42,0x3f,0x40};
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u));
 if(rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+4u)),&v) && v==0x5d) {
  for(unsigned i=0;i<sizeof scan;i++)
   if(!rd(b,(uint16_t)(0x2100u|(uint8_t)(at+i)),&v) || v!=scan[i]) return false;
  return true;
 }
 for(unsigned i=0;i<sizeof frame;i++)
  if(!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+depth+i+1u)),&v) || v!=frame[i])
   return false;
 return true;
}
/* The same post-wait call can retain the outer pose initializer frame. */
static bool postwait_outer_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t bank;
 static const uint8_t outer[]={0x00,0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,
  0x89,0x5d,0x09,0x42,0x3f,0x40};
 if(!jp) {
  static const uint8_t us[]={0x00,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,
   0x8b,0x5d,0x0c,0x42,0x3f,0x40};
  return b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
   b->mpr[6]==0x6eu && word(b,0x21edu,0x4627u) &&
   rd(b,0x21efu,&bank) && bank==0x6eu &&
   ((word(b,0x21f0u,0xc51eu) && bytes(b,0xc51au,(const uint8_t[]){0x20,0xe3,0x45,0x56,0xd1},5)) ||
    (word(b,0x21f0u,0xc558u) && bytes(b,0xc554u,(const uint8_t[]){0x20,0xe3,0x45,0x56,0xd1},5))) &&
   bytes(b,0x21f2u,us,sizeof us) &&
   bytes(b,0xd156u,(const uint8_t[]){0x20,0x40,0x45,0x06,0x86,0xbb},6);
 }
 return jp && b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
  b->mpr[6]==0x6eu && word(b,0x21edu,0x4621u) &&
  rd(b,0x21efu,&bank) && bank==0x6eu &&
  ((word(b,0x21f0u,0xc51eu) &&
    bytes(b,0xc51au,(const uint8_t[]){0x20,0xdd,0x45,0x56,0xd1},5)) ||
   (word(b,0x21f0u,0xc558u) &&
    bytes(b,0xc554u,(const uint8_t[]){0x20,0xdd,0x45,0x56,0xd1},5))) &&
  bytes(b,0x21f2u,outer,sizeof outer) &&
  bytes(b,0xd156u,(const uint8_t[]){0x20,0x3a,0x45,0x06,0x86,0xbb},6);
}
/* $D156 is reached through the $C51A far frame. The inline helper
 * consumes one argument byte, leaving the following instructions live. */
static bool postwait_helper_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 uint8_t bank;
 if(postwait_outer_frame(b,jp)) return true;
 if(!jp) return false;
 return jp && b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
  b->mpr[6]==0x6eu && word(b,0x21e6u,0x4621u) &&
  rd(b,0x21e8u,&bank) && bank==0x6eu &&
  ((word(b,0x21e9u,0xc51eu) &&
    bytes(b,0xc51au,(const uint8_t[]){0x20,0xdd,0x45,0x56,0xd1},5)) ||
   (word(b,0x21e9u,0xc558u) &&
    bytes(b,0xc554u,(const uint8_t[]){0x20,0xdd,0x45,0x56,0xd1},5))) &&
  bytes(b,0xd156u,(const uint8_t[]){0x20,0x3a,0x45,0x06,0x86,0xbb},6);
}
bool theron_v1_native_game_command_helper_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_game_command_helper_owns(b,cpu->pc,jp)) return false;
    bool postwait=postwait_helper_frame(b,jp);
    int command_far=b && b->mpr[6]==0x6f?command_far_kind(b,jp):-1;
    if (b && b->mpr[6]==0x6f && command_far<0 && !selected_draw_outer(b,jp)) return false;
    uint16_t base=jp?0x453au:0x4540u;
    uint8_t code[sizeof helper],v,lo,hi;
    regional_helper(code,jp);
    /* Validate the instruction about to execute. The two low operands
     * modified by $4558/$4563 (JP) are checked by the TDD case itself. */
    unsigned off=cpu->pc-base, len=1;
    switch (code[off]) {
    case 0x85: case 0x84: case 0x69: case 0xa9: case 0xa5:
    case 0xb1: case 0x65: case 0xe9: case 0xa4: len=2; break;
    case 0x8d: case 0xad: case 0x99: len=3; break;
    case 0xc3: len=7; break;
    default: break;
    }
    for (unsigned i=off;i<off+len;i++) {
        if (i==0x35u || i==0x37u) continue;
        if (!rd(b,(uint16_t)(base+i),&v) || v!=code[i]) return false;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
#define R(a,v) do { if (!rd(b,(a),&(v))) return false; } while (0)
#define W(a,v) do { if (!wr(b,(a),(v))) return false; } while (0)
    switch (off) {
    case 0:
        /* Only the live $CD87 JSR frame belongs to this helper instance. */
        R((uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),lo);
        R((uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),hi);
        unsigned slot_shift=jp_slot_builder_shift(b);
        bool jp_slot_query=jp && b->mpr[6]==0x6du && c.sp==(uint8_t)(0xdau+slot_shift) &&
            lo==0xc4u && hi==0x4fu && word(b,(uint16_t)(0x21ddu+slot_shift),0x503du) &&
            word(b,(uint16_t)(0x21dfu+slot_shift),0x5035u) &&
            jp_slot_builder_root(b,slot_shift) &&
            bytes(b,0x4fc2u,(const uint8_t[]){0x20,0x3a,0x45},3) &&
            bytes(b,0x503bu,(const uint8_t[]){0x20,0xc2,0x4f},3) &&
            bytes(b,0x5034u,(const uint8_t[]){0x44,0x05},2);
        bool us_square=!jp && b->mpr[6]==0x6du && lo==0xc9u && hi==0x4fu &&
            (c.sp==0xe1u || c.sp==0xdau) &&
            word(b,pose_stack(c.sp,3),0x5042u) &&
            word(b,pose_stack(c.sp,5),0x503au) &&
            (word(b,pose_stack(c.sp,7),0xc2a8u) ||
             (word(b,pose_stack(c.sp,7),0xc331u) &&
              bytes(b,0xc32fu,(const uint8_t[]){0x20,0x39,0x50},3))) &&
            word(b,pose_stack(c.sp,9),0x457du) &&
            word(b,pose_stack(c.sp,11),0x4627u) &&
            rd(b,pose_stack(c.sp,13),&v) && v==0x6eu &&
            word(b,pose_stack(c.sp,14),0x5d50u) &&
            word(b,pose_stack(c.sp,16),c.sp==0xe1u?0xc5e2u:0xc578u) &&
            bytes(b,0x4fc7u,(const uint8_t[]){0x20,0x40,0x45,0x03,0x44,0xea},6);
        bool jp_slot_io=b->mpr[6]==0x6du && c.sp==0xe2u &&
            lo==0xc4u && hi==0xc0u && word(b,0x21e5u,jp?0x4621u:0x4627u) &&
            bytes(b,0x21e7u,(const uint8_t[]){0x6d,0xc4,0xc4,jp?0x77:0x7d,0x45,
               jp?0x21:0x27,0x46,0x6e,jp?0x4e:0x50,0x5d,0xe2,0xc5},12) &&
            bytes(b,0xc0c2u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x04},4);
        if (us_square) {
            /* The inline length at $4FCA belongs to the copy helper. */
        } else if (jp_slot_io) {
            /* The inline $C0C2 descriptor retains the nested far frame. */
        } else if (jp_slot_query) {
            /* The builder's nested JSR is preserved beneath the inline frame. */
        } else if (!jp && b->mpr[6]==0x6bu && c.sp==0xe2u &&
            lo==0x87u && hi==0xccu && theron_v1_startup_slot_frame(b,false)) {
            /* The scan's far frame remains below the inline helper. */
        } else if (!jp && b->mpr[6]==0x6bu && c.sp==0xe7u &&
            lo==0x87u && hi==0xccu && theron_v1_native_game_command_us_cc85_frame(b,c.sp,2u)) {
            /* The $CC85 inline call retains the far wrapper frame. */
        } else if (b->mpr[6]==0x6fu) {
            uint16_t caller=command_far==2?0xd0b0u:command_far?0xd07fu:0xdac3u;
            bool second=(command_far==1 || command_far==2) && c.sp==0xdbu &&
                lo==0x91u && hi==0xcfu && word(b,0x21deu,command_far==2?0xd107u:0xd0a9u) &&
                word(b,0x21e0u,jp?0x4577u:0x457du) &&
                bytes(b,0xcf8fu,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x0a},4) &&
                bytes(b,command_far==2?0xd105u:0xd0a7u,(const uint8_t[]){0x20,0x8f,0xcf},3);
            if (!second && (command_far<0 || c.sp!=0xdfu ||
                (uint16_t)(lo|((uint16_t)hi<<8))!=caller+2u)) return false;
        } else if (b->mpr[6]==0x6au) {
            uint16_t caller=jp?0xcb9au:0xcbadu;
            const uint8_t call[]={0x20,jp?0x3a:0x40,0x45,0x0d,0x85,0xbb};
            uint16_t target=jp?0xd9fbu:0xda0eu;
            bool low_us_bat=!jp && c.sp==0xeau && lo==0x76u && hi==0xd9u && lub_frame(b,1);
            bool pose_draw=pose_draw_helper_frame(b,c.sp,jp,false);
            bool child=lo==(uint8_t)(target+2u) && hi==(uint8_t)((target+2u)>>8) &&
                bytes(b,target,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x03,0x86,0xbb},6) &&
                theron_v1_startup_5d50_frame(b,c.sp,2u,jp);
            bool low_exit_draw=!jp && c.sp==0xeau && lo==0xb1u && hi==0xd6u &&
                word(b,0x21edu,0xdbd2u) && word(b,0x21efu,0x457du) &&
                lub_loop_frame(b) && bytes(b,0xd6afu,(const uint8_t[]){0x20,0x40,0x45,0x07},4) &&
                bytes(b,0xdbd0u,(const uint8_t[]){0x20,0xaf,0xd6,0x20,0xe3,0x45},6);
            bool draw=c.sp==0xeeu && lo==(jp?0x9eu:0xb1u) &&
                hi==0xd6u && theron_v1_startup_scene_draw_frame(b,jp);
            bool reference=c.sp==0xf2u && lo==(jp?0xd9u:0xecu) &&
                hi==0xd7u && theron_v1_native_game_command_reference_gateway_frame(b,jp);
            bool exit_call=c.sp==0xf2u && lo==(jp?0x41:0x54) &&
                hi==0xcdu && theron_v1_native_game_command_reference_exit_frame(b,jp);
            /* Selected empty slot calls $D9FB/$DA0E with a three-byte
             * inline argument. The JSR at the selected caller remains
             * below this frame. */
            uint16_t empty=jp?0xce55u:0xce68u, follow=jp?0xd9fbu:0xda0eu;
            bool low_inline=jp && c.sp==0xeau && lo==0x63u && hi==0xd9u &&
                word(b,0x21edu,0xdae8u) && word(b,0x21efu,0x4577u) &&
                word(b,0x21f1u,0xce5cu) && word(b,0x21f3u,0x4577u) &&
                word(b,0x21f5u,0xcca9u) && word(b,0x21f7u,0x4577u) &&
                word(b,0x21f9u,0x4621u) && rd(b,0x21fbu,&v) && v==0x69u &&
                word(b,0x21fcu,0x4204u) && word(b,0x21feu,0x403fu) &&
                bytes(b,0xd961u,(const uint8_t[]){0x20,0x3a,0x45,0x01,0x86,0xbb},6);
            bool selected_empty=c.sp==0xeeu && lo==(uint8_t)(follow+2u) &&
                hi==(uint8_t)(follow>>8u) && word(b,0x21f1u,empty+7u) &&
                word(b,0x21f3u,jp?0x4577u:0x457du) &&
                word(b,0x21f5u,jp?0xcca9u:0xccbcu) &&
                word(b,0x21f7u,jp?0x4577u:0x457du) &&
                word(b,0x21f9u,jp?0x4621u:0x4627u) &&
                bytes(b,follow,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x03,0x86,0xbb},6) &&
                bytes(b,empty+5u,(const uint8_t[]){0x20,(uint8_t)follow,(uint8_t)(follow>>8),0x60},4);
            bool low_c63d=jp && c.sp==0xe8u && lo==0x2eu && hi==0xc1u &&
                word(b,0x21ebu,0xc63fu) && word(b,0x21edu,0xdb96u) &&
                word(b,0x21efu,0x4577u) && word(b,0x21f1u,0xce5cu) &&
                word(b,0x21f3u,0x4577u) && word(b,0x21f5u,0xcca9u) &&
                word(b,0x21f7u,0x4577u) && word(b,0x21f9u,0x4621u) &&
                rd(b,0x21fbu,&v) && v==0x69u && word(b,0x21fcu,0x4204u) &&
                word(b,0x21feu,0x403fu) &&
                bytes(b,0xdb94u,(const uint8_t[]){0x20,0x3d,0xc6},3) &&
                bytes(b,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) &&
                bytes(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4);
            bool low_wait=jp && c.sp==0xe6u && lo==0x2eu && hi==0xc1u &&
                low_wait_inline_frame(b,false);
            if (!low_exit_draw && !low_wait && !low_c63d && !low_us_bat && !low_inline && !pose_draw && !child && !reference && !draw && !exit_call && !selected_empty && (lo!=(uint8_t)(caller+2u) || hi!=0xcbu ||
                !bytes(b,caller,call,sizeof call))) return false;
        } else if (b->mpr[6]==0x6cu) {
            const uint8_t call[]={0x20,jp?0x3a:0x40,0x45,0x01,0x86,0xbb};
            const uint8_t startup[]={0x20,jp?0x3a:0x40,0x45,0x06,0x86,0xbb};
            bool us_d1f2=!jp && c.sp==0xe7u && lo==0xf4u && hi==0xd1u &&
                lub_us_d1f2_frame(b);
            bool original=lo==0xe6u && hi==0xd4u && bytes(b,0xd4e4,call,sizeof call);
            bool second=lo==0x61u && hi==0xd5u && bytes(b,0xd55f,startup,sizeof startup);
            bool object=lo==0xefu && hi==0xd2u &&
                theron_v1_startup_object_direction_helper_frame(b,c.sp,jp) &&
                bytes(b,0xd2ed,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x06,0x73,0x36},6);
            bool us_bitmap=!jp && c.sp==0xe7u && lo==0x41u && hi==0xd1u &&
                lusdt_frame(b,false) &&
                bytes(b,0xd13fu,(const uint8_t[]){0x20,0x40,0x45,0x01,0x86,0xbb},6);
            bool jp_bitmap=jp && c.sp==0xe7u && lo==0x41u && hi==0xd1u &&
                jp_d13f_helper_frame(b);
            bool us_rectangle=!jp && c.sp==0xe3u && lo==0xa8u && hi==0xd1u &&
                us_d1a6_helper_frame(b);
            bool us_selected=!jp && c.sp==0xe3u && lo==0xa8u && hi==0xd1u &&
                us_selected_setup_helper_frame(b);
            bool jp_rectangle=jp && c.sp==0xe3u && lo==0xa8u && hi==0xd1u &&
                jp_d1a6_helper_frame(b);
            bool jp_selected=jp && c.sp==0xe3u && lo==0xa8u && hi==0xd1u &&
                jp_selected_setup_helper_frame(b);
            if (!us_d1f2 && !original && !second && !object && !jp_bitmap && !jp_rectangle && !us_bitmap && !us_rectangle && !us_selected && !jp_selected) return false;
        } else if (b->mpr[6]==0x6bu) {
            uint16_t caller=jp?0xcc77u:0xcc85u;
            const uint8_t call[]={0x20,jp?0x3a:0x40,0x45,0x04,0x86,0xbb};
            uint16_t selected=jp?0xc7c6u:0xc7d4u;
            bool next=c.sp==0xebu && lo==(uint8_t)(selected+2u) &&
                hi==(uint8_t)(selected>>8u) && selected_c7_helper_frame(b,jp) &&
                bytes(b,selected,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x01,0x86,0xbb},6);
            uint16_t ground=jp?0xc710u:0xc71eu;
            bool ground_call=c.sp==0xe7u && lo==(uint8_t)(ground+2u) &&
                hi==(uint8_t)(ground>>8u) && word(b,0x21eau,jp?0xc810u:0xc81eu) &&
                word(b,0x21ecu,jp?0x4577u:0x457du) &&
                selected_c7_helper_frame(b,jp) &&
                bytes(b,ground,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x05,0x86,0xbb},6);
            uint16_t ground_draw=jp?0xc81eu:0xc82cu;
            bool ground_inline=c.sp==0xe7u && lo==(uint8_t)(ground_draw+2u) &&
                hi==(uint8_t)(ground_draw>>8u) &&
                word(b,0x21eau,jp?0xc819u:0xc827u) &&
                word(b,0x21ecu,jp?0x4577u:0x457du) &&
                selected_c7_helper_frame(b,jp) &&
                bytes(b,ground_draw,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x02,0x85,0xbb},6);
            uint16_t second_draw=jp?0xc85du:0xc86bu;
            bool second_inline=c.sp==0xe7u && lo==(uint8_t)(second_draw+2u) &&
                hi==(uint8_t)(second_draw>>8u) &&
                word(b,0x21eau,jp?0xc81cu:0xc82au) &&
                word(b,0x21ecu,jp?0x4577u:0x457du) &&
                selected_c7_helper_frame(b,jp) &&
                bytes(b,second_draw,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x02,0x86,0xbb},6);
            bool scan_slot=jp && c.sp==0xe2u && lo==0x79u && hi==0xccu &&
                theron_v1_startup_slot_frame(b,true) && bytes(b,0xcc77u,call,sizeof call);
            if (!scan_slot && !next && !ground_call && !ground_inline && !second_inline && (lo!=(uint8_t)(caller+2u) || hi!=0xccu ||
                !bytes(b,caller,call,sizeof call))) return false;
        } else if (b->mpr[6]==0x6du && lo==0x40u && hi==0xc2u) {
            uint8_t saved;
            if ((c.sp!=0xe9u && c.sp!=0xe2u) ||
                !bytes(b,0xc23eu,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x14},4) ||
                !word(b,pose_stack(c.sp,3),jp?0x4621u:0x4627u) ||
                !rd(b,pose_stack(c.sp,5),&saved) || saved!=0x6eu ||
                !word(b,pose_stack(c.sp,6),jp?0x5d4eu:0x5d50u) ||
                !word(b,pose_stack(c.sp,8),c.sp==0xe2u?0xc578u:0xc5e2u)) return false;
        } else if (b->mpr[6]==0x6du && lo==0x04u && hi==0xcfu) {
            if (!bytes(b,0xcf02u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x01,0x86,0xbb},6))
                return false;
        } else if (b->mpr[6]==0x6du && hi==(jp?0xdau:0xdbu)) {
            uint16_t caller=jp?0xda6du:0xdb9fu;
            const uint8_t call[]={0x20,jp?0x3a:0x40,0x45,jp?0x05:0x08,0x9c,0x76,0x28};
            if (lo!=(uint8_t)(caller+2u) || !bytes(b,caller,call,sizeof call))
                return false;
        } else if (b->mpr[6]==0x6eu) {
            /* The selected drawing loop calls $CC87 with the $CEAC
             * return below this inline JSR. */
            bool draw_scan=c.sp==0xd0u && lo==0x89u && hi==0xccu &&
                word(b,0x21d3u,0xceacu) && word(b,0x21d5u,jp?0x4577u:0x457du) &&
                selected_draw_outer(b,jp) &&
                bytes(b,0xcc87u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x0a,0x85,0xbb},6);
            bool draw_nested=c.sp==0xd4u && lo==0x27u && hi==0xceu &&
                selected_draw_outer(b,jp) &&
                bytes(b,0xce25u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x06,0x85,0xbb},6);
            bool slot=c.sp==0xe8u && lo==0xa0u && hi==0xcau &&
                theron_v1_native_game_command_slot_frame(b,jp);
            bool cf91=c.sp==0xebu && lo==0x93u && hi==0xcfu &&
                theron_v1_startup_cf91_frame(b,jp) &&
                bytes(b,0xcf91u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x06},4);
            bool visibility=lo==0x63u && hi==0xc7u &&
                bytes(b,0xc761u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x16,0x86},5);
            bool direction=lo==0x3du && hi==0xd7u &&
                bytes(b,0xd73bu,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x02,0x5a},5);
            /* The actor's $5D87 call adds a bank-$6D far frame below
             * $C143. The $CCFA path also saves A below the local JSR. */
            bool actor_init=false;
            if (!jp && (c.sp==0xedu || c.sp==0xecu) && lo==0x43u && hi==0xc1u &&
                word(b,pose_stack(c.sp,3),0x4627u) &&
                rd(b,pose_stack(c.sp,5),&v) && v==0x6du &&
                word(b,pose_stack(c.sp,6),0x5d8bu) &&
                bytes(b,0x5d87u,(const uint8_t[]){0x20,0xe3,0x45,0x41,0xc1},5) &&
                bytes(b,0xc141u,(const uint8_t[]){0x20,0x40,0x45,0x18,0x73},5)) {
                unsigned off=c.sp==0xedu?8u:9u;
                bool caller=c.sp==0xedu ?
                    (word(b,pose_stack(c.sp,8),0xce05u) || word(b,pose_stack(c.sp,8),0xcebbu)) :
                    word(b,pose_stack(c.sp,8),0xccfcu);
                actor_init=caller && word(b,pose_stack(c.sp,off+2u),0x4627u) &&
                    rd(b,pose_stack(c.sp,off+4u),&v) && v==0x69u &&
                    word(b,pose_stack(c.sp,off+5u),0x4102u);
            }
            bool main_init=c.sp==0xf4u && lo==0x43u && hi==0xc1u &&
                word(b,0x21f7u,jp?0x4621u:0x4627u) &&
                rd(b,0x21f9u,&v) && v==0x69u &&
                word(b,0x21fau,jp?0x5d89u:0x5d8bu) &&
                word(b,0x21fcu,jp?0x4209u:0x420cu) &&
                word(b,0x21feu,0x403fu) &&
                bytes(b,jp?0x5d85u:0x5d87u,
                      (const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x41,0xc1},5) &&
                bytes(b,0xc141u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x18,0x73},5);
            bool postwait_entry=postwait && c.sp==(postwait_outer_frame(b,jp)?0xeau:0xe3u) && lo==0x58u && hi==0xd1u;
            if (!draw_scan && !draw_nested && !slot && !cf91 && !visibility && !direction &&
                !main_init && !actor_init && !postwait_entry)
                return false;
        } else if (lo!=0x89u || hi!=0xcdu) return false;
        W(0x20d8,c.a); c.pc+=2; n=4; break;
    case 2: W(0x20d9,c.y); c.pc+=2; n=4; break;
    case 4: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 6: adc(&c,1); c.pc+=2; n=2; break;
    case 8: W(0x20d4,c.a); c.pc+=2; n=4; break;
    case 10: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 11: adc(&c,0); c.pc+=2; n=2; break;
    case 13: W(0x20d5,c.a); c.pc+=2; n=4; break;
    case 15: c.a=0x45; nz(&c,c.a); c.pc+=2; n=2; break;
    case 17: case 20: case 23: case 26:
        if (!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 18: c.a=jp?0x77:0x7d; nz(&c,c.a); c.pc+=2; n=2; break;
    case 21: R(0x20d5,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 24: R(0x20d4,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 27: c.y=0; ++c.pc; n=2; break; /* CLY does not change flags */
    case 28:
        R(0x20d4,lo); R(0x20d5,hi);
        R((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a);
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 30: W((uint16_t)(base+0x37u),c.a); c.pc+=3; n=5; break;
    case 33: c.p|=1u; ++c.pc; n=2; break;
    case 34: R(0x20d6,v); adc(&c,v); c.pc+=2; n=4; break;
    case 36: W(0x20d6,c.a); c.pc+=2; n=4; break;
    case 38: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 39:
        /* SBC #1 is ADC #$FE with the current carry. */
        adc(&c,0xfe); c.pc+=2; n=2; break;
    case 41: W((uint16_t)(base+0x35u),c.a); c.pc+=3; n=5; break;
    case 44: R((uint16_t)(base+0x37u),c.a); nz(&c,c.a); c.pc+=3; n=5; break;
    case 47: W((uint16_t)(0x22ffu+c.y),c.a); c.pc+=3; n=5; break;
    case 50: {
        R((uint16_t)(base+0x35u),lo); R((uint16_t)(base+0x37u),v);
        /* Zero denotes 65536 on hardware. Bound the observed short transfer
         * and reject anything outside main RAM instead of approximating it. */
        if (!v || v>32u) return false;
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<v;i++) {
            uint8_t x;
            if (!rd(b,(uint16_t)(0x20bbu-i),&x) ||
                !wr(b,(uint16_t)(0x2300u+lo-i),x)) return false;
        }
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc+=7; n=17u+6u*v; break;
    }
    case 57: R(0x20d9,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
    case 59: R(0x20d8,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 61:
        R((uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),lo);
        R((uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),hi);
        bool us_square_return=!jp && b->mpr[6]==0x6du && lo==0xcau && hi==0x4fu &&
            (c.sp==0xdfu || c.sp==0xd8u) &&
            word(b,pose_stack(c.sp,3),0x457du) &&
            word(b,pose_stack(c.sp,5),0x5042u) &&
            word(b,pose_stack(c.sp,7),0x503au) &&
            (word(b,pose_stack(c.sp,9),0xc2a8u) ||
             (word(b,pose_stack(c.sp,9),0xc331u) &&
              bytes(b,0xc32fu,(const uint8_t[]){0x20,0x39,0x50},3))) &&
            word(b,pose_stack(c.sp,11),0x457du) &&
            word(b,pose_stack(c.sp,13),0x4627u) &&
            rd(b,pose_stack(c.sp,15),&v) && v==0x6eu &&
            word(b,pose_stack(c.sp,16),0x5d50u) &&
            word(b,pose_stack(c.sp,18),c.sp==0xdfu?0xc5e2u:0xc578u) &&
            bytes(b,0x4fc7u,(const uint8_t[]){0x20,0x40,0x45,0x03,0x44,0xea},6);
        bool jp_io_return=b->mpr[6]==0x6du && c.sp==0xe0u &&
            lo==0xc5u && hi==0xc0u && word(b,0x21e3u,jp?0x4577u:0x457du) &&
            word(b,0x21e5u,jp?0x4621u:0x4627u) &&
            bytes(b,0x21e7u,(const uint8_t[]){0x6d,0xc4,0xc4,jp?0x77:0x7d,0x45,
              jp?0x21:0x27,0x46,0x6e,jp?0x4e:0x50,0x5d,0xe2,0xc5},12) &&
            bytes(b,0xc0c2u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x04},4);
        bool low_wait=jp && c.sp==0xe4u && lo==0x2fu && hi==0xc1u &&
            low_wait_inline_frame(b,true);
        bool slot_next=b->mpr[6]==0x6du && (c.sp==0xe7u || c.sp==0xe0u) &&
            lo==0x41u && hi==0xc2u &&
            word(b,pose_stack(c.sp,3),(jp?0x4577u:0x457du)) &&
            word(b,pose_stack(c.sp,5),(jp?0x4621u:0x4627u)) &&
            word(b,pose_stack(c.sp,8),(jp?0x5d4eu:0x5d50u)) &&
            word(b,pose_stack(c.sp,10),c.sp==0xe0u?0xc578u:0xc5e2u) &&
            bytes(b,0xc23eu,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x14},4);
        bool low_exit_draw=b->mpr[6]==0x6au && c.sp==0xe8u &&
            lo==0xb2u && hi==0xd6u && word(b,0x21ebu,0x457du) &&
            word(b,0x21edu,0xdbd2u) && lub_loop_frame(b) &&
            bytes(b,0xd6afu,(const uint8_t[]){0x20,0x40,0x45,0x07},4) &&
            bytes(b,0xdbd0u,(const uint8_t[]){0x20,0xaf,0xd6,0x20,0xe3,0x45},6);
        bool draw=b->mpr[6]==0x6au && c.sp==0xecu && hi==0xd6u &&
            lo==(jp?0x9fu:0xb2u) && theron_v1_startup_scene_draw_frame(b,jp);
        bool reference=b->mpr[6]==0x6au && c.sp==0xf0u &&
            lo==(jp?0xdau:0xedu) && hi==0xd7u &&
            word(b,0x21f3u,jp?0x4577u:0x457du) && theron_v1_native_game_command_reference_gateway_frame(b,jp);
        bool exit_return=b->mpr[6]==0x6au && c.sp==0xf0u &&
            lo==(jp?0x42:0x55) && hi==0xcdu &&
            theron_v1_native_game_command_reference_exit_frame(b,jp);
        bool slot=b->mpr[6]==0x6eu && c.sp==0xe6u &&
            lo==0xa1u && hi==0xcau && theron_v1_native_game_command_slot_frame(b,jp);
        uint16_t second_draw=jp?0xc85du:0xc86bu;
        bool second_inline=b->mpr[6]==0x6bu && c.sp==0xe5u &&
            lo==(uint8_t)(second_draw+3u) && hi==(uint8_t)(second_draw>>8u) &&
            word(b,0x21e8u,jp?0x4577u:0x457du) &&
            word(b,0x21eau,jp?0xc81cu:0xc82au) &&
            word(b,0x21ecu,jp?0x4577u:0x457du) && selected_c7_helper_frame(b,jp) &&
            bytes(b,second_draw,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x02,0x86,0xbb},6);
        uint16_t selected_base=jp?0xc7c6u:0xc7d4u;
        bool second_return=(command_far==1 || command_far==2) && c.sp==0xd9u &&
            lo==0x92u && hi==0xcfu && word(b,0x21dcu,jp?0x4577u:0x457du) &&
            word(b,0x21deu,command_far==2?0xd107u:0xd0a9u);
        bool command_return=command_far>=0 && c.sp==0xddu &&
            lo==(command_far==2?0xb3u:command_far?0x82u:0xc6u) && hi==(command_far?0xd0u:0xdau) &&
            word(b,0x21e0u,jp?0x4577u:0x457du);
        bool draw_nested=b->mpr[6]==0x6eu && c.sp==0xd2u &&
            lo==0x28u && hi==0xceu && word(b,0x21d5u,jp?0x4577u:0x457du) &&
            selected_draw_outer(b,jp) &&
            bytes(b,0xce25u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x06,0x85,0xbb},6);
        uint16_t ground_draw_pc=jp?0xc81eu:0xc82cu;
        bool ground_inline=b->mpr[6]==0x6bu && c.sp==0xe5u &&
            lo==(uint8_t)(ground_draw_pc+3u) && hi==(uint8_t)(ground_draw_pc>>8u) &&
            word(b,0x21e8u,jp?0x4577u:0x457du) &&
            word(b,0x21eau,jp?0xc819u:0xc827u) &&
            word(b,0x21ecu,jp?0x4577u:0x457du) && selected_c7_helper_frame(b,jp) &&
            bytes(b,ground_draw_pc,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x02,0x85,0xbb},6);
        bool selected_next=b->mpr[6]==0x6bu && c.sp==0xe9u &&
            lo==(uint8_t)(selected_base+3u) && hi==(uint8_t)(selected_base>>8u) &&
            selected_c7_helper_frame(b,jp);
        uint16_t ground=jp?0xc710u:0xc71eu;
        bool ground_return=b->mpr[6]==0x6bu && c.sp==0xe5u &&
            lo==(uint8_t)(ground+3u) && hi==(uint8_t)(ground>>8u) &&
            word(b,0x21e8u,jp?0x4577u:0x457du) &&
            word(b,0x21eau,jp?0xc810u:0xc81eu) &&
            word(b,0x21ecu,jp?0x4577u:0x457du) &&
            selected_c7_helper_frame(b,jp) &&
            bytes(b,ground,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x05,0x86,0xbb},6);
        bool selected_empty_return=b->mpr[6]==0x6au && c.sp==0xecu &&
            lo==(jp?0xfeu:0x11u) && hi==(jp?0xd9u:0xdau) &&
            word(b,0x21efu,jp?0x4577u:0x457du) &&
            word(b,0x21f1u,jp?0xce5cu:0xce6fu) &&
            word(b,0x21f3u,jp?0x4577u:0x457du) &&
            word(b,0x21f5u,jp?0xcca9u:0xccbcu) &&
            bytes(b,jp?0xd9fbu:0xda0eu,
                  (const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x03,0x86,0xbb},6);
        bool us_bitmap_return=!jp && b->mpr[6]==0x6cu && c.sp==0xe5u &&
            lo==0x42u && hi==0xd1u && word(b,0x21e8u,0x457du) &&
            lusdt_frame(b,false);
        bool jp_bitmap_return=jp && b->mpr[6]==0x6cu && c.sp==0xe5u &&
            lo==0x42u && hi==0xd1u && word(b,0x21e8u,0x4577u) &&
            jp_d13f_helper_frame(b);
        bool us_rectangle_return=!jp && b->mpr[6]==0x6cu && c.sp==0xe1u &&
            lo==0xa9u && hi==0xd1u && word(b,0x21e4u,0x457du) &&
            us_d1a6_helper_frame(b);
        bool us_selected_return=!jp && b->mpr[6]==0x6cu && c.sp==0xe1u &&
            lo==0xa9u && hi==0xd1u && word(b,0x21e4u,0x457du) &&
            us_selected_setup_helper_frame(b);
        bool jp_selected_return=jp && b->mpr[6]==0x6cu && c.sp==0xe1u &&
            lo==0xa9u && hi==0xd1u && jp_selected_setup_helper_frame(b);
        bool jp_rectangle_return=jp && b->mpr[6]==0x6cu && c.sp==0xe1u &&
            lo==0xa9u && hi==0xd1u && word(b,0x21e4u,0x4577u) &&
            jp_d1a6_helper_frame(b);
        bool low_us_bat_return=!jp && b->mpr[6]==0x6au && c.sp==0xe8u &&
            lo==0x77u && hi==0xd9u && lub_frame(b,2);
        bool low_return=jp && b->mpr[6]==0x6au && c.sp==0xe8u &&
            lo==0x64u && hi==0xd9u && word(b,0x21ebu,0x4577u) &&
            word(b,0x21edu,0xdae8u) && word(b,0x21efu,0x4577u) &&
            bytes(b,0xd961u,(const uint8_t[]){0x20,0x3a,0x45,0x01,0x86,0xbb},6);
        bool low_c63d_return=jp && b->mpr[6]==0x6au && c.sp==0xe6u &&
            lo==0x2fu && hi==0xc1u && word(b,0x21e9u,0x4577u) &&
            word(b,0x21ebu,0xc63fu) && word(b,0x21edu,0xdb96u) &&
            word(b,0x21efu,0x4577u) && word(b,0x21f1u,0xce5cu) &&
            word(b,0x21f3u,0x4577u) && word(b,0x21f5u,0xcca9u) &&
            word(b,0x21f7u,0x4577u) && word(b,0x21f9u,0x4621u) &&
            rd(b,0x21fbu,&v) && v==0x69u && word(b,0x21fcu,0x4204u) &&
            word(b,0x21feu,0x403fu) &&
            bytes(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4);
        bool us_d1f2_return=!jp && c.sp==0xe5u && lo==0xf5u && hi==0xd1u &&
            lub_us_d1f2_frame(b);
        bool postwait_return=postwait && c.sp==(postwait_outer_frame(b,jp)?0xe8u:0xe1u) && lo==0x59u && hi==0xd1u &&
            word(b,postwait_outer_frame(b,jp)?0x21ebu:0x21e4u,jp?0x4577u:0x457du);
        unsigned slot_return_shift=jp_slot_builder_shift(b);
        bool jp_slot_query_return=jp && b->mpr[6]==0x6du && c.sp==(uint8_t)(0xd8u+slot_return_shift) &&
            lo==0xc5u && hi==0x4fu && word(b,(uint16_t)(0x21dbu+slot_return_shift),0x4577u) &&
            word(b,(uint16_t)(0x21ddu+slot_return_shift),0x503du) &&
            word(b,(uint16_t)(0x21dfu+slot_return_shift),0x5035u) &&
            jp_slot_builder_root(b,slot_return_shift) &&
            bytes(b,0x4fc2u,(const uint8_t[]){0x20,0x3a,0x45},3);
        if (!us_square_return && !jp_io_return && !jp_slot_query_return && !us_d1f2_return && !postwait_return && !low_exit_draw && !low_wait && !slot_next && !low_c63d_return && !jp_selected_return && !us_selected_return && !us_rectangle_return && !jp_rectangle_return && !jp_bitmap_return && !us_bitmap_return && !low_us_bat_return && !low_return && !pose_draw_helper_frame(b,c.sp,jp,true) && !selected_empty_return && !ground_inline && !second_inline && !draw_nested && !reference && !draw && !exit_return && !slot && !command_return && !second_return && !selected_next && !ground_return && (b->mpr[6]==0x6cu ? !((lo==0xe7u && hi==0xd4u) ||
                                  (lo==0x62u && hi==0xd5u) ||
                                  (lo==0xf0u && hi==0xd2u)) :
            b->mpr[6]==0x6bu ? (lo!=(jp?0x7au:0x88u) || hi!=0xccu) :
            b->mpr[6]==0x6au ?
            !((lo==(jp?0x9du:0xb0u) && hi==0xcbu) ||
              (lo==(jp?0xfeu:0x11u) && hi==(jp?0xd9u:0xdau) &&
               bytes(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),
                     (const uint8_t[]){jp?0x77:0x7d,0x45},2) &&
               theron_v1_startup_5d50_frame(b,c.sp,4u,jp))) :
            b->mpr[6]==0x6eu ?
            !((lo==0x8au && hi==0xccu && c.sp==0xceu &&
                word(b,0x21d1u,jp?0x4577u:0x457du) &&
                word(b,0x21d3u,0xceacu) && selected_draw_outer(b,jp)) ||
              (lo==0x94u && hi==0xcfu && c.sp==0xe9u &&
                word(b,0x21ecu,jp?0x4577u:0x457du) &&
                theron_v1_startup_cf91_frame(b,jp)) ||
              (lo==0x44u && hi==0xc1u) || (lo==0x64u && hi==0xc7u) ||
              (lo==0x3eu && hi==0xd7u)) :
            !((lo==0x05u && hi==0xcfu) || (lo==0x8au && hi==0xcdu) ||
              (lo==(jp?0x70u:0xa2u) && hi==(jp?0xdau:0xdbu))))) return false;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return true;
}

/* Post-attribute coordinate decode. The two bank-$68 readers are
 * separate entry points; their JSR frames are checked on return. */
static bool post_attribute_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *c,bool jp,unsigned *cycles)
{
    const uint8_t post[]={0x48,0x20,jp?0x72:0x74,0x53,0xaa,0x20,jp?0x79:0x7b,0x53,
        0xa8,0x68,0xe4,0xb4,0xd0,0x0a,0xc4,0xb5,0xd0,0x06,0xc5,0xb0,
        0xd0,0x02,0xe6,0xa6,0x86,0xb4,0x84,0xb5,0x85,0xb0,0x20,0x2f,0xc7};
    const uint8_t readers[]={0xa0,2,0xb1,0x3a,0x29,0x1f,0x60,
        0xa0,2,0xb1,0x3a,0x4a,0x4a,0x4a,0x4a,0x4a,0x29,7,0x85,0xc4,
        0xc8,0xb1,0x3a,0x29,3,0x0a,0x0a,0x0a,0x05,0xc4,0x60};
    const uint8_t bitbranch[]={0x8f,0xa4,0x10};
    const uint8_t zero_call[]={0x20,0x4e,0xc1};
    uint16_t first=jp?0x5372u:0x5374u, second=first+7u;
    uint8_t lo,hi,v;
    unsigned n=0;
    if (c->pc>=0xc27du && c->pc<=0xc299u) {
        if (!bytes(b,0xc27d,post,sizeof post)) return false;
        switch(c->pc) {
        case 0xc27d: if (!push(b,c,c->a)) return false; ++c->pc; n=3; break;
        case 0xc27e: case 0xc282: {
            uint16_t ret=(uint16_t)(c->pc+2u);
            if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
            c->pc=c->pc==0xc27eu?first:second; n=7; break;
        }
        case 0xc281: c->x=c->a; nz(c,c->x); ++c->pc; n=2; break;
        case 0xc285: c->y=c->a; nz(c,c->y); ++c->pc; n=2; break;
        case 0xc286: if (!pop(b,c,&c->a)) return false; nz(c,c->a); ++c->pc; n=4; break;
        case 0xc287: case 0xc28b: case 0xc28f: {
            uint16_t addr=c->pc==0xc287u?0x20b4u:c->pc==0xc28bu?0x20b5u:0x20b0u;
            if (!rd(b,addr,&v)) return false;
            cmp(c,c->pc==0xc287u?c->x:c->pc==0xc28bu?c->y:c->a,v);
            c->pc+=2u; n=4; break;
        }
        case 0xc289: case 0xc28d: case 0xc291:
            if (!(c->p&2u)) { c->pc=0xc295u; n=4; }
            else { c->pc+=2u; n=2; } break;
        case 0xc293:
            if (!rd(b,0x20a6,&v) || !wr(b,0x20a6,(uint8_t)(v+1u))) return false;
            nz(c,(uint8_t)(v+1u)); c->pc+=2u; n=6; break;
        case 0xc295: case 0xc297: case 0xc299:
            if (!wr(b,c->pc==0xc295u?0x20b4u:c->pc==0xc297u?0x20b5u:0x20b0u,
                    c->pc==0xc295u?c->x:c->pc==0xc297u?c->y:c->a)) return false;
            c->pc+=2u; n=4; break;
        default: return false;
        }
    } else if (c->pc>=first && c->pc<first+31u) {
        if (!bytes(b,first,readers,sizeof readers)) return false;
        unsigned off=c->pc-first;
        if (off==0u || off==7u) { c->y=2; nz(c,c->y); c->pc+=2; n=2; }
        else if (off==2u || off==9u || off==21u) {
            if (!rd(b,0x203a,&lo) || !rd(b,0x203b,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c->y),&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=7;
        } else if (off==4u || off==16u || off==23u) {
            c->a&=off==4u?0x1fu:off==16u?7u:3u;
            nz(c,c->a); c->pc+=2; n=2;
        } else if ((off>=11u && off<=15u) || (off>=25u && off<=27u)) {
            if (off<=15u) { c->p=(uint8_t)((c->p&~1u)|(c->a&1u)); c->a>>=1; }
            else { c->p=(uint8_t)((c->p&~1u)|(c->a>>7)); c->a<<=1; }
            nz(c,c->a); ++c->pc; n=2;
        } else if (off==18u) {
            if (!wr(b,0x20c4,c->a)) return false;
            c->pc+=2; n=4;
        } else if (off==20u) { ++c->y; nz(c,c->y); ++c->pc; n=2; }
        else if (off==28u) {
            if (!rd(b,0x20c4,&v)) return false;
            c->a|=v; nz(c,c->a); c->pc+=2; n=4;
        } else if (off==6u || off==30u) {
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
                !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi) ||
                hi!=0xc2u || lo!=(off==6u?0x80u:0x84u)) return false;
            if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
            c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        } else return false;
    } else if (c->pc==0xc44cu) {
        if (!bytes(b,c->pc,bitbranch,sizeof bitbranch) || !rd(b,0x20a4,&v)) return false;
        c->pc=(v&1u)?0xc45fu:0xc44fu; n=(v&1u)?8u:6u;
    } else if (c->pc==0xc48bu) {
        if (!bytes(b,c->pc,zero_call,sizeof zero_call) ||
            !push(b,c,0xc4) || !push(b,c,0x8d)) return false;
        c->pc=0xc14eu; n=7;
    } else return false;
    *cycles=n; return true;
}

/* The selected command exits share a RAM-copy helper. Its TII is
 * clocked by the caller; this owner handles the surrounding instructions. */
static bool command_exit_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    bool jp,unsigned *cycles)
{
    const uint8_t call[]={0x20,0x2f,0xc7,0x20,jp?0x9d:0x9f,0x53};
    const uint8_t palette[]={0xa6,0xb0,0x4c,jp?0x6e:0x73,0x4f};
    const uint8_t copy[]={0x08,0x73,0xba,0x20,0x36,0x20,0x02,0x00,0x28,0x60};
    const uint8_t clear[]={0x73,0xba,0x20,0xcd,0x27,0x02,0x00,0xa5,0xb0};
    const uint8_t draw[]={0x20,0x4e,0xc1,0xa6,0xb4,0xa4,0xb5,0x20,jp?0xdd:0xe3,0x45};
    const uint8_t empty[]={0xa5,0xb4,0x8d,0xee,0x27,0xa5,0xb5,0x8d,0xef,0x27,
        0xa5,0xb0,0x8d,0xf0,0x27,0x20,jp?0x04:0x09,0x51};
    uint8_t lo,hi,v; unsigned n;
    if (c->pc==0xc29bu) {
        if (!bytes(b,0xc29b,call,sizeof call) || !bytes(b,0xc72f,palette,sizeof palette) ||
            !push(b,c,0xc2) || !push(b,c,0x9d)) return false;
        c->pc=0xc72f; n=7;
    } else if (c->pc==0xc72fu || c->pc==0xc731u) {
        if (!bytes(b,0xc72f,palette,sizeof palette) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi) ||
            !((lo==0x9du && hi==0xc2u) ||
              (lo==0xadu && hi==0xc5u && (jp ||
               (word(b,pose_stack(c->sp,3),0xc14du) &&
                bytes(b,0x21f3u,(const uint8_t[]){0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40},13)))) ||
              (jp && ((lo==0xfau && hi==0xc5u) || (lo==0xdbu && hi==0xc6u)))))
            return false;
        if (c->pc==0xc72fu) {
            if (!rd(b,0x20b0,&c->x)) return false;
            nz(c,c->x); c->pc+=2; n=4;
        } else { c->pc=jp?0x4f6e:0x4f73; n=4; }
    } else if (c->pc==0xc44fu || c->pc==0xc14fu) {
        /* The timed transfer owner must handle these instructions. */
        return false;
    } else if (c->pc==0xc456u) {
        if (!bytes(b,0xc44f,clear,sizeof clear) || !rd(b,0x20b0,&c->a)) return false;
        nz(c,c->a); c->pc+=2; n=4;
    } else if (c->pc==0xc45fu || c->pc==0xc462u || c->pc==0xc464u) {
        if (!bytes(b,0xc45f,draw,sizeof draw)) return false;
        if (c->pc==0xc45fu) {
            if (!push(b,c,0xc4) || !push(b,c,0x61)) return false;
            c->pc=0xc14e; n=7;
        } else if (c->pc==0xc462u) {
            if (!rd(b,0x20b4,&c->x)) return false;
            nz(c,c->x); c->pc+=2; n=4;
        } else {
            if (!rd(b,0x20b5,&c->y)) return false;
            nz(c,c->y); c->pc+=2; n=4;
        }
    } else if (c->pc==0xc14eu || c->pc==0xc156u || c->pc==0xc157u) {
        if (!bytes(b,0xc14e,copy,sizeof copy)) return false;
        unsigned off=c->pc==0xc14eu?1u:c->pc==0xc156u?2u:1u;
        uint8_t a=(uint8_t)(c->sp+off);
        if (!rd(b,(uint16_t)(0x2100u|a),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(a+1u)),&hi) ||
            !(((lo==0x61u || lo==0x6du || lo==0x8du) && hi==0xc4u) ||
              ((lo==0x85u || lo==0x95u || lo==0xcdu) && hi==0xc5u) ||
              (lo==0x61u && hi==0xc1u))) return false;
        if (c->pc==0xc14eu) {
            if (!push(b,c,(uint8_t)(c->p|0x10u))) return false;
            ++c->pc; n=3;
        } else if (c->pc==0xc156u) {
            if (!pop(b,c,&v)) return false;
            c->p=v; ++c->pc; n=4;
        } else {
            if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
            c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        }
    } else if (c->pc>=0xc48eu && c->pc<0xc49du) {
        if (!bytes(b,0xc48e,empty,sizeof empty)) return false;
        switch(c->pc) {
        case 0xc48e: case 0xc493: case 0xc498:
            if (!rd(b,c->pc==0xc48eu?0x20b4:c->pc==0xc493u?0x20b5:0x20b0,&c->a))
                return false;
            nz(c,c->a); c->pc+=2; n=4; break;
        case 0xc490: case 0xc495: case 0xc49a:
            if (!wr(b,c->pc==0xc490u?0x27ee:c->pc==0xc495u?0x27ef:0x27f0,c->a))
                return false;
            c->pc+=3; n=5; break;
        default: return false;
        }
    } else return false;
    *cycles=n; return true;
}

/* Continue the command exit to the next source-owned call. The far
 * descriptors are inline data and are left for the far gateway. */
static bool command_handoff_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    bool jp,unsigned *cycles)
{
    uint16_t palette=jp?0x4f6eu:0x4f73u, facing=jp?0x5104u:0x5109u;
    const uint8_t pal[]={0xe4,0x29,0xf0,0x34,0xa9,0x0c,0x20,jp?0xe7:0xed,0x44};
    const uint8_t face[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
    const uint8_t call_face[]={0x20,(uint8_t)facing,0x51,0x8d,0xf1,0x27};
    uint8_t far[]={0x20,jp?0xdd:0xe3,0x45,0xc3,0xfa};
    uint8_t v,lo,hi; unsigned n;
    if (c->pc==0xc458u || c->pc==0xc466u) {
        if (c->pc==0xc466u) { far[3]=0x7f; far[4]=0xf0; }
        if (!bytes(b,c->pc,far,sizeof far)) return false;
        uint16_t ret=(uint16_t)(c->pc+2u);
        if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
        c->pc=0x45ddu; if (!jp) c->pc=0x45e3u; n=7;
    } else if (c->pc>=palette && c->pc<palette+9u) {
        if (!bytes(b,palette,pal,sizeof pal)) return false;
        unsigned off=c->pc-palette;
        if (off==0u) {
            if (!rd(b,0x2029,&v)) return false;
            cmp(c,c->x,v); c->pc+=2; n=4;
        } else if (off==2u) {
            bool take=!!(c->p&2u);
            c->pc=(uint16_t)(c->pc+2u+(take?0x34u:0u)); n=take?4u:2u;
        } else if (off==4u) {
            c->a=0x0c; nz(c,c->a); c->pc+=2; n=2;
        } else if (off==6u) {
            uint16_t ret=(uint16_t)(c->pc+2u);
            if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
            c->pc=jp?0x44e7u:0x44edu; n=7;
        } else return false;
    } else if (c->pc==0xc49du || c->pc==0xc4a0u) {
        if (!bytes(b,0xc49d,call_face,sizeof call_face)) return false;
        if (c->pc==0xc49du) {
            if (!push(b,c,0xc4) || !push(b,c,0x9f)) return false;
            c->pc=facing; n=7;
        } else {
            if (!wr(b,0x27f1,c->a)) return false;
            c->pc+=3; n=5;
        }
    } else if (c->pc>=facing && c->pc<facing+sizeof face) {
        if (!bytes(b,facing,face,sizeof face) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi) ||
            lo!=0x9fu || hi!=0xc4u) return false;
        unsigned off=c->pc-facing;
        if (off==0u) {
            if (!rd(b,0x2037,&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=4;
        } else if (off>=2u && off<=4u) {
            unsigned carry=c->p&1u;
            c->p=(uint8_t)((c->p&~1u)|(c->a>>7));
            c->a=(uint8_t)((c->a<<1)|carry); nz(c,c->a); ++c->pc; n=2;
        } else if (off==5u) {
            c->a&=3u; nz(c,c->a); c->pc+=2; n=2;
        } else if (off==7u) {
            if (!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
            c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        } else return false;
    } else return false;
    *cycles=n; return true;
}

/* Resume the selected command after its far call. The inline far
 * descriptor has already been consumed by the gateway. The next far
 * instruction is left intact for its own owner. */
bool theron_v1_native_game_command_resume_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_game_command_slot_frame(b,jp)) return false;
    TheronV1ColdCpu c=*cpu;
    const uint8_t jp_code[]={0xd0,0x2c,0x20,0x4e,0xc1,0xa6,0xb4,0xa4,0xb5,
        0x20,0xdd,0x45,0x7f,0xf0};
    const uint8_t us_code[]={0x20,0x4e,0xc1,0xa6,0xb4,0xa4,0xb5,0xa9,0x02,
        0x20,0xe3,0x45,0xb0,0xf0};
    uint16_t start=jp?0xc45du:0xc46bu;
    if (!bytes(b,start,jp?jp_code:us_code,sizeof jp_code)) return false;
    uint8_t lo;
    unsigned n;
    if (c.pc>=0xc14eu && c.pc<=0xc157u) {
        /* PHP/TII/PLP/RTS. The TII itself is owned by the timed
         * transfer bridge and is never executed atomically here. */
        if (c.pc==0xc14fu) return false;
        return command_exit_step(b,cpu,jp,cycles);
    }
    if (c.sp!=0xe6u) return false;
    /* The Japanese second far call returns to the third draw setup.
     * Its third call is at $C474, with the same descriptor as US $C474. */
    if (jp && c.pc>=0xc46bu && c.pc<0xc474u) {
        const uint8_t next[]={0x20,0x4e,0xc1,0xa6,0xb4,0xa4,0xb5,0xa9,0x02,
                              0x20,0xdd,0x45,0xb0,0xf0};
        if (!bytes(b,0xc46bu,next,sizeof next)) return false;
        switch(c.pc) {
        case 0xc46b:
            if (!push(b,&c,0xc4) || !push(b,&c,0x6d)) return false;
            c.pc=0xc14e; n=7; break;
        case 0xc46e: case 0xc470:
            if (!rd(b,c.pc==0xc46eu?0x20b4u:0x20b5u,&lo)) return false;
            if (c.pc==0xc46eu) c.x=lo; else c.y=lo;
            nz(&c,lo); c.pc+=2; n=4; break;
        case 0xc472: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        default: return false;
        }
    } else if (jp && c.pc==0xc45du) {
        bool take=!(c.p&2u);
        c.pc=take?0xc48bu:0xc45fu; n=take?4u:2u;
    } else if (c.pc==(jp?0xc45fu:0xc46bu)) {
        uint16_t raw=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=0xc14e; n=7;
    } else if (c.pc==(jp?0xc462u:0xc46eu) || c.pc==(jp?0xc464u:0xc470u)) {
        if (!rd(b,c.pc==(jp?0xc462u:0xc46eu)?0x20b4u:0x20b5u,&lo)) return false;
        if (c.pc==(jp?0xc462u:0xc46eu)) c.x=lo; else c.y=lo;
        nz(&c,lo); c.pc+=2; n=4;
    } else if (!jp && c.pc==0xc472u) {
        c.a=2; nz(&c,c.a); c.pc+=2; n=2;
    } else return false;
    *cpu=c; *cycles=n; return true;
}

/* The selected command's collision checks and palette mapper. */
/* Palette expansion for the JP post-wait slot. The palette and normalize
 * routines share code with other callers, so retain the live slot frame. */
static bool postwait_palette_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,unsigned *cycles)
{
 static const uint8_t code[]={
  0x86,0x29,0xbd,0x1d,0x69,0x85,0x2d,0xbd,0x21,0x69,0x85,0x2e,
  0x8a,0x0a,0xaa,0xbd,0x91,0x6a,0x85,0x2a,0xbd,0x92,0x6a,0xa0,0x0c,
  0x20,0xa7,0x4f,0x85,0x2b,0x84,0x2c,0xbd,0x71,0x69,0x18,0x69,0x79,
  0x85,0x34,0xbd,0x72,0x69,0x69,0x69,0x85,0x35,0x60};
 static const uint8_t norm[]={0x29,0xff,0x10,0x06,0xc8,0x38,0xe9,0x20,0x80,0xf6,0x60};
 const uint8_t us_code[]={
  0x86,0x29,0xbd,0xf1,0x68,0x85,0x2d,0xbd,0xf5,0x68,0x85,0x2e,
  0x8a,0x0a,0xaa,0xbd,0x65,0x6a,0x85,0x2a,0xbd,0x66,0x6a,0xa0,0x0c,
  0x20,0xac,0x4f,0x85,0x2b,0x84,0x2c,0xbd,0x45,0x69,0x18,0x69,0x4d,
  0x85,0x34,0xbd,0x46,0x69,0x69,0x69,0x85,0x35,0x60};
 const uint8_t outer[]={0x4d,0xc1,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
     jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40};
 unsigned shift=jp?0u:5u;
 if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
     b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
     (!jp && b->mpr[3]!=0x74u) ||
     !bytes(b,(uint16_t)(0x4f77u+shift),jp?code:us_code,sizeof code) ||
     !bytes(b,(uint16_t)(0x4fa7u+shift),norm,sizeof norm))
  return false;
 TheronV1ColdCpu c=*cpu;
 c.pc=(uint16_t)(c.pc-shift);
 bool returned=false;
 bool nested=c.pc>=0x4fa7u && c.pc<=0x4fb1u;
 uint8_t lo,hi,v;
 unsigned frame=nested?2u:0u;
 uint8_t sp=(uint8_t)(c.sp+frame);
 if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&lo) ||
     !rd(b,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&hi) ||
     !((lo==0xadu && hi==0xc5u) || (lo==0xfau && hi==0xc5u) ||
       (lo==0xdbu && hi==0xc6u))) return false;
 uint16_t call=hi==0xc6u?0xc6d9u:lo==0xfau?0xc5f8u:0xc5abu;
 if (b->mpr[3]<0x68u || b->mpr[3]>0x87u ||
     !bytes(b,call,(const uint8_t[]){0x20,0x2f,0xc7},3)) return false;
 if (sp==0xf0u) {
  if (!bytes(b,0x21f3u,outer,sizeof outer)) return false;
 } else if (sp!=0xe9u || !word(b,0x21f0u,jp?0x4621u:0x4627u)) return false;
 if (nested && !word(b,pose_stack(c.sp,1),(uint16_t)(0x4f92u+shift))) return false;
 unsigned n;
 switch(c.pc) {
 case 0x4f77: if (!wr(b,0x2029,c.x)) return false; c.pc+=2; n=4; break;
 case 0x4f79: case 0x4f7e: case 0x4f86: case 0x4f8b: case 0x4f97: case 0x4f9f: {
  uint16_t base=c.pc==0x4f79?(jp?0x691d:0x68f1):c.pc==0x4f7e?(jp?0x6921:0x68f5):
   c.pc==0x4f86?(jp?0x6a91:0x6a65):c.pc==0x4f8b?(jp?0x6a92:0x6a66):
   c.pc==0x4f97?(jp?0x6971:0x6945):(jp?0x6972:0x6946);
  if (!rd(b,(uint16_t)(base+c.x),&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break; }
 case 0x4f7c: case 0x4f81: case 0x4f89: case 0x4f93: case 0x4f95:
 case 0x4f9d: case 0x4fa4:
  if (!wr(b,c.pc==0x4f7c?0x202d:c.pc==0x4f81?0x202e:c.pc==0x4f89?0x202a:
    c.pc==0x4f93?0x202b:c.pc==0x4f95?0x202c:c.pc==0x4f9d?0x2034:0x2035,
    c.pc==0x4f95?c.y:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x4f83: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
 case 0x4f84: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
  nz(&c,c.a); ++c.pc; n=2; break;
 case 0x4f85: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 0x4f8e: c.y=12; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0x4f90: if (!push(b,&c,0x4f)||!push(b,&c,(uint8_t)(0x92u+shift))) return false;
  c.pc=0x4fa7; n=7; break;
 case 0x4f9a: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x4f9b: case 0x4fa2: adc(&c,c.pc==0x4f9b?0x79u:0x69u); c.pc+=2; n=2; break;
 case 0x4fa6: case 0x4fb1:
  if (!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); returned=true; n=7; break;
 case 0x4fa7: nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4fa9: if (!(c.p&0x80u)) {c.pc=0x4fb1; n=4;}
  else {c.pc+=2; n=2;} break;
 case 0x4fab: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
 case 0x4fac: c.p|=1u; ++c.pc; n=2; break;
 case 0x4fad: c.a=(uint8_t)(c.a-0x20u); c.p=(uint8_t)((c.p&~1u)|((c.a<=0xdfu)?1u:0u));
  nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x4faf: c.pc=0x4fa7; n=4; break;
 default: return false;
 }
 if (!returned) c.pc=(uint16_t)(c.pc+shift);
 *cpu=c; *cycles=n; return true;
}

static bool command_post_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,
    bool jp,unsigned *cycles)
{
    uint16_t mapper=jp?0x44e7u:0x44edu;
    const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    uint8_t v,lo,hi; unsigned n=0;
    if (c->pc>=0xc4a3u && c->pc<0xc4dcu) {
        /* FNV-1a of the 57 authenticated instruction bytes in both tracks. */
        uint32_t hash=UINT32_C(2166136261);
        for (unsigned j=0;j<57;j++) {
            if (!rd(b,(uint16_t)(0xc4a3u+j),&v)) return false;
            hash=(hash^v)*UINT32_C(16777619);
        }
        if (hash!=UINT32_C(0x0d8f6d71)) return false;
        switch(c->pc) {
        case 0xc4a3: case 0xc4a9: case 0xc4af: case 0xc4bd:
        case 0xc4c3: case 0xc4d3:
            if (!rd(b,c->pc==0xc4a3u?0x20b0:c->pc==0xc4a9u?0x20b4:
                c->pc==0xc4afu?0x20b5:c->pc==0xc4bdu?0x20bb:
                c->pc==0xc4c3u?0x203f:0x20ad,&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=4; break;
        case 0xc4a5: case 0xc4ab: case 0xc4b1: case 0xc4c5: case 0xc4cf:
            if (!rd(b,c->pc==0xc4a5u?0x20af:c->pc==0xc4abu?0x20b6:
                c->pc==0xc4b1u?0x20b7:c->pc==0xc4c5u?0x20b1:0x20ac,&v))
                return false;
            cmp(c,c->a,v); c->pc+=2; n=4; break;
        case 0xc4b9: case 0xc4bf: case 0xc4d5:
            cmp(c,c->a,c->pc==0xc4d5u?0x0eu:0xffu); c->pc+=2; n=2; break;
        case 0xc4a7: case 0xc4ad: case 0xc4b3: case 0xc4bb:
        case 0xc4c1: case 0xc4c7: case 0xc4d1: case 0xc4d7: {
            bool take=c->pc==0xc4d7u ? !!(c->p&2u) : !(c->p&2u);
            uint16_t target=c->pc==0xc4bbu?0xc4c1u:c->pc==0xc4c1u?0xc4ccu:0xc4dcu;
            c->pc=take?target:(uint16_t)(c->pc+2u); n=take?4u:2u; break;
        }
        case 0xc4b5:
            if (!rd(b,0x20a8,&v) || !wr(b,0x20a8,(uint8_t)(v+1u))) return false;
            nz(c,(uint8_t)(v+1u)); c->pc+=2; n=6; break;
        case 0xc4b7:
            if (!rd(b,0x20ba,&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=4; break;
        case 0xc4cc:
            if (!rd(b,0x27f1,&c->a)) return false;
            nz(c,c->a); c->pc+=3; n=5; break;
        case 0xc4c9: case 0xc4d9: c->pc=0xc6fcu; n=4; break;
        default: return false;
        }
    } else if (c->pc==0xc5b2u || c->pc==(jp?0x5d5cu:0x5d5eu)) {
        uint16_t stub_pc=jp?0x5d5cu:0x5d5eu;
        const uint8_t call[]={0x20,(uint8_t)stub_pc,0x5d};
        const uint8_t stub[]={0x20,jp?0xdd:0xe3,0x45,0xcc,0xea,0x60};
        if (!bytes(b,0xc5b2,call,sizeof call) || !bytes(b,stub_pc,stub,sizeof stub))
            return false;
        uint16_t raw=c->pc==0xc5b2u?0xc5b4u:(uint16_t)(stub_pc+2u);
        if (!push(b,c,(uint8_t)(raw>>8)) || !push(b,c,(uint8_t)raw)) return false;
        c->pc=c->pc==0xc5b2u?stub_pc:(jp?0x45ddu:0x45e3u); n=7;
    } else if (jp && (c->pc==0xc5efu || c->pc==0xc5f1u ||
        c->pc==0xc5f3u || c->pc==0xc5f5u || c->pc==0xc5f8u || c->pc==0xc6d9u)) {
        static const uint8_t test[]={0xa5,0xad,0xc9,0x04,0xf0,0x03,0x4c,0xd9,0xc6,0x20,0x2f,0xc7};
        if (!bytes(b,0xc5efu,test,sizeof test) ||
            !bytes(b,0xc6d9u,(const uint8_t[]){0x20,0x2f,0xc7},3)) return false;
        switch(c->pc) {
        case 0xc5ef: if (!rd(b,0x20ad,&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=4; break;
        case 0xc5f1: cmp(c,c->a,4); c->pc+=2; n=2; break;
        case 0xc5f3: { bool take=!!(c->p&2u);
            c->pc=take?0xc5f8u:0xc5f5u; n=take?4:2; break; }
        case 0xc5f5: c->pc=0xc6d9u; n=4; break;
        case 0xc5f8: case 0xc6d9: {
            uint16_t ret=(uint16_t)(c->pc+2u);
            if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
            c->pc=0xc72fu; n=7; break; }
        default: return false;
        }
    } else if (jp && c->pc==0xc5a8u) {
        if (!bytes(b,0xc5a8u,(const uint8_t[]){0x4c,0xef,0xc5},3)) return false;
        c->pc=0xc5efu; n=4;
    } else if ((c->pc==0xc5abu || c->pc==0xc5aeu || c->pc==0xc5b0u)) {
        const uint8_t code[]={0x20,0x2f,0xc7,0xa6,0x40,0xa4,0x41,0x20,
            jp?0x5c:0x5e,0x5d};
        if (!bytes(b,0xc5ab,code,sizeof code)) return false;
        if (c->pc==0xc5abu) {
            if (!push(b,c,0xc5) || !push(b,c,0xad)) return false;
            c->pc=0xc72f; n=7;
        } else {
            if (!rd(b,c->pc==0xc5aeu?0x2040u:0x2041u,&v)) return false;
            if (c->pc==0xc5aeu) c->x=v; else c->y=v;
            nz(c,v); c->pc+=2; n=4;
        }
    } else if (c->pc>=0xc4e0u && c->pc<=0xc51au) {
        const uint8_t test[]={0xa5,0xba,0xc9,0xff,0xd0,0x04,0xa5,0xbb,
            0xc9,0xff,0xd0,0x70,0xa5,0xb2,0x48,0xad,jp?0x8e:0x8f,0x2d,
            0xc9,0x18,0x90,0x0b};
        const uint8_t position[]={0x85,0xb2,0xf0,0x1a,0xad,0x2b,0x29,0x38,
            0xed,0x2e,0x29,0x85,0x8a,0xad,0x2c,0x29,0xed,0x2f,0x29,
            0x85,0x8b,0xa6,0xb6,0xa4,0xb7,0x20,jp?0xdd:0xe3,0x45,0x56,0xd1};
        if (!bytes(b,0xc4e0,test,sizeof test) ||
            !bytes(b,0xc501,position,sizeof position)) return false;
        switch(c->pc) {
        case 0xc4e0: case 0xc4e6: case 0xc4ec:
            if (!rd(b,(uint16_t)(0x2000u|((c->pc==0xc4e0u)?0xbau:
                (c->pc==0xc4e6u)?0xbbu:0xb2u)),&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=4; break;
        case 0xc4e2: case 0xc4e8:
            cmp(c,c->a,0xff); c->pc+=2; n=2; break;
        case 0xc4e4: case 0xc4ea: {
            bool take=!(c->p&2u);
            uint16_t dest=c->pc==0xc4e4u?0xc4eau:0xc55cu;
            c->pc=take?dest:(uint16_t)(c->pc+2u); n=take?4:2; break;
        }
        case 0xc4ee: if (!push(b,c,c->a)) return false;
            ++c->pc; n=3; break;
        case 0xc4ef: if (!rd(b,jp?0x2d8e:0x2d8f,&c->a)) return false;
            nz(c,c->a); c->pc+=3; n=5; break;
        case 0xc4f2: cmp(c,c->a,0x18); c->pc+=2; n=2; break;
        case 0xc4f4: {
            bool take=!(c->p&1u);
            c->pc=take?0xc501u:0xc4f6u; n=take?4:2; break;
        }
        case 0xc501: if (!wr(b,0x20b2,c->a)) return false;
            c->pc+=2; n=4; break;
        case 0xc503: {
            bool take=!!(c->p&2u);
            c->pc=take?0xc51fu:0xc505u; n=take?4:2; break;
        }
        case 0xc505: case 0xc50e:
            if (!rd(b,c->pc==0xc505u?0x292bu:0x292cu,&c->a)) return false;
            nz(c,c->a); c->pc+=3; n=5; break;
        case 0xc508: c->p|=1u; ++c->pc; n=2; break;
        case 0xc509: case 0xc511:
            if (!rd(b,c->pc==0xc509u?0x292eu:0x292fu,&v)) return false;
            adc(c,(uint8_t)~v); c->pc+=3; n=5; break;
        case 0xc50c: case 0xc514:
            if (!wr(b,c->pc==0xc50cu?0x208au:0x208bu,c->a)) return false;
            c->pc+=2; n=4; break;
        case 0xc516: case 0xc518:
            if (!rd(b,c->pc==0xc516u?0x20b6u:0x20b7u,&v)) return false;
            if (c->pc==0xc516u) c->x=v; else c->y=v;
            nz(c,v); c->pc+=2; n=4; break;
        case 0xc51a: if (!push(b,c,0xc5) || !push(b,c,0x1c)) return false;
            c->pc=jp?0x45dd:0x45e3; n=7; break;
        default: return false;
        }
    } else if ((c->pc>=0xc4dcu && c->pc<=0xc4deu) ||
        (c->pc>=0xc55cu && c->pc<=0xc567u) || c->pc==0xc593u ||
        (c->pc>=0xc596u && c->pc<=0xc5a6u)) {
        const uint8_t test[]={0xa5,0xda,0xf0,0x7c};
        const uint8_t select[]={0xa6,0xaf,0xe4,0xb0,0xf0,0x03,0x20,0x34,0xc7,0xff,0xb6,0x2b};
        const uint8_t copy[]={0x20,0x4e,0xc1,0x7f,0xb4,0x03,0x4c,0xfc,0xc6};
        const uint8_t slot[]={0xa5,0xba,0xc9,0xff,0xd0,0x06,0xa5,0xbb,0xc9,0xff,0xf0,0x03,
                              0x4c,0xef,0xc5};
        if (!bytes(b,0xc4dc,test,sizeof test) || !bytes(b,0xc55c,select,sizeof select) ||
            !bytes(b,0xc593,copy,sizeof copy) || !bytes(b,0xc59c,slot,sizeof slot)) return false;
        switch(c->pc) {
        case 0xc4dc: if (!rd(b,0x20da,&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=4; break;
        case 0xc4de: case 0xc560: case 0xc5a0: case 0xc5a6: {
            bool take=c->pc==0xc5a0u ? !(c->p&2u) : !!(c->p&2u);
            uint16_t dest=c->pc==0xc4deu?0xc55cu:c->pc==0xc560u?0xc565u:
                c->pc==0xc5a0u?0xc5a8u:0xc5abu;
            c->pc=take?dest:(uint16_t)(c->pc+2u); n=take?4:2; break;
        }
        case 0xc55c: if (!rd(b,0x20af,&c->x)) return false;
            nz(c,c->x); c->pc+=2; n=4; break;
        case 0xc55e: if (!rd(b,0x20b0,&v)) return false;
            cmp(c,c->x,v); c->pc+=2; n=4; break;
        case 0xc565: case 0xc596: {
            if (!rd(b,c->pc==0xc565u?0x20b6u:0x20b4u,&v)) return false;
            bool take=c->pc==0xc565u ? !!(v&0x80u) : !(v&0x80u);
            uint16_t dest=c->pc==0xc565u?0xc593u:0xc59cu;
            c->pc=take?dest:(uint16_t)(c->pc+3u); n=take?8:6; break;
        }
        case 0xc593:
            if (!push(b,c,0xc5) || !push(b,c,0x95)) return false;
            c->pc=0xc14e; n=7; break;
        case 0xc59c: case 0xc5a2:
            if (!rd(b,c->pc==0xc59cu?0x20bau:0x20bbu,&c->a)) return false;
            nz(c,c->a); c->pc+=2; n=4; break;
        case 0xc59e: case 0xc5a4: cmp(c,c->a,0xffu); c->pc+=2; n=2; break;
        case 0xc599: c->pc=0xc6fcu; n=4; break;
        default: return false;
        }
    } else if (c->pc==(jp?0x4fa6u:0x4fabu)) {
        uint8_t op;
        if (!rd(b,c->pc,&op) || op!=0x60 ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi) ||
            !((lo==0x9du && hi==0xc2u) || (jp && ((lo==0xadu && hi==0xc5u) ||
                (lo==0xfau && hi==0xc5u) || (lo==0xdbu && hi==0xc6u)))) ||
            !pop(b,c,&lo) || !pop(b,c,&hi)) return false;
        c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
    } else if (c->pc>=mapper && c->pc<mapper+10u) {
        if (!bytes(b,mapper,map,sizeof map)) return false;
        unsigned off=c->pc-mapper;
        /* PHP/PHA temporarily sit above the mapper and palette JSR frames.
         * Validate both before touching registers or the MPR. */
        unsigned frame=off==1u || off==8u ? 2u :
            off>=2u && off<=7u ? 3u : 1u;
        uint8_t a=(uint8_t)(c->sp+frame);
        if (!rd(b,(uint16_t)(0x2100u|a),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(a+1u)),&hi) ||
            lo!=(jp?0x76u:0x7bu) || hi!=0x4fu ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(a+2u)),&lo) ||
            !rd(b,(uint16_t)(0x2100u|(uint8_t)(a+3u)),&hi) ||
            !((lo==0x9du && hi==0xc2u) ||
              (lo==0xadu && hi==0xc5u && (jp ||
               bytes(b,0x21f3u,(const uint8_t[]){0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40},13))) ||
              (jp && ((lo==0xfau && hi==0xc5u) || (lo==0xdbu && hi==0xc6u))))) return false;
        switch (off) {
        case 0: if (!push(b,c,(uint8_t)(c->p|0x10u))) return false;
            ++c->pc; n=3; break;
        case 1: if (!push(b,c,c->a)) return false; ++c->pc; n=3; break;
        case 2: c->p&=(uint8_t)~1u; ++c->pc; n=2; break;
        case 3: if (!rd(b,0x2000,&v)) return false;
            adc(c,v); c->pc+=2; n=4; break;
        case 5: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c->a)) return false;
            c->pc+=2; n=5; break;
        case 7: if (!pop(b,c,&c->a)) return false;
            nz(c,c->a); ++c->pc; n=4; break;
        case 8: if (!pop(b,c,&c->p)) return false;
            c->p&=(uint8_t)~0x10u; ++c->pc; n=4; break;
        case 9:
            if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
                !rd(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi) ||
                lo!=(jp?0x76u:0x7bu) || hi!=0x4f || !pop(b,c,&lo) || !pop(b,c,&hi))
                return false;
            c->pc=jp?0x4f77u:0x4f7cu; n=7; break;
        default: return false;
        }
    } else return false;
    *cycles=n; return true;
}

/* $C2AF's pose copy continues through the live bank mapper. The mapper
 * is shared, so its saved JSR word identifies this caller. */
static bool pose_postcopy_mapper_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    uint16_t base=jp?0x44e7u:0x44edu;
    unsigned off=(uint16_t)(c->pc-base);
    unsigned depth;
    switch (off) {
    case 0: case 9: depth=1; break;
    case 1: case 8: depth=2; break;
    case 2: case 3: case 5: case 7: depth=3; break;
    default: return false;
    }
    return word(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+depth)),0xc2bau);
}

static bool pose_postcopy_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    uint16_t mapper=jp?0x44e7u:0x44edu;
    const uint8_t code[]={0xa5,0xae,0x20,jp?0xe7:0xed,0x44,0xa5,0xa5,
        0xf0,0x05,0xa9,0x11,0x20,0x0c,0xc7,0x64,0xa9};
    const uint8_t map[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    if (!b || !b->bound || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6eu || !cpu || !cycles || (cpu->p&0x28u) ||
        !bytes(b,0xc2b6u,code,sizeof code) || !bytes(b,mapper,map,sizeof map))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0; uint8_t lo,hi,v;
    if (pose_postcopy_mapper_frame(b,&c,jp)) {
        switch (c.pc-mapper) {
        case 0: if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
            ++c.pc; n=3; break;
        case 1: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: if (!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
        case 5: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
            c.pc+=2; n=5; break;
        case 7: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
        case 8: if (!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u;
            ++c.pc; n=4; break;
        case 9: if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                (uint16_t)(lo|((unsigned)hi<<8))!=0xc2bau) return false;
            c.pc=0xc2bbu; n=7; break;
        default: return false;
        }
    } else {
        switch (c.pc) {
        case 0xc2b6: if (!rd(b,0x20ae,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc2b8: if (!push(b,&c,0xc2) || !push(b,&c,0xba)) return false;
            c.pc=mapper; n=7; break;
        case 0xc2bb: if (!rd(b,0x20a5,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc2bd: if (c.p&2u) {c.pc=0xc2c4; n=4;}
            else {c.pc+=2; n=2;} break;
        case 0xc2bf: c.a=0x11; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc2c1: if (!push(b,&c,0xc2) || !push(b,&c,0xc3)) return false;
            c.pc=0xc70c; n=7; break;
        case 0xc2c4: if (!wr(b,0x20a9,0)) return false; c.pc+=2; n=4; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

/* The pose status branch uses two different extractors at adjacent
 * addresses. Their actual JSR return words distinguish this caller. */
static bool pose_status_extract_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp)
{
    uint16_t first=jp?0x53a9u:0x53abu, second=jp?0x53b0u:0x53b2u;
    if (c->pc>=first && c->pc<second)
        return word(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),0xc2c8u);
    if (c->pc>=second && c->pc<second+9u)
        return word(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),0xc2ccu);
    return false;
}

static bool pose_status_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    uint16_t first=jp?0x53a9u:0x53abu, second=jp?0x53b0u:0x53b2u;
    const uint8_t code[]={0x20,(uint8_t)first,0x53,0x08,0x20,(uint8_t)second,
        0x53,0x28,0xd0,0x05,0x18,0x65,0x3f,0x29,0x03};
    const uint8_t extract[]={0xa0,0x03,0xb1,0x3a,0x29,0x10,0x60,
        0xa0,0x03,0xb1,0x3a,0x4a,0x4a,0x29,0x03,0x60};
    const uint8_t ground[]={0xa6,0x40,0xa4,0x41,0x64,0x8a,0x20,
        jp?0x62:0x64,0x5d,0x60};
    if (!b || !b->bound || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6eu || !cpu || !cycles || (cpu->p&0x28u) ||
        !bytes(b,0xc2c6u,code,sizeof code) || !bytes(b,first,extract,sizeof extract) ||
        !bytes(b,0xc70cu,ground,sizeof ground)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0; uint8_t lo,hi,v;
    if (pose_status_extract_frame(b,&c,jp)) {
        bool high=c.pc>=second;
        unsigned off=(uint16_t)(c.pc-(high?second:first));
        switch (off) {
        case 0: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
        case 2:
            if (!rd(b,0x203a,&lo) || !rd(b,0x203b,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 4:
            if (high) {
                c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc;
            } else { c.a&=0x10u; nz(&c,c.a); c.pc+=2; }
            n=2; break;
        case 5: if (!high) return false;
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
        case 6:
            if (high) { c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break; }
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                (uint16_t)(lo|((unsigned)hi<<8))!=0xc2c8u) return false;
            c.pc=0xc2c9u; n=7; break;
        case 8: if (!high || !pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                (uint16_t)(lo|((unsigned)hi<<8))!=0xc2ccu) return false;
            c.pc=0xc2cdu; n=7; break;
        default: return false;
        }
    } else switch (c.pc) {
    case 0xc2c6: case 0xc2ca: {
        uint16_t raw=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=c.pc==0xc2c6u?first:second; n=7; break;
    }
    case 0xc2c9: if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
        ++c.pc; n=3; break;
    case 0xc2cd: if (!pop(b,&c,&c.p)) return false;
        c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 0xc2ce: if (!(c.p&2u)) {c.pc=0xc2d5u; n=4;}
        else {c.pc+=2; n=2;} break;
    case 0xc2d0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xc2d1: if (!rd(b,0x203f,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0xc2d3: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc2d5: {
        const uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,jp?0xec:0xff,0x58,0x80,0x4c};
        if (!bytes(b,0xc2d5u,call,sizeof call) ||
            !push(b,&c,0xc2) || !push(b,&c,0xd7)) return false;
        c.pc=jp?0x45ddu:0x45e3u; n=7; break;
    }
    case 0xc2da:
        if (!bytes(b,0xc2dau,(const uint8_t[]){0x80,0x4c},2)) return false;
        c.pc=0xc328u; n=4; break;
    case 0x5d62: case 0x5d64: {
        uint16_t stub=jp?0x5d62u:0x5d64u;
        const uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,jp?0x21:0x2f,0x71,0x60};
        if (c.pc!=stub || !bytes(b,stub,call,sizeof call) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xc714u)) return false;
        uint16_t raw=(uint16_t)(stub+2u);
        if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0x45ddu:0x45e3u; n=7; break;
    }
    case 0x5d67: case 0x5d69:
        if (c.pc!=(jp?0x5d67u:0x5d69u) ||
            !bytes(b,c.pc,(const uint8_t[]){0x60},1) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xc714u) ||
            !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    case 0xc715:
        if (!bytes(b,0xc715u,(const uint8_t[]){0x60},1) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xc2c3u) ||
            !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    case 0xc70c:
        if (!word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xc2c3u) ||
            !rd(b,0x2040,&c.x)) return false;
        nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xc70e: if (!rd(b,0x2041,&c.y)) return false;
        nz(&c,c.y); c.pc+=2; n=4; break;
    case 0xc710: if (!wr(b,0x208a,0)) return false; c.pc+=2; n=4; break;
    case 0xc712: if (!push(b,&c,0xc7) || !push(b,&c,0x14)) return false;
        c.pc=jp?0x5d62u:0x5d64u; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}



/* Selected pose inline far call. The trampoline is writable RAM and patches
 * its JSR operand. Retain the invocation separately while the target runs. */
static bool pose_far_code(TheronV1SceneColdMappedBus *b,bool jp)
{
    uint16_t base=jp?0x45ddu:0x45e3u;
    uint32_t h=UINT32_C(2166136261);
    for (unsigned i=0;i<0x4du;i++) {
        uint8_t v=0xff;
        if (i!=0x43u && i!=0x44u && !rd(b,(uint16_t)(base+i),&v))
            return false;
        h=(h^v)*UINT32_C(16777619);
    }
    return h==(jp?UINT32_C(0x456dc974):UINT32_C(0x7f0be268));
}
static uint16_t pose_stack(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
/* $6A:$D8EC/$D8FF updates the selected pose directions before drawing.
 * The far wrapper's return stays on the stack throughout this fragment. */
/* Selected JP slot predicate. The BSR frame remains live through both
 * mapper calls and the square lookup. The mapper changes MPR3 at TAM. */
static bool jp_slot_predicate_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const struct { uint16_t pc; uint8_t len, code[3]; } ins[]={
    {0x44e7,1,{0x08}},
    {0x44e8,1,{0x48}},
    {0x44e9,1,{0x18}},
    {0x44ea,2,{0x65,0x00}},
    {0x44ec,2,{0x53,0x08}},
    {0x44ee,1,{0x68}},
    {0x44ef,1,{0x28}},
    {0x44f0,1,{0x60}},
    {0x4fa7,2,{0x29,0xff}},
    {0x4fa9,2,{0x10,0x06}},
    {0x4fb1,1,{0x60}},
    {0x50c7,1,{0xda}},
    {0x50c8,2,{0x84,0x33}},
    {0x50ca,1,{0x8a}},
    {0x50cb,1,{0x0a}},
    {0x50cc,1,{0xa8}},
    {0x50cd,2,{0xa5,0x2c}},
    {0x50cf,3,{0x20,0xe7,0x44}},
    {0x50d2,2,{0xb1,0x2a}},
    {0x50d4,1,{0xaa}},
    {0x50d5,1,{0xc8}},
    {0x50d6,2,{0xb1,0x2a}},
    {0x50d8,1,{0xa8}},
    {0x50d9,1,{0x8a}},
    {0x50da,1,{0x18}},
    {0x50db,2,{0x65,0x33}},
    {0x50dd,1,{0xaa}},
    {0x50de,2,{0x90,0x01}},
    {0x50e1,2,{0xa5,0x2c}},
    {0x50e3,1,{0x42}},
    {0x50e4,3,{0x20,0xa7,0x4f}},
    {0x50e7,2,{0x86,0x14}},
    {0x50e9,2,{0x85,0x15}},
    {0x50eb,1,{0x98}},
    {0x50ec,3,{0x20,0xe7,0x44}},
    {0x50ef,1,{0xfa}},
    {0x50f0,1,{0x60}},
    {0x50fb,2,{0x44,0xca}},
    {0x50fd,1,{0xc2}},
    {0x50fe,2,{0xb1,0x14}},
    {0x5100,1,{0x60}},
    };
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    bool found=false;
    for (unsigned i=0;i<sizeof ins/sizeof *ins;i++)
        if (ins[i].pc==cpu->pc) {
            if (!bytes(b,cpu->pc,ins[i].code,ins[i].len)) return false;
            found=true; break;
        }
    bool shifted=word(b,0x21efu,0x5d4eu) && word(b,0x21f1u,0xc5e2u);
    unsigned shift=shifted?7u:0u;
    if (!found || ((cpu->pc==0x50fbu || (cpu->pc>=0x50fdu && cpu->pc<=0x5100u)) ?
        cpu->sp!=(uint8_t)(0xe0u+shift) :
        (cpu->sp>0xdeu+shift || cpu->sp<0xd8u+shift ||
         !word(b,(uint16_t)(0x21dfu+shift),0x50fcu)))) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi,v; unsigned n;
    switch(c.pc) {
    case 0x50fd: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags. */
    case 0x50fe:
        if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5100:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0xc28cu)
            return false;
        c.pc=0xc28d; n=7; break;
    case 0x50fb:
        if(!push(b,&c,0x50)||!push(b,&c,0xfc)) return false;
        c.pc=0x50c7; n=8; break;
    case 0x50c7: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 0x50c8: if(!wr(b,0x2033,c.y)) return false; c.pc+=2; n=4; break;
    case 0x50ca: case 0x50d9: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50cb: case 0x50da:
        if(c.pc==0x50cb) { c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); }
        else c.p&=(uint8_t)~1u;
        ++c.pc; n=2; break;
    case 0x50cc: case 0x50d8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50cd: case 0x50e1:
        if(!rd(b,0x202c,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x50cf: case 0x50e4: case 0x50ec: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0x50e4?0x4fa7:0x44e7; n=7; break; }
    case 0x44e7: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 0x44e8: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44e9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44ea: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x44ec: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44ee: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44ef: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
    case 0x44f0: case 0x4fb1: case 0x50f0: {
        unsigned expected=c.pc==0x4fb1?0x50e6u:c.pc==0x50f0?0x50fcu:0;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        unsigned raw=lo|((unsigned)hi<<8);
        if(expected ? raw!=expected : (raw!=0x50d1u && raw!=0x50eeu)) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break; }
    case 0x50d2: case 0x50d6:
        if(!rd(b,0x202a,&lo)||!rd(b,0x202b,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x50d4: case 0x50dd: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x50d5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50db: if(!rd(b,0x2033,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x50de: c.pc=(c.p&1u)?0x50e0:0x50e1; n=(c.p&1u)?2:4; break;
    case 0x50e3: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
    case 0x4fa7: c.a&=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fa9: c.pc=(c.p&0x80u)?0x4fab:0x4fb1; n=(c.p&0x80u)?2:4; break;
    case 0x50e7: case 0x50e9:
        if(!wr(b,c.pc==0x50e7?0x2014:0x2015,c.pc==0x50e7?c.x:c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x50eb: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50ef: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_slot_predicate_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const struct { uint16_t pc; uint8_t len, code[3]; } ins[]={
    {0x44ed,1,{0x08}},
    {0x44ee,1,{0x48}},
    {0x44ef,1,{0x18}},
    {0x44f0,2,{0x65,0x00}},
    {0x44f2,2,{0x53,0x08}},
    {0x44f4,1,{0x68}},
    {0x44f5,1,{0x28}},
    {0x44f6,1,{0x60}},
    {0x4fac,2,{0x29,0xff}},
    {0x4fae,2,{0x10,0x06}},
    {0x4fb6,1,{0x60}},
    {0x50cc,1,{0xda}},
    {0x50cd,2,{0x84,0x33}},
    {0x50cf,1,{0x8a}},
    {0x50d0,1,{0x0a}},
    {0x50d1,1,{0xa8}},
    {0x50d2,2,{0xa5,0x2c}},
    {0x50d4,3,{0x20,0xed,0x44}},
    {0x50d7,2,{0xb1,0x2a}},
    {0x50d9,1,{0xaa}},
    {0x50da,1,{0xc8}},
    {0x50db,2,{0xb1,0x2a}},
    {0x50dd,1,{0xa8}},
    {0x50de,1,{0x8a}},
    {0x50df,1,{0x18}},
    {0x50e0,2,{0x65,0x33}},
    {0x50e2,1,{0xaa}},
    {0x50e3,2,{0x90,0x01}},
    {0x50e6,2,{0xa5,0x2c}},
    {0x50e8,1,{0x42}},
    {0x50e9,3,{0x20,0xac,0x4f}},
    {0x50ec,2,{0x86,0x14}},
    {0x50ee,2,{0x85,0x15}},
    {0x50f0,1,{0x98}},
    {0x50f1,3,{0x20,0xed,0x44}},
    {0x50f4,1,{0xfa}},
    {0x50f5,1,{0x60}},
    {0x5100,2,{0x44,0xca}},
    {0x5102,1,{0xc2}},
    {0x5103,2,{0xb1,0x14}},
    {0x5105,1,{0x60}},
    };
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    bool found=false;
    for (unsigned i=0;i<sizeof ins/sizeof *ins;i++)
        if (ins[i].pc==cpu->pc) {
            if (!bytes(b,cpu->pc,ins[i].code,ins[i].len)) return false;
            found=true; break;
        }
    bool shifted=word(b,0x21efu,0x5d50u) && word(b,0x21f1u,0xc5e2u);
    unsigned shift=shifted?7u:0u;
    if (!found || ((cpu->pc==0x5100u || (cpu->pc>=0x5102u && cpu->pc<=0x5105u)) ?
        cpu->sp!=(uint8_t)(0xe0u+shift) :
        (cpu->sp>0xdeu+shift || cpu->sp<0xd8u+shift ||
         !word(b,(uint16_t)(0x21dfu+shift),0x5101u)))) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi,v; unsigned n;
    switch(c.pc) {
    case 0x5102: c.y=0; ++c.pc; n=2; break; /* CLY preserves flags. */
    case 0x5103:
        if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5105:
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=0xc28cu)
            return false;
        c.pc=0xc28d; n=7; break;
    case 0x5100:
        if(!push(b,&c,0x51)||!push(b,&c,0x01)) return false;
        c.pc=0x50cc; n=8; break;
    case 0x50cc: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 0x50cd: if(!wr(b,0x2033,c.y)) return false; c.pc+=2; n=4; break;
    case 0x50cf: case 0x50de: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50d0: case 0x50df:
        if(c.pc==0x50d0) { c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); }
        else c.p&=(uint8_t)~1u;
        ++c.pc; n=2; break;
    case 0x50d1: case 0x50dd: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50d2: case 0x50e6:
        if(!rd(b,0x202c,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x50d4: case 0x50e9: case 0x50f1: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0x50e9?0x4fac:0x44ed; n=7; break; }
    case 0x44ed: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 0x44ee: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44f0: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x44f2: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44f4: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44f5: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
    case 0x44f6: case 0x4fb6: case 0x50f5: {
        unsigned expected=c.pc==0x4fb6?0x50ebu:c.pc==0x50f5?0x5101u:0;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        unsigned raw=lo|((unsigned)hi<<8);
        if(expected ? raw!=expected : (raw!=0x50d6u && raw!=0x50f3u)) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break; }
    case 0x50d7: case 0x50db:
        if(!rd(b,0x202a,&lo)||!rd(b,0x202b,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x50d9: case 0x50e2: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x50da: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50e0: if(!rd(b,0x2033,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x50e3: c.pc=(c.p&1u)?0x50e5:0x50e6; n=(c.p&1u)?2:4; break;
    case 0x50e8: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
    case 0x4fac: c.a&=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fae: c.pc=(c.p&0x80u)?0x4fb0:0x4fb6; n=(c.p&0x80u)?2:4; break;
    case 0x50ec: case 0x50ee:
        if(!wr(b,c.pc==0x50ec?0x2014:0x2015,c.pc==0x50ec?c.x:c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x50f0: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50f4: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Selected JP $C2A6 caller. The BSR and nested JSR retain the
 * $C2A8 return frame until the selected builder has completed. */
static bool jp_slot_builder_enter(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned shift=jp_slot_builder_shift(b);
    static const uint8_t code[]={0x44,0x05,0x86,0x36,0x84,0x37,0x60,0x20,0xc2,0x4f,
        0xe0,0xff,0xd0,0x09,0xc0,0xff,0xd0,0x05,0xa2,0xfe,0xa0,0xff,0x60,
        0x8a,0x0a,0xaa,0x98,0x2a,0xa8,0x8a,0x18,0x69,0x5d,0x85,0x3a,
        0x98,0x69,0x70,0x85,0x3b,0xa9,0x0c,0x20,0xe7,0x44,
        0xc2,0xb1,0x3a,0xaa,0xc8,0xb1,0x3a,0xa8,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        !bytes(b,0x5034u,code,sizeof code) || !jp_slot_builder_root(b,shift))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n; uint8_t lo,hi,v;
    bool inner=(c.pc>=0x503bu && c.pc<=0x503eu) ||
        (c.pc>=0x5040u && c.pc<=0x505eu) ||
        (c.pc>=0x5061u && c.pc<=0x5069u);
    bool mapper=c.pc>=0x44e7u && c.pc<=0x44f0u;
    if (inner || mapper) {
        if (b->mpr[6]!=0x6du || !word(b,(uint16_t)(0x21dfu+shift),0x5035u))
            return false;
        if (mapper && (!word(b,(uint16_t)(0x21ddu+shift),0x5060u) ||
            !bytes(b,0x44e7u,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60},10)))
            return false;
        if (!mapper && c.sp!=(uint8_t)(0xdeu+shift)) return false;
    } else if (b->mpr[6]!=0x6du || c.sp!=(uint8_t)(0xe0u+shift)) return false;
    switch(c.pc) {
    case 0x5034:
        if (!push(b,&c,0x50u) || !push(b,&c,0x35u)) return false;
        c.pc=0x503bu; n=8; break;
    case 0x503b:
        if (!push(b,&c,0x50u) || !push(b,&c,0x3du)) return false;
        c.pc=0x4fc2u; n=7; break;
    case 0x5036: case 0x5038:
        if (!wr(b,c.pc==0x5036u?0x2036u:0x2037u,c.pc==0x5036u?c.x:c.y)) return false;
        c.pc+=2; n=4; break;
    case 0x503a: case 0x504a: case 0x5069: {
        unsigned expected=c.pc==0x503au?jp_slot_builder_return(b,shift):0x5035u;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=expected) return false;
        c.pc=(uint16_t)(expected+1u); n=7; break; }
    case 0x503e: cmp(&c,c.x,0xffu); c.pc+=2; n=2; break;
    case 0x5042: cmp(&c,c.y,0xffu); c.pc+=2; n=2; break;
    case 0x5040: case 0x5044: {
        bool take=!(c.p&2u);
        c.pc=take?0x504bu:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0x5046: c.x=0xfeu; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x5048: c.y=0xffu; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x504b: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x504c: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x504d: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x504e: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x504f: {
        unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x5050: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5051: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5052: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5053: adc(&c,0x5du); c.pc+=2; n=2; break;
    case 0x5055: case 0x505a:
        if(!wr(b,c.pc==0x5055u?0x203au:0x203bu,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x5057: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5058: adc(&c,0x70u); c.pc+=2; n=2; break;
    case 0x505c: c.a=0x0cu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x505e:
        if(!push(b,&c,0x50u)||!push(b,&c,0x60u)) return false;
        c.pc=0x44e7u; n=7; break;
    case 0x44e7: if(c.sp!=(uint8_t)(0xdcu+shift)||!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
        ++c.pc; n=3; break;
    case 0x44e8: if(c.sp!=(uint8_t)(0xdbu+shift)||!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44e9: if(c.sp!=(uint8_t)(0xdau+shift)) return false; c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44ea: if(c.sp!=(uint8_t)(0xdau+shift)||!rd(b,0x2000u,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x44ec: if(c.sp!=(uint8_t)(0xdau+shift)||!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44ee: if(c.sp!=(uint8_t)(0xdau+shift)||!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44ef: if(c.sp!=(uint8_t)(0xdbu+shift)||!pop(b,&c,&c.p)) return false;
        ++c.pc; n=4; break;
    case 0x44f0: if(c.sp!=(uint8_t)(0xdcu+shift)||!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=0x60u||hi!=0x50u)
        return false;
        c.pc=0x5061u; n=7; break;
    case 0x5061: c.y=0; ++c.pc; n=2; break;
    case 0x5062: case 0x5066:
        if(!rd(b,0x203au,&lo)||!rd(b,0x203bu,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x5064: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x5065: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5068: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $4FC2 is reached from the selected $503B slot builder. */
static bool jp_slot_builder_query_enter(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned shift=jp_slot_builder_shift(b);
    static const uint8_t code[]={0x20,0x3a,0x45,0x03,0x44,0xea,0xb0};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        cpu->pc!=0x4fc2u || cpu->sp!=(uint8_t)(0xdcu+shift) || b->mpr[1]!=0xf8u ||
        b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !bytes(b,0x4fc2u,code,sizeof code) ||
        !word(b,(uint16_t)(0x21ddu+shift),0x503du) || !word(b,(uint16_t)(0x21dfu+shift),0x5035u) ||
        !jp_slot_builder_root(b,shift)) return false;
    TheronV1ColdCpu c=*cpu;
    if (!push(b,&c,0x4fu) || !push(b,&c,0xc4u)) return false;
    c.pc=0x453au;
    *cpu=c; *cycles=7; return true;
}

/* Selected slot query after the $4FC2 helper returns. */
static bool jp_slot_query_predicates(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned shift=jp_slot_builder_shift(b);
    static const uint8_t xcode[]={0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60};
    static const uint8_t ycode[]={0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60};
    static const uint8_t tail[]={0x44,0xea,0xb0,0x10,0x44,0xef,0xb0,0x0c,0x84,0xb9};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !bytes(b,0x4fb2u,xcode,sizeof xcode) || !bytes(b,0x4fbbu,ycode,sizeof ycode) ||
        !bytes(b,0x4fc6u,tail,sizeof tail) || !word(b,(uint16_t)(0x21ddu+shift),0x503du) ||
        !word(b,(uint16_t)(0x21dfu+shift),0x5035u) || !jp_slot_builder_root(b,shift)) return false;
    TheronV1ColdCpu c=*cpu;
    bool sub=c.pc>=0x4fb2u && c.pc<=0x4fc1u;
    if (sub ? (c.sp!=(uint8_t)(0xd8u+shift) ||
        (!word(b,(uint16_t)(0x21d9u+shift),0x4fc7u) && !word(b,(uint16_t)(0x21d9u+shift),0x4fcbu))) :
        c.sp!=(uint8_t)(0xdau+shift)) return false;
    unsigned n; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0x4fc6: case 0x4fca: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0x4fc6u?0x4fb2u:0x4fbbu; n=8; break; }
    case 0x4fb2: cmp(&c,c.x,0); c.pc+=2; n=2; break;
    case 0x4fbb: cmp(&c,c.y,0); c.pc+=2; n=2; break;
    case 0x4fb4: case 0x4fbd: {
        bool take=(c.p&0x80u)!=0;
        c.pc=take?(c.pc==0x4fb4u?0x4fb9u:0x4fb9u):(uint16_t)(c.pc+2u);
        n=take?4:2; break; }
    case 0x4fb6: case 0x4fbf:
        if(!rd(b,c.pc==0x4fb6u?0x202du:0x202eu,&v)) return false;
        cmp(&c,c.pc==0x4fb6u?c.x:c.y,v); c.pc+=2; n=4; break;
    case 0x4fb8: case 0x4fc1:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        { unsigned raw=lo|((unsigned)hi<<8);
          if(raw!=(c.pc==0x4fb8u?0x4fc7u:0x4fcbu)) return false;
          c.pc=(uint16_t)(raw+1u); } n=7; break;
    case 0x4fc8: case 0x4fcc: {
        bool take=(c.p&1u)!=0;
        c.pc=take?0x4fdau:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0x4fce: if(!wr(b,0x20b9u,c.y)) return false; c.pc+=2; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}


/* Selected $4FD0 square lookup and coordinate preparation. */
static bool jp_slot_square_prepare(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned shift=jp_slot_builder_shift(b);
    static const uint8_t code[]={0xc2,0xb1,0x14,0x29,0x10,0xd0,0x05,
        0xa2,0xff,0xa0,0xff,0x60,0xa9,0x0c,0x20,0xe7,0x44,0x8a,
        0x0a,0xa8,0xb1,0x34,0x85,0xba,0xc8,0xb1,0x34,0x85,0xbb,
        0xc2,0x20,0xc7,0x50};
    static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !bytes(b,0x4fd0u,(const uint8_t[]){0x20,0xc7,0x50},3) ||
        !bytes(b,0x4fd3u,code,sizeof code) || !bytes(b,0x44e7u,map,sizeof map) ||
        !word(b,(uint16_t)(0x21ddu+shift),0x503du) || !word(b,(uint16_t)(0x21dfu+shift),0x5035u) ||
        !jp_slot_builder_root(b,shift)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n; uint8_t lo,hi,v;
    bool mapper=c.pc>=0x44e7u && c.pc<=0x44f0u;
    if (mapper ? !word(b,(uint16_t)(0x21d9u+shift),0x4fe3u) : c.sp!=(uint8_t)(0xdau+shift)) return false;
    switch(c.pc) {
    case 0x4fd0:
        if(!push(b,&c,0x4f)||!push(b,&c,0xd2)) return false;
        c.pc=0x50c7; n=7; break;
    case 0x4fd3: c.y=0; ++c.pc; n=2; break;
    case 0x4fd4: case 0x4fe7: case 0x4fec:
        if(!rd(b,c.pc==0x4fd4?0x2014u:0x2034u,&lo) ||
           !rd(b,c.pc==0x4fd4?0x2015u:0x2035u,&hi) ||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4fd6: c.a&=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fd8: {
        bool take=!(c.p&2u); c.pc=take?0x4fdfu:0x4fdau; n=take?4:2; break; }
    case 0x4fda: c.x=0xffu; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x4fdc: c.y=0xffu; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0x4fde:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi) ||
           ((lo|((unsigned)hi<<8))!=0x4577u && (lo|((unsigned)hi<<8))!=0x503du &&
            (lo|((unsigned)hi<<8))!=0x4fc7u &&
            (lo|((unsigned)hi<<8))!=0x4fcbu))
            return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    case 0x4fdf: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fe1:
        if(!push(b,&c,0x4f)||!push(b,&c,0xe3)) return false;
        c.pc=0x44e7; n=7; break;
    case 0x44e7: if(c.sp!=(uint8_t)(0xd8u+shift) || !push(b,&c,(uint8_t)(c.p|0x10u))) return false;
        ++c.pc; n=3; break;
    case 0x44e8: if(c.sp!=(uint8_t)(0xd7u+shift) || !push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44e9: if(c.sp!=(uint8_t)(0xd6u+shift)) return false; c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44ea: if(c.sp!=(uint8_t)(0xd6u+shift) || !rd(b,0x2000,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x44ec: if(c.sp!=(uint8_t)(0xd6u+shift) || !theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44ee: if(c.sp!=(uint8_t)(0xd6u+shift) || !pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44ef: if(c.sp!=(uint8_t)(0xd7u+shift) || !pop(b,&c,&c.p)) return false;
        ++c.pc; n=4; break;
    case 0x44f0: if(c.sp!=(uint8_t)(0xd8u+shift) || !pop(b,&c,&lo)||!pop(b,&c,&hi) ||
        lo!=0xe3u || hi!=0x4fu) return false;
        c.pc=0x4fe4; n=7; break;
    case 0x4fe4: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4fe5: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x4fe6: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4fe9: case 0x4fee:
        if(!wr(b,c.pc==0x4fe9u?0x20bau:0x20bbu,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x4feb: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x4ff0: c.y=0; ++c.pc; n=2; break;
    case 0x4ff1:
        if(!push(b,&c,0x4f)||!push(b,&c,0xf3)) return false;
        c.pc=0x50c7; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}


static bool jp_slot_nested_predicate_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned shift=jp_slot_builder_shift(b);
    static const struct { uint16_t pc; uint8_t len, code[3]; } ins[]={
    {0x44e7,1,{0x08}},
    {0x44e8,1,{0x48}},
    {0x44e9,1,{0x18}},
    {0x44ea,2,{0x65,0x00}},
    {0x44ec,2,{0x53,0x08}},
    {0x44ee,1,{0x68}},
    {0x44ef,1,{0x28}},
    {0x44f0,1,{0x60}},
    {0x4fa7,2,{0x29,0xff}},
    {0x4fa9,2,{0x10,0x06}},
    {0x4fb1,1,{0x60}},
    {0x50c7,1,{0xda}},
    {0x50c8,2,{0x84,0x33}},
    {0x50ca,1,{0x8a}},
    {0x50cb,1,{0x0a}},
    {0x50cc,1,{0xa8}},
    {0x50cd,2,{0xa5,0x2c}},
    {0x50cf,3,{0x20,0xe7,0x44}},
    {0x50d2,2,{0xb1,0x2a}},
    {0x50d4,1,{0xaa}},
    {0x50d5,1,{0xc8}},
    {0x50d6,2,{0xb1,0x2a}},
    {0x50d8,1,{0xa8}},
    {0x50d9,1,{0x8a}},
    {0x50da,1,{0x18}},
    {0x50db,2,{0x65,0x33}},
    {0x50dd,1,{0xaa}},
    {0x50de,2,{0x90,0x01}},
    {0x50e1,2,{0xa5,0x2c}},
    {0x50e3,1,{0x42}},
    {0x50e4,3,{0x20,0xa7,0x4f}},
    {0x50e7,2,{0x86,0x14}},
    {0x50e9,2,{0x85,0x15}},
    {0x50eb,1,{0x98}},
    {0x50ec,3,{0x20,0xe7,0x44}},
    {0x50ef,1,{0xfa}},
    {0x50f0,1,{0x60}},
    {0x50fb,2,{0x44,0xca}},
    };
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    bool found=false;
    for (unsigned i=0;i<sizeof ins/sizeof *ins;i++)
        if (ins[i].pc==cpu->pc) {
            if (!bytes(b,cpu->pc,ins[i].code,ins[i].len)) return false;
            found=true; break;
        }
    if (!found || cpu->sp>(uint8_t)(0xd8u+shift) || cpu->sp<(uint8_t)(0xd0u+shift) ||
        (!word(b,(uint16_t)(0x21d9u+shift),0x4fd2u) && !word(b,(uint16_t)(0x21d9u+shift),0x4ff3u)) || !word(b,(uint16_t)(0x21ddu+shift),0x503du) ||
        !word(b,(uint16_t)(0x21dfu+shift),0x5035u) || !jp_slot_builder_root(b,shift)) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi,v; unsigned n;
    switch(c.pc) {
    case 0x50fb:
        if(!push(b,&c,0x50)||!push(b,&c,0xfc)) return false;
        c.pc=0x50c7; n=8; break;
    case 0x50c7: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 0x50c8: if(!wr(b,0x2033,c.y)) return false; c.pc+=2; n=4; break;
    case 0x50ca: case 0x50d9: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50cb: case 0x50da:
        if(c.pc==0x50cb) { c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); }
        else c.p&=(uint8_t)~1u;
        ++c.pc; n=2; break;
    case 0x50cc: case 0x50d8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50cd: case 0x50e1:
        if(!rd(b,0x202c,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x50cf: case 0x50e4: case 0x50ec: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0x50e4?0x4fa7:0x44e7; n=7; break; }
    case 0x44e7: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 0x44e8: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44e9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44ea: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x44ec: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44ee: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44ef: if(!pop(b,&c,&c.p)) return false; ++c.pc; n=4; break;
    case 0x44f0: case 0x4fb1: case 0x50f0: {
        unsigned expected=c.pc==0x4fb1?0x50e6u:c.pc==0x50f0?0x4fd2u:0;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        unsigned raw=lo|((unsigned)hi<<8);
        if(expected ? (raw!=expected && !(c.pc==0x50f0u && raw==0x4ff3u)) :
            (raw!=0x50d1u && raw!=0x50eeu)) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break; }
    case 0x50d2: case 0x50d6:
        if(!rd(b,0x202a,&lo)||!rd(b,0x202b,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x50d4: case 0x50dd: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x50d5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x50db: if(!rd(b,0x2033,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x50de: c.pc=(c.p&1u)?0x50e0:0x50e1; n=(c.p&1u)?2:4; break;
    case 0x50e3: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
    case 0x4fa7: c.a&=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x4fa9: c.pc=(c.p&0x80u)?0x4fab:0x4fb1; n=(c.p&0x80u)?2:4; break;
    case 0x50e7: case 0x50e9:
        if(!wr(b,c.pc==0x50e7?0x2014:0x2015,c.pc==0x50e7?c.x:c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x50eb: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x50ef: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}


/* Selected JP square scan after the nested predicate returns. */
static bool jp_slot_square_scan(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    unsigned shift=jp_slot_builder_shift(b);
    static const uint8_t code[]={0xa4,0x14,0x64,0x14,0xa5,0xb9,0xf0,0x25,
        0xb1,0x14,0x29,0x10,0xf0,0x06,0xe6,0xba,0xd0,0x02,0xe6,0xbb,
        0xc6,0xb9,0xc8,0xd0,0xeb,0xe6,0x15,0x10,0xe7};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        cpu->sp!=(uint8_t)(0xdau+shift) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6du || !bytes(b,0x4ff4u,code,sizeof code) ||
        !bytes(b,0x5021u,(const uint8_t[]){0xa6,0xba,0xa4,0xbb,0x60},5) ||
        !word(b,(uint16_t)(0x21dbu+shift),0x4577u) || !word(b,(uint16_t)(0x21ddu+shift),0x503du) ||
        !word(b,(uint16_t)(0x21dfu+shift),0x5035u) || !jp_slot_builder_root(b,shift)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0x4ff4: if(!rd(b,0x2014u,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
    case 0x4ff6: if(!wr(b,0x2014u,0)) return false; c.pc+=2; n=4; break;
    case 0x4ff8: if(!rd(b,0x20b9u,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x4ffa: { bool take=!!(c.p&2u); c.pc=take?0x5021u:0x4ffcu; n=take?4:2; break; }
    case 0x4ffc:
        if(!rd(b,0x2014u,&lo)||!rd(b,0x2015u,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x4ffe: c.a&=0x10u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5000: { bool take=!!(c.p&2u); c.pc=take?0x5008u:0x5002u; n=take?4:2; break; }
    case 0x5002: case 0x5006: case 0x500d: {
        uint16_t addr=c.pc==0x5002u?0x20bau:c.pc==0x5006u?0x20bbu:0x2015u;
        if(!rd(b,addr,&v)) return false; ++v; nz(&c,v);
        if(!wr(b,addr,v)) return false; c.pc+=2; n=6; break; }
    case 0x5004: { bool take=!(c.p&2u); c.pc=take?0x5008u:0x5006u; n=take?4:2; break; }
    case 0x5008: if(!rd(b,0x20b9u,&v)) return false; --v; nz(&c,v);
        if(!wr(b,0x20b9u,v)) return false; c.pc+=2; n=6; break;
    case 0x500a: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x500b: { bool take=!(c.p&2u); c.pc=take?0x4ff8u:0x500du; n=take?4:2; break; }
    case 0x500f: { bool take=!(c.p&0x80u); c.pc=take?0x4ff8u:0x5011u; n=take?4:2; break; }
    case 0x5021: case 0x5023:
        if(!rd(b,c.pc==0x5021u?0x20bau:0x20bbu,c.pc==0x5021u?&c.x:&c.y)) return false;
        nz(&c,c.pc==0x5021u?c.x:c.y); c.pc+=2; n=4; break;
    case 0x5025:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=0x4577u) return false;
        c.pc=0x4578u; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* JP selected pose return. $C2A9 runs in bank $6D, with the
 * $4577/$4621 far return still live beneath the builder frame. */
static bool us_slot_pose_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{

    static const uint8_t code[]={
        0xa5,0x54,0xc9,0xff,0xd0,0x42,0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,
        0xf0,0x58,0x20,0x11,0x51,0x85,0xb3,0xc9,0x04,0xd0,0x04,0x87,0xb8,0x80,0x22,0xc9,
        0x02,0xd0,0x13,0xa5,0xbb,0xc9,0xff,0xd0,0x18,0xa5,0xad,0xf0,0x14,0xa5,0xac,0xd0,
        0x10,0x20,0xdd,0xc4,0x80,0x0b,0xc9,0x05,0x90,0x07,0xc9,0x0e,0xb0,0x03,0x20,0xcd,
        0xc4,0x20,0x7e,0x51,0x80,0xc0,0x80,0x22,0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x16,0x20,0x09,0x51,0xc5,0x54,0xd0,0x0a,0x20,0x11,0x51,0xc9,0x05,
        0x90,0x03,0x20,0xcd,0xc4,0x20,0x7e,0x51,0x80,0xde};
    static const uint8_t face[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
    static const uint8_t dir[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du)
        return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if (!word(b,(uint16_t)(0x21e3u+shift),0x457du) ||
        !word(b,(uint16_t)(0x21e5u+shift),0x4627u) ||
        !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x50,0x5d},3) ||
        !word(b,(uint16_t)(0x21eau+shift),(shift?0xc5e2u:0xc578u)) ||
        !bytes(b,0xc2a9u,code,sizeof code) || !bytes(b,0x5109u,face,sizeof face) ||
        !bytes(b,0x5111u,dir,sizeof dir)) return false;
    TheronV1ColdCpu c=*cpu;
    bool helper=c.pc>=0x5109u && c.pc<=0x5117u;
    if (helper) {
        if (c.sp!=(uint8_t)(0xe0u+shift) ||
            (!word(b,(uint16_t)(0x21e1u+shift),0xc2bdu) &&
             !word(b,(uint16_t)(0x21e1u+shift),0xc2ffu) &&
             !word(b,(uint16_t)(0x21e1u+shift),0xc306u))) return false;
    } else if (c.sp!=(uint8_t)(0xe2u+shift)) return false;
    unsigned n; uint8_t lo,hi;
    switch(c.pc) {
    case 0xc2a9: case 0xc2af: case 0xc2b5: case 0xc2f1: case 0xc2f7:
    case 0x5109: case 0x5111:
        if(!rd(b,c.pc==0xc2a9u?0x2054u:(c.pc==0xc2afu || c.pc==0xc2f1u)?0x2036u:0x2037u,&c.a))
            return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc2ab: case 0xc2b1: case 0xc2b7: case 0xc2f3: case 0xc2f9:
        cmp(&c,c.a,c.pc==0xc2abu || c.pc==0xc2b7u || c.pc==0xc2f9u?0xffu:0xfeu);
        c.pc+=2; n=2; break;
    case 0xc2ad: case 0xc2b3: case 0xc2b9: case 0xc2f5: case 0xc2fb: case 0xc302: {
        bool z=(c.p&2u)!=0, take;
        uint16_t dest;
        switch(c.pc) {
        case 0xc2ad: take=!z; dest=0xc2f1; break;
        case 0xc2b3: take=!z; dest=0xc2b9; break;
        case 0xc2b9: take=z; dest=0xc313; break;
        case 0xc2f5: take=!z; dest=0xc2fb; break;
        case 0xc2fb: take=z; dest=0xc313; break;
        default: take=!z; dest=0xc30e; break;
        }
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
    }
    case 0xc2bb: case 0xc2fd: case 0xc304: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xc2fdu?0x5109u:0x5111u; n=7; break; }
    case 0xc2be:
        if(!wr(b,0x20b3u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc2c0: case 0xc2c8: case 0xc2ce: case 0xc2df: case 0xc2e3: case 0xc307:
        cmp(&c,c.a,c.pc==0xc2c0u?4u:c.pc==0xc307u?5u:
            c.pc==0xc2c8u?2u:c.pc==0xc2ceu?0xffu:c.pc==0xc2dfu?5u:0x0eu);
        c.pc+=2; n=2; break;
    case 0xc2c2: case 0xc2ca: case 0xc2d0: case 0xc2d4: case 0xc2d8:
    case 0xc2e1: case 0xc2e5: case 0xc309: {
        bool z=(c.p&2u)!=0, carry=(c.p&1u)!=0, take;
        uint16_t dest;
        switch(c.pc) {
        case 0xc2c2: take=!z; dest=0xc2c8; break;
        case 0xc2ca: take=!z; dest=0xc2df; break;
        case 0xc2d0: take=!z; dest=0xc2ea; break;
        case 0xc2d4: take=z; dest=0xc2ea; break;
        case 0xc2d8: take=!z; dest=0xc2ea; break;
        case 0xc2e1: take=!carry; dest=0xc2ea; break;
        case 0xc2e5: take=carry; dest=0xc2ea; break;
        default: take=carry; dest=0xc30e; break;
        }
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
    }
    case 0xc2c4: {
        uint8_t v;
        if(!rd(b,0x20b8u,&v)||!wr(b,0x20b8u,(uint8_t)(v|1u))) return false;
        c.pc+=2; n=7; break; }
    case 0xc2c6: c.pc=0xc2eau; n=4; break;
    case 0xc2cc: case 0xc2d2: case 0xc2d6:
        if(!rd(b,c.pc==0xc2ccu?0x20bbu:c.pc==0xc2d2u?0x20adu:0x20acu,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc2ea: case 0xc30e: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x517eu; n=7; break; }
    case 0xc2ed: c.pc=0xc2afu; n=4; break;
    case 0xc311: c.pc=0xc2f1u; n=4; break;
    case 0xc300:
        if(!rd(b,0x2054u,&lo)) return false;
        cmp(&c,c.a,lo); c.pc+=2; n=4; break;
    case 0x510b: case 0x510c: case 0x510d: {
        unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x510e: case 0x5113: c.a&=c.pc==0x510eu?3u:0x3cu;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5115: case 0x5116:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5110: case 0x5117:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool jp_slot_pose_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={
        0xa5,0x54,0xc9,0xff,0xd0,0x42,0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,
        0xf0,0x58,0x20,0x0c,0x51,0x85,0xb3,0xc9,0x04,0xd0,0x04,0x87,0xb8,0x80,0x22,0xc9,
        0x02,0xd0,0x13,0xa5,0xbb,0xc9,0xff,0xd0,0x18,0xa5,0xad,0xf0,0x14,0xa5,0xac,0xd0,
        0x10,0x20,0xdd,0xc4,0x80,0x0b,0xc9,0x05,0x90,0x07,0xc9,0x0e,0xb0,0x03,0x20,0xcd,
        0xc4,0x20,0x79,0x51,0x80,0xc0,0x80,0x22,0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x16,0x20,0x04,0x51,0xc5,0x54,0xd0,0x0a,0x20,0x0c,0x51,0xc9,0x05,
        0x90,0x03,0x20,0xcd,0xc4,0x20,0x79,0x51,0x80,0xde};
    static const uint8_t face[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
    static const uint8_t dir[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du)
        return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if (!word(b,(uint16_t)(0x21e3u+shift),0x4577u) ||
        !word(b,(uint16_t)(0x21e5u+shift),0x4621u) ||
        !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x4e,0x5d},3) ||
        !word(b,(uint16_t)(0x21eau+shift),(shift?0xc5e2u:0xc578u)) ||
        !bytes(b,0xc2a9u,code,sizeof code) || !bytes(b,0x5104u,face,sizeof face) ||
        !bytes(b,0x510cu,dir,sizeof dir)) return false;
    TheronV1ColdCpu c=*cpu;
    bool helper=c.pc>=0x5104u && c.pc<=0x5112u;
    if (helper) {
        if (c.sp!=(uint8_t)(0xe0u+shift) ||
            (!word(b,(uint16_t)(0x21e1u+shift),0xc2bdu) &&
             !word(b,(uint16_t)(0x21e1u+shift),0xc2ffu) &&
             !word(b,(uint16_t)(0x21e1u+shift),0xc306u))) return false;
    } else if (c.sp!=(uint8_t)(0xe2u+shift)) return false;
    unsigned n; uint8_t lo,hi;
    switch(c.pc) {
    case 0xc2a9: case 0xc2af: case 0xc2b5: case 0xc2f1: case 0xc2f7:
    case 0x5104: case 0x510c:
        if(!rd(b,c.pc==0xc2a9u?0x2054u:(c.pc==0xc2afu || c.pc==0xc2f1u)?0x2036u:0x2037u,&c.a))
            return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc2ab: case 0xc2b1: case 0xc2b7: case 0xc2f3: case 0xc2f9:
        cmp(&c,c.a,c.pc==0xc2abu || c.pc==0xc2b7u || c.pc==0xc2f9u?0xffu:0xfeu);
        c.pc+=2; n=2; break;
    case 0xc2ad: case 0xc2b3: case 0xc2b9: case 0xc2f5: case 0xc2fb: case 0xc302: {
        bool z=(c.p&2u)!=0, take;
        uint16_t dest;
        switch(c.pc) {
        case 0xc2ad: take=!z; dest=0xc2f1; break;
        case 0xc2b3: take=!z; dest=0xc2b9; break;
        case 0xc2b9: take=z; dest=0xc313; break;
        case 0xc2f5: take=!z; dest=0xc2fb; break;
        case 0xc2fb: take=z; dest=0xc313; break;
        default: take=!z; dest=0xc30e; break;
        }
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
    }
    case 0xc2bb: case 0xc2fd: case 0xc304: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xc2fdu?0x5104u:0x510cu; n=7; break; }
    case 0xc2be:
        if(!wr(b,0x20b3u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc2c0: case 0xc2c8: case 0xc2ce: case 0xc2df: case 0xc2e3: case 0xc307:
        cmp(&c,c.a,c.pc==0xc2c0u?4u:c.pc==0xc307u?5u:
            c.pc==0xc2c8u?2u:c.pc==0xc2ceu?0xffu:c.pc==0xc2dfu?5u:0x0eu);
        c.pc+=2; n=2; break;
    case 0xc2c2: case 0xc2ca: case 0xc2d0: case 0xc2d4: case 0xc2d8:
    case 0xc2e1: case 0xc2e5: case 0xc309: {
        bool z=(c.p&2u)!=0, carry=(c.p&1u)!=0, take;
        uint16_t dest;
        switch(c.pc) {
        case 0xc2c2: take=!z; dest=0xc2c8; break;
        case 0xc2ca: take=!z; dest=0xc2df; break;
        case 0xc2d0: take=!z; dest=0xc2ea; break;
        case 0xc2d4: take=z; dest=0xc2ea; break;
        case 0xc2d8: take=!z; dest=0xc2ea; break;
        case 0xc2e1: take=!carry; dest=0xc2ea; break;
        case 0xc2e5: take=carry; dest=0xc2ea; break;
        default: take=carry; dest=0xc30e; break;
        }
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
    }
    case 0xc2c4: {
        uint8_t v;
        if(!rd(b,0x20b8u,&v)||!wr(b,0x20b8u,(uint8_t)(v|1u))) return false;
        c.pc+=2; n=7; break; }
    case 0xc2c6: c.pc=0xc2eau; n=4; break;
    case 0xc2cc: case 0xc2d2: case 0xc2d6:
        if(!rd(b,c.pc==0xc2ccu?0x20bbu:c.pc==0xc2d2u?0x20adu:0x20acu,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc2ea: case 0xc30e: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x5179u; n=7; break; }
    case 0xc2ed: c.pc=0xc2afu; n=4; break;
    case 0xc311: c.pc=0xc2f1u; n=4; break;
    case 0xc300:
        if(!rd(b,0x2054u,&lo)) return false;
        cmp(&c,c.a,lo); c.pc+=2; n=4; break;
    case 0x5106: case 0x5107: case 0x5108: {
        unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x5109: case 0x510e: c.a&=c.pc==0x5109u?3u:0x3cu;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5110: case 0x5111:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x510b: case 0x5112:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected pose calls $5179 from $C2EA or $C30E. The pointer
 * reader shares code with the scene slot, but retains this caller's frame. */
static bool jp_slot_pose_pointer(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x0c,0x44,0xbb,0xc2,0xb1,0x3a,0x85,0x36,0xc8,
        0xb1,0x3a,0x85,0x37,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if (cpu->sp!=(uint8_t)(0xe0u+shift) ||
        (!word(b,(uint16_t)(0x21e1u+shift),0xc2ecu) &&
         !word(b,(uint16_t)(0x21e1u+shift),0xc310u) &&
         !word(b,(uint16_t)(0x21e1u+shift),0xc4bcu)) ||
        !word(b,(uint16_t)(0x21e3u+shift),0x4577u) ||
        !word(b,(uint16_t)(0x21e5u+shift),0x4621u) ||
        !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x4e,0x5d},3) ||
        !word(b,(uint16_t)(0x21eau+shift),shift?0xc5e2u:0xc578u) ||
        !bytes(b,0x5179u,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
    switch(c.pc) {
    case 0x5179: case 0x517f:
        if(!rd(b,c.pc==0x5179u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x517b: case 0x5181: cmp(&c,c.a,c.pc==0x517bu?0xfeu:0xffu);
        c.pc+=2; n=2; break;
    case 0x517d: case 0x5183: {
        bool take=c.pc==0x517du?!(c.p&2u):!!(c.p&2u);
        c.pc=take?(c.pc==0x517du?0x5183u:0x5191u):(uint16_t)(c.pc+2u);
        n=take?4:2; break; }
    case 0x5185:
        if(!push(b,&c,0x51u)||!push(b,&c,0x86u)) return false;
        c.pc=0x5142u; n=8; break;
    case 0x5187: c.y=0; ++c.pc; n=2; break;
    case 0x5188: case 0x518d:
        if(!rd(b,0x203au,&lo)||!rd(b,0x203bu,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x518a: case 0x518f:
        if(!wr(b,c.pc==0x518au?0x2036u:0x2037u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x518c: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5191:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        { unsigned raw=lo|((unsigned)hi<<8);
          if(raw!=0xc2ecu && raw!=0xc310u && raw!=0xc4bcu) return false;
          c.pc=(uint16_t)(raw+1u); } n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_slot_pose_pointer(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,
        0xc9,0xff,0xf0,0x0c,0x44,0xbb,0xc2,0xb1,0x3a,0x85,0x36,0xc8,
        0xb1,0x3a,0x85,0x37,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if (cpu->sp!=(uint8_t)(0xe0u+shift) ||
        (!word(b,(uint16_t)(0x21e1u+shift),0xc2ecu) &&
         !word(b,(uint16_t)(0x21e1u+shift),0xc310u) &&
         !word(b,(uint16_t)(0x21e1u+shift),0xc4bcu)) ||
        !word(b,(uint16_t)(0x21e3u+shift),0x457du) ||
        !word(b,(uint16_t)(0x21e5u+shift),0x4627u) ||
        !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x50,0x5d},3) ||
        !word(b,(uint16_t)(0x21eau+shift),shift?0xc5e2u:0xc578u) ||
        !bytes(b,0x517eu,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
    switch(c.pc) {
    case 0x517e: case 0x5184:
        if(!rd(b,c.pc==0x517eu?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5180: case 0x5186: cmp(&c,c.a,c.pc==0x5180u?0xfeu:0xffu);
        c.pc+=2; n=2; break;
    case 0x5182: case 0x5188: {
        bool take=c.pc==0x5182u?!(c.p&2u):!!(c.p&2u);
        c.pc=take?(c.pc==0x5182u?0x5188u:0x5196u):(uint16_t)(c.pc+2u);
        n=take?4:2; break; }
    case 0x518a:
        if(!push(b,&c,0x51u)||!push(b,&c,0x8bu)) return false;
        c.pc=0x5147u; n=8; break;
    case 0x518c: c.y=0; ++c.pc; n=2; break;
    case 0x518d: case 0x5192:
        if(!rd(b,0x203au,&lo)||!rd(b,0x203bu,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x518f: case 0x5194:
        if(!wr(b,c.pc==0x518fu?0x2036u:0x2037u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x5191: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x5196:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        { unsigned raw=lo|((unsigned)hi<<8);
          if(raw!=0xc2ecu && raw!=0xc310u && raw!=0xc4bcu) return false;
          c.pc=(uint16_t)(raw+1u); } n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool jp_slot_bounds_frame(TheronV1SceneColdMappedBus *b)
{
    return ((word(b,0x21e6,0x51d2) && word(b,0x21e8,0xc479)) ||
            (word(b,0x21e6,0x51b5) && word(b,0x21e8,0xc480)) ||
            (word(b,0x21e6,0x51dd) && word(b,0x21e8,0xc499))) &&
        bytes(b,0x21ea,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9);
}

static bool us_slot_bounds_frame(TheronV1SceneColdMappedBus *b)
{
    return ((word(b,0x21e6,0x51d7) && word(b,0x21e8,0xc479)) ||
            (word(b,0x21e6,0x51ba) && word(b,0x21e8,0xc480)) ||
            (word(b,0x21e6,0x51e2) && word(b,0x21e8,0xc499))) &&
        bytes(b,0x21ea,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5},9);
}

/* Both packed-reader calls keep the same selected outer pose frame. */
static bool jp_slot_type_frame(TheronV1SceneColdMappedBus *b)
{
    return word(b,0x21e4u,0x5233u) &&
        ((word(b,0x21e6u,0x5248u) && word(b,0x21e8u,0xc34fu)) ||
         (word(b,0x21e6u,0x524du) && word(b,0x21e8u,0xc354u))) &&
        bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9);
}

/* The selected pose reader resumes the tile builder after $59B9.
 * The saved X and the $5186 pointer return remain above the pose frame. */
static bool jp_slot_pose_builder_tail(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0xfa,0xbd,0xf3,0x69,0x18,0x65,0x1a,0x85,0x3a,
        0xbd,0x03,0x6a,0x65,0x1b,0x85,0x3b,0xbd,0x13,0x6a,0x85,0x3c,
        0x20,0xe7,0x44,0x60};
    static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du)
        return false;
    bool type_reader=far->entry_sp==0xeeu && word(b,0x21e0u,0x51c9u) &&
        jp_slot_type_frame(b) && word(b,0x21eau,0x4577u) &&
        word(b,0x21ecu,0x4621u) &&
        bytes(b,0x21eeu,(const uint8_t[]){0x6e,0x4e,0x5d,0xe2,0xc5},5);
    bool bounds_reader=far->entry_sp==0xeeu && word(b,0x21e2,0x51c9) &&
        jp_slot_bounds_frame(b);
    uint8_t d=bounds_reader?0xe1u:type_reader?0xdfu:(uint8_t)(far->entry_sp-9u),bank;
    if (!bounds_reader && !type_reader && (!word(b,pose_stack(d,1),0x5186u) ||
        (!word(b,pose_stack(d,3),0xc2ecu) && !word(b,pose_stack(d,3),0xc310u) && !word(b,pose_stack(d,3),0xc4bcu)) ||
        !word(b,pose_stack(d,5),0x4577u) || !word(b,pose_stack(d,7),0x4621u) ||
        !rd(b,pose_stack(d,9),&bank) || bank!=0x6eu ||
        !word(b,pose_stack(d,10),0x5d4eu) ||
        !word(b,pose_stack(d,12),far->entry_sp==0xeeu?0xc5e2u:0xc578u)))
        return false;
    if (!bytes(b,0x5160u,code,sizeof code) || !bytes(b,0x44e7u,map,sizeof map))
        return false;
    TheronV1ColdCpu c=*cpu;
    bool mapper=c.pc>=0x44e7u && c.pc<=0x44f0u;
    if (mapper) {
        if (!word(b,pose_stack((uint8_t)(d-2u),1),0x5177u)) return false;
        unsigned depth=(c.pc==0x44e7u || c.pc==0x44f0u)?2u:
            (c.pc==0x44e8u || c.pc==0x44efu)?3u:4u;
        if(c.sp!=(uint8_t)(d-depth)) return false;
    } else if(c.sp!=(uint8_t)(d-(c.pc==0x5160u?1u:0u))) return false;
    unsigned n; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0x5160: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 0x5161: case 0x5169: case 0x5170: {
        uint16_t base=c.pc==0x5161u?0x69f3u:c.pc==0x5169u?0x6a03u:0x6a13u;
        if(!rd(b,(uint16_t)(base+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break; }
    case 0x5164: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x5165: case 0x516c:
        if(!rd(b,c.pc==0x5165u?0x201au:0x201bu,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x5167: case 0x516e: case 0x5173:
        if(!wr(b,c.pc==0x5167u?0x203au:c.pc==0x516eu?0x203bu:0x203cu,c.a))
            return false;
        c.pc+=2; n=4; break;
    case 0x5175: if(!push(b,&c,0x51u)||!push(b,&c,0x77u)) return false;
        c.pc=0x44e7u; n=7; break;
    case 0x44e7: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
        ++c.pc; n=3; break;
    case 0x44e8: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0x44e9: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44ea: if(!rd(b,0x2000u,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 0x44ec: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44ee: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44ef: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u;
        ++c.pc; n=4; break;
    case 0x44f0: case 0x5178: {
        uint16_t raw=c.pc==0x44f0u?0x5177u:(type_reader || bounds_reader)?0x51c9u:0x5186u;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=raw) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected pose's empty result copies $20A8 to $36/$37, then
 * conditionally draws and calls the next slot builder. */
static bool jp_slot_pose_postcopy(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x73,0xa8,0x20,0x36,0x20,0x02,0x00,
        0xa5,0xad,0xf0,0x0d,0xa5,0xbb,0xc9,0xff,0xf0,0x07,0xa6,0xaf,0xa4,
        0xae,0x20,0xbb,0x5d,0xa6,0xaf,0xa4,0xae,0x20,0x34,0x50,0xa5,
        0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xd0,0x03,0x4c,0xc0,0xc4};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du)
        return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if(cpu->sp!=(uint8_t)(0xe2u+shift) ||
       !word(b,(uint16_t)(0x21e3u+shift),0x4577u) ||
       !word(b,(uint16_t)(0x21e5u+shift),0x4621u) ||
       !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x4e,0x5d},3) ||
       !word(b,(uint16_t)(0x21eau+shift),shift?0xc5e2u:0xc578u) ||
       !bytes(b,0xc313u,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
    switch(c.pc) {
    case 0xc31a: case 0xc31e: case 0xc332: case 0xc338:
        if(!rd(b,c.pc==0xc31au?0x20adu:c.pc==0xc31eu?0x20bbu:
            c.pc==0xc332u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc320: case 0xc334: case 0xc33a:
        cmp(&c,c.a,c.pc==0xc334u?0xfeu:0xffu); c.pc+=2; n=2; break;
    case 0xc31c: case 0xc322: case 0xc336: case 0xc33c: {
        bool z=(c.p&2u)!=0, take=(c.pc==0xc31cu || c.pc==0xc322u)?z:!z;
        uint16_t dest=c.pc==0xc31cu || c.pc==0xc322u?0xc32bu:
            c.pc==0xc336u?0xc33cu:0xc341u;
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc324: case 0xc326: case 0xc32b: case 0xc32d:
        if(!rd(b,(c.pc==0xc324u || c.pc==0xc32bu)?0x20afu:0x20aeu,&v)) return false;
        if(c.pc==0xc324u || c.pc==0xc32bu) c.x=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0xc328: case 0xc32f: {
        uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8))||!push(b,&c,(uint8_t)raw)) return false;
        c.pc=c.pc==0xc328u?0x5dbbu:0x5034u; n=7; break; }
    case 0xc33e: c.pc=0xc4c0u; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_slot_pose_postcopy(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x73,0xa8,0x20,0x36,0x20,0x02,0x00,
        0xa5,0xad,0xf0,0x0d,0xa5,0xbb,0xc9,0xff,0xf0,0x07,0xa6,0xaf,0xa4,
        0xae,0x20,0xbd,0x5d,0xa6,0xaf,0xa4,0xae,0x20,0x39,0x50,0xa5,
        0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xd0,0x03,0x4c,0xc0,0xc4};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du)
        return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if(cpu->sp!=(uint8_t)(0xe2u+shift) ||
       !word(b,(uint16_t)(0x21e3u+shift),0x457du) ||
       !word(b,(uint16_t)(0x21e5u+shift),0x4627u) ||
       !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x50,0x5d},3) ||
       !word(b,(uint16_t)(0x21eau+shift),shift?0xc5e2u:0xc578u) ||
       !bytes(b,0xc313u,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
    switch(c.pc) {
    case 0xc31a: case 0xc31e: case 0xc332: case 0xc338:
        if(!rd(b,c.pc==0xc31au?0x20adu:c.pc==0xc31eu?0x20bbu:
            c.pc==0xc332u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc320: case 0xc334: case 0xc33a:
        cmp(&c,c.a,c.pc==0xc334u?0xfeu:0xffu); c.pc+=2; n=2; break;
    case 0xc31c: case 0xc322: case 0xc336: case 0xc33c: {
        bool z=(c.p&2u)!=0, take=(c.pc==0xc31cu || c.pc==0xc322u)?z:!z;
        uint16_t dest=c.pc==0xc31cu || c.pc==0xc322u?0xc32bu:
            c.pc==0xc336u?0xc33cu:0xc341u;
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc324: case 0xc326: case 0xc32b: case 0xc32d:
        if(!rd(b,(c.pc==0xc324u || c.pc==0xc32bu)?0x20afu:0x20aeu,&v)) return false;
        if(c.pc==0xc324u || c.pc==0xc32bu) c.x=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0xc328: case 0xc32f: {
        uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8))||!push(b,&c,(uint8_t)raw)) return false;
        c.pc=c.pc==0xc328u?0x5dbdu:0x5039u; n=7; break; }
    case 0xc33e: c.pc=0xc4c0u; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected postcopy enters the type test with its original far frame. */
static bool jp_slot_pose_type(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t test[]={0x20,0x0c,0x51,0x85,0xb3,0xc9,0x03,0xf0,0x03,
                                 0x4c,0xb4,0xc4,0x20,0x47,0x52};
    static const uint8_t leaf[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    static const uint8_t other[]={0xa5,0xb3,0xc9,0x04,0xb0,0x06,0x20,0x79,0x51,0x4c,0x32,0xc3};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if (!word(b,(uint16_t)(0x21e3u+shift),0x4577u) ||
        !word(b,(uint16_t)(0x21e5u+shift),0x4621u) ||
        !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x4e,0x5d},3) ||
        !word(b,(uint16_t)(0x21eau+shift),shift?0xc5e2u:0xc578u) ||
        !bytes(b,0xc341u,test,sizeof test) || !bytes(b,0x510cu,leaf,sizeof leaf) ||
        !bytes(b,0xc4b4u,other,sizeof other)) return false;
    TheronV1ColdCpu c=*cpu;
    bool inner=c.pc>=0x510cu && c.pc<=0x5112u;
    if (inner ? (c.sp!=(uint8_t)(0xe0u+shift) ||
                  !word(b,(uint16_t)(0x21e1u+shift),0xc343u))
              : c.sp!=(uint8_t)(0xe2u+shift)) return false;
    unsigned n; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0xc341:
        if(!push(b,&c,0xc3)||!push(b,&c,0x43)) return false;
        c.pc=0x510c; n=7; break;
    case 0x510c: if(!rd(b,0x2037,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x510e: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5110: case 0x5111:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
        ++c.pc; n=2; break;
    case 0x5112:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=0x43||hi!=0xc3) return false;
        c.pc=0xc344; n=7; break;
    case 0xc344: case 0xc4b4:
        if(c.pc==0xc344) { if(!wr(b,0x20b3,c.a)) return false; }
        else { if(!rd(b,0x20b3,&v)) return false; c.a=v; nz(&c,v); }
        c.pc+=2; n=4; break;
    case 0xc346: case 0xc4b6: cmp(&c,c.a,c.pc==0xc346?3:4);
        c.pc+=2; n=2; break;
    case 0xc348: { bool take=(c.p&2u)!=0; c.pc=take?0xc34d:0xc34a; n=take?4:2; break; }
    case 0xc34a: c.pc=0xc4b4; n=4; break;
    case 0xc4b8: { bool take=(c.p&1u)!=0; c.pc=take?0xc4c0:0xc4ba; n=take?4:2; break; }
    case 0xc4ba: case 0xc34d: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xc4ba?0x5179:0x5247; n=7; break; }
    case 0xc4bd: c.pc=0xc332; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_slot_pose_type(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t test[]={0x20,0x11,0x51,0x85,0xb3,0xc9,0x03,0xf0,0x03,
                                 0x4c,0xb4,0xc4,0x20,0x4c,0x52};
    static const uint8_t leaf[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
    static const uint8_t other[]={0xa5,0xb3,0xc9,0x04,0xb0,0x06,0x20,0x7e,0x51,0x4c,0x32,0xc3};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
    unsigned shift=far->entry_sp==0xeeu?7u:0u;
    if (!word(b,(uint16_t)(0x21e3u+shift),0x457du) ||
        !word(b,(uint16_t)(0x21e5u+shift),0x4627u) ||
        !bytes(b,(uint16_t)(0x21e7u+shift),(const uint8_t[]){0x6e,0x50,0x5d},3) ||
        !word(b,(uint16_t)(0x21eau+shift),shift?0xc5e2u:0xc578u) ||
        !bytes(b,0xc341u,test,sizeof test) || !bytes(b,0x5111u,leaf,sizeof leaf) ||
        !bytes(b,0xc4b4u,other,sizeof other)) return false;
    TheronV1ColdCpu c=*cpu;
    bool inner=c.pc>=0x5111u && c.pc<=0x5117u;
    if (inner ? (c.sp!=(uint8_t)(0xe0u+shift) ||
                  !word(b,(uint16_t)(0x21e1u+shift),0xc343u))
              : c.sp!=(uint8_t)(0xe2u+shift)) return false;
    unsigned n; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0xc341:
        if(!push(b,&c,0xc3)||!push(b,&c,0x43)) return false;
        c.pc=0x5111; n=7; break;
    case 0x5111: if(!rd(b,0x2037,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5113: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5115: case 0x5116:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
        ++c.pc; n=2; break;
    case 0x5117:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=0x43||hi!=0xc3) return false;
        c.pc=0xc344; n=7; break;
    case 0xc344: case 0xc4b4:
        if(c.pc==0xc344) { if(!wr(b,0x20b3,c.a)) return false; }
        else { if(!rd(b,0x20b3,&v)) return false; c.a=v; nz(&c,v); }
        c.pc+=2; n=4; break;
    case 0xc346: case 0xc4b6: cmp(&c,c.a,c.pc==0xc346?3:4);
        c.pc+=2; n=2; break;
    case 0xc348: { bool take=(c.p&2u)!=0; c.pc=take?0xc34d:0xc34a; n=take?4:2; break; }
    case 0xc34a: c.pc=0xc4b4; n=4; break;
    case 0xc4b8: { bool take=(c.p&1u)!=0; c.pc=take?0xc4c0:0xc4ba; n=take?4:2; break; }
    case 0xc4ba: case 0xc34d: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xc4ba?0x517e:0x524c; n=7; break; }
    case 0xc4bd: c.pc=0xc332; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected type-3 path calls the packed reader through $5247. */
static bool jp_slot_type_reader(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t outer[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
    static const uint8_t reader[]={0xa9,0x03,0x44,0x91,0xaa,0x88,0xb1,0x3a,0x60};
    static const uint8_t packed[]={0x48,0xda,0x20,0x42,0x51,0xfa,0x7a,0xb1,0x3a,0x60};
    static const uint8_t entry[]={0x44,0xe7,0x29,0x7f,0x60};
    static const uint8_t second_code[]={0x44,0xe2,0x86,0x8a,0x0a,0x26,0x8a,0x62,0x2a,0xaa,0xa5,0x8a,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au || far->entry_sp!=0xeeu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        (!word(b,0x21e8u,0xc34fu) && !word(b,0x21e8u,0xc354u)) ||
        !bytes(b,0x21eau,outer,sizeof outer) || !bytes(b,0x524cu,second_code,sizeof second_code) ||
        !bytes(b,0x5247u,entry,sizeof entry) || !bytes(b,0x5230u,reader,sizeof reader) ||
        !bytes(b,0x51c5u,packed,sizeof packed) ||
        !bytes(b,0xc34du,(const uint8_t[]){0x20,0x47,0x52,0x85,0xb2,0x20,0x4c,0x52},8))
        return false;
    bool second=word(b,0x21e8u,0xc354u);
    uint16_t ret=second?0x524du:0x5248u;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
    switch(c.pc) {
    case 0x5247: case 0x524c:
        if(c.sp!=0xe7 || (c.pc==0x524c)!=second || !push(b,&c,0x52)||
           !push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x5230; n=8; break;
    case 0x5230: case 0x5232:
        if(c.sp!=0xe5 || !word(b,0x21e6,ret)) return false;
        if(c.pc==0x5230) { c.a=3; nz(&c,c.a); c.pc+=2; n=2; }
        else { if(!push(b,&c,0x52)||!push(b,&c,0x33)) return false;
            c.pc=0x51c5; n=8; } break;
    case 0x51c5: case 0x51c6: case 0x51c7: {
        unsigned depth=c.pc-0x51c5u;
        if(c.sp!=(uint8_t)(0xe3u-depth) || !word(b,0x21e4,0x5233) ||
           !word(b,0x21e6,ret)) return false;
        if(depth<2u) { if(!push(b,&c,depth?c.x:c.a)) return false;
            ++c.pc; n=3; }
        else { if(!push(b,&c,0x51)||!push(b,&c,0xc9)) return false;
            c.pc=0x5142; n=7; } break; }
    case 0x51ca: case 0x51cb: case 0x51cc: case 0x51ce:
        if(c.sp!=(uint8_t)(c.pc==0x51ca?0xe1:c.pc==0x51cb?0xe2:0xe3) ||
           !word(b,0x21e4,0x5233)||!word(b,0x21e6,ret)) return false;
        if(c.pc==0x51ca) { if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; }
        else if(c.pc==0x51cb) { if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; }
        else if(c.pc==0x51cc) { if(!rd(b,0x203a,&lo)||!rd(b,0x203b,&hi)||
            !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; }
        else { if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=0x33||hi!=0x52) return false;
            c.pc=0x5234; n=7; } break;
    case 0x5234: case 0x5235: case 0x5236: case 0x5238:
        if(c.sp!=0xe5 || !word(b,0x21e6,ret)) return false;
        if(c.pc==0x5234) { c.x=c.a; nz(&c,c.x); ++c.pc; n=2; }
        else if(c.pc==0x5235) { --c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if(c.pc==0x5236) { if(!rd(b,0x203a,&lo)||!rd(b,0x203b,&hi)||
            !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; }
        else { if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=(uint8_t)ret||hi!=0x52) return false;
            c.pc=second?0x524e:0x5249; n=7; } break;
    case 0x5249: if(c.sp!=0xe7) return false;
        c.a&=0x7f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x524b: if(c.sp!=0xe7 || !pop(b,&c,&lo)||!pop(b,&c,&hi)||
        lo!=0x4f||hi!=0xc3) return false;
        c.pc=0xc350; n=7; break;
    case 0x524e: if(c.sp!=0xe7 || !wr(b,0x208a,c.x)) return false;
        c.pc+=2; n=4; break;
    case 0x5250: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5251: if(!rd(b,0x208a,&v)) return false;
        { unsigned carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v>>7));
          v=(uint8_t)((v<<1)|carry); }
        if(!wr(b,0x208a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x5253: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x5254: { unsigned carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x5255: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x5256: if(!rd(b,0x208a,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x5258: if(c.sp!=0xe7 || !pop(b,&c,&lo)||!pop(b,&c,&hi)||
        lo!=0x54||hi!=0xc3 || !second) return false;
        c.pc=0xc355; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_slot_type_reader(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    unsigned shift=far && far->entry_sp==0xeeu?7u:0u;
    const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,shift?0xe2u:0x78u,0xc5};
    static const uint8_t reader[]={0xa9,0x03,0x44,0x91,0xaa,0x88,0xb1,0x3a,0x60};
    static const uint8_t packed[]={0x48,0xda,0x20,0x47,0x51,0xfa,0x7a,0xb1,0x3a,0x60};
    static const uint8_t entry[]={0x44,0xe7,0x29,0x7f,0x60};
    static const uint8_t second_code[]={0x44,0xe2,0x86,0x8a,0x0a,0x26,0x8a,0x62,0x2a,0xaa,0xa5,0x8a,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu || (far->entry_sp!=0xeeu && far->entry_sp!=0xe7u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        (!word(b,(uint16_t)(0x21e1u+shift),0xc34fu) && !word(b,(uint16_t)(0x21e1u+shift),0xc354u)) ||
        !bytes(b,(uint16_t)(0x21e3u+shift),outer,sizeof outer) || !bytes(b,0x5251u,second_code,sizeof second_code) ||
        !bytes(b,0x524cu,entry,sizeof entry) || !bytes(b,0x5235u,reader,sizeof reader) ||
        !bytes(b,0x51cau,packed,sizeof packed) ||
        !bytes(b,0xc34du,(const uint8_t[]){0x20,0x4c,0x52,0x85,0xb2,0x20,0x51,0x52},8))
        return false;
    bool second=word(b,(uint16_t)(0x21e1u+shift),0xc354u);
    uint16_t ret=second?0x5252u:0x524du;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
    switch(c.pc) {
    case 0x524c: case 0x5251:
        if(c.sp!=(uint8_t)(0xe0u+shift) || (c.pc==0x5251)!=second || !push(b,&c,0x52)||
           !push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x5235; n=8; break;
    case 0x5235: case 0x5237:
        if(c.sp!=(uint8_t)(0xdeu+shift) || !word(b,(uint16_t)(0x21dfu+shift),ret)) return false;
        if(c.pc==0x5235) { c.a=3; nz(&c,c.a); c.pc+=2; n=2; }
        else { if(!push(b,&c,0x52)||!push(b,&c,0x38)) return false;
            c.pc=0x51ca; n=8; } break;
    case 0x51ca: case 0x51cb: case 0x51cc: {
        unsigned depth=c.pc-0x51cau;
        if(c.sp!=(uint8_t)(0xe3u-depth) || !word(b,(uint16_t)(0x21ddu+shift),0x5238) ||
           !word(b,(uint16_t)(0x21dfu+shift),ret)) return false;
        if(depth<2u) { if(!push(b,&c,depth?c.x:c.a)) return false;
            ++c.pc; n=3; }
        else { if(!push(b,&c,0x51)||!push(b,&c,0xce)) return false;
            c.pc=0x5147; n=7; } break; }
    case 0x51cf: case 0x51d0: case 0x51d1: case 0x51d3:
        if(c.sp!=(uint8_t)(c.pc==0x51cf?(uint8_t)(0xdau+shift):c.pc==0x51d0?(uint8_t)(0xdbu+shift):(uint8_t)(0xdcu+shift)) ||
           !word(b,(uint16_t)(0x21ddu+shift),0x5238)||!word(b,(uint16_t)(0x21dfu+shift),ret)) return false;
        if(c.pc==0x51cf) { if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; }
        else if(c.pc==0x51d0) { if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; }
        else if(c.pc==0x51d1) { if(!rd(b,0x203a,&lo)||!rd(b,0x203b,&hi)||
            !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; }
        else { if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=0x38||hi!=0x52) return false;
            c.pc=0x5239; n=7; } break;
    case 0x5239: case 0x523a: case 0x523b: case 0x523d:
        if(c.sp!=(uint8_t)(0xdeu+shift) || !word(b,(uint16_t)(0x21dfu+shift),ret)) return false;
        if(c.pc==0x5239) { c.x=c.a; nz(&c,c.x); ++c.pc; n=2; }
        else if(c.pc==0x523a) { --c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if(c.pc==0x523b) { if(!rd(b,0x203a,&lo)||!rd(b,0x203b,&hi)||
            !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; }
        else { if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||lo!=(uint8_t)ret||hi!=0x52) return false;
            c.pc=second?0x5253:0x524e; n=7; } break;
    case 0x524e: if(c.sp!=(uint8_t)(0xe0u+shift)) return false;
        c.a&=0x7f; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x5250: if(c.sp!=(uint8_t)(0xe0u+shift) || !pop(b,&c,&lo)||!pop(b,&c,&hi)||
        lo!=0x4f||hi!=0xc3) return false;
        c.pc=0xc350; n=7; break;
    case 0x5253: if(c.sp!=(uint8_t)(0xe0u+shift) || !wr(b,0x208a,c.x)) return false;
        c.pc+=2; n=4; break;
    case 0x5255: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0x5256: if(!rd(b,0x208a,&v)) return false;
        { unsigned carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v>>7));
          v=(uint8_t)((v<<1)|carry); }
        if(!wr(b,0x208a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0x5258: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
    case 0x5259: { unsigned carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x525a: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0x525b: if(!rd(b,0x208a,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x525d: if(c.sp!=(uint8_t)(0xe0u+shift) || !pop(b,&c,&lo)||!pop(b,&c,&hi)||
        lo!=0x54||hi!=0xc3 || !second) return false;
        c.pc=0xc355; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected US type reader calls the address builder with three
 * additional return words beneath the builder's own JSR. */
static bool us_slot_bounds_frame(TheronV1SceneColdMappedBus *b);
static bool us_slot_type_builder(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu ||
        (far->entry_sp!=0xe7u && far->entry_sp!=0xeeu) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du)
        return false;
    uint8_t pointer_d=(uint8_t)(far->entry_sp-9u);
    bool pointer=word(b,pose_stack(pointer_d,1),0x518bu) &&
        (word(b,pose_stack(pointer_d,3),0xc2ecu) ||
         word(b,pose_stack(pointer_d,3),0xc310u) ||
         word(b,pose_stack(pointer_d,3),0xc4bcu));
    bool bounds=far->entry_sp==0xeeu && word(b,0x21e2u,0x51ceu) &&
        us_slot_bounds_frame(b);
    uint8_t d=bounds?0xe1u:pointer?pointer_d:(uint8_t)(far->entry_sp-15u),bank;
    if (bounds ? false : pointer ? (!word(b,pose_stack(d,1),0x518bu) ||
        !word(b,pose_stack(d,5),0x457du) || !word(b,pose_stack(d,7),0x4627u) ||
        !rd(b,pose_stack(d,9),&bank) || bank!=0x6eu ||
        !word(b,pose_stack(d,10),0x5d50u) ||
        !word(b,pose_stack(d,12),far->entry_sp==0xeeu?0xc5e2u:0xc578u)) :
       (!word(b,pose_stack(d,1),0x51ceu) || !word(b,pose_stack(d,5),0x5238u) ||
        (!word(b,pose_stack(d,7),0x524du) && !word(b,pose_stack(d,7),0x5252u)) ||
        (!word(b,pose_stack(d,9),0xc34fu) && !word(b,pose_stack(d,9),0xc354u)) ||
        !word(b,pose_stack(d,11),0x457du) || !word(b,pose_stack(d,13),0x4627u) ||
        !rd(b,pose_stack(d,15),&bank) || bank!=0x6eu ||
        !word(b,pose_stack(d,16),0x5d50u) ||
        !word(b,pose_stack(d,18),far->entry_sp==0xeeu?0xc5e2u:0xc578u)) ||
        !bytes(b,0x5147u,(const uint8_t[]){0x20,0x11,0x51,0xaa,0xa9,0x0c,0x20,0xed,0x44,
          0xda,0xbd,0xb7,0x69,0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,
          0x29,0x03,0x85,0x15,0x20,0xbb,0x59},30) ||
        !bytes(b,0x5165u,(const uint8_t[]){0xfa,0xbd,0xc7,0x69,0x18,0x65,0x1a,0x85,0x3a,
          0xbd,0xd7,0x69,0x65,0x1b,0x85,0x3b,0xbd,0xe7,0x69,0x85,0x3c,0x20,0xed,0x44,0x60},25) ||
        !bytes(b,0x5111u,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7) ||
        !bytes(b,0x44edu,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60},10))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned o=(uint16_t)(c.pc-0x5147u),l=(uint16_t)(c.pc-0x5111u),
             m=(uint16_t)(c.pc-0x44edu),depth,n;
    bool builder=o==0u || o==3u || o==4u || o==6u || o==9u || o==10u ||
        o==13u || o==15u || o==17u || o==19u || o==21u || o==23u || o==25u ||
        o==27u || o==30u || o==31u || o==34u || o==35u || o==37u ||
        o==39u || o==42u || o==44u || o==46u || o==49u || o==51u || o==54u;
    bool leaf=l==0u || l==2u || l==4u || l==5u || l==6u;
    bool map=m==0u || m==1u || m==2u || m==3u || m==5u || m==7u || m==8u || m==9u;
    if(builder) depth=o>=10u && o<=30u?1u:0u;
    else if(leaf) depth=2u;
    else if(map) depth=m==0u || m==9u?2u:m==1u || m==8u?3u:4u;
    else return false;
    if(c.sp!=(uint8_t)(d-depth) ||
       (leaf && !word(b,pose_stack((uint8_t)(d-2u),1),0x5149u)) ||
       (map && !word(b,pose_stack((uint8_t)(d-2u),1),
            word(b,pose_stack((uint8_t)(d-2u),1),0x514fu)?0x514fu:0x517cu))) return false;
    uint8_t v,lo,hi;
    if(builder) switch(o) {
    case 0: case 6: case 51: { uint16_t ret=c.pc+2u;
        if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=o==0u?0x5111u:0x44edu; n=7; break; }
    case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 9: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
    case 10: if(!rd(b,(uint16_t)(0x69b7u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 13: case 15: case 19: case 25:
        if(!wr(b,(uint16_t)(0x2000u+(o==13u?0x16u:o==15u?0x17u:o==19u?0x14u:0x15u)),
            o==15u?0u:c.a)) return false;
        c.pc+=2; n=4; break;
    case 17: case 21: if(!rd(b,o==17u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 23: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 30: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 31: case 39: case 46: {
        uint16_t base=o==31u?0x69c7u:o==39u?0x69d7u:0x69e7u;
        if(!rd(b,(uint16_t)(base+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break; }
    case 34: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 35: case 42:
        if(!rd(b,o==35u?0x201au:0x201bu,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 37: case 44: case 49:
        if(!wr(b,o==37u?0x203au:o==44u?0x203bu:0x203cu,c.a)) return false;
        c.pc+=2; n=4; break;
    case 54: if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=
        (pointer?0x518bu:0x51ceu)) return false;
        c.pc=pointer?0x518cu:0x51cfu; n=7; break;
    case 27: { uint16_t ret=c.pc+2u;
        if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x59bbu; n=7; break; }
    default: return false;
    } else if(leaf) switch(l) {
    case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 6: if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=0x5149u) return false;
        c.pc=0x514au; n=7; break;
    default: return false;
    } else switch(m) {
    case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 9: {
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
        if(raw!=0x514fu && raw!=0x517cu) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The type reader returns to $C350. Dispatch through the original JP table. */
static bool jp_slot_pose_dispatch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x85,0xb2,0x20,0x4c,0x52,0x85,0xb5,0xa5,0xad,
        0x85,0xb4,0xa5,0x54,0xc9,0xff,0xf0,0x03,0x4c,0x23,0xc4,0xa5,0xb2,
        0xc9,0x0a,0x90,0x03,0x4c,0xba,0xc4,0x0a,0xa8,0xb9,0x7c,0xc3,
        0x85,0xa2,0xb9,0x7d,0xc3,0x85,0xa3,0x6c,0xa2,0x20};
    static const uint8_t table[]={0xba,0xc4,0x90,0xc3,0x9b,0xc3,0xac,0xc3,0xd4,0xc3,
        0xe0,0xc3,0xd1,0xc3,0xee,0xc3,0xfa,0xc3,0x09,0xc4};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au || far->entry_sp!=0xeeu ||
        cpu->sp!=0xe9u || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !word(b,0x21e8u,cpu->pc<=0xc352u?0xc34fu:0xc354u) ||
        !bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9) ||
        !bytes(b,0xc350u,code,sizeof code) || !bytes(b,0xc37cu,table,sizeof table))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0xc350: if(!wr(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
    case 0xc352:
        if(!push(b,&c,0xc3)||!push(b,&c,0x54)) return false;
        c.pc=0x524c; n=7; break;
    case 0xc355: if(!wr(b,0x20b5,c.a)) return false; c.pc+=2; n=4; break;
    case 0xc357: case 0xc35b: case 0xc364: case 0xc36f: case 0xc374: {
        uint16_t a=c.pc==0xc357?0x20ad:c.pc==0xc35b?0x2054:c.pc==0xc364?0x20b2:
            (uint16_t)((c.pc==0xc36f?0xc37cu:0xc37du)+c.y);
        if(!rd(b,a,&c.a)) return false; nz(&c,c.a);
        c.pc+=c.pc==0xc36f || c.pc==0xc374?3:2;
        n=(a>=0xc000u)?5:4; break; }
    case 0xc359: case 0xc372: case 0xc377:
        if(!wr(b,c.pc==0xc359?0x20b4:c.pc==0xc372?0x20a2:0x20a3,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc35d: case 0xc366: cmp(&c,c.a,c.pc==0xc35d?0xff:0x0a);
        c.pc+=2; n=2; break;
    case 0xc35f: case 0xc368: {
        bool take=c.pc==0xc35f?!!(c.p&2u):!(c.p&1u);
        c.pc=take?(c.pc==0xc35f?0xc364:0xc36d):(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc361: c.pc=0xc423; n=4; break;
    case 0xc36a: c.pc=0xc4ba; n=4; break;
    case 0xc36d: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc36e: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xc379:
        if(!rd(b,0x20a2,&lo)||!rd(b,0x20a3,&hi)) return false;
        v=(uint8_t)(lo|((unsigned)hi<<8));
        (void)v; c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_slot_pose_dispatch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x85,0xb2,0x20,0x51,0x52,0x85,0xb5,0xa5,0xad,
        0x85,0xb4,0xa5,0x54,0xc9,0xff,0xf0,0x03,0x4c,0x23,0xc4,0xa5,0xb2,
        0xc9,0x0a,0x90,0x03,0x4c,0xba,0xc4,0x0a,0xa8,0xb9,0x7c,0xc3,
        0x85,0xa2,0xb9,0x7d,0xc3,0x85,0xa3,0x6c,0xa2,0x20};
    static const uint8_t table[]={0xba,0xc4,0x90,0xc3,0x9b,0xc3,0xac,0xc3,0xd4,0xc3,
        0xe0,0xc3,0xd1,0xc3,0xee,0xc3,0xfa,0xc3,0x09,0xc4};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu || (far->entry_sp!=0xeeu && far->entry_sp!=0xe7u) ||
        cpu->sp!=(far->entry_sp==0xeeu?0xe9u:0xe2u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !word(b,far->entry_sp==0xeeu?0x21e8u:0x21e1u,cpu->pc<=0xc352u?0xc34fu:0xc354u) ||
        !bytes(b,far->entry_sp==0xeeu?0x21eau:0x21e3u,
            (const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,
               far->entry_sp==0xeeu?0xe2u:0x78u,0xc5},9) ||
        !bytes(b,0xc350u,code,sizeof code) || !bytes(b,0xc37cu,table,sizeof table))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0xc350: if(!wr(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
    case 0xc352:
        if(!push(b,&c,0xc3)||!push(b,&c,0x54)) return false;
        c.pc=0x5251; n=7; break;
    case 0xc355: if(!wr(b,0x20b5,c.a)) return false; c.pc+=2; n=4; break;
    case 0xc357: case 0xc35b: case 0xc364: case 0xc36f: case 0xc374: {
        uint16_t a=c.pc==0xc357?0x20ad:c.pc==0xc35b?0x2054:c.pc==0xc364?0x20b2:
            (uint16_t)((c.pc==0xc36f?0xc37cu:0xc37du)+c.y);
        if(!rd(b,a,&c.a)) return false; nz(&c,c.a);
        c.pc+=c.pc==0xc36f || c.pc==0xc374?3:2;
        n=(a>=0xc000u)?5:4; break; }
    case 0xc359: case 0xc372: case 0xc377:
        if(!wr(b,c.pc==0xc359?0x20b4:c.pc==0xc372?0x20a2:0x20a3,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc35d: case 0xc366: cmp(&c,c.a,c.pc==0xc35d?0xff:0x0a);
        c.pc+=2; n=2; break;
    case 0xc35f: case 0xc368: {
        bool take=c.pc==0xc35f?!!(c.p&2u):!(c.p&1u);
        c.pc=take?(c.pc==0xc35f?0xc364:0xc36d):(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc361: c.pc=0xc423; n=4; break;
    case 0xc36a: c.pc=0xc4ba; n=4; break;
    case 0xc36d: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc36e: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xc379:
        if(!rd(b,0x20a2,&lo)||!rd(b,0x20a3,&hi)) return false;
        v=(uint8_t)(lo|((unsigned)hi<<8));
        (void)v; c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Table entry $C3AC tests the selected bounds before choosing the draw or
 * the common continuation. The $C354 return remains below this branch. */
static bool native_slot_pose_bounds(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,bool jp,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0xbb,0xc9,0xff,0xd0,0x1f,0xa5,0xda,
        0xf0,0x1b,0xa5,0xb5,0xd0,0x06,0xa5,0xac,0xd0,0x13,0x80,0x0f,
        0x64,0xb4,0xa5,0xad,0xf0,0x09,0xa5,0x3f,0x1a,0xc5,0xb5,0xd0,
        0x02,0x87,0xb4,0x80,0x50,0x4c,0xba,0xc4};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=(jp?0x5d4au:0x5d4cu) || far->entry_sp!=0xeeu ||
        cpu->sp!=0xe9u || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !word(b,0x21e8u,0xc354u) ||
        !bytes(b,0x21eau,(const uint8_t[]){jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6e,jp?0x4e:0x50,0x5d,0xe2,0xc5},9) ||
        !bytes(b,0xc3acu,code,sizeof code) || !bytes(b,0xc421u,(const uint8_t[]){0x80,0x54},2))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
    switch(c.pc) {
    case 0xc3ac: case 0xc3b2: case 0xc3b6: case 0xc3ba: case 0xc3c2: case 0xc3c6:
        if(!rd(b,c.pc==0xc3ac?0x20bb:c.pc==0xc3b2?0x20da:c.pc==0xc3b6?0x20b5:
            c.pc==0xc3ba?0x20ac:c.pc==0xc3c2?0x20ad:0x203f,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc3ae: cmp(&c,c.a,0xff); c.pc+=2; n=2; break;
    case 0xc3b0: case 0xc3b8: case 0xc3bc: case 0xc3cb: {
        bool take=!(c.p&2u);
        uint16_t dest=c.pc==0xc3b8?0xc3c0:c.pc==0xc3cb?0xc3cf:0xc3d1;
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc3b4: case 0xc3c4: {
        bool take=!!(c.p&2u); c.pc=take?(c.pc==0xc3b4?0xc3d1:0xc3cf):
            (uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc3be: c.pc=0xc3cf; n=4; break;
    case 0xc3c0: if(!wr(b,0x20b4,0)) return false; c.pc+=2; n=4; break;
    case 0xc3c8: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
    case 0xc3c9: if(!rd(b,0x20b5,&v)) return false;
        cmp(&c,c.a,v); c.pc+=2; n=4; break;
    case 0xc3cd: if(!rd(b,0x20b4,&v)||!wr(b,0x20b4,(uint8_t)(v|1u))) return false;
        c.pc+=2; n=7; break;
    case 0xc3cf: c.pc=0xc421; n=4; break;
    case 0xc3d1: c.pc=0xc4ba; n=4; break;
    case 0xc421: c.pc=0xc477; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected bounds routine calls three packed readers through $51C5. */
/* The selected bounds call uses a bank-$68 stub and a nested far call. */
static bool jp_slot_bounds_stub(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t stub[]={0x20,0xdd,0x45,0x1d,0x71,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au || far->entry_sp!=0xeeu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !bytes(b,0x5d70u,stub,sizeof stub) ||
        !bytes(b,0xc4a2u,(const uint8_t[]){0x20,0x70,0x5d},3) ||
        !bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9))
        return false;
    TheronV1ColdCpu c=*cpu;
    if (c.pc==0x5d70u && c.sp==0xe7u && word(b,0x21e8u,0xc4a4u)) {
        if (!push(b,&c,0x5du) || !push(b,&c,0x72u)) return false;
        c.pc=0x45ddu; *cycles=7;
    } else if (c.pc==0x5d75u && c.sp==0xe7u && word(b,0x21e8u,0xc4a4u)) {
        uint8_t lo,hi;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); *cycles=7;
    } else return false;
    *cpu=c; return true;
}

/* The first US bounds packed reader returns through $51BB to $C481.
 * Its saved registers and $51BA frame remain live across the product. */
static bool us_bounds_packed_tail(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t packed[]={0x48,0xda,0x20,0x47,0x51,0xfa,0x7a,0xb1,0x3a,0x60};
    static const uint8_t caller[]={0xa9,0x04,0x44,0x0f,0x29,0x18,0x4a,0x4a,0x4a,0x60};
    if(!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
       far->phase!=2u || far->caller!=0x5d4cu ||
       (far->entry_sp!=0xeeu && far->entry_sp!=0xe7u) ||
       b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
       !bytes(b,0x51b7u,caller,sizeof caller) || !bytes(b,0x51cau,packed,sizeof packed) ||
       !bytes(b,0xc47eu,(const uint8_t[]){0x20,0xb7,0x51},3))
        return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t anchor=(uint8_t)(far->entry_sp-7u),depth,lo,hi,bank;
    switch(c.pc) {
    case 0x51b7: case 0x51b9: case 0x51bb: case 0x51bd: case 0x51be:
    case 0x51bf: case 0x51c0: depth=0; break;
    case 0x51ca: depth=2; break;
    case 0x51cb: case 0x51d0: depth=3; break;
    case 0x51cc: case 0x51cf: depth=4; break;
    case 0x51d1: case 0x51d3: depth=2; break;
    default: return false;
    }
    if(c.sp!=(uint8_t)(anchor-depth) || !word(b,pose_stack(anchor,1),0xc480u) ||
       !word(b,pose_stack(anchor,3),0x457du) || !word(b,pose_stack(anchor,5),0x4627u) ||
       !rd(b,pose_stack(anchor,7),&bank) || bank!=0x6eu ||
       !word(b,pose_stack(anchor,8),0x5d50u) ||
       !word(b,pose_stack(anchor,10),far->entry_sp==0xeeu?0xc5e2u:0xc578u) ||
       (depth>=2u && !word(b,pose_stack((uint8_t)(anchor-2u),1u),0x51bau)))
        return false;
    unsigned n;
    switch(c.pc) {
    case 0x51b7: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x51b9: if(!push(b,&c,0x51)||!push(b,&c,0xba)) return false;
        c.pc=0x51ca; n=8; break;
    case 0x51ca: case 0x51cb: if(!push(b,&c,c.pc==0x51ca?c.a:c.x)) return false;
        ++c.pc; n=3; break;
    case 0x51cc: if(!push(b,&c,0x51)||!push(b,&c,0xce)) return false;
        c.pc=0x5147; n=7; break;
    case 0x51cf: case 0x51d0:
        if(!pop(b,&c,c.pc==0x51cf?&c.x:&c.y)) return false;
        nz(&c,c.pc==0x51cf?c.x:c.y); ++c.pc; n=4; break;
    case 0x51d1:
        if(!rd(b,0x203a,&lo)||!rd(b,0x203b,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x51d3: case 0x51c0:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi) ||
           (lo|((unsigned)hi<<8))!=(c.pc==0x51d3?0x51bau:0xc480u)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    case 0x51bb: c.a&=0x18; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x51bd: case 0x51be: case 0x51bf:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
        ++c.pc; n=2; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool jp_slot_bounds_reader(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0xcf,0x51,0x45,0xb4,0x85,0xb4,
        0x20,0xb2,0x51,0x85,0xb0,0xc9,0x03,0xd0,0x0c,0xa2,0x00,0xa5,0xb4,
        0xd0,0x02,0xa2,0x01,0x86,0xb0,0x80,0x04,0xa5,0xb4,0xf0,0x23,
        0x20,0xda,0x51,0xf0,0x09,0xa9,0x01,0xa6,0xaf,0xa4,0xae,0x20,
        0x70,0x5d,0xa6,0xaf,0xa4,0xae,0xa9,0xff,0x85,0x54,0xa5,0xb0};
    static const uint8_t packed[]={0x48,0xda,0x20,0x42,0x51,0xfa,0x7a,0xb1,0x3a,0x60};
    static const uint8_t a[]={0xa9,0x04,0x44,0x0f,0x29,0x18,0x4a,0x4a,0x4a,0x60};
    static const uint8_t z[]={0xa9,0x04,0x44,0xf2,0x29,0x20,0x0a,0x0a,0x0a,0x2a,0x60};
    static const uint8_t d[]={0xa9,0x04,0x44,0xe7,0x29,0x40,0x0a,0x0a,0x2a,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4au || far->entry_sp!=0xeeu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !bytes(b,0xc477u,code,sizeof code) || !bytes(b,0x51c5u,packed,sizeof packed) ||
        !bytes(b,0x51b2u,a,sizeof a) || !bytes(b,0x51cfu,z,sizeof z) ||
        !bytes(b,0x51dau,d,sizeof d) ||
        !bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
    bool main=c.pc>=0xc477u && c.pc<=0xc4adu;
    if (main) {
        if(c.sp!=0xe9u) return false;
    } else if (c.pc==0x51cf || c.pc==0x51d1 || c.pc==0x51b2 || c.pc==0x51b4 ||
               c.pc==0x51da || c.pc==0x51dc) {
        uint16_t ret=c.pc==0x51cf || c.pc==0x51d1?0xc479:
            c.pc==0x51b2 || c.pc==0x51b4?0xc480:0xc499;
        if(c.sp!=0xe7 || !word(b,0x21e8,ret)) return false;
    } else if(!jp_slot_bounds_frame(b)) return false;
    switch(c.pc) {
    case 0xc477: case 0xc47e: case 0xc497: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xc477?0x51cf:c.pc==0xc47e?0x51b2:0x51da; n=7; break; }
    case 0xc47a: if(!rd(b,0x20b4,&v)) return false; c.a^=v; nz(&c,c.a);
        c.pc+=2; n=4; break;
    case 0xc47c: case 0xc481: case 0xc48f: case 0xc4ab:
        if(!wr(b,c.pc==0xc47c?0x20b4:c.pc==0xc481 || c.pc==0xc48f?0x20b0:0x2054,
            c.pc==0xc48f?c.x:c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc483: cmp(&c,c.a,3); c.pc+=2; n=2; break;
    case 0xc485: case 0xc48b: case 0xc495: case 0xc49a: {
        bool take=c.pc==0xc485 || c.pc==0xc48b?!(c.p&2u):!!(c.p&2u);
        uint16_t dest=c.pc==0xc485?0xc493:c.pc==0xc48b?0xc48f:c.pc==0xc495?0xc4ba:0xc4a5;
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc487: case 0xc48d: c.x=c.pc==0xc487?0:1; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xc489: case 0xc493: case 0xc4ad:
        if(!rd(b,c.pc==0xc4ad?0x20b0:0x20b4,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc491: c.pc=0xc497; n=4; break;
    case 0xc49c: case 0xc4a9: c.a=c.pc==0xc49c?1:0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc4a2:
        if(!push(b,&c,0xc4u) || !push(b,&c,0xa4u)) return false;
        c.pc=0x5d70u; n=7; break;
    case 0xc49e: case 0xc4a0: case 0xc4a5: case 0xc4a7:
        if(!rd(b,(c.pc==0xc49e || c.pc==0xc4a5)?0x20af:0x20ae,&v)) return false;
        if(c.pc==0xc49e || c.pc==0xc4a5) c.x=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0x51cf: case 0x51b2: case 0x51da: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x51d1: case 0x51b4: case 0x51dc: {
        uint16_t ret=c.pc+1u;
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x51c5; n=8; break; }
    case 0x51c5: case 0x51c6:
        if(!push(b,&c,c.pc==0x51c5?c.a:c.x)) return false;
        ++c.pc; n=3; break;
    case 0x51c7: if(!push(b,&c,0x51)||!push(b,&c,0xc9)) return false;
        c.pc=0x5142; n=7; break;
    case 0x51ca: case 0x51cb:
        if(!pop(b,&c,c.pc==0x51ca?&c.x:&c.y)) return false;
        nz(&c,c.pc==0x51ca?c.x:c.y); ++c.pc; n=4; break;
    case 0x51cc:
        if(!rd(b,0x203a,&lo)||!rd(b,0x203b,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x51ce:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        { uint16_t ret=(uint16_t)(lo|((unsigned)hi<<8));
          if(ret!=0x51d2 && ret!=0x51b5 && ret!=0x51dd) return false;
          c.pc=ret+1u; } n=7; break;
    case 0x51d3: case 0x51b6: case 0x51de:
        c.a&=c.pc==0x51d3?0x20:c.pc==0x51b6?0x18:0x40;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x51d5: case 0x51d6: case 0x51d7: case 0x51e0: case 0x51e1:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x51b8: case 0x51b9: case 0x51ba:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x51d8: case 0x51e2: { unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x51bb: case 0x51d9: case 0x51e3: {
        uint16_t expected=c.pc==0x51bb?0xc480:c.pc==0x51d9?0xc479:0xc499;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=expected) return false;
        c.pc=expected+1u; n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

static bool us_slot_bounds_reader(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x20,0xd4,0x51,0x45,0xb4,0x85,0xb4,
        0x20,0xb7,0x51,0x85,0xb0,0xc9,0x03,0xd0,0x0c,0xa2,0x00,0xa5,0xb4,
        0xd0,0x02,0xa2,0x01,0x86,0xb0,0x80,0x04,0xa5,0xb4,0xf0,0x23,
        0x20,0xdf,0x51,0xf0,0x09,0xa9,0x01,0xa6,0xaf,0xa4,0xae,0x20,
        0x72,0x5d,0xa6,0xaf,0xa4,0xae,0xa9,0xff,0x85,0x54,0xa5,0xb0};
    static const uint8_t packed[]={0x48,0xda,0x20,0x47,0x51,0xfa,0x7a,0xb1,0x3a,0x60};
    static const uint8_t a[]={0xa9,0x04,0x44,0x0f,0x29,0x18,0x4a,0x4a,0x4a,0x60};
    static const uint8_t z[]={0xa9,0x04,0x44,0xf2,0x29,0x20,0x0a,0x0a,0x0a,0x2a,0x60};
    static const uint8_t d[]={0xa9,0x04,0x44,0xe7,0x29,0x40,0x0a,0x0a,0x2a,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || (cpu->p&0x28u) ||
        far->phase!=2u || far->caller!=0x5d4cu || far->entry_sp!=0xeeu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
        !bytes(b,0xc477u,code,sizeof code) || !bytes(b,0x51cau,packed,sizeof packed) ||
        !bytes(b,0x51b7u,a,sizeof a) || !bytes(b,0x51d4u,z,sizeof z) ||
        !bytes(b,0x51dfu,d,sizeof d) ||
        !bytes(b,0x21eau,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5},9))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
    bool main=c.pc>=0xc477u && c.pc<=0xc4adu;
    if (main) {
        if(c.sp!=0xe9u) return false;
    } else if (c.pc==0x51d4 || c.pc==0x51d6 || c.pc==0x51b7 || c.pc==0x51b9 ||
               c.pc==0x51df || c.pc==0x51e1) {
        uint16_t ret=c.pc==0x51d4 || c.pc==0x51d6?0xc479:
            c.pc==0x51b7 || c.pc==0x51b9?0xc480:0xc499;
        if(c.sp!=0xe7 || !word(b,0x21e8,ret)) return false;
    } else if(!us_slot_bounds_frame(b)) return false;
    switch(c.pc) {
    case 0xc477: case 0xc47e: case 0xc497: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0xc477?0x51d4:c.pc==0xc47e?0x51b7:0x51df; n=7; break; }
    case 0xc47a: if(!rd(b,0x20b4,&v)) return false; c.a^=v; nz(&c,c.a);
        c.pc+=2; n=4; break;
    case 0xc47c: case 0xc481: case 0xc48f: case 0xc4ab:
        if(!wr(b,c.pc==0xc47c?0x20b4:c.pc==0xc481 || c.pc==0xc48f?0x20b0:0x2054,
            c.pc==0xc48f?c.x:c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc483: cmp(&c,c.a,3); c.pc+=2; n=2; break;
    case 0xc485: case 0xc48b: case 0xc495: case 0xc49a: {
        bool take=c.pc==0xc485 || c.pc==0xc48b?!(c.p&2u):!!(c.p&2u);
        uint16_t dest=c.pc==0xc485?0xc493:c.pc==0xc48b?0xc48f:c.pc==0xc495?0xc4ba:0xc4a5;
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break; }
    case 0xc487: case 0xc48d: c.x=c.pc==0xc487?0:1; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xc489: case 0xc493: case 0xc4ad:
        if(!rd(b,c.pc==0xc4ad?0x20b0:0x20b4,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc491: c.pc=0xc497; n=4; break;
    case 0xc49c: case 0xc4a9: c.a=c.pc==0xc49c?1:0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc4a2:
        if(!push(b,&c,0xc4u) || !push(b,&c,0xa4u)) return false;
        c.pc=0x5d72u; n=7; break;
    case 0xc49e: case 0xc4a0: case 0xc4a5: case 0xc4a7:
        if(!rd(b,(c.pc==0xc49e || c.pc==0xc4a5)?0x20af:0x20ae,&v)) return false;
        if(c.pc==0xc49e || c.pc==0xc4a5) c.x=v; else c.y=v;
        nz(&c,v); c.pc+=2; n=4; break;
    case 0x51d4: case 0x51b7: case 0x51df: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x51d6: case 0x51b9: case 0x51e1: {
        uint16_t ret=c.pc+1u;
        if(!push(b,&c,(uint8_t)(ret>>8))||!push(b,&c,(uint8_t)ret)) return false;
        c.pc=0x51ca; n=8; break; }
    case 0x51ca: case 0x51cb:
        if(!push(b,&c,c.pc==0x51ca?c.a:c.x)) return false;
        ++c.pc; n=3; break;
    case 0x51cc: if(!push(b,&c,0x51)||!push(b,&c,0xce)) return false;
        c.pc=0x5147; n=7; break;
    case 0x51cf: case 0x51d0:
        if(!pop(b,&c,c.pc==0x51cf?&c.x:&c.y)) return false;
        nz(&c,c.pc==0x51cf?c.x:c.y); ++c.pc; n=4; break;
    case 0x51d1:
        if(!rd(b,0x203a,&lo)||!rd(b,0x203b,&hi)||
           !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x51d3:
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        { uint16_t ret=(uint16_t)(lo|((unsigned)hi<<8));
          if(ret!=0x51d7 && ret!=0x51ba && ret!=0x51e2) return false;
          c.pc=ret+1u; } n=7; break;
    case 0x51d8: case 0x51bb: case 0x51e3:
        c.a&=c.pc==0x51d8?0x20:c.pc==0x51bb?0x18:0x40;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x51da: case 0x51db: case 0x51dc: case 0x51e5: case 0x51e6:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x51bd: case 0x51be: case 0x51bf:
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x51dd: case 0x51e7: { unsigned carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break; }
    case 0x51c0: case 0x51de: case 0x51e8: {
        uint16_t expected=c.pc==0x51c0?0xc480:c.pc==0x51de?0xc479:0xc499;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)||(lo|((unsigned)hi<<8))!=expected) return false;
        c.pc=expected+1u; n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $5039 retains the $503A and $5042 return words while the inline
 * $4FC7 call tests X and Y. This frame differs from the $50F6 predicate. */
static bool us_square_predicate_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t leaf[]={0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,0x60,
        0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60};
    static const uint8_t call[]={0x20,0x40,0x45,0x03,0x44,0xea,
        0xb0,0x10,0x44,0xef,0xb0,0x0c};
    bool x=cpu->pc==0x4fb7u || cpu->pc==0x4fb9u || cpu->pc==0x4fbbu ||
        cpu->pc==0x4fbdu || cpu->pc==0x4fbeu || cpu->pc==0x4fbfu;
    bool y=cpu->pc==0x4fc0u || cpu->pc==0x4fc2u ||
        cpu->pc==0x4fc4u || cpu->pc==0x4fc6u;
    bool sub=x || y;
    uint8_t anchor=(uint8_t)(cpu->sp+(sub?10u:8u)),bank;
    if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6du || anchor!=(far->entry_sp==0xeeu?0xe9u:0xe2u) ||
        !bytes(b,0x5039u,(const uint8_t[]){0x44,0x05,0x86,0x36,0x84,0x37,0x60,
            0x20,0xc7,0x4f},10) ||
        !bytes(b,0x4fb7u,leaf,sizeof leaf) || !bytes(b,0x4fc7u,call,sizeof call) ||
        !word(b,pose_stack((uint8_t)(anchor-4u),1),0x503au) ||
        !word(b,pose_stack((uint8_t)(anchor-6u),1),0x5042u) ||
        !word(b,pose_stack((uint8_t)(anchor-8u),1),0x457du) ||
        (sub && !word(b,pose_stack(cpu->sp,1),y?0x4fd0u:
            (cpu->pc==0x4fbeu || cpu->pc==0x4fbfu)?
                (word(b,pose_stack(cpu->sp,1),0x4fd0u)?0x4fd0u:0x4fccu):0x4fccu)) ||
        !word(b,pose_stack(anchor,1),0x457du) ||
        !word(b,pose_stack(anchor,3),0x4627u) ||
        !rd(b,pose_stack(anchor,5),&bank) || bank!=0x6eu ||
        !word(b,pose_stack(anchor,6),0x5d50u) ||
        !word(b,pose_stack(anchor,8),far->entry_sp==0xeeu?0xc5e2u:0xc578u))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
    switch(c.pc) {
    case 0x4fcb: case 0x4fcf: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=c.pc==0x4fcbu?0x4fb7u:0x4fc0u; n=8; break;
    }
    case 0x4fcd: case 0x4fd1: {
        bool take=(c.p&1u)!=0;
        c.pc=take?0x4fdfu:(uint16_t)(c.pc+2u); n=take?4u:2u; break;
    }
    case 0x4fb7: cmp(&c,c.x,0); c.pc+=2; n=2; break;
    case 0x4fc0: cmp(&c,c.y,0); c.pc+=2; n=2; break;
    case 0x4fb9: case 0x4fc2:
        if(c.p&0x80u) { c.pc=0x4fbeu; n=4; } else { c.pc+=2; n=2; } break;
    case 0x4fbb: case 0x4fc4:
        if(!rd(b,c.pc==0x4fbbu?0x202du:0x202eu,&v)) return false;
        cmp(&c,c.pc==0x4fbbu?c.x:c.y,v); c.pc+=2; n=4; break;
    case 0x4fbe: c.p|=1u; ++c.pc; n=2; break;
    case 0x4fbd: case 0x4fbf: case 0x4fc6: {
        uint16_t expected=c.pc==0x4fc6u?0x4fd0u:0x4fccu;
        if(!pop(b,&c,&lo)||!pop(b,&c,&hi)) return false;
        uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
        if ((c.pc==0x4fbfu && raw!=0x4fccu && raw!=0x4fd0u) ||
            (c.pc!=0x4fbfu && raw!=expected)) return false;
        c.pc=(uint16_t)(raw+1u); n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

#include "theron_v1_native_game_us_square.h"
#include "theron_v1_native_game_us_builder.h"

/* US $6B:$D1CC, reached by the observed $D342 far call. The
 * conditional call and the nonzero $2923 continuation have separate owners. */
static bool us_scene_resume_prefix(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={
        0xad,0x28,0x29,0xf0,0x1a,0xad,0x7b,0x2e,0xc9,0x1c,0xb0,0x0e,
        0xad,0xbb,0x2e,0x29,0x01,0xf0,0x07,0xad,0x3b,0x2e,0xc9,0x18,
        0xb0,0x05,0x20,0xe3,0x45,0x29,0xb3,0xad,0x23,0x29,0xf0,0x3e,
        0xad,0x0d,0x29,0x48,0xee,0x25,0x29,0xad,0x28,0x29,0xd0,0x23,
        0xa9,0x03,0x20,0xed,0x44,0xac,0x0d,0x29,0xb9,0x02,0x78,0xf0,0x04,
        0xa9,0xfe,0x80,0x0a,0xa9,0xfd,0xac,0xf8,0x2d,0xd0,0x03,0xad,0xf7,0x2d,
        0x20,0xe3,0x45};
    static const uint8_t mapper[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    static const uint8_t frame[]={0x27,0x46,0x6d,0x46,0xd3,0x27,0x46,0x69,0x02,0x41};
    bool after_push=cpu && (cpu->pc==0xd1f4u || cpu->pc==0xd1f7u ||
        cpu->pc==0xd1fau || cpu->pc==0xd1fcu || cpu->pc==0xd1feu ||
        cpu->pc==0x44edu || cpu->pc==0x44eeu || cpu->pc==0x44efu ||
        cpu->pc==0x44f0u || cpu->pc==0x44f2u || cpu->pc==0x44f4u ||
        cpu->pc==0x44f5u || cpu->pc==0x44f6u || cpu->pc==0xd201u ||
        cpu->pc==0xd204u || cpu->pc==0xd207u || cpu->pc==0xd209u ||
        cpu->pc==0xd20bu || cpu->pc==0xd20du || cpu->pc==0xd20fu ||
        cpu->pc==0xd212u || cpu->pc==0xd214u);
    bool in_map=cpu && cpu->pc>=0x44edu && cpu->pc<=0x44f6u;
    after_push=after_push || in_map;
    bool mapped=cpu && ((cpu->pc==0x44f4u || cpu->pc==0x44f5u ||
        cpu->pc==0x44f6u) || (cpu->pc>=0xd201u && cpu->pc<=0xd214u));
    uint8_t saved,original;
    unsigned depth=cpu && cpu->pc==0x44edu?2u:
        cpu && cpu->pc==0x44eeu?3u:
        cpu && cpu->pc>=0x44efu && cpu->pc<=0x44f4u?4u:
        cpu && cpu->pc==0x44f5u?3u:cpu && cpu->pc==0x44f6u?2u:0u;
    if (!b || !b->bound || !cpu || !far || !cycles || far->phase!=2u ||
        far->caller!=0xd342u || far->entry_sp!=0xf8u || far->saved_mpr6!=0x6du ||
        cpu->sp!=(uint8_t)(0xf5u-(after_push?1u:0u)-depth) ||
        (cpu->p&0x28u) || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[3]!=(mapped?0x6bu:0x74u) ||
        b->mpr[4]!=0x79u || b->mpr[5]!=0x70u || b->mpr[6]!=0x6bu || b->mpr[7]!=0 ||
        !bytes(b,0x21f6u,frame,sizeof frame) || !bytes(b,0xd1ccu,code,sizeof code) ||
        !bytes(b,0xd22eu,(const uint8_t[]){0x60},1) ||
        (after_push && (!rd(b,0x21f5u,&saved) || !rd(b,0x290du,&original) ||
                        saved!=original)) ||
        (in_map && (!bytes(b,0x44edu,mapper,sizeof mapper) ||
                    !word(b,0x21f3u,0xd200u))) ||
        (depth>=3u && !rd(b,0x21f2u,&saved)) ||
        (depth==4u && !bytes(b,0x21f1u,(const uint8_t[]){0x03},1))) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0xd1cc: case 0xd1d1: case 0xd1d8: case 0xd1df: case 0xd1eb:
        if (!rd(b,c.pc==0xd1cc?0x2928u:c.pc==0xd1d1?0x2e7bu:
                  c.pc==0xd1d8?0x2ebbu:c.pc==0xd1df?0x2e3bu:0x2923u,&c.a))
            return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xd1cf: case 0xd1dd: case 0xd1ee: {
        bool take=(c.p&2u)!=0;
        uint16_t dest=c.pc==0xd1cf?0xd1ebu:c.pc==0xd1dd?0xd1e6u:0xd22eu;
        c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break;
    }
    case 0xd1d4: case 0xd1e2:
        cmp(&c,c.a,c.pc==0xd1d4?0x1cu:0x18u); c.pc+=2; n=2; break;
    case 0xd1d6: case 0xd1e4: {
        bool take=(c.p&1u)!=0;
        c.pc=take?(c.pc==0xd1d6?0xd1e6u:0xd1ebu):(uint16_t)(c.pc+2u);
        n=take?4:2; break;
    }
    case 0xd1db: c.a&=1u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd1f0:
        if (!rd(b,0x290du,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xd1f3:
        if (!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0xd1f4:
        if (!rd(b,0x2925u,&v)) return false;
        ++v; if (!wr(b,0x2925u,v)) return false;
        nz(&c,v); c.pc+=3; n=7; break;
    case 0xd1f7:
        if (!rd(b,0x2928u,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xd1fa:
        if (!(c.p&2u)) { c.pc=0xd21fu; n=4; } /* Separate owner. */
        else { c.pc+=2; n=2; }
        break;
    case 0xd1fc: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd1fe:
        if (c.a!=3u || !push(b,&c,0xd2u) || !push(b,&c,0x00u)) return false;
        c.pc=0x44edu; n=7; break;
    case 0x44ed:
        if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
        ++c.pc; n=3; break;
    case 0x44ee:
        if (!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x44ef: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x44f0:
        if (!rd(b,0x2000u,&v) || v!=0x68u) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 0x44f2:
        if (c.a!=0x6bu || !theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0x44f4:
        if (!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x44f5:
        if (!pop(b,&c,&c.p) || (c.p&0x28u)) return false;
        ++c.pc; n=4; break;
    case 0x44f6:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0 || hi!=0xd2u) return false;
        c.pc=0xd201u; n=7; break;
    case 0xd201:
        if (!rd(b,0x290du,&c.y)) return false;
        nz(&c,c.y); c.pc+=3; n=5; break;
    case 0xd204:
        if (!rd(b,(uint16_t)(0x7802u+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xd207:
        if (c.p&2u) { c.pc=0xd20du; n=4; }
        else { c.pc+=2; n=2; } break;
    case 0xd209: c.a=0xfeu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd20b: c.pc=0xd217u; n=4; break;
    case 0xd20d: c.a=0xfdu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xd20f:
        if (!rd(b,0x2df8u,&c.y)) return false;
        nz(&c,c.y); c.pc+=3; n=5; break;
    case 0xd212:
        if (c.p&2u) { c.pc=0xd214u; n=2; }
        else { c.pc=0xd217u; n=4; } break;
    case 0xd214:
        if (!rd(b,0x2df7u,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xd22e:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x27u || hi!=0x46u) return false;
        c.pc=0x4628u; n=7; break;
    default: return false;
    }
    (void)v;
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_pose_target_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    if (!jp && far && far->phase==2u && far->caller==0xd342u)
        return us_scene_resume_prefix(b,cpu,far,cycles);
    if (!jp && b && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && cpu->pc>=0x59bbu && cpu->pc<=0x5a44u &&
        word(b,pose_stack(cpu->sp,1),0x5164u))
        return theron_v1_native_loaded_entry_step(b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        word(b,pose_stack((uint8_t)(far->entry_sp-7u),1u),0xc480u) &&
        ((cpu->pc>=0x51b7u && cpu->pc<=0x51c0u) ||
         (cpu->pc>=0x51cau && cpu->pc<=0x51d3u)))
        return us_bounds_packed_tail(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        far->entry_sp==0xeeu && cpu->sp<=0xe1u && cpu->sp>=0xddu &&
        word(b,0x21e2u,0x51ceu) && us_slot_bounds_frame(b) &&
        ((cpu->pc>=0x5147u && cpu->pc<=0x517du) ||
         (cpu->pc>=0x5111u && cpu->pc<=0x5117u) ||
         (cpu->pc>=0x44edu && cpu->pc<=0x44f6u)))
        return us_slot_type_builder(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        ((word(b,pose_stack((uint8_t)(far->entry_sp-15u),1),0x51ceu) &&
          cpu->sp<=(uint8_t)(far->entry_sp-15u) && cpu->sp>=(uint8_t)(far->entry_sp-19u)) ||
         (word(b,pose_stack((uint8_t)(far->entry_sp-9u),1),0x518bu) &&
          cpu->sp<=(uint8_t)(far->entry_sp-9u) && cpu->sp>=(uint8_t)(far->entry_sp-13u))) &&
        ((cpu->pc>=0x5147u && cpu->pc<=0x517du) ||
         (cpu->pc>=0x5111u && cpu->pc<=0x5117u) ||
         (cpu->pc>=0x44edu && cpu->pc<=0x44f6u)))
        return us_slot_type_builder(b,cpu,far,cycles);


    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        b->mpr[6]==0x6du && cpu->pc>=0x517eu && cpu->pc<=0x5196u)
        return us_slot_pose_pointer(b,cpu,far,cycles);

    /* The post-copy attribute path calls the same square with $C331
     * above the selected pose frame, rather than the $C2A8 return. */
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        (cpu->pc==0x5039u || cpu->pc==0x503bu || cpu->pc==0x503du || cpu->pc==0x503fu) &&
        word(b,pose_stack(cpu->sp,1),0xc331u)) {
        uint8_t bank;
        if ((cpu->p&0x28u) || cpu->sp!=(far->entry_sp==0xeeu?0xe7u:0xe0u) ||
            b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
            !bytes(b,0xc32fu,(const uint8_t[]){0x20,0x39,0x50},3) ||
            !bytes(b,0x5039u,(const uint8_t[]){0x44,0x05,0x86,0x36,0x84,0x37,0x60},7) ||
            !word(b,pose_stack(cpu->sp,3),0x457du) ||
            !word(b,pose_stack(cpu->sp,5),0x4627u) ||
            !rd(b,pose_stack(cpu->sp,7),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,8),0x5d50u) ||
            !word(b,pose_stack(cpu->sp,10),far->entry_sp==0xeeu?0xc5e2u:0xc578u))
            return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
        if(c.pc==0x5039u) {
            if(!push(b,&c,0x50u) || !push(b,&c,0x3au)) return false;
            c.pc=0x5040u; n=8;
        } else if(c.pc==0x503fu) {
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x31u || hi!=0xc3u) return false;
            c.pc=0xc332u; n=7;
        } else {
            if(!wr(b,c.pc==0x503bu?0x2036u:0x2037u,c.pc==0x503bu?c.x:c.y)) return false;
            c.pc+=2; n=4;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        cpu->sp<=(far->entry_sp==0xeeu?0xe7u:0xe0u) &&
        cpu->sp>=(far->entry_sp==0xeeu?0xe1u:0xdau) &&
        word(b,far->entry_sp==0xeeu?0x21e6u:0x21dfu,0x503au) &&
        (word(b,far->entry_sp==0xeeu?0x21e8u:0x21e1u,0xc2a8u) ||
         (word(b,far->entry_sp==0xeeu?0x21e8u:0x21e1u,0xc331u) &&
          bytes(b,0xc32fu,(const uint8_t[]){0x20,0x39,0x50},3))) &&
        (((cpu->pc>=0x503bu && cpu->pc<=0x503fu) ||
          (cpu->pc>=0x5043u && cpu->pc<=0x506eu)) ||
         (cpu->pc>=0x44edu && cpu->pc<=0x44f6u)))
        return us_slot_square_builder(b,cpu,far,cycles);
    if (!jp && b && far && far->phase==2u && far->caller==0x5d4cu &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        word(b,far->entry_sp==0xeeu?0x21e2u:0x21dbu,0x457du) &&
        cpu && cpu->sp<=(far->entry_sp==0xeeu?0xe1u:0xdau) &&
        cpu->sp>=(far->entry_sp==0xeeu?0xdau:0xd3u) &&
        ((cpu->pc>=0x4fd3u && cpu->pc<=0x502au) ||
        (cpu->pc>=0x50ccu && cpu->pc<=0x50f5u) ||
        (cpu->pc>=0x4facu && cpu->pc<=0x4fb6u) ||
        (cpu->pc>=0x44edu && cpu->pc<=0x44f6u) ||
        (cpu->pc>=0x4515u && cpu->pc<=0x452bu)))
        return us_slot_square_post(b,cpu,far,cycles);

    if (!jp && b && b->bound && cpu && far && cycles && !(cpu->p&0x28u) &&
        far->phase==2u && far->caller==0x5d4cu && far->entry_sp==0xeeu &&
        cpu->pc==0xc4ccu && cpu->sp==0xe9u && b->mpr[1]==0xf8u &&
        b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        bytes(b,0xc4c5u,(const uint8_t[]){0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60},8) &&
        bytes(b,0x21eau,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5},9)) {
        TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); *cpu=c; *cycles=7; return true;
    }
    if (!jp && b && b->bound && cpu && far && cycles && !(cpu->p&0x28u) &&
        far->phase==2u && far->caller==0x5d4cu && far->entry_sp==0xeeu &&
        cpu->pc==0xc4c0u && cpu->sp==0xe9u && b->mpr[1]==0xf8u &&
        b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        bytes(b,0xc4c0u,(const uint8_t[]){0x20,0xe3,0x45,0xc2,0xa0,0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60},13) &&
        bytes(b,0x21eau,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5},9)) {
        TheronV1ColdCpu c=*cpu;
        if(!push(b,&c,0xc4u) || !push(b,&c,0xc2u)) return false;
        c.pc=0x45e3u; *cpu=c; *cycles=7; return true;
    }
    if (jp && b && b->bound && cpu && far && cycles && !(cpu->p&0x28u) &&
        far->phase==2u && far->caller==0x5d4au && far->entry_sp==0xeeu &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du) {
        if (cpu->pc==0xc4ccu && cpu->sp==0xe9u &&
            bytes(b,0xc4c5u,(const uint8_t[]){0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60},8) &&
            word(b,0x21eau,0x4577u) && word(b,0x21ecu,0x4621u) &&
            bytes(b,0x21eeu,(const uint8_t[]){0x6e,0x4e,0x5d,0xe2,0xc5},5)) {
            TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); *cpu=c; *cycles=7; return true;
        }
        if(cpu->pc>=0x4578u && cpu->pc<=0x459eu && cpu->sp==0xebu)
            return theron_v1_native_game_command_reference_restore_step(b,cpu,true,cycles);
    }
    if (jp && b && b->bound && cpu && far && cycles && !(cpu->p&0x28u) &&
        far->phase==2u && far->caller==0x5d4au && far->entry_sp==0xeeu &&
        cpu->pc==0xc4c0u && cpu->sp==0xe9u && b->mpr[1]==0xf8u &&
        b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        bytes(b,0xc4c0u,(const uint8_t[]){0x20,0xdd,0x45,0xc2,0xa0,0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60},13) &&
        bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9)) {
        TheronV1ColdCpu c=*cpu;
        if(!push(b,&c,0xc4u) || !push(b,&c,0xc2u)) return false;
        c.pc=0x45ddu; *cpu=c; *cycles=7; return true;
    }
    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (cpu->pc==0x5d70u || cpu->pc==0x5d75u))
        return jp_slot_bounds_stub(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        b->mpr[6]==0x6du && cpu->pc>=0xc350u && cpu->pc<=0xc379u)
        return us_slot_pose_dispatch(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        b->mpr[6]==0x6du &&
        ((cpu->pc>=0x524cu && cpu->pc<=0x525du) ||
         (cpu->pc>=0x5235u && cpu->pc<=0x523du) ||
         (cpu->pc>=0x51cau && cpu->pc<=0x51d3u)) &&
        (word(b,far->entry_sp==0xeeu?0x21e8u:0x21e1u,0xc34fu) ||
         word(b,far->entry_sp==0xeeu?0x21e8u:0x21e1u,0xc354u)))
        return us_slot_type_reader(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        b->mpr[6]==0x6du &&
        (((cpu->pc>=0xc477u && cpu->pc<=0xc4adu) &&
          (word(b,0x21e8,0xc354) || word(b,0x21e8,0xc479) ||
           word(b,0x21e8,0xc480) || word(b,0x21e8,0xc499) || word(b,0x21e8,0xc4a4))) ||
         ((cpu->pc>=0x51b2u && cpu->pc<=0x51e3u) &&
          (word(b,0x21e8,0xc479) || word(b,0x21e8,0xc480) || word(b,0x21e8,0xc499)))))
        return jp_slot_bounds_reader(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        b->mpr[6]==0x6du &&
        ((cpu->pc>=0xc3acu && cpu->pc<=0xc3d3u) || cpu->pc==0xc421u) &&
        word(b,0x21e8u,0xc354u))
        return native_slot_pose_bounds(b,cpu,far,false,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        b->mpr[6]==0x6du &&
        ((cpu->pc>=0xc3acu && cpu->pc<=0xc3d3u) || cpu->pc==0xc421u) &&
        word(b,0x21e8u,0xc354u))
        return native_slot_pose_bounds(b,cpu,far,true,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (cpu->pc>=0xc350u && cpu->pc<=0xc37bu))
        return jp_slot_pose_dispatch(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        far->entry_sp==0xeeu && b->mpr[6]==0x6du &&
        (((cpu->pc>=0xc477u && cpu->pc<=0xc4adu) &&
          (word(b,0x21e8u,0xc354u) || word(b,0x21e8u,0xc479u) ||
           word(b,0x21e8u,0xc480u) || word(b,0x21e8u,0xc499u) || word(b,0x21e8u,0xc4a4u))) ||
         ((cpu->pc>=0x51b7u && cpu->pc<=0x51e8u) &&
          (word(b,0x21e8u,0xc479u) || word(b,0x21e8u,0xc480u) ||
           word(b,0x21e8u,0xc499u) || us_slot_bounds_frame(b)))))
        return us_slot_bounds_reader(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (cpu->pc==0x5247u || (cpu->pc>=0x5249u && cpu->pc<=0x5258u) ||
         (cpu->pc>=0x5230u && cpu->pc<=0x5238u) ||
         (cpu->pc>=0x51c5u && cpu->pc<=0x51ceu)) &&
        (word(b,0x21e8u,0xc34fu) || word(b,0x21e8u,0xc354u)))
        return jp_slot_type_reader(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        b->mpr[6]==0x6du &&
        ((cpu->pc>=0xc341u && cpu->pc<=0xc34du) ||
         (cpu->pc>=0xc4b4u && cpu->pc<=0xc4bdu) ||
         ((cpu->pc>=0x510cu && cpu->pc<=0x5112u) &&
          word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc343u))))
        return jp_slot_pose_type(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        b->mpr[6]==0x6du &&
        ((cpu->pc>=0xc341u && cpu->pc<=0xc34du) ||
         (cpu->pc>=0xc4b4u && cpu->pc<=0xc4bdu) ||
         (cpu->pc>=0x5111u && cpu->pc<=0x5117u &&
          word(b,pose_stack(cpu->sp,1),0xc343u))))
        return us_slot_pose_type(b,cpu,far,cycles);

    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        b->mpr[6]==0x6du && cpu->pc>=0xc31au && cpu->pc<=0xc33eu)
        return us_slot_pose_postcopy(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        b->mpr[6]==0x6du && cpu->pc>=0xc31au && cpu->pc<=0xc33eu)
        return jp_slot_pose_postcopy(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        far->entry_sp==0xeeu && b->mpr[6]==0x6du &&
        word(b,0x21e2u,0x51c9u) && jp_slot_bounds_frame(b) &&
        ((cpu->pc>=0x5160u && cpu->pc<=0x5178u) ||
         ((cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) &&
          word(b,pose_stack(0xdfu,1),0x5177u))))
        return jp_slot_pose_builder_tail(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        far->entry_sp==0xeeu && b->mpr[6]==0x6du &&
        word(b,0x21e0u,0x51c9u) && jp_slot_type_frame(b) &&
        ((cpu->pc>=0x5160u && cpu->pc<=0x5178u) ||
         ((cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) &&
          word(b,pose_stack(0xddu,1),0x5177u))))
        return jp_slot_pose_builder_tail(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) && b->mpr[6]==0x6du &&
        word(b,pose_stack((uint8_t)(far->entry_sp-9u),1),0x5186u) &&
        ((cpu->pc>=0x5160u && cpu->pc<=0x5178u) ||
         ((cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) &&
          word(b,pose_stack((uint8_t)(far->entry_sp-11u),1),0x5177u))))
        return jp_slot_pose_builder_tail(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        b->mpr[6]==0x6du && cpu->pc>=0x5179u && cpu->pc<=0x5191u &&
        (word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc2ecu) ||
         word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc310u) ||
         word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc4bcu)))
        return jp_slot_pose_pointer(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        b->mpr[6]==0x6du && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        ((cpu->pc>=0xc2a9u && cpu->pc<=0xc311u) ||
         ((cpu->pc>=0x5104u && cpu->pc<=0x5112u) &&
          (word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc2bdu) ||
           word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc2ffu) ||
           word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc306u)))))
        return jp_slot_pose_return(b,cpu,far,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) && cpu->pc>=0x4ff4u && cpu->pc<=0x5025u &&
        word(b,(uint16_t)(0x21ddu+(far->entry_sp==0xeeu?7u:0u)),0x503du) && word(b,(uint16_t)(0x21dfu+(far->entry_sp==0xeeu?7u:0u)),0x5035u) &&
        jp_slot_builder_root(b,(far->entry_sp==0xeeu?7u:0u)))
        return jp_slot_square_scan(b,cpu,cycles);
    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) && word(b,(uint16_t)(0x21ddu+(far->entry_sp==0xeeu?7u:0u)),0x503du) &&
        word(b,(uint16_t)(0x21dfu+(far->entry_sp==0xeeu?7u:0u)),0x5035u) && jp_slot_builder_root(b,(far->entry_sp==0xeeu?7u:0u))) {
        if ((word(b,(uint16_t)(0x21d9u+(far->entry_sp==0xeeu?7u:0u)),0x4fd2u) || word(b,(uint16_t)(0x21d9u+(far->entry_sp==0xeeu?7u:0u)),0x4ff3u)) &&
            ((cpu->pc>=0x50c7u && cpu->pc<=0x50f0u) ||
             (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) ||
             (cpu->pc>=0x4fa7u && cpu->pc<=0x4fb1u)))
            return jp_slot_nested_predicate_step(b,cpu,cycles);
        if ((cpu->pc>=0x4fd0u && cpu->pc<=0x4ff1u) ||
            ((cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) && word(b,(uint16_t)(0x21d9u+(far->entry_sp==0xeeu?7u:0u)),0x4fe3u)))
            return jp_slot_square_prepare(b,cpu,cycles);
    }
    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) && ((cpu->pc>=0x4fb2u && cpu->pc<=0x4fc1u) ||
        (cpu->pc>=0x4fc6u && cpu->pc<=0x4fcfu)) &&
        word(b,(uint16_t)(0x21ddu+(far->entry_sp==0xeeu?7u:0u)),0x503du) && word(b,(uint16_t)(0x21dfu+(far->entry_sp==0xeeu?7u:0u)),0x5035u) && jp_slot_builder_root(b,(far->entry_sp==0xeeu?7u:0u)))
        return jp_slot_query_predicates(b,cpu,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) && cpu->pc==0x4fc2u)
        return jp_slot_builder_query_enter(b,cpu,cycles);

    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        ((cpu->pc>=0x5034u && cpu->pc<=0x5069u) ||
         ((cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) &&
          word(b,(uint16_t)(0x21ddu+(far->entry_sp==0xeeu?7u:0u)),0x5060u))))
        return jp_slot_builder_enter(b,cpu,cycles);

    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        cpu->pc>=0xc28du && cpu->pc<=0xc2a6u) {
        static const uint8_t code[]={0x29,0xe0,0x85,0xb1,0xc9,0x00,0xd0,0x05,
            0x20,0x04,0x51,0x85,0x54,0x64,0xb9,0x64,0xb8,0x64,0xb7,0x64,0xb6,
            0xa6,0xaf,0xa4,0xae,0x20,0x34,0x50};
        uint8_t bank;
        unsigned shift=far->entry_sp==0xeeu?7u:0u;
        if ((cpu->p&0x28u) || cpu->sp!=(uint8_t)(0xe2u+shift) || b->mpr[1]!=0xf8u ||
            b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
            !word(b,(uint16_t)(0x21e3u+shift),0x4577u) || !word(b,(uint16_t)(0x21e5u+shift),0x4621u) ||
            !rd(b,(uint16_t)(0x21e7u+shift),&bank) || bank!=0x6eu ||
            !word(b,(uint16_t)(0x21e8u+shift),0x5d4eu) || !word(b,(uint16_t)(0x21eau+shift),(shift?0xc5e2u:0xc578u)) ||
            !bytes(b,0xc28du,code,sizeof code)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        switch(c.pc) {
        case 0xc28d: c.a&=0xe0u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc28f: if (!wr(b,0x20b1u,c.a)) return false; c.pc+=2; n=4; break;
        case 0xc291: cmp(&c,c.a,0); c.pc+=2; n=2; break;
        case 0xc293:
            c.pc=(c.p&2u)?0xc295u:0xc29au; n=(c.p&2u)?2:4; break;
        case 0xc295:
            if (!push(b,&c,0xc2u) || !push(b,&c,0x97u)) return false;
            c.pc=0x5104u; n=7; break;
        case 0xc298: if (!wr(b,0x2054u,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xc29a: case 0xc29c: case 0xc29e: case 0xc2a0:
            if (!wr(b,c.pc==0xc29au?0x20b9u:c.pc==0xc29cu?0x20b8u:c.pc==0xc29eu?0x20b7u:0x20b6u,0))
                return false;
            c.pc+=2; n=4; break;
        case 0xc2a2: case 0xc2a4:
            if (!rd(b,c.pc==0xc2a2u?0x20afu:0x20aeu,c.pc==0xc2a2u?&c.x:&c.y))
                return false;
            nz(&c,c.pc==0xc2a2u?c.x:c.y); c.pc+=2; n=4; break;
        case 0xc2a6:
            if (!push(b,&c,0xc2u) || !push(b,&c,0xa8u)) return false;
            c.pc=0x5034u; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (jp && b && cpu && far && far->phase==2u && far->caller==0x5d4au &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        (cpu->pc==0x50fbu || (cpu->pc>=0x50fdu && cpu->pc<=0x5100u) ||
         (word(b,(uint16_t)(0x21dfu+(far->entry_sp==0xeeu?7u:0u)),0x50fcu) && cpu->sp>=(far->entry_sp==0xeeu?0xdfu:0xd8u) &&
          cpu->sp<=(far->entry_sp==0xeeu?0xe5u:0xdeu) &&
          ((cpu->pc>=0x50c7u && cpu->pc<=0x50f0u) ||
           (cpu->pc>=0x44e7u && cpu->pc<=0x44f0u) ||
           (cpu->pc>=0x4fa7u && cpu->pc<=0x4fb1u))))) {
        if (!word(b,(uint16_t)(0x21e1u+(far->entry_sp==0xeeu?7u:0u)),0xc28cu) || !word(b,(uint16_t)(0x21e3u+(far->entry_sp==0xeeu?7u:0u)),0x4577u) ||
            !word(b,(uint16_t)(0x21e5u+(far->entry_sp==0xeeu?7u:0u)),0x4621u) || !word(b,(uint16_t)(0x21e8u+(far->entry_sp==0xeeu?7u:0u)),0x5d4eu) ||
            !word(b,(uint16_t)(0x21eau+(far->entry_sp==0xeeu?7u:0u)),(far->entry_sp==0xeeu?0xc5e2u:0xc578u))) return false;
        return jp_slot_predicate_step(b,cpu,cycles);
    }

    /* The selected collision scan retains the inline helper's return
     * frame. Its loop and alternate bit branches use the live mapped data. */
    if (cpu && far && cycles && far->phase==2u && (far->caller==0xc51au || far->caller==0xc554u) &&
        cpu->pc>=0xd17eu && cpu->pc<=0xd1b7u) {
        const uint8_t code[]={
          0xe8,0xa5,0xbb,0xdd,jp?0x92:0x93,0x2d,0xd0,0xf5,0xa5,0xba,
          0xdd,jp?0xaa:0xab,0x2d,0xd0,0xee,0xa5,0x29,0xdd,jp?0xc2:0xc3,0x2d,
          0xd0,0xe7,0x8f,0xb8,0x19,0x87,0xb8,0xb9,jp?0xda:0xdb,0x2d,
          0x7f,0xb9,0x06,0xc5,0xb6,0x90,0x0d,0x80,0x09,0x18,
          0x65,0xb6,0xc9,0x50,0xb0,0x02,0xa9,0x50,0x85,0xb6,
          0xa5,0xb6,0x99,jp?0xda:0xdb,0x2d,0x80,0xc4,0x60,
        };
        if ((cpu->p&0x28u) || cpu->sp!=(postwait_outer_frame(b,jp)?0xeau:0xe3u) || !postwait_helper_frame(b,jp) ||
            !word(b,pose_stack(cpu->sp,1),(jp?0x4577u:0x457du)) ||
            !bytes(b,0xd17eu,code,sizeof code)) return false;
        TheronV1ColdCpu c=*cpu;
        uint8_t v,lo,hi; unsigned n;
        switch(c.pc) {
        case 0xd17e: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xd17f: case 0xd186: case 0xd18d:
            if (!rd(b,c.pc==0xd17fu?0x20bbu:c.pc==0xd186u?0x20bau:0x2029u,&c.a))
                return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd181: case 0xd188: case 0xd18f:
            if (!rd(b,(uint16_t)((c.pc==0xd181u?(jp?0x2d92u:0x2d93u):
                c.pc==0xd188u?(jp?0x2daau:0x2dabu):(jp?0x2dc2u:0x2dc3u))+c.x),&v)) return false;
            cmp(&c,c.a,v); c.pc+=3; n=5; break;
        case 0xd184: case 0xd18b: case 0xd192:
            if (!(c.p&2u)) { c.pc=0xd17bu; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xd194:
            if (!rd(b,0x20b8,&v)) return false;
            if (v&1u) {c.pc=0xd1b0u; n=8;}
            else {c.pc+=3; n=6;} break;
        case 0xd197: if (!rd(b,0x20b8,&v) || !wr(b,0x20b8,v|1u)) return false;
            c.pc+=2; n=7; break;
        case 0xd199: if (!rd(b,(uint16_t)((jp?0x2ddau:0x2ddbu)+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd19c:
            if (!rd(b,0x20b9,&v)) return false;
            if (!(v&0x80u)) {c.pc=0xd1a5u; n=8;}
            else {c.pc+=3; n=6;} break;
        case 0xd19f: if (!rd(b,0x20b6,&v)) return false;
            cmp(&c,c.a,v); c.pc+=2; n=4; break;
        case 0xd1a1: if (!(c.p&1u)) {c.pc=0xd1b0u; n=4;}
            else {c.pc+=2; n=2;} break;
        case 0xd1a3: c.pc=0xd1aeu; n=4; break;
        case 0xd1a5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xd1a6: if (!rd(b,0x20b6,&v)) return false;
            adc(&c,v); c.pc+=2; n=4; break;
        case 0xd1a8: cmp(&c,c.a,0x50); c.pc+=2; n=2; break;
        case 0xd1aa: if (c.p&1u) {c.pc=0xd1aeu; n=4;}
            else {c.pc+=2; n=2;} break;
        case 0xd1ac: c.a=0x50; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd1ae: if (!wr(b,0x20b6,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xd1b0: if (!rd(b,0x20b6,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd1b2: if (!wr(b,(uint16_t)((jp?0x2ddau:0x2ddbu)+c.y),c.a)) return false;
            c.pc+=3; n=5; break;
        case 0xd1b5: c.pc=0xd17bu; n=4; break;
        case 0xd1b7:
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=(jp?0x77u:0x7du) || hi!=0x45u)
                return false;
            c.pc=jp?0x4578u:0x457eu; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (cpu && far && cycles && far->phase==2u && (far->caller==0xc51au || far->caller==0xc554u) &&
        cpu->pc>=0xd165u && cpu->pc<=0xd17cu) {
        const uint8_t code[]={0xad,jp?0x8e:0x8f,0x2d,0xf0,0x4d,0xa8,0xa5,0xb7,
          0x29,0x80,0x85,0xb9,0xa5,0xb7,0x29,0x7f,0x85,0xb7,0x64,0xb8,
          0xa2,0xff,0x88,0x30,0x39};
        if ((cpu->p&0x28u) || cpu->sp!=(postwait_outer_frame(b,jp)?0xeau:0xe3u) || !postwait_helper_frame(b,jp) ||
            !word(b,pose_stack(cpu->sp,1),(jp?0x4577u:0x457du)) ||
            !bytes(b,0xd165u,code,sizeof code)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0xd165: if (!rd(b,(jp?0x2d8e:0x2d8f),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd168: case 0xd17c: {
            bool take=c.pc==0xd168u ? !!(c.p&2u) : !!(c.p&0x80u);
            c.pc=take?0xd1b7u:(uint16_t)(c.pc+2u); n=take?4:2; break;
        }
        case 0xd16a: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xd16b: case 0xd171:
            if (!rd(b,0x20b7,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd16d: case 0xd173:
            c.a&=c.pc==0xd16du?0x80u:0x7fu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd16f: case 0xd175:
            if (!wr(b,c.pc==0xd16fu?0x20b9u:0x20b7u,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xd177: if (!wr(b,0x20b8,0)) return false;
            c.pc+=2; n=4; break;
        case 0xd179: c.x=0xff; nz(&c,c.x); c.pc+=2; n=2; break;
        case 0xd17b: --c.y; nz(&c,c.y); ++c.pc; n=2; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (cpu && far && cycles && far->phase==2u && (far->caller==0xc51au || far->caller==0xc554u) &&
        (cpu->pc==0xd15au || cpu->pc==0xd15cu)) {
        if ((cpu->p&0x28u) || cpu->sp!=(postwait_outer_frame(b,jp)?0xeau:0xe3u) || !postwait_helper_frame(b,jp) ||
            !word(b,pose_stack(cpu->sp,1),(jp?0x4577u:0x457du)) ||
            !bytes(b,0xd15au,(const uint8_t[]){0x86,0xbb,0x84,0xba,
                0x73,0x8a,0x20,0xb6,0x20,0x02,0x00},11)) return false;
        if (cpu->pc==0xd15au) {
            if (!wr(b,0x20bb,cpu->x)) return false;
        } else if (!wr(b,0x20ba,cpu->y)) return false;
        cpu->pc+=2; *cycles=4; return true;
    }
    if (b && b->bound && cpu && far && cycles && far->phase==2u &&
        (far->caller==0xc51au || far->caller==0xc554u) && cpu->pc==0xd156u) {
        uint8_t bank;
        if ((cpu->p&0x28u) || cpu->sp!=(postwait_outer_frame(b,jp)?0xecu:0xe5u) || b->mpr[1]!=0xf8u ||
            b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !word(b,pose_stack(cpu->sp,1),(jp?0x4621u:0x4627u)) ||
            !rd(b,pose_stack(cpu->sp,3),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,4),far->caller==0xc554u?0xc558u:0xc51eu) ||
            !bytes(b,0xd156u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x06,0x86,0xbb},6))
            return false;
        TheronV1ColdCpu c=*cpu;
        if (!push(b,&c,0xd1u) || !push(b,&c,0x58u)) return false;
        c.pc=jp?0x453au:0x4540u; *cpu=c; *cycles=7; return true;
    }
    /* The selected slot's product is shared with the loaded-entry owner. */
    if (cpu && cpu->pc>=0x59b9u && cpu->pc<=0x5a44u)
        return theron_v1_native_loaded_entry_step(b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    /* The direct packed-field reader enters the builder with $51C9
     * above its saved X/A and the original decoder frame. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au) {
        unsigned o=(uint16_t)(cpu->pc-0x5142u);
        unsigned l=(uint16_t)(cpu->pc-0x510cu);
        unsigned m=(uint16_t)(cpu->pc-0x44e7u);
        bool build=o==0u || o==3u || o==4u || o==6u || o==9u ||
            o==10u || o==13u || o==15u || o==17u || o==19u ||
            o==21u || o==23u || o==25u || o==27u;
        bool leaf=l==0u || l==2u || l==4u || l==5u || l==6u;
        bool map=m==0u || m==1u || m==2u || m==3u || m==5u ||
            m==7u || m==8u || m==9u;
        unsigned depth=build?(o>=10u?1u:0u):leaf?2u:
            (m==0u || m==9u)?2u:(m==1u || m==8u)?3u:4u;
        uint8_t anchor=(uint8_t)(cpu->sp+depth);
        bool pose_reader=(far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
            anchor==(uint8_t)(far->entry_sp-9u) &&
            word(b,pose_stack(anchor,1),0x5186u);
        bool type_reader=far->entry_sp==0xeeu && anchor==0xdfu &&
            word(b,0x21e0u,0x51c9u) && word(b,0x21e4u,0x5233u) &&
            jp_slot_type_frame(b) &&
            bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9);
        bool bounds_reader=far->entry_sp==0xeeu && anchor==0xe1u &&
            word(b,0x21e2u,0x51c9u) && jp_slot_bounds_frame(b);
        if ((build || leaf || map) && (anchor==0xddu || pose_reader || type_reader || bounds_reader)) {
            uint8_t d=anchor,lo,hi,bank;
            if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u ||
                b->mpr[2]!=0x68u || b->mpr[6]!=0x6du) return false;
            if (pose_reader) {
                if (!word(b,pose_stack(d,1),0x5186u) ||
                    (!word(b,pose_stack(d,3),0xc2ecu) &&
                     !word(b,pose_stack(d,3),0xc310u) && !word(b,pose_stack(d,3),0xc4bcu)) ||
                    !word(b,pose_stack(d,5),0x4577u) ||
                    !word(b,pose_stack(d,7),0x4621u) ||
                    !rd(b,pose_stack(d,9),&bank) || bank!=0x6eu ||
                    !word(b,pose_stack(d,10),0x5d4eu) ||
                    !word(b,pose_stack(d,12),far->entry_sp==0xeeu?0xc5e2u:0xc578u))
                    return false;
            } else if (type_reader || bounds_reader) {
                if (!word(b,pose_stack(d,1),0x51c9u)) return false;
            } else {
                if (!word(b,pose_stack(d,1),0x51c9u) ||
                    !rd(b,pose_stack(d,5),&lo) || !rd(b,pose_stack(d,6),&hi))
                    return false;
                uint16_t field=(uint16_t)(lo|((unsigned)hi<<8));
                if ((field!=0x525du && field!=0x5266u && field!=0x526eu) ||
                    !rd(b,pose_stack(d,7),&lo) || !rd(b,pose_stack(d,8),&hi))
                    return false;
                uint16_t caller=(uint16_t)(lo|((unsigned)hi<<8));
                if ((field==0x525du && caller!=0x5400u) ||
                    (field==0x526eu && caller!=0x542cu) ||
                    (field==0x5266u && caller!=0x540bu && caller!=0x5416u && caller!=0x5421u) ||
                    !word(b,pose_stack(d,9),0x5bd4u) ||
                    !word(b,pose_stack(d,11),0xc26eu) ||
                    !word(b,pose_stack(d,13),0x4577u) ||
                    !word(b,pose_stack(d,15),0x4621u) ||
                    !rd(b,pose_stack(d,17),&bank) || bank!=0x6eu ||
                    !word(b,pose_stack(d,18),0x5d4eu) ||
                    !word(b,pose_stack(d,20),0xc5e2u)) return false;
            }
            if (((leaf || map) && !word(b,pose_stack(d,255),leaf?0x5144u:0x514au)) ||
                !bytes(b,0x5142u,(const uint8_t[]){0x20,0x0c,0x51,0xaa,0xa9,0x0c,
                    0x20,0xe7,0x44,0xda,0xbd,0xe3,0x69,0x85,0x16,0x64,0x17,
                    0xa5,0x36,0x85,0x14,0xa5,0x37,0x29,0x03,0x85,0x15,0x20,0xb9,0x59},30) ||
                !bytes(b,0x510cu,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7) ||
                !bytes(b,0x44e7u,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60},10))
                return false;
            TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
            if (build) switch(o) {
            case 0: case 6: case 27: {
                uint16_t raw=c.pc+2u;
                if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
                c.pc=o==0u?0x510cu:o==6u?0x44e7u:0x59b9u; n=7; break;
            }
            case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
            case 4: c.a=0x0cu; nz(&c,c.a); c.pc+=2; n=2; break;
            case 9: if (!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
            case 10: if (!rd(b,(uint16_t)(0x69e3u+c.x),&c.a)) return false;
                nz(&c,c.a); c.pc+=3; n=5; break;
            case 13: case 15: case 19: case 25:
                if (!wr(b,(uint16_t)(0x2000u+(o==13u?0x16u:o==15u?0x17u:o==19u?0x14u:0x15u)),
                    o==15u?0u:c.a)) return false;
                c.pc+=2; n=4; break;
            case 17: case 21:
                if (!rd(b,o==17u?0x2036u:0x2037u,&c.a)) return false;
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 23: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
            default: return false;
            } else if (leaf) switch(l) {
            case 0: if (!rd(b,0x2037u,&c.a)) return false;
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 2: c.a&=0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
            case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
                nz(&c,c.a); ++c.pc; n=2; break;
            case 6:
                if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                    (uint16_t)(lo|((unsigned)hi<<8))!=0x5144u) return false;
                c.pc=0x5145u; n=7; break;
            default: return false;
            } else switch(m) {
            case 0: if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
                ++c.pc; n=3; break;
            case 1: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
            case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 3: if (!rd(b,0x2000u,&v)) return false;
                adc(&c,v); c.pc+=2; n=4; break;
            case 5: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
                c.pc+=2; n=5; break;
            case 7: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
            case 8: if (!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
            case 9:
                if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                    (uint16_t)(lo|((unsigned)hi<<8))!=0x514au) return false;
                c.pc=0x514bu; n=7; break;
            default: return false;
            }
            *cpu=c; *cycles=n; return true;
        }
    }
    if (b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==(jp?0x5d4au:0x5d4cu) && cpu->pc==0xc23eu &&
        ((far->entry_sp==0xeeu && cpu->sp==0xebu) ||
         (far->entry_sp==0xe7u && cpu->sp==0xe4u)) &&
        !(cpu->p&0x28u) && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6du && bytes(b,0xc23eu,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x14},4) &&
        word(b,pose_stack(cpu->sp,1),(jp?0x4621u:0x4627u)) &&
        word(b,pose_stack(cpu->sp,4),(jp?0x5d4eu:0x5d50u)) &&
        word(b,pose_stack(cpu->sp,6),far->entry_sp==0xe7u?0xc578u:0xc5e2u)) {
        uint8_t bank;
        TheronV1ColdCpu c=*cpu;
        if (!rd(b,pose_stack(c.sp,3),&bank) || bank!=0x6eu ||
            !push(b,&c,0xc2u) || !push(b,&c,0x40u)) return false;
        c.pc=jp?0x453au:0x4540u; *cpu=c; *cycles=7; return true;
    }
    /* The second slot's bank-$6D body shares its logical address with
     * unrelated bank-$6E code. Its inline selector leaves a fixed $4577
     * frame above the far return. */
    if (b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==(jp?0x5d4au:0x5d4cu) && cpu->pc>=0xc242u && cpu->pc<=0xc265u) {
        static const uint8_t code[]={0x86,0xaf,0x84,0xae,0x73,0x36,0x20,0xa8,
            0x20,0x02,0x00,0xa5,0x8c,0x85,0xac,0xa5,0xa0,0x85,0xad,
            0xa9,0xff,0x85,0xbb,0x85,0xba,0xa5,0x36,0xc9,0xff,0xd0,
            0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0a};
        uint8_t bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || (cpu->sp!=0xe9u && cpu->sp!=0xe2u) ||
            !word(b,pose_stack(cpu->sp,1),(jp?0x4577u:0x457du)) ||
            !word(b,pose_stack(cpu->sp,3),(jp?0x4621u:0x4627u)) ||
            !rd(b,pose_stack(cpu->sp,5),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,6),(jp?0x5d4eu:0x5d50u)) ||
            !word(b,pose_stack(cpu->sp,8),far->entry_sp==0xe7u?0xc578u:0xc5e2u) ||
            !bytes(b,0xc242u,code,sizeof code)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0xc242: if (!wr(b,0x20afu,c.x)) return false; c.pc+=2; n=4; break;
        case 0xc244: if (!wr(b,0x20aeu,c.y)) return false; c.pc+=2; n=4; break;
        /* $C246 is a clocked TII owned by the timed bridge. */
        case 0xc24d: case 0xc251: case 0xc25b: case 0xc261: {
            uint16_t src=c.pc==0xc24du?0x208cu:c.pc==0xc251u?0x20a0u:c.pc==0xc261u?0x2037u:0x2036u;
            if (!rd(b,src,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        }
        case 0xc24f: case 0xc253: case 0xc257: case 0xc259: {
            uint16_t dst=c.pc==0xc24fu?0x20acu:c.pc==0xc253u?0x20adu:
                c.pc==0xc257u?0x20bbu:0x20bau;
            if (!wr(b,dst,c.a)) return false;
            c.pc+=2; n=4; break;
        }
        case 0xc255: c.a=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc25d: case 0xc263: cmp(&c,c.a,0xffu); c.pc+=2; n=2; break;
        case 0xc25f: case 0xc265: {
            bool take=c.pc==0xc25fu?!(c.p&2u):!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xc25fu?4u:10u):0u));
            n=take?4u:2u; break;
        }
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        cpu->pc>=0xc282u && cpu->pc<=0xc288u) {
        static const uint8_t code[]={0xa9,0xff,0x85,0x54,0xa6,0xaf,0xa4,0xae,0x20,0xf1,0x50};
        uint8_t bank;
        unsigned shift=far->entry_sp==0xeeu?7u:0u;
        if ((cpu->p&0x28u) || cpu->sp!=(uint8_t)(0xe2u+shift) || b->mpr[1]!=0xf8u ||
            b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
            !word(b,pose_stack(cpu->sp,1),0x4577u) ||
            !word(b,pose_stack(cpu->sp,3),0x4621u) ||
            !rd(b,pose_stack(cpu->sp,5),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,6),0x5d4eu) ||
            !word(b,pose_stack(cpu->sp,8),shift?0xc5e2u:0xc578u) ||
            !bytes(b,0xc282u,code,sizeof code)) return false;
        TheronV1ColdCpu c=*cpu;
        switch(c.pc) {
        case 0xc282: c.a=0xffu; nz(&c,c.a); c.pc+=2; *cycles=2; break;
        case 0xc284: if (!wr(b,0x2054u,c.a)) return false; c.pc+=2; *cycles=4; break;
        case 0xc286: case 0xc288:
            if (!rd(b,c.pc==0xc286u?0x20afu:0x20aeu,c.pc==0xc286u?&c.x:&c.y))
                return false;
            nz(&c,c.pc==0xc286u?c.x:c.y); c.pc+=2; *cycles=4; break;
        default: return false;
        }
        *cpu=c; return true;
    }
    /* The selected slot's facing call retains the $C297 return. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        (cpu->pc==0x5104u || cpu->pc==0x5106u || cpu->pc==0x5107u ||
         cpu->pc==0x5108u || cpu->pc==0x5109u || cpu->pc==0x510bu)) {
        unsigned shift=far->entry_sp==0xeeu?7u:0u;
        uint8_t bank;
        if ((cpu->p&0x28u) || cpu->sp!=(uint8_t)(0xe0u+shift) ||
            b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
            !word(b,(uint16_t)(0x21e1u+shift),0xc297u) ||
            !word(b,(uint16_t)(0x21e3u+shift),0x4577u) ||
            !word(b,(uint16_t)(0x21e5u+shift),0x4621u) ||
            !rd(b,(uint16_t)(0x21e7u+shift),&bank) || bank!=0x6eu ||
            !word(b,(uint16_t)(0x21e8u+shift),0x5d4eu) ||
            !word(b,(uint16_t)(0x21eau+shift),shift?0xc5e2u:0xc578u) ||
            !bytes(b,0xc295u,(const uint8_t[]){0x20,0x04,0x51,0x85,0x54},5) ||
            !bytes(b,0x5104u,(const uint8_t[]){0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60},8))
            return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        switch(c.pc) {
        case 0x5104: if (!rd(b,0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x5106: case 0x5107: case 0x5108: {
            unsigned carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
            nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x5109: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x510b: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break; }
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The second JP predicate uses Y and shares the first predicate's SEC return. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        (cpu->pc==0x50f4u || cpu->pc==0x50f6u || cpu->pc==0x50f9u ||
         cpu->pc==0x4fbbu || cpu->pc==0x4fbdu || cpu->pc==0x4fbfu ||
         cpu->pc==0x4fc1u ||
         ((cpu->pc==0x4fb9u || cpu->pc==0x4fbau) && word(b,(uint16_t)(0x21dfu+(far->entry_sp==0xeeu?7u:0u)),0x50f8u)))) {
        static const uint8_t gate[]={0xb0,0x0b,0x20,0xbb,0x4f,0xb0,0x06,0x44,0xca};
        static const uint8_t leaf[]={0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60};
        bool inner=cpu->pc>=0x4fb9u && cpu->pc<=0x4fc1u;
        uint8_t bank;
        unsigned shift=far->entry_sp==0xeeu?7u:0u;
        if ((cpu->p&0x28u) || cpu->sp!=(uint8_t)((inner?0xdeu:0xe0u)+shift) ||
            b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
            (inner && !word(b,(uint16_t)(0x21dfu+shift),0x50f8u)) ||
            !word(b,(uint16_t)(0x21e1u+shift),0xc28cu) || !word(b,(uint16_t)(0x21e3u+shift),0x4577u) ||
            !word(b,(uint16_t)(0x21e5u+shift),0x4621u) || !rd(b,(uint16_t)(0x21e7u+shift),&bank) || bank!=0x6eu ||
            !word(b,(uint16_t)(0x21e8u+shift),0x5d4eu) || !word(b,(uint16_t)(0x21eau+shift),(shift?0xc5e2u:0xc578u)) ||
            !bytes(b,0x50f4u,gate,sizeof gate) || !bytes(b,0x4fbbu,leaf,sizeof leaf))
            return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x50f4: case 0x50f9: {
            bool take=!!(c.p&1u);
            c.pc=take?0x5101u:(c.pc==0x50f4u?0x50f6u:0x50fbu); n=take?4u:2u; break;
        }
        case 0x50f6:
            if (!push(b,&c,0x50u) || !push(b,&c,0xf8u)) return false;
            c.pc=0x4fbbu; n=7; break;
        case 0x4fbb: cmp(&c,c.y,0); c.pc+=2; n=2; break;
        case 0x4fbd: {
            bool take=!!(c.p&0x80u);
            c.pc=take?0x4fb9u:0x4fbfu; n=take?4u:2u; break;
        }
        case 0x4fbf: {
            uint8_t value;
            if (!rd(b,0x202eu,&value)) return false;
            cmp(&c,c.y,value); c.pc+=2; n=4; break;
        }
        case 0x4fb9: c.p|=1u; ++c.pc; n=2; break;
        case 0x4fba: case 0x4fc1: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        }
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The JP slot calls a second bank-$68 predicate through $50F1. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        (cpu->pc==0xc28au || cpu->pc==0x50f1u || cpu->pc==0x5101u || cpu->pc==0x5103u ||
         cpu->pc==0x4fb2u || cpu->pc==0x4fb4u || cpu->pc==0x4fb6u ||
         cpu->pc==0x4fb8u || cpu->pc==0x4fb9u || cpu->pc==0x4fbau)) {
        static const uint8_t call[]={0x20,0xf1,0x50};
        static const uint8_t gate[]={0x20,0xb2,0x4f,0xb0,0x0b,0x20,0xbb,0x4f};
        static const uint8_t leaf[]={0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,0x60};
        bool inner=cpu->pc>=0x4fb2u && cpu->pc<=0x4fbau;
        bool called=cpu->pc!=0xc28au;
        uint8_t bank;
        unsigned shift=far->entry_sp==0xeeu?7u:0u;
        if ((cpu->p&0x28u) || cpu->sp!=(uint8_t)((inner?0xdeu:called?0xe0u:0xe2u)+shift) ||
            b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6du ||
            (inner && !word(b,(uint16_t)(0x21dfu+shift),0x50f3u)) ||
            (called && !word(b,(uint16_t)(0x21e1u+shift),0xc28cu)) ||
            !word(b,(uint16_t)(0x21e3u+shift),0x4577u) || !word(b,(uint16_t)(0x21e5u+shift),0x4621u) ||
            !rd(b,(uint16_t)(0x21e7u+shift),&bank) || bank!=0x6eu ||
            !word(b,(uint16_t)(0x21e8u+shift),0x5d4eu) || !word(b,(uint16_t)(0x21eau+shift),(shift?0xc5e2u:0xc578u)) ||
            !bytes(b,0xc28au,call,sizeof call) || !bytes(b,0x50f1u,gate,sizeof gate) ||
            !bytes(b,0x4fb2u,leaf,sizeof leaf) ||
            !bytes(b,0x5101u,(const uint8_t[]){0xa9,0x00,0x60},3)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0xc28a: case 0x50f1: {
            uint16_t raw=c.pc==0xc28au?0xc28cu:0x50f3u;
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xc28au?0x50f1u:0x4fb2u; n=7; break;
        }
        case 0x4fb2: cmp(&c,c.x,0); c.pc+=2; n=2; break;
        case 0x4fb4: {
            bool take=!!(c.p&0x80u);
            c.pc=take?0x4fb9u:0x4fb6u; n=take?4u:2u; break;
        }
        case 0x4fb6: {
            uint8_t value;
            if (!rd(b,0x202du,&value)) return false;
            cmp(&c,c.x,value); c.pc+=2; n=4; break;
        }
        case 0x4fb9: c.p|=1u; ++c.pc; n=2; break;
        case 0x5101: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5103:
        case 0x4fb8: case 0x4fba: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        }
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The bank-$6D slot body calls the tile-type reader directly.
     * Its return retains the inline helper's fixed trampoline frame. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au && (cpu->sp==0xe7u || cpu->sp==0xe9u ||
                                cpu->sp==0xe0u || cpu->sp==0xe2u) &&
        ((cpu->pc>=0xc267u && cpu->pc<=0xc27du) ||
         (cpu->pc>=0x510cu && cpu->pc<=0x5112u))) {
        static const uint8_t caller[]={0x20,0x0c,0x51,0x85,0xbb,0x20,0xc6,0x5b,
            0x85,0xba,0xa5,0xad,0xd0,0x0d,0xa5,0xbb,0xc9,0xff,0xf0,0x07,
            0xa6,0xaf,0xa4,0xae,0x20,0x8b,0x5d};
        static const uint8_t leaf[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
        bool inner=cpu->pc>=0x510cu && cpu->pc<=0x5112u;
        uint8_t bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du ||
            cpu->sp!=(far->entry_sp==0xe7u?(inner?0xe0u:0xe2u):(inner?0xe7u:0xe9u)) ||
            !bytes(b,0xc267u,caller,sizeof caller) || !bytes(b,0x510cu,leaf,sizeof leaf) ||
            (inner && !word(b,pose_stack(cpu->sp,1),0xc269u)) ||
            !word(b,pose_stack(cpu->sp,inner?3u:1u),0x4577u) ||
            !word(b,pose_stack(cpu->sp,inner?5u:3u),0x4621u) ||
            !rd(b,pose_stack(cpu->sp,inner?7u:5u),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,inner?8u:6u),0x5d4eu) ||
            !word(b,pose_stack(cpu->sp,inner?10u:8u),
                  far->entry_sp==0xe7u?0xc578u:0xc5e2u)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0xc267: case 0xc26c: {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xc267u?0x510cu:0x5bc6u; n=7; break;
        }
        case 0x510c: if (!rd(b,0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x510e: c.a&=0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5110: case 0x5111:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0x5112: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        }
        case 0xc26a: case 0xc26f:
            if (!wr(b,c.pc==0xc26au?0x20bbu:0x20bau,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xc271: case 0xc275:
            if (!rd(b,c.pc==0xc271u?0x20adu:0x20bbu,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc273: case 0xc279: {
            bool take=c.pc==0xc273u?!(c.p&2u):!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xc273u?13u:7u):0u));
            n=take?4u:2u; break;
        }
        case 0xc277: cmp(&c,c.a,0xffu); c.pc+=2; n=2; break;
        case 0xc27b: case 0xc27d:
            if (!rd(b,c.pc==0xc27bu?0x20afu:0x20aeu,&c.a)) return false;
            if (c.pc==0xc27bu) c.x=c.a; else c.y=c.a;
            /* LDX/LDY leave A unchanged. */
            c.a=cpu->a; nz(&c,c.pc==0xc27bu?c.x:c.y); c.pc+=2; n=4; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* US second-call predicate. The inline gateway and its caller remain
     * on the stack throughout the type read and the $5BC8 query. */
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        ((cpu->pc>=0xc267u && cpu->pc<=0xc27du) ||
         (cpu->pc>=0x5111u && cpu->pc<=0x5117u &&
          word(b,pose_stack(cpu->sp,1),0xc269u)) ||
         (cpu->pc>=0x5bc8u && cpu->pc<=0x5bd4u) ||
         cpu->pc==0x5be3u || cpu->pc==0x5be5u)) {
        static const uint8_t caller[]={0x20,0x11,0x51,0x85,0xbb,0x20,0xc8,0x5b,
            0x85,0xba,0xa5,0xad,0xd0,0x0d,0xa5,0xbb,0xc9,0xff,0xf0,0x07,
            0xa6,0xaf,0xa4,0xae,0x20,0x8d,0x5d};
        static const uint8_t leaf[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
        static const uint8_t query[]={0xa5,0x36,0xc9,0xff,0xd0,0x04,0xa5,0x37,
            0xc9,0xff,0xf0,0x0f,0x20,0xf1,0x53,0xc9,0xff,0xf0,0x08,
            0x20,0x36,0x54,0xa0,0x00,0xb1,0x14,0x60,0xa9,0xff,0x60};
        bool inner=cpu->pc<0xc267u || cpu->pc>0xc27du;
        bool type=cpu->pc>=0x5111u && cpu->pc<=0x5117u;
        uint8_t bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du ||
            cpu->sp!=(uint8_t)((far->entry_sp==0xeeu?0xe7u:0xe0u)+(inner?0u:2u)) ||
            !bytes(b,0xc267u,caller,sizeof caller) || !bytes(b,0x5111u,leaf,sizeof leaf) ||
            !bytes(b,0x5bc8u,query,sizeof query) ||
            (inner && !word(b,pose_stack(cpu->sp,1),type?0xc269u:0xc26eu)) ||
            !word(b,pose_stack(cpu->sp,inner?3u:1u),0x457du) ||
            !word(b,pose_stack(cpu->sp,inner?5u:3u),0x4627u) ||
            !rd(b,pose_stack(cpu->sp,inner?7u:5u),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,inner?8u:6u),0x5d50u) ||
            !word(b,pose_stack(cpu->sp,inner?10u:8u),
                far->entry_sp==0xeeu?0xc5e2u:0xc578u)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
        switch(c.pc) {
        case 0xc267: case 0xc26c: {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xc267u?0x5111u:0x5bc8u; n=7; break;
        }
        case 0x5111: if (!rd(b,0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x5113: c.a&=0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5115: case 0x5116:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0x5117: case 0x5be5:
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        case 0xc26a: case 0xc26f:
            if (!wr(b,c.pc==0xc26au?0x20bbu:0x20bau,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xc271: case 0xc275: case 0x5bc8: case 0x5bce:
            if (!rd(b,c.pc==0xc271u?0x20adu:c.pc==0xc275u?0x20bbu:
                    c.pc==0x5bc8u?0x2036u:0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc273: case 0xc279: {
            bool take=c.pc==0xc273u?!(c.p&2u):!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xc273u?13u:7u):0u));
            n=take?4u:2u; break;
        }
        case 0xc277: case 0x5bca: case 0x5bd0:
            cmp(&c,c.a,0xffu); c.pc+=2; n=2; break;
        case 0xc27b: case 0xc27d:
            if (!rd(b,c.pc==0xc27bu?0x20afu:0x20aeu,c.pc==0xc27bu?&c.x:&c.y)) return false;
            nz(&c,c.pc==0xc27bu?c.x:c.y); c.pc+=2; n=4; break;
        case 0x5bcc: case 0x5bd2: {
            bool take=c.pc==0x5bccu?!(c.p&2u):!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0x5bccu?4u:15u):0u));
            n=take?4u:2u; break;
        }
        case 0x5be3: c.a=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        ((cpu->pc>=0x50ccu && cpu->pc<=0x50f5u) ||
         (cpu->pc>=0x4facu && cpu->pc<=0x4fb6u) ||
         (cpu->pc>=0x44edu && cpu->pc<=0x44f6u) ||
         (cpu->pc>=0x5100u && cpu->pc<=0x5105u))) {
        unsigned shift=far->entry_sp==0xeeu?7u:0u;
        uint8_t anchor=(uint8_t)(0xe2u+shift),bank;
        if (!word(b,pose_stack((uint8_t)(anchor-2u),1),0xc28cu) ||
            !word(b,pose_stack(anchor,1),0x457du) ||
            !word(b,pose_stack(anchor,3),0x4627u) ||
            !rd(b,pose_stack(anchor,5),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(anchor,6),0x5d50u) ||
            !word(b,pose_stack(anchor,8),shift?0xc5e2u:0xc578u)) return false;
        return us_slot_predicate_step(b,cpu,cycles);
    }
    /* Select the square caller before the otherwise identical direction
     * predicate, using both live return words. */
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu)) {
        bool sub=cpu->pc>=0x4fb7u && cpu->pc<=0x4fc6u;
        bool tail=cpu->pc==0x4fcbu || cpu->pc==0x4fcdu ||
            cpu->pc==0x4fcfu || cpu->pc==0x4fd1u;
        uint8_t anchor=(uint8_t)(cpu->sp+(sub?10u:8u));
        if ((sub || tail) &&
            word(b,pose_stack((uint8_t)(anchor-4u),1),0x503au) &&
            word(b,pose_stack((uint8_t)(anchor-6u),1),0x5042u))
            return us_square_predicate_step(b,cpu,far,cycles);
    }
    /* The inline $4FC7 copy returns to the adjacent BSR, whose leaf
     * has a different return frame from the direction predicate. */
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        (cpu->pc==0x4fcbu || cpu->pc==0x4fcdu ||
         cpu->pc==0x4fb7u || cpu->pc==0x4fb9u || cpu->pc==0x4fbbu ||
         cpu->pc==0x4fbdu || cpu->pc==0x4fbeu || cpu->pc==0x4fbfu ||
         cpu->pc==0x4fc0u || cpu->pc==0x4fc2u || cpu->pc==0x4fc4u || cpu->pc==0x4fc6u) &&
        (cpu->pc>=0x4fcbu || word(b,pose_stack(cpu->sp,1),0x4fccu))) {
        bool inner=cpu->pc>=0x4fb7u && cpu->pc<=0x4fc6u;
        uint8_t anchor=(uint8_t)(cpu->sp+(inner?2u:0u)), bank;
        static const uint8_t leaf[]={0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,0x60,
            0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60};
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || anchor!=(far->entry_sp==0xeeu?0xe1u:0xdau) ||
            !bytes(b,0x4fb7u,leaf,sizeof leaf) ||
            !bytes(b,0x4fc7u,(const uint8_t[]){0x20,0x40,0x45,0x03,0x44,0xea,0xb0,0x10},8) ||
            (inner && !word(b,pose_stack(cpu->sp,1),0x4fccu)) ||
            !word(b,pose_stack(anchor,1),0x457du) ||
            !word(b,pose_stack(anchor,3),0x5042u) ||
            !word(b,pose_stack(anchor,5),0x503au) ||
            !word(b,pose_stack(anchor,7),0xc2a8u) ||
            !word(b,pose_stack(anchor,9),0x457du) ||
            !word(b,pose_stack(anchor,11),0x4627u) ||
            !rd(b,pose_stack(anchor,13),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(anchor,14),0x5d50u) ||
            !word(b,pose_stack(anchor,16),far->entry_sp==0xeeu?0xc5e2u:0xc578u)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
        switch(c.pc) {
        case 0x4fcb:
            if(!push(b,&c,0x4fu) || !push(b,&c,0xccu)) return false;
            c.pc=0x4fb7u; n=7; break;
        case 0x4fcd: {
            bool take=!!(c.p&1u); c.pc=take?0x4fdfu:0x4fcfu; n=take?4u:2u; break;
        }
        case 0x4fb7: cmp(&c,c.x,0); c.pc+=2; n=2; break;
        case 0x4fb9: case 0x4fc2:
            if(c.p&0x80u) { c.pc=0x4fbeu; n=4; } else { c.pc+=2; n=2; } break;
        case 0x4fbb: case 0x4fc4:
            if(!rd(b,c.pc==0x4fbbu?0x202du:0x202eu,&v)) return false;
            cmp(&c,c.pc==0x4fbbu?c.x:c.y,v); c.pc+=2; n=4; break;
        case 0x4fc0: cmp(&c,c.y,0); c.pc+=2; n=2; break;
        case 0x4fbe: c.p|=1u; ++c.pc; n=2; break;
        case 0x4fbd: case 0x4fbf: case 0x4fc6:
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xccu || hi!=0x4fu) return false;
            c.pc=0x4fcdu; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The US slot's selected direction predicate. The nested calls
     * retain the same inline gateway frame as the preceding query. */
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        ((cpu->pc>=0xc282u && cpu->pc<=0xc298u) ||
         (cpu->pc>=0x50f6u && cpu->pc<=0x50feu) ||
         (cpu->pc>=0x4fb7u && cpu->pc<=0x4fbfu) ||
         (cpu->pc>=0x4fc0u && cpu->pc<=0x4fc6u) ||
         (cpu->pc>=0x5106u && cpu->pc<=0x5110u &&
          (cpu->pc<0x5109u || word(b,pose_stack(cpu->sp,1),0xc297u))))) {
        static const uint8_t caller[]={0xa9,0xff,0x85,0x54,0xa6,0xaf,0xa4,0xae,
            0x20,0xf6,0x50,0x29,0xe0,0x85,0xb1,0xc9,0x00,0xd0,0x05,
            0x20,0x09,0x51,0x85,0x54};
        static const uint8_t gate[]={0x20,0xb7,0x4f,0xb0,0x0b,0x20,0xc0,0x4f,
            0xb0,0x06,0x44,0xca,0xc2,0xb1,0x14,0x60,0xa9,0x00,0x60};
        static const uint8_t leaf[]={0xe0,0x00,0x30,0x03,0xe4,0x2d,0x60,0x38,0x60,
            0xc0,0x00,0x30,0xfa,0xc4,0x2e,0x60};
        static const uint8_t type[]={0xa5,0x37,0x2a,0x2a,0x2a,0x29,0x03,0x60};
        bool inner=cpu->pc>=0x4fb7u && cpu->pc<=0x4fc6u;
        bool gate_pc=(cpu->pc>=0x50f6u && cpu->pc<=0x50feu) ||
            cpu->pc==0x5106u || cpu->pc==0x5108u;
        bool type_pc=cpu->pc>=0x5109u && cpu->pc<=0x5110u;
        unsigned depth=inner?4u:(gate_pc || type_pc)?2u:0u;
        uint8_t anchor=(uint8_t)(cpu->sp+depth),bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || anchor!=(far->entry_sp==0xeeu?0xe9u:0xe2u) ||
            !bytes(b,0xc282u,caller,sizeof caller) || !bytes(b,0x50f6u,gate,sizeof gate) ||
            !bytes(b,0x4fb7u,leaf,sizeof leaf) || !bytes(b,0x5109u,type,sizeof type) ||
            (inner && !word(b,pose_stack(cpu->sp,1),cpu->pc<=0x4fbfu?0x50f8u:0x50fdu)) ||
            (depth && !word(b,pose_stack(anchor-2u,1),type_pc?0xc297u:0xc28cu)) ||
            !word(b,pose_stack(anchor,1),0x457du) ||
            !word(b,pose_stack(anchor,3),0x4627u) ||
            !rd(b,pose_stack(anchor,5),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(anchor,6),0x5d50u) ||
            !word(b,pose_stack(anchor,8),far->entry_sp==0xeeu?0xc5e2u:0xc578u)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v;
        switch(c.pc) {
        case 0xc282: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc284: if(!wr(b,0x2054,c.a)) return false; c.pc+=2; n=4; break;
        case 0xc286: case 0xc288:
            if(!rd(b,c.pc==0xc286u?0x20afu:0x20aeu,c.pc==0xc286u?&c.x:&c.y)) return false;
            nz(&c,c.pc==0xc286u?c.x:c.y); c.pc+=2; n=4; break;
        case 0xc28a: case 0xc295:
            if(!push(b,&c,(uint8_t)((c.pc+2u)>>8)) || !push(b,&c,(uint8_t)(c.pc+2u))) return false;
            c.pc=c.pc==0xc28au?0x50f6u:0x5109u; n=7; break;
        case 0xc28d: c.a&=0xe0u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc28f: if(!wr(b,0x20b1,c.a)) return false; c.pc+=2; n=4; break;
        case 0xc291: cmp(&c,c.a,0); c.pc+=2; n=2; break;
        case 0xc293: if(!(c.p&2u)) { c.pc=0xc29au; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xc298: if(!wr(b,0x2054,c.a)) return false; c.pc+=2; n=4; break;
        case 0x50f6: case 0x50fb:
            if(!push(b,&c,(uint8_t)((c.pc+2u)>>8)) || !push(b,&c,(uint8_t)(c.pc+2u))) return false;
            c.pc=c.pc==0x50f6u?0x4fb7u:0x4fc0u; n=7; break;
        case 0x50f9: case 0x50fe: {
            bool take=!!(c.p&1u);
            c.pc=take?0x5106u:(uint16_t)(c.pc+2u); n=take?4u:2u; break;
        }
        case 0x5106: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5109: if(!rd(b,0x2037,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x510b: case 0x510c: case 0x510d: {
            unsigned carry=c.p&1u;
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
            nz(&c,c.a); ++c.pc; n=2; break; }
        case 0x510e: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x4fb7: cmp(&c,c.x,0); c.pc+=2; n=2; break;
        case 0x4fb9: case 0x4fc2:
            if(c.p&0x80u) { c.pc=0x4fbeu; n=4; } else { c.pc+=2; n=2; } break;
        case 0x4fbb: case 0x4fc4:
            if(!rd(b,c.pc==0x4fbbu?0x202du:0x202eu,&v)) return false;
            cmp(&c,c.pc==0x4fbbu?c.x:c.y,v); c.pc+=2; n=4; break;
        case 0x4fc0: cmp(&c,c.y,0); c.pc+=2; n=2; break;
        case 0x4fbe: c.p|=1u; ++c.pc; n=2; break;
        case 0x4fbd: case 0x4fbf: case 0x4fc6: case 0x5108: case 0x5110:
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The US square lookup calls $4FC7 from its $5039 BSR.
     * The inline far call retains both return addresses. */
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        (cpu->pc==0x5040u || cpu->pc==0x4fc7u)) {
        bool nested=cpu->pc==0x4fc7u;
        uint8_t anchor=(uint8_t)(cpu->sp+(nested?6u:4u)),bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || anchor!=(far->entry_sp==0xeeu?0xe9u:0xe2u) ||
            !bytes(b,0x5039u,(const uint8_t[]){0x44,0x05,0x86,0x36,0x84,0x37,0x60,0x20,0xc7,0x4f},10) ||
            !bytes(b,0x4fc7u,(const uint8_t[]){0x20,0x40,0x45,0x03,0x44,0xea},6) ||
            (nested && !word(b,pose_stack(cpu->sp,1),0x5042u)) ||
            !word(b,pose_stack(anchor-4u,1),0x503au) ||
            !(word(b,pose_stack(anchor-2u,1),0xc2a8u) ||
              (word(b,pose_stack(anchor-2u,1),0xc331u) &&
               bytes(b,0xc32fu,(const uint8_t[]){0x20,0x39,0x50},3))) ||
            !word(b,pose_stack(anchor,1),0x457du) ||
            !word(b,pose_stack(anchor,3),0x4627u) ||
            !rd(b,pose_stack(anchor,5),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(anchor,6),0x5d50u) ||
            !word(b,pose_stack(anchor,8),far->entry_sp==0xeeu?0xc5e2u:0xc578u)) return false;
        TheronV1ColdCpu c=*cpu;
        if(!push(b,&c,nested?0x4fu:0x50u) || !push(b,&c,nested?0xc9u:0x42u)) return false;
        c.pc=nested?0x4540u:0x4fc7u; *cpu=c; *cycles=7; return true;
    }
    if (!jp && b && cpu && far && far->phase==2u && far->caller==0x5d4cu &&
        (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        word(b,far->entry_sp==0xeeu?0x21eau:0x21e3u,0x457du) &&
        ((cpu->pc>=0xc2a9u && cpu->pc<=0xc311u &&
          cpu->sp==(far->entry_sp==0xeeu?0xe9u:0xe2u)) ||
         (cpu->pc>=0x5109u && cpu->pc<=0x5117u &&
          (word(b,pose_stack(cpu->sp,1),0xc2bdu) ||
           word(b,pose_stack(cpu->sp,1),0xc2ffu) ||
           word(b,pose_stack(cpu->sp,1),0xc306u)))))
        return us_slot_pose_return(b,cpu,far,cycles);
    /* The US direction result initializes the selected slot's scratch
     * registers before the square lookup. $5039 uses a BSR to $5040. */
    if (!jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4cu && (far->entry_sp==0xe7u || far->entry_sp==0xeeu) &&
        ((cpu->pc>=0xc29au && cpu->pc<=0xc2b9u) ||
         cpu->pc==0x5039u || cpu->pc==0x503bu || cpu->pc==0x503du || cpu->pc==0x503fu)) {
        static const uint8_t caller[]={0x64,0xb9,0x64,0xb8,0x64,0xb7,0x64,0xb6,
            0xa6,0xaf,0xa4,0xae,0x20,0x39,0x50,0xa5,0x54,0xc9,0xff,0xd0,0x42,
            0xa5,0x36,0xc9,0xfe,0xd0,0x04,0xa5,0x37,0xc9,0xff,0xf0,0x58};
        static const uint8_t lookup[]={0x44,0x05,0x86,0x36,0x84,0x37,0x60};
        bool inner=cpu->pc>=0x5039u && cpu->pc<=0x503fu;
        uint8_t anchor=(uint8_t)(cpu->sp+(inner?2u:0u)),bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || anchor!=(far->entry_sp==0xeeu?0xe9u:0xe2u) ||
            !bytes(b,0xc29au,caller,sizeof caller) || !bytes(b,0x5039u,lookup,sizeof lookup) ||
            (inner && !word(b,pose_stack(cpu->sp,1),0xc2a8u)) ||
            !word(b,pose_stack(anchor,1),0x457du) ||
            !word(b,pose_stack(anchor,3),0x4627u) ||
            !rd(b,pose_stack(anchor,5),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(anchor,6),0x5d50u) ||
            !word(b,pose_stack(anchor,8),far->entry_sp==0xeeu?0xc5e2u:0xc578u)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
        switch(c.pc) {
        case 0xc29a: case 0xc29c: case 0xc29e: case 0xc2a0:
            if(!wr(b,(uint16_t)(0x20b9u-(c.pc-0xc29au)/2u),0)) return false;
            c.pc+=2; n=4; break;
        case 0xc2a2: case 0xc2a4:
            if(!rd(b,c.pc==0xc2a2u?0x20afu:0x20aeu,c.pc==0xc2a2u?&c.x:&c.y)) return false;
            nz(&c,c.pc==0xc2a2u?c.x:c.y); c.pc+=2; n=4; break;
        case 0xc2a6:
            if(!push(b,&c,0xc2u) || !push(b,&c,0xa8u)) return false;
            c.pc=0x5039u; n=7; break;
        case 0xc2a9: case 0xc2af: case 0xc2b5:
            if(!rd(b,c.pc==0xc2a9u?0x2054u:c.pc==0xc2afu?0x2036u:0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc2ab: case 0xc2b1: case 0xc2b7:
            cmp(&c,c.a,c.pc==0xc2b1u?0xfeu:0xffu); c.pc+=2; n=2; break;
        case 0xc2ad: case 0xc2b3: case 0xc2b9: {
            bool take=c.pc==0xc2b9u?!!(c.p&2u):!(c.p&2u);
            c.pc=take?(c.pc==0xc2adu?0xc2f1u:c.pc==0xc2b3u?0xc2b9u:0xc313u):(uint16_t)(c.pc+2u);
            n=take?4u:2u; break;
        }
        case 0x5039:
            if(!push(b,&c,0x50u) || !push(b,&c,0x3au)) return false;
            c.pc=0x5040u; n=8; break;
        case 0x503b: case 0x503d:
            if(!wr(b,c.pc==0x503bu?0x2036u:0x2037u,c.pc==0x503bu?c.x:c.y)) return false;
            c.pc+=2; n=4; break;
        case 0x503f:
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (uint16_t)(lo|((unsigned)hi<<8))!=0xc2a8u) return false;
            c.pc=0xc2a9u; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The slot's second query calls $5BC6 directly. This frame is
     * independent of the wrapper's recursive $5BE4 callers. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au &&
        ((cpu->pc>=0x5bc6u && cpu->pc<=0x5bd2u) ||
         cpu->pc==0x5be1u || cpu->pc==0x5be3u)) {
        static const uint8_t code[]={0xa5,0x36,0xc9,0xff,0xd0,0x04,0xa5,0x37,
            0xc9,0xff,0xf0,0x0f,0x20,0xef,0x53,0xc9,0xff,0xf0,0x08,
            0x20,0x34,0x54,0xa0,0x00,0xb1,0x14,0x60,0xa9,0xff,0x60};
        uint8_t bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || cpu->sp!=0xe7u || !bytes(b,0x5bc6u,code,sizeof code) ||
            !word(b,pose_stack(cpu->sp,1),0xc26eu) ||
            !word(b,pose_stack(cpu->sp,3),0x4577u) ||
            !word(b,pose_stack(cpu->sp,5),0x4621u) ||
            !rd(b,pose_stack(cpu->sp,7),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,8),0x5d4eu) ||
            !word(b,pose_stack(cpu->sp,10),0xc5e2u)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0x5bc6: case 0x5bcc:
            if (!rd(b,c.pc==0x5bc6u?0x2036u:0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x5bc8: case 0x5bce: cmp(&c,c.a,0xffu); c.pc+=2; n=2; break;
        case 0x5bca: case 0x5bd0: {
            bool take=c.pc==0x5bcau?!(c.p&2u):!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0x5bcau?4u:15u):0u));
            n=take?4u:2u; break;
        }
        case 0x5bd2:
            if (!push(b,&c,0x5bu) || !push(b,&c,0xd4u)) return false;
            c.pc=0x53efu; n=7; break;
        case 0x5be1: c.a=0xffu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5be3: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        }
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* $51C5 saves A and X before calling the builder. The packed-field
     * reader and decoder returns remain below the saved registers. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au &&
        (cpu->pc==0x51c5u || cpu->pc==0x51c6u || cpu->pc==0x51c7u)) {
        unsigned depth=cpu->pc-0x51c5u;
        uint8_t anchor=(uint8_t)(cpu->sp+depth),lo,hi,bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || anchor!=0xe1u ||
            !bytes(b,0x51c5u,(const uint8_t[]){0x48,0xda,0x20,0x42,0x51,
                0xfa,0x7a,0xb1,0x3a,0x60},10) ||
            !rd(b,pose_stack(anchor,1),&lo) || !rd(b,pose_stack(anchor,2),&hi))
            return false;
        uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
        bool field9=raw==0x525du, field3=raw==0x526eu, field2=raw==0x5266u;
        if ((!field9 && !field3 && !field2) ||
            !bytes(b,(uint16_t)(raw-2u),(const uint8_t[]){0x20,0xc5,0x51},3) ||
            !rd(b,pose_stack(anchor,3),&lo) || !rd(b,pose_stack(anchor,4),&hi))
            return false;
        uint16_t caller=(uint16_t)(lo|((unsigned)hi<<8));
        if ((field9 && caller!=0x5400u) || (field3 && caller!=0x542cu) ||
            (field2 && caller!=0x540bu && caller!=0x5416u && caller!=0x5421u) ||
            !word(b,pose_stack(anchor,5),0x5bd4u) ||
            !word(b,pose_stack(anchor,7),0xc26eu) ||
            !word(b,pose_stack(anchor,9),0x4577u) ||
            !word(b,pose_stack(anchor,11),0x4621u) ||
            !rd(b,pose_stack(anchor,13),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(anchor,14),0x5d4eu) ||
            !word(b,pose_stack(anchor,16),0xc5e2u)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        if (depth<2u) {
            if (!push(b,&c,depth?c.x:c.a)) return false;
            ++c.pc; n=3;
        } else {
            if (!push(b,&c,0x51u) || !push(b,&c,0xc9u)) return false;
            c.pc=0x5142u; n=7;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The direct slot's type decoder calls these three packed-field
     * readers. The reader's JSR retains the decoder and slot frames. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au &&
        (cpu->pc>=0x5259u && cpu->pc<=0x5271u)) {
        static const uint8_t code[]={
            0xa9,0x04,0x20,0xc5,0x51,0x4a,0x29,0x03,0x60,
            0xa9,0x02,0x20,0xc5,0x51,0x29,0x7f,0x60,
            0xa9,0x03,0x20,0xc5,0x51,0x29,0x7f,0x60};
        uint8_t lo,hi,bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || cpu->sp!=0xe3u ||
            !bytes(b,0x5259u,code,sizeof code) ||
            !rd(b,pose_stack(cpu->sp,1),&lo) || !rd(b,pose_stack(cpu->sp,2),&hi))
            return false;
        uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
        bool field9=raw==0x5400u;
        bool field3=raw==0x542cu;
        bool field2=raw==0x540bu || raw==0x5416u || raw==0x5421u;
        if ((!field9 && !field3 && !field2) ||
            !word(b,pose_stack(cpu->sp,3),0x5bd4u) ||
            !word(b,pose_stack(cpu->sp,5),0xc26eu) ||
            !word(b,pose_stack(cpu->sp,7),0x4577u) ||
            !word(b,pose_stack(cpu->sp,9),0x4621u) ||
            !rd(b,pose_stack(cpu->sp,11),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,12),0x5d4eu) ||
            !word(b,pose_stack(cpu->sp,14),0xc5e2u)) return false;
        uint16_t base=field9?0x5259u:field3?0x526au:0x5262u;
        unsigned off=(uint16_t)(cpu->pc-base),n;
        TheronV1ColdCpu c=*cpu;
        if (off==0u) { c.a=field9?4u:field3?3u:2u; nz(&c,c.a); c.pc+=2; n=2; }
        else if (off==2u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=0x51c5u; n=7;
        } else if (field9 && off==5u) {
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2;
        } else if (off==(field9?6u:5u)) {
            c.a&=field9?3u:0x7fu; nz(&c,c.a); c.pc+=2; n=2;
        } else if (off==(field9?8u:7u)) {
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        } else return false;
        *cpu=c; *cycles=n; return true;
    }
    /* The direct second slot calls the shared type decoder with its own
     * $5BD4 return frame. The decoder's table readers and projector are
     * separate handoffs. */
    if (jp && b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==0x5d4au &&
        ((cpu->pc>=0x53efu && cpu->pc<=0x5433u) ||
         (cpu->pc>=0x510cu && cpu->pc<=0x5112u) ||
         (cpu->pc>=0x5bd5u && cpu->pc<=0x5be0u))) {
        static const uint8_t code[]={
            0x20,0x0c,0x51,0xaa,0xe0,0x07,0xd0,0x03,0xa9,0x00,0x60,
            0xe0,0x09,0xd0,0x07,0x20,0x59,0x52,0x18,0x69,0x01,0x60,
            0xe0,0x0a,0xd0,0x07,0x20,0x62,0x52,0x18,0x69,0x7f,0x60,
            0xe0,0x05,0xd0,0x07,0x20,0x62,0x52,0x18,0x69,0x17,0x60,
            0xe0,0x06,0xd0,0x07,0x20,0x62,0x52,0x18,0x69,0x45,0x60,
            0xe0,0x08,0xd0,0x07,0x20,0x6a,0x52,0x18,0x69,0x02,0x60,
            0xa9,0xff,0x60};
        static const uint8_t leaf[]={0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60};
        bool inner=cpu->pc>=0x510cu && cpu->pc<=0x5112u;
        uint8_t bank;
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6du || cpu->sp!=(inner?0xe3u:0xe5u) ||
            !bytes(b,0x53efu,code,sizeof code) || !bytes(b,0x510cu,leaf,sizeof leaf) ||
            (inner && !word(b,pose_stack(cpu->sp,1),0x53f1u)) ||
            !word(b,pose_stack(cpu->sp,inner?3u:1u),0x5bd4u) ||
            !word(b,pose_stack(cpu->sp,inner?5u:3u),0xc26eu) ||
            !word(b,pose_stack(cpu->sp,inner?7u:5u),0x4577u) ||
            !word(b,pose_stack(cpu->sp,inner?9u:7u),0x4621u) ||
            !rd(b,pose_stack(cpu->sp,inner?11u:9u),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(cpu->sp,inner?12u:10u),0x5d4eu) ||
            !word(b,pose_stack(cpu->sp,inner?14u:12u),0xc5e2u)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        uint16_t off=(uint16_t)(c.pc-0x53efu);
        if (inner) {
            switch(c.pc) {
            case 0x510c: if (!rd(b,0x2037u,&c.a)) return false;
                nz(&c,c.a); c.pc+=2; n=4; break;
            case 0x510e: c.a&=0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
            case 0x5110: case 0x5111:
                c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
                nz(&c,c.a); ++c.pc; n=2; break;
            case 0x5112: { uint8_t lo,hi;
                if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
                c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break; }
            default: return false;
            }
        } else if (c.pc==0x5bd5u) { cmp(&c,c.a,0xffu); c.pc+=2; n=2; }
        else if (c.pc==0x5bd7u) {
            bool take=!!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?8u:0u)); n=take?4u:2u;
        } else if (c.pc==0x5bd9u) {
            if (!push(b,&c,0x5bu) || !push(b,&c,0xdbu)) return false;
            c.pc=0x5434u; n=7;
        } else if (c.pc==0x5bdcu) { c.y=0; nz(&c,c.y); c.pc+=2; n=2; }
        else if (c.pc==0x5bdeu) {
            uint8_t lo,hi;
            if (!rd(b,0x2014u,&lo) || !rd(b,0x2015u,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7;
        } else if (c.pc==0x5be0u) {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        } else switch(off) {
        case 0: if (!push(b,&c,0x53u) || !push(b,&c,0xf1u)) return false;
            c.pc=0x510cu; n=7; break;
        case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 4: case 11: case 22: case 33: case 44: case 55:
            cmp(&c,c.x,code[off+1]); c.pc+=2; n=2; break;
        case 6: case 13: case 24: case 35: case 46: case 57: {
            bool take=!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)code[off+1]:0));
            n=take?4u:2u; break;
        }
        case 8: case 66: c.a=code[off+1]; nz(&c,c.a); c.pc+=2; n=2; break;
        case 15: case 26: case 37: case 48: case 59: {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=(uint16_t)(code[off+1]|((unsigned)code[off+2]<<8)); n=7; break;
        }
        case 18: case 29: case 40: case 51: case 62:
            c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 19: case 30: case 41: case 52: case 63:
            adc(&c,code[off+1]); c.pc+=2; n=2; break;
        case 10: case 21: case 32: case 43: case 54: case 65: case 68: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        }
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The selected slot's far target calls the ordinary square reference.
     * Its enclosing far frame remains live across the reference call. */
    if (b && b->bound && cpu && far && cycles && far->phase==2u &&
        far->caller==(jp?0x5d5cu:0x5d5eu) && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6fu && !(cpu->p&0x28u)) {
        const uint8_t code[]={0x20,jp?0x34:0x39,0x50,0xa5,0x36,0xc9,0xfe,0xd0,
            0x04,0xa5,0x37,0xc9,0xff,0xf0,0x0f,0x20,jp?0x0c:0x11,0x51,
            0xc9,0x04,0xf0,0x05,0x20,jp?0x79:0x7e,0x51,0x80,0xe8,0xa9,
            0x01,0x60,0xa9,0x00,0x60};
        uint16_t type_pc=jp?0x510cu:0x5111u;
        bool type=cpu->pc>=type_pc && cpu->pc<=type_pc+6u;
        uint8_t bank;
        if (cpu->sp!=(type?0xe9u:0xebu) || !bytes(b,0xcaccu,code,sizeof code) ||
            (type && (!bytes(b,type_pc,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7) ||
                !word(b,pose_stack(cpu->sp,1),0xcaddu))) ||
            !word(b,pose_stack(cpu->sp,type?3u:1u),(jp?0x4621u:0x4627u)) ||
            !word(b,pose_stack(cpu->sp,type?6u:4u),(jp?0x5d60u:0x5d62u)) ||
            !rd(b,pose_stack(cpu->sp,type?5u:3u),&bank) || bank!=0x6eu) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n=0;
        if (type) c.pc=(uint16_t)(c.pc-(jp?0u:5u));
        switch(c.pc) {
        case 0xcacc:
            if (!push(b,&c,0xcau) || !push(b,&c,0xceu)) return false;
            c.pc=jp?0x5034u:0x5039u; n=7; break;
        case 0xcacf:
            if (!rd(b,0x2036u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcad1: case 0xcad7:
            cmp(&c,c.a,c.pc==0xcad1u?0xfeu:0xffu); c.pc+=2; n=2; break;
        case 0xcad3:
            if (c.p&2u) { c.pc+=2; n=2; } else { c.pc=0xcad9u; n=4; }
            break;
        case 0xcad5:
            if (!rd(b,0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcad9:
            if (c.p&2u) { c.pc=0xcaeau; n=4; } else { c.pc+=2; n=2; }
            break;
        case 0xcadb:
            if (!push(b,&c,0xcau) || !push(b,&c,0xddu)) return false;
            c.pc=type_pc; n=7; break;
        case 0x510c:
            if (!rd(b,0x2037u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x510e: c.a&=0x3cu; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x5110: case 0x5111:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0x5112: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                (unsigned)(lo|((unsigned)hi<<8))!=0xcaddu) return false;
            c.pc=0xcadeu; n=7; break;
        }
        case 0xcade: cmp(&c,c.a,4); c.pc+=2; n=2; break;
        case 0xcae0:
            if (c.p&2u) { c.pc=0xcae7u; n=4; } else { c.pc+=2; n=2; }
            break;
        case 0xcae2:
            if (!push(b,&c,0xcau) || !push(b,&c,0xe4u)) return false;
            c.pc=jp?0x5179u:0x517eu; n=7; break;
        case 0xcae5: c.pc=0xcacfu; n=4; break;
        case 0xcae7: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xcaea:
            c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xcae9: case 0xcaec: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                (unsigned)(lo|((unsigned)hi<<8))!=(jp?0x4621u:0x4627u)) return false;
            c.pc=jp?0x4622u:0x4628u; n=7; break;
        }
        default: return false;
        }
        if (type && !jp && c.pc!=0xcadeu) c.pc+=5u;
        *cpu=c; *cycles=n; return true;
    }
    if (!b || !b->bound || !cpu || !far || !cycles || far->phase!=2 ||
        far->caller!=0xc2d5u || (cpu->p&0x28u) || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[6]!=0x6a) return false;
    uint16_t base=jp?0xd8ecu:0xd8ffu;
    unsigned off=(uint16_t)(cpu->pc-base);
    if (off>0x32u) return false;
    uint32_t hash=UINT32_C(2166136261);
    uint8_t v;
    for (unsigned i=0;i<0x33u;i++) {
        if (!rd(b,(uint16_t)(base+i),&v)) return false;
        hash=(hash^v)*UINT32_C(16777619);
    }
    if (hash!=(jp?UINT32_C(0x33911816):UINT32_C(0x0e973296))) return false;
    bool temp=off>=5u && off<=15u;
    if (cpu->sp!=(uint8_t)(far->entry_sp-3u-(temp?1u:0u)) ||
        !word(b,pose_stack(cpu->sp,temp?2u:1u),jp?0x4621u:0x4627u) ||
        !rd(b,pose_stack(cpu->sp,temp?4u:3u),&v) || v!=0x6e ||
        !word(b,pose_stack(cpu->sp,temp?5u:4u),0xc2d9u)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    uint8_t a;
    switch (off) {
    case 0: if (!rd(b,0x203f,&v)) return false;
        cmp(&c,c.a,v); c.pc+=2; n=4; break;
    case 2: if (c.p&2u) {c.pc=base+47u; n=4;} else {c.pc+=2; n=2;} break;
    case 4: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 5: c.p|=1u; ++c.pc; n=2; break;
    case 6: if (!rd(b,0x203f,&v)) return false;
        adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
    case 8: if (!(c.p&0x80u)) {c.pc=base+13u; n=4;}
        else {c.pc+=2; n=2;} break;
    case 10: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 11: adc(&c,4); c.pc+=2; n=2; break;
    case 13: if (!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
    case 15: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 16: if (!wr(b,0x203f,c.a)) return false; c.pc+=2; n=4; break;
    case 18: c.x=0; ++c.pc; n=2; break;
    case 19: if (!rd(b,0x20da,&v) || v>4) return false;
        cmp(&c,c.x,v); c.pc+=2; n=4; break;
    case 21: if (c.p&1u) {c.pc=base+47u; n=4;} else {c.pc+=2; n=2;} break;
    case 23: case 34:
        if (!rd(b,(uint16_t)((off==23u?(jp?0x2947u:0x2948u):
                            (jp?0x2943u:0x2944u))+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 26: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 27: case 37: if (!rd(b,0x208a,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 29: case 39: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 31: case 41:
        if (!wr(b,(uint16_t)((off==31u?(jp?0x2947u:0x2948u):
                             (jp?0x2943u:0x2944u))+c.x),c.a)) return false;
        c.pc+=3; n=5; break;
    case 44: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 45: c.pc=base+19u; n=4; break;
    case 47: {
        uint16_t raw=(uint16_t)(base+49u);
        if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0xdbfau:0xdc0du; n=7; break;
    }
    case 50:
        if (!pop(b,&c,&v) || !pop(b,&c,&a)) return false;
        c.pc=(uint16_t)((v|((unsigned)a<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* Start the draw-cache TII without retiring it. The timed owner advances
 * its bus cycles and restores the registers before the next instruction. */
/* Banked $B920/$B9A3 child of the pose draw's $5C73/$5C75
 * service. The mapper changes MPR5, and the two JSR words remain live. */
static bool pose_banked_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    bool jp,const TheronV1NativePoseFar *far)
{
    uint16_t draw=jp?0xdbfau:0xdc0du, target=jp?0xd8ecu:0xd8ffu;
    uint16_t sub=jp?0x5c73u:0x5c75u, inner=jp?0x5cbau:0x5cbcu;
    uint8_t bank;
    return b && b->bound && c && far && far->phase==2 && far->caller==0xc2d5u &&
        !(c->p&0x28u) && b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[6]==0x6a &&
        c->sp==(uint8_t)(far->entry_sp-13u) && rd(b,0x2000,&bank) &&
        b->mpr[5]==(uint8_t)(bank+8u) && b->mpr[5]>=0x68 && b->mpr[5]<=0x87 &&
        word(b,pose_stack(c->sp,1),inner+11u) && word(b,pose_stack(c->sp,3),sub+2u) &&
        word(b,pose_stack(c->sp,5),draw+48u) &&
        word(b,pose_stack(c->sp,7),jp?0x4577u:0x457du) &&
        word(b,pose_stack(c->sp,9),target+49u) &&
        word(b,pose_stack(c->sp,11),jp?0x4621u:0x4627u) &&
        pose_saved_bank(b,c->sp,13) && word(b,pose_stack(c->sp,14),0xc2d9u) &&
        bytes(b,inner+9u,(const uint8_t[]){0x20,jp?0x20:0xa3,0xb9},3);
}
/* The inline helper has consumed the banked JSR words and saved the
 * previous zero-page pointer. The draw frame remains five bytes deeper. */
static bool pose_bitmap_finish_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,const TheronV1NativePoseFar *far)
{
    uint16_t inner=jp?0x5cbau:0x5cbcu, draw=jp?0xdbfau:0xdc0du,
        target=jp?0xd8ecu:0xd8ffu, bitmap=jp?0xb92au:0xb9adu;
    uint8_t bank;
    return b && b->bound && c && far && far->phase==2 && far->caller==0xc2d5u &&
        !(c->p&0x28u) && b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[6]==0x6a &&
        c->sp==(uint8_t)(far->entry_sp-13u) && rd(b,0x2000,&bank) &&
        b->mpr[5]==(uint8_t)(bank+8u) && b->mpr[5]>=0x68 && b->mpr[5]<=0x87 &&
        word(b,pose_stack(c->sp,5),draw+48u) &&
        word(b,pose_stack(c->sp,7),jp?0x4577u:0x457du) &&
        word(b,pose_stack(c->sp,9),target+49u) &&
        word(b,pose_stack(c->sp,11),jp?0x4621u:0x4627u) &&
        pose_saved_bank(b,c->sp,13) && word(b,pose_stack(c->sp,14),0xc2d9u) &&
        word(b,0x2001u,inner+11u) && word(b,0x2003u,bitmap);
}
static bool pose_postnested_frame(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,const TheronV1NativePoseFar *far,unsigned depth)
{
    if (!b || !b->bound || !c || !far || far->phase!=2 || far->caller!=0xc2d5u ||
        (c->p&0x28u) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a)
        return false;
    uint8_t d=(uint8_t)(far->entry_sp-9u), bank;
    return c->sp==(uint8_t)(d-depth) && rd(b,0x2000,&bank) &&
        b->mpr[5]==(uint8_t)(bank+8u) &&
        (!depth || word(b,pose_stack(c->sp,1),(jp?0x5c73u:0x5c75u)+62u)) &&
        word(b,pose_stack(d,1),(jp?0xdbfau:0xdc0du)+48u) &&
        word(b,pose_stack(d,3),jp?0x4577u:0x457du) &&
        word(b,pose_stack(d,5),(jp?0xd8ecu:0xd8ffu)+49u) &&
        word(b,pose_stack(d,7),jp?0x4621u:0x4627u) &&
        pose_saved_bank(b,d,9) && word(b,pose_stack(d,10),0xc2d9u);
}

static bool pose_glyph_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
 bool jp,const TheronV1NativePoseFar *far,unsigned depth,bool second)
{
 if(!b || !b->bound || !c || !far || far->phase!=2 || far->caller!=0xc2d5u ||
    (c->p&0x28u) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6a) return false;
 uint8_t d=(uint8_t)(far->entry_sp-9u), g=(uint8_t)(d-8u), v, bank;
 uint16_t r=jp?0x5e93u:0x5e60u, glyph=jp?0xa47du:0xa30au;
 return rd(b,0x2000u,&bank) && bank>=0x60u && bank<=0x7eu &&
    b->mpr[5]==(uint8_t)(bank+9u) && c->sp==(uint8_t)(g-depth) &&
    word(b,pose_stack(g,1),r+(second?(jp?36u:26u):23u)) &&
    rd(b,pose_stack(g,6),&v) && v==(uint8_t)(bank+8u) &&
    word(b,0x2001u,(jp?0x5c73u:0x5c75u)+65u) && word(b,0x2003u,r+3u) &&
    word(b,pose_stack(d,1),(jp?0xdbfau:0xdc0du)+48u) &&
    word(b,pose_stack(d,3),jp?0x4577u:0x457du) &&
    word(b,pose_stack(d,5),(jp?0xd8ecu:0xd8ffu)+49u) &&
    word(b,pose_stack(d,7),jp?0x4621u:0x4627u) &&
    pose_saved_bank(b,d,9) && word(b,pose_stack(d,10),0xc2d9u) &&
    bytes(b,r+21u,(const uint8_t[]){0x20,(uint8_t)glyph,(uint8_t)(glyph>>8)},3) &&
    bytes(b,glyph,(const uint8_t[]){0x73,0x8e,0x20,jp?0x2c:0x09,0x2f,0x18,0,
       0x86,0x9d,0x84,0x9e,0xa5,0x07,0x80,jp?0x95:0x8b},15);
}

static bool pose_nested_glyph_frame(TheronV1SceneColdMappedBus *,bool,uint8_t,const TheronV1NativePoseFar *);
static inline bool pose_us_tile_call_frame(TheronV1SceneColdMappedBus *,uint8_t,const TheronV1NativePoseFar *);
static inline bool pose_jp_tile_call_frame(TheronV1SceneColdMappedBus *,uint8_t,const TheronV1NativePoseFar *);
bool theron_v1_native_pose_draw_tii_begin(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool jp,
    const TheronV1NativePoseFar *far,unsigned ratio)
{
    uint16_t draw=jp?0xdbfau:0xdc0du, target=jp?0xd8ecu:0xd8ffu;
    uint16_t banked=jp?0xb920u:0xb9a3u, src=0x20a7u, dst=jp?0x2f2cu:0x2f09u;
    uint16_t empty=jp?0xb985u:0xba08u;
    uint16_t sub=jp?0x5c73u:0x5c75u, data=(uint16_t)(sub+68u);
    if(b && b->bound && c && far &&
       (jp ? (c->pc==0xa37du || c->pc==0xa386u || c->pc==0xa3e9u || c->pc==0xa3f2u) :
             (c->pc==0xa1f9u || c->pc==0xa202u || c->pc==0xa265u || c->pc==0xa26eu))) {
        uint8_t sp=(uint8_t)(far->entry_sp-17u);
        if(!t || t->active || (ratio!=3u && ratio!=12u) || !(c->p&4u) ||
           (c->p&0x28u) || c->sp!=(uint8_t)(sp-5u) ||
           !(jp?pose_jp_tile_call_frame(b,sp,far):pose_us_tile_call_frame(b,sp,far)) ||
           !gr_glyph_hash(b,jp?0xa37bu:0xa1f7u,0x80u,jp?0xf3180b28u:0xd4e8f115u)) return false;
        unsigned src,dst,mode,len;
        if(c->pc==(jp?0xa37du:0xa1f9u) || c->pc==(jp?0xa3e9u:0xa265u))
            {src=0x2093u; dst=2; mode=2; len=2;}
        else if(c->pc==(jp?0xa386u:0xa202u))
            {src=2; dst=0x2062u; mode=1; len=32;}
        else {src=0x2062u; dst=2; mode=0; len=32;}
        *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=mode,.len=len,
             .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
        memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
    }
    if(b && b->bound && c && far && c->pc==0xa190u && jp) {
        uint8_t sp=(uint8_t)(far->entry_sp-17u), v;
        if(!t || t->active || (ratio!=3u && ratio!=12u) ||
           c->sp!=(uint8_t)(sp-3u) || (c->p&0x28u) || b->mpr[5]!=0x71u ||
           !pose_nested_glyph_frame(b,true,sp,far) ||
           !gr_code(b,0xa190u,(const uint8_t[]){0xf3,0x1d,0x41,0x54,0x2f,0x20,0,
              0x20,0x60,0xe0},10) ||
           !rd(b,0x411du,&v) || !rd(b,0x411eu,&v) || !rd(b,0x2f54u,&v)) return false;
        *t=(TheronV1NativeLoadedTia){.src=0x411d,.dst=0x2f54,.mode=1,.len=32,
             .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
        memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
    }
    if(c && far && c->pc==(jp?0xa135u:0xa123u)) {
        uint8_t sp=(uint8_t)(far->entry_sp-17u);
        if(!t || t->active || (ratio!=3u && ratio!=12u) ||
           c->sp!=(uint8_t)(sp-3u) || (c->p&0x28u) ||
           !pose_nested_glyph_frame(b,jp,sp,far) ||
           !gr_code(b,c->pc,(const uint8_t[]){0x73,0x93,0x20,0x95,0x20,0x02,0x00,
              0xa0,0x07,0x84,0xa1,0xa0,0xfe,0x84,0xa2},15)) return false;
        *t=(TheronV1NativeLoadedTia){.src=0x2093,.dst=0x2095,.mode=3,.len=2,
             .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
        memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
    }
    if(c && c->pc==(jp?0xa47du:0xa30au)) {
        uint8_t v;
        if(!t || t->active || (ratio!=3u && ratio!=12u) ||
           !pose_glyph_frame(b,c,jp,far,0,false) ||
           !gr_glyph_hash(b,jp?0xa421u:0xa2a4u,jp?0x5cu:0x5au,jp?0x2563eb52u:0xa7a8cffdu) ||
           !gr_glyph_hash(b,jp?0xa407u:0xa283u,14,0x5adb6e1au)) return false;
        uint16_t dest=jp?0x2f2cu:0x2f09u;
        for(unsigned j=0;j<24;j++) if(!rd(b,0x208eu+j,&v) || !rd(b,dest+j,&v)) return false;
        *t=(TheronV1NativeLoadedTia){.src=0x208e,.dst=dest,.mode=3,.len=24,
             .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
        memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
    }
    if(c && c->pc==sub+16u) {
        if(!t || t->active || (ratio!=3u && ratio!=12u) ||
           !pose_postnested_frame(b,c,jp,far,0) ||
           !bytes(b,sub+16u,(const uint8_t[]){0x73,0x8a,0x20,(uint8_t)data,
                 (uint8_t)(data>>8),0x02,0x00,0x80,0x1f},9)) return false;
        uint8_t v;
        for(unsigned j=0;j<2;j++)
            if(!rd(b,0x208au+j,&v) || !rd(b,data+j,&v)) return false;
        *t=(TheronV1NativeLoadedTia){.src=0x208a,.dst=data,.mode=2,.len=2,
            .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
        memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
    }
    if(c && c->pc==empty) {
        uint16_t dest=jp?0x2f2cu:0x2f09u, jump=jp?0x59a3u:0x59a5u;
        if(!t || t->active || (ratio!=3u && ratio!=12u) || !pose_bitmap_finish_frame(b,c,jp,far) ||
           !bytes(b,empty,(const uint8_t[]){0x73,(uint8_t)dest,(uint8_t)(dest>>8),
             0xa7,0x20,0x15,0x00,0xa9,0x06,0x4c,(uint8_t)jump,(uint8_t)(jump>>8)},12))
            return false;
        uint8_t v;
        for(unsigned j=0;j<21;j++) if(!rd(b,dest+j,&v) || !rd(b,0x20a7u+j,&v)) return false;
        *t=(TheronV1NativeLoadedTia){.src=dest,.dst=0x20a7u,.mode=3,.len=21,
            .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
        memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
    }
    if(c && c->pc==banked) {
        if(!t || t->active || (ratio!=3u && ratio!=12u) || !pose_banked_frame(b,c,jp,far) ||
           !bytes(b,banked,(const uint8_t[]){0x73,0xa7,0x20,(uint8_t)dst,
               (uint8_t)(dst>>8),0x15,0x00,0x20,jp?0x81:0x83,0x59},10)) return false;
        uint8_t v;
        for(unsigned j=0;j<21;j++) if(!rd(b,src+j,&v) || !rd(b,dst+j,&v)) return false;
        *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,.len=21,
            .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
        memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
    }
    if (!t || t->active || !b || !b->bound || !c || !far ||
        far->phase!=2 || far->caller!=0xc2d5u || c->pc!=draw+26u ||
        (c->p&0x28u) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a ||
        (ratio!=3u && ratio!=12u) || c->sp!=(uint8_t)(far->entry_sp-7u) ||
        !word(b,pose_stack(c->sp,1),jp?0x4577u:0x457du) ||
        !word(b,pose_stack(c->sp,3),target+49u) ||
        !word(b,pose_stack(c->sp,5),jp?0x4621u:0x4627u) ||
        !pose_saved_bank(b,c->sp,7) || !word(b,pose_stack(c->sp,8),0xc2d9u) ||
        !bytes(b,draw+26u,(const uint8_t[]){0x73,jp?0xf4:0xf5,0x2d,0x36,0x20,0x02,0x00,
            0x20,jp?0xe4:0xe6,0x5b},10)) return false;
    uint8_t v;
    for (unsigned j=0;j<2;j++)
        if (!rd(b,(uint16_t)((jp?0x2df4u:0x2df5u)+j),&v)) return false;
    *t=(TheronV1NativeLoadedTia){.src=jp?0x2df4u:0x2df5u,.dst=0x2036u,
        .mode=3,.len=2,.ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
    memcpy(t->mpr,b->mpr,sizeof t->mpr);
    return true;
}
/* Bounded draw prologue and the inline trampoline's register restore.
 * The following draw service is deliberately handed off after its JSR. */
/* The selected bitmap body also serves the pose draw, with its own
 * saved pointer and far frame. Execute one source-qualified instruction. */
static bool pose_bitmap_body_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t base=jp?0xb92au:0xb9adu, rect=jp?0xb8c3u:0xb946u,
        inner=jp?0x5cbau:0x5cbcu, draw=jp?0xdbfau:0xdc0du,
        target=jp?0xd8ecu:0xd8ffu;
    unsigned off=(uint16_t)(cpu->pc-base), ro=(uint16_t)(cpu->pc-rect);
    bool in_rect=ro<28u;
    if(off>=28u && !in_rect) return false;
    static const uint8_t body_tail[]={0x86,0xb7,0x84,0xbb,0xa0,0x03,0xb1,0x01,
      0x85,0xba,0xc8,0xb1,0x01,0xf0,0x4c,0x85,0xb9,0xc8,0xb1,0x01,
      0xf0,0x45,0x85,0xb8,0xc8,0x20};
    static const uint8_t rect_tail[]={0xa5,0x07,0x0a,0x0a,0x0a,0x85,0xb6,0xaa,0xbd};
    uint8_t anchor=(uint8_t)(far->entry_sp-13u), bank;
    unsigned depth=in_rect?2u:0u;
    if(cpu->sp!=(uint8_t)(anchor-depth) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
       b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u) ||
       !word(b,pose_stack(anchor,5),draw+48u) ||
       !word(b,pose_stack(anchor,7),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(anchor,9),target+49u) ||
       !word(b,pose_stack(anchor,11),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,anchor,13) || !word(b,pose_stack(anchor,14),0xc2d9u) ||
       !word(b,0x2001u,inner+11u) || !word(b,0x2003u,base) ||
       (in_rect && !word(b,pose_stack(cpu->sp,1),base+27u)) ||
       !bytes(b,base,body_tail,sizeof body_tail) ||
       !bytes(b,base+26u,(const uint8_t[]){(uint8_t)rect,(uint8_t)(rect>>8)},2) ||
       !bytes(b,rect,rect_tail,sizeof rect_tail)) return false;
    const uint8_t rect_rest[]={jp?0x42:0x48,0x48,0x64,0xb3,0x0a,0x26,0xb3,
      0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x0a,0x26,0xb3,0x85,0xb2,0x60};
    if(!bytes(b,rect+9u,rect_rest,sizeof rect_rest)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    if(in_rect) switch(ro) {
    case 0: if(!rd(b,0x2007,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: case 3: case 4: case 13: case 16: case 19: case 22:
      c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
    case 5: if(!wr(b,0x20b6,c.a)) return false; c.pc+=2; n=4; break;
    case 7: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 8: if(!rd(b,(uint16_t)((jp?0x4842u:0x4848u)+c.x),&c.a)) return false;
      nz(&c,c.a); c.pc+=3; n=5; break;
    case 11: if(!wr(b,0x20b3,0)) return false; c.pc+=2; n=4; break;
    case 14: case 17: case 20: case 23:
      if(!rd(b,0x20b3,&v)) return false;
      lo=(uint8_t)((v<<1)|(c.p&1u)); c.p=(uint8_t)((c.p&~1u)|(v>>7)); nz(&c,lo);
      if(!wr(b,0x20b3,lo)) return false;
      c.pc+=2; n=6; break;
    case 25: if(!wr(b,0x20b2,c.a)) return false; c.pc+=2; n=4; break;
    case 27: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=base+27u) return false;
      c.pc=base+28u; n=7; break;
    default: return false;
    } else switch(off) {
    case 0: case 2: if(!wr(b,off==0?0x20b7:0x20bb,off==0?c.x:c.y)) return false;
      c.pc+=2; n=4; break;
    case 4: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
    case 6: case 11: case 18:
      if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
         !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
      nz(&c,c.a); c.pc+=2; n=7; break;
    case 8: case 15: case 22:
      if(!wr(b,off==8?0x20ba:off==15?0x20b9:0x20b8,c.a)) return false;
      c.pc+=2; n=4; break;
    case 10: case 17: case 24: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 13: case 20:
      if(c.p&2u) { c.pc=(uint16_t)(c.pc+2u+(off==13?0x4cu:0x45u)); n=4; }
      else { c.pc+=2; n=2; } break;
    case 25: {
      uint16_t raw=base+27u;
      if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
      c.pc=rect; n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The bitmap inline helper consumes the JSR return and its caller's
 * inline descriptor pointer, then saves the previous zero-page pointer.
 * The outer pose draw frame is unchanged at its original stack address. */
static bool pose_bitmap_helper_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t helper=jp?0x5981u:0x5983u, surface=jp?0xb920u:0xb9a3u,
        inner=jp?0x5cbau:0x5cbcu, draw=jp?0xdbfau:0xdc0du,
        target=jp?0xd8ecu:0xd8ffu;
    unsigned off=(uint16_t)(cpu->pc-helper), depth;
    switch(off) {
    case 0: depth=15; break;
    case 1: depth=14; break;
    case 2: case 3: case 5: case 6: case 8: case 10: case 12: case 14:
    case 22: case 24: case 26: case 27: case 28: case 30: case 31:
        depth=13; break;
    case 21: depth=12; break;
    case 15: case 17: depth=12; break;
    case 18: case 20: depth=11; break;
    default: return false;
    }
    static const uint8_t code[]={0xfa,0x7a,0xe8,0xd0,0x01,0xc8,0x86,0x03,0x84,0x04,
      0xa6,0x01,0xa4,0x02,0x68,0x85,0x01,0x68,0x85,0x02,0x5a,0xda,
      0xa0,0x01,0xb1,0x01,0xaa,0xc8,0xb1,0x01,0xa8,0x6c,0x03,0x20};
    uint8_t anchor=(uint8_t)(far->entry_sp-9u), bank;
    uint16_t render=jp?0x5e93u:0x5e60u, sub=jp?0x5c73u:0x5c75u;
    bool renderer=word(b,pose_stack(anchor,(unsigned)-1),sub+65u) ||
        (off>=20u && word(b,0x2001u,sub+65u));
    if(renderer) depth-=2u;
    if(cpu->sp!=(uint8_t)(far->entry_sp-depth) || b->mpr[1]!=0xf8 ||
       b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) ||
       b->mpr[5]!=(uint8_t)(bank+8u) ||
       !word(b,pose_stack(anchor,1),draw+48u) ||
       !word(b,pose_stack(anchor,3),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(anchor,5),target+49u) ||
       !word(b,pose_stack(anchor,7),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,anchor,9) || !word(b,pose_stack(anchor,10),0xc2d9u) ||
       !bytes(b,helper,code,sizeof code) ||
       !bytes(b,renderer?render:surface+7u,
           (const uint8_t[]){0x20,(uint8_t)helper,0x59},3)) return false;
    uint16_t raw=renderer?render+2u:surface+9u;
    uint16_t parent=renderer?sub+65u:inner+11u;
    if(off==0 && (!word(b,pose_stack(cpu->sp,1),raw) ||
                  !word(b,pose_stack(cpu->sp,3),parent))) return false;
    if(off==1 && !word(b,pose_stack(cpu->sp,2),parent)) return false;
    if(off>=2 && off<=14 && !word(b,pose_stack(cpu->sp,1),parent)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi;
    switch(off) {
    case 0: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 1: if(!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
    case 2: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 3: c.pc+=(c.p&2u)?2u:3u; n=(c.p&2u)?2u:4u; break;
    case 5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 6: case 8: if(!wr(b,off==6?0x2003:0x2004,off==6?c.x:c.y)) return false;
      c.pc+=2; n=4; break;
    case 10: case 12: if(!rd(b,off==10?0x2001:0x2002,off==10?&c.x:&c.y)) return false;
      nz(&c,off==10?c.x:c.y); c.pc+=2; n=4; break;
    case 14: case 17: if(!pop(b,&c,&c.a)) return false;
      nz(&c,c.a); ++c.pc; n=4; break;
    case 15: case 18: if(!wr(b,off==15?0x2001:0x2002,c.a)) return false;
      c.pc+=2; n=4; break;
    case 20: case 21: if(!push(b,&c,off==20?c.y:c.x)) return false;
      ++c.pc; n=3; break;
    case 22: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 24: case 28:
      if(!rd(b,0x2001,&lo) || !rd(b,0x2002,&hi) ||
         !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
      nz(&c,c.a); c.pc+=2; n=7; break;
    case 26: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 27: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 30: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 31:
      if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi) ||
         (uint16_t)(lo|((unsigned)hi<<8))!=(renderer?render+3u:surface+10u)) return false;
      c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected bitmap's type-four branch calls $52FC/$5301. Its
 * shared $51C5/$51CA helper saves A/X before calling the tile builder.
 * Stop at that builder with every source JSR and register save live. */
static bool pose_bitmap_type_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t type=jp?0x52fcu:0x5301u, helper=jp?0x51c5u:0x51cau,
        sub=jp?0x5c73u:0x5c75u, draw=jp?0xdbfau:0xdc0du,
        target=jp?0xd8ecu:0xd8ffu, builder=jp?0x5142u:0x5147u;
    unsigned off=(uint16_t)(cpu->pc-type), h=(uint16_t)(cpu->pc-helper);
    if(off!=0u && off!=2u && h!=0u && h!=1u && h!=2u) return false;
    unsigned depth=off==0u || off==2u ? 2u : h==0u ? 4u : h==1u ? 5u : 6u;
    uint8_t d=(uint8_t)(far->entry_sp-9u), bank;
    if(cpu->sp!=(uint8_t)(d-depth) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
       b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u) ||
       !word(b,pose_stack(d,1),draw+48u) ||
       !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(d,5),target+49u) ||
       !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
       !word(b,pose_stack(d-2u,1),sub+12u) ||
       (depth>=4u && !word(b,pose_stack(d-4u,1),type+4u)) ||
       !bytes(b,sub+6u,(const uint8_t[]){0xc9,0x40,0xd0,0x0f,0x20,
           (uint8_t)type,(uint8_t)(type>>8)},7) ||
       !bytes(b,type,(const uint8_t[]){0xa9,0x03,0x20,(uint8_t)helper,
           (uint8_t)(helper>>8),0x29,0xc0,0x0a,0x2a,0x2a,0x60},11) ||
       !bytes(b,helper,(const uint8_t[]){0x48,0xda,0x20,(uint8_t)builder,0x51,
           0xfa,0x7a,0xb1,0x3a,0x60},10)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n;
    if(off==0u) { c.a=3; nz(&c,c.a); c.pc+=2; n=2; }
    else if(off==2u || h==2u) {
        uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=off==2u?helper:builder; n=7;
    } else if(h==0u) {
        if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3;
    } else {
        if(!push(b,&c,c.x)) return false;
        ++c.pc; n=3;
    }
    *cpu=c; *cycles=n; return true;
}

/* Resume the bitmap's builder after the product. The mapper changes
 * MPR3 before the helper reads its indirect result, then the type wrapper
 * restores the bitmap caller. Each JSR and register pull remains live. */
static bool pose_bitmap_product_tail_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t builder=jp?0x5142u:0x5147u, helper=jp?0x51c5u:0x51cau,
        type=jp?0x52fcu:0x5301u, mapper=jp?0x44e7u:0x44edu,
        sub=jp?0x5c73u:0x5c75u, draw=jp?0xdbfau:0xdc0du,
        target=jp?0xd8ecu:0xd8ffu, lo_table=jp?0x69f3u:0x69c7u,
        hi_table=jp?0x6a03u:0x69d7u, bank_table=jp?0x6a13u:0x69e7u;
    unsigned o=(uint16_t)(cpu->pc-builder), m=(uint16_t)(cpu->pc-mapper),
        h=(uint16_t)(cpu->pc-helper), t=(uint16_t)(cpu->pc-type);
    bool build=o==30u || o==31u || o==34u || o==35u || o==37u ||
        o==39u || o==42u || o==44u || o==46u || o==49u || o==51u || o==54u;
    bool map=m==0u || m==1u || m==2u || m==3u || m==5u || m==7u || m==8u || m==9u;
    bool help=h==5u || h==6u || h==7u || h==9u;
    bool typed=t==5u || t==7u || t==8u || t==9u || t==10u;
    if(!build && !map && !help && !typed) return false;
    unsigned depth=build?(o==30u?9u:8u):
        map?(m==0u || m==9u?10u:m==1u || m==8u?11u:12u):
        help?(h==5u?6u:h==6u?5u:4u):2u;
    uint8_t d=(uint8_t)(far->entry_sp-9u), bank;
    if(cpu->sp!=(uint8_t)(d-depth) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
       b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u) ||
       !word(b,pose_stack(d,1),draw+48u) ||
       !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(d,5),target+49u) ||
       !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
       !word(b,pose_stack(d-2u,1),sub+12u) ||
       (!typed && !word(b,pose_stack(d-4u,1),type+4u)) ||
       ((build || map) && !word(b,pose_stack(d-8u,1),helper+4u)) ||
       (map && !word(b,pose_stack(d-10u,1),builder+53u)) ||
       !bytes(b,builder+30u,(const uint8_t[]){0xfa,0xbd,(uint8_t)lo_table,
          (uint8_t)(lo_table>>8),0x18,0x65,0x1a,0x85,0x3a,0xbd,
          (uint8_t)hi_table,(uint8_t)(hi_table>>8),0x65,0x1b,0x85,0x3b,
          0xbd,(uint8_t)bank_table,(uint8_t)(bank_table>>8),0x85,0x3c,
          0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0x60},25) ||
       !bytes(b,helper+5u,(const uint8_t[]){0xfa,0x7a,0xb1,0x3a,0x60},5) ||
       !bytes(b,type+5u,(const uint8_t[]){0x29,0xc0,0x0a,0x2a,0x2a,0x60},6) ||
       !bytes(b,mapper,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60},10))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    if(build) switch(o) {
    case 30: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
    case 31: case 39: case 46:
        if(!rd(b,(uint16_t)((o==31u?lo_table:o==39u?hi_table:bank_table)+c.x),&c.a))
            return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 34: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 35: case 42:
        if(!rd(b,o==35u?0x201a:0x201b,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 37: case 44: case 49:
        if(!wr(b,o==37u?0x203a:o==44u?0x203b:0x203c,c.a)) return false;
        c.pc+=2; n=4; break;
    case 51: { uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=mapper; n=7; break; }
    case 54: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=helper+4u) return false;
        c.pc=helper+5u; n=7; break;
    default: return false;
    } else if(map) switch(m) {
    case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=builder+53u) return false;
        c.pc=builder+54u; n=7; break;
    default: return false;
    } else if(help) switch(h) {
    case 5: case 6: if(!pop(b,&c,h==5u?&c.x:&c.y)) return false;
        nz(&c,h==5u?c.x:c.y); ++c.pc; n=4; break;
    case 7: if(!rd(b,0x203a,&lo) || !rd(b,0x203b,&hi) ||
        !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=type+4u) return false;
        c.pc=type+5u; n=7; break;
    default: return false;
    } else switch(t) {
    case 5: c.a&=0xc0u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 7: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 8: case 9: {
        uint8_t carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(c.a>>7));
        c.a=(uint8_t)((c.a<<1)|carry); nz(&c,c.a); ++c.pc; n=2; break; }
    case 10: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=sub+12u) return false;
        c.pc=sub+13u; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The tile builder reached from the bitmap type-four helper has
 * its own JSR frame. Execute its type lookup and mapper before handing
 * off to the builder's indexed table reads. */
static bool pose_bitmap_builder_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t builder=jp?0x5142u:0x5147u, leaf=jp?0x510cu:0x5111u,
        helper=jp?0x51c5u:0x51cau, type=jp?0x52fcu:0x5301u,
        mapper=jp?0x44e7u:0x44edu, sub=jp?0x5c73u:0x5c75u,
        draw=jp?0xdbfau:0xdc0du, target=jp?0xd8ecu:0xd8ffu;
    unsigned o=(uint16_t)(cpu->pc-builder), l=(uint16_t)(cpu->pc-leaf),
        m=(uint16_t)(cpu->pc-mapper);
    bool at_builder=o==0u || o==3u || o==4u || o==6u || o==9u ||
        o==10u || o==13u || o==15u || o==17u || o==19u ||
        o==21u || o==23u || o==25u || o==27u;
    bool at_leaf=l==0u || l==2u || l==4u || l==5u || l==6u;
    bool at_map=m==0u || m==1u || m==2u || m==3u || m==5u ||
        m==7u || m==8u || m==9u;
    if(!at_builder && !at_leaf && !at_map) return false;
    unsigned depth=at_builder?(o>=10u?9u:8u):at_leaf?10u:
        m==0u || m==9u?10u:m==1u || m==8u?11u:12u;
    uint8_t d=(uint8_t)(far->entry_sp-9u), bank;
    if(cpu->sp!=(uint8_t)(d-depth) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
       b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u) ||
       !word(b,pose_stack(d,1),draw+48u) ||
       !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(d,5),target+49u) ||
       !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
       !word(b,pose_stack(d-2u,1),sub+12u) ||
       !word(b,pose_stack(d-4u,1),type+4u) ||
       !word(b,pose_stack(d-8u,1),helper+4u) ||
       ((at_leaf || at_map) && !word(b,pose_stack(d-10u,1),
            at_leaf?builder+2u:builder+8u)) ||
       !bytes(b,builder,(const uint8_t[]){0x20,(uint8_t)leaf,0x51,0xaa,0xa9,0x0c,
          0x20,(uint8_t)mapper,0x44},9) ||
       !bytes(b,builder+9u,(const uint8_t[]){0xda,0xbd,jp?0xe3:0xb7,0x69,
          0x85,0x16,0x64,0x17,0xa5,0x36,0x85,0x14,0xa5,0x37,0x29,0x03,
          0x85,0x15,0x20,jp?0xb9:0xbb,0x59},21) ||
       !bytes(b,leaf,(const uint8_t[]){0xa5,0x37,0x29,0x3c,0x4a,0x4a,0x60},7) ||
       !bytes(b,mapper,(const uint8_t[]){0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60},10))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    if(at_builder) switch(o) {
    case 0: case 6: {
        uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=o==0u?leaf:mapper; n=7; break; }
    case 3: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 4: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 9: if(!push(b,&c,c.x)) return false;
        ++c.pc; n=3; break;
    case 10: {
        uint16_t base=jp?0x69e3u:0x69b7u;
        if(!rd(b,(uint16_t)(base+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 13: case 15: case 19: case 25:
        if(!wr(b,(uint16_t)(0x2000u+(o==13u?0x16u:o==15u?0x17u:o==19u?0x14u:0x15u)),
                  o==15u?0u:c.a)) return false;
        c.pc+=2; n=4; break;
    case 17: case 21:
        if(!rd(b,o==17u?0x2036u:0x2037u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 23: c.a&=3u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 27: {
        uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0x59b9u:0x59bbu; n=7; break;
    }
    default: return false;
    } else if(at_leaf) switch(l) {
    case 0: if(!rd(b,0x2037,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 2: c.a&=0x3c; nz(&c,c.a); c.pc+=2; n=2; break;
    case 4: case 5: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 6: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=builder+2u) return false;
        c.pc=builder+3u; n=7; break;
    default: return false;
    } else switch(m) {
    case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=builder+8u) return false;
        c.pc=builder+9u; n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $5C73's first nested call and its mapper. The draw's JSR frame
 * remains live beneath both calls. The banked transfer is a handoff. */
static bool pose_draw_sub_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t draw=jp?0xdbfau:0xdc0du, sub=jp?0x5c73u:0x5c75u;
    uint16_t inner=jp?0x5cbau:0x5cbcu, mapper=jp?0x44fbu:0x4501u;
    uint16_t transfer=jp?0xb920u:0xb9a3u, target=jp?0xd8ecu:0xd8ffu;
    unsigned off=(uint16_t)(cpu->pc-inner), mo=(uint16_t)(cpu->pc-mapper);
    unsigned d=0;
    /* The bitmap inline exit returns to the second JSR in $5C73/$5C75.
     * Keep its distinct caller frame through the wrapper's nested JSR. */
    uint16_t wrap=jp?0x5be4u:0x5be6u;
    if(cpu->pc==sub+3u || cpu->pc==wrap) {
        uint8_t d=(uint8_t)(far->entry_sp-9u), bank;
        bool at_wrap=cpu->pc==wrap;
        if(cpu->sp!=(uint8_t)(d-(at_wrap?2u:0u)) ||
           b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a ||
           !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u) ||
           (at_wrap && !word(b,pose_stack(cpu->sp,1),sub+5u)) ||
           !word(b,pose_stack(d,1),draw+48u) ||
           !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
           !word(b,pose_stack(d,5),target+49u) ||
           !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
           !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
           !bytes(b,sub+3u,(const uint8_t[]){0x20,(uint8_t)wrap,0x5b},3) ||
           !bytes(b,wrap,(const uint8_t[]){0x20,jp?0xc6:0xc8,0x5b,0xc9,0xff,0xd0,0x01,0x60},8))
            return false;
        TheronV1ColdCpu c=*cpu;
        uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=at_wrap?(jp?0x5bc6u:0x5bc8u):wrap;
        *cpu=c; *cycles=7; return true;
    }
    if (cpu->pc==(jp?0x5d9cu:0x5d9eu)) {
        uint8_t d=(uint8_t)(far->entry_sp-9u),bank;
        if (cpu->sp!=(uint8_t)(d-2u) || !rd(b,0x2000,&bank) ||
            b->mpr[5]!=(uint8_t)(bank+8u) ||
            !word(b,pose_stack(cpu->sp,1),(jp?0x5c73u:0x5c75u)+15u) ||
            !word(b,pose_stack(d,1),draw+48u) ||
            !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
            !word(b,pose_stack(d,5),target+49u) ||
            !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
            !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
            !bytes(b,cpu->pc,(const uint8_t[]){0x60},1)) return false;
        TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
        *cpu=c; *cycles=7; return true;
    }
    /* The matching bitmap type calls the inline far gateway. Execute
     * both real JSRs and leave the gateway its unmodified source frame. */
    uint16_t ground=jp?0x5d97u:0x5d99u, gateway=jp?0x45ddu:0x45e3u;
    if(cpu->pc==sub+13u || cpu->pc==ground) {
        bool nested=cpu->pc==ground;
        uint8_t d=(uint8_t)(far->entry_sp-9u), bank;
        if(cpu->sp!=(uint8_t)(d-(nested?2u:0u)) ||
           b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a ||
           !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u) ||
           (nested && !word(b,pose_stack(cpu->sp,1),sub+15u)) ||
           !word(b,pose_stack(d,1),draw+48u) ||
           !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
           !word(b,pose_stack(d,5),target+49u) ||
           !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
           !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
           !bytes(b,sub+13u,(const uint8_t[]){0x20,(uint8_t)ground,0x5d,
               0x73,0x8a,0x20,jp?0xb7:0xb9,0x5c,0x02,0x00},10) ||
           !bytes(b,ground,(const uint8_t[]){0x20,(uint8_t)gateway,0x45,0xb3,0xdd,0x60},6))
            return false;
        TheronV1ColdCpu c=*cpu; uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=nested?gateway:ground; *cpu=c; *cycles=7; return true;
    }
    /* The lookup returns to the bitmap's caller, which compares its
     * result before selecting the next source call. */
    unsigned after=(uint16_t)(cpu->pc-sub);
    if(after==6u || after==8u || after==10u) {
        uint8_t bank;
        if(cpu->sp!=(uint8_t)(far->entry_sp-9u) ||
           b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a ||
           !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u) ||
           !word(b,pose_stack(cpu->sp,1),draw+48u) ||
           !word(b,pose_stack(cpu->sp,3),jp?0x4577u:0x457du) ||
           !word(b,pose_stack(cpu->sp,5),target+49u) ||
           !word(b,pose_stack(cpu->sp,7),jp?0x4621u:0x4627u) ||
           !pose_saved_bank(b,cpu->sp,9) || !word(b,pose_stack(cpu->sp,10),0xc2d9u) ||
           !bytes(b,sub+6u,(const uint8_t[]){0xc9,0x40,0xd0,0x0f,0x20,
             jp?0xfc:0x01,jp?0x52:0x53},7)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        if(after==6u) { cmp(&c,c.a,0x40); c.pc+=2; n=2; }
        else if(after==8u) {
            if(!(c.p&2u)) { c.pc=sub+25u; n=4; }
            else { c.pc+=2; n=2; }
        } else {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=jp?0x52fcu:0x5301u; n=7;
        }
        *cpu=c; *cycles=n; return true;
    }
    bool entry=cpu->pc==sub;
    bool body=off==0 || off==2 || off==4 || off==6 || off==9;
    bool map=mo==0 || mo==1 || mo==2 || mo==3 || mo==5 || mo==7 || mo==8 || mo==9;
    if(cpu->pc==transfer+7u) {
        if(!pose_banked_frame(b,cpu,jp,far) ||
           !bytes(b,transfer+7u,(const uint8_t[]){0x20,jp?0x81:0x83,0x59},3)) return false;
        TheronV1ColdCpu c=*cpu; uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0x5981u:0x5983u; *cpu=c; *cycles=7; return true;
    }
    uint16_t helper=jp?0x5981u:0x5983u;
    if(cpu->pc>=helper && cpu->pc<helper+34u)
        return pose_bitmap_helper_step(b,cpu,jp,far,cycles);
    if(!entry && !body && !map) return false;
    if(body) d=2;
    if(map) d=4+(mo==1 || mo==8?1u:mo==2 || mo==3 || mo==5 || mo==7?2u:0u);
    if(cpu->sp!=(uint8_t)(far->entry_sp-9u-d) ||
       (map && !word(b,pose_stack(cpu->sp,d-3u),inner+8u)) ||
       (body && !word(b,pose_stack(cpu->sp,1),sub+2u)) ||
       !word(b,pose_stack(cpu->sp,d+1u),draw+48u) ||
       !word(b,pose_stack(cpu->sp,d+3u),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(cpu->sp,d+5u),target+49u) ||
       !word(b,pose_stack(cpu->sp,d+7u),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,cpu->sp,d+9u) || !word(b,pose_stack(cpu->sp,d+10u),0xc2d9u) ||
       !bytes(b,sub,(const uint8_t[]){0x20,(uint8_t)inner,0x5c,0x20,
           jp?0xe4:0xe6,0x5b},6) ||
       !bytes(b,inner,(const uint8_t[]){0xa0,0x0c,0x84,0x07,0xa9,0x08,0x20,
           (uint8_t)mapper,0x44+(jp?0:1),0x20,(uint8_t)transfer,(uint8_t)(transfer>>8)},12) ||
       !bytes(b,mapper,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60},10))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    if(entry) {
        if(!push(b,&c,(uint8_t)((sub+2u)>>8)) || !push(b,&c,(uint8_t)(sub+2u))) return false;
        c.pc=inner; n=7;
    } else if(body) {
        switch(off) {
        case 0: c.y=12; nz(&c,c.y); c.pc+=2; n=2; break;
        case 2: if(!wr(b,0x2007,c.y)) return false; c.pc+=2; n=4; break;
        case 4: c.a=8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 6: case 9: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=off==6?mapper:transfer; n=7; break;
        }
        default: return false;
        }
    } else {
        switch(mo) {
        case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
        case 1: if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
        case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
            c.pc+=2; n=5; break;
        case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
        case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
        case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
            (uint16_t)(lo|((unsigned)hi<<8))!=inner+8u) return false;
            c.pc=inner+9u; n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

/* The empty bitmap jumps into the shared inline-exit helper. It computes
 * the continuation from the live zero-page pointer and restores its caller's
 * pointer before the indirect JMP. Keep the saved pose frame in place. */
static bool pose_bitmap_inline_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t helper=jp?0x59a3u:0x59a5u, inner=jp?0x5cbau:0x5cbcu,
        sub=jp?0x5c73u:0x5c75u, draw=jp?0xdbfau:0xdc0du,
        target=jp?0xd8ecu:0xd8ffu, bitmap=jp?0xb92au:0xb9adu;
    unsigned off=(uint16_t)(cpu->pc-helper);
    bool ret=cpu->pc==inner+17u;
    if(!ret && off!=0 && off!=1 && off!=3 && off!=5 && off!=7 &&
       off!=9 && off!=11 && off!=13 && off!=14 && off!=16 &&
       off!=17 && off!=19) return false;
    unsigned popped=ret?2u:off>=17u?2u:off>=14u?1u:0u;
    uint8_t anchor=(uint8_t)(far->entry_sp-13u),bank;
    if(cpu->sp!=(uint8_t)(anchor+popped) || b->mpr[1]!=0xf8 ||
       b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) ||
       b->mpr[5]!=(uint8_t)(bank+8u) || b->mpr[5]<0x68 || b->mpr[5]>0x87 ||
       !word(b,pose_stack(anchor,3),sub+2u) ||
       !word(b,pose_stack(anchor,5),draw+48u) ||
       !word(b,pose_stack(anchor,7),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(anchor,9),target+49u) ||
       !word(b,pose_stack(anchor,11),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,anchor,13) || !word(b,pose_stack(anchor,14),0xc2d9u) ||
       !bytes(b,helper,(const uint8_t[]){0x18,0x65,0x01,0x85,0x03,0x90,0x02,
          0xe6,0x02,0xa5,0x02,0x85,0x04,0x68,0x85,0x01,0x68,0x85,0x02,
          0x6c,0x03,0x20},22) || !bytes(b,inner+17u,(const uint8_t[]){0x60},1))
        return false;
    if(off==0 && (!word(b,0x2001u,inner+11u) || !word(b,0x2003u,bitmap)))
        return false;
    if((off==19u || ret) && !word(b,0x2003u,inner+17u)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    if(ret) {
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=sub+2u) return false;
        c.pc=sub+3u; n=7;
    } else switch(off) {
    case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 1: if(!rd(b,0x2001,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 3: if(!wr(b,0x2003,c.a)) return false; c.pc+=2; n=4; break;
    case 5: if(!(c.p&1u)) { c.pc+=4; n=4; } else { c.pc+=2; n=2; } break;
    case 7: if(!rd(b,0x2002,&v)) return false; ++v; nz(&c,v);
        if(!wr(b,0x2002,v)) return false;
        c.pc+=2; n=6; break;
    case 9: if(!rd(b,0x2002,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 11: if(!wr(b,0x2004,c.a)) return false; c.pc+=2; n=4; break;
    case 13: case 16: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 14: case 17: if(!wr(b,off==14?0x2001:0x2002,c.a)) return false;
        c.pc+=2; n=4; break;
    case 19: if(!rd(b,0x2003,&lo) || !rd(b,0x2004,&hi)) return false;
        c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* The selected bitmap calls the shared renderer with an inline pointer.
 * Its helper preserves the previous pointer on the stack, then resumes
 * at the first TMA. The mapper changes MPR5 before the glyph JSR. */
static inline bool pose_glyph_loop_execute(
 TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u)) return false;
 uint16_t base=jp?0xa421:0xa2a4, helper=jp?0xa407:0xa283;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
 if(c.pc>=helper && c.pc<helper+14u) {
  unsigned d=c.pc-helper;
  if(c.sp!=(uint8_t)(entry_sp-2u) || !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-1u)),(uint16_t)(base+0x43u))) return false;
  switch(d) {
  case 0: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 1: case 7:
   if(!theron_v1_scene_cold_bus_read(b,d==1?0x2097:0x2098,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 3: case 9:
   if(!theron_v1_scene_cold_bus_read(b,d==3?0x2093:0x2094,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 5: case 11:
   if(!theron_v1_scene_cold_bus_write(b,d==5?0x2093:0x2094,c.a)) return false;
   c.pc+=2; n=4; break;
  case 13:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=entry_sp || c.pc<base || c.pc>base+(jp?0x5bu:0x59u)) return false;
  unsigned d=c.pc-base;
  switch(d) {
  case 0: case 1: case 2: gr_shift(&c,false); ++c.pc; n=2; break;
  case 3: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 4: case 9: case 0x26: {
   uint16_t addr=(uint16_t)((jp?0x4842u:0x4848u)+c.x+
                  (d==4?2u:d==9?3u:0u));
   if(!theron_v1_scene_cold_bus_read(b,addr,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=3; n=5; break;
  }
  case 7: case 12: case 0x1a: case 0x20: case 0x24: case 0x37:
  case 0x4b: case 0x51: case 0x55:
   v=d==7?0x93:d==12?0x94:d==0x1a?0x93:d==0x20?0x94:
     d==0x24?0x9f:d==0x37?0x97:d==0x4b?0x9d:d==0x51?0x9e:0xa0;
   if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|v),c.a)) return false;
   c.pc+=2; n=4; break;
  case 0x0e: case 0x1c: case 0x39: /* $9D, $97, $9E */
  case 0x47: case 0x4d: {
   v=d==0x0e||d==0x47?0x9d:d==0x1c?0x97:0x9e;
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|v),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  }
  case 0x10: case 0x49: case 0x4f:
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+d+1u),&v)) return false;
   c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x12: case 0x29:
   if(!theron_v1_scene_cold_bus_write(b,d==0x12?0x2097:0x2098,0)) return false;
   c.pc+=2; n=4; break;
  case 0x14: gr_shift(&c,false); ++c.pc; n=2; break;
  case 0x2b: case 0x2e: case 0x31: case 0x34:
   gr_shift(&c,false); ++c.pc; n=2; break;
  case 0x15: case 0x2c: case 0x2f: case 0x32: case 0x35: {
   uint16_t a=d==0x15?0x2097:0x2098;
   if(!theron_v1_scene_cold_bus_read(b,a,&v)) return false;
   uint8_t r=(uint8_t)((v<<1)|(c.p&1u));
   if(!theron_v1_scene_cold_bus_write(b,a,r)) return false;
   c.p=(uint8_t)((c.p&~1u)|(v>>7)); gr_nz(&c,r); c.pc+=2; n=6; break;
  }
  case 0x17: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x18: case 0x1e:
   if(!theron_v1_scene_cold_bus_read(b,d==0x18?0x2093:0x2094,&v)) return false;
   gr_adc(&c,v); c.pc+=2; n=4; break;
  case 0x22: c.a=0x35; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x3b: case 0x3c: case 0x3d:
   gr_shift(&c,true); ++c.pc; n=2; break;
  case 0x3e: c.pc+=(c.p&2u)?9u:2u; n=(c.p&2u)?4u:2u; break;
  case 0x40: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x41: if(!gr_jsr(b,&c,helper)) return false; n=7; break;
  case 0x44: --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 0x45: c.pc=(uint16_t)(c.pc+((c.p&2u)?2:-4)); n=(c.p&2u)?2u:4u; break;
  case 0x53: c.a=6; gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x57: /* STZ $A3 */
   if(!theron_v1_scene_cold_bus_write(b,0x20a3,0)) return false;
   c.pc+=2; n=4; break;
  case 0x59:
   if(!jp) goto ret;
   c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x5b:
   if(!jp) return false;
   goto ret;
  default: return false;
  }
  goto done;
 ret:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 }
 done: *cpu=c; *cycles=n; return true;
}


/* The glyph's RTS has consumed the renderer JSR. The selected pose
 * wrapper still owns the saved MPRs and the far-call frame. */


static bool pose_nested_glyph_frame(TheronV1SceneColdMappedBus *b,bool jp,
 uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 if(!far || entry_sp!=(uint8_t)(far->entry_sp-17u)) return false;
 TheronV1ColdCpu entry={0}; entry.sp=entry_sp;
 return pose_glyph_frame(b,&entry,jp,far,0,true) &&
  gr_word(b,pose_stack(entry_sp,(unsigned)-2),jp?0xa4aau:0xa331u) &&
  gr_code(b,jp?0xa4a7u:0xa32eu,(const uint8_t[]){0x5a,0x20,jp?0x20:0x10,0xa1},4);
}
static inline bool pose_nested_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 uint16_t base=jp?0xa120u:0xa110u;
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    !pose_nested_glyph_frame(b,jp,entry_sp,far) ||
    !gr_glyph_hash(b,base,jp?22u:20u,jp?0x36254607u:0x1764d943u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned d=(uint16_t)(c.pc-base),n=0;
 unsigned extra=jp?(d==0?0u:d==1?1u:d<=15?2u:d==16?1u:0u):
                    (d==0?0u:d<=14?1u:0u);
 if(c.sp!=(uint8_t)(entry_sp-3u-extra)) return false;
 switch(d) {
 case 0:
  if(jp) {if(!gr_push(b,&c,c.x)) return false; ++c.pc; n=3; break;}
  /* fall through */
 case 1:
  if(d==1u && !jp) goto decode;
  if(!gr_push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 2: case 4: case 6: case 8: case 10: case 12:
  /* Decode only the instruction offsets shared by the two layouts. */
  goto decode;
 default: goto decode;
 }
 goto done;
decode:
 if(d==(jp?2u:1u) || d==(jp?8u:7u)) {
  if(!theron_v1_scene_cold_bus_read(b,d==(jp?2u:1u)?0x2007u:0x209fu,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4;
 } else if(d==(jp?4u:3u)) {
  c.p=(uint8_t)((c.p&~1u)|(c.a>=11u?1u:0u)); gr_nz(&c,(uint8_t)(c.a-11u));
  c.pc+=2; n=2;
 } else if(d==(jp?6u:5u) || d==(jp?10u:9u)) {
  c.pc=!(c.p&2u)?(uint16_t)(base+(jp?15u:14u)):(uint16_t)(c.pc+2u);
  n=!(c.p&2u)?4u:2u;
 } else if(d==(jp?12u:11u)) {
  if(!gr_jsr(b,&c,jp?0xa415u:0xa291u)) return false;
  n=7;
 } else if(d==(jp?15u:14u)) {
  if(!gr_pop(b,&c,&c.a)) return false;
  gr_nz(&c,c.a); ++c.pc; n=4;
 } else if(jp && d==16u) {
  if(!gr_pop(b,&c,&c.x)) return false;
  gr_nz(&c,c.x); ++c.pc; n=4;
 } else if(d==(jp?17u:15u)) {
  if(!theron_v1_scene_cold_bus_read(b,0x20a0u,&c.y)) return false;
  gr_nz(&c,c.y); c.pc+=2; n=4;
 } else if(d==(jp?19u:17u)) {
  if(!theron_v1_scene_cold_bus_write(b,0x20a4u,c.y)) return false;
  c.pc+=2; n=4;
 } else return false;
done:
 *cpu=c; *cycles=n; return true;
}
static inline bool pose_nested_glyph_tail_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 uint16_t pc=jp?0xa13cu:0xa12au;
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=(uint8_t)(entry_sp-3u) || !pose_nested_glyph_frame(b,jp,entry_sp,far) ||
    !gr_code(b,pc,(const uint8_t[]){0xa0,0x07,0x84,0xa1,0xa0,0xfe,0x84,0xa2},8))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch((uint16_t)(c.pc-pc)) {
 case 0: case 4: c.y=c.pc==pc?7u:0xfeu; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 2: case 6:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|((c.pc==pc+2u)?0xa1u:0xa2u)),c.y))
   return false;
  c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline void pose_jp_cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{
 c->p=(uint8_t)((c->p&~1u)|(a>=v)); gr_nz(c,(uint8_t)(a-v));
}
static inline bool pose_jp_dispatch_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 static const uint8_t code[]={
  0xe0,0x00,0xd0,0x2f,0x0f,0xa3,0x27,0xc9,0x20,0xd0,0x04,0xa9,0x40,0x80,0x22,
  0xc9,0x2e,0xd0,0x04,0xa9,0x44,0x80,0x1a,0xc9,0x28,0xd0,0x04,0xa9,0x69,
  0x80,0x12,0xc9,0x29,0xd0,0x04,0xa9,0x6a,0x80,0x0a,0xa2,0x82,0x18,0x69,
  0x1f,0x80,0x05,0x4c,0xb6,0xa2,0xa2,0x81,0xa0,0x09,0x84,0xa1,0xa0,0x08,
  0x84,0xa2,0xe6,0x08,0x78,0x85,0xf8,0x86,0xf9,0xa9,0x54,0x85,0xfa,0xa9,
  0x2f,0x85,0xfb,0x64,0xff
 };
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !pose_nested_glyph_frame(b,true,entry_sp,far) ||
    !gr_code(b,0xa144,code,sizeof code) ||
    !gr_code(b,0xa190,(const uint8_t[]){0xf3,0x1d,0x41,0x54,0x2f,0x20,0x00,0x20,0x60,0xe0},10))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xa144: pose_jp_cmp(&c,c.x,0); c.pc+=2; n=2; break;
 case 0xa146: c.pc=(uint16_t)(c.pc+((c.p&2u)?2:0x31)); n=(c.p&2u)?2:4; break;
 case 0xa148:
  if(!theron_v1_scene_cold_bus_read(b,0x20a3,&v)) return false;
  c.pc=(uint16_t)(c.pc+((v&1u)?3:0x2a)); n=(v&1u)?6:8; break;
 case 0xa14b: case 0xa153: case 0xa15b: case 0xa163:
  pose_jp_cmp(&c,c.a,c.pc==0xa14b?0x20:c.pc==0xa153?0x2e:c.pc==0xa15b?0x28:0x29);
  c.pc+=2; n=2; break;
 case 0xa14d: case 0xa155: case 0xa15d: case 0xa165:
  c.pc=(uint16_t)(c.pc+((c.p&2u)?2:6)); n=(c.p&2u)?2:4; break;
 case 0xa14f: case 0xa157: case 0xa15f: case 0xa167:
  c.a=c.pc==0xa14f?0x40:c.pc==0xa157?0x44:c.pc==0xa15f?0x69:0x6a;
  gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa151: case 0xa159: case 0xa161: case 0xa169: case 0xa170:
  c.pc=c.pc==0xa170u?0xa177u:0xa175u; n=4; break;
 case 0xa16b: c.x=0x82; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xa16d: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xa16e: gr_adc(&c,0x1f); c.pc+=2; n=2; break;
 case 0xa172: c.pc=0xa2b6; n=4; break;
 case 0xa175: c.x=0x81; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xa177: case 0xa17b:
  c.y=c.pc==0xa177?9:8; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa179: case 0xa17d: case 0xa184:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|
      (c.pc==0xa179?0xa1u:c.pc==0xa17d?0xa2u:0xf9u)),c.pc==0xa184?c.x:c.y)) return false;
  c.pc+=2; n=4; break;
 case 0xa17f:
  if(!theron_v1_scene_cold_bus_read(b,0x2008,&v)) return false;
  ++v; gr_nz(&c,v);
  if(!theron_v1_scene_cold_bus_write(b,0x2008,v)) return false;
  c.pc+=2; n=6; break;
 case 0xa181: c.p|=4u; ++c.pc; n=2; break;
 case 0xa182: case 0xa188: case 0xa18c: case 0xa18e:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|
     (c.pc==0xa182?0xf8u:c.pc==0xa188?0xfau:c.pc==0xa18c?0xfbu:0xffu)),
     c.pc==0xa18e?0:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xa186: case 0xa18a:
  c.a=c.pc==0xa186?0x54:0x2f; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}


/* Restore only the caller's mapping for source and stack validation while
 * System Card temporarily maps its font windows. */
bool theron_v1_native_pose_jp_bios_frame(TheronV1SceneColdMappedBus *b,
 uint8_t sp,unsigned depth)
{
 if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[7]!=0 || !word(b,pose_stack(sp,depth+1u),0xa199u))
  return false;
 uint8_t lo,hi;
 if(b->mpr[5]!=0x71 || b->mpr[6]!=0x6a) {
  if(!rd(b,0x22ba,&lo) || !rd(b,0x22bb,&hi) || lo!=0x71 || hi!=0x6a ||
     !(b->mpr[5]<0x20 || b->mpr[5]==0x71) ||
     !(b->mpr[6]<0x20 || b->mpr[6]==0x6a)) return false;
 }
 TheronV1SceneColdMappedBus view=*b;
 view.mpr[5]=0x71; view.mpr[6]=0x6a;
 uint8_t entry=(uint8_t)(sp+depth+5u);
 TheronV1NativePoseFar far={.phase=2,.caller=0xc2d5,.entry_sp=(uint8_t)(entry+17u)};
 return pose_nested_glyph_frame(&view,true,entry,&far) &&
  gr_code(&view,0xa197u,(const uint8_t[]){0x20,0x60,0xe0},3);
}
static inline bool pose_us_rows_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 static const uint8_t code[]={
  0xc2,0x62,0x99,0x03,0x2f,0xb1,0x9b,0xa6,0x9d,0xf0,0x09,
  0x02,0x4a,0x7e,0x03,0x2f,0x88,0xd0,0xf9,0x02,
  0x99,0xfd,0x2e,0xc8,0xc0,0x06,0xd0,0xe5
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !pose_nested_glyph_frame(b,false,entry_sp,far) || !gr_code(b,0xa156,code,sizeof code))
  return false;
 uint8_t bank;
 if(!theron_v1_scene_cold_bus_read(b,0x2000,&bank) || b->mpr[4]!=(uint8_t)(bank+12u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v,old;
 switch((uint16_t)(c.pc-0xa156u)) {
 case 0: c.y=0; ++c.pc; n=2; break; /* CLY */
 case 1: c.a=0; ++c.pc; n=2; break; /* CLA */
 case 2:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2f03u+c.y),c.a)) return false;
  c.pc+=3; n=5; break;
 case 5:
  if(!theron_v1_scene_cold_bus_read(b,0x209b,&lo) ||
     !theron_v1_scene_cold_bus_read(b,0x209c,&hi) ||
     !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 7:
  if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 9: c.pc+=(c.p&2u)?11u:2u; n=(c.p&2u)?4:2; break;
 case 11: case 19: v=c.x; c.x=c.y; c.y=v; ++c.pc; n=3; break;
 case 12:
  c.p=(c.p&~1u)|(c.a&1u); c.a>>=1; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 13:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2f03u+c.x),&old)) return false;
  v=(uint8_t)((old>>1)|((c.p&1u)<<7)); c.p=(c.p&~1u)|(old&1u); gr_nz(&c,v);
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2f03u+c.x),v)) return false;
  c.pc+=3; n=7; break;
 case 16: --c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 17: c.pc+=(c.p&2u)?2u:(uint16_t)-5; n=(c.p&2u)?2:4; break;
 case 20:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2efdu+c.y),c.a)) return false;
  c.pc+=3; n=5; break;
 case 23: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 24:
  c.p=(c.p&~1u)|(c.y>=6u); gr_nz(&c,(uint8_t)(c.y-6u)); c.pc+=2; n=2; break;
 case 26: c.pc+=(c.p&2u)?2u:(uint16_t)-25; n=(c.p&2u)?2:4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The first US tile call follows the six-row packing loop.
 * BSR leaves its real return on the stack for the tile owner. */
static inline bool pose_us_rows_entry_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 static const uint8_t code[]={0xa6,0x9d,0xbd,0x00,0xa1,0xc2,0x44,0x59};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !pose_nested_glyph_frame(b,false,entry_sp,far) || !gr_code(b,0xa172,code,sizeof code))
  return false;
 uint8_t bank,v; TheronV1ColdCpu c=*cpu; unsigned n;
 if(!theron_v1_scene_cold_bus_read(b,0x2000,&bank) || b->mpr[4]!=(uint8_t)(bank+12u))
  return false;
 switch(c.pc) {
 case 0xa172:
  if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa174:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa100u+c.x),&v)) return false;
  c.a=v; gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa177: c.y=0; ++c.pc; n=2; break; /* CLY does not change flags. */
 case 0xa178:
  if(!gr_push(b,&c,0xa1) || !gr_push(b,&c,0x79)) return false;
  c.pc=0xa1d3; n=8; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool pose_jp_normalize_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !pose_nested_glyph_frame(b,true,entry_sp,far) || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a ||
    !gr_glyph_hash(b,0xa19a,0x6f,0x4713b19eu)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,old; uint16_t addr;
 switch(c.pc) {
 case 0xa19a: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 0xa19b:
  if(!theron_v1_scene_cold_bus_read(b,0x2008,&v)) return false;
  --v; if(!theron_v1_scene_cold_bus_write(b,0x2008,v)) return false;
  gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa19d: case 0xa1a1:
  c.a=c.pc==0xa19d?0x54:0x2f; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa19f: case 0xa1a3: case 0xa207:
  if(!theron_v1_scene_cold_bus_write(b,c.pc==0xa19f?0x209b:
      c.pc==0xa1a3?0x209c:0x20a4,c.pc==0xa207?c.y:c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xa1a5:
  if(!theron_v1_scene_cold_bus_read(b,0x5e6f,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1a8: c.pc=(c.p&2u)?0xa1ae:0xa1aa; n=(c.p&2u)?4:2; break;
 case 0xa1aa: c.y=16; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa1ac: case 0xa1ba: case 0xa1f8:
  c.pc=c.pc==0xa1ac?0xa1fa:c.pc==0xa1ba?0xa1fa:0xa1f2; n=4; break;
 case 0xa1ae: case 0xa1db: case 0xa1ea: c.a=0; ++c.pc; n=2; break;
 case 0xa1af: case 0xa1bc: case 0xa1c9: case 0xa1d9: case 0xa1e8:
  c.x=c.pc==0xa1af?31u:30u; gr_nz(&c,c.x); c.pc+=2; n=2; break;
 case 0xa1b1: case 0xa1dc: case 0xa1eb:
  addr=(uint16_t)((c.pc==0xa1dc?0x2f55u:0x2f54u)+c.x);
  if(!theron_v1_scene_cold_bus_read(b,addr,&v)) return false;
  c.a|=v; gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1b4: c.pc=(c.p&2u)?0xa1b6:0xa1bc; n=(c.p&2u)?2:4; break;
 case 0xa1b6: case 0xa1c5: case 0xa1c6: case 0xa1d1: case 0xa1d2:
 case 0xa1df: case 0xa1e0: case 0xa1ee: case 0xa1ef:
  --c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa1b7: case 0xa1c7: case 0xa1d3: case 0xa1e1: case 0xa1f0:
  if(c.p&0x80u) {++c.pc; ++c.pc; n=2;}
  else {
   c.pc=c.pc==0xa1b7?0xa1b1:c.pc==0xa1c7?0xa1be:
        c.pc==0xa1d3?0xa1cb:c.pc==0xa1e1?0xa1dc:0xa1eb;
   n=4;
  } break;
 case 0xa1b9: case 0xa1e7: c.y=0; ++c.pc; n=2; break;
 case 0xa1be:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2f54u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1c1: c.a&=0x80u; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1c3: c.pc=(c.p&2u)?0xa1c5:0xa1d7; n=(c.p&2u)?2:4; break;
 case 0xa1cb: case 0xa1ce:
  addr=(uint16_t)((c.pc==0xa1cb?0x2f55u:0x2f54u)+c.x);
  if(!theron_v1_scene_cold_bus_read(b,addr,&old)) return false;
  if(c.pc==0xa1cb) {v=(uint8_t)(old<<1); c.p=(c.p&~1u)|(old>>7);}
  else {v=(uint8_t)((old>>1)|((c.p&1u)<<7)); c.p=(c.p&~1u)|(old&1u);}
  if(!theron_v1_scene_cold_bus_write(b,addr,v)) return false;
  gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xa1d5: c.pc=0xa1bc; n=4; break;
 case 0xa1d7: c.y=8; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa1e3: case 0xa1f2: c.a&=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1e5: c.pc=(c.p&2u)?0xa1e7:0xa1f2; n=(c.p&2u)?2:4; break;
 case 0xa1f4: c.pc=(c.p&2u)?0xa1fa:0xa1f6; n=(c.p&2u)?4:2; break;
 case 0xa1f6: case 0xa1fa: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa1f7: gr_shift(&c,false); ++c.pc; n=2; break;
 case 0xa1fb: case 0xa201: {
  uint8_t q=c.pc==0xa1fb?16u:2u;
  c.p=(c.p&~1u)|(c.y>=q); gr_nz(&c,(uint8_t)(c.y-q)); c.pc+=2; n=2; break;
 }
 case 0xa1fd: c.pc=(c.p&1u)?0xa1ff:0xa201; n=(c.p&1u)?2:4; break;
 case 0xa1ff: case 0xa205:
  c.y=c.pc==0xa1ff?16u:4u; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa203: c.pc=(c.p&1u)?0xa207:0xa205; n=(c.p&1u)?4:2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool pose_us_tile_call_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,const TheronV1NativePoseFar *far)
{
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp-4u));
 return pose_nested_glyph_frame(b,false,sp,far) &&
  ((gr_word(b,at,0xa179u) &&
    gr_code(b,0xa178u,(const uint8_t[]){0x44,0x59},2)) ||
   (gr_word(b,at,0xa18bu) &&
    gr_code(b,0xa18au,(const uint8_t[]){0x44,0x47},2)) ||
   (gr_word(b,at,0xa19fu) &&
    gr_code(b,0xa19eu,(const uint8_t[]){0x44,0x1a},2)) ||
   (gr_word(b,at,0xa1b1u) &&
    gr_code(b,0xa1b0u,(const uint8_t[]){0x44,0x08},2)));
}

/* First US tile call prepares the masks and row count. The VDC setup
 * begins at $A1F7 and remains a separate clocked handoff. */
static inline bool pose_us_tile_setup_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 static const uint8_t code[]={
  0x85,0x90,0x49,0xff,0x85,0x91,0xa5,0x9e,0x0a,0xaa,0xa9,0x08,
  0x38,0xe5,0x9e,0xc5,0xa1,0x90,0x03,0xa5,0xa1,0x3a,0x85,0x92,
  0xad,0x75,0x28,0xf0,0x06,0xa9,0xff,0x85,0x90,0x85,0x91,0x78,0x03,0x01
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-5u) ||
    !pose_us_tile_call_frame(b,entry_sp,far) ||
    !gr_code(b,0xa1d3u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xa1d3: case 0xa1d7: case 0xa1e9: case 0xa1f2: case 0xa1f4: {
  uint16_t a=c.pc==0xa1d3||c.pc==0xa1f2?0x2090:
             c.pc==0xa1d7||c.pc==0xa1f4?0x2091:0x2092;
  if(!theron_v1_scene_cold_bus_write(b,a,c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xa1d5: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1d9: case 0xa1e6:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xa1d9?0x209e:0x20a1,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa1db: gr_shift(&c,false); ++c.pc; n=2; break;
 case 0xa1dc: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa1dd: case 0xa1f0:
  c.a=c.pc==0xa1dd?8u:0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa1df: c.p|=1u; ++c.pc; n=2; break;
 case 0xa1e0:
  if(!theron_v1_scene_cold_bus_read(b,0x209e,&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xa1e2:
  if(!theron_v1_scene_cold_bus_read(b,0x20a1,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xa1e4: c.pc+=(c.p&1u)?2u:5u; n=(c.p&1u)?2:4; break;
 case 0xa1e8: --c.a; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa1eb:
  if(!theron_v1_scene_cold_bus_read(b,0x2875,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa1ee: c.pc+=(c.p&2u)?8u:2u; n=(c.p&2u)?4:2; break;
 case 0xa1f6: c.p|=4u; ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool pose_jp_glyph_copy_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-3u) ||
    !pose_nested_glyph_frame(b,true,entry_sp,far) || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a ||
    !gr_glyph_hash(b,0xa209,0x30,0x9e6971e0u)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi,v,carry; uint16_t a;
 #define R(x,y) do {if(!theron_v1_scene_cold_bus_read(b,(x),&(y))) return false;}while(0)
 #define W(x,y) do {if(!theron_v1_scene_cold_bus_write(b,(x),(y))) return false;}while(0)
 switch(c.pc) {
 case 0xa209: c.y=0; ++c.pc; n=2; break;
 case 0xa20a: c.x=0; ++c.pc; n=2; break;
 case 0xa20b: case 0xa211:
  R(0x209b,lo); R(0x209c,hi);
  R((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a);
  gr_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xa20d: case 0xa213: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa20e: case 0xa214: case 0xa218:
  a=(uint16_t)((c.pc==0xa20e?0x2efcu:c.pc==0xa214?0x2f0cu:0x2f1cu)+c.x);
  W(a,c.a); c.pc+=3; n=5; break;
 case 0xa217: c.a=0; ++c.pc; n=2; break;
 case 0xa21b: R(0x209d,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa21d: c.pc=(c.p&2u)?0xa22b:0xa21f; n=(c.p&2u)?4:2; break;
 case 0xa21f: case 0xa222: case 0xa225:
  a=(uint16_t)((c.pc==0xa21f?0x2efcu:c.pc==0xa222?0x2f0cu:0x2f1cu)+c.x);
  R(a,v); carry=v&1u;
  v=(uint8_t)((v>>1)|(c.pc==0xa21f?0u:(c.p&1u)<<7));
  c.p=(c.p&~1u)|carry; W(a,v); gr_nz(&c,v); c.pc+=3; n=7; break;
 case 0xa228: --c.a; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa229: c.pc=(c.p&2u)?0xa22b:0xa21f; n=(c.p&2u)?2:4; break;
 case 0xa22b: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa22c: pose_jp_cmp(&c,c.y,0x20); c.pc+=2; n=2; break;
 case 0xa22e: c.pc=(c.p&2u)?0xa230:0xa20b; n=(c.p&2u)?2:4; break;
 case 0xa230: R(0x209d,c.x); gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa232:
  R((uint16_t)(0xa110u+c.x),c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa235: c.y=0; ++c.pc; n=2; break;
 case 0xa236: if(!gr_jsr(b,&c,0xa357)) return false; n=7; break;
 default: return false;
 }
 #undef R
 #undef W
 *cpu=c; *cycles=n; return true;
}

/* The first US tile selects the VDC register before its clocked transfer. */
static inline bool pose_us_tile_select_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles,uint8_t sp,const TheronV1NativePoseFar *far)
{
 return c && cycles && c->pc==0xa1f7u && !(c->p&0x28u) && (c->p&4u) &&
  c->sp==(uint8_t)(sp-5u) && pose_us_tile_call_frame(b,sp,far) &&
  gr_glyph_hash(b,0xa1f7u,0x80u,0xd4e8f115u) &&
  theron_v1_scene_cold_bus_write(b,0,1) && (++c->pc,++c->pc,(*cycles=4u),true);
}
static inline bool pose_jp_tile_call_frame(TheronV1SceneColdMappedBus *b,uint8_t sp,const TheronV1NativePoseFar *far)
{
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(sp-4u));
 return pose_nested_glyph_frame(b,true,sp,far) &&
  ((gr_word(b,at,0xa335u) && gr_code(b,0xa334u,(const uint8_t[]){0x44,0x08},2)) ||
   (gr_word(b,at,0xa323u) && gr_code(b,0xa322u,(const uint8_t[]){0x44,0x1a},2)) ||
   (gr_word(b,at,0xa238u) && gr_code(b,0xa236u,(const uint8_t[]){0x20,0x57,0xa3},3)) ||
   (gr_word(b,at,0xa2fdu) && gr_code(b,0xa2fcu,(const uint8_t[]){0x44,0x59},2)) ||
   (gr_word(b,at,0xa30fu) && gr_code(b,0xa30eu,(const uint8_t[]){0x44,0x47},2)));
}

/* First JP tile call prepares the masks and row count. The VDC setup
 * begins at $A1F7 and remains a separate clocked handoff. */
static inline bool pose_jp_tile_setup_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 static const uint8_t code[]={
  0x85,0x90,0x49,0xff,0x85,0x91,0xa5,0x9e,0x0a,0xaa,0xa9,0x08,
  0x38,0xe5,0x9e,0xc5,0xa1,0x90,0x03,0xa5,0xa1,0x3a,0x85,0x92,
  0xad,0x75,0x28,0xf0,0x06,0xa9,0xff,0x85,0x90,0x85,0x91,0x78,0x03,0x01
 };
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-5u) ||
    !pose_jp_tile_call_frame(b,entry_sp,far) ||
    !gr_code(b,0xa357u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
 switch(c.pc) {
 case 0xa357: case 0xa35b: case 0xa36d: case 0xa376: case 0xa378: {
  uint16_t a=c.pc==0xa357||c.pc==0xa376?0x2090:
             c.pc==0xa35b||c.pc==0xa378?0x2091:0x2092;
  if(!theron_v1_scene_cold_bus_write(b,a,c.a)) return false;
  c.pc+=2; n=4; break;
 }
 case 0xa359: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa35d: case 0xa36a:
  if(!theron_v1_scene_cold_bus_read(b,c.pc==0xa35d?0x209e:0x20a1,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa35f: gr_shift(&c,false); ++c.pc; n=2; break;
 case 0xa360: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa361: case 0xa374:
  c.a=c.pc==0xa361?8u:0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa363: c.p|=1u; ++c.pc; n=2; break;
 case 0xa364:
  if(!theron_v1_scene_cold_bus_read(b,0x209e,&v)) return false;
  gr_adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xa366:
  if(!theron_v1_scene_cold_bus_read(b,0x20a1,&v)) return false;
  c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); gr_nz(&c,(uint8_t)(c.a-v));
  c.pc+=2; n=4; break;
 case 0xa368: c.pc+=(c.p&1u)?2u:5u; n=(c.p&1u)?2:4; break;
 case 0xa36c: --c.a; gr_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xa36f:
  if(!theron_v1_scene_cold_bus_read(b,0x2875,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa372: c.pc+=(c.p&2u)?8u:2u; n=(c.p&2u)?4:2; break;
 case 0xa37a: c.p|=4u; ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool pose_jp_tile_select_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *c,unsigned *cycles,uint8_t sp,const TheronV1NativePoseFar *far)
{
 if(!c || !cycles || c->pc!=0xa37bu || (c->p&0x28u) || !(c->p&4u) ||
    c->sp!=(uint8_t)(sp-5u) || !pose_jp_tile_call_frame(b,sp,far) ||
    !gr_glyph_hash(b,0xa37bu,0x80u,0xf3180b28u) ||
    !theron_v1_scene_cold_bus_write(b,0,1)) return false;
 c->pc+=2; *cycles=4; return true;
}
static inline bool pose_jp_tile_vdc_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-5u) || !pose_jp_tile_call_frame(b,entry_sp,far) || !gr_glyph_hash(b,0xa37bu,0x80u,0xf3180b28u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,z;
#define GR_R(a,d) do { if(!theron_v1_scene_cold_bus_read(b,(a),&(d))) return false; } while(0)
#define GR_W(a,d) do { if(!theron_v1_scene_cold_bus_write(b,(a),(d))) return false; } while(0)
 switch(c.pc) {
 case 0xa37b: case 0xa384: case 0xa3e7: case 0xa3f0:
  if(!(c.p&4u)) return false;
  GR_W(0,c.pc==0xa37b?1u:c.pc==0xa3e7?0u:2u); c.pc+=2; n=4; break;
 case 0xa38d: case 0xa3f9:
  if(!(c.p&4u)) return false;
  c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 0xa38e: GR_R((uint16_t)(0x2efcu+c.y),c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa391: GR_W(0x208e,c.a); c.pc+=2; n=4; break;
 case 0xa393: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa395: GR_W(0x208f,c.a); c.pc+=2; n=4; break;
 case 0xa3df: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa3e0: case 0xa3e1: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa3e2:
  GR_R(0x2092,v); --v; GR_W(0x2092,v); gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa3e4: c.pc=(c.p&2u)?0xa3e6:0xa38e; n=(c.p&2u)?2:4; break;
 case 0xa3e6: c.p|=4u; ++c.pc; n=2; break;
 case 0xa3fa:
  if(!gr_pop(b,&c,&v) || !gr_pop(b,&c,&z)) return false;
  c.pc=(uint16_t)((v|((unsigned)z<<8))+1u); n=7; break;
 default: {
  unsigned off=(uint16_t)(c.pc-0xa397u), row=off/18u, d=off%18u;
  if(row>=4u) return false;
  uint8_t zp=(uint8_t)(0x62u+(row>>1)*16u+(row&1u));
  switch(d) {
  case 0: GR_R(0x2000u|(uint8_t)(zp+c.x),c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: GR_R(0x2090,v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 4: case 11:
   GR_R(0x2009,v);
   if(!(v&(1u<<(row+(d==11?4u:0u))))) {c.pc+=5; n=8;}
   else {c.pc+=3; n=6;} break;
  case 7: case 14:
   GR_R(d==7?0x2091:0x208e,v); c.a|=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 9: GR_R(0x208f,v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 16: GR_W(0x2000u|(uint8_t)(zp+c.x),c.a); c.pc+=2; n=4; break;
  default: return false;
  }
 }
 }
#undef GR_R
#undef GR_W
 *cpu=c; *cycles=n; return true;
}
static inline bool pose_us_tile_vdc_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(entry_sp-5u) || !pose_us_tile_call_frame(b,entry_sp,far) || !gr_glyph_hash(b,0xa1f7u,0x80u,0xd4e8f115u))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,z;
#define GR_R(a,d) do { if(!theron_v1_scene_cold_bus_read(b,(a),&(d))) return false; } while(0)
#define GR_W(a,d) do { if(!theron_v1_scene_cold_bus_write(b,(a),(d))) return false; } while(0)
 switch(c.pc) {
 case 0xa1f7: case 0xa200: case 0xa263: case 0xa26c:
  if(!(c.p&4u)) return false;
  GR_W(0,c.pc==0xa1f7?1u:c.pc==0xa263?0u:2u); c.pc+=2; n=4; break;
 case 0xa209: case 0xa275:
  if(!(c.p&4u)) return false;
  c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 0xa20a: GR_R((uint16_t)(0x2efdu+c.y),c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa20d: GR_W(0x208e,c.a); c.pc+=2; n=4; break;
 case 0xa20f: c.a^=0xffu; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa211: GR_W(0x208f,c.a); c.pc+=2; n=4; break;
 case 0xa25b: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xa25c: case 0xa25d: ++c.x; gr_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xa25e:
  GR_R(0x2092,v); --v; GR_W(0x2092,v); gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa260: c.pc=(c.p&2u)?0xa262:0xa20a; n=(c.p&2u)?2:4; break;
 case 0xa262: c.p|=4u; ++c.pc; n=2; break;
 case 0xa276:
  if(!gr_pop(b,&c,&v) || !gr_pop(b,&c,&z)) return false;
  c.pc=(uint16_t)((v|((unsigned)z<<8))+1u); n=7; break;
 default: {
  unsigned off=(uint16_t)(c.pc-0xa213u), row=off/18u, d=off%18u;
  if(row>=4u) return false;
  uint8_t zp=(uint8_t)(0x62u+(row>>1)*16u+(row&1u));
  switch(d) {
  case 0: GR_R(0x2000u|(uint8_t)(zp+c.x),c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: GR_R(0x2090,v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 4: case 11:
   GR_R(0x2009,v);
   if(!(v&(1u<<(row+(d==11?4u:0u))))) {c.pc+=5; n=8;}
   else {c.pc+=3; n=6;} break;
  case 7: case 14:
   GR_R(d==7?0x2091:0x208e,v); c.a|=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 9: GR_R(0x208f,v); c.a&=v; gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 16: GR_W(0x2000u|(uint8_t)(zp+c.x),c.a); c.pc+=2; n=4; break;
  default: return false;
  }
 }
 }
#undef GR_R
#undef GR_W
 *cpu=c; *cycles=n; return true;
}
static inline bool pose_us_address_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 static const uint8_t code[]={
  0x0a,0x85,0x9b,0x64,0x9c,0x0a,0x26,0x9c,0x18,0x65,0x9b,
  0x85,0x9b,0x62,0x65,0x9c,0x85,0x9c,0xa5,0x9b,0x18,0x69,
  0x00,0x85,0x9b,0xa5,0x9c,0x69,0x80,0x85,0x9c,0xa9,0x0c,
  0x20,0xf7,0x44
 };
 if(!cpu || !cycles || (cpu->p&0x28u) ||
    cpu->sp!=(uint8_t)(entry_sp-3u) || !pose_nested_glyph_frame(b,false,entry_sp,far) ||
    !gr_code(b,0xa132u,code,sizeof code)) return false;
 unsigned d=(uint16_t)(cpu->pc-0xa132u),n;
 TheronV1ColdCpu c=*cpu; uint8_t v;
 switch(d) {
 case 0: case 5: gr_shift(&c,false); ++c.pc; n=2; break;
 case 1: case 3: case 11: case 16: case 23: case 29:
  if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|((d==3 || d==16 || d==29)?0x9cu:0x9bu)),
      d==3?0:c.a)) return false;
  c.pc+=2; n=4; break;
 case 6: {
  if(!theron_v1_scene_cold_bus_read(b,0x209c,&v)) return false;
  uint8_t old=v; v=(uint8_t)((v<<1)|(c.p&1u));
  c.p=(c.p&~1u)|(old>>7); gr_nz(&c,v);
  if(!theron_v1_scene_cold_bus_write(b,0x209c,v)) return false;
  c.pc+=2; n=6; break;
 }
 case 8: case 20: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 9: case 14:
  if(!theron_v1_scene_cold_bus_read(b,d==9?0x209b:0x209c,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 13: c.a=0; ++c.pc; n=2; break; /* CLA leaves flags unchanged. */
 case 18: case 25:
  if(!theron_v1_scene_cold_bus_read(b,d==18?0x209b:0x209c,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 21: case 27: gr_adc(&c,d==21?0:0x80); c.pc+=2; n=2; break;
 case 31: c.a=0x0c; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 33: if(!gr_jsr(b,&c,0x44f7u)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static inline bool pose_us_nested_mapper_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t entry_sp,const TheronV1NativePoseFar *far)
{
 static const uint8_t code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !pose_nested_glyph_frame(b,false,entry_sp,far) ||
    !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-4u)),0xa155u) ||
    !gr_code(b,0xa153u,(const uint8_t[]){0x20,0xf7,0x44},3) ||
    !gr_code(b,0x44f7u,code,sizeof code)) return false;
 unsigned d=(uint16_t)(cpu->pc-0x44f7u),depth;
 switch(d) {
 case 0: case 9: depth=5; break;
 case 1: case 8: depth=6; break;
 case 2: case 3: case 5: case 7: depth=7; break;
 default: return false;
 }
 if(cpu->sp!=(uint8_t)(entry_sp-depth)) return false;
 uint8_t v,lo,hi; TheronV1ColdCpu c=*cpu; unsigned n;
 if(d>=7u) {
  if(!theron_v1_scene_cold_bus_read(b,0x2000,&v) || b->mpr[4]!=(uint8_t)(v+0x0cu))
   return false;
 }
 switch(d) {
 case 0: if(!gr_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
 case 1: if(!gr_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 3:
  if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
  gr_adc(&c,v); c.pc+=2; n=4; break;
 case 5:
  if(!theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) return false;
  c.pc+=2; n=5; break;
 case 7: if(!gr_pop(b,&c,&c.a)) return false; gr_nz(&c,c.a); ++c.pc; n=4; break;
 case 8: if(!gr_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
 case 9:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi) ||
     (lo|((unsigned)hi<<8))!=0xa155u) return false;
  c.pc=0xa156u; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static bool pose_extra_glyph_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,bool jp,const TheronV1NativePoseFar *far)
{
 uint16_t base=jp?0xa48cu:0xa319u, r=jp?0x5e93u:0x5e60u;
 if(!cpu || !cycles || !far) return false;
 uint8_t entry_sp=(uint8_t)(far->entry_sp-17u);
 TheronV1ColdCpu entry=*cpu; entry.sp=entry_sp;
 if(!pose_glyph_frame(b,&entry,jp,far,0,true) ||
    !gr_word(b,pose_stack(entry_sp,1),r+(jp?36u:26u)) ||
    !gr_code(b,r+(jp?34u:24u),(const uint8_t[]){0x20,(uint8_t)base,(uint8_t)(base>>8)},3) ||
    !gr_glyph_hash(b,base,jp?47u:39u,jp?0x51c6d0c0u:0xb896d208u) ||
    (!jp && !gr_glyph_hash(b,0xa2feu,12,0x13758917u))) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 if(!jp && c.pc>=0xa2feu && c.pc<=0xa309u) {
  unsigned d=c.pc-0xa2feu;
  if(c.sp!=(uint8_t)(entry_sp-2u) ||
     !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(entry_sp-1u)),0xa31au)) return false;
  switch(d) {
  case 0: c.y=3; gr_nz(&c,c.y); c.pc+=2; n=2; break;
  case 2: case 7:
   if(!theron_v1_scene_cold_bus_read(b,0x2001,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x2002,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 6: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 4: case 9:
   if(!theron_v1_scene_cold_bus_write(b,d==4?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 11:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 } else {
  unsigned d=(uint16_t)(c.pc-base);
  bool saved=jp?(d==28u || d==42u):(d==16u || d==22u || d==36u);
  if(c.sp!=(uint8_t)(entry_sp-(saved?1u:0u))) return false;
  if(jp) switch(d) {
  case 0: case 5: case 11: case 25:
   lo=(d==11 || d==25)?0x99:1;
   if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|lo),&v) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u+lo+1u),&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((v|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 2: case 7:
   if(!theron_v1_scene_cold_bus_write(b,d==2?0x2099:0x209a,c.a)) return false;
   c.pc+=2; n=4; break;
  case 4: case 24: ++c.y; gr_nz(&c,c.y); ++c.pc; n=2; break;
  case 9: c.y=0; ++c.pc; n=2; break;
  case 10: c.x=0; ++c.pc; n=2; break;
  case 13: case 17:
   c.pc+=(c.p&2u)?24u:2u; n=(c.p&2u)?4u:2u; break;
  case 15: gr_extra_cmp(&c,0x0a); c.pc+=2; n=2; break;
  case 19: gr_nz(&c,c.a); c.pc+=2; n=2; break;
  case 21: c.pc+=(c.p&0x80u)?2u:6u; n=(c.p&0x80u)?2u:4u; break;
  case 23: c.x=c.a; gr_nz(&c,c.x); ++c.pc; n=2; break;
  case 27: case 41:
   if(!gr_push(b,&c,c.y)) return false;
   ++c.pc; n=3; break;
  case 28: case 42:
   if(!gr_jsr(b,&c,d==28?0xa120u:0xa415u)) return false;
   n=7; break;
  case 37:
   if(!theron_v1_scene_cold_bus_write(b,0x2874,c.y)) return false;
   c.pc+=3; n=5; break;
  case 40:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  } else switch(d) {
  case 0:
   if(!gr_push(b,&c,(uint8_t)((c.pc+1u)>>8)) ||
      !gr_push(b,&c,(uint8_t)(c.pc+1u))) return false;
   c.pc=0xa2feu; n=8; break;
  case 2: c.y=0; ++c.pc; n=2; break;
  case 3:
   if(!theron_v1_scene_cold_bus_read(b,0x2099,&lo) ||
      !theron_v1_scene_cold_bus_read(b,0x209a,&hi) ||
      !theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=7; break;
  case 5: case 9:
   c.pc+=(c.p&2u)?26u:2u; n=(c.p&2u)?4u:2u; break;
  case 7: case 11: gr_extra_cmp(&c,d==7?0x0a:0x0d); c.pc+=2; n=2; break;
  case 13: c.pc+=(c.p&2u)?2u:8u; n=(c.p&2u)?2u:4u; break;
  case 15: case 21: case 35:
   if(!gr_push(b,&c,c.y)) return false;
   ++c.pc; n=3; break;
  case 16: case 22: case 36:
   if(!gr_jsr(b,&c,d==22?0xa110u:0xa291u)) return false;
   n=7; break;
  case 31:
   if(!theron_v1_scene_cold_bus_write(b,0x2874,c.y)) return false;
   c.pc+=3; n=5; break;
  case 34:
   if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
   c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

static bool pose_glyph_return_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
 bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
 uint16_t r=jp?0x5e93u:0x5e60u, next=jp?0xa48cu:0xa319u;
 const uint8_t jc[]={0xa9,0x10,0x85,0xa0,0x87,0xa3,0xa9,0x14,0x85,0x9f,0x20,0x8c,0xa4};
 const uint8_t uc[]={0x20,0x19,0xa3};
 uint8_t bank,v;
 if(!b || !b->bound || !cpu || !cycles || !far || far->phase!=2 ||
    far->caller!=0xc2d5u || (cpu->p&0x28u) || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) ||
    bank<0x60u || bank>0x7eu || b->mpr[5]!=(uint8_t)(bank+9u)) return false;
 uint8_t d=(uint8_t)(far->entry_sp-9u), g=(uint8_t)(d-8u);
 if(cpu->sp!=(uint8_t)(g+2u) ||
    !rd(b,pose_stack(g,6),&v) || v!=(uint8_t)(bank+8u) ||
    !word(b,0x2001u,(jp?0x5c73u:0x5c75u)+65u) || !word(b,0x2003u,r+3u) ||
    !word(b,pose_stack(d,1),(jp?0xdbfau:0xdc0du)+48u) ||
    !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
    !word(b,pose_stack(d,5),(jp?0xd8ecu:0xd8ffu)+49u) ||
    !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
    !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
    !bytes(b,r+24u,jp?jc:uc,jp?sizeof jc:sizeof uc)) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-r), n;
 switch(off) {
 case 24:
  if(jp) { c.a=0x10; nz(&c,c.a); c.pc+=2; n=2; break; }
  /* fall through */
 case 34: {
  if(jp && off!=34u) return false;
  uint16_t raw=c.pc+2u;
  if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
  c.pc=next; n=7; break;
 }
 case 26: case 32:
  if(!jp || !wr(b,off==26u?0x20a0u:0x209fu,c.a)) return false;
  c.pc+=2; n=4; break;
 case 28:
  if(!jp || !rd(b,0x20a3u,&v) || !wr(b,0x20a3u,v|1u)) return false;
  c.pc+=2; n=7; break;
 case 30: if(!jp) return false; c.a=0x14; nz(&c,c.a); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

static bool pose_glyph_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
 bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
 uint16_t glyph=jp?0xa47du:0xa30au, base=jp?0xa421u:0xa2a4u, helper=jp?0xa407u:0xa283u;
 bool in_helper=cpu->pc>=helper && cpu->pc<helper+14u;
 if(!pose_glyph_frame(b,cpu,jp,far,in_helper?2u:0u,false)) return false;
 uint8_t sp=(uint8_t)(far->entry_sp-17u);
 if(cpu->pc>=glyph+7u && cpu->pc<=glyph+13u) {
  TheronV1ColdCpu c=*cpu; unsigned n;
  switch(c.pc-glyph) {
  case 7: case 9:
   if(!wr(b,c.pc==glyph+7u?0x209d:0x209e,c.pc==glyph+7u?c.x:c.y)) return false;
   c.pc+=2; n=4; break;
  case 11: if(!rd(b,0x2007,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 13: c.pc=base; n=4; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 return pose_glyph_loop_execute(b,cpu,cycles,jp,sp);
}
static bool pose_renderer_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,
    bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t r=jp?0x5e93u:0x5e60u, sub=jp?0x5c73u:0x5c75u;
    uint16_t mapper=jp?0x44fbu:0x4501u, helper=jp?0x5981u:0x5983u;
    uint16_t glyph=jp?0xa47du:0xa30au;
    unsigned off=(uint16_t)(cpu->pc-r), m=(uint16_t)(cpu->pc-mapper), depth;
    bool map=m==0u || m==1u || m==2u || m==3u || m==5u || m==7u || m==8u || m==9u;
    if(map) depth=m==0u || m==9u?5u:m==1u || m==8u?6u:7u;
    else if(off==0u) depth=2;
    else if(off==3u || off==5u) depth=2;
    else if(off==6u || off==8u || off==11u || off==13u) depth=3;
    else if(off==14u || off==17u) depth=4;
    else if(off==18u || off==20u) depth=5;
    else if(off==21u) depth=6;
    else return false;
    uint8_t d=(uint8_t)(far->entry_sp-9u),bank;
    if(cpu->sp!=(uint8_t)(d-depth) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
       b->mpr[6]!=0x6a || !rd(b,0x2000,&bank) ||
       !(off==0u ? word(b,pose_stack(d,(unsigned)-1),sub+65u) : word(b,0x2001u,sub+65u)) ||
       !word(b,pose_stack(d,1),(jp?0xdbfau:0xdc0du)+48u) ||
       !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
       !word(b,pose_stack(d,5),(jp?0xd8ecu:0xd8ffu)+49u) ||
       !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
       !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
       !bytes(b,r,(const uint8_t[]){0x20,(uint8_t)helper,0x59,0x43,0x20,0x48,
          0xa9,0x09,0x20,(uint8_t)mapper,(uint8_t)(mapper>>8),0x43,0x10,
          0x48,0xad,0x73,0x28,0x48,0xa5,0x9f,0x48,0x20,(uint8_t)glyph,
          (uint8_t)(glyph>>8)},24) ||
       !bytes(b,mapper,(const uint8_t[]){0x08,0x48,0x18,0x65,0,0x53,0x20,0x68,0x28,0x60},10))
        return false;
    if(off==0u && !word(b,pose_stack(cpu->sp,1),sub+65u)) return false;
    if(map && !word(b,pose_stack(d,(unsigned)-4),r+10u)) return false;
    uint8_t expected_bank=(uint8_t)(bank+(map ? (m>=7u?9u:8u) :
        (off>=11u?9u:8u)));
    if (expected_bank<0x68u || expected_bank>0x87u || b->mpr[5]!=expected_bank)
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
    if(map) switch(m) {
    case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
    case 1: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
    case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return false;
        c.pc+=2; n=5; break;
    case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
    case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
        (uint16_t)(lo|((unsigned)hi<<8))!=r+10u) return false;
        c.pc=r+11u; n=7; break;
    default: return false;
    } else switch(off) {
    case 0: case 8: {
        uint16_t raw=c.pc+2u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=off==0u?helper:mapper; n=7; break;
    }
    case 3: c.a=b->mpr[5]; c.pc+=2; n=4; break;
    case 5: case 13: case 17: case 20: if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 6: c.a=9; nz(&c,c.a); c.pc+=2; n=2; break;
    case 11: c.a=b->mpr[4]; c.pc+=2; n=4; break;
    case 14: case 18:
        if(!rd(b,off==14u?0x2873u:0x209fu,&c.a)) return false;
        nz(&c,c.a); c.pc+=off==14u?3u:2u; n=off==14u?5u:4u; break;
    case 21: { uint16_t raw=c.pc+2u; if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false; c.pc=glyph; n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
bool theron_v1_native_pose_draw_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,const TheronV1NativePoseFar *far,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !far || !cycles || far->phase!=2 ||
        far->caller!=0xc2d5u || (cpu->p&0x28u) || b->mpr[2]!=0x68 ||
        b->mpr[6]!=0x6a) return false;
    uint16_t draw=jp?0xdbfau:0xdc0du, target=jp?0xd8ecu:0xd8ffu;
    /* The bitmap's nonempty rectangle returns to a relative BSR.
     * The empty path performs its TII first, then jumps to the inline
     * pointer-restoring helper. Stop at these real callee boundaries. */
    uint16_t bitmap=jp?0xb92au:0xb9adu, bsr=bitmap+28u, empty=bitmap+91u;
    if(cpu->pc==bsr || cpu->pc==empty+7u || cpu->pc==empty+9u) {
        if(!pose_bitmap_finish_frame(b,cpu,jp,far)) return false;
        TheronV1ColdCpu c=*cpu;
        if(c.pc==bsr) {
            uint8_t raw=(uint8_t)(bsr+1u);
            if(!bytes(b,bsr,(const uint8_t[]){0x44,0x97},2) ||
               !push(b,&c,(uint8_t)((bsr+1u)>>8)) || !push(b,&c,raw)) return false;
            c.pc=(uint16_t)(bsr+2u-105u); *cycles=8;
        } else if(c.pc==empty+7u) {
            if(!bytes(b,c.pc,(const uint8_t[]){0xa9,0x06},2)) return false;
            c.a=6; nz(&c,c.a); c.pc+=2; *cycles=2;
        } else {
            uint16_t dest=jp?0x59a3u:0x59a5u;
            if(!bytes(b,c.pc,(const uint8_t[]){0x4c,(uint8_t)dest,(uint8_t)(dest>>8)},3))
                return false;
            c.pc=dest; *cycles=4;
        }
        *cpu=c; return true;
    }
    if(cpu->pc>=0x59b9u && cpu->pc<=0x5a44u)
        return theron_v1_native_loaded_entry_step(b,cpu,cycles)==THERON_LOADED_ENTRY_STEP;
    /* $5D9C/$5D9E resumes the bitmap's inline TII. Its branch
     * skips the alternate table path and calls the drawing setup. */
    {
        uint16_t sub=jp?0x5c73u:0x5c75u, setup=jp?0x5de1u:0x5de3u;
        uint16_t render=jp?0x5e93u:0x5e60u;
        unsigned off=(uint16_t)(cpu->pc-sub), leaf=(uint16_t)(cpu->pc-setup);
        if(off==23u || off==56u || off==58u || off==60u || off==63u ||
            leaf==0u || leaf==2u || leaf==4u) {
            if(!pose_postnested_frame(b,cpu,jp,far,leaf<=4u?2u:0u) ||
               !bytes(b,sub+23u,(const uint8_t[]){0x80,0x1f},2) ||
               !bytes(b,sub+56u,(const uint8_t[]){0xa9,0x0c,0xa2,0x80,0x20,
                   (uint8_t)setup,(uint8_t)(setup>>8),0x20,
                   (uint8_t)render,(uint8_t)(render>>8)},10) ||
               !bytes(b,setup,(const uint8_t[]){0x85,0x07,0x86,0x09,0x60},5)) return false;
            TheronV1ColdCpu c=*cpu; unsigned n;
            if(off==23u) { c.pc=sub+56u; n=4; }
            else if(off==56u) { c.a=12; nz(&c,c.a); c.pc+=2; n=2; }
            else if(off==58u) { c.x=0x80; nz(&c,c.x); c.pc+=2; n=2; }
            else if(off==60u || off==63u) {
                uint16_t raw=c.pc+2u;
                if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
                c.pc=off==60u?setup:render; n=7;
            } else if(leaf==0u || leaf==2u) {
                if(!wr(b,leaf==0u?0x2007u:0x2009u,leaf==0u?c.a:c.x)) return false;
                c.pc+=2; n=4;
            } else {
                uint8_t lo,hi;
                if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
                c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
            }
            *cpu=c; *cycles=n; return true;
        }
    }
    if(far && cpu) {
        uint8_t sp=(uint8_t)(far->entry_sp-17u);
        if((jp && cpu->pc>=0xa37bu && cpu->pc<=0xa3fau &&
            pose_jp_tile_vdc_step(b,cpu,cycles,sp,far)) ||
           (!jp && cpu->pc>=0xa1f7u && cpu->pc<=0xa276u &&
            pose_us_tile_vdc_step(b,cpu,cycles,sp,far)) ||
           (jp && cpu->pc>=0xa357u && cpu->pc<0xa37bu &&
            pose_jp_tile_setup_step(b,cpu,cycles,sp,far)) ||
           (jp && cpu->pc==0xa37bu && pose_jp_tile_select_step(b,cpu,cycles,sp,far)) ||
           (jp && cpu->pc>=0xa209u && cpu->pc<=0xa236u &&
            pose_jp_glyph_copy_step(b,cpu,cycles,sp,far)) ||
           (!jp && cpu->pc==0xa1f7u &&
            pose_us_tile_select_step(b,cpu,cycles,sp,far)) ||
           (jp && cpu->pc>=0xa19au && cpu->pc<=0xa208u &&
            pose_jp_normalize_step(b,cpu,cycles,sp,far)) ||
           (!jp && cpu->pc>=0xa1d3u && cpu->pc<0xa1f7u &&
            pose_us_tile_setup_step(b,cpu,cycles,sp,far)) ||
           (!jp && cpu->pc>=0xa156u && cpu->pc<=0xa171u &&
            pose_us_rows_step(b,cpu,cycles,sp,far)) ||
           (!jp && cpu->pc>=0xa172u && cpu->pc<=0xa178u &&
            pose_us_rows_entry_step(b,cpu,cycles,sp,far)) ||
           (!jp && cpu->pc>=0x44f7u && cpu->pc<=0x4500u &&
            pose_us_nested_mapper_step(b,cpu,cycles,sp,far)) ||
           (jp && cpu->pc==0xa197u && cpu->sp==(uint8_t)(sp-3u) &&
            pose_nested_glyph_frame(b,true,sp,far) &&
            gr_code(b,0xa197u,(const uint8_t[]){0x20,0x60,0xe0},3) &&
            gr_jsr(b,cpu,0xe060u) && (*cycles=7u)) ||
           (jp && cpu->pc>=0xa144u && cpu->pc<=0xa18eu &&
            pose_jp_dispatch_step(b,cpu,cycles,sp,far)) ||
           (!jp && cpu->pc>=0xa132u && cpu->pc<=0xa153u &&
            pose_us_address_step(b,cpu,cycles,sp,far)) ||
           pose_nested_glyph_step(b,cpu,cycles,jp,sp,far) ||
           pose_nested_glyph_tail_step(b,cpu,cycles,jp,sp,far)) return true;
    }
    if(pose_extra_glyph_step(b,cpu,cycles,jp,far)) return true;
    if(pose_glyph_return_step(b,cpu,jp,far,cycles)) return true;
    if(pose_glyph_step(b,cpu,jp,far,cycles)) return true;
    if(pose_renderer_step(b,cpu,jp,far,cycles)) return true;
    if(pose_bitmap_product_tail_step(b,cpu,jp,far,cycles)) return true;
    if(pose_bitmap_builder_step(b,cpu,jp,far,cycles)) return true;
    if(pose_bitmap_type_step(b,cpu,jp,far,cycles)) return true;
    if(pose_bitmap_inline_step(b,cpu,jp,far,cycles)) return true;
    if(pose_bitmap_body_step(b,cpu,jp,far,cycles)) return true;
    if(pose_draw_sub_step(b,cpu,jp,far,cycles)) return true;
    uint16_t service=jp?0x58ffu:0x5901u, result=jp?0x58d1u:0x58d3u;
    unsigned svc=(uint16_t)(cpu->pc-service), res=(uint16_t)(cpu->pc-result);
    uint16_t range=jp?0x58c6u:0x58c8u;
    unsigned ro=(uint16_t)(cpu->pc-range);
    if (svc==0 || svc==2 || svc==4 || svc==6 || svc==8 || svc==10 ||
        svc==12 || svc==14 || ro==0 || ro==1 || ro==3 || ro==5 || ro==7 ||
        ro==9 || ro==11 || res==0 || res==2 || res==3 || res==5) {
        uint8_t lo,hi;
        if (!bytes(b,service,(const uint8_t[]){0xc9,0x10,0x90,0xce,0xc9,0x58,0xf0,0xca,
                0xa0,0x41,0x84,0x8a,0xa0,0x4d,0x80,0xb7},16) ||
            !bytes(b,range,(const uint8_t[]){0xc8,0x84,0x8b,0xc5,0x8a,0x90,0x07,
                0xc5,0x8b,0xb0,0x03,0xa9,0x01,0x60,0xa9,0x00,0x60},17) ||
            !bytes(b,draw+21u,(const uint8_t[]){0x20,(uint8_t)service,(uint8_t)(service>>8)},3))
            return false;
        bool scan_service=cpu->sp==(uint8_t)(far->entry_sp-12u) &&
            word(b,pose_stack(cpu->sp,1),jp?0xdbebu:0xdbfeu) &&
            (word(b,pose_stack(cpu->sp,4),jp?0xdc41u:0xdc54u) ||
             word(b,pose_stack(cpu->sp,4),jp?0xdc57u:0xdc6au) ||
             word(b,pose_stack(cpu->sp,4),jp?0xdc75u:0xdc88u) ||
             word(b,pose_stack(cpu->sp,4),jp?0xdcaeu:0xdcc1u));
        unsigned shift=scan_service?3u:0u;
        if ((!scan_service && (cpu->sp!=(uint8_t)(far->entry_sp-9u) ||
             !word(b,pose_stack(cpu->sp,1),draw+23u))) ||
            !word(b,pose_stack(cpu->sp,3u+shift),jp?0x4577u:0x457du) ||
            !word(b,pose_stack(cpu->sp,5u+shift),target+49u) ||
            !word(b,pose_stack(cpu->sp,7u+shift),jp?0x4621u:0x4627u) ||
            !pose_saved_bank(b,cpu->sp,9u+shift) ||
            !word(b,pose_stack(cpu->sp,10u+shift),0xc2d9u)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        if (cpu->pc==service) { cmp(&c,c.a,0x10); c.pc+=2; n=2; }
        else if (cpu->pc==service+2u) {
            if (!(c.p&1u)) { c.pc=result; n=4; } else { c.pc+=2; n=2; }
        } else if (cpu->pc==service+4u) { cmp(&c,c.a,0x58); c.pc+=2; n=2; }
        else if (cpu->pc==service+6u) {
            if (c.p&2u) { c.pc=result; n=4; } else { c.pc+=2; n=2; }
        } else if (cpu->pc==service+8u || cpu->pc==service+12u) {
            c.y=cpu->pc==service+8u?0x41:0x4d; nz(&c,c.y); c.pc+=2; n=2;
        } else if (cpu->pc==service+10u) {
            if (!wr(b,0x208a,c.y)) return false;
            c.pc+=2; n=4;
        } else if (cpu->pc==service+14u) { c.pc=range; n=4; }
        else if (cpu->pc==range) { ++c.y; nz(&c,c.y); ++c.pc; n=2; }
        else if (cpu->pc==range+1u) {
            if (!wr(b,0x208b,c.y)) return false;
            c.pc+=2; n=4;
        } else if (cpu->pc==range+3u || cpu->pc==range+7u) {
            uint8_t v;
            if (!rd(b,cpu->pc==range+3u?0x208au:0x208bu,&v)) return false;
            cmp(&c,c.a,v); c.pc+=2; n=4;
        } else if (cpu->pc==range+5u || cpu->pc==range+9u) {
            bool take=cpu->pc==range+5u?!(c.p&1u):!!(c.p&1u);
            if (take) { c.pc=result+3u; n=4; }
            else { c.pc+=2; n=2; }
        } else if (cpu->pc==result || cpu->pc==result+3u) {
            c.a=cpu->pc==result?1:0; nz(&c,c.a); c.pc+=2; n=2;
        } else if (cpu->pc==result+2u || cpu->pc==result+5u) {
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        } else return false;
        *cpu=c; *cycles=n; return true;
    }
    if (jp && cpu->pc>=0x5b60u && cpu->pc<=0x5b96u) {
        uint8_t root=(uint8_t)(far->entry_sp-9u), bank;
        if ((!word(b,pose_stack(root,1),0xdc3au) &&
             !word(b,pose_stack(root,1),0xdc51u) &&
             !word(b,pose_stack(root,1),0xdc6cu)) ||
            !word(b,pose_stack(root,3),0x4577u) ||
            !word(b,pose_stack(root,5),0xd91du) ||
            !word(b,pose_stack(root,7),0x4621u) ||
            !rd(b,pose_stack(root,9),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(root,10),0xc2d9u)) return false;
        return theron_v1_startup_5b60_step(b,cpu,cycles,true);
    }
    if (!jp && cpu->pc>=0x5b62u && cpu->pc<=0x5b98u) {
        uint8_t root=(uint8_t)(far->entry_sp-9u), bank;
        if ((!word(b,pose_stack(root,1),0xdc4du) &&
             !word(b,pose_stack(root,1),0xdc64u) &&
             !word(b,pose_stack(root,1),0xdc7fu)) ||
            !word(b,pose_stack(root,3),0x457du) ||
            !word(b,pose_stack(root,5),0xd930u) ||
            !word(b,pose_stack(root,7),0x4627u) ||
            !rd(b,pose_stack(root,9),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(root,10),0xc2d9u)) return false;
        return theron_v1_startup_5b60_step(b,cpu,cycles,false);
    }
    /* $DBE3 is called from either scan site. The saved X/A and
     * the original pose frame stay on the stack across its children. */
    if (jp && cpu->pc>=0xdbe3u && cpu->pc<=0xdbf9u) {
        uint8_t root=(uint8_t)(far->entry_sp-9u), bank, expected;
        if (!word(b,pose_stack(root,1),0xdc41u) &&
            !word(b,pose_stack(root,1),0xdc57u) &&
            !word(b,pose_stack(root,1),0xdc75u) &&
            !word(b,pose_stack(root,1),0xdcaeu)) return false;
        if (!word(b,pose_stack(root,3),0x4577u) ||
            !word(b,pose_stack(root,5),0xd91du) ||
            !word(b,pose_stack(root,7),0x4621u) ||
            !rd(b,pose_stack(root,9),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(root,10),0xc2d9u) ||
            !bytes(b,0xdbe3u,(const uint8_t[]){0xda,0x20,0xe4,0x5b,0xfa,0x48,
              0x20,0xff,0x58,0xf0,0x08,0x68,0x20,0xcc,0x5c,0xa9,0x01,
              0x80,0x03,0x68,0xa9,0x00,0x60},23)) return false;
        switch(cpu->pc) {
        case 0xdbe3: case 0xdbe8: case 0xdbef: case 0xdbf2: case 0xdbf4:
        case 0xdbf7: case 0xdbf9: expected=root; break;
        case 0xdbe4: case 0xdbe7: case 0xdbe9: case 0xdbec: case 0xdbee:
        case 0xdbf6: expected=(uint8_t)(root-1u); break;
        default: return false;
        }
        if (cpu->sp!=expected) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
        switch(c.pc) {
        case 0xdbe3: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
        case 0xdbe4: case 0xdbe9: case 0xdbef: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xdbe4u?0x5be4u:c.pc==0xdbe9u?0x58ffu:0x5cccu;
            n=7; break;
        }
        case 0xdbe7: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
        case 0xdbe8: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 0xdbec: if(c.p&2u) {c.pc=0xdbf6; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdbee: case 0xdbf6:
            if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
        case 0xdbf2: case 0xdbf7: c.a=c.pc==0xdbf2u?1u:0u;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdbf4: c.pc=0xdbf9; n=4; break;
        case 0xdbf9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* $DBE3 is called from either scan site. The saved X/A and
     * the original pose frame stay on the stack across its children. */
    if (!jp && cpu->pc>=0xdbf6u && cpu->pc<=0xdc0cu) {
        uint8_t root=(uint8_t)(far->entry_sp-9u), bank, expected;
        if (!word(b,pose_stack(root,1),0xdc54u) &&
            !word(b,pose_stack(root,1),0xdc6au) &&
            !word(b,pose_stack(root,1),0xdc88u) &&
            !word(b,pose_stack(root,1),0xdcc1u)) return false;
        if (!word(b,pose_stack(root,3),0x457du) ||
            !word(b,pose_stack(root,5),0xd930u) ||
            !word(b,pose_stack(root,7),0x4627u) ||
            !rd(b,pose_stack(root,9),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(root,10),0xc2d9u) ||
            !bytes(b,0xdbf6u,(const uint8_t[]){0xda,0x20,0xe6,0x5b,0xfa,0x48,0x20,0x01,0x59,0xf0,0x08,0x68,0x20,0xce,0x5c,0xa9,0x01,0x80,0x03,0x68,0xa9,0x00,0x60},23)) return false;
        switch(cpu->pc) {
        case 0xdbf6: case 0xdbfb: case 0xdc02: case 0xdc05: case 0xdc07:
        case 0xdc0a: case 0xdc0c: expected=root; break;
        case 0xdbf7: case 0xdbfa: case 0xdbfc: case 0xdbff: case 0xdc01:
        case 0xdc09: expected=(uint8_t)(root-1u); break;
        default: return false;
        }
        if (cpu->sp!=expected) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
        switch(c.pc) {
        case 0xdbf6: if(!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
        case 0xdbf7: case 0xdbfc: case 0xdc02: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xdbf7u?0x5be6u:c.pc==0xdbfcu?0x5901u:0x5cceu;
            n=7; break;
        }
        case 0xdbfa: if(!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
        case 0xdbfb: if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 0xdbff: if(c.p&2u) {c.pc=0xdc09; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc01: case 0xdc09:
            if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
        case 0xdc05: case 0xdc0a: c.a=c.pc==0xdc05u?1u:0u;
            nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdc07: c.pc=0xdc0c; n=4; break;
        case 0xdc0c: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The JP draw returns from $5C73 to the scan loop at $DC2B.
     * Its enclosing draw, far gateway and pose frames remain live. */
    if (!jp && cpu->pc>=0xdc3eu && cpu->pc<=0xdc6eu) {
        uint8_t bank;
        uint8_t sp=cpu->sp;
        if (sp!=(uint8_t)(far->entry_sp-7u) ||
            !word(b,pose_stack(sp,1),0x457du) ||
            !word(b,pose_stack(sp,3),0xd930u) ||
            !word(b,pose_stack(sp,5),0x4627u) ||
            !rd(b,pose_stack(sp,7),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(sp,8),0xc2d9u) ||
            !bytes(b,0xdc3e,(const uint8_t[]){0x82,0x86,0xb8,0xe4,0xda,0xb0,0x2b,0x8a,0x1a,0xc5,0xbb,0xf0,0x20,0x20,0x62,0x5b,0x8a,0x0a,0xaa,0xe8,0x20,0xf6,0xdb,0xf0,0x07,0xa6,0xb8,0x20,0xe3,0x45,0x85,0x6c,0xa6,0xb8,0xa9,0x00,0x20,0x64,0x5b,0x8a,0x0a,0xaa,0x20,0xf6,0xdb,0xa6,0xb8,0xe8,0x80,0xcf},50)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n=0; uint8_t v;
        switch(c.pc) {
        case 0xdc3e: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
        case 0xdc3f: if(!wr(b,0x20b8,c.x)) return false; c.pc+=2; n=4; break;
        case 0xdc41:
            if(!rd(b,0x20da,&v)) return false;
            c.p=(uint8_t)((c.p&~1u)|(c.x>=v)); nz(&c,(uint8_t)(c.x-v));
            c.pc+=2; n=4; break;
        case 0xdc43: if(c.p&1u) {c.pc=0xdc70; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc45: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc46: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc47:
            if(!rd(b,0x20bb,&v)) return false;
            cmp(&c,c.a,v); c.pc+=2; n=4; break;
        case 0xdc49: if(c.p&2u) {c.pc=0xdc6b; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc4b: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0x5b62; n=7; break;
        }
        case 0xdc4e: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc4f: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc50: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc51: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc52: case 0xdc68: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0xdbf6; n=7; break;
        }
        case 0xdc55: if(c.p&2u) {c.pc=0xdc5e; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc57: case 0xdc5e: case 0xdc6b:
            if(!rd(b,0x20b8,&c.x)) return false;
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdc59: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0x45e3; n=7; break;
        }
        case 0xdc60: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdc62: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0x5b64; n=7; break;
        }
        case 0xdc65: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc66: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc67: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc6d: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc6e: c.pc=0xdc3f; n=4; break;
        default: return false; /* Separate owners for the remaining calls. */
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The JP draw returns from $5C73 to the scan loop at $DC2B.
     * Its enclosing draw, far gateway and pose frames remain live. */
    if (jp && cpu->pc>=0xdc2bu && cpu->pc<=0xdc5bu) {
        uint8_t bank;
        uint8_t sp=cpu->sp;
        if (sp!=(uint8_t)(far->entry_sp-7u) ||
            !word(b,pose_stack(sp,1),0x4577u) ||
            !word(b,pose_stack(sp,3),0xd91du) ||
            !word(b,pose_stack(sp,5),0x4621u) ||
            !rd(b,pose_stack(sp,7),&bank) || bank!=0x6eu ||
            !word(b,pose_stack(sp,8),0xc2d9u) ||
            !bytes(b,0xdc2bu,(const uint8_t[]){
              0x82,0x86,0xb8,0xe4,0xda,0xb0,0x2b,0x8a,0x1a,0xc5,0xbb,0xf0,
              0x20,0x20,0x60,0x5b,0x8a,0x0a,0xaa,0xe8,0x20,0xe3,0xdb,0xf0,
              0x07,0xa6,0xb8,0x20,0xdd,0x45,0x77,0x6c,0xa6,0xb8,0xa9,0x00,
              0x20,0x62,0x5b,0x8a,0x0a,0xaa,0x20,0xe3,0xdb,0xa6,0xb8,0xe8,
              0x80,0xcf},50)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n=0; uint8_t v;
        switch(c.pc) {
        case 0xdc2b: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
        case 0xdc2c: if(!wr(b,0x20b8,c.x)) return false; c.pc+=2; n=4; break;
        case 0xdc2e:
            if(!rd(b,0x20da,&v)) return false;
            c.p=(uint8_t)((c.p&~1u)|(c.x>=v)); nz(&c,(uint8_t)(c.x-v));
            c.pc+=2; n=4; break;
        case 0xdc30: if(c.p&1u) {c.pc=0xdc5d; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc32: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc33: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc34:
            if(!rd(b,0x20bb,&v)) return false;
            cmp(&c,c.a,v); c.pc+=2; n=4; break;
        case 0xdc36: if(c.p&2u) {c.pc=0xdc58; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc38: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0x5b60; n=7; break;
        }
        case 0xdc3b: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc3c: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc3d: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc3e: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc3f: case 0xdc55: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0xdbe3; n=7; break;
        }
        case 0xdc42: if(c.p&2u) {c.pc=0xdc4b; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc44: case 0xdc4b: case 0xdc58:
            if(!rd(b,0x20b8,&c.x)) return false;
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdc46: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0x45dd; n=7; break;
        }
        case 0xdc4d: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdc4f: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=0x5b62; n=7; break;
        }
        case 0xdc52: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc53: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc54: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc5a: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc5b: c.pc=0xdc2c; n=4; break;
        default: return false; /* Separate owners for the remaining calls. */
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The alternate pose scan keeps the same far frame as the first
     * scan. Its row counters and calls are owned by this source block. */
    if (jp && cpu->pc>=0xdc5du && cpu->pc<=0xdc8eu) {
        uint8_t bank;
        uint8_t sp=cpu->sp;
        static const uint8_t code[]={
          0xa6,0xbb,0xf0,0x67,0xca,0x86,0xb8,0x64,0xba,0xa9,0x00,0x85,0xb9,
          0x20,0x62,0x5b,0xa5,0xb9,0x18,0x69,0x08,0xaa,0x20,0xe3,0xdb,
          0xf0,0x0f,0xe6,0xba,0xa5,0xb9,0xc9,0x01,0xd0,0x07,0xa6,0xb8,
          0x20,0xdd,0x45,0x77,0x6c,0xa6,0xb8,0xa5,0xb9,0x1a,0xc9,0x1e,0x90,0xd8};
        if(sp!=(uint8_t)(far->entry_sp-7u) ||
           !word(b,pose_stack(sp,1),0x4577u) ||
           !word(b,pose_stack(sp,3),0xd91du) ||
           !word(b,pose_stack(sp,5),0x4621u) ||
           !rd(b,pose_stack(sp,7),&bank) || bank!=0x6eu ||
           !word(b,pose_stack(sp,8),0xc2d9u) ||
           !bytes(b,0xdc5du,code,sizeof code)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
        switch(c.pc) {
        case 0xdc5d: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdc5f: if(c.p&2u) {c.pc=0xdcc8; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc61: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc62: if(!wr(b,0x20b8,c.x)) return false; c.pc+=2; n=4; break;
        case 0xdc64: if(!wr(b,0x20ba,0)) return false; c.pc+=2; n=4; break;
        case 0xdc66: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdc68: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
        case 0xdc6a: case 0xdc73: case 0xdc82: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xdc6au?0x5b62u:c.pc==0xdc73u?0xdbe3u:0x45ddu;
            n=7; break;
        }
        case 0xdc6d: case 0xdc7a: case 0xdc89:
            if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdc6f: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xdc70: adc(&c,8); c.pc+=2; n=2; break;
        case 0xdc72: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc76: if(c.p&2u) {c.pc=0xdc87; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc78: if(!rd(b,0x20ba,&v)) return false; ++v;
            if(!wr(b,0x20ba,v)) return false; nz(&c,v); c.pc+=2; n=6; break;
        case 0xdc7c: cmp(&c,c.a,1); c.pc+=2; n=2; break;
        case 0xdc7e: if(!(c.p&2u)) {c.pc=0xdc87; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc80: case 0xdc87:
            if(!rd(b,0x20b8,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdc8b: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc8c: cmp(&c,c.a,0x1e); c.pc+=2; n=2; break;
        case 0xdc8e: if(!(c.p&1u)) {c.pc=0xdc68; n=4;} else {c.pc+=2; n=2;} break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if(jp && cpu->pc>=0xdc90u && cpu->pc<=0xdccbu) {
        uint8_t sp=cpu->sp,bank,v,lo,hi;
        if(!word(b,pose_stack(sp,1),0x4577u) ||
           !word(b,pose_stack(sp,3),0xd91du) ||
           !word(b,pose_stack(sp,5),0x4621u) ||
           !rd(b,pose_stack(sp,7),&bank) || bank!=0x6eu ||
           !word(b,pose_stack(sp,8),0xc2d9u) ||
           !bytes(b,0xdc90u,(const uint8_t[]){
            0xad,0x09,0x2e,0xc9,0x04,0xd0,0x23,0x62,0x85,0xb9,0x0a,0xa8,
            0xb9,0x0a,0x2e,0x85,0x36,0xb9,0x0b,0x2e,0x85,0x37,0xa5,0xb9,
            0x18,0x69,0x26,0xaa,0x20,0xe3,0xdb,0xf0,0x02,0xe6,0xba,0xa5,
            0xb9,0x1a,0xc9,0x08,0x90,0xde,0xa5,0xba,0xf0,0x0a,0xa6,0xb8,
            0xa9,0x40,0x20,0xa3,0x5b,0x20,0xfb,0xd9,0xee,0x26,0x29,0x60},60))
            return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        switch(c.pc) {
        case 0xdc90: if(!rd(b,0x2e09,&c.a)) return false; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdc93: cmp(&c,c.a,4); c.pc+=2; n=2; break;
        case 0xdc95: if(!(c.p&2u)) {c.pc=0xdcba; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc97: c.a=0; ++c.pc; n=2; break;
        case 0xdc98: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
        case 0xdc9a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc9b: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xdc9c: case 0xdca1:
            if(!rd(b,(uint16_t)((c.pc==0xdc9c?0x2e0au:0x2e0bu)+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdc9f: case 0xdca4:
            if(!wr(b,c.pc==0xdc9f?0x2036:0x2037,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xdca6: case 0xdcb3: if(!rd(b,0x20b9,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdca8: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xdca9: adc(&c,0x26); c.pc+=2; n=2; break;
        case 0xdcab: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdcac: case 0xdcc5: case 0xdcc2: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xdcac?0xdbe3u:c.pc==0xdcc2?0x5ba3u:0xd9fbu;
            n=7; break;
        }
        case 0xdcaf: if(c.p&2u) {c.pc=0xdcb3; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdcb1: if(!rd(b,0x20ba,&v)) return false; ++v;
            if(!wr(b,0x20ba,v)) return false; nz(&c,v); c.pc+=2; n=6; break;
        case 0xdcb5: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdcb6: cmp(&c,c.a,8); c.pc+=2; n=2; break;
        case 0xdcb8: if(!(c.p&1u)) {c.pc=0xdc98; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdcba: if(!rd(b,0x20ba,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdcbc: if(c.p&2u) {c.pc=0xdcc8; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdcbe: if(!rd(b,0x20b8,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdcc0: c.a=0x40; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdcc8: if(!rd(b,0x2926,&v)) return false; ++v;
            if(!wr(b,0x2926,v)) return false; nz(&c,v); c.pc+=3; n=7; break;
        case 0xdccb: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The alternate pose scan keeps the same far frame as the first
     * scan. Its row counters and calls are owned by this source block. */
    if (!jp && cpu->pc>=0xdc70u && cpu->pc<=0xdca1u) {
        uint8_t bank;
        uint8_t sp=cpu->sp;
        static const uint8_t code[]={0xa6,0xbb,0xf0,0x67,0xca,0x86,0xb8,0x64,0xba,0xa9,0x00,0x85,0xb9,0x20,0x64,0x5b,0xa5,0xb9,0x18,0x69,0x08,0xaa,0x20,0xf6,0xdb,0xf0,0x0f,0xe6,0xba,0xa5,0xb9,0xc9,0x01,0xd0,0x07,0xa6,0xb8,0x20,0xe3,0x45,0x85,0x6c,0xa6,0xb8,0xa5,0xb9,0x1a,0xc9,0x1e};
        if(sp!=(uint8_t)(far->entry_sp-7u) ||
           !word(b,pose_stack(sp,1),0x457du) ||
           !word(b,pose_stack(sp,3),0xd930u) ||
           !word(b,pose_stack(sp,5),0x4627u) ||
           !rd(b,pose_stack(sp,7),&bank) || bank!=0x6eu ||
           !word(b,pose_stack(sp,8),0xc2d9u) ||
           !bytes(b,0xdc70u,code,sizeof code)) return false;
        TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v;
        switch(c.pc) {
        case 0xdc70: if(!rd(b,0x20bb,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdc72: if(c.p&2u) {c.pc=0xdcdb; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc74: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc75: if(!wr(b,0x20b8,c.x)) return false; c.pc+=2; n=4; break;
        case 0xdc77: if(!wr(b,0x20ba,0)) return false; c.pc+=2; n=4; break;
        case 0xdc79: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdc7b: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
        case 0xdc7d: case 0xdc86: case 0xdc95: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xdc7du?0x5b64u:c.pc==0xdc86u?0xdbf6u:0x45e3u;
            n=7; break;
        }
        case 0xdc80: case 0xdc8d: case 0xdc9c:
            if(!rd(b,0x20b9,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdc82: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xdc83: adc(&c,8); c.pc+=2; n=2; break;
        case 0xdc85: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdc89: if(c.p&2u) {c.pc=0xdc9a; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc8b: if(!rd(b,0x20ba,&v)) return false; ++v;
            if(!wr(b,0x20ba,v)) return false; nz(&c,v); c.pc+=2; n=6; break;
        case 0xdc8f: cmp(&c,c.a,1); c.pc+=2; n=2; break;
        case 0xdc91: if(!(c.p&2u)) {c.pc=0xdc9a; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdc93: case 0xdc9a:
            if(!rd(b,0x20b8,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdc9e: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdc9f: cmp(&c,c.a,0x1e); c.pc+=2; n=2; break;
        case 0xdca1: if(!(c.p&1u)) {c.pc=0xdc7b; n=4;} else {c.pc+=2; n=2;} break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if(!jp && cpu->pc>=0xdca3u && cpu->pc<=0xdcdeu) {
        uint8_t sp=cpu->sp,bank,v,lo,hi;
        if(!word(b,pose_stack(sp,1),0x457du) ||
           !word(b,pose_stack(sp,3),0xd930u) ||
           !word(b,pose_stack(sp,5),0x4627u) ||
           !rd(b,pose_stack(sp,7),&bank) || bank!=0x6eu ||
           !word(b,pose_stack(sp,8),0xc2d9u) ||
           !bytes(b,0xdca3u,(const uint8_t[]){0xad,0x0a,0x2e,0xc9,0x04,0xd0,0x23,0x62,0x85,0xb9,0x0a,0xa8,0xb9,0x0b,0x2e,0x85,0x36,0xb9,0x0c,0x2e,0x85,0x37,0xa5,0xb9,0x18,0x69,0x26,0xaa,0x20,0xf6,0xdb,0xf0,0x02,0xe6,0xba,0xa5,0xb9,0x1a,0xc9,0x08,0x90,0xde,0xa5,0xba,0xf0,0x0a,0xa6,0xb8,0xa9,0x40,0x20,0xa5,0x5b,0x20,0x0e,0xda,0xee,0x26,0x29,0x60},60))
            return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        switch(c.pc) {
        case 0xdca3: if(!rd(b,0x2e0a,&c.a)) return false; nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdca6: cmp(&c,c.a,4); c.pc+=2; n=2; break;
        case 0xdca8: if(!(c.p&2u)) {c.pc=0xdccd; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdcaa: c.a=0; ++c.pc; n=2; break;
        case 0xdcab: if(!wr(b,0x20b9,c.a)) return false; c.pc+=2; n=4; break;
        case 0xdcad: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdcae: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 0xdcaf: case 0xdcb4:
            if(!rd(b,(uint16_t)((c.pc==0xdcaf?0x2e0bu:0x2e0cu)+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xdcb2: case 0xdcb7:
            if(!wr(b,c.pc==0xdcb2?0x2036:0x2037,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xdcb9: case 0xdcc6: if(!rd(b,0x20b9,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdcbb: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xdcbc: adc(&c,0x26); c.pc+=2; n=2; break;
        case 0xdcbe: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xdcbf: case 0xdcd8: case 0xdcd5: {
            uint16_t raw=c.pc+2u;
            if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xdcbf?0xdbf6u:c.pc==0xdcd5?0x5ba5u:0xda0eu;
            n=7; break;
        }
        case 0xdcc2: if(c.p&2u) {c.pc=0xdcc6; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdcc4: if(!rd(b,0x20ba,&v)) return false; ++v;
            if(!wr(b,0x20ba,v)) return false; nz(&c,v); c.pc+=2; n=6; break;
        case 0xdcc8: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xdcc9: cmp(&c,c.a,8); c.pc+=2; n=2; break;
        case 0xdccb: if(!(c.p&1u)) {c.pc=0xdcab; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdccd: if(!rd(b,0x20ba,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xdccf: if(c.p&2u) {c.pc=0xdcdb; n=4;} else {c.pc+=2; n=2;} break;
        case 0xdcd1: if(!rd(b,0x20b8,&c.x)) return false; nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xdcd3: c.a=0x40; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xdcdb: if(!rd(b,0x2926,&v)) return false; ++v;
            if(!wr(b,0x2926,v)) return false; nz(&c,v); c.pc+=3; n=7; break;
        case 0xdcde: if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if(jp && (cpu->pc==0x5ba3u || cpu->pc==0x5ba6u || cpu->pc==0x5ba9u)) {
        uint8_t sp=cpu->sp,bank,v,lo,hi;
        if(sp!=(uint8_t)(far->entry_sp-9u) ||
           !word(b,pose_stack(sp,1),0xdcc4u) ||
           !word(b,pose_stack(sp,3),0x4577u) ||
           !word(b,pose_stack(sp,5),0xd91du) ||
           !word(b,pose_stack(sp,7),0x4621u) ||
           !rd(b,pose_stack(sp,9),&bank) || bank!=0x6eu ||
           !word(b,pose_stack(sp,10),0xc2d9u) ||
           !bytes(b,0xdcc2u,(const uint8_t[]){0x20,0xa3,0x5b},3) ||
           !bytes(b,0x5ba3u,(const uint8_t[]){0x1d,0x6f,0x29,0x9d,0x6f,0x29,0x60},7))
            return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        uint16_t addr=(uint16_t)(0x296fu+c.x);
        if(c.pc==0x5ba3u) { if(!rd(b,addr,&v)) return false;
            c.a|=v; nz(&c,c.a); c.pc+=3; n=5; }
        else if(c.pc==0x5ba6u) { if(!wr(b,addr,c.a)) return false; c.pc+=3; n=5; }
        else { if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; }
        *cpu=c; *cycles=n; return true;
    }
    if(!jp && (cpu->pc==0x5ba5u || cpu->pc==0x5ba8u || cpu->pc==0x5babu)) {
        uint8_t sp=cpu->sp,bank,v,lo,hi;
        if(sp!=(uint8_t)(far->entry_sp-9u) ||
           !word(b,pose_stack(sp,1),0xdcd7u) ||
           !word(b,pose_stack(sp,3),0x457du) ||
           !word(b,pose_stack(sp,5),0xd930u) ||
           !word(b,pose_stack(sp,7),0x4627u) ||
           !rd(b,pose_stack(sp,9),&bank) || bank!=0x6eu ||
           !word(b,pose_stack(sp,10),0xc2d9u) ||
           !bytes(b,0xdcd5u,(const uint8_t[]){0x20,0xa5,0x5b},3) ||
           !bytes(b,0x5ba5u,(const uint8_t[]){0x1d,0x70,0x29,0x9d,0x70,0x29,0x60},7))
            return false;
        TheronV1ColdCpu c=*cpu; unsigned n;
        uint16_t addr=(uint16_t)(0x2970u+c.x);
        if(c.pc==0x5ba5u) { if(!rd(b,addr,&v)) return false;
            c.a|=v; nz(&c,c.a); c.pc+=3; n=5; }
        else if(c.pc==0x5ba8u) { if(!wr(b,addr,c.a)) return false; c.pc+=3; n=5; }
        else { if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; }
        *cpu=c; *cycles=n; return true;
    }
    unsigned off=(uint16_t)(cpu->pc-draw);
    uint16_t second=jp?0x4578u:0x457eu;
    unsigned tail=(uint16_t)(cpu->pc-second);
    bool restore=tail==0 || tail==2 || tail==4 || tail==6 || tail==9 ||
        tail==12 || tail==13 || tail==14 || tail==16 || tail==19 ||
        tail==21 || tail==22 || tail==25 || tail==27 || tail==34 ||
        tail==36 || tail==38;
    bool post=off==36 || off==38 || off==40 || off==43 || off==46;
    if (!restore && !post && off!=0 && off!=4 && off!=6 && off!=8 && off!=10 &&
        off!=13 && off!=15 && off!=16 && off!=19 && off!=21 && off!=24 && off!=33) return false;
    uint32_t h=UINT32_C(2166136261); uint8_t v,lo,hi;
    for (unsigned i=0;i<48;i++) {
        if (!rd(b,draw+i,&v)) return false;
        h=(h^v)*UINT32_C(16777619);
    }
    if (h!=(jp?UINT32_C(0x18a0a60d):UINT32_C(0x1bb41f38))) return false;
    if (restore) {
        h=UINT32_C(2166136261);
        for (unsigned i=0;i<39;i++) {
            if (!rd(b,second+i,&v)) return false;
            if (i==28u || i==32u) v=0; /* self-modified TDD operands */
            h=(h^v)*UINT32_C(16777619);
        }
        if (h!=(jp?UINT32_C(0x1fddd727):UINT32_C(0xbee873c9))) return false;
    }
    bool initial=!restore && off==0;
    unsigned extra=initial || restore?0u:2u;
    if (cpu->sp!=(uint8_t)(far->entry_sp-5u-extra) ||
        (!initial && !restore && !word(b,pose_stack(cpu->sp,1),jp?0x4577u:0x457du)) ||
        !word(b,pose_stack(cpu->sp,1u+extra),target+49u) ||
        !word(b,pose_stack(cpu->sp,3u+extra),jp?0x4621u:0x4627u) ||
        !pose_saved_bank(b,cpu->sp,5u+extra) ||
        !word(b,pose_stack(cpu->sp,6u+extra),0xc2d9u)) return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0;
    if (restore) switch (tail) {
    case 0: if (!wr(b,0x20d8,c.a)) return false; c.pc+=2; n=4; break;
    case 2: if (!wr(b,0x20d9,c.y)) return false; c.pc+=2; n=4; break;
    case 4: if (!rd(b,0x20d6,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
    case 6: if (!rd(b,(uint16_t)(0x22ffu+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 9: if (!wr(b,second+32u,c.a)) return false; c.pc+=3; n=5; break;
    case 12: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 13: c.p|=1u; ++c.pc; n=2; break;
    case 14: adc(&c,0xfdu); c.pc+=2; n=2; break;
    case 16: if (!wr(b,second+28u,c.a)) return false; c.pc+=3; n=5; break;
    case 19: if (!rd(b,0x20d6,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 21: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 22: if (!rd(b,second+32u,&v)) return false; adc(&c,(uint8_t)~v);
        c.pc+=3; n=5; break;
    case 25: if (!wr(b,0x20d6,c.a)) return false; c.pc+=2; n=4; break;
    case 27: {
        if (!rd(b,second+28u,&lo) || !rd(b,second+32u,&v) || !v || v>32u)
            return false;
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<v;i++) {
            uint8_t x;
            if (!rd(b,(uint16_t)(0x2300u+lo-i),&x) ||
                !wr(b,(uint16_t)(0x20bbu-i),x)) return false;
        }
        if (!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc+=7; n=17u+6u*v; break;
    }
    case 34: if (!rd(b,0x20d9,&c.y)) return false; nz(&c,c.y); c.pc+=2; n=4; break;
    case 36: if (!rd(b,0x20d8,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
    case 38: if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    } else switch (off) {
    case 0: { uint16_t raw=draw+2u;
        if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0x453au:0x4540u; n=7; break; }
    case 4: if (!rd(b,jp?0x20dbu:0x20f7u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 6: if (!wr(b,0x20bb,c.a)) return false; c.pc+=2; n=4; break;
    case 8: if (!(c.p&2u)) {c.pc=draw+16u; n=4;} else {c.pc+=2; n=2;} break;
    case 10: if (!rd(b,jp?0x2df9u:0x2dfau,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 13: if (c.p&2u) {c.pc=draw+16u; n=4;} else {c.pc+=2; n=2;} break;
    case 15: if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    case 16: if (!rd(b,jp?0x2df6u:0x2df7u,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 19: if (!wr(b,0x20ba,c.a)) return false; c.pc+=2; n=4; break;
    case 21: { uint16_t raw=draw+23u;
        if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0x58ffu:0x5901u; n=7; break; }
    case 24:
        if (c.p&2u) { c.pc=draw+49u; n=4; } else { c.pc+=2; n=2; }
        break;
    case 36:
        if(!rd(b,0x20ba,&v)) return false;
        cmp(&c,c.a,v); c.pc+=2; n=4; break;
    case 38:
        if(c.p&2u) { c.pc=draw+49u; n=4; } else { c.pc+=2; n=2; } break;
    case 40:
        if(!wr(b,jp?0x2df6:0x2df7,c.a)) return false;
        c.pc+=3; n=5; break;
    case 43:
        if(!rd(b,0x2923,&v)) return false;
        ++v; if(!wr(b,0x2923,v)) return false;
        nz(&c,v); c.pc+=3; n=7; break;
    case 46: {
        if(!bytes(b,draw+46u,(const uint8_t[]){0x20,jp?0x73:0x75,0x5c},3)) return false;
        uint16_t raw=draw+48u;
        if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0x5c73u:0x5c75u; n=7; break;
    }
    case 33: {
        uint16_t raw=draw+35u;
        if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
        c.pc=jp?0x5be4u:0x5be6u; n=7; break;
    }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
bool theron_v1_native_pose_nested_far_begin(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,const TheronV1NativePoseFar *outer,TheronV1NativePoseFar *s)
{
    uint16_t gateway=jp?0x45ddu:0x45e3u, caller=jp?0x5d97u:0x5d99u;
    uint8_t d,bank;
    if (!jp && b && b->bound && c && outer && s && !s->phase &&
        outer->phase==2u && outer->caller==0x5d4cu && outer->entry_sp==0xeeu &&
        c->pc==0x45e3u && c->sp==0xe7u && !(c->p&0x28u) &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,0x21e8u,0xc4c2u) &&
        bytes(b,0x21eau,(const uint8_t[]){0x7d,0x45,0x27,0x46,0x6e,0x50,0x5d,0xe2,0xc5},9) &&
        bytes(b,0xc4c0u,(const uint8_t[]){0x20,0xe3,0x45,0xc2,0xa0,0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60},13) &&
        pose_far_code(b,false)) {
        *s=(TheronV1NativePoseFar){.caller=0xc4c0u,.next_pc=c->pc,.entry_sp=c->sp,
            .saved_mpr6=0x6du,.phase=1};
        return true;
    }
    if (jp && b && b->bound && c && outer && s && !s->phase &&
        outer->phase==2u && outer->caller==0x5d4au && outer->entry_sp==0xeeu &&
        c->pc==0x45ddu && c->sp==0xe7u && !(c->p&0x28u) &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,0x21e8u,0xc4c2u) &&
        bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9) &&
        bytes(b,0xc4c0u,(const uint8_t[]){0x20,0xdd,0x45,0xc2,0xa0,0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60},13) &&
        pose_far_code(b,true)) {
        *s=(TheronV1NativePoseFar){.caller=0xc4c0u,.next_pc=c->pc,.entry_sp=c->sp,
            .saved_mpr6=0x6du,.phase=1};
        return true;
    }
    if (jp && b && b->bound && c && outer && s && !s->phase &&
        outer->phase==2u && outer->caller==0x5d4au && outer->entry_sp==0xeeu &&
        c->pc==0x45ddu && c->sp==0xe5u && !(c->p&0x28u) &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,0x21e6u,0x5d72u) && word(b,0x21e8u,0xc4a4u) &&
        bytes(b,0x21eau,(const uint8_t[]){0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5},9) &&
        bytes(b,0xc4a2u,(const uint8_t[]){0x20,0x70,0x5d},3) &&
        bytes(b,0x5d70u,(const uint8_t[]){0x20,0xdd,0x45,0x1d,0x71,0x60},6) &&
        pose_far_code(b,true)) {
        *s=(TheronV1NativePoseFar){.caller=0x5d70u,.next_pc=c->pc,.entry_sp=c->sp,
            .saved_mpr6=0x6du,.phase=1};
        return true;
    }
    if (!b || !b->bound || !c || !outer || !s || s->phase || outer->phase!=2 ||
        outer->caller!=0xc2d5u || c->pc!=gateway || (c->p&0x28u) ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a ||
        !rd(b,0x2000,&bank) || b->mpr[5]!=(uint8_t)(bank+8u)) return false;
    if(!jp && c->sp==(uint8_t)(outer->entry_sp-9u) &&
       (word(b,pose_stack(c->sp,1),0xdc5bu) ||
        word(b,pose_stack(c->sp,1),0xdc97u)) &&
       word(b,pose_stack(c->sp,3),0x457du) &&
       word(b,pose_stack(c->sp,5),0xd930u) &&
       word(b,pose_stack(c->sp,7),0x4627u) &&
       pose_saved_bank(b,c->sp,9) && word(b,pose_stack(c->sp,10),0xc2d9u) &&
       ((word(b,pose_stack(c->sp,1),0xdc5bu) &&
         bytes(b,0xdc59u,(const uint8_t[]){0x20,0xe3,0x45,0x85,0x6c},5)) ||
        (word(b,pose_stack(c->sp,1),0xdc97u) &&
         bytes(b,0xdc95u,(const uint8_t[]){0x20,0xe3,0x45,0x85,0x6c},5)))) {
        uint16_t caller=word(b,pose_stack(c->sp,1),0xdc5bu)?0xdc59u:0xdc95u;
        *s=(TheronV1NativePoseFar){.caller=caller,.next_pc=c->pc,.entry_sp=c->sp,
            .saved_mpr6=0x6a,.phase=1};
        return true;
    }
    if(jp && c->sp==(uint8_t)(outer->entry_sp-9u) &&
       (word(b,pose_stack(c->sp,1),0xdc48u) ||
        word(b,pose_stack(c->sp,1),0xdc84u)) &&
       word(b,pose_stack(c->sp,3),0x4577u) &&
       word(b,pose_stack(c->sp,5),0xd91du) &&
       word(b,pose_stack(c->sp,7),0x4621u) &&
       pose_saved_bank(b,c->sp,9) && word(b,pose_stack(c->sp,10),0xc2d9u) &&
       ((word(b,pose_stack(c->sp,1),0xdc48u) &&
         bytes(b,0xdc46u,(const uint8_t[]){0x20,0xdd,0x45,0x77,0x6c},5)) ||
        (word(b,pose_stack(c->sp,1),0xdc84u) &&
         bytes(b,0xdc82u,(const uint8_t[]){0x20,0xdd,0x45,0x77,0x6c},5)))) {
        uint16_t scan_caller=word(b,pose_stack(c->sp,1),0xdc48u)?0xdc46u:0xdc82u;
        *s=(TheronV1NativePoseFar){.caller=scan_caller,.next_pc=c->pc,.entry_sp=c->sp,
            .saved_mpr6=0x6a,.phase=1};
        return true;
    }
    d=(uint8_t)(outer->entry_sp-9u);
    if (c->sp!=(uint8_t)(d-4u) || !word(b,pose_stack(c->sp,1),caller+2u) ||
        !word(b,pose_stack(c->sp,3), (jp?0x5c73u:0x5c75u)+15u) ||
        !word(b,pose_stack(d,1),(jp?0xdbfau:0xdc0du)+48u) ||
        !word(b,pose_stack(d,3),jp?0x4577u:0x457du) ||
        !word(b,pose_stack(d,5),(jp?0xd8ecu:0xd8ffu)+49u) ||
        !word(b,pose_stack(d,7),jp?0x4621u:0x4627u) ||
        !pose_saved_bank(b,d,9) || !word(b,pose_stack(d,10),0xc2d9u) ||
        !bytes(b,caller,(const uint8_t[]){0x20,(uint8_t)gateway,0x45,0xb3,0xdd,0x60},6) ||
        !pose_far_code(b,jp)) return false;
    *s=(TheronV1NativePoseFar){.caller=caller,.next_pc=c->pc,.entry_sp=c->sp,
        .saved_mpr6=0x6a,.phase=1};
    return true;
}
bool theron_v1_native_pose_far_begin(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,bool jp,TheronV1NativePoseFar *s)
{
    uint8_t lo,hi;
    if (!b || !b->bound || !c || !s || s->phase || (c->p&0x28u) ||
        b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        c->pc!=(jp?0x45ddu:0x45e3u) || !pose_far_code(b,jp) ||
        !rd(b,pose_stack(c->sp,1),&lo) || !rd(b,pose_stack(c->sp,2),&hi))
        return false;
    uint16_t raw=(uint16_t)(lo|((unsigned)hi<<8));
    uint16_t caller=(uint16_t)(raw-2u);
    bool pose=caller==0xc2d5u, status=caller==(jp?0x5d62u:0x5d64u);
    const uint8_t pose_call[]={0x20,jp?0xdd:0xe3,0x45,jp?0xec:0xff,0x58};
    const uint8_t status_call[]={0x20,jp?0xdd:0xe3,0x45,jp?0x21:0x2f,0x71,0x60};
    bool main=caller==(jp?0x47d3u:0x47d9u);
    bool slot=caller==(jp?0x5d5cu:0x5d5eu);
    bool slot_next=caller==(jp?0x5d4au:0x5d4cu);
    bool visibility=caller==(jp?0x5d91u:0x5d93u);
    bool postwait=caller==0xc51au || caller==0xc554u;
    bool scene_resume=!jp && caller==0xd342u;
    const uint8_t slot_call[]={0x20,jp?0xdd:0xe3,0x45,0xcc,0xea,0x60};
    const uint8_t main_call[]={0x20,jp?0xdd:0xe3,0x45,0x1b,0xac};
    if (scene_resume) {
        if (b->mpr[6]!=0x6du || c->sp!=0xf8u ||
            !bytes(b,caller,(const uint8_t[]){0x20,0xe3,0x45,0xcc,0x71,0xae,0x08,0x29},8) ||
            !bytes(b,0x21fbu,(const uint8_t[]){0x27,0x46,0x69,0x02,0x41},5)) return false;
    } else if (visibility) {
        if (b->mpr[6]!=0x6eu || !bytes(b,caller,
            (const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0xc5,0xa9,0x60},6) ||
            !word(b,pose_stack(c->sp,3),jp?0x5337u:0x533cu) ||
            !word(b,pose_stack(c->sp,5),0xc230u)) return false;
    } else if (postwait) {
        if (b->mpr[6]!=0x6eu ||
            !bytes(b,caller,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x56,0xd1},5))
            return false;
    } else if (slot_next) {
        if (b->mpr[6]!=0x6eu ||
            !bytes(b,caller,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x3e,0xa2,0x60},6) ||
            !((c->sp==0xeeu && word(b,pose_stack(c->sp,3),0xc5e2u)) ||
              (c->sp==0xe7u && word(b,pose_stack(c->sp,3),0xc578u) &&
               word(b,pose_stack(c->sp,5),0xc14du)))) return false;
    } else if (main) {
        if (b->mpr[6]!=0x69u || !bytes(b,caller,main_call,sizeof main_call) ||
            !word(b,pose_stack(c->sp,3),0x4066u)) return false;
    } else if (slot) {
        if (b->mpr[6]!=0x6eu || !bytes(b,caller,slot_call,sizeof slot_call) ||
            !word(b,pose_stack(c->sp,3),0xc5b4u) ||
            !bytes(b,0xc5b2u,(const uint8_t[]){0x20,jp?0x5c:0x5e,0x5d},3) ||
            (!jp && !bytes(b,0x21f3u,(const uint8_t[]){0x4d,0xc1,0x7d,0x45,
              0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40},13))) return false;
    } else if (b->mpr[6]!=0x6eu || (!pose && !status) ||
        !(pose?bytes(b,caller,pose_call,sizeof pose_call):
               bytes(b,caller,status_call,sizeof status_call)) ||
        (status && !word(b,pose_stack(c->sp,3),0xc714u))) return false;
    /* The main-loop target is in bank $6D, checked after the mapper runs. */
    *s=(TheronV1NativePoseFar){.caller=caller,.next_pc=c->pc,
        .entry_sp=c->sp,.saved_mpr6=scene_resume?0x6d:main?0x69:0x6e,.phase=1};
    return true;
}
bool theron_v1_native_scene_resume_far_begin(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t call[]={0x20,0xe3,0x45,0xcc,0x71,0xae,0x08,0x29};
    static const uint8_t frame[]={0x27,0x46,0x69,0x02,0x41};
    if (!b || !b->bound || !cpu || !far || !cycles || far->phase ||
        cpu->pc!=0xd342u || cpu->sp!=0xfau || (cpu->p&0x2cu)!=0 ||
        b->mpr[0]!=0xffu || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[3]!=0x74u || b->mpr[4]!=0x79u || b->mpr[5]!=0x70u ||
        b->mpr[6]!=0x6du || b->mpr[7]!=0u || !pose_far_code(b,false) ||
        !bytes(b,0xd342u,call,sizeof call) || !bytes(b,0x21fbu,frame,sizeof frame))
        return false;
    TheronV1ColdCpu c=*cpu;
    if (!push(b,&c,0xd3u) || !push(b,&c,0x44u)) return false;
    c.pc=0x45e3u;
    if (!theron_v1_native_pose_far_begin(b,&c,false,far)) return false;
    *cpu=c; *cycles=7u; return true;
}
/* Enter the main loop's source-owned inline call. The $4064 JSR
 * remains on the stack below the far-call frame. */
bool theron_v1_native_main_far_begin(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,TheronV1NativePoseFar *far,unsigned *cycles)
{
    uint16_t caller=jp?0x47d3u:0x47d9u;
    const uint8_t call[]={0x20,jp?0xdd:0xe3,0x45,0x1b,0xac};
    if (!b || !b->bound || !cpu || !far || !cycles || far->phase ||
        (cpu->p&0x28u) || cpu->pc!=caller || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x69u ||
        b->mpr[7]!=0 || !bytes(b,caller,call,sizeof call) ||
        !bytes(b,0x4064u,(const uint8_t[]){0x20,(uint8_t)caller,
                (uint8_t)(caller>>8)},3) ||
        !word(b,pose_stack(cpu->sp,1),0x4066u)) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t raw=(uint16_t)(caller+2u);
    if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
    c.pc=jp?0x45ddu:0x45e3u;
    if (!theron_v1_native_pose_far_begin(b,&c,jp,far)) return false;
    *cpu=c; *cycles=7; return true;
}
/* The JP bounds target calls the shared ten-byte reference save/restore.
 * This routine rearranges the caller's return address on the hardware stack. */
static bool jp_bounds_reference_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t head[]={0x85,0xd8,0x68,0x85,0xd4,0x68,0x85,0xd5,
        0xa9,0x45,0x48,0xa9,0xc6,0x48,0xa5,0xd5,0x48,0xa5,0xd4,0x48,
        0xa5,0xd7,0x8d,0xc0,0x45,0x18,0x69,0x0a,0x85,0xd7,0x73,0x34,0x29};
    static const uint8_t mid[]={0x24,0x0a,0x00,0xa5,0xd8,0x60,0x85,0xd8,
        0xa5,0xd7,0x38,0xe9,0x0a,0x8d,0xd4,0x45,0x85,0xd7,0x73};
    static const uint8_t tail[]={0x24,0x34,0x29,0x0a,0x00,0xa5,0xd8,0x60};
    if (!b || !cpu || !cycles || b->mpr[6]!=0x6bu ||
        !bytes(b,0x459fu,head,sizeof head) || !bytes(b,0x45c1u,mid,sizeof mid) ||
        !bytes(b,0x45d5u,tail,sizeof tail) || !word(b,0x21e3u,0x4621u) ||
        !bytes(b,0x21e5u,(const uint8_t[]){0x6d,0x74,0x5d,0xa4,0xc4},5))
        return false;
    TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t v,lo,hi;
    switch(c.pc) {
    case 0x459f:
        if(c.sp!=0xe0u || !word(b,0x21e1u,0xd123u) || !wr(b,0x20d8,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x45a1: case 0x45a4:
        if(c.sp!=(c.pc==0x45a1?0xe0u:0xe1u) || !pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0x45a2: case 0x45a5:
        if(c.sp!=(c.pc==0x45a2?0xe1u:0xe2u) ||
           !wr(b,c.pc==0x45a2?0x20d4:0x20d5,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x45a7: case 0x45aa:
        if(c.sp!=(c.pc==0x45a7?0xe2u:0xe1u)) return false;
        c.a=c.pc==0x45a7?0x45:0xc6; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x45a9: case 0x45ac: case 0x45af: case 0x45b2:
        if(c.sp!=(c.pc==0x45a9?0xe2u:c.pc==0x45ac?0xe1u:
                  c.pc==0x45af?0xe0u:0xdfu) || !push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0x45ad: case 0x45b0: case 0x45b3: case 0x45c9:
        if(c.sp!=(c.pc==0x45ad?0xe0u:c.pc==0x45b0?0xdfu:
                  c.pc==0x45b3?0xdeu:0xe2u) ||
           !rd(b,c.pc==0x45ad?0x20d5:c.pc==0x45b0?0x20d4:0x20d7,&c.a))
            return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x45b5: case 0x45ce:
        if(c.sp!=(c.pc==0x45b5?0xdeu:0xe2u) ||
           !wr(b,c.pc==0x45b5?0x45c0:0x45d4,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0x45b8: case 0x45cb:
        if(c.pc==0x45b8) c.p&=(uint8_t)~1u; else c.p|=1u;
        ++c.pc; n=2; break;
    case 0x45b9: case 0x45cc:
        if(c.pc==0x45cc) { c.p|=1u; adc(&c,(uint8_t)~0x0au); }
        else adc(&c,0x0a);
        c.pc+=2; n=2; break;
    case 0x45bb: case 0x45d1:
        if(!wr(b,0x20d7,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x45bd: case 0x45d3: {
        if(c.sp!=(c.pc==0x45bd?0xdeu:0xe2u) ||
           !rd(b,c.pc==0x45bd?0x45c0:0x45d4,&v)) return false;
        uint16_t src=c.pc==0x45bd?0x2934u:(uint16_t)(0x2400u+v);
        uint16_t dst=c.pc==0x45bd?(uint16_t)(0x2400u+v):0x2934u;
        for(unsigned j=0;j<10;j++)
            if(!rd(b,(uint16_t)(src+j),&lo) || !wr(b,(uint16_t)(dst+j),lo)) return false;
        c.pc+=7; n=77; break; }
    case 0x45c4: case 0x45c7: case 0x45da:
        if(c.pc==0x45c7) {
            if(c.sp!=0xe2u || !wr(b,0x20d8,c.a)) return false;
            c.pc+=2;
        } else {
            if(!rd(b,0x20d8,&c.a)) return false;
            nz(&c,c.a); c.pc+=2;
        }
        n=4; break;
    case 0x45c6: case 0x45dc: {
        uint16_t expected=c.pc==0x45c6?0xd123u:0x4621u;
        if(!word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),expected) ||
           !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break; }
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_pose_far_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,TheronV1NativePoseFar *s,unsigned *cycles)
{
    if (!b || !b->bound || !cpu || !s || !cycles || !s->phase ||
        (cpu->p&0x28u) || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
        !pose_far_code(b,jp)) return false;
    TheronV1NativePoseFar *output=s, state=*s;
    s=&state;
    uint16_t base=jp?0x45ddu:0x45e3u;
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n=0;
    uint8_t v,lo,hi;
    uint16_t raw=(uint16_t)(s->caller+4u);
    bool pose=s->caller==0xc2d5u;
    bool nested=s->caller==(jp?0x5d97u:0x5d99u);
    bool slot_child=jp ? (s->caller==0xdc46u || s->caller==0xdc82u) :
        (s->caller==0xdc59u || s->caller==0xdc95u);
    bool main=s->caller==(jp?0x47d3u:0x47d9u);
    bool slot=s->caller==(jp?0x5d5cu:0x5d5eu);
    bool slot_next=s->caller==(jp?0x5d4au:0x5d4cu);
    bool bounds=jp && s->caller==0x5d70u;
    bool slot_outer=s->caller==(jp?0x5d85u:0x5d87u);
    bool slot_io=s->caller==0xc4c0u;
    bool visibility=s->caller==(jp?0x5d91u:0x5d93u);
    bool postwait=s->caller==0xc51au || s->caller==0xc554u;
    bool scene_resume=!jp && s->caller==0xd342u;
    uint8_t bank=slot_outer?0x6eu:visibility?0x6du:slot_io?0x6du:bounds?0x6bu:postwait?0x6eu:slot_next?0x6du:slot?0x6fu:main?0x6du:nested?0x6eu:pose?0x6au:0x6bu;
    uint16_t target=scene_resume?0xd1ccu:slot_outer?0xc141u:visibility?0xc9c5u:slot_io?0xc0c2u:bounds?0xd11du:slot_child?(jp?0xcc77u:0xcc85u):postwait?0xd156u:slot_next?0xc23eu:slot?0xcaccu:main?0xcc1bu:nested?0xddb3u:pose?(jp?0xd8ecu:0xd8ffu):(jp?0xd121u:0xd12fu);
    if (slot_outer && s->phase==2u &&
        (b->mpr[6]!=0x6eu || s->saved_mpr6!=0x69u ||
         !bytes(b,jp?0x5d85u:0x5d87u,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x41,0xc1,0x60},6) ||
         !word(b,0x21f7u,jp?0x4621u:0x4627u) ||
         !bytes(b,0x21f9u,(const uint8_t[]){0x69,jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40},7)))
        return false;
    if (s->phase==2 && c.pc==base+0x45u) { s->phase=3; s->next_pc=c.pc; }
    if (slot_io && s->phase==2u && c.pc!=base+0x45u) {
        const uint8_t source[]={0x20,jp?0x3a:0x40,0x45,0x04,0xad,jp?0x2c:0x2d,0x2e,
            0xc9,0xff,0xd0,0x01,0x60,0xad,jp?0x2c:0x2d,0x2e,0xc9,0x01,0xf0,0x07,
            0xc9,0x02,0xf0,0x03,0x4c,0x4e,0xc1};
        if(c.pc!=s->next_pc || b->mpr[6]!=0x6du ||
           !bytes(b,0xc0c2u,source,sizeof source) ||
           !word(b,0x21e5u,jp?0x4621u:0x4627u) ||
           !bytes(b,0x21e7u,(const uint8_t[]){0x6d,0xc4,0xc4,jp?0x77:0x7d,0x45,
              jp?0x21:0x27,0x46,0x6e,jp?0x4e:0x50,0x5d,0xe2,0xc5},12))
            return false;
        if(c.pc>=(jp?0x453au:0x4540u) && c.pc<=(jp?0x4577u:0x457du)) {
            if(!theron_v1_native_game_command_helper_step(b,&c,jp,&n)) return false;
        } else if(c.pc>=(jp?0x4578u:0x457eu) && c.pc<=(jp?0x459eu:0x45a4u)) {
            if(!theron_v1_native_game_command_reference_restore_step(b,&c,jp,&n)) return false;
        } else switch(c.pc) {
        case 0xc0c2:
            if(c.sp!=0xe4u || !push(b,&c,0xc0u) || !push(b,&c,0xc4u)) return false;
            c.pc=jp?0x453au:0x4540u; n=7; break;
        case 0xc0c6: case 0xc0ce:
            if(c.sp!=0xe2u || !rd(b,jp?0x2e2cu:0x2e2du,&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xc0c9: case 0xc0d1: case 0xc0d5:
            cmp(&c,c.a,c.pc==0xc0c9?0xff:c.pc==0xc0d1?0x01:0x02);
            c.pc+=2; n=2; break;
        case 0xc0cb: case 0xc0d3: case 0xc0d7: {
            bool take=c.pc==0xc0cb?!(c.p&2u):!!(c.p&2u);
            uint16_t dest=c.pc==0xc0cb?0xc0ceu:0xc0dcu;
            c.pc=take?dest:(uint16_t)(c.pc+2u); n=take?4:2; break; }
        case 0xc0cd:
            if(c.sp!=0xe2u || !word(b,0x21e3u,jp?0x4577u:0x457du) ||
               !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        case 0xc0d9: c.pc=0xc14eu; n=4; break;
        case 0xc0dc: case 0xc0df:
            if(!rd(b,c.pc==0xc0dc?(jp?0x2e2du:0x2e2eu):(jp?0x2e2eu:0x2e2fu),&v)) return false;
            if(c.pc==0xc0dc) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=3; n=5; break;
        default: return false;
        }
        s->next_pc=c.pc; *output=*s; *cpu=c; *cycles=n; return true;
    }
    if (bounds && s->phase==2u && c.pc>=0x459fu && c.pc<=0x45dcu) {
        if(c.pc!=s->next_pc || !jp_bounds_reference_step(b,&c,&n)) return false;
        s->next_pc=c.pc; *output=*s; *cpu=c; *cycles=n; return true;
    }
    if (bounds && s->phase==2u && c.pc!=base+0x45u) {
        /* Source-owned prefix of the bounds target. Its JSR enters the
         * separate reference-copy routine, which needs its own owner. */
        static const uint8_t code[]={0x64,0x8a,0xe6,0x8a,0x20,0x9f,0x45};
        if (b->mpr[6]!=0x6bu || c.pc!=s->next_pc || c.sp!=0xe2u ||
            !word(b,0x21e3u,0x4621u) || !rd(b,0x21e5u,&v) || v!=0x6du ||
            !word(b,0x21e6u,0x5d74u) || !word(b,0x21e8u,0xc4a4u) ||
            !bytes(b,0xd11du,code,sizeof code)) return false;
        switch(c.pc) {
        case 0xd11d:
            if (!wr(b,0x208au,0)) return false;
            c.pc+=2; n=4; break;
        case 0xd11f:
            if (!rd(b,0x208au,&v)) return false;
            ++v; if (!wr(b,0x208au,v)) return false;
            nz(&c,v); c.pc+=2; n=6; break;
        case 0xd121:
            if (!push(b,&c,0xd1u) || !push(b,&c,0x23u)) return false;
            c.pc=0x459fu; n=7; break;
        default: return false;
        }
        s->next_pc=c.pc; *output=*s; *cpu=c; *cycles=n; return true;
    }
    if (s->phase==2 || c.pc!=s->next_pc) return false;
    if (s->phase==1) {
        if (b->mpr[6]!=(off>0x3cu?bank:s->saved_mpr6)) return false;
        switch (off) {
        case 0x00: if (!wr(b,0x20d8,c.a)) return false; c.pc+=2; n=4; break;
        case 0x02: if (!wr(b,0x20d9,c.y)) return false; c.pc+=2; n=4; break;
        case 0x04:
            if (!word(b,pose_stack(c.sp,1),(uint16_t)(s->caller+2u)) ||
                !pop(b,&c,&c.a)) return false;
            nz(&c,c.a); ++c.pc; n=4; break;
        case 0x05: if (!pop(b,&c,&c.y)) return false;
            nz(&c,c.y); ++c.pc; n=4; break;
        case 0x06: if (!wr(b,0x20d4,c.a)) return false; c.pc+=2; n=4; break;
        case 0x08: if (!wr(b,0x20d5,c.y)) return false; c.pc+=2; n=4; break;
        case 0x0a: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x0b: adc(&c,2); c.pc+=2; n=2; break;
        case 0x0d: v=c.a; c.a=c.y; c.y=v; ++c.pc; n=3; break;
        case 0x0e: adc(&c,0); c.pc+=2; n=2; break;
        case 0x10: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 0x11: if (!push(b,&c,c.y)) return false; ++c.pc; n=3; break;
        case 0x12: c.a=b->mpr[6]; c.pc+=2; n=4; break;
        case 0x14: if (c.a!=s->saved_mpr6 || !push(b,&c,c.a)) return false;
            ++c.pc; n=3; break;
        case 0x15: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
        case 0x17: case 0x1d: case 0x26:
            if (!rd(b,0x20d4,&lo) || !rd(b,0x20d5,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=7; break;
        case 0x19: case 0x23:
            if (!wr(b,(uint16_t)(base+(off==0x19?0x43u:0x44u)),c.a))
                return false;
            c.pc+=3; n=5; break;
        case 0x1c: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
        case 0x1f: c.a&=0x1f; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x21: c.a|=0xc0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        case 0x2d:
            /* Both authenticated descriptors have a nonzero bank delta. */
            if (c.p&2u) return false;
            c.pc=(uint16_t)(base+0x39u); n=4; break;
        case 0x39: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0x3a: if (!rd(b,0x2000,&v) || v!=0x68) return false;
            adc(&c,v); c.pc+=2; n=4; break;
        case 0x3c: if (c.a!=bank || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a))
                return false;
            c.pc+=2; n=5; break;
        case 0x3e: if (!rd(b,0x20d9,&c.y)) return false;
            nz(&c,c.y); c.pc+=2; n=4; break;
        case 0x40: if (!rd(b,0x20d8,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x42:
            if ((main && !bytes(b,target,(const uint8_t[]){0x18,0xad,0x29,0x29},4)) ||
                !word(b,(uint16_t)(base+0x43u),target) ||
                !push(b,&c,(uint8_t)((base+0x44u)>>8)) ||
                !push(b,&c,(uint8_t)(base+0x44u))) return false;
            c.pc=target; n=7; s->phase=2; break;
        default: return false;
        }
    } else if (s->phase==3) {
        if (b->mpr[6]!=(off<=0x48u?bank:s->saved_mpr6)) return false;
        switch (off) {
        case 0x45:
            if (!rd(b,pose_stack(c.sp,1),&v) || v!=s->saved_mpr6 ||
                !word(b,pose_stack(c.sp,2),raw) || !wr(b,0x20d8,c.a))
                return false;
            c.pc+=2; n=4; break;
        case 0x47: if (!pop(b,&c,&c.a) || c.a!=s->saved_mpr6) return false;
            nz(&c,c.a); ++c.pc; n=4; break;
        case 0x48: if (c.a!=s->saved_mpr6 ||
                !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) return false;
            c.pc+=2; n=5; break;
        case 0x4a: if (!rd(b,0x20d8,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0x4c:
            if (!word(b,pose_stack(c.sp,1),raw) || !pop(b,&c,&lo) ||
                !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
            s->phase=0; break;
        default: return false;
        }
    } else return false;
    s->next_pc=c.pc; *output=*s; *cpu=c; *cycles=n; return true;
}

/* The selected pose far return resumes at $C2DA. Its branch enters this
 * shared dispatch. Both destinations are separate source-owned boundaries. */
/* The selected slot's far call returns through the $5D5C stub. Its
 * caller branches on the restored accumulator before the next copy. */
static bool pose_slot_return_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    const uint8_t call[]={0x20,jp?0x5c:0x5e,0x5d,0xf0,0x14,0xa6,0x40,0xa4,
        0x41,0xa9,0x01,0x20,jp?0xdd:0xe3,0x45,0xb0,0xf0,0xa6,0x40,0xa4,0x41,
        0x20,jp?0xdd:0xe3,0x45,0x7a,0xf1,0x20,0x4e,0xc1,0xa5,0xb0,0xc5,0xaf,0xd0,0x11};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
        !bytes(b,0xc5b2u,call,sizeof call) ||
        !bytes(b,jp?0x5d5cu:0x5d5eu,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0xcc,0xea,0x60},6))
        return false;
    if (!jp && !bytes(b,0x21f3u,(const uint8_t[]){0x4d,0xc1,0x7d,0x45,
        0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40},13)) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t lo,hi,v;
    unsigned n;
    static const uint8_t next[]={0xa5,0xa8,0x85,0x8c,0xa9,0x01,0x85,0xa0,
        0xa6,0x40,0xa4,0x41,0x20,0x60,0xc1,0x80,0x07,0x20,0x34,0xc7};
    if (!bytes(b,0xc5d4u,next,sizeof next)) return false;
    if (c.pc==(jp?0x5d61u:0x5d63u)) {
        if (c.sp!=0xf0u || !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xc5b4u) ||
            !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
    } else if (c.pc==(jp?0x5d4au:0x5d4cu)) {
        if (c.sp!=0xf0u || !word(b,pose_stack(c.sp,1),0xc5e2u) ||
            !bytes(b,jp?0x5d4au:0x5d4cu,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x3e,0xa2,0x60},6) ||
            !push(b,&c,0x5du) || !push(b,&c,jp?0x4cu:0x4eu)) return false;
        c.pc=jp?0x45ddu:0x45e3u; n=7;
    } else if (c.pc==0xc160u || c.pc==0xc162u || c.pc==0xc734u || c.pc==0xc736u) {
        bool copy=c.pc<0xc200u;
        uint16_t raw=copy?0xc5e2u:0xc5e7u;
        if (c.sp!=0xf0u || !word(b,pose_stack(c.sp,1),raw) ||
            !(copy?bytes(b,0xc160u,(const uint8_t[]){0x44,0xec,0x4c,jp?0x4a:0x4c,0x5d},5):
                   bytes(b,0xc734u,(const uint8_t[]){0xa6,0xaf,0x4c,jp?0x6e:0x73,0x4f},5)))
            return false;
        switch(c.pc) {
        case 0xc160:
            if (!push(b,&c,0xc1u) || !push(b,&c,0x61u)) return false;
            c.pc=0xc14eu; n=8; break;
        case 0xc162: c.pc=jp?0x5d4au:0x5d4cu; n=4; break;
        case 0xc734:
            if (!rd(b,0x20afu,&c.x)) return false;
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc736: c.pc=jp?0x4f6eu:0x4f73u; n=4; break;
        default: return false;
        }
    } else {
        if (c.sp!=0xf2u) return false;
        switch(c.pc) {
        case 0xc5b5:
            if(c.p&2u) {c.pc=0xc5cbu; n=4;}
            else {c.pc+=2; n=2;} break;
        case 0xc5b7: case 0xc5b9:
            if (!rd(b,c.pc==0xc5b7u?0x2040u:0x2041u,&v)) return false;
            if(c.pc==0xc5b7u) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0xc5bb: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc5cb:
            if (!push(b,&c,0xc5u) || !push(b,&c,0xcdu)) return false;
            c.pc=0xc14eu; n=7; break;
        case 0xc5ce:
            if (!rd(b,0x20b0u,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc5d0:
            if (!rd(b,0x20afu,&v)) return false;
            cmp(&c,c.a,v); c.pc+=2; n=4; break;
        case 0xc5d2:
            if (!(c.p&2u)) {c.pc=0xc5e5u; n=4;}
            else {c.pc+=2; n=2;} break;
        case 0xc5d4: case 0xc5dc: case 0xc5de:
            if (!rd(b,c.pc==0xc5d4u?0x20a8u:c.pc==0xc5dcu?0x2040u:0x2041u,&v))
                return false;
            if (c.pc==0xc5dcu) c.x=v;
            else if (c.pc==0xc5deu) c.y=v; else c.a=v;
            nz(&c,v); c.pc+=2; n=4; break;
        case 0xc5d6: case 0xc5da:
            if (!wr(b,c.pc==0xc5d6u?0x208cu:0x20a0u,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xc5d8: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc5e0: case 0xc5e5: {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xc5e0u?0xc160u:0xc734u; n=7; break;
        }
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

static bool pose_postreturn_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={0xa5,0xa6,0xf0,0x03,0x4c,0x46,0xc4,0x4c,0x35,0xc4};
    static const uint8_t count[]={0xc6,0xb8,0xa5,0xb8,0xc9,0xff,0xd0,0x02,
        0xc6,0xb9,0x05,0xb9,0xf0,0x03,0x4c,0x3b,0xc2};
    if (!b || !b->bound || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6eu || !cpu || !cycles || (cpu->p&0x28u) ||
        !bytes(b,0xc328u,code,sizeof code) || !bytes(b,0xc435u,count,sizeof count))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch(c.pc) {
    case 0xc328: if (!rd(b,0x20a6u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc32a: if (c.p&2u) {c.pc=0xc32fu; n=4;}
        else {c.pc=0xc32cu; n=2;} break;
    case 0xc32c: c.pc=0xc446u; n=4; break;
    case 0xc32f: c.pc=0xc435u; n=4; break;
    case 0xc435: case 0xc43d: {
        uint16_t a=c.pc==0xc435u?0x20b8u:0x20b9u;
        uint8_t v;
        if (!rd(b,a,&v)) return false;
        --v;
        if (!wr(b,a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 0xc437: if (!rd(b,0x20b8u,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc439: cmp(&c,c.a,0xffu); c.pc+=2; n=2; break;
    case 0xc43b: if (!(c.p&2u)) {c.pc=0xc43fu; n=4;}
        else {c.pc+=2; n=2;} break;
    case 0xc43f: {
        uint8_t v;
        if (!rd(b,0x20b9u,&v)) return false;
        c.a|=v; nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xc441: if (c.p&2u) {c.pc=0xc446u; n=4;}
        else {c.pc+=2; n=2;} break;
    case 0xc443: c.pc=0xc23bu; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}


bool theron_v1_native_game_command_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (cpu && ((cpu->pc>=(jp?0x4f77u:0x4f7cu) && cpu->pc<=(jp?0x4fa6u:0x4fabu)) ||
        (cpu->pc>=(jp?0x4fa7u:0x4facu) && cpu->pc<=(jp?0x4fb1u:0x4fb6u)))) {
        if (postwait_palette_step(b,cpu,jp,cycles)) return true;
    }

    if (cpu && (cpu->pc==(jp?0x5d61u:0x5d63u) || cpu->pc==0xc5b5u ||
        cpu->pc==0xc5b7u || cpu->pc==0xc5b9u || cpu->pc==0xc5bbu ||
        cpu->pc==0xc5cbu || cpu->pc==0xc5ceu || cpu->pc==0xc5d0u ||
        cpu->pc==0xc5d2u || (cpu->pc>=0xc5d4u && cpu->pc<=0xc5e5u) ||
        cpu->pc==0xc160u || cpu->pc==0xc162u || cpu->pc==0xc734u || cpu->pc==0xc736u ||
        cpu->pc==(jp?0x5d4au:0x5d4cu)))
        return pose_slot_return_step(b,cpu,jp,cycles);
    if (cpu && (cpu->pc==0xc328u || cpu->pc==0xc32au ||
        cpu->pc==0xc32cu || cpu->pc==0xc32fu ||
        cpu->pc==0xc435u || cpu->pc==0xc437u || cpu->pc==0xc439u ||
        cpu->pc==0xc43bu || cpu->pc==0xc43du || cpu->pc==0xc43fu ||
        cpu->pc==0xc441u || cpu->pc==0xc443u))
        return pose_postreturn_step(b,cpu,cycles);
    if (b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu &&
        ((cpu->pc>=0xc2c6u && cpu->pc<=0xc2d5u) || cpu->pc==0xc2dau ||
         cpu->pc==0xc70cu || cpu->pc==0xc70eu || cpu->pc==0xc710u ||
         cpu->pc==0xc712u || cpu->pc==0xc715u ||
         cpu->pc==(jp?0x5d62u:0x5d64u) || cpu->pc==(jp?0x5d67u:0x5d69u) ||
         pose_status_extract_frame(b,cpu,jp)))
        return pose_status_step(b,cpu,jp,cycles);
    if (b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu &&
        ((cpu->pc>=0xc2b6u && cpu->pc<=0xc2c4u) ||
         pose_postcopy_mapper_frame(b,cpu,jp)))
        return pose_postcopy_step(b,cpu,jp,cycles);
    bool wrapper=b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu &&
        (cpu->pc==(jp?0x502fu:0x5034u) || cpu->pc==(jp?0x5031u:0x5036u));
    uint16_t type_pc=jp?0x5391u:0x5393u;
    bool type_context=b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu &&
        (cpu->pc==0xc25bu || cpu->pc==0xc25du ||
         (cpu->pc>=0xc260u && cpu->pc<0xc27au) ||
         cpu->pc==0xc27au || cpu->pc==0xc446u || cpu->pc==0xc448u ||
         cpu->pc==0xc44au ||
         (cpu->pc>=(jp?0x53a4u:0x53a6u) && cpu->pc<=(jp?0x53a8u:0x53aau)) ||
         (cpu->pc>=type_pc && cpu->pc<type_pc+sizeof command_type));
    if (b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu && cycles && !(cpu->p&0x28u) &&
        ((cpu->pc>=0xc4a3u && cpu->pc<0xc4dcu) ||
         (!jp && (cpu->pc==0xc5abu || cpu->pc==0xc5aeu || cpu->pc==0xc5b0u ||
                  cpu->pc==0xc5b2u || cpu->pc==0x5d5eu)) ||
         (jp && (cpu->pc==0xc5efu || cpu->pc==0xc5f1u || cpu->pc==0xc5f3u ||
                 cpu->pc==0xc5f5u || cpu->pc==0xc5f8u || cpu->pc==0xc6d9u ||
                 cpu->pc==0xc5a8u || cpu->pc==0xc5abu || cpu->pc==0xc5aeu || cpu->pc==0xc5b0u ||
                 cpu->pc==0xc5b2u || cpu->pc==0x5d5cu)) ||
         (!jp && (cpu->pc>=0xc4dcu && cpu->pc<=0xc51au ||
                  cpu->pc>=0xc55cu && cpu->pc<=0xc567u || cpu->pc==0xc593u ||
                  cpu->pc>=0xc596u && cpu->pc<=0xc5a6u)) ||
         (jp && ((cpu->pc>=0xc4dcu && cpu->pc<=0xc4deu) ||
          (cpu->pc>=0xc55cu && cpu->pc<=0xc567u) || cpu->pc==0xc593u ||
          (cpu->pc>=0xc596u && cpu->pc<=0xc5a6u) ||
          (cpu->pc>=0xc4e0u && cpu->pc<=0xc51au))) ||
         cpu->pc==(jp?0x4fa6u:0x4fabu) ||
         (cpu->pc>=(jp?0x44e7u:0x44edu) && cpu->pc<(jp?0x44f1u:0x44f7u))))
        return command_post_step(b,cpu,jp,cycles);
    if (b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu && cycles && !(cpu->p&0x28u) &&
        (cpu->pc==0xc458u || cpu->pc==0xc466u || cpu->pc==0xc49du ||
         cpu->pc==0xc4a0u || (cpu->pc>=(jp?0x4f6eu:0x4f73u) &&
         cpu->pc<(jp?0x4f77u:0x4f7cu)) ||
         (cpu->pc>=(jp?0x5104u:0x5109u) && cpu->pc<(jp?0x510cu:0x5111u))))
        return command_handoff_step(b,cpu,jp,cycles);
    if (b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu && cycles && !(cpu->p&0x28u) &&
        (cpu->pc==0xc29bu || cpu->pc==0xc72fu || cpu->pc==0xc731u ||
         cpu->pc==0xc456u || cpu->pc==0xc45fu || cpu->pc==0xc462u ||
         cpu->pc==0xc464u || cpu->pc==0xc14eu || cpu->pc==0xc156u ||
         cpu->pc==0xc157u || (cpu->pc>=0xc48eu && cpu->pc<0xc49du)))
        return command_exit_step(b,cpu,jp,cycles);
    if (b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && cpu && cycles && !(cpu->p&0x28u) &&
        ((cpu->pc>=0xc27du && cpu->pc<=0xc299u) || cpu->pc==0xc44cu ||
         cpu->pc==0xc48bu || (cpu->pc>=(jp?0x5372u:0x5374u) &&
                            cpu->pc<(jp?0x5391u:0x5393u))))
        return post_attribute_step(b,cpu,jp,cycles);
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        (!wrapper && !type_context &&
         !theron_v1_native_game_command_owns(b,cpu->pc))) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==0xc1f4u || c.pc==0xc1f6u || c.pc==0xc1f8u || c.pc==0xc1fau) {
        /* Bank $6E's post-draw gate. Bank $69 uses the same logical
         * addresses for the far-call restore. Verify the whole gate before
         * accepting any instruction, including the branch destinations. */
        static const uint8_t gate[]={0xd0,0x04,0xa5,0xbb,0xc9,0xff,0xd0,0x1c};
        if (!bytes(b,0xc1f4u,gate,sizeof gate)) return false;
        switch (c.pc) {
        case 0xc1f4u: case 0xc1fau: {
            bool take=!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)gate[c.pc-0xc1f4u+1u]:0));
            n=take?4u:2u; break;
        }
        case 0xc1f6u:
            if (!rd(b,0x20bbu,&c.a)) return false;
            nz(&c,c.a); c.pc+=2u; n=4u; break;
        case 0xc1f8u: {
            uint8_t value=gate[5];
            c.p=(uint8_t)((c.p&~1u)|(c.a>=value));
            nz(&c,(uint8_t)(c.a-value)); c.pc+=2u; n=2u; break;
        }
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if (c.pc==0xcadau || c.pc==0xcadcu || c.pc==0xcadeu ||
        c.pc==0xcae1u || c.pc==0xcae3u || (c.pc>=0xcae6u && c.pc<0xcb46u) ||
        (c.pc>=0xcbaau && c.pc<0xcbdfu) || (c.pc>=0xcbe1u && c.pc<0xcbebu))
        return theron_v1_native_game_command_slot_step(b,cpu,jp,cycles);
    if (c.pc==0xd395u || c.pc==0xcd87u) {
        const uint8_t far[]={0x20,jp?0x3a:0x40,0x45};
        /* Leave the inline far descriptor for the actual trampoline. */
        bool valid=c.pc==0xd395u ? bytes(b,c.pc,dispatch,sizeof dispatch) :
            bytes(b,c.pc,far,sizeof far);
        uint8_t lo,hi;
        if (c.pc==0xcd87u && b->mpr[2]!=0x68u) return false;
        if (!valid || !rd(b,(uint16_t)(c.pc+1u),&lo) ||
            !rd(b,(uint16_t)(c.pc+2u),&hi)) return false;
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7;
    } else if (c.pc==0xd3cbu) {
        if (!bytes(b,c.pc,jump,sizeof jump)) return false;
        c.pc=0xcd87u; n=4;
    } else if (c.pc==0xcd8bu) {
        uint8_t v;
        if (!bytes(b,c.pc,(const uint8_t[]){0x87,0x3d},2) ||
            !rd(b,0x203d,&v) || !wr(b,0x203d,(uint8_t)(v|1u))) return false;
        c.pc+=2u; n=7;
    } else if (c.pc==0xcd8du) {
        if (!bytes(b,c.pc,store,sizeof store) || !wr(b,0x20bbu,c.a)) return false;
        c.pc+=2u; n=4;
    } else if (c.pc>=0xcd8fu && c.pc<=0xcdabu) {
        uint8_t code[sizeof command_tail],v;
        regional_tail(code,jp);
        unsigned off=c.pc-0xcd8fu,len=1;
        switch (code[off]) {
        case 0xe4: case 0xb0: case 0xa9: case 0x80: case 0xa5:
        case 0xe9: case 0x85: case 0x69: len=2; break;
        case 0x20: len=3; break;
        default: break;
        }
        if (off+len>sizeof code || !bytes(b,c.pc,code+off,len)) return false;
#define R(a,v) do { if (!rd(b,(a),&(v))) return false; } while (0)
#define W(a,v) do { if (!wr(b,(a),(v))) return false; } while (0)
        switch (c.pc) {
        case 0xcd8f: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
        case 0xcd90: R(0x20da,v); cmp(&c,c.x,v); c.pc+=2; n=4; break;
        case 0xcd92:
            if (c.p&1u) { c.pc=0xcda0; n=4; } else { c.pc+=2; n=2; }
            break;
        case 0xcd94: if (!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
        case 0xcd95: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xcd97: case 0xcdab: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=c.pc==0xcd97u ? (jp?0x45ddu:0x45e3u) : (jp?0x4d71u:0x4d70u);
            n=7; break;
        }
        case 0xcd9c: if (!pop(b,&c,&c.x)) return false;
            nz(&c,c.x); ++c.pc; n=4; break;
        case 0xcd9d: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xcd9e: c.pc=0xcd90; n=4; break;
        case 0xcda0: R(0x20bb,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcda2: c.p|=1u; ++c.pc; n=2; break;
        case 0xcda3: adc(&c,0xfcu); c.pc+=2; n=2; break;
        case 0xcda5: W(0x20b8,c.a); c.pc+=2; n=4; break;
        case 0xcda7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 0xcda8: adc(&c,2); c.pc+=2; n=2; break;
        case 0xcdaa: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        default: return false;
        }
#undef R
#undef W
    } else if ((c.pc>=(jp?0x51c5u:0x51cau) && c.pc<=(jp?0x51ceu:0x51d3u))) {
        const uint16_t base=jp?0x51c5u:0x51cau;
        const uint8_t code[]={0x48,0xda,0x20,jp?0x42:0x47,0x51,
            0xfa,0x7a,0xb1,0x3a,0x60};
        unsigned off=c.pc-base, depth;
        switch(off) {
        case 0: case 7: case 9: depth=0; break;
        case 1: case 6: depth=1; break;
        case 2: case 5: depth=2; break;
        default: return false;
        }
        if (b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !bytes(b,base,code,sizeof code) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+1u)),jp?0x5330u:0x5335u) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+3u)),jp?0x5333u:0x5338u) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+5u)),0xc230u))
            return false;
        switch(off) {
        case 0: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 1: if (!push(b,&c,c.x)) return false; ++c.pc; n=3; break;
        case 2: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return false;
            c.pc=jp?0x5142u:0x5147u; n=7; break;
        }
        case 5: if (!pop(b,&c,&c.x)) return false; nz(&c,c.x); ++c.pc; n=4; break;
        case 6: if (!pop(b,&c,&c.y)) return false; nz(&c,c.y); ++c.pc; n=4; break;
        case 7: {
            uint8_t lo,hi;
            if (!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2u; n=7; break;
        }
        case 9: {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        }
        default: return false;
        }
    } else if (c.pc==(jp?0x5334u:0x5339u) ||
               c.pc==(jp?0x5335u:0x533au) ||
               c.pc==(jp?0x5338u:0x533du) ||
               c.pc==(jp?0x533au:0x533fu) ||
               c.pc==(jp?0x533cu:0x5341u) ||
               c.pc==(jp?0x533eu:0x5343u) ||
               c.pc==(jp?0x533fu:0x5344u) ||
               c.pc==(jp?0x5340u:0x5345u) ||
               c.pc==(jp?0x5d96u:0x5d98u) ||
               c.pc==(jp?0x5d91u:0x5d93u)) {
        const uint16_t base=jp?0x5334u:0x5339u, bridge=jp?0x5d91u:0x5d93u;
        const uint8_t post[]={0xa8,0x20,(uint8_t)bridge,0x5d,0xa0,0x09,
            0xb1,0xbc,0x29,0x0c,0x4a,0x4a,0x60};
        const uint8_t bridge_code[]={0x20,jp?0xdd:0xe3,0x45,0xc5,0xa9,0x60};
        bool br=c.pc==bridge || c.pc==bridge+5u;
        if (b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !bytes(b,base,post,sizeof post) || !bytes(b,bridge,bridge_code,sizeof bridge_code) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),
                br?(uint16_t)(base+3u):0xc230u) ||
            (br && !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),0xc230u)))
            return false;
        if (c.pc==bridge) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return false;
            c.pc=jp?0x45ddu:0x45e3u; n=7;
        } else if (c.pc==bridge+5u || c.pc==base+12u) {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        } else switch(c.pc-base) {
        case 0: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
        case 1: {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return false;
            c.pc=bridge; n=7; break;
        }
        case 4: c.y=9; nz(&c,c.y); c.pc+=2u; n=2; break;
        case 6: {
            uint8_t lo,hi;
            if (!rd(b,0x20bcu,&lo) || !rd(b,0x20bdu,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2u; n=7; break;
        }
        case 8: c.a&=0x0cu; nz(&c,c.a); c.pc+=2u; n=2; break;
        case 10: case 11:
            c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
            ++c.pc; n=2; break;
        default: return false;
        }
    } else if (c.pc==(jp?0x532cu:0x5331u) ||
               c.pc==(jp?0x532eu:0x5333u) ||
               c.pc==(jp?0x5331u:0x5336u)) {
        /* The BSR at $5332/$5337 leaves its own return word above
         * $C230. The index child remains a separate live callee. */
        const uint16_t index=jp?0x532cu:0x5331u;
        const uint16_t child=jp?0x51c5u:0x51cau;
        const uint16_t bsr=jp?0x5332u:0x5337u;
        const uint8_t code[]={0xa9,0x06,0x20,(uint8_t)child,
            (uint8_t)(child>>8),0x60,0x44,0xf8};
        if (b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !bytes(b,index,code,sizeof code) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),(uint16_t)(bsr+1u)) ||
            !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+3u)),0xc230u))
            return false;
        if (c.pc==index) {
            c.a=6u; nz(&c,c.a); c.pc+=2u; n=2u;
        } else if (c.pc==index+2u) {
            uint16_t ret=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
                return false;
            c.pc=child; n=7u;
        } else if (c.pc==index+5u) {
            uint8_t lo,hi;
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)(((unsigned)hi<<8|lo)+1u); n=7u;
        } else return false;
    } else if ((c.pc==0x5332u || c.pc==0x5337u) && b->mpr[2]==0x68u) {
        if (c.pc!=(jp?0x5332u:0x5337u) ||
            !bytes(b,c.pc,(const uint8_t[]){0x44,0xf8},2)) return false;
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=(uint16_t)(c.pc+2u-8u); n=8;
    } else if (type_context && (c.pc==0xc27au || c.pc==0xc446u ||
        c.pc==0xc448u || c.pc==0xc44au ||
        (c.pc>=(jp?0x53a4u:0x53a6u) && c.pc<=(jp?0x53a8u:0x53aau)))) {
        uint16_t attr=jp?0x53a4u:0x53a6u;
        const uint8_t call_attr[]={0x20,(uint8_t)attr,0x53};
        if (!bytes(b,0xc27au,call_attr,sizeof call_attr) ||
            !bytes(b,0xc446u,command_exit,sizeof command_exit) ||
            !bytes(b,attr,command_attribute,sizeof command_attribute)) return false;
        uint8_t lo,hi;
        if (c.pc==0xc27au) {
            if (!push(b,&c,0xc2u) || !push(b,&c,0x7cu)) return false;
            c.pc=attr; n=7;
        } else if (c.pc==0xc446u) {
            if (!rd(b,0x20adu,&c.a)) return false;
            nz(&c,c.a); c.pc+=2u; n=4;
        } else if (c.pc==0xc448u) {
            cmp(&c,c.a,4); c.pc+=2u; n=2;
        } else if (c.pc==0xc44au) {
            bool take=!(c.p&2u);
            c.pc=take?0xc48bu:0xc44cu; n=take?4u:2u;
        } else if (c.pc==attr) {
            c.y=5; nz(&c,c.y); c.pc+=2u; n=2;
        } else if (c.pc==attr+2u) {
            if (!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
                !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=2u; n=7;
        } else if (c.pc==attr+4u) {
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
        } else return false;
    } else if (type_context && c.pc>=0xc260u && c.pc<0xc27au) {
        if (!bytes(b,0xc260u,post_type,sizeof post_type)) return false;
        uint8_t v;
        unsigned off=c.pc-0xc260u;
        switch (c.pc) {
        case 0xc260: cmp(&c,c.a,1); c.pc+=2u; n=2; break;
        case 0xc262: case 0xc268: case 0xc271: case 0xc275: {
            bool take=c.pc==0xc262u || c.pc==0xc275u ? !(c.p&2u) : !!(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?post_type[off+1u]:0u));
            n=take?4u:2u; break;
        }
        case 0xc264: case 0xc26d:
            if (!rd(b,c.pc==0xc264u?0x20adu:0x20b3u,&c.x)) return false;
            nz(&c,c.x); c.pc+=2u; n=4; break;
        case 0xc266: cmp(&c,c.x,4); c.pc+=2u; n=2; break;
        case 0xc26f: cmp(&c,c.x,3); c.pc+=2u; n=2; break;
        case 0xc273:
            if (!rd(b,0x20b3u,&v)) return false;
            c.a&=v; nz(&c,c.a); c.pc+=2u; n=4; break;
        case 0xc26a: case 0xc277: c.pc=0xc446u; n=4; break;
        default: return false;
        }
    } else if (type_context) {
        const uint8_t call_type[]={0x85,0xae,0x20,(uint8_t)type_pc,0x53};
        if (!bytes(b,0xc25bu,call_type,sizeof call_type) ||
            !bytes(b,type_pc,command_type,sizeof command_type)) return false;
        if (c.pc==0xc25bu) {
            if (!wr(b,0x20aeu,c.a)) return false;
            c.pc+=2u; n=4;
        } else if (c.pc==0xc25du) {
            if (!push(b,&c,0xc2u) || !push(b,&c,0x5fu)) return false;
            c.pc=type_pc; n=7;
        } else {
            unsigned off=c.pc-type_pc;
            uint8_t lo,hi,v;
            switch (off) {
            case 0: c.y=3; nz(&c,c.y); c.pc+=2u; n=2; break;
            case 2:
                if (!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
                    !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
                nz(&c,c.a); c.pc+=2u; n=7; break;
            case 4: case 5: case 6: case 7: case 8:
                c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a);
                ++c.pc; n=2; break;
            case 9:
                v=(uint8_t)(c.a&3u); c.a=v; nz(&c,c.a); c.pc+=2u; n=2; break;
            case 11:
                if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
                c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
            default: return false;
            }
        }
    } else if (c.pc==0xc258u) {
        const uint8_t code[]={0x20,jp?0x2f:0x34,0x50};
        if (b->mpr[2]!=0x68u || !bytes(b,c.pc,code,sizeof code)) return false;
        uint16_t ret=0xc25a;
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=jp?0x502fu:0x5034u; n=7;
    } else if (c.pc==(jp?0x502fu:0x5034u) || c.pc==(jp?0x5031u:0x5036u)) {
        uint16_t wrapper=jp?0x502fu:0x5034u, builder=jp?0x5142u:0x5147u;
        const uint8_t code[]={0x44,0x03,0x4c,(uint8_t)builder,(uint8_t)(builder>>8)};
        if (b->mpr[2]!=0x68u || !bytes(b,wrapper,code,sizeof code)) return false;
        if (c.pc==wrapper) {
            uint16_t ret=(uint16_t)(wrapper+1u);
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=(uint16_t)(wrapper+5u); n=8;
        } else { c.pc=builder; n=4; }
    } else if (c.pc>=0xc242u && c.pc<0xc258u) {
        unsigned off=c.pc-0xc242u, len=2;
        if (!bytes(b,0xc242u,post_gate,sizeof post_gate)) return false;
        switch (c.pc) {
        case 0xc242: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
        case 0xc243: c.a&=0xe0u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc245: cmp(&c,c.a,0xa0u); c.pc+=2; n=2; break;
        case 0xc247: case 0xc24f: {
            bool take=c.pc==0xc247u ? !!(c.p&2u) : !(c.p&2u);
            c.pc=(uint16_t)(c.pc+2u+(take?post_gate[off+1u]:0u));
            n=take?4u:2u; break;
        }
        case 0xc249: c.pc=0xc332; n=4; break;
        case 0xc24c: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
        case 0xc24d: c.a&=8u; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc251: c.pc=0xc446; n=4; break;
        case 0xc254: case 0xc256: {
            uint8_t v;
            if (!rd(b,c.pc==0xc254u?0x20b4u:0x20b5u,&v)) return false;
            if (c.pc==0xc254u) c.x=v; else c.y=v;
            nz(&c,v); c.pc+=len; n=4; break;
        }
        default: return false;
        }
    } else if (c.pc>=0xc203u && c.pc<=0xc23fu) {
        uint8_t code[sizeof after_copy],v; regional_after(code,jp);
        unsigned off=c.pc-0xc203u,len=2;
        if (code[off]==0xadu || code[off]==0x20u) len=3;
        if (off+len>sizeof code || !bytes(b,c.pc,code+off,len)) return false;
#define R(a,v) do { if (!rd(b,(a),&(v))) return false; } while (0)
#define W(a,v) do { if (!wr(b,(a),(v))) return false; } while (0)
        switch (c.pc) {
        case 0xc203: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc205: W(0x20b3,c.a); c.pc+=2; n=4; break;
        case 0xc207: R(0x20db,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc209: case 0xc20e: case 0xc21c: case 0xc22c:
            if (!(c.p&2u)) { c.pc=(uint16_t)(c.pc+2u+code[c.pc-0xc203u+1u]); n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xc20b: R(jp?0x2dfau:0x2dfbu,c.a); nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xc210: R(0x20a9,v); ++v; W(0x20a9,v); nz(&c,v); c.pc+=2; n=6; break;
        case 0xc212: R(0x203f,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc214: W(0x20b1,c.a); c.pc+=2; n=4; break;
        case 0xc216: case 0xc222: c.pc=(uint16_t)(c.pc+2u+code[c.pc-0xc203u+1u]); n=4; break;
        case 0xc218: case 0xc228: R(0x20ad,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc21a: case 0xc22a: cmp(&c,c.a,code[c.pc-0xc203u+1u]); c.pc+=2; n=2; break;
        case 0xc21e: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc224: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc220: case 0xc226: W(0x20b3,c.a); c.pc+=2; n=4; break;
        case 0xc22e: {
            uint16_t ret=0xc230;
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=jp?0x5332:0x5337; n=7; break;
        }
        case 0xc231: W(0x2031,c.a); c.pc+=2; n=4; break;
        case 0xc233: c.a=0xe8; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc235: W(0x20b8,c.a); c.pc+=2; n=4; break;
        case 0xc237: c.a=3; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc239: W(0x20b9,c.a); c.pc+=2; n=4; break;
        case 0xc23b: R(0x20b4,c.x); nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc23d: R(0x20b5,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xc23f: {
            uint16_t ret=0xc241;
            if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
            c.pc=jp?0x50f1:0x50f6; n=7; break;
        }
        default: return false;
        }
#undef R
#undef W
    } else {
        if (!bytes(b,c.pc,copy,sizeof copy)) return false;
        uint8_t y,a,x,v;
        /* TII temporarily pushes Y/A/X, then restores them. */
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<2u;++i)
            if (!rd(b,(uint16_t)(0x20b4u+i),&v) ||
                !wr(b,(uint16_t)(0x2040u+i),v)) return false;
        if (!pop(b,&c,&x) || !pop(b,&c,&a) || !pop(b,&c,&y)) return false;
        c.x=x; c.a=a; c.y=y; c.pc+=7u; n=29;
    }
    *cpu=c; *cycles=n; return true;
}

/* Reverse the selected gateway's saved seven-byte context. The caller
 * arrives after the target RTS has consumed the synthetic $4577/$457D.
 * No MPR is changed by this helper. */
bool theron_v1_native_game_command_us_third_restore_frame(TheronV1SceneColdMappedBus *b)
{
    /* The third display consumed $D1EA. Its local BSR remains below
     * the $457D return while the reverse gateway restores the mapper. */
    static const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,
        0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
        0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
    return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
        b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
        (b->mpr[5]==0x70u || b->mpr[5]==0x71u) && b->mpr[6]==0x6cu &&
        b->mpr[7]==0 && bytes(b,0x4036u,(const uint8_t[]){0x50},1) &&
        (word(b,0x21e6u,0xd184u) || word(b,0x21e6u,0xd19eu)) &&
        bytes(b,0x21e8u,outer,sizeof outer) &&
        bytes(b,0xd183u,(const uint8_t[]){0x44,0x1d},2) &&
        bytes(b,0xd19du,(const uint8_t[]){0x44,0x03},2) &&
        bytes(b,0xd1e8u,(const uint8_t[]){0x20,0x60,0x5e},3);
}
bool theron_v1_native_game_command_us_outer_restore_frame(TheronV1SceneColdMappedBus *b)
{
    /* The third display consumed $D1EA. Its local BSR remains below
     * the $457D return while the reverse gateway restores the mapper. */
    static const uint8_t outer[]={0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,
        0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
        0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
    return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
        b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
        (b->mpr[5]==0x70u || b->mpr[5]==0x71u) && b->mpr[6]==0x6cu &&
        b->mpr[7]==0 && bytes(b,0x4036u,(const uint8_t[]){0x50},1) &&
        /* $457D has been consumed. The TDD temporarily overwrites
         * its former stack slot, leaving the far frame at $21EA. */
        bytes(b,0x21eau,outer+2u,sizeof outer-2u) &&
        bytes(b,0xd183u,(const uint8_t[]){0x44,0x1d},2) &&
        bytes(b,0xd19du,(const uint8_t[]){0x44,0x03},2) &&
        bytes(b,0xd1e8u,(const uint8_t[]){0x20,0x60,0x5e},3);
}

bool theron_v1_native_game_command_us_second_restore_frame(TheronV1SceneColdMappedBus *b)
{
    /* The consumed $457D return is scratch space during the reverse TDD.
     * The $D15C caller and all enclosing frames remain live. */
    static const uint8_t outer[]={0x5c,0xd1,0x7d,0x45,0x27,0x46,0x6a,
        0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
        0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
    return b && b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
        b->mpr[2]==0x68u && b->mpr[3]>=0x68u && b->mpr[3]<=0x87u &&
        b->mpr[6]==0x6cu && b->mpr[7]==0 &&
        bytes(b,0x21e6u,outer,sizeof outer) &&
        bytes(b,0xd1ceu,(const uint8_t[]){0x20,0x60,0x5e},3) &&
        bytes(b,0xd1e8u,(const uint8_t[]){0x20,0x60,0x5e},3);
}

/* The timed caller owns the $C51F TII. Step the subsequent JP instructions. */
/* The $C51F block transfer uses the hardware stack for A/X/Y.
 * After it completes, the consumed far frame below $F2 is no longer live. */
static bool postwait_resume_outer_frame(TheronV1SceneColdMappedBus *b,bool us)
{
 const uint8_t outer[]={0x00,0x4d,0xc1,us?0x7d:0x77,0x45,us?0x27:0x21,0x46,0x69,
  us?0x8b:0x89,0x5d,us?0x0c:0x09,0x42,0x3f,0x40};
 return b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
  b->mpr[6]==0x6eu && bytes(b,0x21f2u,outer,sizeof outer) &&
  bytes(b,0xc51au,(const uint8_t[]){0x20,us?0xe3:0xdd,0x45,0x56,0xd1},5);
}
bool theron_v1_native_game_command_postwait_return_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    uint8_t region=0;
    bool us=rd(b,0x4036u,&region) && region==0x50u;
    if(b && b->bound && cpu && cycles && cpu->pc==(us?0x5d8cu:0x5d8au)) {
        if((cpu->p&0x28u) || cpu->sp!=0xfbu || b->mpr[1]!=0xf8u ||
           b->mpr[2]!=0x68u || b->mpr[6]!=0x69u ||
           !bytes(b,us?0x5d87u:0x5d85u,(const uint8_t[]){0x20,us?0xe3:0xdd,0x45,0x41,0xc1,0x60},6) ||
           !bytes(b,0x21fcu,(const uint8_t[]){us?0x0c:0x09,0x42,0x3f,0x40},4)) return false;
        TheronV1ColdCpu c=*cpu; uint8_t lo,hi;
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
        *cpu=c; *cycles=7; return true;
    }
    /* The caller above the selected slot returns through $C6FC and
     * the $C14C BSR frame. $C14E preserves flags around the timed copy. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0xc6fcu || cpu->pc==0xc6feu || cpu->pc==0xc14eu ||
         cpu->pc==0xc156u || cpu->pc==0xc157u)) {
        bool early=cpu->pc==0xc6fcu || cpu->pc==0xc6feu;
        uint8_t expected=early?0xf2u:cpu->pc==0xc14eu || cpu->pc==0xc157u?0xf4u:0xf3u;
        if ((cpu->p&0x28u) || cpu->sp!=expected || b->mpr[1]!=0xf8u ||
            b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !bytes(b,0xc6fcu,(const uint8_t[]){0xa9,0x00,0x60},3) ||
            !bytes(b,0xc14cu,(const uint8_t[]){0x44,0x1d,0x08,0x73,0xba,0x20,
                                               0x36,0x20,0x02,0x00,0x28,0x60},12) ||
            !bytes(b,0x21f5u,(const uint8_t[]){us?0x7d:0x77,0x45,us?0x27:0x21,0x46,0x69,
                                              us?0x8b:0x89,0x5d,us?0x0c:0x09,0x42,0x3f,0x40},11) ||
            (early && !word(b,0x21f3u,0xc14du))) return false;
        TheronV1ColdCpu c=*cpu; uint8_t lo,hi,v; unsigned n;
        switch(c.pc) {
        case 0xc6fc: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xc6fe: case 0xc157:
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        case 0xc14e:
            if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
            ++c.pc; n=3; break;
        case 0xc156:
            if(!pop(b,&c,&v)) return false;
            c.p=v; ++c.pc; n=4; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The selected slot's far call is reached by JMP from $C162.
     * Its stub RTS returns to the caller of $C160. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==(us?0x5d51u:0x5d4fu) || cpu->pc==0xc5e3u || cpu->pc==0xc5ecu)) {
        const uint8_t outer[]={0x4d,0xc1,us?0x7d:0x77,0x45,us?0x27:0x21,0x46,0x69,
                               us?0x8b:0x89,0x5d,us?0x0c:0x09,0x42,0x3f,0x40};
        bool stub=cpu->pc==(us?0x5d51u:0x5d4fu);
        if ((cpu->p&0x28u) || cpu->sp!=(stub?0xf0u:0xf2u) ||
            b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !bytes(b,us?0x5d4cu:0x5d4au,(const uint8_t[]){0x20,us?0xe3:0xdd,0x45,0x3e,0xa2,0x60},6) ||
            !bytes(b,0xc160u,(const uint8_t[]){0x44,0xec,0x4c,us?0x4c:0x4a,0x5d},5) ||
            !bytes(b,0xc5e0u,(const uint8_t[]){0x20,0x60,0xc1,0x80,0x07},5) ||
            !bytes(b,0xc5ecu,(const uint8_t[]){0x4c,0xfc,0xc6},3) ||
            !bytes(b,0x21f3u,outer,sizeof outer) ||
            (stub && !word(b,0x21f1u,0xc5e2u))) return false;
        TheronV1ColdCpu c=*cpu;
        if(stub) {
            uint8_t lo,hi;
            if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); *cycles=7;
        } else if(c.pc==0xc5e3u) { c.pc=0xc5ecu; *cycles=4; }
        else { c.pc=0xc6fcu; *cycles=4; }
        *cpu=c; return true;
    }
    if (b && b->bound && cpu && cycles && cpu->pc==0x5d4au) {
        if ((cpu->p&0x28u) || cpu->sp!=0xe9u || b->mpr[1]!=0xf8u ||
            b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !word(b,pose_stack(cpu->sp,1),0xc578u) ||
            !word(b,pose_stack(cpu->sp,3),0xc14du) ||
            !bytes(b,0x5d4au,(const uint8_t[]){0x20,0xdd,0x45,0x3e,0xa2,0x60},6))
            return false;
        TheronV1ColdCpu c=*cpu;
        if (!push(b,&c,0x5du) || !push(b,&c,0x4cu)) return false;
        c.pc=0x45ddu; *cpu=c; *cycles=7; return true;
    }
    if (b && b->bound && cpu && cycles && cpu->pc==0xc162u) {
        if ((cpu->p&0x28u) || cpu->sp!=0xe9u || b->mpr[1]!=0xf8u ||
            b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
            !word(b,pose_stack(cpu->sp,1),0xc578u) ||
            !bytes(b,0xc162u,(const uint8_t[]){0x4c,0x4a,0x5d},3)) return false;
        cpu->pc=0x5d4au; *cycles=4; return true;
    }
    /* The selected slot calls the copy setup before the next far gateway. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0xc576u || cpu->pc==0xc158u || cpu->pc==0xc15au ||
         cpu->pc==0xc15cu || cpu->pc==0xc15eu || cpu->pc==0xc160u)) {
        static const uint8_t call[]={0x20,0x58,0xc1};
        static const uint8_t setup[]={0x85,0x8c,0x64,0xa0,0xa6,0xb6,0xa4,0xb7,0x44,0xec};
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6eu || !word(b,0x21f0u,0x4621u) ||
            !bytes(b,0xc576u,call,sizeof call) || !bytes(b,0xc158u,setup,sizeof setup) ||
            cpu->sp!=(cpu->pc==0xc576u?0xebu:0xe9u)) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0xc576: if (!push(b,&c,0xc5u) || !push(b,&c,0x78u)) return false;
            c.pc=0xc158u; n=7; break;
        case 0xc158: if (!wr(b,0x208cu,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xc15a: if (!wr(b,0x20a0u,0)) return false;
            c.pc+=2; n=4; break;
        case 0xc15c: case 0xc15e:
            if (!rd(b,c.pc==0xc15cu?0x20b6u:0x20b7u,c.pc==0xc15cu?&c.x:&c.y))
                return false;
            nz(&c,c.pc==0xc15cu?c.x:c.y); c.pc+=2; n=4; break;
        case 0xc160: if (!push(b,&c,0xc1u) || !push(b,&c,0x61u)) return false;
            c.pc=0xc14eu; n=8; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* Continue the selected slot after the second far return. */
    if (b && b->bound && cpu && cycles &&
        (cpu->pc==0xc57bu || cpu->pc==0xc57du || cpu->pc==0xc57fu ||
         cpu->pc==0xc581u || cpu->pc==0xc583u || cpu->pc==0xc586u ||
         cpu->pc==0xc589u || cpu->pc==0xc58bu)) {
        const uint8_t code[]={0xa6,0xb6,0xa4,0xb7,0xa5,0xab,
          0xf0,0x08,0x20,0x4e,0xc1,0x20,0x8b,0x5d,0x80,0x08,0xa5,0x29};
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6eu || !bytes(b,0xc57bu,code,sizeof code) ||
            !((cpu->sp==0xebu && word(b,0x21f0u,us?0x4627u:0x4621u)) ||
              (cpu->sp==0xf2u && b->mpr[1]==0xf8u &&
               bytes(b,0x21f3u,(const uint8_t[]){0x4d,0xc1,0x77,0x45,0x21,0x46,
                   0x69,0x89,0x5d,0x09,0x42,0x3f,0x40},13) &&
               bytes(b,0xc51au,(const uint8_t[]){0x20,us?0xe3:us?0xe3:0xdd,0x45,0x56,0xd1},5))))
            return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0xc57b: case 0xc57d: case 0xc57f: case 0xc58b: {
            uint8_t v;
            uint16_t src=c.pc==0xc57bu?0x20b6u:c.pc==0xc57du?0x20b7u:
                c.pc==0xc57fu?0x20abu:0x2029u;
            if (!rd(b,src,&v)) return false;
            if (c.pc==0xc57bu) c.x=v;
            else if (c.pc==0xc57du) c.y=v;
            else c.a=v;
            nz(&c,v); c.pc+=2; n=4; break;
        }
        case 0xc581: { bool take=!!(c.p&2u);
            c.pc=take?0xc58bu:0xc583u; n=take?4:2; break; }
        case 0xc583: case 0xc586: {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if (!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
            c.pc=c.pc==0xc583u?0xc14eu:0x5d8bu; n=7; break;
        }
        case 0xc589: c.pc=0xc593u; n=4; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    /* The second far return resumes the selected slot check. */
    if (b && b->bound && cpu && cycles && cpu->pc>=0xc559u && cpu->pc<=0xc576u) {
        static const uint8_t code[]={0x68,0x85,0xb2,0xa6,0xaf,0xe4,0xb0,
            0xf0,0x03,0x20,0x34,0xc7,0xff,0xb6,0x2b,0xa5,0xba,
            0xc9,0xff,0xd0,0x04,0xa5,0xbb,0xc9,0xff,0xd0,0x07,0xa5,0xa8};
        if ((cpu->p&0x28u) || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
            b->mpr[6]!=0x6eu || !bytes(b,0xc559u,code,sizeof code) ||
            !((word(b,0x21f0u,0x4621u) &&
               cpu->sp==(cpu->pc==0xc559u?0xeau:0xebu)) ||
              ((postwait_outer_frame(b,true) || postwait_outer_frame(b,false)) &&
               cpu->sp==(cpu->pc==0xc559u?0xf1u:0xf2u)))) return false;
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch(c.pc) {
        case 0xc559: if (!pop(b,&c,&c.a)) return false;
            nz(&c,c.a); ++c.pc; n=4; break;
        case 0xc55a: if (!wr(b,0x20b2u,c.a)) return false;
            c.pc+=2; n=4; break;
        case 0xc55c: if (!rd(b,0x20afu,&c.x)) return false;
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xc55e: { uint8_t v; if (!rd(b,0x20b0u,&v)) return false;
            cmp(&c,c.x,v); c.pc+=2; n=4; break; }
        case 0xc560: if (c.p&2u) { c.pc=0xc565u; n=4; }
            else { c.pc+=2; n=2; } break;
        case 0xc562: if (!push(b,&c,0xc5u) || !push(b,&c,0x64u)) return false;
            c.pc=0xc734u; n=7; break;
        case 0xc565: { uint8_t v; if (!rd(b,0x20b6u,&v)) return false;
            if (v&0x80u) { c.pc=0xc593u; n=8; }
            else { c.pc=0xc568u; n=6; } break; }
        case 0xc568: case 0xc56e: case 0xc574:
            if (!rd(b,c.pc==0xc568u?0x20bau:c.pc==0xc56eu?0x20bbu:0x20a8u,&c.a))
                return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xc56a: case 0xc570: cmp(&c,c.a,0xffu); c.pc+=2; n=2; break;
        case 0xc56c: case 0xc572:
            if (!(c.p&2u)) { c.pc=c.pc==0xc56cu?0xc572u:0xc57bu; n=4; }
            else { c.pc+=2; n=2; } break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    const uint8_t code[]={
        0x73,0x2b,0x29,0x2e,0x29,0x03,0x00,0xee,us?0x8f:0x8e,0x2d,
        0xad,us?0x88:0x87,0x2d,0xf0,0x06,0xad,us?0x8f:0x8e,0x2d,0x8d,us?0x92:0x91,0x2d,
        0xa6,0xb2,0xa5,0xb4,0x9d,us?0x93:0x92,0x2d,0xa5,0xb5,0x9d,us?0xab:0xaa,0x2d,
        0xa5,0xb0,0x9d,us?0xc3:0xc2,0x2d,0x9e,us?0xdb:0xda,0x2d,0xa9,0x18,0x85,0x8a,
        0xa9,0x80,0x85,0x8b,0xa6,0xb4,0xa4,0xb5,0x20,us?0xe3:0xdd,0x45};
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        !((cpu->sp==0xeau && word(b,0x21f0u,us?0x4627u:0x4621u)) ||
          (cpu->sp==0xf1u && postwait_resume_outer_frame(b,us))) ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6eu ||
        !bytes(b,0xc51au,(const uint8_t[]){0x20,us?0xe3:0xdd,0x45,0x56,0xd1},5) ||
        !bytes(b,0xc51fu,code,sizeof code)) return false;
    TheronV1ColdCpu c=*cpu;
    uint8_t v;
    unsigned n;
    switch(c.pc) {
    case 0xc526: if (!rd(b,(us?0x2d8f:0x2d8e),&v)) return false;
        ++v; if (!wr(b,(us?0x2d8f:0x2d8e),v)) return false;
        nz(&c,v); c.pc+=3; n=7; break;
    case 0xc529: if (!rd(b,(us?0x2d88:0x2d87),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xc52c: { bool take=(c.p&2u)!=0;
        c.pc=take?0xc534u:0xc52eu; n=take?4:2; break; }
    case 0xc52e: if (!rd(b,(us?0x2d8f:0x2d8e),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xc531: if (!wr(b,(us?0x2d92:(us?0x2d92:0x2d91)),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xc534: case 0xc550:
        if (!rd(b,c.pc==0xc534u?0x20b2u:0x20b4u,&c.x)) return false;
        nz(&c,c.x); c.pc+=2; n=4; break;
    case 0xc536: case 0xc53b: case 0xc540:
        if (!rd(b,c.pc==0xc536u?0x20b4u:c.pc==0xc53bu?0x20b5u:0x20b0u,&c.a))
            return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xc538: case 0xc53d: case 0xc542: {
        uint16_t dst=c.pc==0xc538u?(us?0x2d93u:0x2d92u):c.pc==0xc53du?(us?0x2dabu:0x2daau):(us?0x2dc3u:0x2dc2u);
        if (!wr(b,(uint16_t)(dst+c.x),c.a)) return false;
        c.pc+=3; n=5; break; }
    case 0xc545: if (!wr(b,(uint16_t)((us?0x2ddbu:0x2ddau)+c.x),0)) return false;
        c.pc+=3; n=5; break;
    case 0xc548: case 0xc54c: c.a=c.pc==0xc548u?0x18u:0x80u;
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc54a: case 0xc54e:
        if (!wr(b,c.pc==0xc54au?0x208au:0x208bu,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xc554: if (!push(b,&c,0xc5u) || !push(b,&c,0x56u)) return false;
        c.pc=us?0x45e3u:0x45ddu; n=7; break;
    case 0xc552: if (!rd(b,0x20b5,&c.y)) return false;
        nz(&c,c.y); c.pc+=2; n=4; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_game_command_reference_restore_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    int command_far=command_far_kind(b,jp);
    /* The second JP outline returns through the inline gateway at $D9BC.
     * Its enclosing mapper frame is still on the stack. */
    static const uint8_t low_outline_outer[]={0xe8,0xda,0x77,0x45,0x5c,0xce,
        0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    bool low_outline=jp && cpu && cpu->sp==0xecu && b && b->bound &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[3]>=0x68u && b->mpr[3]<=0x87u && b->mpr[5]==0x70u &&
        b->mpr[6]==0x6au && b->mpr[7]==0 && bytes(b,0x21ed,low_outline_outer,sizeof low_outline_outer) &&
        bytes(b,0xd9ba,(const uint8_t[]){0xa9,4,0x20,0xdd,0x45,0x2c,0x0e,0xa6,0xbb,0x60},10);
    /* $C130 consumes its synthetic return, leaving $C63F above the
     * enclosing $DB96 frame for the inline restore. */
    static const uint8_t c130_outer[]={0x3f,0xc6,0x96,0xdb,0x77,0x45,0x5c,0xce,
        0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    bool low_wait_c130=jp && cpu && cpu->sp==0xe8u && b && b->bound &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[3]>=0x68u && b->mpr[3]<=0x87u && b->mpr[5]==0x70u &&
        b->mpr[6]==0x6au && b->mpr[7]==0 &&
        word(b,0x21e9u,0xc63fu) && word(b,0x21ebu,0xc6adu) &&
        word(b,0x21edu,0xdbacu) &&
        bytes(b,0x21efu,(const uint8_t[]){0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
            0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40},17) &&
        bytes(b,0xc6abu,(const uint8_t[]){0x20,0x3d,0xc6},3) &&
        bytes(b,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) &&
        bytes(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4);
    bool low_c130=jp && cpu && cpu->sp==0xeau && b && b->bound &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[3]>=0x68u && b->mpr[3]<=0x87u && b->mpr[5]==0x70u &&
        b->mpr[6]==0x6au && b->mpr[7]==0 &&
        bytes(b,0x21ebu,c130_outer,sizeof c130_outer) &&
        bytes(b,0xc63du,(const uint8_t[]){0x20,0x2c,0xc1},3) &&
        bytes(b,0xc12cu,(const uint8_t[]){0x20,0x3a,0x45,0x06},4) &&
        bytes(b,0xc142u,(const uint8_t[]){0x60},1);
    /* The empty tile branch consumes $457D, leaving the $DBD2
     * caller below the inline restore. */
    bool low_us_exit_restore=!jp && cpu && cpu->sp==0xecu &&
        lub_loop_frame(b) && word(b,0x21edu,0xdbd2u) &&
        bytes(b,0xd6afu,(const uint8_t[]){0x20,0x40,0x45,0x07},4) &&
        bytes(b,0xdbd0u,(const uint8_t[]){0x20,0xaf,0xd6,0x20,0xe3,0x45},6);
    bool low_us_bat_restore=!jp && cpu && cpu->sp==0xecu &&
        lub_frame(b,0);
    bool low_us_cc85_restore=!jp && cpu &&
        ((cpu->sp==0xe9u && word(b,0x21eau,0x4627u) &&
          theron_v1_native_game_command_us_cc85_frame(b,cpu->sp,0u)) ||
         (cpu->sp==0xe4u && word(b,0x21e5u,0x4627u) &&
          theron_v1_native_game_command_us_cc85_frame(b,cpu->sp,0u)));
    /* The $DBC6 exit returns to the next enclosing inline trampoline.
     * Its saved caller is $CE6F, below the consumed $457D return. */
    static const uint8_t low_us_outer[]={0x6f,0xce,0x7d,0x45,0xbc,0xcc,
        0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
    /* The $CE70 RTS consumes the inner trampoline. The enclosing
     * $457E restore then resumes the real $CCBA caller. */
    static const uint8_t low_us_final[]={0x7d,0x45,0xbc,0xcc,0x7d,0x45,
        0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
    bool low_us_final_frame=!jp && cpu && b && b->bound &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[3]>=0x68u && b->mpr[3]<=0x87u && b->mpr[5]==0x70u &&
        b->mpr[6]==0x6au && b->mpr[7]==0 && bytes(b,0x4036,(const uint8_t[]){0x50},1) &&
        ((cpu->sp==0xf8u && bytes(b,0x21fb,low_us_final+8,4u)) ||
         bytes(b,0x21f5,low_us_final+2,sizeof low_us_final-2u)) &&
        bytes(b,0xce6d,(const uint8_t[]){0x20,0x0e,0xda,0x60},4) &&
        bytes(b,0xccba,(const uint8_t[]){0x20,0x52,0xcd,0x60},4) &&
        bytes(b,0xcd52,(const uint8_t[]){0x20,0x40,0x45,0x03,0x85,0xbb},6);
    if (low_us_final_frame && cpu->pc==0xce70u && cpu->sp==0xf2u &&
        cycles && !(cpu->p&0x28u)) {
        TheronV1ColdCpu c=*cpu;
        uint8_t lo,hi;
        if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x7du || hi!=0x45u)
            return false;
        c.pc=0x457eu; *cpu=c; *cycles=7; return true;
    }
    /* The $CCBD RTS returns to the third enclosing inline restore.
     * Its saved outer far return remains on the original stack. */
    if (low_us_final_frame && cpu->pc==0xccbdu && cpu->sp==0xf6u &&
        cycles && !(cpu->p&0x28u)) {
        TheronV1ColdCpu c=*cpu;
        uint8_t lo,hi;
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x7du || hi!=0x45u)
            return false;
        c.pc=0x457eu; *cpu=c; *cycles=7; return true;
    }
    bool low_us_final_last_restore=low_us_final_frame && cpu->sp==0xf8u &&
        bytes(b,0x21fbu,(const uint8_t[]){0x69,0x07,0x42},3);
    bool low_us_final_restore=low_us_final_frame && cpu->sp==0xf4u;
    bool low_us_outer_restore=!jp && cpu && cpu->sp==0xf0u && b && b->bound &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[3]>=0x68u && b->mpr[3]<=0x87u && b->mpr[5]==0x70u &&
        b->mpr[6]==0x6au && b->mpr[7]==0 && bytes(b,0x4036,(const uint8_t[]){0x50},1) &&
        bytes(b,0x21f1,low_us_outer,sizeof low_us_outer) &&
        bytes(b,0xce6d,(const uint8_t[]){0x20,0x0e,0xda,0x60},4);
    /* The selected JP empty-slot loop consumes its $4577 synthetic
     * return at $DBD4. The next reverse gateway resumes the $CE5A
     * caller, with the enclosing mapper frame still live. */
    static const uint8_t low_jp_outer[]={0x5c,0xce,0x77,0x45,0xa9,0xcc,
        0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    bool low_jp_base=jp && cpu && b && b->bound &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[3]>=0x68u && b->mpr[3]<=0x87u && b->mpr[5]==0x70u &&
        b->mpr[6]==0x6au && b->mpr[7]==0;
    bool low_jp_outer_restore=low_jp_base && cpu->sp==0xf0u &&
        bytes(b,0x21f1,low_jp_outer,sizeof low_jp_outer) &&
        bytes(b,0xdbcf,(const uint8_t[]){0xa6,0xbb,0x9e,0x6f,0x29,0x60},6) &&
        bytes(b,0xce5a,(const uint8_t[]){0x20,0xfb,0xd9,0x60},4);
    /* Each RTS consumes another fixed trampoline return. The second
     * and third reverse copies resume $CCAA and $4622 respectively. */
    bool low_jp_second_restore=low_jp_base && cpu->sp==0xf4u &&
        bytes(b,0x21f5,low_jp_outer+4u,sizeof low_jp_outer-4u) &&
        bytes(b,0xcca7,(const uint8_t[]){0x20,0x3f,0xcd,0x60},4);
    bool low_jp_final_restore=low_jp_base && cpu->sp==0xf8u &&
        bytes(b,0x21f9,low_jp_outer+8u,sizeof low_jp_outer-8u) &&
        bytes(b,0x4622,(const uint8_t[]){0x85,0xd8,0x68,0x53,0x40,0xa5,0xd8,0x60},8);
    /* The $D156 inline helper returns through $4578 with the
     * $C51A far frame still live beneath the helper return. */
    bool scan_restore=jp && cpu && cpu->sp==0xe4u && b && b->bound &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6bu &&
        word(b,0x21e5u,0x4621u) &&
        theron_v1_startup_slot_frame(b,true) &&
        bytes(b,0xcc77u,(const uint8_t[]){0x20,0x3a,0x45,0x04},4);
    unsigned query_shift=jp_slot_builder_shift(b);
    /* The US square's inline copy leaves the $5042 JSR return above
     * the $503A BSR return when the synthetic $457D is consumed. */
    uint8_t us_square_bank=0;
    bool us_square_restore=!jp && cpu && b && b->bound &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        (cpu->sp==0xe3u || cpu->sp==0xdcu) &&
        word(b,pose_stack(cpu->sp,1),0x5042u) &&
        word(b,pose_stack(cpu->sp,3),0x503au) &&
        (word(b,pose_stack(cpu->sp,5),0xc2a8u) ||
         (word(b,pose_stack(cpu->sp,5),0xc331u) &&
          bytes(b,0xc32fu,(const uint8_t[]){0x20,0x39,0x50},3))) &&
        word(b,pose_stack(cpu->sp,7),0x457du) &&
        word(b,pose_stack(cpu->sp,9),0x4627u) &&
        rd(b,pose_stack(cpu->sp,11),&us_square_bank) && us_square_bank==0x6eu &&
        word(b,pose_stack(cpu->sp,12),0x5d50u) &&
        word(b,pose_stack(cpu->sp,14),cpu->sp==0xe3u?0xc5e2u:0xc578u) &&
        bytes(b,0x4fc7u,(const uint8_t[]){0x20,0x40,0x45,0x03},4) &&
        bytes(b,0x5039u,(const uint8_t[]){0x44,0x05,0x86,0x36,0x84,0x37,0x60,0x20,0xc7,0x4f},10);
    bool slot_query_restore=jp && cpu && cpu->sp==(uint8_t)(0xdcu+query_shift) &&
        b && b->bound && b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,pose_stack(cpu->sp,1),0x503du) &&
        word(b,pose_stack(cpu->sp,3),0x5035u) &&
        jp_slot_builder_root(b,query_shift) && word(b,pose_stack(cpu->sp,5),jp_slot_builder_return(b,query_shift)) &&
        bytes(b,0x4fc2u,(const uint8_t[]){0x20,0x3a,0x45,0x03},4) &&
        bytes(b,0x503bu,(const uint8_t[]){0x20,0xc2,0x4f},3);
    bool io_restore=cpu && cpu->sp==0xe4u && b && b->bound &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,0x21e5u,jp?0x4621u:0x4627u) &&
        bytes(b,0x21e7u,(const uint8_t[]){0x6d,0xc4,0xc4,jp?0x77:0x7d,0x45,
            jp?0x21:0x27,0x46,0x6e,jp?0x4e:0x50,0x5d,0xe2,0xc5},12) &&
        bytes(b,0xc0c2u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x04},4);
    /* The US bounds return consumes $457D above the enclosing
     * $4627/$6E/$5D50 far frame. */
    bool us_bounds_restore=!jp && cpu && cpu->sp==0xebu && b && b->bound &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,0x21ecu,0x4627u) &&
        bytes(b,0x21eeu,(const uint8_t[]){0x6e,0x50,0x5d,0xe2,0xc5},5) &&
        bytes(b,0x5d72u,(const uint8_t[]){0x20,0xe3,0x45,0x2b,0x71,0x60},6) &&
        bytes(b,0xc4c5u,(const uint8_t[]){0x73,0xa8,0x20,0x36,0x20,0x02,0x00,0x60},8);
    bool slot_restore=jp && cpu && cpu->sp==0xe2u && b && b->bound &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,0x21e3u,0x4621u) && bytes(b,0x21e5u,(const uint8_t[]){0x6e,0x4e,0x5d,0x78,0xc5},5) &&
        bytes(b,0xc23eu,(const uint8_t[]){0x20,0x3a,0x45,0x14},4);
    bool jp_slot_caller_restore=cpu && cpu->sp==0xf6u && b && b->bound &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6eu &&
        word(b,0x21f7u,jp?0x4621u:0x4627u) &&
        bytes(b,0x21f9u,(const uint8_t[]){0x69,jp?0x89:0x8b,0x5d,jp?0x09:0x0c,0x42,0x3f,0x40},7) &&
        bytes(b,jp?0x5d85u:0x5d87u,(const uint8_t[]){0x20,jp?0xdd:0xe3,0x45,0x41,0xc1},5) &&
        bytes(b,0xc141u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x18},4);
    bool slot_restore_shift=jp && cpu && cpu->sp==0xebu && b && b->bound &&
        b->mpr[1]==0xf8u && b->mpr[2]==0x68u && b->mpr[6]==0x6du &&
        word(b,0x21ecu,0x4621u) &&
        bytes(b,0x21eeu,(const uint8_t[]){0x6e,0x4e,0x5d,0xe2,0xc5},5) &&
        bytes(b,0xc23eu,(const uint8_t[]){0x20,0x3a,0x45,0x14},4);
    bool postwait_restore_outer=cpu && cpu->sp==0xecu &&
        postwait_outer_frame(b,jp) && word(b,0x21edu,jp?0x4621u:0x4627u);
    bool postwait_restore=jp && cpu && cpu->sp==0xe5u && b && b->bound &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[6]==0x6eu && b->mpr[7]==0 &&
        word(b,0x21e6u,0x4621u) &&
        ((bytes(b,0x21e8u,(const uint8_t[]){0x6e,0x1e,0xc5},3) &&
          bytes(b,0xc51au,(const uint8_t[]){0x20,0xdd,0x45,0x56,0xd1},5)) ||
         (bytes(b,0x21e8u,(const uint8_t[]){0x6e,0x58,0xc5},3) &&
          bytes(b,0xc554u,(const uint8_t[]){0x20,0xdd,0x45,0x56,0xd1},5))) &&
        bytes(b,0xd156u,(const uint8_t[]){0x20,0x3a,0x45,0x06,0x86,0xbb},6);
    bool draw_restore=cpu && cpu->sp==0xd6u && selected_draw_outer(b,jp) &&
        bytes(b,0xce25u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x06,0x85,0xbb},6);
    bool ground_second_outer_restore=cpu && cpu->sp==0xedu && b && b->bound &&
        b->mpr[6]==0x6bu && selected_c7_helper_frame(b,jp) &&
        bytes(b,jp?0xc710u:0xc71eu,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x05,0x86,0xbb},6) &&
        bytes(b,jp?0xc7c6u:0xc7d4u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x01},4);
    bool ground_second_restore=cpu && cpu->sp==0xe9u && b && b->bound &&
        b->mpr[6]==0x6bu && word(b,0x21eau,jp?0xc81cu:0xc82au) &&
        word(b,0x21ecu,jp?0x4577u:0x457du) && selected_c7_helper_frame(b,jp) &&
        bytes(b,jp?0xc81au:0xc828u,(const uint8_t[]){0x20,jp?0x5d:0x6b,0xc8,0x60,
             0x20,jp?0x3a:0x40,0x45,0x02,0x85,0xbb},10);
    bool ground_inline_restore=cpu && cpu->sp==0xe9u && b && b->bound &&
        b->mpr[6]==0x6bu && word(b,0x21eau,jp?0xc819u:0xc827u) &&
        word(b,0x21ecu,jp?0x4577u:0x457du) && selected_c7_helper_frame(b,jp) &&
        bytes(b,jp?0xc81eu:0xc82cu,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x02,0x85,0xbb},6);
    bool ground=cpu && cpu->sp==0xe9u && b && b->bound && b->mpr[6]==0x6bu &&
        word(b,0x21eau,jp?0xc810u:0xc81eu) &&
        word(b,0x21ecu,jp?0x4577u:0x457du) && selected_c7_helper_frame(b,jp);
    static const uint8_t selected_outer[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    static const uint8_t selected_nested[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
        0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
        0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    bool selected_jp=jp && cpu && b && b->bound && b->mpr[0]==0xff &&
        b->mpr[1]==0xf8 && b->mpr[2]==0x68 && b->mpr[6]==0x6c &&
        b->mpr[7]==0 && (b->mpr[5]==0x70 || b->mpr[5]==0x71) &&
        cpu->sp==0xe5 && word(b,0x21e6,0xd15c) &&
        (bytes(b,0x21e8,selected_outer,sizeof selected_outer) ||
         bytes(b,0x21e8,selected_nested,sizeof selected_nested)) &&
        bytes(b,0xd1ce,(const uint8_t[]){0x20,0x3a,0x5e},3);
    /* The live selected display's local BSR remains below the reverse
     * gateway after the glyph routine consumes its synthetic return. */
    static const uint8_t live_outer_bytes[]={0x77,0x45,0x21,0x46,0x6a,0x30,0xdb,
        0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
        0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    bool live_jp=jp && cpu && b && b->bound && cpu->sp==0xe5u &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[5]==0x70u && b->mpr[6]==0x6cu && b->mpr[7]==0 &&
        (word(b,0x21e6u,0xd184u) || word(b,0x21e6u,0xd19eu)) &&
        bytes(b,0x21e8u,live_outer_bytes,sizeof live_outer_bytes) &&
        bytes(b,0xd1ccu,(const uint8_t[]){0x44,0x17,0x20,0x3a,0x5e},5) &&
        bytes(b,0xd1e5u,(const uint8_t[]){0x20,0xea,0xd0,0x20,0x3a,0x5e},6) &&
        bytes(b,0xd183u,(const uint8_t[]){0x44,0x1d},2) &&
        bytes(b,0xd19du,(const uint8_t[]){0x44,0x03},2);
    static const uint8_t live_outer_frame[]={0x21,0x46,0x6a,0x30,0xdb,
        0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,
        0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    bool live_outer=jp && cpu && b && b->bound && cpu->sp==0xe9u &&
        b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
        b->mpr[5]==0x70u && b->mpr[6]==0x6cu && b->mpr[7]==0 &&
        /* The selected caller has consumed its local return. Only the
         * enclosing far frame remains live here. */
        bytes(b,0x21eau,live_outer_frame,sizeof live_outer_frame) &&
        bytes(b,0xd1a2u,(const uint8_t[]){0xa2,0x37,0xa9,0x04,0x20,0x3a,0x45},7) &&
        bytes(b,0xd183u,(const uint8_t[]){0x44,0x1d},2) &&
        bytes(b,0xd19du,(const uint8_t[]){0x44,0x03},2);
    bool live_us_outer=!jp && cpu && cpu->sp==0xe9u &&
        theron_v1_native_game_command_us_outer_restore_frame(b);
    bool live_us_second=!jp && cpu && cpu->sp==0xe5u &&
        (theron_v1_native_game_command_us_second_restore_frame(b) ||
         theron_v1_native_game_command_us_third_restore_frame(b)) &&
        (b->mpr[5]==0x70u || b->mpr[5]==0x71u);
    if (!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
        !(us_bounds_restore || us_square_restore || jp_slot_caller_restore || slot_restore_shift || io_restore || slot_query_restore || postwait_restore_outer || scan_restore || slot_restore || postwait_restore || (cpu->sp==0xe1u && command_far>=0) || low_outline || low_wait_c130 || low_c130 || low_us_exit_restore || low_us_bat_restore || low_us_cc85_restore || low_us_outer_restore || low_us_final_restore || low_us_final_last_restore || low_jp_outer_restore || low_jp_second_restore || low_jp_final_restore || selected_jp || live_jp || live_outer || live_us_outer || live_us_second || ground || ground_inline_restore || ground_second_restore || ground_second_outer_restore || draw_restore ||
          (cpu->sp==0xf4u && theron_v1_native_game_command_reference_gateway_frame(b,jp)) ||
          (cpu->sp==0xf0u && theron_v1_startup_scene_draw_frame(b,jp)) ||
          (cpu->sp==0xddu && (command_far==1 || command_far==2) && word(b,0x21deu,command_far==2?0xd107u:0xd0a9u) &&
           bytes(b,command_far==2?0xd105u:0xd0a7u,(const uint8_t[]){0x20,0x8f,0xcf},3)) ||
          (cpu->sp==0xedu && theron_v1_startup_cf91_frame(b,jp)) ||
          (cpu->sp==0xeau && theron_v1_native_game_command_slot_frame(b,jp)))) return false;
    uint16_t base=jp?0x4578u:0x457eu;
    const uint8_t code[]={0x85,0xd8,0x84,0xd9,0xa4,0xd6,0xb9,0xff,0x22,
        0x8d,jp?0x98:0x9e,0x45,0x98,0x38,0xe9,0x02,
        0x8d,jp?0x94:0x9a,0x45,0xa5,0xd6,0x18,
        0xed,jp?0x98:0x9e,0x45,0x85,0xd6,
        0xc3,0x00,0x23,0xbb,0x20,0x00,0x00,0xa4,0xd9,0xa5,0xd8,0x60};
    for (unsigned i=0;i<sizeof code;i++) {
        uint8_t v;
        if (i==0x1cu || i==0x20u) continue; /* self-modified operands */
        if (!rd(b,(uint16_t)(base+i),&v) || v!=code[i]) return false;
    }
    TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
    /* The outer ground restore reloads the preceding $C7C6/$C7D4
     * descriptor ($01). The $C710/$C71E inline $05 describes the
     * current context, whose bytes were saved by the nested gateway. */
    uint8_t length=jp_slot_caller_restore ? 0x18u : slot_restore_shift ? 0x14u : (slot_query_restore || us_square_restore) ? 3u : scan_restore ? 4u : slot_restore ? 0x14u : (draw_restore || postwait_restore || postwait_restore_outer || us_bounds_restore) ? 6u : (ground_inline_restore || ground_second_restore) ? 2u : ground_second_outer_restore ? 1u : ground ? 5u : low_outline ? 1u : c.sp==0xddu ? 10u : c.sp==0xe1u ? (command_far==2?15u:command_far?3u:4u) : c.sp==0xedu ? 6u : c.sp==0xeau ? 9u : 7u;
#define R(a,v) do { if (!rd(b,(a),&(v))) return false; } while (0)
#define W(a,v) do { if (!wr(b,(a),(v))) return false; } while (0)
    switch ((uint16_t)(c.pc-base)) {
    case 0: W(0x20d8,c.a); c.pc+=2; n=4; break;
    case 2: W(0x20d9,c.y); c.pc+=2; n=4; break;
    case 4: R(0x20d6,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
    case 6:
        R((uint16_t)(0x22ffu+c.y),c.a);
        if((us_bounds_restore || io_restore || low_wait_c130 || low_c130 || selected_jp || live_jp || live_outer || live_us_outer || live_us_second || low_us_exit_restore || low_us_bat_restore || low_us_cc85_restore || low_us_outer_restore || low_us_final_restore || low_us_final_last_restore || low_jp_outer_restore || low_jp_second_restore || low_jp_final_restore) ? ((!c.a && !live_us_second) || c.a>32u) : c.a!=length) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 9:
        if((us_bounds_restore || io_restore || low_wait_c130 || low_c130 || selected_jp || live_jp || live_outer || live_us_outer || live_us_second || low_us_exit_restore || low_us_bat_restore || low_us_cc85_restore || low_us_outer_restore || low_us_final_restore || low_us_final_last_restore || low_jp_outer_restore || low_jp_second_restore || low_jp_final_restore) ? ((!c.a && !live_us_second) || c.a>32u) : c.a!=length) return false;
        W((uint16_t)(base+0x20u),c.a); c.pc+=3; n=5; break;
    case 12: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 13: c.p|=1u; ++c.pc; n=2; break;
    case 14: adc(&c,0xfdu); c.pc+=2; n=2; break;
    case 16: W((uint16_t)(base+0x1cu),c.a); c.pc+=3; n=5; break;
    case 19: R(0x20d6,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 21: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 22:
        R((uint16_t)(base+0x20u),v); adc(&c,(uint8_t)~v);
        c.pc+=3; n=5; break;
    case 25: W(0x20d6,c.a); c.pc+=2; n=4; break;
    case 27: {
        R((uint16_t)(base+0x1cu),lo); R((uint16_t)(base+0x20u),v);
        if(((us_bounds_restore || io_restore || low_wait_c130 || low_c130 || selected_jp || live_jp || live_outer || live_us_outer || live_us_second || low_us_exit_restore || low_us_bat_restore || low_us_cc85_restore || low_us_outer_restore || low_us_final_restore || low_us_final_last_restore || low_jp_outer_restore || low_jp_second_restore || low_jp_final_restore) ? (!v || v>32u) : v!=length) ||
           lo!=(uint8_t)(c.y-2u) || lo<v-1u) return false;
        /* Both ranges are in main RAM and do not overlap. Preflight reads
         * before modifying the stack or destination. */
        uint8_t saved[32];
        for(unsigned i=0;i<v;i++) R((uint16_t)(0x2300u+lo-i),saved[i]);
        if(!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for(unsigned i=0;i<v;i++) W((uint16_t)(0x20bbu-i),saved[i]);
        if(!pop(b,&c,&c.x) || !pop(b,&c,&c.a) || !pop(b,&c,&c.y)) return false;
        c.pc+=7; n=17u+6u*v; break;
    }
    case 34: R(0x20d9,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
    case 36: R(0x20d8,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
    case 38:
        R((uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),lo);
        R((uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),hi);
        if((uint16_t)(lo|((uint16_t)hi<<8))!=(us_bounds_restore?0x4627u:us_square_restore?0x5042u:io_restore?(jp?0x4621u:0x4627u):slot_query_restore?0x503du:postwait_restore_outer?(jp?0x4621u:0x4627u):jp_slot_caller_restore?(jp?0x4621u:0x4627u):(scan_restore || postwait_restore || slot_restore || slot_restore_shift)?0x4621u:(!jp && c.sp==0xe5u && word(b,0x21e6u,0x457du) &&
            theron_v1_native_game_command_us_cc85_frame(b,c.sp,4u))?0xcc88u:(low_wait_c130 || low_c130)?0xc63fu:low_jp_outer_restore?0xce5cu:low_jp_second_restore?0xcca9u:low_jp_final_restore?0x4621u:live_outer?0x4621u:live_us_outer?0x4627u:live_us_second?(theron_v1_native_game_command_us_third_restore_frame(b)?
            (word(b,0x21e6u,0xd184u)?0xd184u:0xd19eu):0xd15cu):live_jp?(word(b,0x21e6u,0xd184u)?0xd184u:0xd19eu):selected_jp?0xd15cu:low_outline?0xdae8u:low_us_exit_restore?0xdbd2u:low_us_bat_restore?0xdafbu:low_us_cc85_restore?0x4627u:low_us_outer_restore?0xce6fu:low_us_final_restore?0xccbcu:low_us_final_last_restore?0x4627u:draw_restore?(jp?0x4621u:0x4627u):ground_second_restore?(jp?0xc81cu:0xc82au):ground_inline_restore?(jp?0xc819u:0xc827u):ground?(jp?0xc810u:0xc81eu):c.sp==0xddu?(command_far==2?0xd107u:0xd0a9u):(c.sp==0xedu || c.sp==0xeau || c.sp==0xe1u)?(jp?0x4621u:0x4627u):
            c.sp==0xf0u?(jp?0xd8d1u:0xd8e4u):(jp?0xcc94u:0xcca7u)) ||
           !pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    default: return false;
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return true;
}

/* The second command calls $6F:$CF8F. Its inline $0A transfer leaves
 * the gateway return above the actual $D0A9 caller. The negative table
 * branch returns through the reverse gateway; the drawing branch at
 * $CFB1 remains a separate owner. */
bool theron_v1_native_game_command_second_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    const uint8_t prefix[]={
        0x20,jp?0x3a:0x40,0x45,0x0a,0x85,0xbb,0x86,0xb9,0x84,0xba,
        0xa5,0x8a,0x85,0xb8,0xa5,0x8b,0x85,0xb7,0x64,0xb5,0xa9,0x04,
        0x85,0xb4,0xa6,0xbb,0xbd,0x64,0xd0,0x10,0x03,0x4c,0x63,0xd0};
    const uint8_t loop[]={
        0xa9,0x02,0x85,0x8b,0xac,0xc7,0xca,0xb9,0xc7,0xca,0x85,0x8a,
        0xa5,0xb9,0xa6,0xbb,0xa4,0xba,0x20,0x8f,0xcf,
        0xce,0xc7,0xca,0xd0,0xe6,0x60};
    if (!cpu || !cycles || (cpu->p&0x28u) || (command_far_kind(b,jp)!=1 && command_far_kind(b,jp)!=2) ||
        !bytes(b,0xcf8fu,prefix,sizeof prefix) ||
        !bytes(b,0xd095u,loop,sizeof loop) ||
        !bytes(b,0xd063u,(const uint8_t[]){0x60},1)) return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t caller=command_far_kind(b,jp)==2?0xd107u:0xd0a9u;
    uint16_t helper=jp?0x453au:0x4540u, restore=jp?0x4578u:0x457eu;
    unsigned n=0; uint8_t v,lo,hi;
    if (c.pc>=helper && c.pc<=helper+61u)
        return theron_v1_native_game_command_helper_step(b,cpu,jp,cycles);
    if (c.pc>=restore && c.pc<=restore+38u && c.sp==0xddu)
        return theron_v1_native_game_command_reference_restore_step(b,cpu,jp,cycles);
    if (c.pc==0xcf8fu) {
        if (c.sp!=0xddu || !word(b,0x21deu,caller) ||
            !word(b,0x21e0u,jp?0x4577u:0x457du) ||
            !push(b,&c,0xcf) || !push(b,&c,0x91)) return false;
        c.pc=helper; n=7;
    } else if ((c.pc>=0xcf93u && c.pc<=0xcfaeu) || c.pc==0xd063u) {
        if (c.sp!=0xdbu || !word(b,0x21dcu,jp?0x4577u:0x457du) ||
            !word(b,0x21deu,caller)) return false;
        switch(c.pc) {
        case 0xcf93: if (!wr(b,0x20bb,c.a)) return false; c.pc+=2; n=4; break;
        case 0xcf95: if (!wr(b,0x20b9,c.x)) return false; c.pc+=2; n=4; break;
        case 0xcf97: if (!wr(b,0x20ba,c.y)) return false; c.pc+=2; n=4; break;
        case 0xcf99: if (!rd(b,0x208a,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcf9b: if (!wr(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
        case 0xcf9d: if (!rd(b,0x208b,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xcf9f: if (!wr(b,0x20b7,c.a)) return false; c.pc+=2; n=4; break;
        case 0xcfa1: if (!wr(b,0x20b5,0)) return false; c.pc+=2; n=4; break;
        case 0xcfa3: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xcfa5: if (!wr(b,0x20b4,c.a)) return false; c.pc+=2; n=4; break;
        case 0xcfa7: if (!rd(b,0x20bb,&c.x)) return false;
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xcfa9: if (!rd(b,(uint16_t)(0xd064u+c.x),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xcfac: if (!(c.p&0x80u)) { c.pc=0xcfb1u; n=4; }
            else { c.pc=0xcfaeu; n=2; } break;
        case 0xcfae: c.pc=0xd063u; n=4; break;
        case 0xd063:
            if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
                (uint16_t)(lo|((uint16_t)hi<<8))!=(jp?0x4577u:0x457du)) return false;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return false;
        }
    } else {
        if (c.sp!=0xdfu || !word(b,0x21e0u,jp?0x4577u:0x457du)) return false;
        switch(c.pc) {
        case 0xd095: c.a=2; nz(&c,c.a); c.pc+=2; n=2; break;
        case 0xd097: if (!wr(b,0x208b,c.a)) return false; c.pc+=2; n=4; break;
        case 0xd099: if (!rd(b,0xcac7,&c.y)) return false;
            nz(&c,c.y); c.pc+=3; n=5; break;
        case 0xd09c: if (!rd(b,(uint16_t)(0xcac7u+c.y),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5; break;
        case 0xd09f: if (!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
        case 0xd0a1: if (!rd(b,0x20b9,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xd0a3: if (!rd(b,0x20bb,&c.x)) return false;
            nz(&c,c.x); c.pc+=2; n=4; break;
        case 0xd0a5: if (!rd(b,0x20ba,&c.y)) return false;
            nz(&c,c.y); c.pc+=2; n=4; break;
        case 0xd0a7: if (!push(b,&c,0xd0) || !push(b,&c,0xa9)) return false;
            c.pc=0xcf8f; n=7; break;
        case 0xd0aa: if (!rd(b,0xcac7,&v) || !wr(b,0xcac7,(uint8_t)(v-1u))) return false;
            nz(&c,(uint8_t)(v-1u)); c.pc+=3; n=7; break;
        case 0xd0ad: if (!(c.p&2u)) { c.pc=0xd095; n=4; }
            else { c.pc=0xd0af; n=2; } break;
        case 0xd0af: if (!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
            (uint16_t)(lo|((uint16_t)hi<<8))!=(jp?0x4577u:0x457du)) return false;
            c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
        default: return false;
        }
    }
    *cpu=c; *cycles=n; return true;
}

/* The third selected scene command enters the distinct $D0B0 body.
 * The inline copy and tile builder are separate owners. */
bool theron_v1_native_game_command_third_transfer(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,bool jp,unsigned ratio)
{
 if(!t || t->active || !cpu || (cpu->p&0x28u) || command_far_kind(b,jp)!=2 ||
    cpu->sp!=0xdfu || !word(b,0x21e0u,jp?0x4577u:0x457du) ||
    (cpu->pc!=0xd0b4u && cpu->pc!=0xd0c6u) || (ratio!=3u && ratio!=12u) ||
    !bytes(b,0xd0b0u,(const uint8_t[]){0x20,jp?0x3a:0x40,0x45,0x0f,
      0x73,0x36,0x20,0xb9,0x20,0x02,0x00,0x85,0xb8,0x86,0xba,0x84,0xbb,
      0x20,jp?0x42:0x47,0x51,0x85,0xb0,0x73,0x3a,0x20,0xb5,0x20,0x02,0x00},29))
  return false;
 uint16_t src=cpu->pc==0xd0b4u?0x2036u:0x203au;
 uint16_t dst=cpu->pc==0xd0b4u?0x20b9u:0x20b5u;
 uint8_t v;
 for(unsigned i=0;i<2;i++)
  if(!rd(b,(uint16_t)(src+i),&v) || !rd(b,(uint16_t)(dst+i),&v)) return false;
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,.len=2,.ratio=ratio,
    .left=17u*ratio,.cpu=*cpu,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}

bool theron_v1_native_game_command_third_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 const uint8_t code[]={0x20,jp?0x3a:0x40,0x45,0x0f,
  0x73,0x36,0x20,0xb9,0x20,0x02,0x00,0x85,0xb8,0x86,0xba,0x84,0xbb,
  0x20,jp?0x42:0x47,0x51,0x85,0xb0,0x73,0x3a,0x20,0xb5,0x20,0x02,0x00,
  0xa5,0xb8,0x30,0x3b,0xa0,0x04,0xb1,0xb5,0x85,0xae,0x20,0x76,0x54};
 if(!cpu || !cycles || (cpu->p&0x28u) || command_far_kind(b,jp)!=2 ||
    !bytes(b,0xd0b0u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu;
 uint16_t helper=jp?0x453au:0x4540u;
 if(c.pc>=helper && c.pc<helper+62u)
  return theron_v1_native_game_command_helper_step(b,cpu,jp,cycles);
 if(c.pc==0xd0b0u) {
  if(c.sp!=0xe1u || !push(b,&c,0xd0u) || !push(b,&c,0xb2u)) return false;
  c.pc=helper; *cpu=c; *cycles=7; return true;
 }
 if(c.sp!=0xdfu || !word(b,0x21e0u,jp?0x4577u:0x457du)) return false;
 unsigned n; uint8_t lo,hi;
 switch(c.pc) {
 case 0xd0bbu: if(!wr(b,0x20b8,c.a)) return false; c.pc+=2; n=4; break;
 case 0xd0bdu: if(!wr(b,0x20ba,c.x)) return false; c.pc+=2; n=4; break;
 case 0xd0bfu: if(!wr(b,0x20bb,c.y)) return false; c.pc+=2; n=4; break;
 case 0xd0c1u:
  if(!push(b,&c,0xd0u) || !push(b,&c,0xc3u)) return false;
  c.pc=jp?0x5142u:0x5147u; n=7; break;
 case 0xd0c4u: if(!wr(b,0x20b0,c.a)) return false; c.pc+=2; n=4; break;
 case 0xd0cdu: if(!rd(b,0x20b8,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd0cfu: if(c.p&0x80u) {c.pc=0xd10cu; n=4;}
  else {c.pc+=2; n=2;} break;
 case 0xd0d1u: c.y=4; nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xd0d3u:
  if(!rd(b,0x20b5,&lo) || !rd(b,0x20b6,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xd0d5u: if(!wr(b,0x20ae,c.a)) return false; c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

/* The third command's address and empty-record path retain the selected
 * gateway frame. Each mapper and caller instruction is clocked separately. */
bool theron_v1_native_game_command_third_address_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
 const uint8_t address[]={0xaa,0xa9,0x0b,0x20,jp?0xf1:0xf7,0x44,
    0xbd,jp?0x88:0x28,0x94,0x18,0x69,jp?0x93:0x33,0x85,0x14,
    0x62,0x69,0x94,0x85,0x15,0x60};
 const uint8_t start[]={0x20,0x76,0x54,0xa0,0x03,0xb1,0x14,0x29,0x02,0xf0,0x2a};
 const uint8_t empty[]={0xa9,0x04,0x85,0xb7,0xa5,0xb0,0x20,0xed,0x44,
    0xa0,0x02,0xb1,0xb5,0x85,0xb3,0xc8,0xb1,0xb5,0x85,0xb4,0x80,0x3a};
 const uint8_t finish[]={0xa5,0xb3,0xc9,0xfe,0xd0,0x04,0xa5,0xb4,0xc9,0xff,
    0xd0,0xba,0xa5,0xb8,0x30,0x0d,0xf0,0x0b,0x85,0x8a,0xa6,0xba,
    0xa4,0xbb,0xa5,0xb7,0x20,0x64,0x5d,0x60};
 const uint8_t map3[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
 const uint8_t map4[]={0x08,0x48,0x18,0x65,0x00,0x53,0x10,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || command_far_kind(b,jp)!=2 ||
    !bytes(b,0x5476,address,sizeof address) || !bytes(b,0xd0d7,start,sizeof start) ||
    !bytes(b,0xd10c,empty,sizeof empty) || !bytes(b,0xd15c,finish,sizeof finish) ||
    !bytes(b,0x44ed,map3,sizeof map3) || !bytes(b,0x44f7,map4,sizeof map4)) return false;
 TheronV1ColdCpu c=*cpu;
 unsigned n=0; uint8_t lo,hi,v;
 bool mapper3=c.pc>=0x44edu && c.pc<=0x44f6u;
 bool mapper4=c.pc>=0x44f7u && c.pc<=0x4500u;
 if(mapper3 || mapper4) {
  uint16_t base=mapper3?0x44edu:0x44f7u;
  unsigned off=c.pc-base;
  unsigned depth=off==0u || off==9u?1u:off==1u || off==8u?2u:3u;
  if(!(off==0 || off==1 || off==2 || off==3 || off==5 || off==7 || off==8 || off==9) ||
     c.sp!=(uint8_t)((mapper3?0xddu:0xdbu)-(depth-1u))) return false;
  uint16_t raw=mapper3?0xd114u:0x547bu;
  if(!word(b,mapper3?0x21deu:0x21dcu,raw) ||
     !word(b,mapper3?0x21e0u:0x21deu,mapper3?0x457du:0xd0d9u)) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!rd(b,0x2000,&v)) return false; adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,mapper3?3u:4u,c.a)) return false;
   c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=raw) return false;
   c.pc=(uint16_t)(raw+1u); n=7; break;
  default: return false;
  }
 } else if(c.pc>=0x5476u && c.pc<=0x5489u) {
  if(c.sp!=0xddu || !word(b,0x21de,0xd0d9) || !word(b,0x21e0,0x457d)) return false;
  switch(c.pc) {
  case 0x5476: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 0x5477: c.a=0x0b; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x5479: if(!push(b,&c,0x54) || !push(b,&c,0x7b)) return false;
   c.pc=0x44f7; n=7; break;
  case 0x547c: if(!rd(b,(uint16_t)(0x9428u+c.x),&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 0x547f: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x5480: adc(&c,0x33); c.pc+=2; n=2; break;
  case 0x5482: if(!wr(b,0x2014,c.a)) return false; c.pc+=2; n=4; break;
  case 0x5484: c.a=0; ++c.pc; n=2; break;
  case 0x5485: adc(&c,0x94); c.pc+=2; n=2; break;
  case 0x5487: if(!wr(b,0x2015,c.a)) return false; c.pc+=2; n=4; break;
  case 0x5489: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=0xd0d9) return false;
   c.pc=0xd0da; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=0xdfu || !word(b,0x21e0,0x457d)) return false;
  switch(c.pc) {
  case 0xd0d7: if(!push(b,&c,0xd0) || !push(b,&c,0xd9)) return false;
   c.pc=0x5476; n=7; break;
  case 0xd0da: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xd0dc: if(!rd(b,0x2014,&lo) || !rd(b,0x2015,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xd0de: c.a&=2; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xd0e0: if(c.p&2u) {c.pc=0xd10c; n=4;} else {c.pc=0xd0e2; n=2;} break;
  case 0xd10c: c.a=4; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0xd10e: if(!wr(b,0x20b7,c.a)) return false; c.pc+=2; n=4; break;
  case 0xd110: if(!rd(b,0x20b0,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xd112: if(!push(b,&c,0xd1) || !push(b,&c,0x14)) return false;
   c.pc=0x44ed; n=7; break;
  case 0xd115: c.y=2; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0xd117: case 0xd11c:
   if(!rd(b,0x20b5,&lo) || !rd(b,0x20b6,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 0xd119: case 0xd11e:
   if(!wr(b,c.pc==0xd119?0x20b3:0x20b4,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xd11b: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 0xd120: c.pc=0xd15c; n=4; break;
  case 0xd15c: case 0xd162: case 0xd168: case 0xd174:
   if(!rd(b,c.pc==0xd15c?0x20b3:c.pc==0xd162?0x20b4:
       c.pc==0xd168?0x20b8:0x20b7,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xd15e: case 0xd164: {
   uint8_t value=c.pc==0xd15e?0xfeu:0xffu;
   uint8_t result=(uint8_t)(c.a-value);
   c.p=(uint8_t)((c.p&~1u)|(c.a>=value?1u:0u)); nz(&c,result);
   c.pc+=2; n=2; break;
  }
  case 0xd160: if(!(c.p&2u)) {c.pc=0xd166; n=4;} else {c.pc=0xd162; n=2;} break;
  case 0xd166: if(!(c.p&2u)) {c.pc=0xd122; n=4;} else {c.pc=0xd168; n=2;} break;
  case 0xd16a: if(c.p&0x80u) {c.pc=0xd179; n=4;} else {c.pc=0xd16c; n=2;} break;
  case 0xd16c: if(c.p&2u) {c.pc=0xd179; n=4;} else {c.pc=0xd16e; n=2;} break;
  case 0xd16e: if(!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 0xd170: case 0xd172:
   if(!rd(b,c.pc==0xd170?0x20ba:0x20bb,&v)) return false;
   if(c.pc==0xd170) c.x=v; else c.y=v;
   nz(&c,v); c.pc+=2; n=4; break;
  case 0xd179: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
      (uint16_t)(lo|((unsigned)hi<<8))!=0x457d) return false;
   c.pc=0x457e; n=7; break;
  default: return false; /* Positive and drawing paths have separate owners. */
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* US third-command attribute decode and its coordinate/selector helpers.
 * The selected far frame remains live beneath each ordinary JSR frame.
 * Stop before the separate drawing and collision callees. */
bool theron_v1_native_game_command_third_positive_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t caller[]={
  0x20,0xc7,0x53,0x85,0xaf,0xa5,0x29,0x20,0x2b,0x58,0x85,0xad,
  0xa5,0xb8,0x85,0x8b,0xa5,0xad,0xc9,0xff,0xf0,0x05,0xa6,0xaf,
  0x20,0x77,0x59,0x85,0x8a,0xa5,0xae,0xa6,0xba,0xa4,0xbb,
  0x20,0x8f,0xcf,0xc6,0xaf,0x10,0xe2};
 static const uint8_t attr[]={0xa0,0x0e,0xb1,0x3a,0x4a,0x4a,0x4a,0x4a,0x4a,0x29,3,0x60};
 static const uint8_t coord[]={0xaa,0xa0,5,0xb1,0x3a,0xe4,0x3e,0xd0,7,
  0x20,0xd0,0x54,0xa0,3,0xb1,0x14,0x60};
 static const uint8_t map[]={0x64,0x15,0x0a,0x26,0x15,0x0a,0x26,0x15,
  0x0a,0x26,0x15,0x0a,0x26,0x15,0x18,0x69,0x17,0x85,0x14,
  0xa5,0x15,0x69,0x9a,0x85,0x15,0xa9,0x0b,0x20,0xf7,0x44,0x60};
 static const uint8_t selector[]={0xe0,0,0xf0,5,0x4a,0x4a,0xca,0xd0,0xfb,0x29,3,0x60};
 static const uint8_t mapper[]={8,0x48,0x18,0x65,0,0x53,0x10,0x68,0x28,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || command_far_kind(b,false)!=2 ||
    !bytes(b,0xd0e2,caller,sizeof caller) || !bytes(b,0x53c7,attr,sizeof attr) ||
    !bytes(b,0x582b,coord,sizeof coord) || !bytes(b,0x54d0,map,sizeof map) ||
    !bytes(b,0x5977,selector,sizeof selector) || !bytes(b,0x44f7,mapper,sizeof mapper))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
#define R(a,v) do { if(!rd(b,(a),&(v))) return false; } while(0)
#define W(a,v) do { if(!wr(b,(a),(v))) return false; } while(0)
 if(c.pc>=0x53c7u && c.pc<=0x53d2u) {
  if(c.sp!=0xddu || !word(b,0x21de,0xd0e4) || !word(b,0x21e0,0x457d)) return false;
  switch(c.pc) {
  case 0x53c7: c.y=0x0e; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x53c9: R(0x203a,lo); R(0x203b,hi);
   R((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a); nz(&c,c.a); c.pc+=2; n=7; break;
  case 0x53cb: case 0x53cc: case 0x53cd: case 0x53ce: case 0x53cf:
   c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
  case 0x53d0: c.a&=3; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x53d2: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
   (uint16_t)(lo|((unsigned)hi<<8))!=0xd0e4) return false;
   c.pc=0xd0e5; n=7; break;
  default: return false;
  }
 } else if(c.pc>=0x582bu && c.pc<=0x583bu) {
  if(c.sp!=0xddu || !word(b,0x21de,0xd0eb) || !word(b,0x21e0,0x457d)) return false;
  switch(c.pc) {
  case 0x582b: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
  case 0x582c: c.y=5; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x582e: R(0x203a,lo); R(0x203b,hi);
   R((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a); nz(&c,c.a); c.pc+=2; n=7; break;
  case 0x5830: R(0x203e,v); c.p=(uint8_t)((c.p&~1u)|(c.x>=v));
   nz(&c,(uint8_t)(c.x-v)); c.pc+=2; n=4; break;
  case 0x5832: c.pc=(c.p&2u)?0x5834:0x583b; n=(c.p&2u)?2:4; break;
  case 0x5834: if(!push(b,&c,0x58) || !push(b,&c,0x36)) return false;
   c.pc=0x54d0; n=7; break;
  case 0x5837: c.y=3; nz(&c,c.y); c.pc+=2; n=2; break;
  case 0x5839: R(0x2014,lo); R(0x2015,hi);
   R((uint16_t)((lo|((unsigned)hi<<8))+c.y),c.a); nz(&c,c.a); c.pc+=2; n=7; break;
  case 0x583b: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
   (uint16_t)(lo|((unsigned)hi<<8))!=0xd0eb) return false;
   c.pc=0xd0ec; n=7; break;
  default: return false;
  }
 } else if(c.pc>=0x54d0u && c.pc<=0x54eeu) {
  if(c.sp!=0xdbu || !word(b,0x21dc,0x5836) || !word(b,0x21de,0xd0eb)) return false;
  switch(c.pc) {
  case 0x54d0: W(0x2015,0); c.pc+=2; n=4; break;
  case 0x54d2: case 0x54d5: case 0x54d8: case 0x54db:
   c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
  case 0x54d3: case 0x54d6: case 0x54d9: case 0x54dc: {
   R(0x2015,v); unsigned carry=c.p&1u; c.p=(uint8_t)((c.p&~1u)|(v>>7));
   v=(uint8_t)((v<<1)|carry); W(0x2015,v); nz(&c,v); c.pc+=2; n=6; break;
  }
  case 0x54de: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 0x54df: R(0x2014,v); adc(&c,v); c.pc+=2; n=2; break;
  case 0x54e1: W(0x2014,c.a); c.pc+=2; n=4; break;
  case 0x54e3: R(0x2015,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
  case 0x54e5: adc(&c,0x9a); c.pc+=2; n=2; break;
  case 0x54e7: W(0x2015,c.a); c.pc+=2; n=4; break;
  case 0x54e9: c.a=0x0b; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x54eb: if(!push(b,&c,0x54) || !push(b,&c,0xed)) return false;
   c.pc=0x44f7; n=7; break;
  case 0x54ee: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
   (uint16_t)(lo|((unsigned)hi<<8))!=0x5836) return false;
   c.pc=0x5837; n=7; break;
  default: return false;
  }
 } else if(c.pc>=0x44f7u && c.pc<=0x4500u) {
  unsigned off=c.pc-0x44f7u;
  unsigned depth=off==0||off==9?1u:off==1||off==8?2u:3u;
  if(c.sp!=(uint8_t)(0xd9u-(depth-1u)) ||
    !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth)),0x54ed) ||
    !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+2u)),0x5836) ||
    !word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+depth+4u)),0xd0eb)) return false;
  switch(off) {
  case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: R(0x2000,v); adc(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,4,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
   (uint16_t)(lo|((unsigned)hi<<8))!=0x54ed) return false;
   c.pc=0x54ee; n=7; break;
  default: return false;
  }
 } else if(c.pc>=0x5977u && c.pc<=0x5982u) {
  if(c.sp!=0xddu || !word(b,0x21de,0xd0fc) || !word(b,0x21e0,0x457d)) return false;
  switch(c.pc) {
  case 0x5977: c.p|=1u; nz(&c,c.x); c.pc+=2; n=2; break;
  case 0x5979: c.pc=(c.p&2u)?0x5980:0x597b; n=(c.p&2u)?4:2; break;
  case 0x597b: case 0x597c: c.p=(uint8_t)((c.p&~1u)|(c.a&1u));
   c.a>>=1; nz(&c,c.a); ++c.pc; n=2; break;
  case 0x597d: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
  case 0x597e: c.pc=(c.p&2u)?0x5980:0x597b; n=(c.p&2u)?2:4; break;
  case 0x5980: c.a&=3; nz(&c,c.a); c.pc+=2; n=2; break;
  case 0x5982: if(!pop(b,&c,&lo) || !pop(b,&c,&hi) ||
   (uint16_t)(lo|((unsigned)hi<<8))!=0xd0fc) return false;
   c.pc=0xd0fd; n=7; break;
  default: return false;
  }
 } else {
  if(c.sp!=0xdfu || !word(b,0x21e0,0x457d)) return false;
  switch(c.pc) {
  case 0xd0e2: if(!push(b,&c,0xd0) || !push(b,&c,0xe4)) return false;
   c.pc=0x53c7; n=7; break;
  case 0xd0e5: W(0x20af,c.a); c.pc+=2; n=4; break;
  case 0xd0e7: R(0x2029,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xd0e9: if(!push(b,&c,0xd0) || !push(b,&c,0xeb)) return false;
   c.pc=0x582b; n=7; break;
  case 0xd0ec: W(0x20ad,c.a); c.pc+=2; n=4; break;
  case 0xd0ee: R(0x20b8,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xd0f0: W(0x208b,c.a); c.pc+=2; n=4; break;
  case 0xd0f2: R(0x20ad,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xd0f4: { uint8_t d=(uint8_t)(c.a-0xffu);
   c.p=(uint8_t)((c.p&~1u)|(c.a>=0xffu)); nz(&c,d); c.pc+=2; n=2; break; }
  case 0xd0f6: c.pc=(c.p&2u)?0xd0fd:0xd0f8; n=(c.p&2u)?4:2; break;
  case 0xd0f8: R(0x20af,c.x); nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xd0fa: if(!push(b,&c,0xd0) || !push(b,&c,0xfc)) return false;
   c.pc=0x5977; n=7; break;
  case 0xd0fd: W(0x208a,c.a); c.pc+=2; n=4; break;
  case 0xd0ff: R(0x20ae,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xd101: R(0x20ba,c.x); nz(&c,c.x); c.pc+=2; n=4; break;
  case 0xd103: R(0x20bb,c.y); nz(&c,c.y); c.pc+=2; n=4; break;
  case 0xd105: if(!push(b,&c,0xd1) || !push(b,&c,0x07)) return false;
   c.pc=0xcf8f; n=7; break;
  case 0xd108: R(0x20af,v); --v; W(0x20af,v); nz(&c,v); c.pc+=2; n=6; break;
  case 0xd10a: c.pc=(c.p&0x80u)?0xd0ee:0xd10c; n=(c.p&0x80u)?4:2; break;
  default: return false;
  }
 }
#undef W
#undef R
 *cpu=c; *cycles=n; return true;
}

/* The third US command's drawing loop has separate block transfers.
 * Each is one HuC6280 instruction, clocked without IRQ sampling inside it. */
static bool third_draw_code(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={
  0x73,0xb3,0x20,0x36,0x20,2,0,0x20,0x7e,0x51,
  0x73,0x36,0x20,0xb1,0x20,2,0,0x73,0xb3,0x20,0x36,0x20,2,0,
  0x20,0x4a,0x46,0x20,0x1f,0x51,0x20,0x11,0x51,0xc9,5,0xd0,4,
  0xa9,0,0x85,0xb7,0x73,0xba,0x20,0x45,0x20,2,0,0x20,0x78,0x5d,
  0x73,0xb1,0x20,0xb3,0x20,2,0,0xa5,0xb3,0xc9,0xfe,0xd0,4,
  0xa5,0xb4,0xc9,0xff,0xd0,0xba,0xa5,0xb8,0x30,0x0d,0xf0,0x0b,
  0x85,0x8a,0xa6,0xba,0xa4,0xbb,0xa5,0xb7,0x20,0x64,0x5d,0x60};
 return command_far_kind(b,false)==2 && bytes(b,0xd122,code,sizeof code);
}
bool theron_v1_native_game_command_third_draw_transfer(TheronV1NativeLoadedTia *t,
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !c || c->sp!=0xdfu || (c->p&0x28u) ||
    (ratio!=3u && ratio!=12u) || !third_draw_code(b) || !word(b,0x21e0,0x457d))
  return false;
 uint16_t src,dst;
 switch(c->pc) {
 case 0xd122: case 0xd133: src=0x20b3; dst=0x2036; break;
 case 0xd12c: src=0x2036; dst=0x20b1; break;
 case 0xd14b: src=0x20ba; dst=0x2045; break;
 case 0xd155: src=0x20b1; dst=0x20b3; break;
 default: return false;
 }
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=3,.len=2,.ratio=ratio,
    .left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}
/* Execute the drawing caller between its separately owned callees.
 * JSRs expose the actual stack and stop at the callee entry. */
bool theron_v1_native_game_command_third_draw_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xdfu ||
    !third_draw_code(b) || !word(b,0x21e0,0x457d)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,d;
 switch(c.pc) {
 case 0xd129: case 0xd13a: case 0xd13d: case 0xd140: case 0xd152: case 0xd176: {
  uint16_t target=c.pc==0xd129?0x517e:c.pc==0xd13a?0x464a:
    c.pc==0xd13d?0x511f:c.pc==0xd140?0x5111:c.pc==0xd152?0x5d78:0x5d64;
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=target; n=7; break;
 }
 case 0xd143: v=5;
  d=(uint8_t)(c.a-v); c.p=(uint8_t)((c.p&~1u)|(c.a>=v)); nz(&c,d); c.pc+=2; n=2; break;
 case 0xd145: c.pc=(c.p&2u)?0xd147:0xd14b; n=(c.p&2u)?2:4; break;
 case 0xd147: c.a=0; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd149: if(!wr(b,0x20b7,c.a)) return false; c.pc+=2; n=4; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}


/* The third US command calls the pointer reader from $D129. The reader
 * retains $D12B above the selected command's $457D frame. The tile
 * builder is a separate owner while its BSR frame is live. */
bool theron_v1_native_game_command_third_pointer_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 const bool jp=false;
 const uint16_t pointer=0x517eu;
 if(!cpu || !cycles || (cpu->p&0x28u) || !third_draw_code(b) ||
    !bytes(b,0xd129u,(const uint8_t[]){0x20,0x7e,0x51},3)) return false;
 if(cpu->pc>=pointer && cpu->pc<=pointer+24u) {
  if(cpu->sp!=0xddu || !word(b,0x21deu,0xd12bu) ||
     !word(b,0x21e0u,0x457du)) return false;
  uint32_t ph=UINT32_C(2166136261); uint8_t v;
  for(unsigned i=0;i<25u;i++) {
   if(!rd(b,(uint16_t)(pointer+i),&v)) return false;
   ph=(ph^v)*UINT32_C(16777619);
  }
  if(ph!=UINT32_C(0xf324c6ab)) return false;
  TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
  switch(c.pc-pointer) {
  case 0: case 6:
   if(!rd(b,c.pc==pointer?0x2036u:0x2037u,&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=4; break;
  case 2: case 8: cmp(&c,c.a,c.pc==pointer+2u?0xfeu:0xffu); c.pc+=2; n=2; break;
  case 4: case 10: {
   bool take=c.pc==pointer+4u?!(c.p&2u):!!(c.p&2u);
   c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==pointer+4u?4u:12u):0u));
   n=take?4:2; break;
  }
  case 12: {
   uint16_t raw=(uint16_t)(pointer+13u);
   if(!push(b,&c,(uint8_t)(raw>>8)) || !push(b,&c,(uint8_t)raw)) return false;
   c.pc=jp?0x5142u:0x5147u; n=8; break;
  }
  case 14: c.y=0; ++c.pc; n=2; break;
  case 15: case 20:
   if(!rd(b,0x203au,&lo) || !rd(b,0x203bu,&hi) ||
      !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
   nz(&c,c.a); c.pc+=2; n=7; break;
  case 17: case 22:
   if(!wr(b,c.pc==pointer+17u?0x2036u:0x2037u,c.a)) return false;
   c.pc+=2; n=4; break;
  case 19: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
  case 24:
   if(!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
   unsigned raw=lo|((unsigned)hi<<8);
   if(raw!=0xd12bu) return false;
   c.pc=(uint16_t)(raw+1u); n=7; break;
  default: return false;
  }
  *cpu=c; *cycles=n; return true;
 }
 return false;
}


/* The third US command calls the collision gateway at $5D64. Its
 * descriptor selects bank $6B:$712F, executed through the $D12F window.
 * The $45A5 inline helper owns the next instruction. */
bool theron_v1_native_game_command_third_collision_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) || b->mpr[0]!=0xffu ||
    b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[3]<0x68u ||
    b->mpr[3]>0x87u || b->mpr[7]!=0 ||
    !bytes(b,0x5d64u,(const uint8_t[]){0x20,0xe3,0x45,0x2f,0x71,0x60},6))
  return false;
 TheronV1ColdCpu c=*cpu;
 if(c.pc==0xd12fu) {
  uint8_t v;
  if(b->mpr[6]!=0x6bu || c.sp!=0xd6u ||
     !word(b,0x21d7u,0x4627u) || !rd(b,0x21d9u,&v) || v!=0x6fu ||
     !word(b,0x21dau,0x5d68u) || !word(b,0x21dcu,0x5d66u) || !word(b,0x21deu,0xd178u) ||
     !word(b,0x21e0u,0x457du) ||
     !word(b,0x21e2u,0x4627u) || !rd(b,0x21e4u,&v) || v!=0x6eu ||
     !word(b,0x21e5u,0xc478u) || !word(b,0x21ebu,0x4627u) ||
     !rd(b,0x21edu,&v) || v!=0x6au || !word(b,0x21eeu,0x5d91u) ||
     !word(b,0x21f0u,0xcdcfu) || !word(b,0x21f3u,0x457du) ||
     !word(b,0x21f5u,0xccbcu) || !word(b,0x21f7u,0x457du) ||
     !word(b,0x21f9u,0x4627u) || !rd(b,0x21fbu,&v) || v!=0x69u ||
     !word(b,0x21fcu,0x4207u) || !word(b,0x21feu,0x403fu) ||
     !bytes(b,0xd12fu,(const uint8_t[]){0x20,0xa5,0x45,0x86,0x8c,0x84,0x8d,0x85},8))
   return false;
  if(!push(b,&c,0xd1) || !push(b,&c,0x31)) return false;
  c.pc=0x45a5u;
 } else return false;
 *cpu=c; *cycles=7; return true;
}

/* US bank $68 inline helper reached by the collision target's JSR $45A5.
 * It saves the JSR return, installs $45CC beneath it and copies ten bytes
 * to a self-patched RAM destination. The first RTS resumes $D132. */
static bool collision_inline_code(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={
  0x85,0xd8,0x68,0x85,0xd4,0x68,0x85,0xd5,0xa9,0x45,0x48,0xa9,0xcc,0x48,
  0xa5,0xd5,0x48,0xa5,0xd4,0x48,0xa5,0xd7,0x8d,0xc6,0x45,0x18,0x69,0x0a,
  0x85,0xd7,0x73,0x35,0x29,0x00,0x24,0x0a,0x00,0xa5,0xd8,0x60};
 if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
     b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
     b->mpr[6]!=0x6b || b->mpr[7]!=0) return false;
 uint8_t v;
 for(unsigned i=0;i<sizeof code;i++)
  if(i!=33u && (!rd(b,(uint16_t)(0x45a5u+i),&v) || v!=code[i])) return false;
 return word(b,0x21d7u,0x4627u) && rd(b,0x21d9u,&v) && v==0x6fu &&
  word(b,0x21dau,0x5d68u) && word(b,0x21dcu,0x5d66u) &&
  word(b,0x21deu,0xd178u) && word(b,0x21e0u,0x457du) &&
  word(b,0x21e2u,0x4627u) && rd(b,0x21e4u,&v) && v==0x6eu &&
  word(b,0x21e5u,0xc478u) && word(b,0x21ebu,0x4627u) &&
  rd(b,0x21edu,&v) && v==0x6au && word(b,0x21eeu,0x5d91u) &&
  word(b,0x21f0u,0xcdcfu) && word(b,0x21f3u,0x457du) &&
  word(b,0x21f5u,0xccbcu) && word(b,0x21f7u,0x457du) &&
  word(b,0x21f9u,0x4627u) && rd(b,0x21fbu,&v) && v==0x69u &&
  word(b,0x21fcu,0x4207u) && word(b,0x21feu,0x403fu);
}

bool theron_v1_native_game_command_collision_inline_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !collision_inline_code(b)) return false;
 TheronV1ColdCpu c=*cpu;
 unsigned n=0; uint8_t lo,hi;
 switch(c.pc) {
 case 0x45a5: if(c.sp!=0xd4 || !word(b,0x21d5,0xd131) || !wr(b,0x20d8,c.a)) return false;
  c.pc=0x45a7; n=4; break;
 case 0x45a7: case 0x45aa:
  if(!pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 0x45a8: case 0x45ab:
  if(!wr(b,c.pc==0x45a8?0x20d4:0x20d5,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0x45ad: case 0x45b0:
  c.a=c.pc==0x45ad?0x45:0xcc; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0x45af: case 0x45b2: case 0x45b5: case 0x45b8:
  if(!push(b,&c,c.a)) return false;
  ++c.pc; n=3; break;
 case 0x45b3: case 0x45b6: case 0x45b9:
  if(!rd(b,c.pc==0x45b3?0x20d5:c.pc==0x45b6?0x20d4:0x20d7,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x45bb: if(!wr(b,0x45c6,c.a)) return false; c.pc+=3; n=5; break;
 case 0x45be: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0x45bf: adc(&c,0x0a); c.pc+=2; n=2; break;
 case 0x45c1: if(!wr(b,0x20d7,c.a)) return false; c.pc+=2; n=4; break;
 case 0x45ca: if(!rd(b,0x20d8,&c.a)) return false; nz(&c,c.a); c.pc+=2; n=4; break;
 case 0x45cc:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0x31 || hi!=0xd1) return false;
  c.pc=0xd132; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_native_game_command_collision_transfer_begin(
    TheronV1NativeLoadedTia *t,TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,unsigned ratio)
{
 uint8_t dst,lo,hi;
 if(!t || t->active || !cpu || cpu->pc!=0x45c3u || cpu->sp!=0xd2u ||
    (cpu->p&0x28u) || (ratio!=3 && ratio!=12) || !collision_inline_code(b) ||
    !word(b,0x21d3,0xd131) || !word(b,0x21d5,0x45cc) ||
    !rd(b,0x45c6,&dst) || !rd(b,0x20d7,&lo) ||
    lo!=(uint8_t)(dst+10u) || !rd(b,0x2935,&hi)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2935,.dst=(uint16_t)(0x2400u|dst),
     .mode=3,.len=10,.ratio=ratio,.left=17u*ratio,.cpu=*cpu,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}

/* The US $6B:$712F collision body resumes at $D132 after the inline
 * helper. External JSR/BSR destinations retain their actual stack frames
 * and remain separate owners. */
bool theron_v1_native_game_command_collision_body_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={
  0x86,0x8c,0x84,0x8d,0x85,0x8b,0x0a,0x65,0x8b,0x0a,0x65,0x8b,0xaa,0xa5,0x8a,0xf0,
  0x07,0xa5,0x29,0xc5,0x3e,0xf0,0x01,0x60,0xa5,0x8a,0xc9,0x02,0x90,0x24,0xa6,0x29,
  0x3a,0x20,0xa2,0x47,0xa9,0x0c,0x8d,0x39,0x29,0xbd,0x42,0xd0,0x8d,0x3a,0x29,0xa5,
  0x8b,0x8d,0x3d,0x29,0xa5,0x8c,0x8d,0x3b,0x29,0xa5,0x8d,0x8d,0x3c,0x29,0x20,0x58,
  0x5d,0x60,0xa5,0x8c,0x38,0xe5,0x40,0xb0,0x03,0x49,0xff,0x1a,0x85,0xc4,0xa5,0x8d,
  0x38,0xe5,0x41,0xb0,0x03,0x49,0xff,0x1a,0x18,0x65,0xc4,0xdd,0x43,0xd0,0x90,0x01,
  0x60,0xa5,0x8b,0x44,0x02,0x60,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=0xd4u ||
    !collision_inline_code(b) || !word(b,0x21d5u,0x45ccu) ||
    !bytes(b,0xd132u,code,sizeof code)) return false;
 TheronV1ColdCpu c=*cpu;
 unsigned n=0; uint8_t v,lo,hi;
#define R(a,v) do { if(!rd(b,(a),&(v))) return false; } while(0)
#define W(a,v) do { if(!wr(b,(a),(v))) return false; } while(0)
 switch(c.pc) {
 case 0xd132: W(0x208c,c.x); c.pc+=2; n=4; break;
 case 0xd134: W(0x208d,c.y); c.pc+=2; n=4; break;
 case 0xd136: W(0x208b,c.a); c.pc+=2; n=4; break;
 case 0xd138: case 0xd13b:
  c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xd139: case 0xd13c: R(0x208b,v); adc(&c,v); c.pc+=2; n=4; break;
 case 0xd13e: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 0xd13f: case 0xd14a: R(0x208a,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd141: case 0xd147: case 0xd14e:
  if(c.pc==0xd14e) {
   if(!(c.p&1u)) { c.pc=0xd174; n=4; } else { c.pc+=2; n=2; }
  } else {
   bool take=(c.p&2u)!=0;
   c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xd141?7u:1u):0u));
   n=take?4:2;
  }
  break;
 case 0xd143: R(0x2029,c.a); nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd145: R(0x203e,v); cmp(&c,c.a,v); c.pc+=2; n=4; break;
 case 0xd14c: cmp(&c,c.a,2); c.pc+=2; n=2; break;
 case 0xd150: R(0x2029,c.x); nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xd152: --c.a; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xd153: case 0xd170: {
  uint16_t ret=(uint16_t)(c.pc+2u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xd153?0x47a2u:0x5d58u; n=7; break;
 }
 case 0xd156: c.a=0x0c; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd158: case 0xd15e: case 0xd163: case 0xd168: case 0xd16d: {
  uint16_t dst=c.pc==0xd158?0x2939u:c.pc==0xd15e?0x293au:
   c.pc==0xd163?0x293du:c.pc==0xd168?0x293bu:0x293cu;
  W(dst,c.a); c.pc+=3; n=5; break;
 }
 case 0xd15b: R((uint16_t)(0xd042u+c.x),c.a); nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xd161: case 0xd166: case 0xd16b:
  R(c.pc==0xd161?0x208bu:c.pc==0xd166?0x208cu:0x208du,c.a);
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd174: case 0xd180: case 0xd193:
  R(c.pc==0xd174?0x208cu:c.pc==0xd180?0x208du:0x208bu,c.a);
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xd176: case 0xd182: case 0xd18a: c.p|=1u; ++c.pc; n=2; break;
 case 0xd177: case 0xd183:
  R(c.pc==0xd177?0x2040u:0x2041u,v);
  adc(&c,(uint8_t)~v); c.pc+=2; n=4; break;
 case 0xd179: case 0xd185: case 0xd190: {
  bool take=c.pc==0xd190?!(c.p&1u):!!(c.p&1u);
  c.pc=(uint16_t)(c.pc+2u+(take?(c.pc==0xd190?1u:3u):0u));
  n=take?4:2; break;
 }
 case 0xd17b: case 0xd187:
  c.a^=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xd17d: case 0xd189: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xd17e: W(0x20c4,c.a); c.pc+=2; n=4; break;
 case 0xd18b: R(0x20c4,v); adc(&c,v); c.pc+=2; n=4; break;
 case 0xd18d: R((uint16_t)(0xd043u+c.x),v); cmp(&c,c.a,v); c.pc+=3; n=5; break;
 case 0xd195: {
  if(!push(b,&c,0xd1) || !push(b,&c,0x96)) return false;
  c.pc=0xd199; n=8; break;
 }
 case 0xd149: case 0xd173: case 0xd192: case 0xd197: case 0xd198:
  if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || lo!=0xcc || hi!=0x45) return false;
  c.pc=0x45cd; n=7; break;
 default: return false;
 }
#undef R
#undef W
 *cpu=c; *cycles=n; return true;
}

/* $6D:$CC1B: retain the far wrapper and main-loop JSR frames.
 * A nonzero $2929 calls $C9BD, which remains a separate owner. */
bool theron_v1_native_main_body_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0x18,0xad,0x29,0x29,0xf0,0x18,0x82,0x20,0xbd,0xc9,0xa0,0x00,0xad,0x2b,0x29,0x38,0xf1,0xbc,0xad,0x2c,0x29,0xc8,0xf1,0xbc,0xad,0x2d,0x29,0xc8,0xf1,0xbc,0x60};
    uint16_t caller=jp?0x47d3u:0x47d9u, wrapper=jp?0x4621u:0x4627u;
    if (!b || !b->bound || !cpu || !far || !cycles || far->phase!=2 ||
        far->caller!=caller || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
        b->mpr[6]!=0x6du || (cpu->p&0x28u) ||
        cpu->sp!=(uint8_t)(far->entry_sp-3u) ||
        !word(b,pose_stack(cpu->sp,1),wrapper) ||
        !bytes(b,0xcc1bu,code,sizeof code)) return false;
    uint8_t bank,lo,hi,v;
    if (!rd(b,pose_stack(cpu->sp,3),&bank) || bank!=0x69u ||
        !word(b,pose_stack(cpu->sp,4),(uint16_t)(caller+4u)) ||
        !word(b,pose_stack(cpu->sp,6),0x4066u)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    switch (c.pc) {
    case 0xcc1b: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xcc1c: if (!rd(b,0x2929,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xcc1f: if (c.p&2u) { c.pc=0xcc39; n=4; }
        else { c.pc+=2; n=2; } break;
    case 0xcc21: c.x=0; ++c.pc; n=2; break;
    case 0xcc22:
        if (!push(b,&c,0xcc) || !push(b,&c,0x24)) return false;
        c.pc=0xc9bd; n=7; break;
    case 0xcc25: c.y=0; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xcc27: if (!rd(b,0x292b,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xcc2a: c.p|=1u; ++c.pc; n=2; break;
    case 0xcc2b: case 0xcc31: case 0xcc37:
        if (!rd(b,0x20bc,&lo) || !rd(b,0x20bd,&hi) ||
            !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&v)) return false;
        adc(&c,(uint8_t)~v); c.pc+=2; n=7; break;
    case 0xcc2d: if (!rd(b,0x292c,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xcc30: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xcc33: if (!rd(b,0x292d,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xcc36: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xcc39:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}

/* $6D:$C9BD computes a three-byte table pointer. The two mapper calls
 * execute on the live stack and change MPR3 at their TAM instructions. */
bool theron_v1_native_main_calc_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,TheronV1NativePoseFar *far,unsigned *cycles)
{
    static const uint8_t code[]={0xa9,0x0e,0x20,0xed,0x44,0xbc,0x00,0x60,0x64,0x8a,0x98,0x0a,0x26,0x8a,0x48,0x18,0x69,0xff,0x85,0xbc,0xa9,0x60,0x65,0x8a,0x85,0xbd,0x68,0x0a,0x26,0x8a,0x0a,0x26,0x8a,0x18,0x65,0xbc,0x85,0xbc,0xa5,0xbd,0x65,0x8a,0x85,0xbd,0xa9,0x0e,0x20,0xed,0x44,0x60};
    static const uint8_t length[50]={[0]=2,[2]=3,[5]=3,[8]=2,[10]=1,
        [11]=1,[12]=2,[14]=1,[15]=1,[16]=2,[18]=2,[20]=2,[22]=2,
        [24]=2,[26]=1,[27]=1,[28]=2,[30]=1,[31]=2,[33]=1,[34]=2,
        [36]=2,[38]=2,[40]=2,[42]=2,[44]=2,[46]=3,[49]=1};
    static const uint8_t mapcode[]={0x08,0x48,0x18,0x65,0x00,0x53,0x08,0x68,0x28,0x60};
    if (!b || !b->bound || !cpu || !far || !cycles || far->phase!=2 ||
        far->caller!=(jp?0x47d3u:0x47d9u) || b->mpr[1]!=0xf8u ||
        b->mpr[2]!=0x68u || b->mpr[6]!=0x6du || (cpu->p&0x28u)) return false;
    uint16_t map=jp?0x44e7u:0x44edu;
    unsigned off=(uint16_t)(cpu->pc-0xc9bdu), mo=(uint16_t)(cpu->pc-map);
    bool mapper=mo<sizeof mapcode;
    unsigned depth=0;
    if (mapper) {
        if (!bytes(b,map,mapcode,sizeof mapcode)) return false;
        switch (mo) {
        case 0: depth=2; break;
        case 1: depth=3; break;
        case 2: case 3: case 5: case 7: depth=4; break;
        case 8: depth=3; break;
        case 9: depth=2; break;
        default: return false;
        }
    } else {
        if (off>=sizeof code || !length[off]) return false;
        uint8_t expected[3];
        memcpy(expected,code+off,length[off]);
        if (jp && (off==2u || off==46u)) expected[1]=0xe7u;
        if (!bytes(b,cpu->pc,expected,length[off])) return false;
        depth=(off>=15u && off<=26u)?1u:0u;
    }
    uint8_t v,lo,hi;
    if (cpu->sp!=(uint8_t)(far->entry_sp-5u-depth) ||
        !word(b,pose_stack(cpu->sp,1u+depth),0xcc24u) ||
        !word(b,pose_stack(cpu->sp,3u+depth),jp?0x4621u:0x4627u) ||
        !rd(b,pose_stack(cpu->sp,5u+depth),&v) || v!=0x69u ||
        !word(b,pose_stack(cpu->sp,6u+depth),(uint16_t)(far->caller+4u)) ||
        !word(b,pose_stack(cpu->sp,8u+depth),0x4066u)) return false;
    if (mapper) {
        uint16_t ret;
        if (!rd(b,pose_stack(cpu->sp,depth-1u),&lo) ||
            !rd(b,pose_stack(cpu->sp,depth),&hi)) return false;
        ret=(uint16_t)(lo|((unsigned)hi<<8));
        if (ret!=0xc9c1u && ret!=0xc9edu) return false;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (mapper) {
        switch (mo) {
        case 0: if (!push(b,&c,(uint8_t)(c.p|0x10u))) return false;
            ++c.pc; n=3; break;
        case 1: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
        case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
        case 3: if (!rd(b,0x2000,&v)) return false;
            adc(&c,v); c.pc+=2; n=4; break;
        case 5: if (!theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) return false;
            c.pc+=2; n=5; break;
        case 7: if (!pop(b,&c,&c.a)) return false;
            nz(&c,c.a); ++c.pc; n=4; break;
        case 8: if (!pop(b,&c,&c.p)) return false;
            ++c.pc; n=4; break;
        case 9: if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
            c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
        default: return false;
        }
    } else switch (off) {
    case 0: case 44: c.a=0x0e; nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: case 46: {
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=map; n=7; break;
    }
    case 5: if (!rd(b,(uint16_t)(0x6000u+c.x),&c.y)) return false;
        nz(&c,c.y); c.pc+=3; n=5; break;
    case 8: if (!wr(b,0x208a,0)) return false; c.pc+=2; n=4; break;
    case 10: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 11: case 27: case 30:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
        nz(&c,c.a); ++c.pc; n=2; break;
    case 12: case 28: case 31: {
        if (!rd(b,0x208a,&v)) return false;
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(v>>7)); v=(uint8_t)((v<<1)|carry);
        if (!wr(b,0x208a,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    }
    case 14: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 15: case 33: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 16: adc(&c,0xff); c.pc+=2; n=2; break;
    case 18: if (!wr(b,0x20bc,c.a)) return false; c.pc+=2; n=4; break;
    case 20: c.a=0x60; nz(&c,c.a); c.pc+=2; n=2; break;
    case 22: case 40:
        if (!rd(b,0x208a,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 24: case 42:
        if (!wr(b,0x20bd,c.a)) return false;
        c.pc+=2; n=4; break;
    case 26: if (!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 34: if (!rd(b,0x20bc,&v)) return false;
        adc(&c,v); c.pc+=2; n=4; break;
    case 36: if (!wr(b,0x20bc,c.a)) return false; c.pc+=2; n=4; break;
    case 38: if (!rd(b,0x20bd,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 49: if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n; return true;
}
