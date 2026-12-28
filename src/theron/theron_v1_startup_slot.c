#include "theron_v1_startup_slot.h"
#include "theron_v1_native_game_command.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool byte(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ uint8_t x; return rd(b,a,&x) && x==v; }
static bool stackword(TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off,uint16_t v)
{
 return byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),(uint8_t)v) &&
  byte(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),(uint8_t)(v>>8));
}
static bool scene_call(TheronV1SceneColdMappedBus *b,uint16_t site)
{
 uint8_t bank=b->mpr[6];
 if(!theron_v1_scene_cold_bus_set_mpr(b,6,0x6a)) return false;
 bool ok=byte(b,site,0x20) && byte(b,site+1u,0xe3) &&
  byte(b,site+2u,0x45) && byte(b,site+3u,0x85) && byte(b,site+4u,0x6c);
 return theron_v1_scene_cold_bus_set_mpr(b,6,bank) && ok;
}
bool theron_v1_startup_slot_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
 static const uint8_t scan[]={0x21,0x46,0x6a,0x4a,0xdc,0x77,0x45,0x1d,0xd9,0x21,0x46,
  0x6e,0xd9,0xc2,0x4d,0xc1,0x77,0x45,0x21,0x46,0x69,0x89,0x5d,0x09,0x42,0x3f,0x40};
 uint8_t v;
 bool scan_frame=jp && b && b->bound && b->mpr[6]==0x6b && byte(b,0x4036,0x4a);
 bool third=byte(b,0x21e8u,0x86u) && byte(b,0x21e9u,0xdcu);
 for(unsigned i=0;scan_frame && i<sizeof scan;i++)
  if(!third || (i!=3u && i!=4u)) scan_frame=byte(b,(uint16_t)(0x21e5u+i),scan[i]);
 if(scan_frame) return true;
 /* US scan calls retain the source-owned pose and initializer frames. */
 if(!jp && b && b->bound && b->mpr[6]==0x6bu && byte(b,0x4036,0x50)) {
  static const uint8_t us[]={0x27,0x46,0x6a,0x5b,0xdc,0x7d,0x45,0x30,0xd9,0x27,0x46,
   0x6e,0xd9,0xc2,0x4d,0xc1,0x7d,0x45,0x27,0x46,0x69,0x8b,0x5d,0x0c,0x42,0x3f,0x40};
  bool ok=true, second=byte(b,0x21e8,0x97) && byte(b,0x21e9,0xdc);
  for(unsigned i=0;ok && i<sizeof us;i++)
   if(i!=3u && i!=4u) ok=byte(b,(uint16_t)(0x21e5u+i),us[i]);
  if(ok && ((second && byte(b,0x21e9,0xdc)) ||
     ((byte(b,0x21e8,0x5b) || byte(b,0x21e8,0x5d)) && byte(b,0x21e9,0xdc))) &&
     scene_call(b,second?0xdc95u:0xdc59u)) return true;
 }
 (void)v;
 return b && b->bound && b->mpr[6]==0x6b && byte(b,0x4036,jp?0x4a:0x50) &&
  stackword(b,0xf1,0,jp?0x4621:0x4627) && byte(b,0x21f4,0x6a) &&
  stackword(b,0xf1,3,jp?0xcc1c:0xcc2f) &&
  stackword(b,0xf1,5,jp?0x4577:0x457d) &&
  stackword(b,0xf1,7,jp?0x4621:0x4627) && byte(b,0x21fb,0x69) &&
  stackword(b,0xf1,10,jp?0x4204:0x4207) && stackword(b,0xf1,12,0x403f);
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
 unsigned n=c->a+v+(c->p&1u); uint8_t r=(uint8_t)n;
 c->p=(uint8_t)((c->p&~0x41u)|(n>255u)|
  ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u)); c->a=r; nz(c,r);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
 if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
 --c->sp; return true;
}
bool theron_v1_startup_slot_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 bool cc85_tail=cpu && !jp && cpu->sp==0xe7u &&
     cpu->pc>=0xcc89u && cpu->pc<=0xcca9u &&
     stackword(b,cpu->sp,0,0x457du) &&
     theron_v1_native_game_command_us_cc85_frame(b,cpu->sp,2u);
 if (!cpu || !cycles || (cpu->p&0x28u) || (!cc85_tail && !theron_v1_startup_slot_frame(b,jp)) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[7]!=0)
  return false;
 uint16_t base=jp?0xcc77u:0xcc85u,helper=jp?0x453au:0x4540u;
 const uint8_t code[]={0x20,(uint8_t)helper,(uint8_t)(helper>>8),0x04,0x86,0xbb,
  0x8a,0x18,0x69,0x30,0xa8,0xa9,0xff,0x99,jp?0x7a:0x7b,0x2e,
  0x84,0xba,0xee,0x26,0x29,0xad,jp?0x20:0x21,0x2e,0xd0,0x01,0x60,
  0xa9,jp?0x93:0xa1,0x85,0x8a,0xa9,0x78,0x85,0x8b,0x62,0x20,jp?0xf9:0xff,0x46};
 for (unsigned i=0;i<sizeof code;i++) if (!byte(b,(uint16_t)(base+i),code[i])) return false;
 TheronV1ColdCpu c=*cpu;
 uint8_t base_sp=((jp && stackword(b,0xe4,0,0x4621u) &&
  (stackword(b,0xe4,3,0xdc4au) || stackword(b,0xe4,3,0xdc86u))) ||
  (!jp && stackword(b,0xe4,0,0x4627u) &&
   (stackword(b,0xe4,3,0xdc5bu) || stackword(b,0xe4,3,0xdc5du) ||
    stackword(b,0xe4,3,0xdc97u)))) &&
  byte(b,0x21e7u,0x6au) ? 0xe4u : 0xf1u;
 uint8_t delta=(uint8_t)(base_sp-0xf1u);
 unsigned n;
 if (c.pc>=helper && c.pc<=helper+61u) {
  unsigned off=(uint16_t)(c.pc-helper);
  uint8_t sp=off<=4u?0xefu:off<=10u?0xf0u:off<=17u?0xf1u:
    off<=20u?0xf0u:off<=23u?0xefu:off<=26u?0xeeu:0xedu;
  sp=(uint8_t)(sp+delta);
  if (c.sp!=sp || (off<=4u && !stackword(b,c.sp,0,(uint16_t)(base+2u))) ||
      (off>=21u && !stackword(b,(uint8_t)(0xefu+delta),0,jp?0x4577:0x457d)) ||
      !theron_v1_native_game_command_helper_step(b,&c,jp,&n)) return false;
 } else if (c.pc==base) {
  uint16_t ret=(uint16_t)(base+2u);
  if (c.sp!=base_sp || !push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=helper; n=7;
 } else {
  if ((!cc85_tail && c.sp!=(uint8_t)(0xefu+delta)) || !stackword(b,c.sp,0,jp?0x4577:0x457d)) return false;
  unsigned off=(uint16_t)(c.pc-base); uint8_t v;
  switch(off) {
  case 4: if (!wr(b,0x20bb,c.x)) return false; c.pc+=2; n=4; break;
  case 6: c.a=c.x; nz(&c,c.a); ++c.pc; n=2; break;
  case 7: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 8: adc(&c,0x30); c.pc+=2; n=2; break;
  case 10: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
  case 11: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
  case 13:
   if (!wr(b,(uint16_t)((jp?0x2e7au:0x2e7bu)+c.y),c.a)) return false;
   c.pc+=3; n=5; break;
  case 16: if (!wr(b,0x20ba,c.y)) return false; c.pc+=2; n=4; break;
  case 18: if (!rd(b,0x2926,&v)) return false;
   ++v; if (!wr(b,0x2926,v)) return false; nz(&c,v); c.pc+=3; n=7; break;
  case 21: if (!rd(b,jp?0x2e20:0x2e21,&c.a)) return false;
   nz(&c,c.a); c.pc+=3; n=5; break;
  case 24: if (!(c.p&2u)) { c.pc+=3; n=4; } else { c.pc+=2; n=2; } break;
  case 26: {
   uint8_t lo,hi;
   if (!rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
       !rd(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi)) return false;
   c.sp+=2; c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
  }
  case 27: c.a=jp?0x93:0xa1; nz(&c,c.a); c.pc+=2; n=2; break;
  case 29: if (!wr(b,0x208a,c.a)) return false; c.pc+=2; n=4; break;
  case 31: c.a=0x78; nz(&c,c.a); c.pc+=2; n=2; break;
  case 33: if (!wr(b,0x208b,c.a)) return false; c.pc+=2; n=4; break;
  case 35: c.a=0; ++c.pc; n=2; break;
  case 36: {
   uint16_t ret=(uint16_t)(c.pc+2u);
   if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
   c.pc=jp?0x46f9:0x46ff; n=7; break;
  }
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
