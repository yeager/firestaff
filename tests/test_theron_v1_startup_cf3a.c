#include "theron_v1_startup_low_us_bat_loop.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_low_us_bat_after.h"
#include "theron_v1_startup_cf3a.h"
#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_selected_rect_address.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static uint8_t test_mapped_read(void *ctx,uint16_t addr)
{
 uint8_t v=0;
 (void)theron_v1_scene_cold_bus_read(ctx,addr,&v);
 return v;
}
static void test_mapped_write(void *ctx,uint16_t addr,uint8_t v)
{ (void)theron_v1_scene_cold_bus_write(ctx,addr,v); }
static void w(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v; ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8); }
static bool test_device_write(void *ctx,uint32_t physical,uint8_t value)
{ (void)ctx; (void)physical; (void)value; return true; }
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0}; TheronV1SceneColdMappedBus bus;
 C(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 C(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<6u*8192u;i++) {
  size_t o=base+i, physical=o/2048u*2352u+16u+o%2048u;
  C(physical<(size_t)len); cd[i]=raw[physical];
 }
 cd[0x36]=jp?0x4a:0x50; /* Live region marker in the mapped RAM image. */
 uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 C(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 if(!jp) {
  bus.mpr[6]=0x6a; cd[0x36]=0x50; ram[0]=0x68;
  const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  memcpy(ram+0x1ef,outer,sizeof outer); ram[0x1ed]=0xfb; ram[0x1ee]=0xda;
  TheronV1ColdCpu lc={.pc=0xdb15,.sp=0xee,.p=0};
  unsigned lc_n=0, lc_steps=0;
  unsigned ca=2u*8192u+0x1b15u;
  cd[ca]^=1; C(!lub_loop_step(&bus,&lc,&lc_n)); cd[ca]^=1;
  ram[0x1f6]^=1; C(!lub_loop_step(&bus,&lc,&lc_n)); ram[0x1f6]^=1;
  C(lub_loop_step(&bus,&lc,&lc_n) && lc_n==7 &&
    lc.pc==0x45e3 && lc.sp==0xec && ram[0x1ed]==0x17 && ram[0x1ee]==0xdb);
  {
   TheronV1StartupFarSource fs={0};
   C(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&fs));
   TheronV1HostCpuIrqBus fio={.context=&bus,.read=test_mapped_read,
       .peek=test_mapped_read,.write=test_mapped_write};
   for(unsigned k=0;k<3;k++) {
    uint16_t call=k==0?0xdb15u:k==1?0xdb38u:0xdb3fu;
    uint16_t ret=(uint16_t)(call+4u);
    bus.mpr[6]=0x6a;
    ram[0x1ed]=0xfb; ram[0x1ee]=0xda;
    TheronV1SystemIrq1Cpu fc={.core={call,0,0xee},.a=0x44,.x=0x18,.y=0x27};
    TheronV1StartupFarEntry fe={0};
    ram[0x1f6]^=1;
    C(theron_v1_startup_far_entry_step(&fs,&fe,&fc,bus.mpr,&fio)==THERON_START_FAR_INVALID);
    ram[0x1f6]^=1;
    unsigned count=0; TheronV1StartupFarResult fr;
    do {
     fr=theron_v1_startup_far_entry_step(&fs,&fe,&fc,bus.mpr,&fio);
     if(fr==THERON_START_FAR_INVALID) fprintf(stderr,"bad call=%04x pc=%04x sp=%02x p=%02x a=%02x mpr6=%02x n=%u\n",call,fc.core.pc,fc.core.sp,fc.core.p,fc.a,bus.mpr[6],count); C(fr!=THERON_START_FAR_INVALID); ++count;
    } while(fr==THERON_START_FAR_STEP && count<64);
    C(fr==THERON_START_FAR_CALLEE && fc.core.pc==(k==2?0xd13fu:0x4a99u) &&
      fc.core.sp==0xe9 && bus.mpr[6]==(k==2?0x6c:0x6a) &&
      ram[0x1ea]==0x27 && ram[0x1eb]==0x46 && ram[0x1ec]==0x6a &&
      ram[0x1ed]==(uint8_t)ret && ram[0x1ee]==(uint8_t)(ret>>8));
    /* Model only the target's RTS, then execute the authentic restore. */
    fc.core.pc=0x4628; fc.core.sp=0xeb;
    count=0; TheronV1StartupFarReturn rr;
    do {
     rr=theron_v1_startup_far_return_step(&fs,0x6a,&fc,bus.mpr,&fio);
     C(rr!=THERON_START_FRET_INVALID); ++count;
    } while(rr==THERON_START_FRET_STEP && count<8);
    C(rr==THERON_START_FRET_CALLER && fc.core.pc==ret+1u &&
      fc.core.sp==0xee && bus.mpr[6]==0x6a);
   }
  }
  bus.mpr[6]=0x6a; ram[0x1ed]=0x17; ram[0x1ee]=0xdb;
  /* The far gateway returns to $DB1A after consuming its inline operand. */
  lc.pc=0xdb1a; lc.sp=0xee; ram[0xbb]=1;
  while(lc.pc!=0xdb38 && lc_steps++<100)
   C(lub_loop_step(&bus,&lc,&lc_n) && lc_n);
  C(lc_steps<100 && lc.a==11 && lc.x==28);
  C(lub_loop_step(&bus,&lc,&lc_n) && lc.pc==0x45e3 &&
    lc.sp==0xec && ram[0x1ed]==0x3a && ram[0x1ee]==0xdb);
  lc.pc=0xdb3d; lc.sp=0xee;
  C(lub_loop_step(&bus,&lc,&lc_n) && lc.x==1 && lc.pc==0xdb3f);
  C(lub_loop_step(&bus,&lc,&lc_n) && lc.pc==0x45e3 &&
    ram[0x1ed]==0x41 && ram[0x1ee]==0xdb);
  lc=(TheronV1ColdCpu){.pc=0xdb44,.sp=0xee,.p=0};
  ram[0xb9]=0x20; ram[0xba]=1; lc_steps=0;
  while(lc.pc!=0xd6af && lc_steps++<16)
   C(lub_loop_step(&bus,&lc,&lc_n) && lc_n);
  C(lc_steps<16 && lc.pc==0xd6af && lc.sp==0xeb &&
    ram[0x1ee]==5 && ram[0x1ec]==0x57 && ram[0x1ed]==0xdb);
  lc=(TheronV1ColdCpu){.pc=0xdb44,.sp=0xee,.p=0};
  ram[0xb9]=0; lc_steps=0;
  while(lc.pc!=0xdb68 && lc_steps++<8)
   C(lub_loop_step(&bus,&lc,&lc_n) && lc_n);
  C(lc_steps==3 && lc.pc==0xdb68);
  memset(ram,0,8192); bus.mpr[6]=0x6d;
 }

 w(ram,0xef,1,jp?0x4577:0x457d);
 w(ram,0xef,3,jp?0x4621:0x4627); ram[0x1f4]=0x6a;
 w(ram,0xef,6,jp?0xcc0d:0xcc20); w(ram,0xef,8,jp?0x4577:0x457d);
 w(ram,0xef,10,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0xef,13,jp?0x4204:0x4207); w(ram,0xef,15,0x403f);
 TheronV1ColdCpu cpu={.pc=0xcf3a,.sp=0xef,.a=0x44,.x=0x18,.y=0x27,.p=0};
 unsigned n=0,steps=0,slot=jp?0xf3u:0xf4u;
 for(unsigned i=1;i<=16;i++) {
  unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
  C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp)); ram[a]^=1;
 }
 unsigned code=5u*8192u+0xf3au;
 for(unsigned i=0;i<34;i++) {
  cd[code+i]^=1; C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp)); cd[code+i]^=1;
 }
 ram[0xbb]=0xff;
 while(cpu.pc!=(jp?0x4578:0x457e) && steps++<12)
  C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n>0);
 C(steps<12 && cpu.sp==0xf1 && ram[0xd00u+slot]==0xff);
 cpu=(TheronV1ColdCpu){.pc=0xcf3a,.sp=0xef,.a=0x44,.x=0x18,.y=0x27,.p=0};
 ram[0xbb]=3; ram[0x3f]=0x42; ram[0xd00u+slot+1]=0x91; ram[0xd00u+slot+2]=0x62;
 steps=0;
 while(cpu.pc!=0xcf57 && steps++<16) {
  uint16_t at=cpu.pc;
  C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n>0);
  if(at==0xcf50) C(n==29 && cpu.sp==0xef && ram[0x36]==0x91 && ram[0x37]==0x62);
 }
 C(steps<16 && cpu.pc==0xcf57 && ram[0xd00u+slot]==3 &&
   ram[(jp?0x943u:0x944u)+3u]==0x42);
 C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp));
 /* Resume after the $CF57 far call, with the original inline-copy
  * return still on the stack. Exercise both CMP/BEQ outcomes. */
 cpu.pc=0xcf5c; cpu.sp=0xef; ram[0xbb]=2;
 ram[0xd00u+slot+6u]=3; steps=0;
 while(cpu.pc!=(jp?0x4578:0x457e) && steps++<8)
  C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n>0);
 C(steps<8 && cpu.sp==0xf1 && ram[0xbb]==3);
 cpu.pc=0xcf5c; cpu.sp=0xef; ram[0xbb]=2;
 ram[0xd00u+slot+6u]=4; steps=0;
 while(cpu.pc!=0xcf67 && steps++<8)
  C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n>0);
 C(steps<8 && cpu.a==5 && cpu.sp==0xef && ram[0xbb]==3);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==7 &&
   cpu.pc==(jp?0x5ba3:0x5ba5) && cpu.sp==0xed);
 ram[0x96fu+(jp?0u:1u)+cpu.x]=0x20;
 ram[0x1ee]^=1; C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp)); ram[0x1ee]^=1;
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==5 && cpu.a==0x25);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==5);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==7 &&
   cpu.pc==0xcf6a && cpu.sp==0xef && ram[0x96fu+(jp?0u:1u)+cpu.x]==0x25);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==7 &&
   cpu.pc==(jp?0x5d50:0x5d52) && cpu.sp==0xed);
 cpu.pc=0xcf5c; cd[code+34u]^=1;
 C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp)); cd[code+34u]^=1;
 /* $5D50/$5D52 target's nested $5B97/$5B99 JSR. The
  * preceding inline-copy return is supplied as a test-only frame. */
 bus.mpr[6]=0x6a;
 for(unsigned variant=0;variant<2;variant++) {
  uint16_t target=jp?0xd9fb:0xda0e;
  cpu=(TheronV1ColdCpu){.pc=(uint16_t)(target+16u),.sp=0xe6,.x=3,.p=0};
  w(ram,0xe6,1,jp?0x4577:0x457d);
  w(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6d;
  w(ram,0xe8,4,jp?0x5d54:0x5d56); w(ram,0xe8,6,0xcf6c);
  w(ram,0xe8,8,jp?0x4577:0x457d); w(ram,0xe8,10,jp?0x4621:0x4627);
  ram[0x1f4]=0x6a; w(ram,0xe8,13,jp?0xcc0d:0xcc20);
  w(ram,0xe8,15,jp?0x4577:0x457d); w(ram,0xe8,17,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; w(ram,0xe8,20,jp?0x4204:0x4207); w(ram,0xe8,22,0x403f);
  ram[0xdb]=variant?5:4;
  C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,jp) && n==7 &&
    cpu.pc==(jp?0x5b97:0x5b99) && cpu.sp==0xe4);
  ram[0x1e5]^=1; C(!theron_v1_startup_5d50_target_step(&bus,&cpu,&n,jp)); ram[0x1e5]^=1;
  steps=0;
  while(cpu.pc!=target+19u && steps++<12)
   C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,jp) && n>0);
  C(steps<12 && cpu.sp==0xe6 && cpu.y==4 &&
    cpu.a==(variant?4:1) && cpu.x==(variant?0:3));
  C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,jp) && n==4 &&
    ram[0xba]==(variant?4:1));
 }

 /* Selected scene $D84E/$D861 calls the same bit setter with a
  * different, fully retained gateway frame. */
 bus.mpr[6]=0x6a; bus.mpr[3]=0x74;
 cpu=(TheronV1ColdCpu){.pc=jp?0x5ba3:0x5ba5,.sp=0xf0,.a=0x81,.x=3,.y=0x55,.p=0x41};
 w(ram,0xf0,1,jp?0xd850:0xd863);
 w(ram,0xf0,3,jp?0x4577:0x457d); w(ram,0xf0,5,jp?0xcc94:0xcca7);
 w(ram,0xf0,7,jp?0x4577:0x457d); w(ram,0xf0,9,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; w(ram,0xf0,12,jp?0x4204:0x4207); w(ram,0xf0,14,0x403f);
 ram[(jp?0x96fu:0x970u)+3u]=0x42;
 for(unsigned i=1;i<=15;i++) {
  unsigned at=0x100u|(uint8_t)(cpu.sp+i); ram[at]^=1;
  C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp)); ram[at]^=1;
 }
 unsigned bit=(jp?0x5ba3u:0x5ba5u)&8191u;
 for(unsigned i=0;i<7;i++) {
  cpu.pc=(uint16_t)((jp?0x5ba3u:0x5ba5u)+(i<3u?0u:i<6u?3u:6u));
  cd[bit+i]^=1; C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp)); cd[bit+i]^=1;
 }
 cpu.pc=jp?0x5ba3:0x5ba5;
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==5 && cpu.a==0xc3 &&
   cpu.sp==0xf0 && cpu.p==0xc1);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==5 &&
   ram[(jp?0x96fu:0x970u)+3u]==0xc3);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==7 &&
   cpu.pc==(jp?0xd851:0xd864) && cpu.sp==0xf2 && cpu.y==0x55);
 /* Observed US selected occupied-slot path retains the $CCBA
  * JSR's $CCBC return, with the direct $CE6A bit-setter call. */
 if(!jp) {
  cpu=(TheronV1ColdCpu){.pc=0x5ba5,.sp=0xf0,.a=0x5b,.x=0,.y=8,.p=0};
  w(ram,0xf0,1,0xce6c); w(ram,0xf0,5,0xccbc);
  for(unsigned i=1;i<=15;i++) {
   unsigned at=0x100u|(uint8_t)(cpu.sp+i); ram[at]^=1;
   C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,false)); ram[at]^=1;
  }
  unsigned call=2u*8192u+0xccbau%8192u;
  cd[call]^=1; C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,false)); cd[call]^=1;
  C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,false) && n==5);
  C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,false) && n==5);
  C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,false) && n==7 &&
    cpu.pc==0xce6d && cpu.sp==0xf2 && cpu.y==8);
 }
 /* The same selected far frame under the direct empty-slot JSR. */
 cpu=(TheronV1ColdCpu){.pc=jp?0x5ba3:0x5ba5,.sp=0xf0,.a=0x5b,.x=3,.y=8,.p=0};
 w(ram,0xf0,1,jp?0xce59:0xce6c);
 for(unsigned i=1;i<=15;i++) {
  unsigned at=0x100u|(uint8_t)(cpu.sp+i); ram[at]^=1;
  C(!theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp)); ram[at]^=1;
 }
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==5);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==5);
 C(theron_v1_startup_cf3a_step(&bus,&cpu,&n,jp) && n==7 &&
   cpu.pc==(jp?0xce5a:0xce6d) && cpu.sp==0xf2 && cpu.y==8);

 /* Direct US $CE6D JSR $DA0E, following the inline gateway.
  * The child retains $457D/$CE6F and the full selected frame. */
 if(!jp) {
  bus.mpr[5]=0x70; bus.mpr[6]=0x6a;
  cpu=(TheronV1ColdCpu){.pc=0xda1e,.sp=0xee,.a=0x5f,.x=0,.y=8,.p=1};
  const uint8_t frame[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
   0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  memcpy(ram+0x1ef,frame,sizeof frame);
  C(theron_v1_startup_5d50_direct_frame(&bus,cpu.sp,0,false));
  for(unsigned i=0;i<sizeof frame;i++) {
   ram[0x1ef+i]^=1;
   C(!theron_v1_startup_5d50_target_step(&bus,&cpu,&n,false));
   ram[0x1ef+i]^=1;
  }
  C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,false) && n==7 &&
    cpu.pc==0x5b99 && cpu.sp==0xec);
  steps=0;
  while(cpu.pc!=0xda21 && steps++<12)
   C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,false) && n>0);
  C(steps<12 && cpu.sp==0xee && cpu.y==1);
  C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,false) && n==4 &&
    cpu.pc==0xda23);
  ram[0xb9]=0x10; ram[0xbb]=0; ram[0x978]=1;
  steps=0;
  while(cpu.pc!=0xda35 && steps++<20)
   C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,false) && n>0);
  C(steps<20 && cpu.sp==0xee && cpu.a==1);
  unsigned call=2u*8192u+0xda35u%8192u;
  cd[call+3u]^=1; C(!theron_v1_startup_5d50_target_step(&bus,&cpu,&n,false));
  cd[call+3u]^=1;
  C(theron_v1_startup_5d50_target_step(&bus,&cpu,&n,false) && n==7 &&
    cpu.pc==0x45e3 && cpu.sp==0xec && ram[0x1ed]==0x37 && ram[0x1ee]==0xda);
 }
 if(!jp) {
  /* $D9CF uses the same $4E31 body with a different caller chain. */
  static const uint8_t bat[]={0x27,0x46,0x6a,0xd3,0xd9,0x7d,0x45,0xfb,0xda,
   0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  bus.mpr[2]=0x68; bus.mpr[5]=0x70; bus.mpr[6]=0x6a;
  memcpy(ram+0x1e6,bat,sizeof bat); ram[0]=0x68;
  cpu=(TheronV1ColdCpu){.pc=0x4e31,.sp=0xe5,.a=5,.x=3,.p=0};
  for(unsigned i=0;i<sizeof bat;i++) {
   ram[0x1e6+i]^=1; C(!theron_v1_startup_4e31_step(&bus,&cpu,&n)); ram[0x1e6+i]^=1;
  }
  steps=0;
  while(cpu.pc!=0x4e4e && steps++<30)
   C(theron_v1_startup_4e31_step(&bus,&cpu,&n) && n>0);
  C(steps<30 && cpu.sp==0xe5 && bus.mpr[6]==0x69);
  bus.mpr[6]=0x6a;
  memcpy(ram+0x1eb,bat+5,sizeof bat-5);
  cpu=(TheronV1ColdCpu){.pc=0xd9d4,.sp=0xea,.p=0};
  ram[0xbb]=0x42;
  C(lub_after_step(&bus,&cpu,&n) && n==4 && cpu.x==0x42 && cpu.pc==0xd9d6);
  C(lub_after_step(&bus,&cpu,&n) && n==7 && cpu.pc==0x457e && cpu.sp==0xec);
  /* $457E restores the inline stack transfer, then returns through $DAFB. */
  for(unsigned length=1;length<=12;length++) {
   bus.mpr[6]=0x6a; ram[0xd6]=0x30;
   ram[0x32f]=(uint8_t)length;
   for(unsigned i=0;i<32;i++) { ram[0x32e - i]=(uint8_t)(0x80u+i); ram[0xbbu - i]=0; }
   memcpy(ram+0x1eb,bat+5,sizeof bat-5);
   cpu=(TheronV1ColdCpu){.pc=0x457e,.sp=0xec,.a=0x5a,.x=0x61,.y=0x73,.p=0};
   ram[0x1ed]^=1;
   C(!theron_v1_native_game_command_reference_restore_step(&bus,&cpu,false,&n));
   ram[0x1ed]^=1;
   steps=0; unsigned clocks=0;
   while(cpu.pc!=0xdafc && steps++<30) {
    C(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,false,&n) && n>0);
    clocks+=n;
   }
   C(steps<30 && cpu.sp==0xee && ram[0xd6]==0x2fu-length && clocks>6u*length);
   for(unsigned i=0;i<length;i++) C(ram[0xbbu - i]==(uint8_t)(0x80u+i));
  }

  /* The restored caller branches or prepares the next inline far JSR. */
  for(unsigned variant=0;variant<4;variant++) {
   bus.mpr[2]=0x68; bus.mpr[5]=0x70; bus.mpr[6]=0x6a;
   static const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
     0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
   memcpy(ram+0x1ef,outer,sizeof outer); ram[0x1ed]=0xfb; ram[0x1ee]=0xda;
   ram[0xba]=variant?1:0; ram[0x9b7]=variant==2?0x80:0;
   ram[0x9bf]=0; ram[0x967]=variant==3?1:0;
   cpu=(TheronV1ColdCpu){.pc=0xdafc,.sp=0xee,.x=3,.p=0};
   for(unsigned j=0;j<sizeof outer;j++) {
    ram[0x1ef+j]^=1; C(!lub_dispatch_step(&bus,&cpu,&n)); ram[0x1ef+j]^=1;
   }
   steps=0; unsigned clocks=0;
   while(cpu.pc!=0xdb15 && cpu.pc!=0xdb44 && steps++<20) {
    C(lub_dispatch_step(&bus,&cpu,&n) && n>0); clocks+=n;
   }
   C(steps<20 && cpu.sp==0xee && clocks>0);
   if(!variant) C(cpu.pc==0xdb44);
   else C(cpu.pc==0xdb15 && cpu.a==0x37 && cpu.x==0x48 &&
          cpu.y==(variant==1?1:12));
  }
  const uint8_t frame[]={0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  for(unsigned variant=0;variant<2;variant++) {
   bus.mpr[2]=0x68; bus.mpr[5]=0x70; bus.mpr[6]=0x6a;
   memcpy(ram+0x1ea,frame,sizeof frame); ram[0]=0x68;
   cpu=(TheronV1ColdCpu){.pc=0x4e31,.sp=0xe9,.a=variant?0:5,.x=3,.p=0};
   for(unsigned i=0;i<sizeof frame;i++) {
    ram[0x1ea+i]^=1; C(!theron_v1_startup_4e31_step(&bus,&cpu,&n)); ram[0x1ea+i]^=1;
   }
   steps=0;
   while(cpu.pc!=0x4e44 && cpu.pc!=0x4e4e && steps++<30)
    C(theron_v1_startup_4e31_step(&bus,&cpu,&n) && n>0);
   C(steps<30 && cpu.pc==(variant?0x4e44:0x4e4e) &&
     cpu.sp==0xe9 && bus.mpr[6]==0x69 && ram[0x8a]==(variant?0:5) &&
     ram[0x8b]==3 && ram[7]==6);
  }
 }
 if(!jp) {
  const uint8_t frame[]={0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  for(unsigned variant=0;variant<3;variant++) {
   bus.mpr[2]=0x68; bus.mpr[5]=0x70; bus.mpr[6]=0x69;
   memcpy(ram+0x1ea,frame,sizeof frame); ram[0]=0x68;
   cpu=(TheronV1ColdCpu){.pc=variant?0x4e4e:0x4e44,.sp=0xe9,
       .y=variant==2?2:1,.p=0};
   steps=0;
   while(cpu.pc!=0xb9a3 && cpu.pc!=0x4e7a && steps++<30) {
    unsigned codeaddr=cpu.pc&8191u;
    cd[codeaddr]^=1; C(!theron_v1_startup_4e44_step(&bus,&cpu,&n)); cd[codeaddr]^=1;
    C(theron_v1_startup_4e44_step(&bus,&cpu,&n) && n>0);
   }
   C(steps<30);
   if(variant==2) C(cpu.pc==0x4e7a && cpu.sp==0xe9);
   else {
    C(cpu.pc==0xb9a3 && cpu.sp==0xe7 && bus.mpr[5]==0x70 &&
      ram[0x1e8]==(variant?0x54:0x46) && ram[0x1e9]==0x4e);
   }
  }
 }
 if(!jp) {
  /* Bank $70's bitmap source is separate from the bank $68 caller. */
  size_t base=0x82000u;
  for(unsigned i=0;i<8192;i++) {
   size_t o=base+8u*8192u+i, physical=o/2048u*2352u+16u+o%2048u;
   C(physical<(size_t)len); cd[8u*8192u+i]=raw[physical];
  }
  const uint8_t frame[]={0x46,0x4e,0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  bus.mpr[2]=0x68; bus.mpr[5]=0x70; bus.mpr[6]=0x69;
  memcpy(ram+0x1e8,frame,sizeof frame);
  cpu=(TheronV1ColdCpu){.pc=0xb9a3,.sp=0xe7,.p=0};
  TheronV1NativeLoadedTia tia={0};
  for(unsigned i=0;i<sizeof frame;i++) {
   ram[0x1e8+i]^=1; C(!theron_v1_startup_4e44_bitmap_owns(&bus,&cpu)); ram[0x1e8+i]^=1;
  }
  cd[8u*8192u+0x19a3]^=1;
  C(!theron_v1_startup_4e44_bitmap_begin(&tia,&bus,&cpu,3)); cd[8u*8192u+0x19a3]^=1;
  C(theron_v1_startup_4e44_bitmap_begin(&tia,&bus,&cpu,3) &&
    tia.active && tia.src==0x20a7 && tia.dst==0x2f09 && tia.len==21 &&
    tia.mode==3 && tia.left==51);
  cpu.pc=0xb9aa; tia.active=false;
  C(theron_v1_startup_4e44_bitmap_call(&bus,&cpu,&n) && n==7 &&
    cpu.pc==0x5983 && cpu.sp==0xe5 && ram[0x1e6]==0xac && ram[0x1e7]==0xb9);
 }
 if(!jp) {
  const uint8_t outer[]={0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  for(unsigned variant=0;variant<2;variant++) {
   bus.mpr[2]=0x68; bus.mpr[5]=0x70; bus.mpr[6]=0x69;
   memcpy(ram+0x1ea,outer,sizeof outer);
   w(ram,0xe5,1,0xb9ac); w(ram,0xe5,3,variant?0x4e54:0x4e46);
   cpu=(TheronV1ColdCpu){.pc=0x5983,.sp=0xe5,.p=0};
   steps=0;
   while(cpu.pc!=0xb9ad && steps++<40) {
    cd[0x1983]^=1; C(!theron_v1_startup_4e44_inline_step(&bus,&cpu,&n)); cd[0x1983]^=1;
    C(theron_v1_startup_4e44_inline_step(&bus,&cpu,&n) && n>0);
   }
   C(steps<40 && cpu.pc==0xb9ad && cpu.sp==0xe7 &&
     ram[1]==(variant?0x54:0x46) && ram[2]==0x4e && ram[3]==0xad && ram[4]==0xb9);
   steps=0;
   while(cpu.pc!=0xb946 && cpu.pc!=0xba08 && steps++<30) {
    cd[8u*8192u+0x19adu]^=1;
    C(!theron_v1_startup_4e44_body_step(&bus,&cpu,&n));
    cd[8u*8192u+0x19adu]^=1;
    C(theron_v1_startup_4e44_body_step(&bus,&cpu,&n) && n>0);
   }
   C(steps<30 && cpu.pc==0xb946 && cpu.sp==0xe5 &&
     ram[0x1e6]==0xc8 && ram[0x1e7]==0xb9 &&
     ram[0xba]==0 && ram[0xb9]==(variant?0x46:0x48) && ram[0xb8]==0x1d);
   steps=0;
   while(cpu.pc!=0xb9c9 && steps++<30) {
    cd[8u*8192u+0x1946u]^=1;
    C(!theron_v1_startup_4e44_rect_step(&bus,&cpu,&n));
    cd[8u*8192u+0x1946u]^=1;
    C(theron_v1_startup_4e44_rect_step(&bus,&cpu,&n) && n>0);
   }
   C(steps<30 && cpu.pc==0xb9c9 && cpu.sp==0xe7);
   ram[0xba]=variant?8:0; ram[0xbb]=variant?8:0;
   steps=0; unsigned transfers=0;
   while(cpu.pc!=0xb9dc && steps++<200) {
    if(cpu.pc==0xb97b || cpu.pc==0xb98f || cpu.pc==0xb9d5) {
     TheronV1NativeLoadedTia ti={0};
     C(theron_v1_startup_4e44_row_tii(&ti,&bus,&cpu,3) &&
       ti.active && ti.mode==3 && ti.len==2 && ti.left==51);
     uint8_t a,bv;
     C(theron_v1_scene_cold_bus_read(&bus,ti.src,&a) &&
       theron_v1_scene_cold_bus_read(&bus,ti.src+1u,&bv) &&
       theron_v1_scene_cold_bus_write(&bus,ti.dst,a) &&
       theron_v1_scene_cold_bus_write(&bus,ti.dst+1u,bv));
     cpu.pc+=7; ++transfers;
    } else {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_4e44_row_step(&bus,&cpu,&n)); cd[at]^=1;
     C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n) && n>0);
    }
   }
   C(steps<200 && cpu.pc==0xb9dc && cpu.sp==0xe7 && transfers==(variant?3u:2u));



  }
 }
 if(!jp) {
  TheronV1SelectedPixelSource pixel;
  C(theron_v1_selected_pixel_read(raw,(size_t)len,md5,&pixel));
  bus.storage.write_other=test_device_write;
  const uint8_t outer[]={0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
   0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
  for(unsigned variant=0;variant<2;variant++) {
   bus.mpr[2]=0x68; bus.mpr[5]=0x70; bus.mpr[6]=0x69;
   memcpy(ram+0x1ea,outer,sizeof outer);
   w(ram,0xe7,1,variant?0x4e54:0x4e46);
   ram[1]=variant?0x54:0x46; ram[2]=0x4e; ram[3]=0xad; ram[4]=0xb9;
   ram[0xb1]=2; ram[0xba]=1; ram[0xad]=1; ram[0xb9]=1; ram[0xb8]=1;
   cpu=(TheronV1ColdCpu){.pc=0xb9dc,.sp=0xe7,.p=0};
   C(theron_v1_startup_4e44_pixel_call(&bus,&cpu,&n) && n==8 &&
     cpu.pc==0xba24 && cpu.sp==0xe5);
   steps=0; unsigned copies=0;
   TheronV1SelectedBitmapSource bitmap;
   C(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,&bitmap));
   while(cpu.pc!=0xb9de && steps++<2000) {
    if(cpu.pc==0xba3f || cpu.pc==0xba48) {
     TheronV1NativeLoadedTia ti={0};
     C(theron_v1_selected_pixel_transfer_begin(&ti,&pixel,&bus,&cpu,3) && ti.active);
     cpu.pc+=7; ++copies;
    } else if(cpu.pc==0xba76 || cpu.pc==0xba7f) {
     TheronV1NativeLoadedTia ti={0};
     C(theron_v1_selected_bitmap_transfer_begin(&bitmap,&ti,&bus,&cpu,3) && ti.active);
     cpu.pc+=7; ++copies;
    } else if(cpu.pc>=0xba50 && cpu.pc<=0xba87)
     C(theron_v1_selected_bitmap_mask_step(&bitmap,&bus,&cpu,&n) && n>0);
    else C(theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&n) && n>0);
   }
   C(steps<2000 && cpu.pc==0xb9de && cpu.sp==0xe7 && copies>0);
   TheronV1SelectedRectAddressSource rect;
   C(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,&rect));
   steps=0; unsigned arithmetic=0,zeros=0;
   while(cpu.pc!=0x59a5 && steps++<2000) {
    C(theron_v1_selected_bitmap_tail_owns(&bitmap,&bus,&cpu));
    if(cpu.pc==0xba08) {
     TheronV1NativeLoadedTia ti={0};
     C(theron_v1_selected_bitmap_zero_begin(&bitmap,&ti,&bus,&cpu,3) &&
       ti.active && ti.mode==2 && ti.len==21);
     for(unsigned j=0;j<21;j++) {
      uint8_t v;
      C(theron_v1_scene_cold_bus_read(&bus,ti.src+j,&v) &&
        theron_v1_scene_cold_bus_write(&bus,ti.dst+j,v));
     }
     cpu.pc+=7; ++zeros;
    } else {
     if(cpu.pc==0xb92c || cpu.pc==0xb93a) ++arithmetic;
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_selected_bitmap_tail_step(&rect,&bitmap,&bus,&cpu,&n)); cd[at]^=1;
     C(theron_v1_selected_bitmap_tail_step(&rect,&bitmap,&bus,&cpu,&n) && n>0);
    }
   }
   C(steps<2000 && cpu.pc==0x59a5 && cpu.sp==0xe7 && (arithmetic || zeros));
   /* The saved $01/$02 is the previous pointer, which can be zero.
    * It is independent of the current inline descriptor pointer. */
   if(variant) { ram[0x1e8]=0; ram[0x1e9]=0; }
   steps=0; unsigned clocks=0;
   while(cpu.pc!=0x4e4c && cpu.pc!=0x4e5a && steps++<20) {
    unsigned at=0x19a5u+(cpu.pc-0x59a5u);
    cd[at]^=1; C(!theron_v1_startup_4e44_jump_step(&bus,&cpu,&n)); cd[at]^=1;
    ram[0x1ea]^=1; C(!theron_v1_startup_4e44_jump_step(&bus,&cpu,&n)); ram[0x1ea]^=1;
    C(theron_v1_startup_4e44_jump_step(&bus,&cpu,&n) && n>0); clocks+=n;
   }
   C(steps<20 && clocks==45 && cpu.pc==(variant?0x4e5a:0x4e4c) &&
     cpu.sp==0xe9 && ram[1]==(variant?0:0x46) &&
     ram[2]==(variant?0:0x4e) &&
     ram[3]==(variant?0x5a:0x4c) && ram[4]==0x4e);
   /* Continue with the restored zero pointer on the selected path. */
   steps=0; clocks=0;
   while(cpu.pc!=0x4628 && cpu.pc!=0x5983 && steps++<8) {
    C(theron_v1_startup_4e44_post_owns(&bus,&cpu));
    if(cpu.pc==0xbacd) {
     TheronV1NativeLoadedTia ti={0};
     cd[8u*8192u+0x1acdu]^=1;
     C(!theron_v1_startup_4e44_post_tii(&ti,&bus,&cpu,3));
     cd[8u*8192u+0x1acdu]^=1;
     C(theron_v1_startup_4e44_post_tii(&ti,&bus,&cpu,3) &&
       ti.active && ti.src==0x20a7 && ti.dst==0x2f09 && ti.len==21);
     for(unsigned j=0;j<21;j++) {
      uint8_t v;
      C(theron_v1_scene_cold_bus_read(&bus,ti.src+j,&v) &&
        theron_v1_scene_cold_bus_write(&bus,ti.dst+j,v));
     }
     cpu.pc+=7;
    } else {
     unsigned at=(cpu.pc>=0xa000u?8u*8192u:0u)+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_4e44_post_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1ea]^=1; C(!theron_v1_startup_4e44_post_step(&bus,&cpu,&n)); ram[0x1ea]^=1;
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n) && n>0); clocks+=n;
    }
   }
   C(steps<8 && clocks==(variant?20u:19u) &&
     cpu.pc==(variant?0x5983:0x4628) && cpu.sp==(variant?0xe5:0xeb));
   if(variant) C(ram[0x1e6]==0xd8 && ram[0x1e7]==0xba && ram[0xb7]==2);
   if(variant) {
    steps=0; clocks=0;
    while(cpu.pc!=0xbad9 && steps++<30) {
     unsigned at=cpu.pc&8191u;
     cd[at]^=1; C(!theron_v1_startup_4e44_inline_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1ea]^=1; C(!theron_v1_startup_4e44_inline_step(&bus,&cpu,&n)); ram[0x1ea]^=1;
     C(theron_v1_startup_4e44_inline_step(&bus,&cpu,&n) && n>0); clocks+=n;
    }
    C(steps<30 && cpu.pc==0xbad9 && cpu.sp==0xe7 &&
      ram[1]==0x5e && ram[2]==0x4e && ram[3]==0xd9 && ram[4]==0xba &&
      cpu.x==2 && cpu.y==0x14 && cpu.a==0x14);
   }
   if(variant) {
    /* Actual $BAD9 path from the inline helper, including both branch outcomes. */
    TheronV1ColdCpu entry=cpu;
    steps=0; clocks=0;
    while(cpu.pc!=0xb946 && steps++<30) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_bad9_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1ea]^=1; C(!theron_v1_startup_bad9_step(&bus,&cpu,&n)); ram[0x1ea]^=1;
     C(theron_v1_startup_bad9_step(&bus,&cpu,&n) && n>0); clocks+=n;
    }
    C(steps<30 && cpu.pc==0xb946 && cpu.sp==0xe4 && cpu.y==5 &&
      clocks==68 && ram[0x1e5]==0xf6 && ram[0x1e6]==0xba && ram[0x1e7]==5);
    steps=0; clocks=0;
    while(cpu.pc!=0xbaf7 && steps++<30) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_4e44_rect_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1e5]^=1; C(!theron_v1_startup_4e44_rect_step(&bus,&cpu,&n)); ram[0x1e5]^=1;
     ram[0x1e7]^=1; C(!theron_v1_startup_4e44_rect_step(&bus,&cpu,&n)); ram[0x1e7]^=1;
     C(theron_v1_startup_4e44_rect_step(&bus,&cpu,&n) && n>0); clocks+=n;
    }
    C(steps<30 && cpu.pc==0xbaf7 && cpu.sp==0xe6 &&
      ram[0x1e7]==5 && clocks==68);
    TheronV1ColdCpu record=cpu;
    ram[0xaf]=2; ram[0xb1]=1; ram[0xb0]=3;
    steps=0; clocks=0;
    while(cpu.pc!=0xbb42 && steps++<20) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_baf7_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1ea]^=1; C(!theron_v1_startup_baf7_step(&bus,&cpu,&n)); ram[0x1ea]^=1;
     C(theron_v1_startup_baf7_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(steps<20 && clocks==38 && cpu.sp==0xe4 && cpu.x==1 && cpu.y==3 &&
      ram[0xad]==2 && ram[0x1e5]==8 && ram[0x1e6]==0xbb);
    steps=0; clocks=0;
    while(cpu.pc!=0xb962 && steps++<8) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_bb42_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1e5]^=1; C(!theron_v1_startup_bb42_step(&bus,&cpu,&n)); ram[0x1e5]^=1;
     C(theron_v1_startup_bb42_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(steps==4 && clocks==19 && cpu.sp==0xe2 &&
      ram[0x1e3]==0x4a && ram[0x1e4]==0xbb &&
      ram[0xbb]==1 && ram[0xba]==3 && ram[0xb9]==2);
    steps=0; unsigned copies=0;
    while(cpu.pc!=0xbb4b && steps++<2000) {
     if(cpu.pc==0xb97b || cpu.pc==0xb98f) {
      TheronV1NativeLoadedTia ti={0};
      C(theron_v1_startup_4e44_row_tii(&ti,&bus,&cpu,3) && ti.active);
      uint8_t a,v;
      C(theron_v1_scene_cold_bus_read(&bus,ti.src,&a) &&
        theron_v1_scene_cold_bus_read(&bus,ti.src+1u,&v) &&
        theron_v1_scene_cold_bus_write(&bus,ti.dst,a) &&
        theron_v1_scene_cold_bus_write(&bus,ti.dst+1u,v));
      cpu.pc+=7; ++copies;
     } else {
      unsigned at=8u*8192u+(cpu.pc&8191u);
      cd[at]^=1; C(!theron_v1_startup_4e44_row_step(&bus,&cpu,&n)); cd[at]^=1;
      ram[0x1e3]^=1; C(!theron_v1_startup_4e44_row_step(&bus,&cpu,&n)); ram[0x1e3]^=1;
      C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n) && n>0);
     }
    }
    C(steps<2000 && cpu.pc==0xbb4b && cpu.sp==0xe4 && copies>0 &&
      ram[0x1e5]==8 && ram[0x1e6]==0xbb && ram[0x1e7]==5);
    /* The selected US row returns into the horizontal writer caller. */
    steps=0; clocks=0;
    while(cpu.pc!=0xbb68 && steps++<8) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_bb4b_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1e5]^=1; C(!theron_v1_startup_bb4b_step(&bus,&cpu,&n)); ram[0x1e5]^=1;
     C(theron_v1_startup_bb4b_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(steps==4 && clocks==18 && cpu.pc==0xbb68 && cpu.sp==0xe2 &&
      ram[0x1e3]==0x51 && ram[0x1e4]==0xbb &&
      ram[0xba]==(uint8_t)(3u<<1));
    /* The writer is admitted only with the selected BSR and caller frames. */
    C(theron_v1_startup_bb68_owns(&bus,&cpu));
    for(unsigned i=3;i<=6;i++) {
     ram[0x1e0+i]^=1; C(!theron_v1_startup_bb68_owns(&bus,&cpu)); ram[0x1e0+i]^=1;
    }
    cpu.sp--; C(!theron_v1_startup_bb68_owns(&bus,&cpu)); cpu.sp++;
    /* The horizontal writer's RTS consumes the $BB51 BSR frame. */
    cpu.pc=0xbb52; cpu.sp=0xe4;
    ram[0xb9]=0x10; ram[0xbb]=8; ram[0xb4]=0xf8; ram[0xb5]=0;
    steps=0;
    while(cpu.pc!=0xbb50 && steps++<32) {
     if(cpu.pc>=0xb93a && cpu.pc<=0xb945) {
      C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n));
     } else {
      unsigned at=8u*8192u+(cpu.pc&8191u);
      cd[at]^=1; C(!theron_v1_startup_bb52_step(&bus,&cpu,&n)); cd[at]^=1;
      ram[0x1e5]^=1; C(!theron_v1_startup_bb52_step(&bus,&cpu,&n)); ram[0x1e5]^=1;
      C(theron_v1_startup_bb52_step(&bus,&cpu,&n));
     }
    }
    C(cpu.pc==0xbb50 && cpu.sp==0xe4 && ram[0xb9]==0x10 &&
      ram[0xbb]==0 && ram[0xb4]==8 && ram[0xb5]==1);
    C(theron_v1_startup_bb4b_step(&bus,&cpu,&n) &&
      cpu.pc==0xbb68 && cpu.sp==0xe2);
    for(unsigned branch=0;branch<2;branch++) {
     cpu.pc=0xbb52; cpu.sp=0xe4; ram[0xb9]=branch?8:0; ram[0xbb]=0;
     steps=0;
     while(cpu.pc!=0xbb09 && steps++<12) {
      C(theron_v1_startup_bb52_step(&bus,&cpu,&n));
     }
     C(cpu.pc==0xbb09 && cpu.sp==0xe6);
    }
    /* The outer caller can select another horizontal segment or finish. */
    cpu.pc=0xbb09; cpu.sp=0xe6; ram[0xae]=2; ram[0xb0]=1;
    steps=0; clocks=0;
    while(cpu.pc!=0xbb42 && steps++<12) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_bb09_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1ea]^=1; C(!theron_v1_startup_bb09_step(&bus,&cpu,&n)); ram[0x1ea]^=1;
     C(theron_v1_startup_bb09_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(cpu.pc==0xbb42 && cpu.sp==0xe4 && ram[0x1e5]==0x16 &&
      ram[0x1e6]==0xbb && clocks==30);
    steps=0;
    while(cpu.pc!=0xb962 && steps++<8)
     C(theron_v1_startup_bb42_step(&bus,&cpu,&n));
    C(cpu.pc==0xb962 && cpu.sp==0xe2 && ram[0x1e5]==0x16);
    cpu.pc=0xbb17; cpu.sp=0xe6; ram[0xae]=4; ram[0xb0]=1;
    steps=0;
    while(cpu.pc!=0xbbe0 && steps++<12)
     C(theron_v1_startup_bb09_step(&bus,&cpu,&n));
    C(cpu.pc==0xbbe0 && cpu.sp==0xe4 && ram[0x1e5]==0x24 &&
      ram[0x1e6]==0xbb && ram[0xac]==3);
    cpu.pc=0xbb09; cpu.sp=0xe6; ram[0xae]=ram[0xb0]; steps=0;
    while(cpu.pc!=0xbadb && steps++<8)
     C(theron_v1_startup_bb09_step(&bus,&cpu,&n));
    C(cpu.pc==0xbadb && cpu.sp==0xe7);
    /* Vertical dispatch preserves the selected polygon's caller frame. */
    cpu.pc=0xbbe0; cpu.sp=0xe4; cpu.x=2; cpu.y=3; cpu.a=4;
    w(ram,0xe4,1,0xbb24);
    for(unsigned i=5;i<=6;i++) {
     ram[0x1e0+i]^=1; C(!theron_v1_startup_bbe0_owns(&bus,&cpu)); ram[0x1e0+i]^=1;
    }
    for(unsigned i=0;i<4;i++) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_bbe0_step(&bus,&cpu,&n)); cd[at]^=1;
     C(theron_v1_startup_bbe0_step(&bus,&cpu,&n));
    }
    C(cpu.pc==0xb962 && cpu.sp==0xe2 && ram[0x1e3]==0xe8 &&
      ram[0x1e4]==0xbb && theron_v1_startup_4e44_row_owns(&bus,&cpu));
    cpu.pc=0xbbe9; cpu.sp=0xe4;
    C(theron_v1_startup_bbe0_step(&bus,&cpu,&n) && cpu.pc==0xbc09 &&
      cpu.sp==0xe2 && theron_v1_startup_bc09_owns(&bus,&cpu));
    cpu.pc=0xbbeb; cpu.sp=0xe4; ram[0xb8]=16; ram[0xba]=8;
    steps=0;
    while(cpu.pc!=0xbbe9 && steps++<32) {
     if(cpu.pc>=0xb92c && cpu.pc<=0xb939)
      C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n));
     else C(theron_v1_startup_bbe0_step(&bus,&cpu,&n));
    }
    C(cpu.pc==0xbbe9 && cpu.sp==0xe4 && ram[0xb8]==16 && ram[0xba]==0);
    cpu.pc=0xbbeb; ram[0xb8]=8; ram[0xba]=0;
    steps=0;
    while(cpu.pc!=0xbb25 && steps++<12)
     C(theron_v1_startup_bbe0_step(&bus,&cpu,&n));
    C(cpu.pc==0xbb25 && cpu.sp==0xe6);
    /* Vertical writer's second span calls $B92C, then $B93A.
     * Retain the actual BBE8 row-call frame under the B98B stride call. */
    cpu=(TheronV1ColdCpu){.pc=0xbbfb,.sp=0xe4,.p=0};
    w(ram,0xe4,1,0xbb24);
    ram[0xb4]=0xf8; ram[0xb5]=0; ram[0xb2]=0x20; ram[0xb3]=0;
    C(theron_v1_startup_bbe0_step(&bus,&cpu,&n) && n==7 &&
      cpu.pc==0xb92c && cpu.sp==0xe2 && ram[0x1e3]==0xfd);
    /* Finish the offset helper, then enter the stride helper through
     * the row's BSR just as the vertical writer does. */
    steps=0;
    while(cpu.pc!=0xbbfe && steps++<8)
     C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n) && n>0);
    C(cpu.pc==0xbbfe && cpu.sp==0xe4);
    cpu.pc=0xbbe6;
    C(theron_v1_startup_bbe0_step(&bus,&cpu,&n) &&
      cpu.pc==0xb962 && cpu.sp==0xe2 &&
      ram[0x1e3]==0xe8 && ram[0x1e4]==0xbb);
    /* Reach B98A without substituting a legacy frame. */
    ram[0xb6]=0; ram[0xba]=0; ram[0xbb]=8;
    steps=0;
    while(cpu.pc!=0xb98a && steps++<32) {
     if(cpu.pc==0xb97b) {
      TheronV1NativeLoadedTia ti={0};
      C(theron_v1_startup_4e44_row_tii(&ti,&bus,&cpu,3));
      uint8_t lo,hi;
      C(theron_v1_scene_cold_bus_read(&bus,ti.src,&lo) &&
        theron_v1_scene_cold_bus_read(&bus,ti.src+1u,&hi) &&
        theron_v1_scene_cold_bus_write(&bus,ti.dst,lo) &&
        theron_v1_scene_cold_bus_write(&bus,ti.dst+1u,hi));
      cpu.pc+=7;
     } else C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n) && n>0);
    }
    C(cpu.pc==0xb98a && cpu.sp==0xe2);
    ram[0xb4]=0xf8; ram[0xb5]=0; ram[0xb2]=0x20; ram[0xb3]=0;
    C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n) && n==8 &&
      cpu.pc==0xb93a && cpu.sp==0xe0 &&
      ram[0x1e1]==0x8b && ram[0x1e2]==0xb9 &&
      ram[0x1e3]==0xe8 && ram[0x1e4]==0xbb);
    for(unsigned i=1;i<=4;i++) {
     ram[0x1e0+i]^=1; C(!theron_v1_startup_4e44_row_owns(&bus,&cpu));
     ram[0x1e0+i]^=1;
    }
    steps=0;
    while(cpu.pc!=0xb98c && steps++<8) {
     unsigned at=8u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_4e44_row_step(&bus,&cpu,&n)); cd[at]^=1;
     C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n) && n>0);
    }
    C(cpu.pc==0xb98c && cpu.sp==0xe2 && ram[0xb4]==8 && ram[0xb5]==1);
    /* The original inline descriptor terminates after the first polygon. */
    uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
    ram[1]=0x5e; ram[2]=0x4e; ram[3]=0xd9; ram[4]=0xba;
    w(ram,0xe7,1,0x4e5e);
    cpu=(TheronV1ColdCpu){.pc=0xbadb,.sp=0xe7,.y=5};
    steps=0;
    while(cpu.pc!=0xbb37 && steps++<8)
     C(theron_v1_startup_bad9_step(&bus,&cpu,&n));
    C(cpu.pc==0xbb37 && cpu.y==6 && cpu.sp==0xe7);
    TheronV1NativeLoadedTia end_tia={0};
    cd[8u*8192u+0x1b37u]^=1;
    C(!theron_v1_startup_bb37_tii(&end_tia,&bus,&cpu,3));
    cd[8u*8192u+0x1b37u]^=1;
    C(theron_v1_startup_bb37_tii(&end_tia,&bus,&cpu,3) &&
      end_tia.src==0x2f09 && end_tia.dst==0x20a7 &&
      end_tia.len==21 && end_tia.mode==3);
    for(unsigned i=0;i<21;i++) {
     uint8_t v;
     C(theron_v1_scene_cold_bus_read(&bus,0x2f09u+i,&v) &&
       theron_v1_scene_cold_bus_write(&bus,0x20a7u+i,v));
    }
    cpu.pc+=7; steps=0;
    while(cpu.pc!=0x59a5 && steps++<4)
     C(theron_v1_startup_bb37_step(&bus,&cpu,&n));
    C(cpu.pc==0x59a5 && cpu.a==6);
    steps=0;
    while(cpu.pc!=0x4e64 && steps++<16)
     C(theron_v1_startup_4e44_jump_step(&bus,&cpu,&n));
    C(cpu.pc==0x4e64 && cpu.sp==0xe9 && ram[3]==0x64 && ram[4]==0x4e);
    ram[0x8b]=0x10; ram[0xe1d]=0x11;
    steps=0;
    while(cpu.pc!=0xbacd && steps++<12)
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n));
    C(cpu.pc==0xbacd && cpu.sp==0xe7 && ram[0x1e8]==0x72 &&
      ram[0x1e9]==0x4e);
    end_tia.active=false;
    C(theron_v1_startup_4e44_post_tii(&end_tia,&bus,&cpu,3));
    cpu.pc+=7; steps=0;
    while(cpu.pc!=0x5983 && steps++<4)
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n));
    C(cpu.pc==0x5983 && cpu.sp==0xe5);
    steps=0;
    while(cpu.pc!=0xbad9 && steps++<40)
     C(theron_v1_startup_4e44_inline_step(&bus,&cpu,&n));
    C(cpu.pc==0xbad9 && cpu.sp==0xe7 && ram[1]==0x72 && ram[2]==0x4e);
    cd[0xe73]^=1; C(!theron_v1_startup_bad9_owns(&bus,&cpu)); cd[0xe73]^=1;
    steps=0;
    while(cpu.pc!=0xb946 && steps++<30)
     C(theron_v1_startup_bad9_step(&bus,&cpu,&n));
    C(cpu.pc==0xb946 && cpu.sp==0xe4 && cpu.y==5 &&
      ram[0xb1]==0x16 && ram[0xaf]==0x28);
    steps=0;
    while(cpu.pc!=0xbaf7 && steps++<30)
     C(theron_v1_startup_4e44_rect_step(&bus,&cpu,&n));
    C(cpu.pc==0xbaf7 && cpu.sp==0xe6);
    C(theron_v1_startup_baf7_step(&bus,&cpu,&n) && cpu.pc==0xbaf9);
    /* Once the polygon returns, $FF advances to the $4E78 branch. */
    cpu.pc=0xbadb; cpu.sp=0xe7; cpu.y=5; steps=0;
    while(cpu.pc!=0xbb37 && steps++<8)
     C(theron_v1_startup_bad9_step(&bus,&cpu,&n));
    C(cpu.pc==0xbb37 && cpu.y==6);
    cpu.pc=0xbb3e; steps=0;
    while(cpu.pc!=0x59a5 && steps++<4)
     C(theron_v1_startup_bb37_step(&bus,&cpu,&n));
    steps=0;
    while(cpu.pc!=0x4e78 && steps++<16)
     C(theron_v1_startup_4e44_jump_step(&bus,&cpu,&n));
    C(cpu.pc==0x4e78 && ram[3]==0x78 && ram[4]==0x4e);
    steps=0;
    while(cpu.pc!=0x4628 && steps++<6)
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n));
    C(cpu.pc==0x4628 && cpu.sp==0xeb);
    /* Restore the nested far caller using the actual frame left by $4E31.
     * The outer $4207 return is below $DA39, not the immediate return. */
    TheronV1StartupFarSource far={0};
    C(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&far));
    TheronV1HostCpuIrqBus io={.context=&bus,.read=test_mapped_read,
        .peek=test_mapped_read,.write=test_mapped_write};
    TheronV1SystemIrq1Cpu fc={.core={cpu.pc,cpu.p,cpu.sp},
        .a=cpu.a,.x=cpu.x,.y=cpu.y};
    ram[0x1ef]^=1;
    C(theron_v1_startup_far_return_step(&far,0x6a,&fc,bus.mpr,&io)==THERON_START_FRET_INVALID);
    ram[0x1ef]^=1;
    unsigned restores=0;
    TheronV1StartupFarReturn fr;
    do {
     fr=theron_v1_startup_far_return_step(&far,0x6a,&fc,bus.mpr,&io);
     C(fr!=THERON_START_FRET_INVALID);
     ++restores;
    } while(fr==THERON_START_FRET_STEP && restores<8);
    C(restores==5 && fc.core.pc==0xda3a && fc.core.sp==0xee && bus.mpr[6]==0x6a);
    cpu=(TheronV1ColdCpu){.pc=fc.core.pc,.sp=fc.core.sp,.p=fc.core.p,
        .a=fc.a,.x=fc.x,.y=fc.y};
    ram[0xba]=1; ram[0xbb]=7; steps=0; clocks=0;
    while(cpu.pc!=0xda42 && steps++<8) {
     unsigned at=2u*8192u+(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_da3a_step(&bus,&cpu,&n)); cd[at]^=1;
     ram[0x1ef]^=1; C(!theron_v1_startup_da3a_step(&bus,&cpu,&n)); ram[0x1ef]^=1;
     C(theron_v1_startup_da3a_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(cpu.pc==0xda42 && cpu.a==2 && cpu.x==7 && clocks==12);
    /* START_FAR charges the caller before entering the wrapper.
     * Both US bitmap calls have a real seven-cycle JSR. */
    C(theron_v1_startup_far_entry_cycles_p(cpu.pc,false,cpu.p)==7);
    C(theron_v1_startup_far_entry_cycles_p(0xda35,false,cpu.p)==7);
    TheronV1ColdCpu second_call=cpu;
    /* The alternate zero branch updates $B9 and reaches the common
     * dispatch without calling the second bitmap. */
    cpu.pc=0xda3a; ram[0xba]=0; ram[0xb9]=0x04; steps=0; clocks=0;
    while(cpu.pc!=0xda6e && steps++<8) {
     C(theron_v1_startup_da3a_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(cpu.pc==0xda6e && ram[0xb9]==0xa7 && clocks==22);
    /* The second far gateway shares the descriptor and retains $DA46
     * after the wrapper adjusts its return address. */
    fc=(TheronV1SystemIrq1Cpu){.core={second_call.pc,second_call.p,second_call.sp},
        .a=second_call.a,.x=second_call.x,.y=second_call.y};
    TheronV1StartupFarEntry entry2={0};
    TheronV1StartupFarResult fe;
    restores=0;
    do {
     fe=theron_v1_startup_far_entry_step(&far,&entry2,&fc,bus.mpr,&io);
     C(fe!=THERON_START_FAR_INVALID);
     ++restores;
    } while(fe==THERON_START_FAR_STEP && restores<64);
    C(fe==THERON_START_FAR_CALLEE && fc.core.pc==0x4e31 &&
      fc.core.sp==0xe9 && bus.mpr[6]==0x6a &&
      ram[0x1ec]==0x6a && ram[0x1ed]==0x46 && ram[0x1ee]==0xda);
    cpu=(TheronV1ColdCpu){.pc=fc.core.pc,.sp=fc.core.sp,.p=fc.core.p,
        .a=fc.a,.x=fc.x,.y=fc.y};
    ram[0x1ed]^=1; C(!theron_v1_startup_4e31_step(&bus,&cpu,&n)); ram[0x1ed]^=1;
    C(theron_v1_startup_4e31_step(&bus,&cpu,&n) && n==4);
    /* A second bitmap return can select the US $4E7A sprite call.
     * The saved pointer still identifies the second descriptor. */
    cpu=(TheronV1ColdCpu){.pc=0x4e7a,.sp=0xe9,.y=2,.p=0};
    bus.mpr[6]=0x69;
    ram[3]=0x78; ram[4]=0x4e; ram[0x8b]=0x34;
    steps=0; clocks=0;
    while(cpu.pc!=0xc100 && steps++<8) {
     unsigned at=(cpu.pc&8191u);
     cd[at]^=1; C(!theron_v1_startup_4e44_post_step(&bus,&cpu,&n)); cd[at]^=1;
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(cpu.pc==0xc100 && cpu.sp==0xe7 && cpu.x==0x34 &&
      ram[0x1e8]==0x82 && ram[0x1e9]==0x4e && clocks==15);
    /* Compose the original US sprite setup through both mapper calls. */
    { unsigned count=0; uint8_t old3=bus.mpr[3];
      uint8_t saved[8192], dst[3]; memcpy(saved,ram,sizeof saved);
      memcpy(dst,cd+8192u+0x140u,sizeof dst);
      memcpy(ram+0x1ea,outer,sizeof outer); ram[0x1e8]=0x82; ram[0x1e9]=0x4e;
      while(cpu.pc!=0xb9a3 && count++<100) {
       unsigned at=(cpu.pc>=0xc000?8192u:0u)+(cpu.pc&8191u);
       cd[at]^=1; C(!theron_v1_startup_us_c100_step(&bus,&cpu,&n)); cd[at]^=1;
       ram[0x1e8]^=1; C(!theron_v1_startup_us_c100_step(&bus,&cpu,&n)); ram[0x1e8]^=1;
       C(theron_v1_startup_us_c100_step(&bus,&cpu,&n) && n>0);
      }
      C(count<100 && cpu.pc==0xb9a3 && cpu.sp==0xe4 &&
        ram[0x1e5]==0x2f && ram[0x1e6]==0xc1 && ram[0x1e7]==0x70 &&
        bus.mpr[3]==0x75 && bus.mpr[5]==0x70);
      for(unsigned descriptor=0;descriptor<2;descriptor++) {
       ram[1]=0x42; ram[2]=0x13; ram[3]=0; ram[4]=0;
       ram[0x1e5]=descriptor?0x37:0x2f; ram[0x1e6]=0xc1;
       cpu=(TheronV1ColdCpu){.pc=0xb9a3,.sp=0xe4,.x=8,.y=2};
       TheronV1NativeLoadedTia ti={0};
       C(theron_v1_startup_4e44_bitmap_begin(&ti,&bus,&cpu,3));
       for(unsigned k=0;k<ti.len;k++) {
        uint8_t v; C(theron_v1_scene_cold_bus_read(&bus,ti.src+k,&v) &&
          theron_v1_scene_cold_bus_write(&bus,ti.dst+(k&1u),v));
       }
       cpu.pc+=7;
       C(theron_v1_startup_4e44_bitmap_call(&bus,&cpu,&n) && cpu.pc==0x5983 &&
         cpu.sp==0xe2 && n==7);
       unsigned j=0;
       while(cpu.pc!=0xb9ad && j++<40) {
        C(theron_v1_startup_4e44_inline_owns(&bus,&cpu));
        ram[0x1e8]^=1; C(!theron_v1_startup_4e44_inline_step(&bus,&cpu,&n)); ram[0x1e8]^=1;
        C(theron_v1_startup_4e44_inline_step(&bus,&cpu,&n) && n>0);
       }
       C(j<40 && cpu.pc==0xb9ad && cpu.sp==0xe4 &&
          ram[1]==(descriptor?0x37:0x2f) && ram[2]==0xc1 &&
          ram[3]==0xad && ram[4]==0xb9 && ram[0x1e5]==0x42 && ram[0x1e6]==0x13);
       j=0;
       while(cpu.pc!=0xb946 && j++<20) {
        C(theron_v1_startup_4e44_body_owns(&bus,&cpu));
        C(theron_v1_startup_4e44_body_step(&bus,&cpu,&n) && n>0);
       }
       C(j<20 && cpu.pc==0xb946 && cpu.sp==0xe2 &&
         ram[0x1e3]==0xc8 && ram[0x1e4]==0xb9);
       j=0;
       while(cpu.pc!=0xb9c9 && j++<40) {
        C(theron_v1_startup_4e44_rect_owns(&bus,&cpu));
        ram[0x1e8]^=1; C(!theron_v1_startup_4e44_rect_step(&bus,&cpu,&n)); ram[0x1e8]^=1;
        C(theron_v1_startup_4e44_rect_step(&bus,&cpu,&n) && n>0);
       }
       C(j<40 && cpu.pc==0xb9c9 && cpu.sp==0xe4);
       j=0;
       while(cpu.pc!=0xb9dc && j++<1000) {
        C(theron_v1_startup_4e44_row_owns(&bus,&cpu));
        if(cpu.pc==0xb97b || cpu.pc==0xb98f || cpu.pc==0xb9d5) {
         TheronV1NativeLoadedTia ti={0};
         C(theron_v1_startup_4e44_row_tii(&ti,&bus,&cpu,3));
         uint8_t x,y;
         C(theron_v1_scene_cold_bus_read(&bus,ti.src,&x) &&
           theron_v1_scene_cold_bus_read(&bus,ti.src+1,&y) &&
           theron_v1_scene_cold_bus_write(&bus,ti.dst,x) &&
           theron_v1_scene_cold_bus_write(&bus,ti.dst+1,y));
         cpu.pc+=7;
        } else C(theron_v1_startup_4e44_row_step(&bus,&cpu,&n) && n>0);
       }
       C(j<1000 && cpu.pc==0xb9dc && cpu.sp==0xe4);
       C(theron_v1_startup_4e44_pixel_call(&bus,&cpu,&n) && n==8 &&
         cpu.pc==0xba24 && cpu.sp==0xe2 && ram[0x1e3]==0xdd && ram[0x1e4]==0xb9);
       ram[0xb1]=2; ram[0xba]=1; ram[0xad]=1; ram[0xb9]=1; ram[0xb8]=1;
       j=0; unsigned pixel_blocks=0;
       while(cpu.pc!=0xb9de && j++<1000) {
        if(cpu.pc==0xba3f || cpu.pc==0xba48) {
         TheronV1NativeLoadedTia ti={0};
         C(theron_v1_selected_pixel_transfer_begin(&ti,&pixel,&bus,&cpu,3) && ti.active);
         cpu.pc+=7; ++pixel_blocks;
        } else if(cpu.pc==0xba76 || cpu.pc==0xba7f) {
         TheronV1NativeLoadedTia ti={0};
         C(theron_v1_selected_bitmap_transfer_begin(&bitmap,&ti,&bus,&cpu,3) && ti.active);
         cpu.pc+=7; ++pixel_blocks;
        } else if(cpu.pc>=0xba50 && cpu.pc<=0xba87)
         C(theron_v1_selected_bitmap_mask_step(&bitmap,&bus,&cpu,&n) && n>0);
        else C(theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&n) && n>0);
       }
       C(j<1000 && cpu.pc==0xb9de && cpu.sp==0xe4 && pixel_blocks>0);
       TheronV1SelectedRectAddressSource rect;
       C(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,&rect));
       j=0;
       while(cpu.pc!=0x59a5 && j++<1000) {
        C(theron_v1_selected_bitmap_tail_owns(&bitmap,&bus,&cpu));
        if(cpu.pc==0xba08) {
         TheronV1NativeLoadedTia ti={0};
         C(theron_v1_selected_bitmap_zero_begin(&bitmap,&ti,&bus,&cpu,3) && ti.active);
         cpu.pc+=7;
        } else C(theron_v1_selected_bitmap_tail_step(&rect,&bitmap,&bus,&cpu,&n) && n>0);
       }
       C(j<1000 && cpu.pc==0x59a5 && cpu.sp==0xe4);
       j=0;
       while(cpu.pc!=0xc135 && cpu.pc!=0xc13d && j++<20)
        C(theron_v1_startup_4e44_jump_step(&bus,&cpu,&n) && n>0);
       C(j<20 && cpu.pc==(descriptor?0xc13d:0xc135) && cpu.sp==0xe6 &&
         ram[1]==0x42 && ram[2]==0x13 && ram[3]==(descriptor?0x3d:0x35) && ram[4]==0xc1);


       if(descriptor) {
        C(theron_v1_startup_us_c100_owns(&bus,&cpu));
        cd[8192u+0x13du]^=1;
        C(!theron_v1_startup_us_c100_step(&bus,&cpu,&n));
        cd[8192u+0x13du]^=1;
        C(theron_v1_startup_us_c100_step(&bus,&cpu,&n) && n==7 &&
          cpu.pc==0xc1df && cpu.sp==0xe4 &&
          ram[0x1e5]==0x3f && ram[0x1e6]==0xc1);
        j=0;
        while(cpu.pc!=0xc39e && j++<40) {
         ram[0x1e8]^=1;
         C(!theron_v1_startup_sprite_target_step(&bus,&cpu,&n,false));
         ram[0x1e8]^=1;
         C(theron_v1_startup_sprite_target_step(&bus,&cpu,&n,false) && n>0);
        }
        C(j<40 && cpu.pc==0xc39e && cpu.sp==0xe2 &&
          ram[0x1e3]==0xe4 && ram[0x1e4]==0xc1 &&
          ram[1]==0x3f && ram[2]==0xc1 && ram[3]==0xe2 && ram[4]==0xc1);
       }
      }
      bus.mpr[3]=old3; memcpy(ram,saved,sizeof saved);
      memcpy(cd+8192u+0x140u,dst,sizeof dst);
    }
    cpu=(TheronV1ColdCpu){.pc=0x4e7a,.sp=0xe9,.y=3,.p=0};
    steps=0;
    while(cpu.pc!=0x4e8a && steps++<8)
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n));
    C(cpu.pc==0x4e8a && cpu.sp==0xe9);
    cpu=(TheronV1ColdCpu){.pc=0x4e7a,.sp=0xe9,.y=4,.p=0};
    steps=0;
    while(cpu.pc!=0x4ea3 && steps++<8)
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n));
    C(cpu.pc==0x4ea3 && cpu.sp==0xe9);
    /* Compose the second bitmap return through the wrapper as well. */
    cpu.pc=0x4e78; ram[3]=0x78; ram[4]=0x4e;
    bus.mpr[6]=0x69; steps=0;
    while(cpu.pc!=0x4628 && steps++<8)
     C(theron_v1_startup_4e44_post_step(&bus,&cpu,&n) && n>0);
    C(cpu.pc==0x4628 && cpu.sp==0xeb);
    fc=(TheronV1SystemIrq1Cpu){.core={cpu.pc,cpu.p,cpu.sp},.a=cpu.a,.x=cpu.x,.y=cpu.y};
    restores=0;
    do {
     fr=theron_v1_startup_far_return_step(&far,0x6a,&fc,bus.mpr,&io);
     C(fr!=THERON_START_FRET_INVALID); ++restores;
    } while(fr==THERON_START_FRET_STEP && restores<8);
    C(restores==5 && fc.core.pc==0xda47 && fc.core.sp==0xee && bus.mpr[6]==0x6a);
    cpu=(TheronV1ColdCpu){.pc=fc.core.pc,.sp=fc.core.sp,.p=fc.core.p,
        .a=fc.a,.x=fc.x,.y=fc.y};
    ram[0xb9]=1; steps=0; clocks=0;
    while(cpu.pc!=0xda6e && steps++<8) {
     C(theron_v1_startup_da3a_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(cpu.pc==0xda6e && ram[0xb9]==3 && clocks==18);
    /* Each branch uses the original selected caller frame and live
     * indexed mask bytes. The next far call remains unexecuted. */
    for(unsigned path=0;path<4;path++) {
     cpu=(TheronV1ColdCpu){.pc=0xda6e,.sp=0xee,.x=2,.p=0};
     ram[0x97a]=path==0?0:1; ram[0x97e]=0;
     ram[0xb9]=path==1?0:1; ram[0xbb]=7; ram[0xdf4]=path==2?7:8;
     steps=0; clocks=0;
     while(cpu.pc!=0xdbe2 && cpu.pc!=0xdaf1 && cpu.pc!=0xda8e && steps++<20) {
      unsigned at=2u*8192u+(cpu.pc&8191u);
      cd[at]^=1; C(!theron_v1_startup_da6e_step(&bus,&cpu,&n)); cd[at]^=1;
      ram[0x1ef]^=1; C(!theron_v1_startup_da6e_step(&bus,&cpu,&n)); ram[0x1ef]^=1;
      C(theron_v1_startup_da6e_step(&bus,&cpu,&n)); clocks+=n;
     }
     C(steps<20 && cpu.pc==(path==0?0xdbe2:path==1?0xdaf1:0xda8e));
     if(path>=2) C(ram[9]==(path==2?0xb0:0x40));
    }
    bus.mpr[6]=0x69;
    memcpy(ram,saved_ram,sizeof saved_ram);
    cpu=record; ram[0xaf]=1; ram[0xb1]=1; steps=0; clocks=0;
    while(cpu.pc!=0xbb17 && steps++<8) {
     C(theron_v1_startup_baf7_step(&bus,&cpu,&n)); clocks+=n;
    }
    C(steps==3 && cpu.sp==0xe6 && clocks==12);
    cpu=entry;
    uint8_t original=cd[0xe5f]; cd[0xe5f]=0xff;
    steps=0; clocks=0;
    while(cpu.pc!=0xbb37 && steps++<10) {
     C(theron_v1_startup_bad9_step(&bus,&cpu,&n)); clocks+=n;
    }
    cd[0xe5f]=original;
    C(steps==5 && cpu.pc==0xbb37 && cpu.sp==0xe7 && clocks==17);
   }



  }
 }
 ok=true;
done: if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $CF3A branches"); return 0;
}
