#ifndef THERON_V1_STARTUP_JP_TILE_CALLER_H
#define THERON_V1_STARTUP_JP_TILE_CALLER_H
#include "theron_v1_startup_jp_tile_vdc.h"

/* JP $A2FE resumes after the first tile RTS. Subsequent calls retain
 * their actual BSR/JSR return addresses. The three tile entries are
 * handoffs; the small address adjustment and final copy are owned here. */
static inline bool gr_jp_tile_caller_frame(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *c,uint8_t sp)
{
 return c && !(c->p&0x28u) && gr_nested_glyph_frame(b,true,sp) &&
  gr_glyph_hash(b,0xa2fe,0x40,0xe96e31bau) &&
  gr_glyph_hash(b,0xa3fb,0x1a,0x77f50c49u);
}
static inline bool gr_jp_tile_caller_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 if(!cycles || !gr_jp_tile_caller_frame(b,cpu,sp)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t v,lo,hi;
 bool sub=c.pc>=0xa3fb && c.pc<=0xa414;
 if(sub) {
  if(c.sp!=(uint8_t)(sp-5u)) return false;
  uint16_t raw;
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&lo) ||
     !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+2u)),&hi)) return false;
  raw=(uint16_t)(lo|((unsigned)hi<<8));
  if(raw==0xa23bu && !gr_code(b,0xa239,(const uint8_t[]){0x20,0xfb,0xa3},3))
   return false;
  if(raw==0xa248u && !gr_code(b,0xa246,(const uint8_t[]){0x20,0xfb,0xa3},3))
   return false;
  if(raw==0xa257u && !gr_code(b,0xa255,(const uint8_t[]){0x20,0x07,0xa4},3))
   return false;
  if(raw==0xa264u && !gr_code(b,0xa262,(const uint8_t[]){0x20,0xfb,0xa3},3))
   return false;
  if(raw==0xa271u && !gr_code(b,0xa26f,(const uint8_t[]){0x20,0xfb,0xa3},3))
   return false;
  if(raw==0xa286u && !gr_code(b,0xa284,(const uint8_t[]){0x20,0x07,0xa4},3))
   return false;
  if(raw==0xa289u && !gr_code(b,0xa287,(const uint8_t[]){0x20,0x07,0xa4},3))
   return false;
  if(raw==0xa2a3u && !gr_code(b,0xa2a1,(const uint8_t[]){0x20,0xfb,0xa3},3))
   return false;
  if(raw==0xa296u && !gr_code(b,0xa294,(const uint8_t[]){0x20,0xfb,0xa3},3))
   return false;
  if((c.pc<0xa407 && raw!=0xa23bu && raw!=0xa2a3u && raw!=0xa296u && raw!=0xa286u && raw!=0xa271u && raw!=0xa264u && raw!=0xa248u && raw!=0xa306u && raw!=0xa32cu) ||
     (c.pc>=0xa407 && raw!=0xa31au && raw!=0xa289u && raw!=0xa257u && raw!=0xa286u)) return false;
 } else if(c.pc==0xa33du && c.sp==(uint8_t)(sp-5u)) {
  if(!gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xa317u)) return false;
 } else if(c.sp!=(uint8_t)(sp-3u)) return false;
#define R(a,v) do { if(!theron_v1_scene_cold_bus_read(b,(a),&(v))) return false; } while(0)
#define W(a,v) do { if(!theron_v1_scene_cold_bus_write(b,(a),(v))) return false; } while(0)
 switch(c.pc) {
 case 0xa2fe: R(0x209d,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa300: case 0xa312: case 0xa326:
  c.p=(uint8_t)((c.p&~1u)|(c.a>=3u)); gr_nz(&c,(uint8_t)(c.a-3u));
  c.pc+=2; n=2; break;
 case 0xa302: case 0xa314: case 0xa328: {
  bool take=!(c.p&1u); uint16_t target=c.pc==0xa302?0xa310u:0xa336u;
  c.pc=take?target:(uint16_t)(c.pc+2u); n=take?4:2; break;
 }
 case 0xa304: case 0xa318: case 0xa32a: {
  uint16_t raw=c.pc+2u, target=c.pc==0xa318?0xa407u:0xa3fbu;
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=target; n=7; break;
 }
 case 0xa307: case 0xa31b: case 0xa32d:
  R(0x209d,c.x); gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa309: case 0xa31d: case 0xa32f: {
  uint16_t base=c.pc==0xa309?0xa108u:c.pc==0xa31d?0xa100u:0xa108u;
  R((uint16_t)(base+c.x),c.a); gr_nz(&c,c.a); c.pc+=3; n=5; break;
 }
 case 0xa30c: case 0xa320: case 0xa332:
  c.y=c.pc==0xa30c?6u:c.pc==0xa320?8u:14u;
  gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa30e: case 0xa316: case 0xa322: case 0xa334: {
  uint16_t raw=c.pc+1u;
  if(!gr_push(b,&c,(uint8_t)(raw>>8)) || !gr_push(b,&c,(uint8_t)raw)) return false;
  c.pc=c.pc==0xa30e?0xa357u:c.pc==0xa316?0xa336u:0xa33eu;
  n=8; break;
 }
 case 0xa310: case 0xa324:
  R(c.pc==0xa310?0x209eu:0x209du,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa3fb: case 0xa407: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xa3fc: c.a=0x10; gr_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xa3fe: case 0xa40a: case 0xa410: {
  R(c.pc==0xa3fe?0x2093u:c.pc==0xa40a?0x2093u:0x2094u,v);
  gr_adc(&c,v); c.pc+=2; n=4; break;
 }
 case 0xa400: case 0xa40c: case 0xa412:
  W(c.pc==0xa412?0x2094u:0x2093u,c.a); c.pc+=2; n=4; break;
 case 0xa402: c.pc+=(c.p&1u)?2u:4u; n=(c.p&1u)?2u:4u; break;
 case 0xa404: R(0x2094,v); ++v; W(0x2094,v); gr_nz(&c,v); c.pc+=2; n=6; break;
 case 0xa408: case 0xa40e:
  R(c.pc==0xa408?0x2097u:0x2098u,c.a); gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa406: case 0xa414:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 case 0xa336: return false; /* Clock the TII via gr_jp_tile_caller_transfer. */
 case 0xa33d:
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; break;
 default: return false;
 }
#undef R
#undef W
 *cpu=c; *cycles=n; return true;
}
/* Resume the first tile at the actual JSR to the address helper.
 * The next tile call has its own return address on the same glyph frame. */
static inline bool gr_jp_pose_caller_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 static const uint8_t code[]={0x20,0xfb,0xa3,0x62,0xa0,0x10,0x20,0x57,0xa3};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(sp-3u) ||
    !gr_nested_glyph_frame(b,true,sp) || !gr_code(b,0xa239,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa239: if(!gr_jsr(b,&c,0xa3fb)) return false; n=7; break;
 case 0xa23c: c.a=0; ++c.pc; n=2; break;
 case 0xa23d: c.y=0x10; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa23f: if(!gr_jsr(b,&c,0xa357)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* The second tile may be followed by a third, depending on $9D.
 * The branch and JSRs retain the source's actual return addresses. */
static inline bool gr_jp_pose_next_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 static const uint8_t code[]={0xa5,0x9d,0xf0,0x0d,0x20,0xfb,0xa3,0xa6,
  0x9d,0xbd,0x18,0xa1,0xa0,0x20,0x20,0x57,0xa3,0x44,0x59};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(sp-3u) ||
    !gr_nested_glyph_frame(b,true,sp) || !gr_code(b,0xa242,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa242:
  if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa244: c.pc=(c.p&2u)?0xa253u:0xa246u; n=(c.p&2u)?4:2; break;
 case 0xa246: if(!gr_jsr(b,&c,0xa3fb)) return false; n=7; break;
 case 0xa249:
  if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa24b:
  if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa118u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa24e: c.y=0x20; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa250: if(!gr_jsr(b,&c,0xa357)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $A253 calls the two-byte TII helper, then the address adjustment.
 * The BSR and JSR return addresses are distinct. */
static inline bool gr_jp_pose_address_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
 return gr_nested_glyph_frame(b,true,sp) &&
  gr_code(b,0xa253,(const uint8_t[]){0x44,0x59,0x20,0x07,0xa4},5) &&
  gr_code(b,0xa287,(const uint8_t[]){0x20,0x07,0xa4},3) &&
  gr_code(b,0xa2ae,(const uint8_t[]){0x73,0x95,0x20,0x93,0x20,0x02,0x00,0x60},8);
}
static inline bool gr_jp_pose_address_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_jp_pose_address_frame(b,sp))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xa253u && c.sp==(uint8_t)(sp-3u)) {
  if(!gr_push(b,&c,0xa2) || !gr_push(b,&c,0x54)) return false;
  c.pc=0xa2ae; n=8;
 } else if(c.pc==0xa2b5u && c.sp==(uint8_t)(sp-5u) &&
           gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),0xa254u)) {
  if(!gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 } else if(c.pc==0xa255u && c.sp==(uint8_t)(sp-3u)) {
  if(!gr_jsr(b,&c,0xa407)) return false;
  n=7;
 } else return false;
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_jp_pose_address_transfer(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,uint8_t sp,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xa2aeu || c->sp!=(uint8_t)(sp-5u) ||
    (c->p&0x28u) || (ratio!=3u && ratio!=12u) || !gr_jp_pose_address_frame(b,sp) ||
    !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),0xa254u)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2095,.dst=0x2093,.mode=3,.len=2,
                            .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
/* Resume the first two compact tiles after the address helper.
 * The third tile and its address adjustment follow at $A26B. */
static inline bool gr_jp_pose_tiles_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 static const uint8_t code[]={0xa6,0x9d,0xbd,0x10,0xa1,0xa0,0x08,
  0x20,0x3e,0xa3,0x20,0xfb,0xa3,0x62,0xa0,0x18,0x20,0x3e,0xa3};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(sp-3u) ||
    !gr_nested_glyph_frame(b,true,sp) || !gr_code(b,0xa258,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa258: if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa25a: if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa110u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa25d: case 0xa266: c.y=c.pc==0xa25d?8u:0x18u; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa25f: case 0xa262: case 0xa268:
  if(!gr_jsr(b,&c,c.pc==0xa262?0xa3fbu:0xa33eu)) return false;
  n=7; break;
 case 0xa265: c.a=0; ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $A26B conditionally draws the fourth tile using the same address helper. */
static inline bool gr_jp_pose_fourth_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 static const uint8_t code[]={0xa5,0x9d,0xf0,0x0d,0x20,0xfb,0xa3,0xa6,
  0x9d,0xbd,0x18,0xa1,0xa0,0x28,0x20,0x3e,0xa3};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(sp-3u) ||
    !gr_nested_glyph_frame(b,true,sp) || !gr_code(b,0xa26b,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa26b: if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa26d: c.pc=(c.p&2u)?0xa27cu:0xa26fu; n=(c.p&2u)?4:2; break;
 case 0xa26f: case 0xa279:
  if(!gr_jsr(b,&c,c.pc==0xa26f?0xa3fbu:0xa33eu)) return false;
  n=7; break;
 case 0xa272: if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa274: if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa118u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa277: c.y=0x28; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $A27C either tail-calls the copy or calls it after clearing $A2.
 * The same RTS returns through the enclosing glyph or the local BSR. */
static inline bool gr_jp_pose_tail_frame(TheronV1SceneColdMappedBus *b,uint8_t sp)
{
 return gr_nested_glyph_frame(b,true,sp) &&
  gr_code(b,0xa27c,(const uint8_t[]){0xa5,0x9e,0xf0,0x2e,0x64,0xa2,
                                     0x44,0x2a,0x20,0x07,0xa4},11) &&
  gr_code(b,0xa287,(const uint8_t[]){0x20,0x07,0xa4},3) &&
  gr_code(b,0xa2ae,(const uint8_t[]){0x73,0x95,0x20,0x93,0x20,0x02,0x00,0x60},8);
}
static inline bool gr_jp_pose_tail_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 if(!cpu || !cycles || (cpu->p&0x28u) || !gr_jp_pose_tail_frame(b,sp))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n; uint8_t lo,hi;
 if(c.pc==0xa2b5u) {
  uint16_t at=(uint16_t)(0x2100u|(uint8_t)(c.sp+1u));
  if(!((c.sp==(uint8_t)(sp-3u) && gr_word(b,at,0xa4aau)) ||
       (c.sp==(uint8_t)(sp-5u) && gr_word(b,at,0xa283u))) ||
     !gr_pop(b,&c,&lo) || !gr_pop(b,&c,&hi)) return false;
  c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7;
 } else {
  if(c.sp!=(uint8_t)(sp-3u)) return false;
  switch(c.pc) {
  case 0xa27c: if(!theron_v1_scene_cold_bus_read(b,0x209e,&c.a)) return false;
   gr_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xa27e: c.pc=(c.p&2u)?0xa2aeu:0xa280u; n=(c.p&2u)?4:2; break;
  case 0xa280: if(!theron_v1_scene_cold_bus_write(b,0x20a2,0)) return false;
   c.pc+=2; n=4; break;
  case 0xa282:
   if(!gr_push(b,&c,0xa2) || !gr_push(b,&c,0x83)) return false;
   c.pc=0xa2ae; n=8; break;
  case 0xa284: case 0xa287: if(!gr_jsr(b,&c,0xa407)) return false; n=7; break;
  default: return false;
  }
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_jp_pose_tail_transfer(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,uint8_t sp,unsigned ratio)
{
 if(!t || t->active || !c || c->pc!=0xa2aeu || (c->p&0x28u) ||
    (ratio!=3u && ratio!=12u) || !gr_jp_pose_tail_frame(b,sp)) return false;
 uint16_t at=(uint16_t)(0x2100u|(uint8_t)(c->sp+1u));
 if(!((c->sp==(uint8_t)(sp-3u) && gr_word(b,at,0xa4aau)) ||
      (c->sp==(uint8_t)(sp-5u) && gr_word(b,at,0xa283u)))) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2095,.dst=0x2093,.mode=3,.len=2,
                            .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
/* Resume the second row group after its address adjustment. */
static inline bool gr_jp_pose_rest_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 static const uint8_t code[]={0xa6,0x9d,0xbd,0x10,0xa1,0xa0,0x10,
  0x20,0x3e,0xa3,0x20,0xfb,0xa3,0x62,0xa0,0x20,0x20,0x3e,0xa3};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(sp-3u) ||
    !gr_nested_glyph_frame(b,true,sp) || !gr_code(b,0xa28a,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa28a: if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa28c: if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa110u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa28f: case 0xa298:
  c.y=c.pc==0xa28f?0x10u:0x20u; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa291: case 0xa294: case 0xa29a:
  if(!gr_jsr(b,&c,c.pc==0xa294?0xa3fbu:0xa33eu)) return false;
  n=7; break;
 case 0xa297: c.a=0; ++c.pc; n=2; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
/* $A29D selects the final tile group before the shared address copy. */
static inline bool gr_jp_pose_last_step(TheronV1SceneColdMappedBus *b,
 TheronV1ColdCpu *cpu,unsigned *cycles,uint8_t sp)
{
 static const uint8_t code[]={0xa5,0x9d,0xf0,0x0d,0x20,0xfb,0xa3,0xa6,
  0x9d,0xbd,0x18,0xa1,0xa0,0x30,0x20,0x3e,0xa3};
 if(!cpu || !cycles || (cpu->p&0x28u) || cpu->sp!=(uint8_t)(sp-3u) ||
    !gr_nested_glyph_frame(b,true,sp) || !gr_code(b,0xa29d,code,sizeof code))
  return false;
 TheronV1ColdCpu c=*cpu; unsigned n;
 switch(c.pc) {
 case 0xa29d: if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xa29f: c.pc=(c.p&2u)?0xa2aeu:0xa2a1u; n=(c.p&2u)?4:2; break;
 case 0xa2a1: if(!gr_jsr(b,&c,0xa3fb)) return false; n=7; break;
 case 0xa2a4: if(!theron_v1_scene_cold_bus_read(b,0x209d,&c.x)) return false;
  gr_nz(&c,c.x); c.pc+=2; n=4; break;
 case 0xa2a6: if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0xa118u+c.x),&c.a)) return false;
  gr_nz(&c,c.a); c.pc+=3; n=5; break;
 case 0xa2a9: c.y=0x30; gr_nz(&c,c.y); c.pc+=2; n=2; break;
 case 0xa2ab: if(!gr_jsr(b,&c,0xa33e)) return false; n=7; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
static inline bool gr_jp_tile_caller_transfer(TheronV1NativeLoadedTia *t,
 TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,uint8_t sp,unsigned ratio)
{
 if(!t || t->active || (ratio!=3u && ratio!=12u) || !c || c->pc!=0xa336u ||
    !gr_jp_tile_caller_frame(b,c,sp)) return false;
 bool direct=c->sp==(uint8_t)(sp-3u), sub=c->sp==(uint8_t)(sp-5u);
 if(!direct && !sub) return false;
 if(sub && !gr_word(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),0xa317u)) return false;
 *t=(TheronV1NativeLoadedTia){.src=0x2095,.dst=0x2093,.mode=3,.len=2,
  .ratio=ratio,.left=17u*ratio,.cpu=*c,.active=true};
 memcpy(t->mpr,b->mpr,sizeof t->mpr); return true;
}
#endif
