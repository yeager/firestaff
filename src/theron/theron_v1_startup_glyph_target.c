#include "theron_v1_startup_glyph_target.h"
#include "theron_v1_scene_media_internal.h"
#include <string.h>
#define TAG UINT32_C(0x474c5431)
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
  static const uint8_t post[]={0xaa,0x18,0xbd,0x79,0xda,0x69,0x40,0x48,
                               0xbd,0x81,0xda,0xfa,0x69,0x65,0xa8,0x44,0x0b};
  static const uint8_t target[]={0x78,0x03,0x01,0x8e,0x02,0x00,0x8c,0x03,0x00,0x03,0x02};
  uint8_t buf[sizeof post];
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xda90u&8191u),buf,sizeof buf) ||
      memcmp(buf,post,sizeof post) ||
      !scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xdaacu&8191u),buf,sizeof target) ||
      memcmp(buf,target,sizeof target)) return false;
  static const uint8_t tail[]={0xf3,0x02,0x00,0x00,0x25,0xa0,0x00,0x58,0x73};
  if (!scene_media_copy_user(raw,n,md5,base+5u*8192u+(0xdab7u&8191u),buf,sizeof tail) ||
      memcmp(buf,tail,sizeof tail)) return false;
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
 if (b->mpr[5]!=0x71u &&
     !(s->jp && b->mpr[5]==0x70u &&
       ((c.pc>=map+7u && c.pc<=map+9u) || c.pc==base+12u)))
  return THERON_GLYPH_TARGET_INVALID;
 uint8_t anchor=(uint8_t)(c.sp+depth);
 if(!frame(b,s->jp,anchor) ||
    !bytes(b,base,s->target,s->jp?sizeof jp_code:sizeof us_code) ||
    (s->jp && !bytes(b,map,s->mapper,sizeof s->mapper)))
  return THERON_GLYPH_TARGET_INVALID;
 if(s->jp) {
  if(c.pc==base) {
   if(b->mpr[5]!=0x71) return THERON_GLYPH_TARGET_INVALID;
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
    c->a!=0 || c->x!=6 || b->mpr[5]!=0x71u ||
    b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    b->mpr[6]!=0x6d || b->mpr[7]!=0) return false;
 uint8_t anchor=(uint8_t)(c->sp+4u);
 if(!frame(b,false,anchor) || !word(b,c->sp,1,0xda6du) ||
    !eq(b,stack(c->sp,3),0) || !eq(b,stack(c->sp,4),6) ||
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
    b->mpr[2]!=0x68 || b->mpr[5]!=0x71 || b->mpr[6]!=0x6d ||
    b->mpr[7]!=0 || !bytes(b,0xda90,post,sizeof post) ||
    !bytes(b,0xdaac,target,sizeof target) || !eq(b,0xda79,0) || !eq(b,0xda81,0))
  return THERON_GLYPH_TARGET_INVALID;
 TheronV1ColdCpu c=*cpu;
 unsigned off=(uint16_t)(c.pc-0xda90u),n=0;
 bool pushed=off==8u || off==11u;
 if(off>15u || !frame(b,false,(uint8_t)(c.sp+(pushed?5u:4u))))
  return THERON_GLYPH_TARGET_INVALID;
 uint8_t base=(uint8_t)(c.sp+(pushed?5u:4u));
 if(!word(b,(uint8_t)(base-4u),1,0xda6d) || !eq(b,stack((uint8_t)(base-4u),3),0) ||
    !eq(b,stack((uint8_t)(base-4u),4),6)) return THERON_GLYPH_TARGET_INVALID;
 if(pushed && !eq(b,stack(c.sp,1),0x40)) return THERON_GLYPH_TARGET_INVALID;
 switch(off) {
 case 0:
  if(c.a!=0 || c.x!=6) return THERON_GLYPH_TARGET_INVALID;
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
 return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x68 && b->mpr[5]==0x71 && b->mpr[6]==0x6d &&
        b->mpr[7]==0 && frame(b,false,(uint8_t)(c->sp+6u)) &&
        word(b,c->sp,1,0xdaa0) && word(b,c->sp,3,0xda6d) &&
        eq(b,stack(c->sp,5),0) && eq(b,stack(c->sp,6),6);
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
    !b->storage.read_other || cpu->a!=0x65 || cpu->x!=0x40 || cpu->y!=0x65)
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
    c->a!=0x65 || c->x!=0x40 || c->y!=0x65 || !glyph_vdc_frame(b,c) ||
    !glyph_vdc_code(b) || !b->storage.read_other || !b->storage.write_other)
  return false;
 /* $F3 TAI alternates the VDC read ports and increments main RAM.
  * The shared transfer owner charges the VDC read steal and defers IRQs. */
 *t=(TheronV1NativeLoadedTia){.src=2,.dst=0x2500,.mode=1,.len=0xa0,
                            .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr);
 return true;
}
