#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_startup_nested_glyph.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_jp_bios_glyph.h"
#include "asset_status_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CK(q) do {if(!(q)) {fprintf(stderr,"line %d pc=%04x sp=%02x: %s\n",__LINE__,cpu.pc,cpu.sp,#q);return 1;}}while(0)
static void word(uint8_t *r,unsigned p,unsigned v)
{r[p&8191]=v; r[(p+1)&8191]=v>>8;}
int main(void)
{
 TheronV1ColdCpu cpu={0};const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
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
 TheronV1JpFontAsset font={0};
 CK(theron_v1_jp_font_asset_bind(&font,card+512+0x10000,THERON_V1_JP_FONT_BYTES));
 CK(theron_v1_jp_font_asset_bind_small(&font,card+512+0x30000,THERON_V1_JP_SMALL_FONT_BYTES));
 uint8_t ram[8192]={0},backup[2048]={0};
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x74,0x71,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus={0};
 CK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));bus.jp_font=&font;
 const uint8_t frame[]={0x77,0x45,0x10,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t outer[]={0x77,0x45,0x19,0xc8,0x77,0x45,0x21,0x46,0x6a,0x0b,0xce,
  0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,4,0x42,0x3f,0x40};
 const uint8_t pairs[][2]={{0x81,0x40},{0x82,0x41},{0x83,0x61},{0x88,0x9f},{0x93,0xfa}};
 for(unsigned mode=0;mode<2;mode++) for(unsigned j=0;j<sizeof pairs/sizeof pairs[0];j++) {
  unsigned sp=mode?0xdd:0xdf;
  memset(ram,0,sizeof ram);memcpy(bus.mpr,mpr,8);memcpy(ram+0x1e8,mode?outer:frame,sizeof frame);
  if(mode) ram[0x1e6]=6;
  word(ram,0x100u+sp+1,0x5e54);ram[0x1e4-(mode?2:0)]=0x69;
  ram[0x1e5-(mode?2:0)]=0x70;word(ram,0x100u+sp-2,0xa4aa);
  ram[0x100u+sp]=0x53;word(ram,1,(mode?0xc847:0xc76d));word(ram,3,0x5e3d);
  word(ram,0x100u+sp-4,0xa199);
  ram[0]=0x68;ram[0xf8]=pairs[j][1];ram[0xf9]=pairs[j][0];
  ram[0xfa]=0x54;ram[0xfb]=0x2f;ram[0xff]=1;
  cpu=(TheronV1ColdCpu){.pc=0xe060,.sp=sp-5,.a=0x2f,.x=pairs[j][0],.y=8,.p=0x84};
  unsigned cycles;
  ram[0x100u+sp-4]^=1;
  CK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
  ram[0x100u+sp-4]^=1;
  bus.mpr[4]^=1;
  CK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
  bus.mpr[4]^=1;
  cd[9*8192+0x197]^=1;
  CK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
  cd[9*8192+0x197]^=1;
  unsigned small_seen=0;
  for(unsigned steps=0;cpu.pc!=0xa19a;steps++) {
   TheronV1ColdCpu before=cpu;
   if(before.pc==0xf2cc) {
    ++small_seen;
    CK(bus.mpr[2]==0x68 && bus.mpr[5]<0x20 && ram[0xfa]==0x54 && ram[0xfb]==0x2f);
    ram[0x100u|((cpu.sp+1u)&255u)]^=1;
    CK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u|((cpu.sp+1u)&255u)]^=1;
    ram[0xfa]^=1;
    CK(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0xfa]^=1;
   }
   if(steps>=2000 || theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
    fprintf(stderr,"stop pc=%04x sp=%02x p=%02x mpr=%02x,%02x,%02x,%02x,%02x,%02x saved=%02x,%02x fc=%02x\n",
     before.pc,before.sp,before.p,bus.mpr[2],bus.mpr[3],bus.mpr[4],bus.mpr[5],bus.mpr[6],bus.mpr[7],ram[0x2ba],ram[0x2bb],ram[0xfc]);return 1;
   }
  }
  CK(small_seen==1);
  CK(cpu.sp==(uint8_t)(sp-3) && bus.mpr[5]==0x71 && bus.mpr[6]==0x6b);
  uint16_t ordinal;
  CK(theron_v1_jp_font_ordinal(pairs[j][0],pairs[j][1],&ordinal));
  CK((unsigned)(ram[0xf8]|((unsigned)ram[0xf9]<<8))==ordinal);
  const uint8_t *packed=card+512+0x30000u+(unsigned)ordinal*18u;
  uint8_t expected[32]={0};
  /* BIOS $F2CC reads three bytes and writes four for each of
   * six groups; $F2F7 clears the final eight bytes. */
  for(unsigned k=0;k<6;k++) {
   uint8_t a=packed[k*3],b=packed[k*3+1],c=packed[k*3+2];
   expected[k*4]=a; expected[k*4+1]=b&0xf0u;
   expected[k*4+2]=(uint8_t)((b<<4)|(c>>4));
   expected[k*4+3]=(uint8_t)(c<<4);
  }
  CK(!memcmp(ram+0xf54,expected,32));
 }
 free(card);free(cd);return 0;
}
