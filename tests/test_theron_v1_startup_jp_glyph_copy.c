#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_startup_jp_normalize.h"
#include "theron_v1_startup_jp_glyph_copy.h"
#include "theron_v1_startup_jp_tile_vdc.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_jp_bios_glyph.h"
#include "asset_status_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(q) do {if(!(q)) {fprintf(stderr,"line %d pc=%04x sp=%02x: %s\n",__LINE__,cpu.pc,cpu.sp,#q);return 1;}}while(0)
static void word(uint8_t *r,unsigned p,unsigned v)
{r[p&8191]=v; r[(p+1)&8191]=v>>8;}
static void flags(TheronV1ColdCpu *c,uint8_t v)
{c->p=(c->p&0x7d)|(v&0x80)|(v?0:2);}
static int oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *n)
{
 uint8_t op,l=0,h=0,v=0,w=0;uint16_t p=c->pc,a;
 #define RD(x,y) do {if(!theron_v1_scene_cold_bus_read(b,(x),&(y))) return 0;}while(0)
 #define WR(x,y) do {if(!theron_v1_scene_cold_bus_write(b,(x),(y))) return 0;}while(0)
 RD(p,op);++p;
 switch(op) {
 case 0x58:c->p&=~4u;*n=2;break;
 case 0x62:c->a=0;*n=2;break;
 case 0xc2:c->y=0;*n=2;break;
 case 0x82:c->x=0;*n=2;break;
 case 0xca:--c->x;flags(c,c->x);*n=2;break;
 case 0xe8:++c->x;flags(c,c->x);*n=2;break;
 case 0x3a:--c->a;flags(c,c->a);*n=2;break;
 case 0xb1:
  RD(p,l);++p;RD(0x2000u|l,v);RD(0x2000u|(uint8_t)(l+1u),h);
  RD((uint16_t)((v|((unsigned)h<<8))+c->y),c->a);flags(c,c->a);*n=7;break;
 case 0xa5: case 0xa6:
  RD(p,l);++p;RD(0x2000u|l,v);
  if(op==0xa5) c->a=v;else c->x=v;flags(c,v);*n=4;break;
 case 0x9d: case 0x5e: case 0x7e:
  RD(p,l);RD(p+1,h);p+=2;a=(l|((unsigned)h<<8))+c->x;
  if(op==0x9d) {WR(a,c->a);*n=5;}
  else {
   RD(a,v);w=(uint8_t)((v>>1)|(op==0x7e?(c->p&1u)<<7:0));
   c->p=(c->p&~1u)|(v&1u);WR(a,w);flags(c,w);*n=7;
  } break;
 case 0x20: {
  RD(p,l);RD(p+1,h);uint16_t raw=p+1;
  WR(0x2100u|c->sp,(uint8_t)(raw>>8));--c->sp;
  WR(0x2100u|c->sp,(uint8_t)raw);--c->sp;
  p=l|((unsigned)h<<8);*n=7;break;
 }
 case 0xc8:++c->y;flags(c,c->y);*n=2;break;
 case 0x0a:v=c->a;c->a<<=1;c->p=(c->p&~1u)|(v>>7);flags(c,c->a);*n=2;break;
 case 0xa9: case 0xa2: case 0xa0: case 0x29: case 0xc0: case 0xe0:
  RD(p,l);++p;*n=2;
  if(op==0xa9) {c->a=l;flags(c,l);}
  if(op==0xa2) {c->x=l;flags(c,l);}
  if(op==0xa0) {c->y=l;flags(c,l);}
  if(op==0x29) {c->a&=l;flags(c,c->a);}
  if(op==0xe0) {c->p=(c->p&~1u)|(c->x>=l);flags(c,(uint8_t)(c->x-l));}
  if(op==0xc0) {c->p=(c->p&~1u)|(c->y>=l);flags(c,(uint8_t)(c->y-l));}
  break;
 case 0x85: case 0x84: case 0xc6:
  RD(p,l);++p;a=0x2000u+l;*n=4;
  if(op==0xc6) {RD(a,v);--v;WR(a,v);flags(c,v);*n=6;}
  else WR(a,op==0x85?c->a:c->y);
  break;
 case 0xad: case 0xbd: case 0x1d: case 0x1e: case 0x3e:
  RD(p,l);RD(p+1,h);p+=2;a=l|((uint16_t)h<<8);
  if(op!=0xad) a+=c->x;
  RD(a,v);*n=5;
  if(op==0xad || op==0xbd) {c->a=v;flags(c,v);}
  if(op==0x1d) {c->a|=v;flags(c,c->a);}
  if(op==0x1e || op==0x3e) {
   if(op==0x1e) {w=v<<1;c->p=(c->p&~1u)|(v>>7);}
   else {w=(v>>1)|((c->p&1u)<<7);c->p=(c->p&~1u)|(v&1u);}
   WR(a,w);flags(c,w);*n=7;
  }
  break;
 case 0xf0: case 0xd0: case 0x10: case 0x90: case 0xb0: case 0x80: {
  RD(p,l);++p;int take=op==0x80 || (op==0xf0 && (c->p&2)) ||
   (op==0xd0 && !(c->p&2)) || (op==0x10 && !(c->p&0x80)) ||
   (op==0x90 && !(c->p&1)) || (op==0xb0 && (c->p&1));
  if(take) p=(uint16_t)(p+(int8_t)l);
  *n=take?4:2;break;
 }
 default:fprintf(stderr,"oracle unknown %02x at %04x\n",op,c->pc);return 0;
 }
 c->pc=p;return 1;
 #undef RD
 #undef WR
}
int main(void)
{
 TheronV1ColdCpu cpu={0}; const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *cardpath=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
 if(!path || !cardpath) return 77;
 FILE *f=fopen(path,"rb");CK(f && !fseek(f,0,SEEK_END));long n=ftell(f);
 CK(n>0 && !fseek(f,0,SEEK_SET));uint8_t *raw=malloc(n),*cd=calloc(1,262144);
 CK(raw && cd && fread(raw,1,n,f)==(size_t)n);fclose(f);
 CK(theron_v1_track02_raw_bytes_match_md5(raw,n,THERON_TRACK02_MD5_JP_BIN));
 for(unsigned i=0;i<262144;i++){size_t u=0x81800u+i,q=u/2048*2352+16+u%2048;
  CK(q<(size_t)n);cd[i]=raw[q];}
 free(raw);
 f=fopen(cardpath,"rb");CK(f && !fseek(f,0,SEEK_END));n=ftell(f);
 CK(n==THERON_V1_JP_SYSTEM_CARD_SIZE && !fseek(f,0,SEEK_SET));
 uint8_t *card=malloc(n);char md5[33];CK(card && fread(card,1,n,f)==(size_t)n);fclose(f);
 CK(m12_bytes_md5_hex(card,n,md5) && !strcmp(md5,"ff1a674273fe3540ccef576376407d1d"));
 uint8_t ram[8192]={0},other[8192]={0},backup[2048]={0},backup2[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x74,0x71,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdBusStorage storage2={other,8192,cd,262144,backup2,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus={0},ref={0};
 const uint8_t frame[]={0x77,0x45,0x10,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t outer[]={0x77,0x45,0x19,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t pairs[][2]={{0x81,0x40},{0x82,0x41},{0x83,0x61},{0x88,0x9f},{0x93,0xfa}};
 TheronV1SceneJpBiosGlyphSource source={card,(size_t)n,0x4a424731};
 for(unsigned mode=0;mode<2;mode++) for(unsigned fixed=0;fixed<2;fixed++)
 for(unsigned j=0;j<sizeof pairs/sizeof pairs[0];j++) {
  unsigned sp=mode?0xdd:0xdf;
  memset(ram,0,sizeof ram);memcpy(ram+0x1e8,mode?outer:frame,sizeof frame);
  if(mode) ram[0x1e6]=6;
  word(ram,0x100u+sp+1,0x5e54);ram[0x1e4-(mode?2:0)]=0x69;
  ram[0x1e5-(mode?2:0)]=0x70;word(ram,0x100u+sp-2,0xa4aa);
  ram[0x100u+sp]=0x53;word(ram,1,(mode?0xc847:0xc76d));word(ram,3,0x5e3d);
  word(ram,0x100u+sp-4,0xa199);
  ram[0]=0x68;ram[8]=1;
  CK(theron_v1_scene_jp_bios_glyph(&source,pairs[j][0],pairs[j][1],0,ram+0xf54));
  cd[0x1e6f]=fixed;
  ram[0x9d]=(uint8_t)(fixed?j+1u:0u);
  memcpy(other,ram,sizeof ram);
  CK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
  CK(theron_v1_scene_cold_bus_bind(&ref,&storage2,mpr,false));
  cpu=(TheronV1ColdCpu){.pc=0xa19a,.sp=sp-3,.a=0x2f,.x=0x82,.y=8,.p=0x04};
  unsigned cycles,want;
  for(unsigned steps=0;cpu.pc!=0xa209;steps++) {
   CK(steps<20000);
   CK(gr_jp_normalize_step(&bus,&cpu,&cycles,sp));
  }
  memcpy(other,ram,sizeof ram);
  TheronV1ColdCpu expected=cpu;
  ram[0x100u+sp-2]^=1; CK(!gr_jp_glyph_copy_step(&bus,&cpu,&cycles,sp));
  ram[0x100u+sp-2]^=1;bus.mpr[4]^=1;CK(!gr_jp_glyph_copy_step(&bus,&cpu,&cycles,sp));bus.mpr[4]^=1;
  cd[9*8192+0x209]^=1;CK(!gr_jp_glyph_copy_step(&bus,&cpu,&cycles,sp));cd[9*8192+0x209]^=1;
  for(unsigned steps=0;cpu.pc!=0xa357;steps++) {
   CK(steps<20000);
   CK(oracle(&ref,&expected,&want));
   CK(gr_jp_glyph_copy_step(&bus,&cpu,&cycles,sp));
   CK(cycles==want && cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.a==expected.a &&
      cpu.x==expected.x && cpu.y==expected.y && cpu.p==expected.p);
   CK(!memcmp(ram,other,sizeof ram));
  }
  CK(cpu.sp==(uint8_t)(sp-5u) && ram[(0x100u|((sp-4u)&255u))]==0x38 &&
     ram[(0x100u|((sp-3u)&255u))]==0xa2);
  /* The actual JSR above supplies $A238, a third tile caller. */
  CK(gr_jp_tile_call_frame(&bus,(uint8_t)sp));
  unsigned opindex=9*8192+0x236;
  cd[opindex]^=1; CK(!gr_jp_tile_call_frame(&bus,(uint8_t)sp)); cd[opindex]^=1;
  ram[0x100u+sp-4]^=1; CK(!gr_jp_tile_call_frame(&bus,(uint8_t)sp));
  ram[0x100u+sp-4]^=1;
  for(unsigned steps=0;cpu.pc!=0xa37b;steps++) {
   CK(steps<32 && gr_jp_compact_tile_setup_step(&bus,&cpu,&cycles,(uint8_t)sp));
  }
  CK(gr_jp_tile_vdc_frame(&bus,&cpu,(uint8_t)sp) && gr_jp_tile_vdc_code(&bus));
  CK(cpu.p&4u);
 }
 free(card);free(cd);return 0;
}
