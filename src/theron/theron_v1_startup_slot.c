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
/* The loaded-target caller has a distinct raw return from the scene caller.
 * Verify the entire paired frame and the original caller in its own bank. */
bool theron_v1_startup_loaded_slot_frame(TheronV1SceneColdMappedBus *b,
    bool jp,bool alternate)
{
 if(!b || !b->bound || b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u ||
    b->mpr[6]!=0x6bu || b->mpr[7]!=0 || (alternate && !jp) ||
    !byte(b,0x4036,jp?0x4a:0x50)) return false;
 uint16_t wrap=alternate?0x45e0u:jp?0x45ddu:0x45e3u;
 const uint8_t frame[]={
  alternate?0x24:jp?0x21:0x27,0x46,0x6a,
  jp?0x1c:0x2f,0xcc,jp?0x77:0x7d,0x45,
  alternate?0x24:jp?0x21:0x27,0x46,0x69,
  jp?0x04:0x07,0x42,0x3f,0x40};
 for(unsigned i=0;i<sizeof frame;i++)
  if(!byte(b,(uint16_t)(0x21f2u+i),frame[i])) return false;
 /* The third call must belong to the same wrapper as both preceding calls. */
 uint8_t saved=b->mpr[6];
 if(!theron_v1_scene_cold_bus_set_mpr(b,6,0x6a)) return false;
 const uint8_t call[]={0x20,(uint8_t)wrap,0x45,jp?0x77:0x85,0x6c};
 bool ok=true;
 for(unsigned i=0;ok && i<sizeof call;i++) ok=byte(b,(uint16_t)((jp?0xcc18u:0xcc2bu)+i),call[i]);
 if(ok) {
  const uint8_t first[]={0x20,(uint8_t)wrap,0x45,0x02,0xaf,0x80,0x0d,
      0x20,(uint8_t)wrap,0x45,jp?0xe0:0xee,0x6d};
  for(unsigned i=0;ok && i<sizeof first;i++)
   ok=byte(b,(uint16_t)((jp?0xcc09u:0xcc1cu)+i),first[i]);
 }
 return theron_v1_scene_cold_bus_set_mpr(b,6,saved) && ok;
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
static bool slot_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }

/* The seventh JP overlay shifts the same helper by three bytes. Its
 * writable operands are verified at the transfer boundary, which remains
 * outside this owner. The enclosing loaded slot frame is checked by caller. */
static bool shifted_slot_code(TheronV1SceneColdMappedBus *b)
{
 const uint16_t base=0x453du;
 const uint8_t code[]={0x85,0xd8,0x84,0xd9,0x68,0x18,0x69,0x01,
  0x85,0xd4,0x68,0x69,0x00,0x85,0xd5,0xa9,0x45,0x48,0xa9,
  0x7a,0x48,0xa5,0xd5,0x48,0xa5,0xd4,0x48,0xc2,
  0xb1,0xd4,0x8d,(uint8_t)(base+0x37u),(uint8_t)((base+0x37u)>>8),
  0x38,0x65,0xd6,0x85,0xd6,0xa8,0xe9,0x01,0x8d,
  (uint8_t)(base+0x35u),(uint8_t)((base+0x35u)>>8),0xad,
  (uint8_t)(base+0x37u),(uint8_t)((base+0x37u)>>8),0x99,0xff,0x22,0xc3,0xbb,0x20};
 const uint8_t tail[]={0xa4,0xd9,0xa5,0xd8,0x60};
 if(!byte(b,base+54u,0x23) || !byte(b,base+56u,0)) return false;
 for(unsigned i=0;i<sizeof code;i++)
  if(i!=0x35u && i!=0x37u && !byte(b,(uint16_t)(base+i),code[i])) return false;
 for(unsigned i=0;i<sizeof tail;i++)
  if(!byte(b,(uint16_t)(base+0x39u+i),tail[i])) return false;
 return true;
}

static bool shifted_slot_helper(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
 const uint16_t base=0x453du;
 if(!shifted_slot_code(b)) return false;
 TheronV1ColdCpu c=*cpu; unsigned off=(uint16_t)(c.pc-base),n=0;
 uint8_t lo,hi,v;
 switch(off) {
 case 0: case 2: case 8: case 13:
  if(!wr(b,off==0?0x20d8:off==2?0x20d9:off==8?0x20d4:0x20d5,
      off==2?c.y:c.a)) return false;
  c.pc+=2; n=4; break;
 case 4: case 10: if(!slot_pop(b,&c,&c.a)) return false;
  nz(&c,c.a); ++c.pc; n=4; break;
 case 5: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 6: adc(&c,1); c.pc+=2; n=2; break;
 case 11: adc(&c,0); c.pc+=2; n=2; break;
 case 15: case 18: c.a=off==15?0x45:0x7a; nz(&c,c.a); c.pc+=2; n=2; break;
 case 17: case 20: case 23: case 26:
  if(!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 21: case 24:
  if(!rd(b,off==21?0x20d5:0x20d4,&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=4; break;
 case 27: c.y=0; ++c.pc; n=2; break;
 case 28:
  if(!rd(b,0x20d4,&lo) || !rd(b,0x20d5,&hi) ||
     !rd(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  nz(&c,c.a); c.pc+=2; n=7; break;
 case 30: case 41:
  if(!wr(b,(uint16_t)(base+(off==30?0x37u:0x35u)),c.a)) return false;
  c.pc+=3; n=5; break;
 case 33: c.p|=1u; ++c.pc; n=2; break;
 case 34: if(!rd(b,0x20d6,&v)) return false;
  adc(&c,v); c.pc+=2; n=4; break;
 case 36: if(!wr(b,0x20d6,c.a)) return false; c.pc+=2; n=4; break;
 case 38: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
 case 39: adc(&c,0xfe); c.pc+=2; n=2; break;
 case 44: if(!rd(b,base+0x37u,&c.a)) return false;
  nz(&c,c.a); c.pc+=3; n=5; break;
 case 47: if(!wr(b,(uint16_t)(0x22ffu+c.y),c.a)) return false;
  c.pc+=3; n=5; break;
 case 57: case 59:
  if(!rd(b,off==57?0x20d9:0x20d8,off==57?&c.y:&c.a)) return false;
  nz(&c,off==57?c.y:c.a); c.pc+=2; n=4; break;
 case 61:
  if(!slot_pop(b,&c,&lo) || !slot_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}

bool theron_v1_startup_slot_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool jp)
{
 bool alternate=jp && byte(b,0x21f2u,0x24u) && byte(b,0x21f3u,0x46u);
 bool loaded=theron_v1_startup_loaded_slot_frame(b,jp,alternate);
 alternate=alternate && loaded;
 bool cc85_tail=cpu && !jp && cpu->sp==0xe7u &&
     cpu->pc>=0xcc89u && cpu->pc<=0xcca9u &&
     stackword(b,cpu->sp,0,0x457du) &&
     theron_v1_native_game_command_us_cc85_frame(b,cpu->sp,2u);
 if (!cpu || !cycles || (cpu->p&0x28u) || (!loaded && !cc85_tail && !theron_v1_startup_slot_frame(b,jp)) ||
     b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[7]!=0)
  return false;
 uint16_t base=jp?0xcc77u:0xcc85u,helper=alternate?0x453du:jp?0x453au:0x4540u;
 const uint8_t code[]={0x20,(uint8_t)helper,(uint8_t)(helper>>8),0x04,0x86,0xbb,
  0x8a,0x18,0x69,0x30,0xa8,0xa9,0xff,0x99,jp?0x7a:0x7b,0x2e,
  0x84,0xba,0xee,0x26,0x29,0xad,jp?0x20:0x21,0x2e,0xd0,0x01,0x60,
  0xa9,jp?0x93:0xa1,0x85,0x8a,0xa9,0x78,0x85,0x8b,0x62,0x20,alternate?0xfc:jp?0xf9:0xff,0x46};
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
      (off>=21u && !stackword(b,(uint8_t)(0xefu+delta),0,alternate?0x457a:jp?0x4577:0x457d)) ||
      !(alternate?shifted_slot_helper(b,&c,&n):
        theron_v1_native_game_command_helper_step(b,&c,jp,&n))) return false;
 } else if (c.pc==base) {
  uint16_t ret=(uint16_t)(base+2u);
  if (c.sp!=base_sp || !push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
  c.pc=helper; n=7;
 } else {
  if ((!cc85_tail && c.sp!=(uint8_t)(0xefu+delta)) || !stackword(b,c.sp,0,alternate?0x457a:jp?0x4577:0x457d)) return false;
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
   c.pc=alternate?0x46fc:jp?0x46f9:0x46ff; n=7; break;
  }
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}

/* Validate the shifted JP helper's self-modified TDD and its enclosing
 * loaded-target frame. The two mutable low operands are qualified by the
 * preceding helper's Y and the source-owned zero-page state. */
bool theron_v1_startup_loaded_slot_tdd_code(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *c,uint16_t *dst,unsigned *len)
{
 uint8_t lo,hi,n,m;
 if(!b || !c || !dst || !len || c->pc!=0x456fu || c->sp!=0xedu ||
    (c->p&0x28u) || b->mpr[0]!=0xffu ||
    !theron_v1_startup_loaded_slot_frame(b,true,true) ||
    !stackword(b,0xef,0,0x457a) || !shifted_slot_code(b) ||
    !rd(b,0x4572,&lo) || !rd(b,0x4573,&hi) ||
    !rd(b,0x4574,&n) || !rd(b,0x4575,&m) ||
    hi!=0x23u || m || !n || n>32u || c->a!=n ||
    (lo!=(uint8_t)(c->y-1u) && lo!=(uint8_t)(c->y-2u)) ||
    !byte(b,0x20d6,c->y) || !byte(b,(uint16_t)(0x22ffu+c->y),c->a))
  return false;
 *dst=(uint16_t)(0x2300u|lo); *len=n;
 return true;
}
