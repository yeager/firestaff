#include "theron_v1_startup_bram_list.h"
#include "theron_v1_startup_bram_menu.h"
#include "theron_v1_startup_bram_render.h"
#include "theron_v1_startup_bram_select.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[8192],cd[262144],bram[2048],card[262144];
static bool card_loaded;
static bool rd_io(void *p,uint32_t a,uint8_t *v) { (void)p;(void)a;*v=0;return true; }
static unsigned vdc_writes;
static uint8_t vdc_reg[540],vdc_value[540];
static bool wr_io(void *p,uint32_t a,uint8_t v)
{ (void)p;(void)v;if (a>=0x1fe000u && a<=0x1fe003u) {
    assert(vdc_writes<540);vdc_reg[vdc_writes]=(uint8_t)(a&3u);
    vdc_value[vdc_writes++]=v;
 }return true; }
static void write_at(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(b,a,v)); }
static uint8_t read_at(TheronV1SceneColdMappedBus *b,uint16_t a)
{ uint8_t v;assert(theron_v1_scene_cold_bus_read(b,a,&v));return v; }
static void stack(unsigned off,uint16_t v)
{ ram[0x100u+((0xd0u+off+1u)&255u)]=v;ram[0x100u+((0xd0u+off+2u)&255u)]=v>>8; }
static void region(const char *track,bool jp)
{
 memset(ram,0,sizeof ram); memset(cd,0,sizeof cd);
 FILE *f=fopen(track,"rb");assert(f && !fseek(f,0x1d1800,SEEK_SET));
 assert(fread(cd+24u*8192u,1,8192,f)==8192);fclose(f);
 uint32_t hash=2166136261u;
 for(unsigned i=0;i<8192;i++) hash=(hash^cd[24u*8192u+i])*16777619u;
 assert(hash==(jp ? 0x199afaa7u : 0xb0358083u));
 TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
  .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=bram,.backup_size=sizeof bram,
  .system_rom=card_loaded ? card : NULL,.rom_size=card_loaded ? sizeof card : 0,
  .read_other=rd_io,.write_other=wr_io};
 uint8_t mpr[]={0xff,0xf8,0x80,0x81,0xf7,0x83,0x84,0};
 TheronV1SceneColdHost h={.bound=true,.waiting=true,.cpu={.pc=0xe057,.sp=0xfd},
  .external_target=0xe057,.external_resume=0x4343,.external_sp=0xff};
 assert(theron_v1_scene_cold_bus_bind(&h.bus,&st,mpr,false));
 ram[0x1fe]=0x42;ram[0x1ff]=0x43;ram[0xf8]=1;
 uint16_t index=jp ? 0x4ebe : 0x5179;
 write_at(&h.bus,index,1);
 TheronV1BmPrefix prefix={0};
 assert(theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 prefix=(TheronV1BmPrefix){0};
 write_at(&h.bus,index,2);
 assert(!theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 write_at(&h.bus,index,1);
 uint8_t op=read_at(&h.bus,0x4367);
 write_at(&h.bus,0x4367,(uint8_t)(op^1));
 prefix=(TheronV1BmPrefix){0};
 assert(!theron_v1_syscard_bm_startup_prefix_begin(&prefix,&h,THERON_CPU_CLOCK_HIGH));
 write_at(&h.bus,0x4367,op);

 /* $4343 after an unsuccessful scan restores Y/X and tries the next
  * descriptor. The original JSR $42C7 frame also retains the stream word. */
 h.cpu=(TheronV1ColdCpu){.pc=0x4343,.sp=0xd0,.a=0};
 stack(3,0x42c9);stack(5,0x42b0);stack(7,0x401d);
 ram[0x1d1]=2;ram[0x1d2]=3;ram[0x1d3]=9;
 write_at(&h.bus,0x2000,0xf8);write_at(&h.bus,0x2001,0x12);
 unsigned cycles=0,n=0;
 while(h.cpu.pc!=0x4340 && n++<100) {
  assert(theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles) && cycles);
 }
 assert(h.cpu.pc==0x4340 && h.cpu.sp==0xd0 && h.cpu.x==2 && h.cpu.y==3);
 assert(read_at(&h.bus,index)==2 && read_at(&h.bus,0x2000)==4 &&
        read_at(&h.bus,0x2001)==0x13 && read_at(&h.bus,0x20fa)==4 &&
        read_at(&h.bus,0x20fb)==0x13 && read_at(&h.bus,0x20f8)==2);
 assert(!theron_v1_startup_bram_list_owns(0x4340));
 /* Success stops the scan, writes the count, restores the original index
  * and returns to the next source JSR. */
 h.cpu=(TheronV1ColdCpu){.pc=0x4343,.sp=0xd0,.a=1};
 ram[0x1d1]=2;ram[0x1d2]=3;ram[0x1d3]=9;
 n=0;
 while(h.cpu.pc!=0x42ca && n++<100)
  assert(theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x42ca && h.cpu.sp==0xd5 &&
        read_at(&h.bus,index)==9 && read_at(&h.bus,(uint16_t)(index+1))==2);
 /* $42CA initializes the menu and enters the first $43A5 call.
  * The stream word, outer return and saved X remain on the live stack. */
 n=0;
 while(h.cpu.pc!=0x4391 && n++<30)
  assert(theron_v1_startup_bram_menu_step(&h.bus,&h.cpu,&cycles) && cycles);
 uint16_t menu=jp ? 0x4ec1 : 0x517c;
 assert(h.cpu.pc==0x4391 && h.cpu.sp==0xd0 && h.cpu.a==8 && h.cpu.x==9);
 assert(read_at(&h.bus,menu)==0 && read_at(&h.bus,menu+1)==9 &&
        read_at(&h.bus,menu+2)==8 && read_at(&h.bus,menu+3)==9);
 assert(!theron_v1_startup_bram_menu_owns(&h.bus,0x4391));
 /* The complete original renderer emits 90 glyphs through live VDC writes
  * and returns from the menu initializer to $42CD. */
 vdc_writes=0;n=0;
 while(h.cpu.pc!=0x42cd && n++<30000)
  assert(theron_v1_startup_bram_render_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x42cd && h.cpu.sp==0xd5 && vdc_writes==540);
 assert(read_at(&h.bus,menu)==0 && read_at(&h.bus,menu+1)==9 &&
        read_at(&h.bus,menu+2)==18 && read_at(&h.bus,menu+3)==27 &&
        read_at(&h.bus,menu+4)==0);
 for (unsigned row=0;row<9;row++) for (unsigned col=0;col<10;col++) {
  unsigned i=(row*10u+col)*6u;
  unsigned y=9u+2u*row;
  unsigned dest=(y>>2)*256u+(y&3u)*64u+8u+col;
  unsigned text=(jp ? 0x505eu : 0x5319u)+row*12u+2u+col;
  uint8_t ch=read_at(&h.bus,(uint16_t)text);
  uint8_t glyph=(uint8_t)((ch-0x20u)*2u);
  unsigned font=(jp ? 0x4c13u : 0x4bdfu)+glyph;
  assert(vdc_reg[i]==0 && vdc_value[i]==0 &&
         vdc_reg[i+1]==2 && vdc_value[i+1]==(uint8_t)dest &&
         vdc_reg[i+2]==3 && vdc_value[i+2]==(uint8_t)(dest>>8) &&
         vdc_reg[i+3]==0 && vdc_value[i+3]==2 &&
         vdc_reg[i+4]==2 && vdc_value[i+4]==read_at(&h.bus,(uint16_t)font) &&
         vdc_reg[i+5]==3 && vdc_value[i+5]==read_at(&h.bus,(uint16_t)(font+1u)));
 }
 assert(!(h.cpu.p&4u));
 assert(!theron_v1_startup_bram_render_owns(0x42cd));
 /* The source initializes the menu cursor, then returns to the
  * caller at $42B1. No input or save load has occurred at this point. */
 n=0;
 while(h.cpu.pc!=0x42b1 && n++<20)
  assert(theron_v1_startup_bram_select_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x42b1 && h.cpu.sp==0xd7 && h.cpu.a==8 &&
        read_at(&h.bus,0x45c2)==8 && read_at(&h.bus,0x45c3)==0);
 /* Execute the real caller to BM_FREE. Its separately owned BIOS
  * service returns the free-byte count in $FC/$FD. Model that service
  * result from the authentic BRAM header for this caller-only test. */
 assert(theron_v1_startup_bram_space_step(&h.bus,&h.cpu,&cycles) && cycles==7 &&
        h.cpu.pc==0x4512 && h.cpu.sp==0xd5);
 assert(theron_v1_startup_bram_space_step(&h.bus,&h.cpu,&cycles) && cycles==7 &&
        h.cpu.pc==0xe04b && h.cpu.sp==0xd3);
 assert(!theron_v1_startup_bram_space_step(&h.bus,&h.cpu,&cycles));
 unsigned free_bytes=(unsigned)(bram[4]|(bram[5]<<8))-
     (unsigned)(bram[6]|(bram[7]<<8))-0x12u;
 assert(free_bytes==0x635u);
 write_at(&h.bus,0x20fc,(uint8_t)free_bytes);
 write_at(&h.bus,0x20fd,(uint8_t)(free_bytes>>8));
 h.cpu.sp+=2;h.cpu.pc=0x4515;
 n=0;
 while(h.cpu.pc!=0x42bc && n++<20)
  assert(theron_v1_startup_bram_space_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x42bc && h.cpu.sp==0xd7 && h.cpu.a==4);
 assert(theron_v1_startup_bram_space_step(&h.bus,&h.cpu,&cycles) &&
        h.cpu.pc==0x45dd && h.cpu.sp==0xd5);
 /* Source-owned message setup retains the real outer JSR and prepares
  * the first draw. The renderer at the target is deliberately separate. */
 uint8_t depth=read_at(&h.bus,0x475b);
 uint8_t ptrlo=read_at(&h.bus,0x476c),ptrhi=read_at(&h.bus,0x476d);
 n=0;
 uint16_t draw=jp ? 0x479d : 0x479e;
 while(h.cpu.pc!=draw && n++<100)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==draw && h.cpu.sp==0xd1 &&
        read_at(&h.bus,0x475b)==(uint8_t)(depth+1u) &&
        read_at(&h.bus,0x475c+2u*depth)==ptrlo &&
        read_at(&h.bus,0x475d+2u*depth)==ptrhi &&
        read_at(&h.bus,0x4768)==read_at(&h.bus,0x4648) &&
        read_at(&h.bus,0x4769)==read_at(&h.bus,0x4649) &&
        read_at(&h.bus,0x4748)==read_at(&h.bus,0x464a) &&
        read_at(&h.bus,0x4749)==read_at(&h.bus,0x464b) &&
        read_at(&h.bus,0x474c)==0x1e && read_at(&h.bus,0x4750)==2 &&
        read_at(&h.bus,0x21d2)==0x72 && read_at(&h.bus,0x21d3)==0x46);
 /* The first draw copies its live descriptor, then calls the regional
  * pointer helper. The next JSR is a separate renderer boundary. */
 assert(theron_v1_startup_bram_message_owns(&h.bus,&h.cpu));
 uint16_t source=(uint16_t)(read_at(&h.bus,0x4768) |
                           (read_at(&h.bus,0x4769)<<8));
 uint8_t y=jp ? 0 : h.cpu.y;
 uint8_t x=h.cpu.x;
 uint8_t low=read_at(&h.bus,(uint16_t)(source+(jp ? y : 0u)));
 uint8_t high=jp ? read_at(&h.bus,(uint16_t)(source+(uint8_t)(y+1u))) : 0;
 n=0;
 while(h.cpu.pc!=0x47d1 && n++<100)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x47d1 && h.cpu.sp==0xd1 &&
        read_at(&h.bus,0x474a)==read_at(&h.bus,0x4748) &&
        read_at(&h.bus,0x474b)==read_at(&h.bus,0x4749) &&
        read_at(&h.bus,0x20f8)==(jp ? high : low));
 if(jp) assert(read_at(&h.bus,0x20f9)==low && h.cpu.y==(uint8_t)(y+1u) && h.cpu.x==x);
 assert(theron_v1_startup_bram_message_owns(&h.bus,&h.cpu));
 /* The character check returns carry to the source caller, which checks
  * the terminator before handing off to the next renderer service. */
 n=0;
 uint16_t render=jp ? 0x495d : 0x4935;
 while(h.cpu.pc!=0x47dc && h.cpu.pc!=0x4673 && h.cpu.pc!=render && n++<100)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x47dc || h.cpu.pc==0x4673 || h.cpu.pc==render);
 if(h.cpu.pc==0x47dc) {
  n=0;
  while(h.cpu.pc!=0x47e1 && h.cpu.pc!=0x47cf &&
        h.cpu.pc!=(jp ? 0x48b3 : 0x488f) && n++<50)
   assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
  assert(h.cpu.pc==0x47e1 || h.cpu.pc==0x47cf ||
         h.cpu.pc==(jp ? 0x48b3 : 0x488f));
 }
 /* A mismatch returns carry set without advancing the pointer.
  * A match clears the state byte, advances the pointer and loops. */
 h.cpu=(TheronV1ColdCpu){.pc=0x47e1,.sp=0xd1};
 stack(1,0x4672);stack(3,0x45e7);stack(5,0x42be);stack(7,0x401d);
 write_at(&h.bus,0x20f8,0);write_at(&h.bus,0x20f9,0);
 write_at(&h.bus,0x2000,0xff);write_at(&h.bus,0x2001,0x12);
 n=0;
 while(h.cpu.pc!=0x47e4 && n++<30)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x47e4 && (h.cpu.p&1u) &&
        read_at(&h.bus,0x2000)==0xff && read_at(&h.bus,0x2001)==0x12);
 assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
        h.cpu.pc==0x47e6);
 h.cpu=(TheronV1ColdCpu){.pc=0x47e1,.sp=0xd1,.p=1};
 write_at(&h.bus,0x20f8,jp ? 0x4e : 0x02);
 write_at(&h.bus,0x20f9,0x81);
 n=0;
 while(h.cpu.pc!=0x47e4 && n++<60)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x47e4 && h.cpu.sp==0xd1 && !(h.cpu.p&1u) &&
        read_at(&h.bus,0x2000)==(jp ? 1 : 0) &&
        read_at(&h.bus,0x2001)==0x13 &&
        read_at(&h.bus,jp ? 0x4896 : 0x4872)==0);
 assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
        h.cpu.pc==0x47cf);
 /* The third check either loops on a match or passes its status
  * to the drawing caller. Both status paths retain the real draw frame. */
 h.cpu=(TheronV1ColdCpu){.pc=0x47e6,.sp=0xd1};
 stack(1,0x4672);stack(3,0x45e7);stack(5,0x42be);stack(7,0x401d);
 write_at(&h.bus,0x20f8,0);write_at(&h.bus,0x20f9,0);
 write_at(&h.bus,jp ? 0x4896 : 0x4872,0);
 n=0;
 while(h.cpu.pc!=0x4800 && n++<40)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x4800 && h.cpu.sp==0xd1);
 h.cpu=(TheronV1ColdCpu){.pc=0x47e6,.sp=0xd1};
 write_at(&h.bus,jp ? 0x4896 : 0x4872,1);
 write_at(&h.bus,0x4757,4);
 n=0;
 while(h.cpu.pc!=0x47f9 && n++<40)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x47f9 && h.cpu.sp==0xd0 &&
        read_at(&h.bus,0x21d1)==4 && read_at(&h.bus,0x4757)==10);
 /* Run the real regional delay and restore the caller's saved speed.
  * The next call saves four zero-page bytes before the nested renderer. */
 h.cpu.x=0x63;h.cpu.y=0x87;
 n=0;
 while(h.cpu.pc!=0x4800 && n++<30000)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x4800 && h.cpu.sp==0xd1 && h.cpu.a==4 &&
        h.cpu.x==0x63 && h.cpu.y==0x87 && read_at(&h.bus,0x4757)==4);
 write_at(&h.bus,0x2000,0x11);write_at(&h.bus,0x2001,0x22);
 write_at(&h.bus,0x2004,0x44);write_at(&h.bus,0x2005,0x55);
 n=0;
 while(h.cpu.pc!=(jp ? 0x499b : 0x4973) && n++<40)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==(jp ? 0x499b : 0x4973) && h.cpu.sp==0xc9 &&
        read_at(&h.bus,0x21cc)==0x55 && read_at(&h.bus,0x21cd)==0x44 &&
        read_at(&h.bus,0x21ce)==0x22 && read_at(&h.bus,0x21cf)==0x11);
 /* The original renderer checks the source range before saving the
  * pointer and calling its regional service. */
 write_at(&h.bus,0x476c,0x22);write_at(&h.bus,0x476d,0x13);
 write_at(&h.bus,0x474e,0x35);
 n=0;
 while(h.cpu.pc!=(jp ? 0x4a14 : 0x49d1) && n++<40)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==(jp ? 0x4a14 : 0x49d1) && h.cpu.sp==0xc5 &&
        read_at(&h.bus,0x21c8)==0x13 && read_at(&h.bus,0x21c9)==0x22 &&
        read_at(&h.bus,0x20ff)==0x35);
 /* Regional first renderer: JP clears four bytes through its live
  * pointer and advances it; US reaches its distinct nested service. */
 write_at(&h.bus,0x476a,0);write_at(&h.bus,0x476b,0x26);
 for(unsigned i=0;i<4;i++) write_at(&h.bus,(uint16_t)(0x2600+i),0xaa);
 n=0;
 while(h.cpu.pc!=(jp ? 0x4a37 : 0x49db) && n++<60)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==(jp ? 0x4a37 : 0x49db) && h.cpu.sp==0xc5);
 if(jp) {
  for(unsigned i=0;i<4;i++) assert(read_at(&h.bus,(uint16_t)(0x2600+i))==0);
  assert(read_at(&h.bus,0x20fa)==4 && read_at(&h.bus,0x20fb)==0x26);
  /* The zero-count branch leaves the indirect destination untouched. */
  h.cpu=(TheronV1ColdCpu){.pc=0x4a14,.sp=0xc5};
  write_at(&h.bus,0x20ff,0);write_at(&h.bus,0x2600,0xaa);
  n=0;
  while(h.cpu.pc!=0x4a37 && n++<20)
   assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
  assert(h.cpu.pc==0x4a37 && read_at(&h.bus,0x2600)==0xaa &&
         read_at(&h.bus,0x20fa)==0 && read_at(&h.bus,0x20fb)==0x26);
 }
 /* The regional call preserves its real nested frame. The JP
  * System Card trampoline reaches $F1E3; US draws the source tile. */
 if(jp) {
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
         cycles==7 && h.cpu.pc==0xe060 && h.cpu.sp==0xc3);
  if(card_loaded) {
   card[0x60]^=1;
   assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
   card[0x60]^=1;
  }
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
         cycles==4 && h.cpu.pc==0xf124);
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
         cycles==7 && h.cpu.pc==0xf1e3 && h.cpu.sp==0xc1);
  assert(read_at(&h.bus,0x21c2)==0x26 && read_at(&h.bus,0x21c3)==0xf1);
  if(card_loaded) {
   write_at(&h.bus,0x20f8,0x41);write_at(&h.bus,0x20f9,0x81);
   card[0x11e3]^=1;
   assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
   card[0x11e3]^=1;
   n=0;
   while(h.cpu.pc!=0xf127 && n++<300) {
    if(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles)) {
     fprintf(stderr,"bios rejected pc=%04x sp=%02x p=%02x\n",h.cpu.pc,h.cpu.sp,h.cpu.p);
     assert(0);
    }
   }
   assert(h.cpu.pc==0xf127 && h.cpu.sp==0xc3);
   if(!(h.cpu.p&1u)) {
    assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
           h.cpu.pc==0xf12c);
    uint8_t saved_mpr[8], saved_ram[sizeof ram];
    TheronV1ColdCpu render_entry=h.cpu;
    memcpy(saved_mpr,h.bus.mpr,sizeof saved_mpr);
    memcpy(saved_ram,ram,sizeof ram);
    for(unsigned mode=0;mode<2;mode++) {
     if(mode) {
      memcpy(ram,saved_ram,sizeof ram);memcpy(h.bus.mpr,saved_mpr,sizeof saved_mpr);
      h.cpu=render_entry;write_at(&h.bus,0x20ff,1);
     }
     uint8_t expected[32]={0};
     uint16_t destination=0;
     bool captured=false;
     n=0;
     while(h.cpu.pc!=0x4a3a && n++<3000) {
      if((!mode && h.cpu.pc==0xf1ba && h.cpu.y==0) ||
         (mode && h.cpu.pc==0xf1c5)) {
       uint16_t src=read_at(&h.bus,0x20ec)|((uint16_t)read_at(&h.bus,0x20ed)<<8);
       destination=read_at(&h.bus,0x20fa)|((uint16_t)read_at(&h.bus,0x20fb)<<8);
       if(!mode) {
        for(unsigned i=0;i<32;i++) expected[i]=read_at(&h.bus,(uint16_t)(src+i));
       } else for(unsigned i=0;i<6;i++) {
        uint8_t a=read_at(&h.bus,(uint16_t)(src+3*i));
        uint8_t b=read_at(&h.bus,(uint16_t)(src+3*i+1));
        uint8_t c=read_at(&h.bus,(uint16_t)(src+3*i+2));
        expected[4*i]=a;expected[4*i+1]=b&0xf0;
        expected[4*i+2]=(uint8_t)((b<<4)|(c>>4));
        expected[4*i+3]=(uint8_t)(c<<4);
       }
       captured=true;
      }
      if(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles)) {
       fprintf(stderr,"render rejected pc=%04x sp=%02x p=%02x\n",
               h.cpu.pc,h.cpu.sp,h.cpu.p);assert(0);
      }
     }
     assert(h.cpu.pc==0x4a3a && h.cpu.sp==0xc5 && h.cpu.a==0 &&
            captured && !memcmp(saved_mpr,h.bus.mpr,sizeof saved_mpr));
     for(unsigned i=0;i<32;i++)
      assert(read_at(&h.bus,(uint16_t)(destination+i))==expected[i]);
    }
    n=0;
    while(h.cpu.pc!=0x4a79 && n++<100)
     assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
    assert(h.cpu.pc==0x4a79 && h.cpu.sp==0xc3 && h.cpu.x==3 &&
           read_at(&h.bus,0x21c4)==0x43 && read_at(&h.bus,0x21c5)==0x4a);
   } else {
    assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
           h.cpu.pc==0xf129);
    assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
           h.cpu.pc==0xf12b);
    assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
           h.cpu.pc==0x4a3a && h.cpu.sp==0xc5);
   }
  }
 } else {
  uint8_t glyph[8];
  write_at(&h.bus,0x20f8,0x35);
  for(unsigned i=0;i<8;i++) glyph[i]=read_at(&h.bus,(uint16_t)(0x4e51+i));
  for(unsigned i=0;i<16;i++) write_at(&h.bus,(uint16_t)(0x2600+i),0xaa);
  h.cpu.x=0x63;h.cpu.y=0x87;
  n=0;
  while(h.cpu.pc!=0x49de && n++<1000)
   assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
  assert(h.cpu.pc==0x49de && h.cpu.sp==0xc5 && h.cpu.x==0x63 && h.cpu.y==0x87);
  for(unsigned i=0;i<8;i++) {
   assert(read_at(&h.bus,(uint16_t)(0x2600+2*i))==glyph[i]);
   assert(read_at(&h.bus,(uint16_t)(0x2601+2*i))==0xaa);
  }
  n=0;
  while(h.cpu.pc!=0x4a19 && n++<80)
   assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
  assert(h.cpu.pc==0x4a19 && h.cpu.sp==0xc3 && h.cpu.x==3 &&
         read_at(&h.bus,0x21c4)==0xe3 && read_at(&h.bus,0x21c5)==0x49 &&
         read_at(&h.bus,0x2006)==0x22 && read_at(&h.bus,0x2007)==0x13 &&
         read_at(&h.bus,0x2004)==0x20 && read_at(&h.bus,0x2005)==0x26 &&
         read_at(&h.bus,0x2014)==0x11 && read_at(&h.bus,0x2015)==0x10 &&
         read_at(&h.bus,0x2016)==1 && read_at(&h.bus,0x2017)==0);
  n=0;
  while(h.cpu.pc!=0x4a4d && n++<30) {
   if(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles)) {
    fprintf(stderr,"US dispatch rejected pc=%04x sp=%02x\n",h.cpu.pc,h.cpu.sp);assert(0);
   }
  }
  assert(h.cpu.pc==0x4a4d && h.cpu.sp==0xc1 &&
         read_at(&h.bus,0x21c2)==0x28 && read_at(&h.bus,0x21c3)==0x4a);
 }
 /* The two regional callers enter the same nested copy loop. The
  * source bytes are read through the live pointers and the saved caller
  * frame survives every nested push and return. */
 write_at(&h.bus,0x476a,0);write_at(&h.bus,0x476b,0x27);
 write_at(&h.bus,0x2000,0);write_at(&h.bus,0x2001,0x27);
 write_at(&h.bus,0x2004,0);write_at(&h.bus,0x2005,0x28);
 write_at(&h.bus,0x2010,0xff);write_at(&h.bus,0x2011,0);
 for(unsigned i=0;i<4;i++) write_at(&h.bus,(uint16_t)(0x2014+i),0);
 for(unsigned i=0;i<16;i++) write_at(&h.bus,(uint16_t)(0x2700+i),(uint8_t)(0x31+i));
 for(unsigned i=0;i<64;i++) write_at(&h.bus,(uint16_t)(0x2800+i),0xaa);
 TheronV1ColdCpu copy_entry=h.cpu;
 uint8_t copy_ram[sizeof ram];memcpy(copy_ram,ram,sizeof ram);
 for(unsigned mode=0;mode<2;mode++) {
  if(mode) {
   h.cpu=copy_entry;memcpy(ram,copy_ram,sizeof ram);
   write_at(&h.bus,0x2010,0);write_at(&h.bus,0x2011,0xff);
  }
  bool checked=false;
  n=0;
  while(h.cpu.pc!=(jp ? 0x4aed : 0x4a88) && n++<100000) {
   if(!checked && h.cpu.pc==(jp ? 0x4a8f : 0x4a2a)) {
    uint16_t pc=h.cpu.pc;
    uint8_t op=read_at(&h.bus,pc);
    write_at(&h.bus,pc,(uint8_t)(op^1));
    assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
    write_at(&h.bus,pc,op);
    uint16_t stack_pc=(uint16_t)(0x2100u|(uint8_t)(h.cpu.sp+1u));
    uint8_t ret=read_at(&h.bus,stack_pc);
    write_at(&h.bus,stack_pc,(uint8_t)(ret^1));
    assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
    write_at(&h.bus,stack_pc,ret);checked=true;
   }
   if(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles)) {
    fprintf(stderr,"copy rejected pc=%04x sp=%02x p=%02x n=%u\n",
            h.cpu.pc,h.cpu.sp,h.cpu.p,n);assert(0);
   }
  }
  assert(h.cpu.pc==(jp ? 0x4aed : 0x4a88) && checked);
  for(unsigned i=0;i<64;i++) {
   uint8_t expected=(i&1u) || i>=16u ? 0xaa :
       mode ? (uint8_t)~(0x31u+i) : (uint8_t)(0x31u+i);
   assert(read_at(&h.bus,(uint16_t)(0x2800+i))==expected);
  }
  /* The following VDC transfer masks interrupts, writes 16 words,
   * advances the destination and restores the caller's saved byte. */
  write_at(&h.bus,0x2006,mode ? 0xf8 : 0x22);
  write_at(&h.bus,0x2007,0x13);
  vdc_writes=0;
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) &&
         cycles==2 && (h.cpu.p&4u));
  n=0;
  while(h.cpu.pc!=(jp ? 0x4a8a : 0x4a29) && n++<500) {
   if(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles)) {
    fprintf(stderr,"video rejected pc=%04x sp=%02x p=%02x\n",
            h.cpu.pc,h.cpu.sp,h.cpu.p);assert(0);
   }
  }
  assert(h.cpu.pc==(jp ? 0x4a8a : 0x4a29) && !(h.cpu.p&4u) &&
         vdc_writes==36 && read_at(&h.bus,0x2006)==(mode ? 0x08 : 0x32) &&
         read_at(&h.bus,0x2007)==(mode ? 0x14 : 0x13) &&
         read_at(&h.bus,0x2010)==(mode ? 0 : 0xff));
  assert(vdc_reg[0]==0 && vdc_value[0]==0 && vdc_reg[1]==2 &&
         vdc_value[1]==(mode ? 0xf8 : 0x22) && vdc_reg[2]==3 &&
         vdc_value[2]==0x13 && vdc_reg[3]==0 && vdc_value[3]==2);
  for(unsigned i=0;i<32;i++)
   assert(vdc_reg[4+i]==2+(i&1u) &&
          vdc_value[4+i]==read_at(&h.bus,(uint16_t)(0x2800+i)));
 }
 /* A completed character decrements the cursor, restores the prior
  * coordinates and saves them again through the alternate caller. */
 for(unsigned route=0;route<2;route++) {
  h.cpu=(TheronV1ColdCpu){.pc=jp ? 0x48b3 : 0x488f,.sp=0xd1};
  stack(1,route ? (jp ? 0x4852 : 0x4840) : (jp ? 0x482d : 0x482a));
  unsigned outer=route ? 3u : 1u;
  if(route) stack(3,0x47de);
  stack(outer+2u,0x4672);stack(outer+4u,0x45e7);
  stack(outer+6u,0x42be);stack(outer+8u,0x401d);
  write_at(&h.bus,0x4751,1);write_at(&h.bus,0x475b,2);
  write_at(&h.bus,0x475e,0x77);write_at(&h.bus,0x475f,0x88);
  write_at(&h.bus,0x476c,0x12);write_at(&h.bus,0x476d,0x34);
  bool checked=false;
  n=0;
  while(h.cpu.pc!=(jp ? 0x48d2 : 0x48ab) && n++<100) {
   if(!checked && h.cpu.pc==(jp ? 0x4b21 : 0x4abc)) {
    uint16_t pc=h.cpu.pc;
    uint8_t op=read_at(&h.bus,pc);write_at(&h.bus,pc,(uint8_t)(op^1));
    assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
    write_at(&h.bus,pc,op);
    uint16_t p=(uint16_t)(0x2100u|(uint8_t)(h.cpu.sp+1u));
    uint8_t ret=read_at(&h.bus,p);write_at(&h.bus,p,(uint8_t)(ret^1));
    assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
    write_at(&h.bus,p,ret);checked=true;
   }
   if(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles)) {
    fprintf(stderr,"save cursor rejected pc=%04x sp=%02x\n",h.cpu.pc,h.cpu.sp);
    assert(0);
   }
  }
  assert(checked && h.cpu.pc==(jp ? 0x48d2 : 0x48ab) && h.cpu.sp==0xcf &&
         read_at(&h.bus,0x4751)==0 && read_at(&h.bus,0x475b)==2 &&
         read_at(&h.bus,0x476c)==0x77 && read_at(&h.bus,0x476d)==0x88 &&
         read_at(&h.bus,0x475e)==0x77 && read_at(&h.bus,0x475f)==0x88);
 }
 /* At the exact upper limit the renderer returns carry set without
  * entering the service. The point wrapper restores all four bytes. */
 write_at(&h.bus,0x2000,0x11);write_at(&h.bus,0x2001,0x22);
 write_at(&h.bus,0x2004,0x44);write_at(&h.bus,0x2005,0x55);
 h.cpu=(TheronV1ColdCpu){.pc=0x4800,.sp=0xd1};
 stack(1,0x4672);stack(3,0x45e7);stack(5,0x42be);stack(7,0x401d);
 write_at(&h.bus,0x476c,0xc1);write_at(&h.bus,0x476d,0x7f);
 n=0;
 while(h.cpu.pc!=0x4803 && n++<80)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x4803 && h.cpu.sp==0xd1 && (h.cpu.p&1u) &&
        read_at(&h.bus,0x2000)==0x11 && read_at(&h.bus,0x2001)==0x22 &&
        read_at(&h.bus,0x2004)==0x44 && read_at(&h.bus,0x2005)==0x55);
 h.cpu=(TheronV1ColdCpu){.pc=0x47e6,.sp=0xd1};
 write_at(&h.bus,0x20f8,jp ? 0x50 : 0x03);write_at(&h.bus,0x20f9,0x81);
 write_at(&h.bus,0x2000,0x12);write_at(&h.bus,0x2001,0x34);
 n=0;
 while(h.cpu.pc!=0x47cf && n++<50)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==0x47cf && h.cpu.sp==0xd1 &&
        read_at(&h.bus,0x2000)==(jp ? 0x14 : 0x13) &&
        read_at(&h.bus,jp ? 0x4896 : 0x4872)==0xff);
 /* The second character check takes its distinct regional render call. */
 h.cpu=(TheronV1ColdCpu){.pc=0x47dc,.sp=0xd1};
 stack(1,0x4672);stack(3,0x45e7);stack(5,0x42be);stack(7,0x401d);
 write_at(&h.bus,0x20f8,jp ? 0x8f : 0x01);
 write_at(&h.bus,0x20f9,0x81);
 n=0;
 while(h.cpu.pc!=(jp ? 0x48b3 : 0x488f) && n++<50)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==(jp ? 0x48b3 : 0x488f) && h.cpu.sp==0xcd &&
        read_at(&h.bus,0x21ce)==(uint8_t)((jp ? 0x4850 : 0x483e)+2u));
 /* Source-defined exceptional character enters the nested render call
  * with the check and draw frames still on the stack. */
 h.cpu=(TheronV1ColdCpu){.pc=0x47d1,.sp=0xd1};
 stack(1,0x4672);stack(3,0x45e7);stack(5,0x42be);stack(7,0x401d);
 write_at(&h.bus,0x20f8,jp ? 0x4f : 0x04);
 write_at(&h.bus,0x20f9,0x81);
 n=0;
 while(h.cpu.pc!=render && n++<50)
  assert(theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles) && cycles);
 assert(h.cpu.pc==render && h.cpu.sp==0xcd &&
        read_at(&h.bus,0x21ce)==(uint8_t)((jp ? 0x4865 : 0x484d)+2u));
 h.cpu=(TheronV1ColdCpu){.pc=draw,.sp=0xd1};
 stack(1,0x4672);stack(3,0x45e7);stack(5,0x42be);stack(7,0x401d);
 op=read_at(&h.bus,draw);
 write_at(&h.bus,draw,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
 write_at(&h.bus,draw,op);
 write_at(&h.bus,0x21d4,0);
 assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
 h.cpu=(TheronV1ColdCpu){.pc=0x45dd,.sp=0xd5};
 stack(5,0x42be);stack(7,0x401d);
 op=read_at(&h.bus,0x45e1);write_at(&h.bus,0x45e1,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_message_step(&h.bus,&h.cpu,&cycles));
 write_at(&h.bus,0x45e1,op);
 /* Boundary values on either side of the source comparison. */
 for(unsigned low=0x9a;low<=0x9b;low++) {
  h.cpu=(TheronV1ColdCpu){.pc=0x4515,.sp=0xd5};
  stack(5,0x42b3);stack(7,0x401d);
  write_at(&h.bus,0x20fc,(uint8_t)low);write_at(&h.bus,0x20fd,1);
  n=0;
  while(h.cpu.pc!=0x42bc && h.cpu.pc!=0x42b6 && n++<20)
   assert(theron_v1_startup_bram_space_step(&h.bus,&h.cpu,&cycles) && cycles);
  assert(h.cpu.pc==(low==0x9a ? 0x42b6 : 0x42bc));
 }
 h.cpu=(TheronV1ColdCpu){.pc=0x42b1,.sp=0xd7};
 stack(7,0x401d);
 op=read_at(&h.bus,0x4513);write_at(&h.bus,0x4513,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_space_step(&h.bus,&h.cpu,&cycles));
 write_at(&h.bus,0x4513,op);
 h.cpu=(TheronV1ColdCpu){.pc=0x42cd,.sp=0xd5};
 op=read_at(&h.bus,0x426b);
 write_at(&h.bus,0x426b,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_select_step(&h.bus,&h.cpu,&cycles));
 write_at(&h.bus,0x426b,op);
 h.cpu=(TheronV1ColdCpu){.pc=0x4391,.sp=0xd0};
 op=read_at(&h.bus,0x4391);
 write_at(&h.bus,0x4391,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_render_step(&h.bus,&h.cpu,&cycles));
 write_at(&h.bus,0x4391,op);
 h.cpu=(TheronV1ColdCpu){.pc=0x42ca,.sp=0xd5};
 op=read_at(&h.bus,0x437b);
 write_at(&h.bus,0x437b,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_menu_step(&h.bus,&h.cpu,&cycles));
 write_at(&h.bus,0x437b,op);
 h.cpu=(TheronV1ColdCpu){.pc=0x4343,.sp=0xd0,.a=1};
 write_at(&h.bus,0x21d4,0);
 assert(!theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles));
 stack(3,0x42c9);
 op=read_at(&h.bus,0x4344);write_at(&h.bus,0x4344,(uint8_t)(op^1));
 assert(!theron_v1_startup_bram_list_step(&h.bus,&h.cpu,&cycles));
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_STARTUP_TRACK_JP");
 const char *us=getenv("FIRESTAFF_THERON_STARTUP_TRACK_US");
 const char *bp=getenv("FIRESTAFF_THERON_BRAM_US");
 if (!jp || !us || !bp) return 77;
 FILE *f=fopen(bp,"rb");assert(f && fread(bram,1,2048,f)==2048 && fgetc(f)==EOF);fclose(f);
 uint32_t hash=2166136261u;for(unsigned i=0;i<2048;i++) hash=(hash^bram[i])*16777619u;
 assert(hash==0xbc90dd08u);
 const char *cp=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
 if(cp) {
  f=fopen(cp,"rb");uint8_t header[512];
  assert(f && fread(header,1,sizeof header,f)==sizeof header &&
         fread(card,1,sizeof card,f)==sizeof card && fgetc(f)==EOF);
  fclose(f);
  hash=2166136261u;
  for(unsigned i=0;i<sizeof card;i++) hash=(hash^card[i])*16777619u;
  assert(hash==0xc145fdafu);card_loaded=true;
 }
 region(jp,true);region(us,false);
 puts("Original JP/US startup directory list and regional BM prefix passed");return 0;
}
