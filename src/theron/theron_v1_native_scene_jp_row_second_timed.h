#ifndef THERON_V1_NATIVE_SCENE_JP_ROW_SECOND_TIMED_H
#define THERON_V1_NATIVE_SCENE_JP_ROW_SECOND_TIMED_H
#include "theron_v1_native_scene_jp_row_timed.h"
/* Indirect scene data may resolve to ROM or RAM. Do not send an
 * unowned pointer to a hardware callback or read unestablished memory. */
static inline bool jr150_read_data(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{
 if(!b || !b->bound) return false;
 unsigned bank=b->mpr[a>>13];
 if(!(bank<0x40u || (bank>=0x68u && bank<=0x87u) ||
      (bank>=0xf8u && bank<=0xfbu))) return false;
 return jb29_read(b,a,v);
}
/* The mapped JP row table advances by $01C0 from $2BC0.
 * Bound this to the observed table span and require the complete stack
 * frame independently at each caller. */
static inline bool jr150_row_pointer(TheronV1SceneColdMappedBus *b, uint16_t address)
{
 uint8_t lo,hi;
 if(!jb29_read(b,address,&lo) || !jb29_read(b,(uint16_t)(address+1u),&hi)) return false;
 unsigned row=lo|((unsigned)hi<<8);
 return (row>=0x2bc0u && row<=0x3d40u && (row-0x2bc0u)%0x1c0u==0) ||
  jb29_scene_row_pointer(b,address);
}
/* The $CD41 mapper call temporarily replaces MPR3. Its return and
 * the three saved coordinate bytes remain on the original stack. */
static inline bool jr150_mapped_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!b || !c) return false;
 /* The observed $72 bank path retains the $2BC0 row and $CCF8
  * return. Reject damaged frames before the older row shortcuts. */
 if((c->pc==0xcd0au || c->pc==0xcd0cu) && b->mpr[5]==0x72u)
  return c->sp==0xeeu && b->mpr[3]==0x78u && b->mpr[4]==0x79u &&
   jb29_code(b,0x21ec,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0xc0,0x2b},7) &&
   jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13);
 /* The $3480 callback can reach the mapper directly after the
  * $CC9B pair has selected MPR3/MPR4. The outer row remains live. */
 if((c->pc==0xcd0au || c->pc==0xcd0cu) && c->sp==0xeeu &&
    b->mpr[3]==0x78u && b->mpr[4]==0x79u && b->mpr[5]==0x69u &&
    jr149_frame(b) &&
    jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x34},4))
  return true;
 /* The observed $72 masked merge follows the $CD50 return.
  * Check the complete frame before the older row shortcuts. */
 if(b->mpr[5]==0x72u && jb29_code(b,0x21ec,(const uint8_t[]){0x50,0xcd},2) &&
    jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x2b},2) &&
    (c->pc==0xcd54u || c->pc==0xcd57u ||
    c->pc==0xcd5au || c->pc==0xcd5cu || c->pc==0xcd5eu ||
    c->pc==0xcd61u || c->pc==0xcd63u || c->pc==0xcd64u || c->pc==0xcd66u))
  return c->sp==0xedu && b->mpr[3]==0x77u && b->mpr[4]==0x78u &&
   jb29_code(b,0x21ec,(const uint8_t[]){0x50,0xcd,0,0x9b,0xcb,0xc0,0x2b},7) &&
   jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13);
 /* A cursor return to $CD0A starts a new mapper call. Authenticate
  * the whole saved frame before the general row shortcut. */
 if((c->pc==0xcd0au || c->pc==0xcd0cu) && b->mpr[3]==0x78u &&
    b->mpr[4]==0x79u && b->mpr[5]==0x69u) {
  bool row=jb29_scene_row_pointer(b,0x21f1) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x40,0x3d},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x80,0x3b},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x39},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x00,0x38},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x2b},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x80,0x2d},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x40,0x2f},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x00,0x31},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x32},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x80,0x34},2) ||
           jb29_code(b,0x21f1,(const uint8_t[]){0x40,0x36},2);
  return c->sp==0xeeu && row &&
   jb29_code(b,0x21ec,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb},5) &&
   jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13);
 }
 /* The $32C0 row alone cannot authenticate the mapper return,
  * saved accumulator or nested $CC5F frame. */
 bool row32c0=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0xc0,0x32},4);
 bool row3480=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x34},4);
 bool row3640=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x40,0x36},4);
 bool row3800=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0,0x38},4);
 bool row39c0=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0xc0,0x39},4);
 bool row3b80=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x80,0x3b},4);
 bool row3d40=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb,0x40,0x3d},4);
 bool row_struct=jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) && jb29_scene_row_pointer(b,0x21f1);
 if(jr149_frame(b) && !row32c0 && !row3480 && !row3640 && !row3800 && !row39c0 && !row3b80 && !row3d40 && !row_struct) return true;
 /* The live $32C0 row reaches the same $CD0C/$CD10 mapper pair.
  * The first call changes MPR3 from $78 to $77, the second changes
  * MPR4 from $79 to $78. The saved row pointer remains on the stack.
  * Keep the two return words paired with their instruction phases. */
 if(b->bound && b->mpr[0]==0xffu && b->mpr[1]==0xf8u && b->mpr[2]==0x68u &&
    (b->mpr[5]==0x69u || (b->mpr[5]==0x72u &&
     jb29_code(b,0x21f1,(const uint8_t[]){0xc0,0x2b},2))) &&
    b->mpr[6]==0x69u && b->mpr[7]==0 &&
    (row32c0 || row3480 || row3640 || row3800 || row39c0 || row3b80 || row3d40 || row_struct) &&
    jb29_code(b,0x21f3u,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13)) {
  bool first=b->mpr[3]==0x78u && b->mpr[4]==0x79u;
  bool middle=b->mpr[3]==0x77u && b->mpr[4]==0x79u;
  bool second=b->mpr[3]==0x77u && b->mpr[4]==0x78u;
  bool ret0=jb29_code(b,0x21edu,(const uint8_t[]){0x0e,0xcd},2);
  bool ret1=jb29_code(b,0x21edu,(const uint8_t[]){0x12,0xcd},2);
  bool mapper=false;
  unsigned off=0;
  if(c->pc>=0x44e7u && c->pc<=0x44f0u && ret0) {
   mapper=true; off=c->pc-0x44e7u;
   if(!(off<=5u ? first : middle)) return false;
  } else if(c->pc>=0x44f1u && c->pc<=0x44fau && ret1) {
   mapper=true; off=c->pc-0x44f1u;
   if(!(off<=5u ? middle : second)) return false;
  }
  if(mapper) {
   /* Only instruction boundaries in the original mapper are valid. */
   uint8_t sp;
   switch(off) {
   case 0: sp=0xec; break;
   case 1: sp=0xeb; break;
   case 2: case 3: case 5: case 7: sp=0xea; break;
   case 8: sp=0xeb; break;
   case 9: sp=0xec; break;
   default: return false;
   }
   return c->sp==sp;
  }
  /* $CD4E calls $CC5F after the $CD47 push. The live $209E
   * carry path branches directly to $CC7D and returns to $CD51.
   * Keep the nested return and saved accumulator paired with the row. */
  if(second && jb29_code(b,0x21ecu,(const uint8_t[]){0x50,0xcd,0x00},3)) {
   if(c->sp==0xebu && (c->pc==0xcc5fu || c->pc==0xcc61u ||
      c->pc==0xcc7du || c->pc==0xcc7eu || c->pc==0xcc7fu ||
      c->pc==0xcc81u || c->pc==0xcc82u || c->pc==0xcc84u ||
      c->pc==0xcc86u || c->pc==0xcc88u || c->pc==0xcc89u ||
      c->pc==0xcc8au || c->pc==0xcc8cu || c->pc==0xcc8du ||
      c->pc==0xcc8fu)) return true;
   /* The non-merge branch patches the TII operand from X:A.
    * The completed $CD50 return and saved A stay below the row. */
   if(c->sp==0xedu && (c->pc==0xcd51u || c->pc==0xcd68u ||
      c->pc==0xcd6bu || c->pc==0xcd6eu)) return true;
  }
  /* The $32C0 row returns from the mapped tile cursor with the
   * $CCF8 word still below the next $CD0A mapper entry. */
  if(first && c->sp==0xeeu && (c->pc==0xcd0au || c->pc==0xcd0cu) &&
     (jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0xc0,0x32},7) ||
      jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0x80,0x34},7) ||
      jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0x40,0x36},7) ||
      (jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb},5) &&
       jb29_scene_row_pointer(b,0x21f1)) ||
      jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0x40,0x3d},7) ||
      jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0x80,0x3b},7) ||
      jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0xc0,0x39},7) ||
      jb29_code(b,0x21ecu,(const uint8_t[]){0xf8,0xcc,0,0x9b,0xcb,0,0x38},7)))
   return true;
  /* $CD47 saves A before testing $20C2 and $209E. The push
   * overwrites the high byte of the completed mapper return. */
  if(second && ret1 && c->pc==0xcd47u && c->sp==0xeeu) return true;
  if(second && c->sp==0xedu &&
     (c->pc==0xcd48u || c->pc==0xcd4bu || c->pc==0xcd4eu) &&
     jb29_code(b,0x21edu,(const uint8_t[]){0x12,c->a},2)) return true;
  if(c->sp==0xeeu && ((middle && ret0 &&
      (c->pc==0xcd0fu || c->pc==0xcd10u)) ||
      (second && ret1 && (c->pc==0xcd13u || c->pc==0xcd15u ||
       c->pc==0xcd17u || c->pc==0xcd19u || c->pc==0xcd1au ||
       c->pc==0xcd1cu || c->pc==0xcd1eu || c->pc==0xcd23u ||
       c->pc==0xcd24u)))) return true;
 }
 if(!b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 ||
    (b->mpr[4]!=0x78 && b->mpr[4]!=0x79) || b->mpr[6]!=0x69 || b->mpr[7]!=0 ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) ||
    !jb29_code(b,0x21f3,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,0xb0,0,0,0x29,0x42,0x76,0x40},13))
  return false;
 /* Only the observed $72 bank is established for this continuation.
  * The mapper saves P and A on top of the three coordinate bytes. */
 if(b->mpr[5]!=0x72u) return false;
 if(c->pc>=0xcd2fu && c->pc<=0xcd41u) {
  uint8_t sp;
  switch(c->pc) {
  case 0xcd2f: case 0xcd31: sp=0xed; break;
  case 0xcd32: case 0xcd34: sp=0xec; break;
  case 0xcd35: case 0xcd36: case 0xcd38: case 0xcd3a:
  case 0xcd3b: case 0xcd3d: case 0xcd3f: case 0xcd41: sp=0xeb; break;
  default: return false;
  }
  return c->sp==sp && b->mpr[3]==(uint8_t)(b->mpr[4]-1u);
 }
 if(c->pc>=0x44e7u && c->pc<=0x44f0u) {
  uint8_t sp;
  switch(c->pc) {
  case 0x44e7: sp=0xe9; break;
  case 0x44e8: sp=0xe8; break;
  case 0x44e9: case 0x44ea: case 0x44ec: case 0x44ee: sp=0xe7; break;
  case 0x44ef: sp=0xe8; break;
  case 0x44f0: sp=0xe9; break;
  default: return false;
  }
  if(c->sp!=sp || !jb29_code(b,0x21ea,(const uint8_t[]){0x43,0xcd},2))
   return false;
  if(c->pc<=0x44ec) return b->mpr[3]==(uint8_t)(b->mpr[4]-1u);
 } else if((c->pc!=0xcd44u && c->pc!=0xcd45u) || c->sp!=0xebu ||
           !jb29_code(b,0x21ea,(const uint8_t[]){0x43,0xcd},2)) return false;
 uint8_t base;
 return jb29_read(b,0x2000,&base) && b->mpr[3]==(uint8_t)(base+0x0cu);
}
static inline bool jr150_add(TheronV1ColdCpu *c,uint8_t v)
{
 uint8_t old=c->a; unsigned sum=c->a+v+(c->p&1u); c->a=(uint8_t)sum;
 c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|((~(old^v)&(old^c->a)&0x80u)?0x40u:0u));
 jb29_nz(c,c->a); return true;
}
/* $CD6E is TII with the source operand written by $CD68/$CD6B.
 * Admit only the established source and mapper combinations. */
static inline bool jr150_tii_source(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c)
{
 if(!c || c->pc!=0xcd6eu || c->sp!=0xedu || (c->p&0x28u) ||
    !jr150_mapped_frame(b,c) ||
    b->mpr[3]!=0x77u || b->mpr[4]!=0x78u ||
    !jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2)) return false;
 uint16_t src=(uint16_t)(((unsigned)c->a<<8)|c->x);
 bool original=b->mpr[5]==0x70u && src==0x6d35u;
 /* $CC7D resolves the saved pointer using the pre-transfer Y.
  * Restrict all eight source bytes to the mapped $77 bank. */
 uint8_t lo,hi;
 bool alternate=b->mpr[5]==0x69u && src>=0x6000u && src<=0x7ff8u &&
  jr150_row_pointer(b,0x21f1) &&
  jb29_read(b,0x20be,&lo) && jb29_read(b,0x20bf,&hi) &&
  src==(uint16_t)((lo|((unsigned)hi<<8))+(uint8_t)(c->y-8u));
 return (original || alternate) &&
  jb29_code(b,0xcd6e,(const uint8_t[]){0x73,(uint8_t)src,(uint8_t)(src>>8),0x82,0x20,8,0},7);
}
/* The timed transfer can yield while the CPU is inside TII. Revalidate
 * the saved instruction and source on each resume. */
static inline bool jr150_tii_resume(TheronV1SceneColdMappedBus *b,
 const TheronV1ColdCpu *saved, uint16_t src, uint16_t dst, unsigned len, unsigned mode)
{
 if(mode!=3u || dst!=0x2082u || len!=8u || !saved ||
    src!=(uint16_t)(((unsigned)saved->a<<8)|saved->x)) return false;
 if(jr150_tii_source(b,saved)) return true;
 /* TII pushes Y, A, X onto the stack before the first byte transfer.
  * For the $32C0 row these writes replace the $CD50 return. The
  * initial instruction was checked before starting the transfer. */
 uint8_t lo,hi;
 return b && b->bound && saved->pc==0xcd6eu && saved->sp==0xedu &&
  !(saved->p&0x28u) && b->mpr[0]==0xffu && b->mpr[1]==0xf8u &&
  b->mpr[2]==0x68u && b->mpr[3]==0x77u && b->mpr[4]==0x78u &&
  b->mpr[5]==0x69u && b->mpr[6]==0x69u && b->mpr[7]==0 &&
  src>=0x6000u && src<=0x7ff8u &&
  jb29_code(b,0x21ebu,(const uint8_t[]){saved->x,saved->a,saved->y,0},4) &&
  jb29_code(b,0x21efu,(const uint8_t[]){0x9b,0xcb},2) &&
  jr150_row_pointer(b,0x21f1u) &&
  jb29_code(b,0x21f3u,(const uint8_t[]){0xd2,0xc1,0x70,0x4d,0xa2,0x27,
   0xb0,0,0,0x29,0x42,0x76,0x40},13) &&
  jb29_read(b,0x20be,&lo) && jb29_read(b,0x20bf,&hi) &&
  src==(uint16_t)((lo|((unsigned)hi<<8))+(uint8_t)(saved->y-8u)) &&
  jb29_code(b,0xcd6e,(const uint8_t[]){0x73,(uint8_t)src,(uint8_t)(src>>8),
   0x82,0x20,8,0},7);
}
static inline bool jr150_step(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
 static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60,
  0x08,0x48,0x18,0x65,0,0x53,0x10,0x68,0x28,0x60};
 static const uint8_t entry[]={0xa5,0xc1,0x20,0xe7,0x44,0x1a,0x20,0xf1,0x44,0xa4,0xc0,0xb1,0xbe,0x85,0x9e,0xc8,0xc9,0x00,0xd0,0x05,0x84,0xc0,0x4c,0x21,0xc7,0x62,0x5f,0x9e,0x20,0xb1,0xbe,0xaa,0xc8,0xb1,0xbe,0xc8,0x5a,0xa4,0xbe,0x5a,0xa4,0xbf,0x5a,0x18,0x69,0x00,0x85,0xbe,0x8a,0x69,0x63,0x85,0xbf,0xa9,0x0c,0x20,0xe7,0x44,0xc2,0xa9,0x01,0x48,0x4f,0xc2,0x2e,0xef,0x9e,0x2b,0x20,0x5f,0xcc,0x0f,0x9b,0x14};
 static const uint8_t mask[]={0x46,0x9e,0xb0,0x1a};
 static const uint8_t resolved[]={0x98,0x18,0x65,0xbe,0xaa,0xa5,0xbf,0x69,0,
  0x85,0x15,0x98,0x18,0x69,0x08,0xa8,0xa5,0x15,0x60};
 if(!cpu || !cycles || (cpu->p&0x28u) || !jr150_mapped_frame(b,cpu) ||
  !jb29_code(b,0xcd0a,entry,sizeof entry) || !jb29_code(b,0x44e7,map,sizeof map) ||
  !jb29_code(b,0xcc5f,mask,sizeof mask) || !jb29_code(b,0xcc7d,resolved,sizeof resolved) ||
  !jb29_code(b,0xcd68,(const uint8_t[]){0x8e,0x6f,0xcd,0x8d,0x70,0xcd,0x73},7)) return false;
 TheronV1ColdCpu c=*cpu; unsigned n=0; uint8_t lo,hi,v;
 /* The coordinate path saves Y, the pointer low byte and the pointer
  * high byte in that order before calling the mapper. */
 if(c.pc>=0xcd27u && c.pc<=0xcd45u) {
  uint8_t sp=c.pc<=0xcd2eu?0xeeu:c.pc<=0xcd31u?0xedu:
             c.pc<=0xcd34u?0xecu:0xebu;
  if(c.sp!=sp) return false;
 }

 if(c.pc>=0x44e7u && c.pc<=0x44fau) {
  bool second=c.pc>=0x44f1u; unsigned off=c.pc-(second?0x44f1u:0x44e7u);
  unsigned extra=off==0?0:off==1?1:off==8?1:off==9?0:2;
  bool coordinate_call=!second && c.sp==(uint8_t)(0xebu-2u-extra) &&
   jb29_code(b,0x21ea,(const uint8_t[]){0x43,0xcd},2);
  uint16_t ret=coordinate_call?0xcd43u:(second?0xcd12u:0xcd0eu);
  uint16_t at=coordinate_call?0x21eau:0x21edu;
  if((!coordinate_call && c.sp!=(uint8_t)(0xeeu-2u-extra)) ||
     !jb29_code(b,at,(const uint8_t[]){(uint8_t)ret,(uint8_t)(ret>>8)},2)) return false;
  switch(off) {
  case 0: if(!jb29_push(b,&c,(uint8_t)(c.p|0x10u))) return false; ++c.pc; n=3; break;
  case 1: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
  case 2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
  case 3: if(!jb29_read(b,0x2000,&v)) return false; jr150_add(&c,v); c.pc+=2; n=4; break;
  case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,second?4:3,c.a)) return false; c.pc+=2; n=5; break;
  case 7: if(!jr149_pop(b,&c,&c.a)) return false; jb29_nz(&c,c.a); ++c.pc; n=4; break;
  case 8: if(!jr149_pop(b,&c,&c.p)) return false; c.p&=(uint8_t)~0x10u; ++c.pc; n=4; break;
  case 9:
   if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || (uint16_t)(lo|((unsigned)hi<<8))!=ret) return false;
   c.pc=(uint16_t)(ret+1u); n=7; break;
  default: return false;
  }
 } else switch(c.pc) {
 case 0xcd0a:
  if(c.sp!=0xee || b->mpr[3]!=0x78 || b->mpr[4]!=0x79 ||
   !jb29_code(b,0x21ef,(const uint8_t[]){0x9b,0xcb},2) ||
   !jb29_read(b,0x20c1,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcd0c: case 0xcd10: {
  if(c.sp!=0xee) { return false; } uint16_t ret=(uint16_t)(c.pc+2u);
  if(!jb29_push(b,&c,(uint8_t)(ret>>8)) || !jb29_push(b,&c,(uint8_t)ret)) return false;
  c.pc=c.pc==0xcd0c?0x44e7:0x44f1; n=7; break;
 }
 case 0xcd0f: ++c.a; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcd13: if(!jb29_read(b,0x20c0,&c.y)) return false; jb29_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xcd15:
  if(!jb29_read(b,0x20be,&lo) || !jb29_read(b,0x20bf,&hi) ||
   !jr150_read_data(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xcd17: if(!jb29_write(b,0x209e,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcd19: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcd1a: c.p|=1u; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcd1c:
  if(c.p&2u) { c.pc=0xcd1e; n=2; }
  else { c.pc=0xcd23; n=4; } break;
 case 0xcd1e:
  if(!jb29_write(b,0x20c0,c.y)) return false;
  c.pc=0xcd20; n=4; break;
 /* $CD20 jumps to the tile cursor at $C721, whose caller and
  * return require a separate owner. Leave that transfer unclaimed. */
 case 0xcd23: c.a=0; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcd24:
  if(!jb29_read(b,0x209e,&v)) return false;
  if(v&0x20u) { c.pc=0xcd27; n=6; }
  else { c.pc=0xcd47; n=8; } break;
 case 0xcd27: case 0xcd2b:
  if(!jb29_read(b,0x20be,&lo) || !jb29_read(b,0x20bf,&hi) ||
   !jr150_read_data(b,(uint16_t)((lo|((unsigned)hi<<8))+c.y),&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=7; break;
 case 0xcd29: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xcd2a: case 0xcd2d: ++c.y; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcd2e: case 0xcd31: case 0xcd34:
  if(!jb29_push(b,&c,c.y)) return false;
  ++c.pc; n=3; break;
 case 0xcd2f: case 0xcd32:
  if(!jb29_read(b,c.pc==0xcd2fu?0x20be:0x20bf,&c.y)) return false;
  jb29_nz(&c,c.y); c.pc+=2; n=4; break;
 case 0xcd35: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xcd36: case 0xcd3b:
  if(c.pc==0xcd3bu) c.a=c.x;
  jr150_add(&c,c.pc==0xcd36u?0:0x63); c.pc+=2; n=2; break;
 case 0xcd38: case 0xcd3d:
  if(!jb29_write(b,c.pc==0xcd38u?0x20be:0x20bf,c.a)) return false;
  c.pc+=2; n=4; break;
 case 0xcd3a: c.a=c.x; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcd3f: c.a=0x0c; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcd41:
  if(c.sp!=0xebu || !jb29_push(b,&c,0xcd) || !jb29_push(b,&c,0x43)) return false;
  c.pc=0x44e7; n=7; break;
 case 0xcd44: c.y=0; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcd45: c.a=1; jb29_nz(&c,c.a); c.pc+=2; n=2; break;
 case 0xcd47: if(!jb29_push(b,&c,c.a)) return false; ++c.pc; n=3; break;
 case 0xcd48: case 0xcd4b:
  if(!jb29_read(b,c.pc==0xcd48?0x20c2:0x209e,&v)) return false;
  if(c.pc==0xcd48 ? !(v&0x10u) : (v&0x40u)) { c.pc=0xcd79; n=8; }
  else { c.pc+=3; n=6; } break;
 case 0xcd4e:
  if(c.sp!=0xed || !jb29_push(b,&c,0xcd) || !jb29_push(b,&c,0x50)) return false;
  c.pc=0xcc5f; n=7; break;
 case 0xcc5f:
  if(c.sp!=0xeb || !jb29_code(b,0x21ec,(const uint8_t[]){0x50,0xcd},2) ||
   !jb29_read(b,0x209e,&v)) return false;
  lo=(uint8_t)(v>>1);
  c.p=(uint8_t)((c.p&~1u)|(v&1u)); jb29_nz(&c,lo);
  if(!jb29_write(b,0x209e,lo)) { return false; } c.pc+=2; n=6; break;
 case 0xcc61: if(!(c.p&1u)) return false; c.pc=0xcc7d; n=4; break;
 case 0xcc7d: case 0xcc88: c.a=c.y; jb29_nz(&c,c.a); ++c.pc; n=2; break;
 case 0xcc7e: case 0xcc89: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
 case 0xcc7f:
  if(!jb29_read(b,0x20be,&v)) { return false; } jr150_add(&c,v); c.pc+=2; n=4; break;
 case 0xcc81: c.x=c.a; jb29_nz(&c,c.x); ++c.pc; n=2; break;
 case 0xcc82: case 0xcc8d:
  if(!jb29_read(b,c.pc==0xcc82?0x20bf:0x2015,&c.a)) return false;
  jb29_nz(&c,c.a); c.pc+=2; n=4; break;
 case 0xcc84: case 0xcc8a:
  jr150_add(&c,c.pc==0xcc84?0:8); c.pc+=2; n=2; break;
 case 0xcc86: if(!jb29_write(b,0x2015,c.a)) return false; c.pc+=2; n=4; break;
 case 0xcc8c: c.y=c.a; jb29_nz(&c,c.y); ++c.pc; n=2; break;
 case 0xcc8f:
  if(!jr149_pop(b,&c,&lo) || !jr149_pop(b,&c,&hi) || lo!=0x50 || hi!=0xcd) return false;
  c.pc=0xcd51; n=7; break;
 case 0xcd51:
  if(!jb29_read(b,0x209b,&v)) return false;
  if(v&1u) { c.pc=0xcd54; n=6; }
  else { c.pc=0xcd68; n=8; } break;
 case 0xcd54: case 0xcd57: case 0xcd5a: case 0xcd5c:
 case 0xcd5e: case 0xcd61: case 0xcd63: case 0xcd64: case 0xcd66:
  /* The selected source address is patched into the ORA operand. */
  if(c.sp!=0xedu || !jb29_code(b,0xcd54,(const uint8_t[]){0x8e,0x5f,0xcd,0x8d,0x60,0xcd,
      0xa2,7,0xb5,0x82,0x1d},11) ||
   !jb29_code(b,0xcd61,(const uint8_t[]){0x95,0x82,0xca,0x10,0xf6,0x80,0x0d},7))
   return false;
  switch(c.pc) {
  case 0xcd54: case 0xcd57:
   if(!jb29_write(b,c.pc==0xcd54?0xcd5f:0xcd60,c.pc==0xcd54?c.x:c.a)) return false;
   c.pc+=3; n=5; break;
  case 0xcd5a: c.x=7; jb29_nz(&c,c.x); c.pc+=2; n=2; break;
  case 0xcd5c:
   if(!jb29_read(b,0x2082u+c.x,&c.a)) return false;
   jb29_nz(&c,c.a); c.pc+=2; n=4; break;
  case 0xcd5e: {
   if(!jb29_read(b,0xcd5f,&lo) || !jb29_read(b,0xcd60,&hi)) return false;
   unsigned src=(lo|((unsigned)hi<<8))+c.x;
   if(src<0x2000u || src>0xdfffu || !jb29_read(b,(uint16_t)src,&v)) return false;
   c.a|=v; jb29_nz(&c,c.a); c.pc+=3; n=5; break;
  }
  case 0xcd61:
   if(!jb29_write(b,0x2082u+c.x,c.a)) return false;
   c.pc+=2; n=4; break;
  case 0xcd63: --c.x; jb29_nz(&c,c.x); ++c.pc; n=2; break;
  case 0xcd64: if(c.p&0x80u) { c.pc=0xcd66; n=2; }
   else { c.pc=0xcd5c; n=4; } break;
  case 0xcd66: c.pc=0xcd75; n=4; break;
  default: return false;
  } break;
 case 0xcd68: case 0xcd6b:
  if(!jb29_write(b,c.pc==0xcd68?0xcd6f:0xcd70,c.pc==0xcd68?c.x:c.a)) return false;
  c.pc+=3; n=5; break;
 default: return false;
 }
 *cpu=c; *cycles=n; return true;
}
#endif
