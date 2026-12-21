#include "theron_v1_startup_low_us_collision_frame.h"
#include "theron_v1_startup_glyph_target.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x474c5431)
/* Source and destination of each consecutive $DABF..$DB4A TII. */
static const uint16_t tile_src[]={
 0x25a2,0x2590,0x25a4,0x2580,0x25a6,0x2570,0x25a8,0x2560,0x25aa,0x2550,
 0x25ac,0x2540,0x25ae,0x2530,0x25b0,0x2520,0x25b2,0x2510,0x25b4,0x2500};
static const uint16_t tile_dst[]={
 0x25a0,0x25a2,0x2590,0x25a4,0x2580,0x25a6,0x2570,0x25a8,0x2560,0x25aa,
 0x2550,0x25ac,0x2540,0x25ae,0x2530,0x25b0,0x2520,0x25b2,0x2510,0x25b4};
static void tile_op(uint8_t code[7],unsigned i)
{
 code[0]=0x73; code[1]=(uint8_t)tile_src[i]; code[2]=(uint8_t)(tile_src[i]>>8);
 code[3]=(uint8_t)tile_dst[i]; code[4]=(uint8_t)(tile_dst[i]>>8);
 code[5]=2; code[6]=0;
}
static const uint8_t tile_tail[]={
 0x78,0x03,0x00,0x8e,0x02,0x00,0x8c,0x03,0x00,0x03,0x02,
 0xe3,0x02,0x25,0x02,0x00,0xa0,0x00,0x58,0x60};

static const uint8_t jp_code[]={0x43,0x20,0x48,0xa9,0x0b,0x85,0x07,0xa9,
                                0x08,0x20,0xfb,0x44,0x20,0x20,0xb9};
static const uint8_t us_code[]={0xa2,0x06,0xda,0x62,0x48,0x44,0x1b};
static const uint8_t map_code[]={0x08,0x48,0x18,0x65,0x00,0x53,0x20,0x68,0x28,0x60};
bool theron_v1_startup_glyph_target_read(const uint8_t *raw,size_t n,const char *md5,
                                         TheronV1GlyphTargetSource *out)
{
 bool jp=scene_media_jp(md5);
 bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
 if(!out || (!jp && !us) || !theron_v1_track02_raw_bytes_match_md5(raw,n,md5)) return false;
 size_t base=jp?0x81800u:0x82000u;
 TheronV1GlyphTargetSource s={.tag=TAG,.jp=jp};
 if(!scene_media_copy_user(raw,n,md5,base+5u*8192u+((jp?0xda2cu:0xda67u)&8191u),
                           s.target,jp?sizeof jp_code:sizeof us_code) ||
    !scene_media_copy_user(raw,n,md5,base+((jp?0x44fbu:0x4501u)&8191u),
                           s.mapper,sizeof s.mapper) ||
    memcmp(s.target,jp?jp_code:us_code,jp?sizeof jp_code:sizeof us_code) ||
    memcmp(s.mapper,map_code,sizeof map_code)) return false;
 if (!jp) {
  static const uint8_t row[]={0xda,0x62,0x48,0x44,0x1b,0x68,0x1a,0xc9,
                              0x08,0xd0,0xf7,0xfa,0xca,0xd0,0xf1,0x60};
  static const uint8_t columns[]={0x00,0x50,0xa0,0xf0,0x40,0x90,0xe0,0x30,
                                   0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x02};
  uint8_t row_buf[sizeof row], col_buf[sizeof columns];
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xda69u&8191u),
                             row_buf,sizeof row_buf) || memcmp(row_buf,row,sizeof row) ||
      !scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xda79u&8191u),
                             col_buf,sizeof col_buf) || memcmp(col_buf,columns,sizeof columns))
   return false;
  static const uint8_t loop[]={0x48,0x44,0x1b,0x68,0x1a,0xc9,0x08,0xd0,0xf7};
  uint8_t loop_buf[sizeof loop];
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xda6bu&8191u),
                             loop_buf,sizeof loop_buf) ||
      memcmp(loop_buf,loop,sizeof loop)) return false;
  static const uint8_t adjust[]={0x8a,0x38,0xe9,0x80,0xaa,0x98,0xe9,0x02,0xa8};
  uint8_t adjust_buf[sizeof adjust];
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xdaa3u&8191u),
                             adjust_buf,sizeof adjust) ||
      memcmp(adjust_buf,adjust,sizeof adjust)) return false;
  static const uint8_t post[]={0xaa,0x18,0xbd,0x79,0xda,0x69,0x40,0x48,
                               0xbd,0x81,0xda,0xfa,0x69,0x65,0xa8,0x44,0x0b};
  static const uint8_t target[]={0x78,0x03,0x01,0x8e,0x02,0x00,0x8c,0x03,0x00,0x03,0x02};
  uint8_t buf[sizeof post];
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xda90u&8191u),buf,sizeof buf) ||
      memcmp(buf,post,sizeof post) ||
      !scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xdaacu&8191u),buf,sizeof target) ||
      memcmp(buf,target,sizeof target)) return false;
  for (unsigned i=0;i<sizeof tile_src/sizeof *tile_src;i++) {
   uint8_t want[7],got[7]; tile_op(want,i);
   if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+((0xdabfu+7u*i)&8191u),
                              got,sizeof got) || memcmp(want,got,sizeof got)) return false;
  }
  static const uint8_t tail[]={0xf3,0x02,0x00,0x00,0x25,0xa0,0x00,0x58,0x73};
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xdab7u&8191u),buf,sizeof tail) ||
      memcmp(buf,tail,sizeof tail)) return false;
  uint8_t tail_code[sizeof tile_tail];
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xdb4bu&8191u),
                             tail_code,sizeof tail_code) ||
      memcmp(tail_code,tile_tail,sizeof tile_tail)) return false;
  uint8_t v;
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xda79u&8191u),&v,1) || v ||
      !scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xda81u&8191u),&v,1) || v)
   return false;
 }
 *out=s; return true;
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool eq(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t w; return rd(b,a,&w) && w==v; }
static uint16_t stack(uint8_t sp,unsigned off)
{ return (uint16_t)(0x2100u|(uint8_t)(sp+off)); }
static bool word(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t v)
{ return eq(b,stack(sp,off),(uint8_t)v) && eq(b,stack(sp,off+1u),(uint8_t)(v>>8)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if(!wr(b,stack(c->sp,0),v)) return false; --c->sp; return true; }
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,stack(c->sp,0),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool bytes(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *v,unsigned n)
{ for(unsigned i=0;i<n;i++) if(!eq(b,(uint16_t)(a+i),v[i])) return false; return true; }
/* The far trampoline has saved $6B. The caller's saved A/X/Y bytes are
 * intentionally opaque; the two enclosing JSR frames are source checked. */
static bool frame(TheronV1SceneColdMappedBus *b,bool jp,uint8_t sp)
{
 if(jp && sp==0xcdu) {
  static const uint8_t outer[]={0x77,0x45,0x5c,0xd1,0x77,0x45,0x21,0x46,
   0x6a,0x30,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,
   0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  if(b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
     !eq(b,0x4036,0x4a) || !word(b,sp,1,0x4621) || !eq(b,stack(sp,3),0x6c) ||
     !word(b,sp,4,0x5ded) || !word(b,sp,6,0xa417) || !word(b,sp,8,0xa12e) ||
     !word(b,sp,12,0xa4aa) || !word(b,sp,15,0x5e54) ||
     !bytes(b,0x5de9,(const uint8_t[]){0x20,0xdd,0x45,0x2c,0xba},5))
   return false;
  for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,(uint16_t)(0x21e4u+i),outer[i])) return false;
  return true;
 }
 if(!jp && sp==0xceu) {
  /* The first display wrapper's optional glyph retains the extra
   * $D1CD caller and the saved A/Y below $A11D. */
  static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
   0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  if(b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x71 ||
     b->mpr[6]!=0x6d || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
     !word(b,sp,1,0x4627) || !eq(b,stack(sp,3),0x6c) ||
     !word(b,sp,4,0x5def) || !word(b,sp,6,0xa293) ||
     !word(b,sp,8,0xa11d) || !word(b,sp,11,0xa331) ||
     !word(b,sp,14,0x5e7a) ||
     !bytes(b,0xa11b,(const uint8_t[]){0x20,0x91,0xa2},3) ||
     !bytes(b,0xa32e,(const uint8_t[]){0x5a,0x20,0x10,0xa1},4) ||
     !bytes(b,0x5deb,(const uint8_t[]){0x20,0xe3,0x45,0x67,0xba},5))
   return false;
  for(unsigned i=0;i<sizeof outer;i++)
   if(!eq(b,stack(0xe3u,i+1u),outer[i])) return false;
  return true;
 }
 if(!jp && (sp==0xccu || sp==0xcfu)) {
  /* The display's second glyph retains its $6C mapper and its
   * $D1CD outer caller. The optional $A110 adds one JSR frame. */
  static const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
   0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  if(b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
     b->mpr[3]<0x68 || b->mpr[3]>0x87 || b->mpr[5]!=0x71 ||
     b->mpr[6]!=0x6d || b->mpr[7]!=0 || !eq(b,0x4036,0x50) ||
     !word(b,sp,1,0x4627) || !eq(b,stack(sp,3),0x6c) ||
     !word(b,sp,4,0x5def) || !word(b,sp,6,0xa293) ||
     !word(b,sp,sp==0xccu?14u:11u,0x5e7a) ||
     !word(b,0xe1u,1,0xd1cd) ||
     !eq(b,0x5deb,0x20) || !eq(b,0x5dec,0xe3) || !eq(b,0x5ded,0x45))
   return false;
  if(sp==0xccu) {
   if(!word(b,sp,8,0xa11d) || !word(b,sp,11,0xa331) ||
      !eq(b,0xa11b,0x20) || !eq(b,0xa11c,0x91) || !eq(b,0xa11d,0xa2))
    return false;
  } else if(!word(b,sp,8,0xa32b) && !word(b,sp,8,0xa33f)) return false;
  for(unsigned i=0;i<sizeof outer;i++) {
   /* The selected display's enclosing local BSR may be at $D184
    * or $D19E rather than the earlier $D15C site. */
   if((i==4u || i==5u) && eq(b,0x21e7u,0xd1u) &&
      (eq(b,0x21e6u,0x84u) || eq(b,0x21e6u,0x9eu))) continue;
   if(!eq(b,(uint16_t)(0x21e2u+i),outer[i])) return false;
  }
  return true;
 }
 if(!jp && sp==0xdcu) {
  /* $A291 direct low-list call, with saved Y below the glyph return. */
  return lus_collision_cold_frame(b) && word(b,sp,1,0x4627u) &&
         eq(b,stack(sp,3),0x6a) && word(b,sp,4,0x5defu) &&
         word(b,sp,6,0xa293u);
 }
 if(sp==(jp?0xdeu:0xdfu)) {
  /* The selected-list nested glyph has its own far wrapper above the
   * original glyph caller. Saved A/X/Y are opaque stack data. */
  const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
   jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
   jp?0x04:0x07,0x42,0x3f,0x40};
  if(!word(b,sp,1,jp?0x4621u:0x4627u) || !eq(b,stack(sp,3),0x6a) ||
     !word(b,sp,4,jp?0x5dedu:0x5defu) ||
     !word(b,sp,6,jp?0xa417u:0xa293u) ||
     !word(b,sp,8,jp?0xa12eu:0xa11du) ||
     !word(b,sp,jp?12u:11u,jp?0xa4aau:0xa331u) ||
     !word(b,sp,jp?15u:14u,jp?0x5e1bu:0x5e55u) ||
     !eq(b,0x4036,jp?0x4a:0x50)) return false;
  for(unsigned i=0;i<sizeof outer;i++)
   if(!eq(b,stack(sp,(jp?21u:20u)+i),outer[i])) return false;
  return true;
 }
 if(sp==0xebu) {
  /* Direct $CE16/$CE29 mapper call retains the selected slot frame. */
  const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
   jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
   jp?0x04:0x07,0x42,0x3f,0x40};
  if(!word(b,sp,1,jp?0x4621u:0x4627u) || !eq(b,stack(sp,3),0x6a) ||
     !word(b,sp,4,jp?0x5dedu:0x5defu) ||
     !word(b,sp,6,jp?0xce18u:0xce2bu) ||
     !eq(b,0x4036,jp?0x4a:0x50)) return false;
  for(unsigned i=0;i<sizeof outer;i++) if(!eq(b,stack(sp,8u+i),outer[i])) return false;
  return true;
 }
 if(sp!=0xd2u && sp!=0xd3u && sp!=0xd5u) return false;
 if(!word(b,sp,1,jp?0x4621u:0x4627u) || !eq(b,stack(sp,3),0x6b) ||
    !word(b,sp,4,jp?0x5debu:0x5dedu) ||
    !word(b,sp,6,jp?0xa417u:0xa293u) ||
    !word(b,sp,8,jp?0xa12eu:0xa11du)) return false;
 uint8_t lo,hi;
 if(!rd(b,stack(sp,11),&lo) || !rd(b,stack(sp,12),&hi)) return false;
 uint16_t call=(uint16_t)((lo|((unsigned)hi<<8u))-2u);
 /* The mapper can replace MPR5 after the call has been validated. */
 if(b->mpr[5]!=0x71u) return hi>=0xa0u && hi<0xc0u;
 return eq(b,call,0x20) && eq(b,(uint16_t)(call+1u),jp?0x20:0x10) &&
        eq(b,(uint16_t)(call+2u),0xa1);
}
/* The selected direct caller retains the live $70 mapping. The glyph
 * instructions and tables are in $6D; qualify $70 with the complete
 * selected frame rather than admitting it for unrelated callers. */
static bool glyph_bank(TheronV1SceneColdMappedBus *b)
{
 return b->mpr[5]==0x71u ||
        (b->mpr[5]>=0x68u && b->mpr[5]<=0x87u &&
         (frame(b,true,0xdeu) || frame(b,false,0xdfu) || frame(b,false,0xdcu))) ||
        (b->mpr[5]==0x70u && frame(b,false,0xebu)) ||
        (b->mpr[5]==0x70u && (frame(b,true,0xebu) || frame(b,true,0xcdu)));
}
/* $DA6B iterates eight columns for each saved row ($06..$01).
 * The saved index and row are stack data, not return addresses. */
static bool glyph_row(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
                      uint8_t *row)
{
 return rd(b,stack(sp,off),row) && *row>=1u && *row<=6u;
}
static bool glyph_saved(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,
                        uint8_t *index)
{
 uint8_t row;
 return rd(b,stack(sp,off),index) && *index<8u && glyph_row(b,sp,off+1u,&row);
}
static bool glyph_coordinates(TheronV1SceneColdMappedBus *b,uint8_t index,
                              unsigned pass,uint8_t *x,uint8_t *y)
{
 static const uint8_t lows[]={0x00,0x50,0xa0,0xf0,0x40,0x90,0xe0,0x30};
 static const uint8_t highs[]={0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x02};
 uint8_t lo,hi;
 if(index>=8u || pass>2u || !bytes(b,0xda79,lows,sizeof lows) ||
    !bytes(b,0xda81,highs,sizeof highs) ||
    !rd(b,(uint16_t)(0xda79u+index),&lo) ||
    !rd(b,(uint16_t)(0xda81u+index),&hi)) return false;
 unsigned sum=(unsigned)lo+0x40u;
 *x=(uint8_t)sum;
 *y=(uint8_t)(hi+0x65u+(sum>>8));
 for(unsigned i=0;i<pass;i++) {
  unsigned carry=*x>=0x80u;
  *x=(uint8_t)(*x-0x80u);
  *y=(uint8_t)(*y-2u-(1u-carry));
 }
 return true;
}
TheronV1GlyphTargetResult theron_v1_startup_glyph_target_step(
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6d || b->mpr[7]!=0) return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu;
 uint16_t base=s->jp?0xda2cu:0xda67u, map=0x44fbu;
 unsigned depth=0,n=0; uint8_t v,lo,hi;
 if(s->jp) {
  /* JP mapper is in the common bank-$68 window. */
  if(c.pc==base) depth=0;
  else if(c.pc==base+2u) depth=0;
  else if(c.pc==base+3u || c.pc==base+5u || c.pc==base+7u ||
          c.pc==base+9u || c.pc==base+12u) depth=1;
  else if(c.pc>=map && c.pc<=map+9u) {
   unsigned d=c.pc-map;
   if(d==0 || d==9) depth=3;
   else if(d==1 || d==8) depth=4;
   else if(d==2 || d==3 || d==5 || d==7) depth=5;
   else return THERON_GLYPH_TARGET_INVALID;
  } else return THERON_GLYPH_TARGET_INVALID;
 } else {
  if(c.pc==base || c.pc==base+2u) depth=0;
  else if(c.pc==base+3u || c.pc==base+4u) depth=1;
  else if(c.pc==base+5u) depth=2;
  else return THERON_GLYPH_TARGET_INVALID;
 }
 uint8_t anchor=(uint8_t)(c.sp+depth);
 if (b->mpr[5]!=0x71u &&
     !((anchor==0xebu || anchor==(s->jp?0xdeu:0xdfu) || (!s->jp && anchor==0xdcu)) &&
       b->mpr[5]>=0x68u && b->mpr[5]<=0x87u) &&
     !(s->jp && b->mpr[5]==0x70u &&
       ((c.pc>=map+7u && c.pc<=map+9u) || c.pc==base+12u)))
  return THERON_GLYPH_TARGET_INVALID;
 if(!frame(b,s->jp,anchor) ||
    !bytes(b,base,s->target,s->jp?sizeof jp_code:sizeof us_code) ||
    (s->jp && !bytes(b,map,s->mapper,sizeof s->mapper)))
  return THERON_GLYPH_TARGET_INVALID;
 if(s->jp) {
  if(c.pc==base) {
   if(b->mpr[5]!=0x71 && anchor!=0xebu && anchor!=0xdeu && anchor!=0xdcu && anchor!=0xcdu) return THERON_GLYPH_TARGET_INVALID;
   c.a=b->mpr[5]; c.pc+=2; n=4;
  } else if(c.pc==base+2u) {
   if(!push(b,&c,c.a)) return THERON_GLYPH_TARGET_INVALID;
   ++c.pc; n=3;
  } else if(c.pc==base+3u || c.pc==base+7u) {
   c.a=c.pc==base+3u?0x0b:0x08; nz(&c,c.a); c.pc+=2; n=2;
  } else if(c.pc==base+5u) {
   if(!wr(b,0x2007,c.a)) return THERON_GLYPH_TARGET_INVALID;
   c.pc+=2; n=4;
  } else if(c.pc==base+9u || c.pc==base+12u) {
   uint16_t ret=(uint16_t)(c.pc+2u);
   if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
    return THERON_GLYPH_TARGET_INVALID;
   c.pc=c.pc==base+9u?map:0xb920u; n=7;
  } else {
   if(!word(b,anchor,254u, (uint16_t)(base+11u))) return THERON_GLYPH_TARGET_INVALID;
   switch((unsigned)(c.pc-map)) {
   case 0: if(!push(b,&c,(uint8_t)(c.p|0x10u))) return THERON_GLYPH_TARGET_INVALID;
           ++c.pc; n=3; break;
   case 1: if(!push(b,&c,c.a)) return THERON_GLYPH_TARGET_INVALID; ++c.pc; n=3; break;
   case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
   case 3: {
    if(!rd(b,0x2000,&v) || v!=0x68u) return THERON_GLYPH_TARGET_INVALID;
    unsigned sum=c.a+v+(c.p&1u); uint8_t a=c.a; c.a=(uint8_t)sum;
    c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
         ((~(a^v)&(a^c.a)&0x80u)?0x40u:0u)); nz(&c,c.a); c.pc+=2; n=4; break;
   }
   case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,5,c.a)) return THERON_GLYPH_TARGET_INVALID;
           c.pc+=2; n=5; break;
   case 7: if(!pop(b,&c,&c.a)) return THERON_GLYPH_TARGET_INVALID;
           nz(&c,c.a); ++c.pc; n=4; break;
   case 8: if(!pop(b,&c,&c.p)) return THERON_GLYPH_TARGET_INVALID;
           c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
   case 9:
    if(!pop(b,&c,&lo) || !pop(b,&c,&hi) || (lo|((unsigned)hi<<8))!=base+11u)
     return THERON_GLYPH_TARGET_INVALID;
    c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
   default: return THERON_GLYPH_TARGET_INVALID;
   }
  }
 } else {
  switch((unsigned)(c.pc-base)) {
  case 0: c.x=6; nz(&c,c.x); c.pc+=2; n=2; break;
  case 2: if(!push(b,&c,c.x)) return THERON_GLYPH_TARGET_INVALID;
          ++c.pc; n=3; break;
  case 3: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags */
  case 4: if(!push(b,&c,c.a)) return THERON_GLYPH_TARGET_INVALID; ++c.pc; n=3; break;
  case 5: {
   uint16_t ret=(uint16_t)(base+6u);
   if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
    return THERON_GLYPH_TARGET_INVALID;
   c.pc=(uint16_t)(base+7u+0x1bu); n=8; break;
  }
  default: return THERON_GLYPH_TARGET_INVALID;
  }
 }
 *cpu=c; *cycles=n;
 return (s->jp?c.pc==0xb920u:c.pc==0xda89u) ?
        THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP;
}

bool theron_v1_startup_glyph_tia_begin(TheronV1NativeLoadedTia *t,
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 static const uint8_t code[]={0xf3,0x1d,0x41,0xa2,0x25,0x28,0x00,0xaa};
 if(!t || t->active || !s || s->tag!=TAG || s->jp || !b || !b->bound || !c ||
    (ratio!=3u && ratio!=12u) || c->pc!=0xda89u || (c->p&0x28u) ||
    c->a>=8u || !glyph_bank(b) ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6d || b->mpr[7]!=0) return false;
 uint8_t anchor=(uint8_t)(c->sp+4u);
 uint8_t index;
 if(!frame(b,false,anchor) || !word(b,c->sp,1,0xda6du) ||
    !glyph_saved(b,c->sp,3,&index) || index!=c->a ||
    !bytes(b,0xda89u,code,sizeof code)) return false;
 for(unsigned i=0;i<0x28u;i++) {
  uint8_t v;
  if(!rd(b,(uint16_t)(0x411du+i),&v)) return false;
 }
 *t=(TheronV1NativeLoadedTia){.src=0x411d,.dst=0x25a2,.mode=4,.len=0x28,
                              .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}

TheronV1GlyphTargetResult theron_v1_startup_glyph_post_step(
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t post[]={0xaa,0x18,0xbd,0x79,0xda,0x69,0x40,0x48,
                              0xbd,0x81,0xda,0xfa,0x69,0x65,0xa8,0x44,0x0b};
 static const uint8_t target[]={0x78,0x03,0x01,0x8e,0x02,0x00,0x8c,0x03,0x00,0x03,0x02};
 if(!s || s->tag!=TAG || s->jp || !b || !b->bound || !cpu || !cycles ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || !glyph_bank(b) || b->mpr[6]!=0x6d ||
    b->mpr[7]!=0 || !bytes(b,0xda90,post,sizeof post) ||
    !bytes(b,0xdaac,target,sizeof target) || !eq(b,0xda79,0) || !eq(b,0xda81,0))
  return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu;
 unsigned off=(uint16_t)(c.pc-0xda90u),n=0;
 bool pushed=off==8u || off==11u;
 if(off>15u || !frame(b,false,(uint8_t)(c.sp+(pushed?5u:4u))))
  return THERON_GLYPH_TARGET_INVALID;
 uint8_t base=(uint8_t)(c.sp+(pushed?5u:4u));
 uint8_t index,x,y;
 if(!word(b,(uint8_t)(base-4u),1,0xda6d) ||
    !glyph_saved(b,(uint8_t)(base-4u),3,&index) ||
    !glyph_coordinates(b,index,0,&x,&y)) return THERON_GLYPH_TARGET_INVALID;
 if(pushed && !eq(b,stack(c.sp,1),x)) return THERON_GLYPH_TARGET_INVALID;
 switch(off) {
 case 0:
  if(c.a!=index) return THERON_GLYPH_TARGET_INVALID;
  c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
 case 1: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 2:
  if(!rd(b,(uint16_t)(0xda79u+c.x),&c.a)) return THERON_GLYPH_TARGET_INVALID;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 5: case 12: {
  uint8_t v=off==5?0x40:0x65,old=c.a;
  unsigned sum=old+v+(c.p&1u); c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
         ((~(old^v)&(old^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=2; n=2; break;
 }
 case 7: if(!push(b,&c,c.a)) return THERON_GLYPH_TARGET_INVALID;
         ++c.pc; n=3; break;
 case 8:
  if(!rd(b,(uint16_t)(0xda81u+c.x),&c.a)) return THERON_GLYPH_TARGET_INVALID;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 11:
  if(!pop(b,&c,&c.x)) return THERON_GLYPH_TARGET_INVALID;
  nz(&c,c.x); ++c.pc; n=4; break;
 case 14: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 15: {
  uint16_t ret=(uint16_t)(c.pc+1u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
   return THERON_GLYPH_TARGET_INVALID;
  c.pc=0xdaac; n=8; break;
 }
 default: return THERON_GLYPH_TARGET_INVALID;
 }
 *cpu=c; *cycles=n;
 return off==15u?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP;
}

static bool glyph_vdc_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 uint8_t index;
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && glyph_bank(b) && b->mpr[6]==0x6d &&
        b->mpr[7]==0 &&
        ((frame(b,false,(uint8_t)(c->sp+6u)) &&
          (word(b,c->sp,1,0xdaa0) || (word(b,c->sp,1,0xdaa2) &&
           bytes(b,0xdaa1,(const uint8_t[]){0x44,0x00,0x8a},3))) &&
          word(b,c->sp,3,0xda6d) && glyph_saved(b,c->sp,5,&index)) ||
         (frame(b,false,(uint8_t)(c->sp+4u)) && word(b,c->sp,1,0xda6d) &&
          glyph_saved(b,c->sp,3,&index)));
}
/* Each of the three calls uses the table-selected column and its two
 * successive coordinate adjustments. The third body falls through. */
static bool glyph_vdc_regs(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 uint8_t index,x,y;
 unsigned pass=word(b,c->sp,1,0xdaa0)?0u:word(b,c->sp,1,0xdaa2)?1u:2u;
 unsigned off=pass==2u?3u:5u;
 return glyph_saved(b,c->sp,off,&index) &&
        glyph_coordinates(b,index,pass,&x,&y) && c->a==y && c->x==x && c->y==y;
}
static bool glyph_vdc_code(TheronV1SceneColdMappedBus *b)
{
 static const uint8_t code[]={0x78,0x03,0x01,0x8e,0x02,0x00,0x8c,0x03,0x00,
                              0x03,0x02,0xf3,0x02,0x00,0x00,0x25,0xa0,0x00,0x58,0x73};
 return bytes(b,0xdaacu,code,sizeof code);
}
TheronV1GlyphTargetResult theron_v1_startup_glyph_vdc_step(
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!s || s->tag!=TAG || s->jp || !cpu || !cycles || (cpu->p&0x28u) ||
    !glyph_vdc_frame(b,cpu) || !glyph_vdc_code(b) || !b->storage.write_other ||
    !b->storage.read_other || !glyph_vdc_regs(b,cpu))
  return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xdaac: c.p|=4u; ++c.pc; n=2; break;
 case 0xdaad: case 0xdab5:
  if(!b->storage.write_other(b->storage.other_context,0x1fe000u,
                            c.pc==0xdaad ? 1u : 2u)) return THERON_GLYPH_TARGET_INVALID;
  c.pc+=2; n=4; break;
 case 0xdaaf: case 0xdab2:
  if(!wr(b,c.pc==0xdaaf?2u:3u,c.pc==0xdaaf?c.x:c.y))
   return THERON_GLYPH_TARGET_INVALID;
  c.pc+=3; n=6; break; /* Absolute VDC stores steal one cycle. */
 case 0xdabe:
  if(!(c.p&4u)) return THERON_GLYPH_TARGET_INVALID;
  c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 default: return THERON_GLYPH_TARGET_INVALID;
 }
 *cpu=c; *cycles=n;
 return (c.pc==0xdab7u || c.pc==0xdabfu)?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP;
}
bool theron_v1_startup_glyph_vdc_tai_begin(TheronV1NativeLoadedTia *t,
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || !s || s->tag!=TAG || s->jp || !c ||
    (ratio!=3u && ratio!=12u) || c->pc!=0xdab7 || (c->p&0x28u) || !(c->p&4u) ||
    !glyph_vdc_frame(b,c) || !glyph_vdc_regs(b,c) ||
    !glyph_vdc_code(b) || !b->storage.read_other || !b->storage.write_other)
  return false;
 /* $F3 TAI alternates the VDC read ports and increments main RAM.
  * The shared transfer owner charges the VDC read steal and defers IRQs. */
 *t=(TheronV1NativeLoadedTia){.src=2,.dst=0x2500,.mode=1,.len=0xa0,
                            .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}

static bool glyph_tile_state(const TheronV1GlyphTargetSource *s,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,bool returned)
{
 if(!s || s->tag!=TAG || s->jp || !b || !b->bound || !c || (c->p&0x28u) ||
    (!returned && !glyph_vdc_regs(b,c))) return false;
 if(!returned) return glyph_vdc_frame(b,c);
 uint8_t index,x,y;
 if(!glyph_saved(b,c->sp,3,&index) || !glyph_coordinates(b,index,0,&x,&y) ||
    c->a!=y || c->x!=x || c->y!=y) return false;
 return b->mpr[0]==0xff && b->mpr[1]==0xf8 && b->mpr[2]==0x68 &&
        glyph_bank(b) && b->mpr[6]==0x6d && b->mpr[7]==0 &&
        frame(b,false,(uint8_t)(c->sp+4u)) && word(b,c->sp,1,0xda6d);
}
bool theron_v1_startup_glyph_tile_transfer_begin(TheronV1NativeLoadedTia *t,
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) ||
    !glyph_tile_state(s,b,c,false) || !glyph_vdc_code(b)) return false;
 uint16_t src,dst; unsigned len,mode;
 if(c->pc==0xdb56u) {
  if(!(c->p&4u) || !b->storage.write_other ||
     !bytes(b,0xdb4bu,tile_tail,sizeof tile_tail)) return false;
  src=0x2502; dst=2; len=0xa0; mode=0;
 } else {
  unsigned off=(uint16_t)(c->pc-0xdabfu);
  if(off%7u || off/7u>=sizeof tile_src/sizeof *tile_src) return false;
  unsigned i=off/7u; uint8_t code[7]; tile_op(code,i);
  if(!bytes(b,c->pc,code,sizeof code)) return false;
  src=tile_src[i]; dst=tile_dst[i]; len=2; mode=3;
 }
 *t=(TheronV1NativeLoadedTia){.src=src,.dst=dst,.mode=mode,.len=len,
                              .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}
TheronV1GlyphTargetResult theron_v1_startup_glyph_tile_step(
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 if(!cpu || !cycles || !glyph_tile_state(s,b,cpu,cpu->pc==0xdaa1u) ||
    !bytes(b,0xdb4bu,tile_tail,sizeof tile_tail) || !bytes(b,0xdaa1u,(const uint8_t[]){0x44,0x00,0x8a},3) ||
    !b->storage.write_other) return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xdb4b: c.p|=4u; ++c.pc; n=2; break;
 case 0xdb4c: case 0xdb54:
  if(!b->storage.write_other(b->storage.other_context,0x1fe000u,
                            c.pc==0xdb4c?0u:2u)) return THERON_GLYPH_TARGET_INVALID;
  c.pc+=2; n=4; break;
 case 0xdb4e: case 0xdb51:
  if(!wr(b,c.pc==0xdb4e?2u:3u,c.pc==0xdb4e?c.x:c.y))
   return THERON_GLYPH_TARGET_INVALID;
  c.pc+=3; n=6; break;
 case 0xdb5d: if(!(c.p&4u)) return THERON_GLYPH_TARGET_INVALID;
  c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
 case 0xdb5e: {
  uint8_t lo,hi;
  if(!(word(b,c.sp,1,0xdaa0u) || word(b,c.sp,1,0xdaa2u) || word(b,c.sp,1,0xda6du)) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi))
   return THERON_GLYPH_TARGET_INVALID;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 }
 case 0xdaa1: {
  uint16_t ret=(uint16_t)(c.pc+1u);
  if(!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret))
   return THERON_GLYPH_TARGET_INVALID;
  c.pc=0xdaa3; n=8; break;
 }
 default: return THERON_GLYPH_TARGET_INVALID;
 }
 *cpu=c; *cycles=n;
 return (c.pc==0xdb56u || c.pc==0xdaa3u || c.pc==0xda6eu)?
        THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP;
}

TheronV1GlyphTargetResult theron_v1_startup_glyph_adjust_step(
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x8a,0x38,0xe9,0x80,0xaa,0x98,0xe9,0x02,0xa8};
 if(!s || s->tag!=TAG || s->jp || !b || !b->bound || !cpu || !cycles ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || !glyph_bank(b) || b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
    !bytes(b,0xdaa3,code,sizeof code) || !bytes(b,0xdaac,(const uint8_t[]){0x78},1) ||
    !((frame(b,false,(uint8_t)(cpu->sp+6u)) && word(b,cpu->sp,1,0xdaa2) &&
       word(b,cpu->sp,3,0xda6d)) ||
      (frame(b,false,(uint8_t)(cpu->sp+4u)) && word(b,cpu->sp,1,0xda6d))))
  return THERON_GLYPH_TARGET_INVALID;
 uint8_t index;
 if(!glyph_saved(b,cpu->sp,word(b,cpu->sp,1,0xdaa2)?5u:3u,&index))
  return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu;
 unsigned off=(uint16_t)(c.pc-0xdaa3u);
 switch(off) {
 case 0: c.a=c.x; nz(&c,c.a); ++c.pc; break; /* TXA */
 case 1: c.p|=1u; ++c.pc; break; /* SEC */
 case 2: case 6: {
  uint8_t rhs=off==2?0x80u:0x02u, old=c.a;
  unsigned sum=(unsigned)old+(uint8_t)~rhs+(c.p&1u);
  c.a=(uint8_t)sum;
  c.p=(uint8_t)((c.p&~0x41u)|(sum>255u?1u:0u)|
       (((old^rhs)&(old^c.a)&0x80u)?0x40u:0u));
  nz(&c,c.a); c.pc+=2; break;
 }
 case 4: c.x=c.a; nz(&c,c.x); ++c.pc; break; /* TAX */
 case 5: c.a=c.y; nz(&c,c.a); ++c.pc; break; /* TYA */
 case 8: c.y=c.a; nz(&c,c.y); ++c.pc; break; /* TAY */
 default: return THERON_GLYPH_TARGET_INVALID;
 }
 *cpu=c; *cycles=2;
 return c.pc==0xdaacu?THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP;
}

TheronV1GlyphTargetResult theron_v1_startup_glyph_loop_step(
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0x68,0x1a,0xc9,0x08,0xd0,0xf7};
 if(!s || s->tag!=TAG || s->jp || !b || !b->bound || !cpu || !cycles ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || !glyph_bank(b) || b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
    !bytes(b,0xda6e,code,sizeof code)) return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu;
 bool before=c.pc==0xda6eu;
 uint8_t index,row;
 if(!frame(b,false,(uint8_t)(c.sp+(before?2u:1u))) ||
    !glyph_row(b,c.sp,before?2u:1u,&row) ||
    (before && !glyph_saved(b,c.sp,1,&index))) return THERON_GLYPH_TARGET_INVALID;
 unsigned n;
 switch(c.pc) {
 case 0xda6e:
  if(!pop(b,&c,&c.a)) return THERON_GLYPH_TARGET_INVALID;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 0xda6f: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
 case 0xda70: {
  uint8_t r=(uint8_t)(c.a-8u);
  c.p=(uint8_t)((c.p&~1u)|(c.a>=8u?1u:0u)); nz(&c,r); c.pc+=2; n=2; break;
 }
 case 0xda72:
  if(c.p&2u) { c.pc+=2; n=2; }
  else { c.pc=0xda6b; n=4; }
  break;
 default: return THERON_GLYPH_TARGET_INVALID;
 }
 *cpu=c; *cycles=n;
 return c.pc==0xda6bu || c.pc==0xda74u ?
        THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP;
}

/* Source-owned outer row loop and the next column's PHA/BSR.
 * RTS restores the genuine far-gateway frame. */
TheronV1GlyphTargetResult theron_v1_startup_glyph_row_step(
 const TheronV1GlyphTargetSource *s,TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t code[]={0xda,0x62,0x48,0x44,0x1b,0x68,0x1a,0xc9,0x08,
                              0xd0,0xf7,0xfa,0xca,0xd0,0xf1,0x60};
 if(!s || s->tag!=TAG || s->jp || !b || !b->bound || !cpu || !cycles ||
    (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
    b->mpr[2]!=0x68 || !glyph_bank(b) || b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
    !bytes(b,0xda69,code,sizeof code)) return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu;
 unsigned depth;
 switch(c.pc) {
 case 0xda69: case 0xda75: case 0xda76: case 0xda78: depth=0; break;
 case 0xda6a: case 0xda6b: case 0xda74: depth=1; break;
 case 0xda6c: depth=2; break;
 default: return THERON_GLYPH_TARGET_INVALID;
 }
 uint8_t anchor=(uint8_t)(c.sp+depth),row,index;
 if(!frame(b,false,anchor) ||
    (depth==1u && !glyph_row(b,c.sp,1,&row)) ||
    (depth==2u && !glyph_saved(b,c.sp,1,&index))) return THERON_GLYPH_TARGET_INVALID;
 unsigned n;
 switch(c.pc) {
 case 0xda69: /* PHX */
  if(!c.x || c.x>6u || !push(b,&c,c.x)) return THERON_GLYPH_TARGET_INVALID;
  ++c.pc; n=3; break;
 case 0xda6a: c.a=0; ++c.pc; n=2; break; /* CLA */
 case 0xda6b:
  if(c.a>=8u || !push(b,&c,c.a)) return THERON_GLYPH_TARGET_INVALID;
  ++c.pc; n=3; break;
 case 0xda6c: {
  if(c.a!=index || !push(b,&c,0xdau) || !push(b,&c,0x6du))
   return THERON_GLYPH_TARGET_INVALID;
  c.pc=0xda89; n=8; break;
 }
 case 0xda74:
  if(c.a!=8u || !pop(b,&c,&c.x)) return THERON_GLYPH_TARGET_INVALID;
  nz(&c,c.x); ++c.pc; n=4; break;
 case 0xda75:
  if(!c.x || c.x>6u) return THERON_GLYPH_TARGET_INVALID;
  --c.x; nz(&c,c.x); ++c.pc; n=2; break;
 case 0xda76:
  if(c.p&2u) { c.pc+=2; n=2; } else { c.pc=0xda69; n=4; } break;
 case 0xda78: {
  uint8_t lo,hi;
  if(c.x || !word(b,c.sp,1,0x4627u) ||
     !pop(b,&c,&lo) || !pop(b,&c,&hi)) return THERON_GLYPH_TARGET_INVALID;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 }
 default: return THERON_GLYPH_TARGET_INVALID;
 }
 *cpu=c; *cycles=n;
 return c.pc==0xda89u || c.pc==0xda6bu || c.pc==0xda74u ||
        c.pc==0xda69u || c.pc==0x4628u ?
        THERON_GLYPH_TARGET_HANDOFF:THERON_GLYPH_TARGET_STEP;
}
