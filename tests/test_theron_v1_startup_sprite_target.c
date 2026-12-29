#include "theron_v1_startup_sprite_target.h"
#include "theron_v1_native_scene_tile_planes.h"
#include "theron_v1_native_scene_tile_address.h"
#include "theron_v1_native_scene_vdc_kernel.h"
#include "theron_v1_native_scene_tile_cursor.h"

#include "theron_v1_vdc_device.h"
#include "theron_v1_native_scene_row_call.h"
#include "theron_v1_native_scene_row_resume.h"
#include "theron_v1_startup_49b4.h"
#include "theron_v1_startup_sprite_clip_frame.h"
#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_native_scene_bitmap_setup.h"
#include "theron_v1_native_scene_tile_entry.h"
#include "theron_v1_native_scene_draw_prefix.h"
#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_native_scene_far_call.h"
#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static bool test_port_read(void *ctx,uint32_t a,uint8_t *v)
{
 return a>=0x1fe002u && a<=0x1fe003u &&
  theron_v1_vdc_device_read_vrr(ctx,(uint8_t)(a&3u),v);
}
static bool test_port_write(void *ctx,uint32_t a,uint8_t v)
{
 if(a<0x1fe000u || a>0x1fe003u) return false;
 (void)theron_v1_vdc_device_write(ctx,(uint8_t)(a&3u),v,NULL); return true;
}
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1)]=(uint8_t)(v>>8);
}
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL;
 uint8_t backup[2048]={0};
 CHECK(f && !fseek(f,0,SEEK_END)); long len=ftell(f);
 CHECK(len>0 && !fseek(f,0,SEEK_SET)); raw=malloc((size_t)len);
 ram=calloc(1,8192); cd=calloc(1,262144);
 CHECK(raw && ram && cd && fread(raw,1,(size_t)len,f)==(size_t)len);
 fclose(f); f=NULL;
 CHECK(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<14u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x86,0x87,0x6b,0};
 Theron_V1_VdcDevice vdc;
 theron_v1_vdc_device_init(&vdc);
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,
  test_port_read,test_port_write,&vdc};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 ram[0]=0x68;
 /* $49B4 self-modifies its three STA operands. */
 unsigned operand=jp?0x620u:0x626u;
 cd[operand]=jp?0xb4:0xba; cd[operand+1]=0x49;
 word(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6b;
 word(ram,0xe8,4,jp?0x5dd7:0x5dd9); word(ram,0xe8,6,jp?0xccd6:0xcce4);
 word(ram,0xe8,8,jp?0x4577:0x457d); word(ram,0xe8,10,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xe8,13,jp?0xcc1c:0xcc2f);
 word(ram,0xe8,15,jp?0x4577:0x457d); word(ram,0xe8,17,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xe8,20,jp?0x4204:0x4207); word(ram,0xe8,22,0x403f);
 TheronV1ColdCpu cpu={jp?0x49b4:0x49ba,0x10,0x28,0x41,0,0xe8};
 unsigned cycles=0,count=0;
 while(cpu.pc!=(jp?0x4505:0x450b) && count++<100)
  CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp));
 CHECK(count<100 && cpu.sp==0xe4 && bus.mpr[3]==0x75);
 for(unsigned i=0;i<27;i++) {
  if(i==2) continue; /* saved X is data */
  unsigned a=0x100u|(uint8_t)(cpu.sp+1u+i); ram[a]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp)); ram[a]^=1;
 }
 count=0;
 while(cpu.pc!=(jp?0x49e1:0x49e7) && count++<20)
  CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) && cycles>0);
 CHECK(count==8 && bus.mpr[6]==0x69 && cpu.sp==0xe6 && cpu.a==1);
 CHECK(theron_v1_startup_49b4_step(&bus,&cpu,&cycles,jp) && cpu.pc==0xc1df && cpu.sp==0xe4);
 /* Guard the mapped target code, including the second call. */
 unsigned target=8192u+(0xc1dfu&8191u);
 for(unsigned i=0;i<6;i++) {
  cd[target+i]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
  cd[target+i]^=1;
 }
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==7 && cpu.pc==(jp?0x5981:0x5983) && cpu.sp==0xe2);
 CHECK(ram[0x1e3]==0xe1 && ram[0x1e4]==0xc1);
 /* $5981 consumes both return frames and retains the old $01/$02. */
 ram[1]=0x34; ram[2]=0x12;
 unsigned helper=(jp?0x5981u:0x5983u)&8191u;
 for(unsigned i=0;i<33;i++) {
  cd[helper+i]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
  cd[helper+i]^=1;
 }
 count=0;
 while(cpu.pc!=0xc1e2 && count++<40)
  CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) && cycles>0);
 CHECK(count<40 && cpu.sp==0xe4 && ram[1]==(uint8_t)(jp?0xe3:0xe9) &&
  ram[2]==0x49 && ram[3]==0xe2 && ram[4]==0xc1 &&
  ram[0x1e5]==0x34 && ram[0x1e6]==0x12);
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==7 && cpu.pc==0xc39e && cpu.sp==0xe2);
 CHECK(ram[0x1e3]==0xe4 && ram[0x1e4]==0xc1);
 /* $C39E TAI copies alternating bytes and restores the live registers. */
 unsigned clip=8192u+0x39eu;
 const uint8_t offsets[]={0,3,4,5,6,7,8,9};
 for(unsigned i=0;i<sizeof offsets;i++) {
  cd[clip+offsets[i]]^=1;
  CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
  cd[clip+offsets[i]]^=1;
 }
 TheronV1ColdCpu before=cpu;
 uint8_t v0=cd[0x11d],v1=cd[0x11e];
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==209 && cpu.pc==0xc3a5 && cpu.sp==before.sp &&
  cpu.a==before.a && cpu.x==before.x && cpu.y==before.y && cpu.p==before.p);
 for(unsigned i=0;i<32;i++) CHECK(ram[0x62+i]==((i&1u)?v1:v0));
 CHECK(ram[0x1e2]==before.y && ram[0x1e1]==before.a && ram[0x1e0]==before.x);
 CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp) &&
  cycles==7 && cpu.pc==0xc200 && cpu.sp==0xe0);
 CHECK(ram[0x1e1]==0xa7 && ram[0x1e2]==0xc3);
 /* The descriptor's two mapper calls must execute as real stack frames. */
 unsigned descriptor=8192u+0x200u, mapper=jp?0x4e7u:0x4edu;
 cd[descriptor]^=1;
 CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
 cd[descriptor]^=1;
 cd[mapper]^=1;
 CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
 cd[mapper]^=1;
 /* Exercise each descriptor branch with explicitly test-only inline
  * data in the mapped CD RAM copy. The executing code stays authentic. */
 {
  static const uint8_t flags[]={0x80,0x81,0x82,0x83,0x05,0x06};
  static const uint8_t flip[]={4,5,0,1,0,1};
  uint8_t saved_ram[8192],saved_mpr[8],saved_data[5];
  unsigned data=(jp?0x9e3u:0x9e9u)+3u;
  TheronV1ColdCpu entry=cpu;
  for(unsigned k=0;k<sizeof flags;k++) {
   memcpy(saved_ram,ram,sizeof saved_ram); memcpy(saved_mpr,bus.mpr,sizeof saved_mpr);
   memcpy(saved_data,cd+data,sizeof saved_data);
   cd[data]=1; cd[data+1]=flags[k]; cd[data+2]=0x2a;
   cd[data+3]=0x49; cd[data+4]=7; ram[0x28]=5;
   unsigned steps=0;
   while(cpu.pc!=0xc240 && steps++<40)
    CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp));
   CHECK(steps<40 && ram[0x27]==flip[k] && ram[0x9f]==(k==5?7:1));
   if(k==5) CHECK(ram[0xa0]==0x2a && ram[0xa1]==0x49);
   memcpy(ram,saved_ram,sizeof saved_ram); memcpy(bus.mpr,saved_mpr,sizeof saved_mpr);
   memcpy(cd+data,saved_data,sizeof saved_data); cpu=entry;
  }
 }
 count=0; unsigned mapped3=0,mapped4=0;
 while(cpu.pc!=0xc247 && count++<150) {
  uint16_t at=cpu.pc;
  if(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,jp)) {
   fprintf(stderr,"descriptor fail jp=%d pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x mpr3=%02x mpr4=%02x\n",
    jp,cpu.pc,cpu.sp,cpu.p,cpu.a,cpu.x,cpu.y,bus.mpr[3],bus.mpr[4]); goto done;
  }
  if(at==(jp?0x44ecu:0x44f2u)) { CHECK(bus.mpr[3]==(uint8_t)(ram[0x9f]+ram[0])); mapped3++; }
  if(at==(jp?0x44f6u:0x44fcu)) { CHECK(bus.mpr[4]==(uint8_t)(ram[0x9f]+1u+ram[0])); mapped4++; }
 }
 CHECK(count<150 && mapped3==1 && mapped4==1 && cpu.sp==0xe0);
 CHECK(ram[0xa0]==before.x && ram[0xa1]==before.y);
 CHECK(ram[0x9f]!=0 || bus.mpr[3]==ram[0]);
 CHECK(ram[0x1e1]==0xa7 && ram[0x1e2]==0xc3);
 /* The bridge admits the existing clip owner only with the full
  * startup frame. The saved pointer and X are data. */
 CHECK(theron_v1_startup_sprite_clip_frame(&bus,&cpu,jp));
 for(unsigned i=1;i<=31;i++) {
  if(i>=5 && i<=7) continue;
  unsigned a=0x100u|(uint8_t)(cpu.sp+i); ram[a]^=1;
  CHECK(!theron_v1_startup_sprite_clip_frame(&bus,&cpu,jp)); ram[a]^=1;
 }
 {
  TheronV1NativeSceneClipDescriptorSource source;
  CHECK(theron_v1_native_scene_clip_descriptor_read(raw,(size_t)len,md5,&source));
  count=0;
  while(cpu.pc!=0xc3a8 && count++<200) {
   CHECK(theron_v1_startup_sprite_clip_frame(&bus,&cpu,jp));
   TheronV1NativeClipDescriptorResult r=
    theron_v1_native_scene_clip_descriptor_step(&source,&bus,&cpu,&cycles);
   CHECK(r!=THERON_NATIVE_CLIP_DESCRIPTOR_INVALID);
   if(r==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN)
    CHECK(cpu.pc==0xc3a8 && cpu.sp==0xe2);
  }
  CHECK(count<200 && cpu.pc==0xc3a8 && cpu.sp==0xe2);
 }
 {
  TheronV1NativeSceneClipBoundsSource bounds;
  CHECK(theron_v1_native_scene_clip_bounds_read(raw,(size_t)len,md5,&bounds));
  count=0;
  while(count++<150) {
   CHECK(theron_v1_startup_sprite_bounds_frame(&bus,&cpu,jp));
   /* Parent return words are live; the descriptor return is no longer live. */
   for(unsigned a=0x1e3;a<=0x1ff;a++) {
    if(a>=0x1e5 && a<=0x1e7) continue; /* saved data */
    ram[a]^=1;
    CHECK(!theron_v1_startup_sprite_bounds_frame(&bus,&cpu,jp));
    ram[a]^=1;
   }
   if(cpu.pc==0xc2bfu) {
    ram[0x1e1]^=1;
    CHECK(!theron_v1_startup_sprite_bounds_frame(&bus,&cpu,jp));
    ram[0x1e1]^=1;
   }
   TheronV1NativeClipBoundsResult r=
    theron_v1_native_scene_clip_bounds_step(&bounds,&bus,&cpu,&cycles);
   CHECK(r!=THERON_NATIVE_CLIP_BOUNDS_INVALID && cycles>0);
   if(r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE) { CHECK(cpu.pc==0xc3f8 && cpu.sp==0xe2); break; }
   if(r==THERON_NATIVE_CLIP_BOUNDS_RETURN) { CHECK(cpu.pc==0xc1e5 && cpu.sp==0xe4); break; }
  }
  CHECK(count<150);
 }
 {
  TheronV1NativeSceneDrawPrefixSource draw;
  TheronV1NativeSceneClipFinishSource finish;
  TheronV1NativeSceneFarCallSource far;
  CHECK(theron_v1_native_scene_draw_prefix_read(raw,(size_t)len,md5,&draw));
  CHECK(theron_v1_native_scene_clip_finish_read(raw,(size_t)len,md5,&finish));
  CHECK(theron_v1_native_scene_far_call_read(raw,(size_t)len,md5,&far));
  unsigned phase=cpu.pc==0xc3f8u?1u:3u;
  count=0;
  while(phase!=3u && count++<500) {
   CHECK(theron_v1_startup_sprite_post_frame(&bus,&cpu,jp));
   if(phase==1u) {
    TheronV1NativeDrawPrefixResult r=theron_v1_native_scene_draw_prefix_step(&draw,&bus,&cpu,&cycles);
    CHECK(r!=THERON_NATIVE_DRAW_PREFIX_INVALID && cycles>0);
    if(r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL) phase=2;
    if(r==THERON_NATIVE_DRAW_PREFIX_RETURN) { CHECK(cpu.pc==0xc1e5 && cpu.sp==0xe4); phase=3; }
   } else {
    TheronV1NativeSceneClipFinishResult r=theron_v1_native_scene_clip_finish_step(&finish,&bus,&cpu,&cycles);
    CHECK(r!=THERON_NATIVE_CLIP_FINISH_INVALID && cycles>0);
    if(r==THERON_NATIVE_CLIP_FINISH_REJECT || r==THERON_NATIVE_CLIP_FINISH_DRAW) {
     CHECK(cpu.pc==0xc1e5 && cpu.sp==0xe4); phase=3;
    }
   }
  }
  CHECK(phase==3 && cpu.pc==0xc1e5 && cpu.sp==0xe4);
  TheronV1ColdCpu saved=cpu;
  for(unsigned z=0;z<2;z++) {
   cpu=saved; cpu.p=(uint8_t)((cpu.p&~2u)|(z?2u:0u));
   CHECK(theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles)==THERON_NATIVE_FAR_STEP);
   CHECK(cpu.pc==(z?0xc1f7:0xc1e7) && cycles==(z?4u:2u));
  }
  /* Nonzero branch executes the atomic TII, then calls the external
   * draw body with the saved MPR5 still on the stack. Restore the fixture
   * before testing the natural branch below. */
  uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
  cpu=saved; cpu.p&=(uint8_t)~2u;
  unsigned branch_steps=0;
  while(cpu.pc!=0xc515u && branch_steps++<10) {
   TheronV1NativeSceneFarCallResult r=
    theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
   CHECK(r!=THERON_NATIVE_FAR_INVALID && cycles>0);
   if(r==THERON_NATIVE_FAR_DRAW) break;
  }
  CHECK(cpu.pc==0xc515u && cpu.sp==0xe1u && branch_steps<10);
  CHECK(!memcmp(ram+0x897,ram+0x90,4) && ram[0x1e4]==bus.mpr[5]);
  {
   TheronV1NativeSceneBitmapSetupSource bitmap;
   TheronV1NativeSceneTileEntrySource tile;
   CHECK(theron_v1_native_scene_bitmap_setup_read(raw,(size_t)len,md5,&bitmap));
   CHECK(theron_v1_native_scene_tile_entry_read(raw,(size_t)len,md5,&tile));
   uint8_t saved_code[8192], bank=bus.mpr[5], mpr[8];
   memcpy(saved_code,cd+8192,sizeof saved_code); memcpy(mpr,bus.mpr,8);
   unsigned n=0,phase=5;
   while(phase && n++<5000) {
    CHECK(theron_v1_startup_sprite_draw_frame(&bus,&cpu,jp,bank));
    if(n==1) {
     for(unsigned a=0x1e2;a<=0x1e4;a++) {
      ram[a]^=1; CHECK(!theron_v1_startup_sprite_draw_frame(&bus,&cpu,jp,bank)); ram[a]^=1;
     }
     CHECK(!theron_v1_startup_sprite_draw_frame(&bus,&cpu,jp,(uint8_t)(bank^1u)));
    }
    if(phase==5) {
     TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(&bitmap,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_BITMAP_SETUP_INVALID && cycles>0);
     if(r==THERON_NATIVE_BITMAP_SETUP_TILE) { CHECK(cpu.pc==0xc522); phase=6; }
    } else {
     TheronV1NativeTileEntryResult r=theron_v1_native_scene_tile_entry_step(&tile,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_TILE_ENTRY_INVALID && cycles>0);
     if(r==THERON_NATIVE_TILE_ENTRY_EMPTY || r==THERON_NATIVE_TILE_ENTRY_PLANES) {
      CHECK(cpu.pc==(r==THERON_NATIVE_TILE_ENTRY_EMPTY?0xc612:0xc64d)); phase=0;
     }
    }
   }
   CHECK(phase==0 && n<5000);
   /* Continue the actual tile branch with the startup frame intact. */
   TheronV1NativeSceneTilePlanesSource planes;
   TheronV1NativeSceneTileAddressSource address;
   TheronV1NativeSceneVdcKernelSource kernel;
   TheronV1NativeSceneTileCursorSource cursor;
   CHECK(theron_v1_native_scene_tile_planes_read(raw,(size_t)len,md5,&planes));
   CHECK(theron_v1_native_scene_tile_address_read(raw,(size_t)len,md5,&address));
   CHECK(theron_v1_native_scene_vdc_kernel_read(raw,(size_t)len,md5,&kernel));
   CHECK(theron_v1_native_scene_tile_cursor_read(raw,(size_t)len,md5,&cursor));
   phase=cpu.pc==0xc612u?10u:7u; n=0;
   while(phase && n++<10000) {
    CHECK(theron_v1_startup_sprite_tile_frame(&bus,&cpu,jp,bank));
    if(n==1) {
     for(unsigned a=0x1e2;a<=0x1e4;a++) {
      ram[a]^=1; CHECK(!theron_v1_startup_sprite_tile_frame(&bus,&cpu,jp,bank)); ram[a]^=1;
     }
    }
    if(phase==7u) {
     TheronV1NativeTilePlanesResult r=theron_v1_native_scene_tile_planes_step(&planes,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_TILE_PLANES_INVALID && cycles>0);
     if(r==THERON_NATIVE_TILE_PLANES_READY) { CHECK(cpu.pc==0xc6b2); phase=8; }
    } else if(phase==8u) {
     TheronV1NativeTileAddressResult r=theron_v1_native_scene_tile_address_step(&address,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_TILE_ADDRESS_INVALID && cycles>0);
     if(r==THERON_NATIVE_TILE_ADDRESS_TRANSFER) { CHECK(cpu.pc==0xc70d); phase=9; }
    } else if(phase==9u) {
     TheronV1NativeVdcKernelResult r=theron_v1_native_scene_vdc_kernel_step(&kernel,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_VDC_KERNEL_INVALID && cycles>0);
     if(r==THERON_NATIVE_VDC_KERNEL_DONE) { CHECK(cpu.pc==0xc71a); phase=10; }
    } else {
     TheronV1NativeTileCursorResult r=theron_v1_native_scene_tile_cursor_step(&cursor,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_TILE_CURSOR_INVALID && cycles>0);
     if(r==THERON_NATIVE_TILE_CURSOR_RETURN) { CHECK(cpu.pc==0xc525 && cpu.sp==0xdf); phase=0; }
    }
   }
   CHECK(phase==0 && n<10000);
   TheronV1NativeSceneRowCallSource row;
   TheronV1NativeSceneRowResumeSource resume;
   CHECK(theron_v1_native_scene_row_call_read(raw,(size_t)len,md5,&row));
   CHECK(theron_v1_native_scene_row_resume_read(raw,(size_t)len,md5,&resume));
   /* Exercise the live row loop and its return, with the bitmap caller
    * and startup frame still on the hardware stack. */
   CHECK(cpu.pc==0xc525 && cpu.sp==0xdf);
   TheronV1ColdCpu row_start=cpu;
   uint8_t row_ram[8192],row_code[8192],row_mpr[8];
   memcpy(row_ram,ram,sizeof row_ram); memcpy(row_code,cd+8192,sizeof row_code);
   memcpy(row_mpr,bus.mpr,sizeof row_mpr);
   ram[0xc4]=2;
   CHECK(theron_v1_startup_sprite_row_frame(&bus,&cpu,jp,bank));
   CHECK(theron_v1_native_scene_row_call_step(&row,&bus,&cpu,&cycles)==THERON_NATIVE_ROW_CALL_STEP);
   CHECK(theron_v1_native_scene_row_call_step(&row,&bus,&cpu,&cycles)==THERON_NATIVE_ROW_CALL_TILE &&
    cpu.pc==0xc522 && cpu.sp==0xdf);
   memcpy(ram,row_ram,sizeof row_ram); memcpy(cd+8192,row_code,sizeof row_code);
   memcpy(bus.mpr,row_mpr,sizeof row_mpr); cpu=row_start;
   for(unsigned a=0x1e2;a<=0x1e4;a++) {
    ram[a]^=1; CHECK(!theron_v1_startup_sprite_row_frame(&bus,&cpu,jp,bank)); ram[a]^=1;
   }
   /* Selected C7 startup retains a different outer frame from the
    * reference mapper. Execute the real row callback and reverse
    * trampoline with the live selected-frame shape. */
   {
    memcpy(ram,row_ram,sizeof row_ram); memcpy(cd+8192,row_code,sizeof row_code);
    memcpy(bus.mpr,row_mpr,sizeof row_mpr); cpu=row_start;
    const uint8_t selected[]={
     jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
     jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
     jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
     jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    memcpy(ram+0x1e7,selected,sizeof selected);
    ram[0xc4]=1;
    unsigned steps=0; bool restored=false;
    while(cpu.pc!=0xc52eu && steps++<2000) {
     CHECK(theron_v1_startup_sprite_row_frame(&bus,&cpu,jp,bank));
     if(cpu.pc==(jp?0x4622u:0x4628u)) {
      CHECK(theron_v1_startup_sprite_row_restore(&bus,&cpu,jp,bank));
      restored=true;
      for(unsigned a=0x1e7;a<=0x1ff;a++) {
       ram[a]^=1; CHECK(!theron_v1_startup_sprite_row_restore(&bus,&cpu,jp,bank)); ram[a]^=1;
      }
     }
     TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(&row,&bus,&cpu,&cycles);
     CHECK(r==THERON_NATIVE_ROW_CALL_STEP || r==THERON_NATIVE_ROW_CALL_RETURN);
    }
    CHECK(steps<2000 && restored && cpu.pc==0xc52e && cpu.sp==0xdf && bus.mpr[6]==0x69);
    CHECK(theron_v1_native_scene_row_resume_step(&resume,&bus,&cpu,&cycles)==THERON_NATIVE_ROW_RESUME_STEP &&
     cpu.pc==0xc530 && cycles==4);
   }
   for(unsigned selected_frame=0;selected_frame<2;selected_frame++)
   for(unsigned mode=0;mode<2;mode++) {
   memcpy(ram,row_ram,sizeof row_ram); memcpy(cd+8192,row_code,sizeof row_code);
   memcpy(bus.mpr,row_mpr,sizeof row_mpr); cpu=row_start;
   if(selected_frame) {
    const uint8_t selected[]={
     jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
     jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
     jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
     jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    memcpy(ram+0x1e7,selected,sizeof selected);
    ram[1]=jp?0x52u:0x58u; ram[2]=0x49u;
   }
   ram[0xc4]=1; n=0; phase=11;
   bool saw_return=false,saw_skip=false,saw_row=false,saw_row_restore=false;
   while(phase && n++<3000) {
    CHECK(phase>=15 ? theron_v1_startup_sprite_post_frame(&bus,&cpu,jp) :
     theron_v1_startup_sprite_row_frame(&bus,&cpu,jp,bank));
    if(phase==11) {
     if(cpu.pc==(jp?0x4622u:0x4628u)) {
      CHECK(theron_v1_startup_sprite_row_restore(&bus,&cpu,jp,bank));
      saw_row_restore=true;
      for(unsigned a=0x1dd;a<=0x1df;a++) {
       ram[a]^=1; CHECK(!theron_v1_startup_sprite_row_restore(&bus,&cpu,jp,bank)); ram[a]^=1;
      }
      bus.mpr[6]^=1; CHECK(!theron_v1_startup_sprite_row_restore(&bus,&cpu,jp,bank)); bus.mpr[6]^=1;
      cpu.pc++; CHECK(!theron_v1_startup_sprite_row_restore(&bus,&cpu,jp,bank)); cpu.pc--;
     }
     TheronV1NativeRowCallResult r=theron_v1_native_scene_row_call_step(&row,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_ROW_CALL_INVALID && cycles>0);
     if(r==THERON_NATIVE_ROW_CALL_RETURN) { CHECK(cpu.pc==0xc52e && cpu.sp==0xdf); saw_return=true; phase=12; }
     else if(r==THERON_NATIVE_ROW_CALL_FAR) { CHECK(false); }
     else CHECK(r==THERON_NATIVE_ROW_CALL_STEP);
    } else if(phase==13) {
     TheronV1NativeBitmapSetupResult r=theron_v1_native_scene_bitmap_setup_step(&bitmap,&bus,&cpu,&cycles);
     CHECK(r==THERON_NATIVE_BITMAP_SETUP_STEP && cycles>0);
     if(cpu.pc==0xc540) { if(mode) ram[0x8e]=1; phase=12; }
    } else if(phase==15) {
     CHECK(theron_v1_startup_sprite_post_frame(&bus,&cpu,jp));
     uint16_t at=cpu.pc;
     if(at==0xc1f4u || at==0xc1f5u) {
      CHECK(theron_v1_startup_sprite_restore_frame(&bus,&cpu,jp,bank));
      if(at==0xc1f4u) {
       ram[0x1e4]^=1; CHECK(!theron_v1_startup_sprite_restore_frame(&bus,&cpu,jp,bank)); ram[0x1e4]^=1;
      } else {
       cpu.a^=1; CHECK(!theron_v1_startup_sprite_restore_frame(&bus,&cpu,jp,bank)); cpu.a^=1;
      }
     }
     TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
     CHECK(r==THERON_NATIVE_FAR_STEP && cycles>0);
     if(at==0xc1f4) CHECK(cpu.pc==0xc1f5 && cpu.sp==0xe4 && cpu.a==bank && cycles==4);
     if(at==0xc1f5) CHECK(cpu.pc==0xc1f7 && bus.mpr[5]==bank && cycles==5);
     if(cpu.pc==far.resume_pc) {
      CHECK(cpu.sp==0xe4);
      phase=16;
     }
    } else if(phase==16) {
     uint8_t extent=ram[0x72b];
     uint16_t target=(uint16_t)((selected_frame ?
      (jp?0x4952u:0x4958u) : (jp?0x49e3u:0x49e9u))+extent);
     CHECK(theron_v1_startup_sprite_resume_frame(&bus,&cpu,jp,target));
     TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_FAR_INVALID && cycles>0);
     if(r==THERON_NATIVE_FAR_RETURN) { CHECK(cpu.pc==target && cpu.sp==0xe6); phase=0; }
    } else {
     TheronV1NativeRowResumeResult r=theron_v1_native_scene_row_resume_step(&resume,&bus,&cpu,&cycles);
     CHECK(r!=THERON_NATIVE_ROW_RESUME_INVALID && cycles>0);
     if(r==THERON_NATIVE_ROW_RESUME_RETURN) { CHECK(cpu.pc==0xc1f4 && cpu.sp==0xe3); phase=15; }
     else if(r==THERON_NATIVE_ROW_RESUME_SKIP) { CHECK(cpu.pc==0xc597); saw_skip=true; phase=13; }
     else if(r==THERON_NATIVE_ROW_RESUME_ROW) { CHECK(cpu.pc==0xc518); saw_row=true; phase=0; }
    }
   }
   CHECK(phase==0 && n<3000 && saw_row_restore && saw_return && saw_skip && saw_row==!mode);
   CHECK(mode ? cpu.pc==(uint16_t)((selected_frame ?
    (jp?0x4952u:0x4958u) : (jp?0x49e3u:0x49e9u))+ram[0x72b]) :
    cpu.pc==0xc518);
   if(mode && !selected_frame) {
    uint16_t base=jp?0x49e8u:0x49eeu;
    CHECK(cpu.pc==base && cpu.sp==0xe6 && ram[0x72b]==5);
    unsigned off=base&8191u;
    for(unsigned i=0;i<21;i++) {
     cd[off+i]^=1;
     CHECK(!theron_v1_startup_sprite_suffix_step(&bus,&cpu,&cycles,jp));
     cd[off+i]^=1;
    }
    for(unsigned i=0x1e8;i<=0x1ff;i++) {
     ram[i]^=1; CHECK(!theron_v1_startup_sprite_suffix_step(&bus,&cpu,&cycles,jp)); ram[i]^=1;
    }
    for(unsigned i=0;i<sizeof vdc.vram;i++) vdc.vram[i]=(uint8_t)(i*13u+7u);
    unsigned steps=0; uint8_t expected[128];
    while(cpu.pc!=base+19u && steps++<10) {
     unsigned at=cpu.pc-base;
     TheronV1ColdCpu before=cpu;
     if(at==10) {
      Theron_V1_VdcDevice ref=vdc;
      for(unsigned i=0;i<128;i++)
       CHECK(theron_v1_vdc_device_read_vrr(&ref,(uint8_t)(2u+(i&1u)),&expected[i]));
     }
     if(!theron_v1_startup_sprite_suffix_step(&bus,&cpu,&cycles,jp)) {
      fprintf(stderr,"suffix failed jp=%d pc=%04x sp=%02x p=%02x mpr=%02x %02x %02x %02x %02x %02x %02x %02x stack=%02x %02x %02x %02x\n",
       jp,cpu.pc,cpu.sp,cpu.p,bus.mpr[0],bus.mpr[1],bus.mpr[2],bus.mpr[3],bus.mpr[4],bus.mpr[5],bus.mpr[6],bus.mpr[7],
       ram[0x1e7],ram[0x1e8],ram[0x1e9],ram[0x1ea]); goto done;
     }
     if(at==10) {
      CHECK(cycles==785 && cpu.a==before.a && cpu.x==before.x &&
       cpu.y==before.y && cpu.p==before.p && cpu.sp==before.sp);
      CHECK(!memcmp(ram+(jp?0xefc:0xefd),expected,128));
     }
    }
    CHECK(steps==7 && cpu.pc==(jp?0x49fbu:0x4a01u) && cpu.sp==0xe6);
   }
   }
   memcpy(cd+8192,saved_code,sizeof saved_code); memcpy(bus.mpr,mpr,8);
  }
  memcpy(ram,saved_ram,sizeof saved_ram); cpu=saved;
  /* Exercise both carry outcomes in the live inline extent. */
  for(unsigned extent=4u;extent<=64u;extent+=60u) {
   uint8_t oldlo=ram[0x1e5],oldhi=ram[0x1e6];
   ram[0x72b]=(uint8_t)extent; cpu.p|=2u;
   uint16_t target=(uint16_t)((jp?0x49e3u:0x49e9u)+extent);
   unsigned n=0;
   while(cpu.pc!=far.resume_pc && n++<20) {
    CHECK(theron_v1_startup_sprite_post_frame(&bus,&cpu,jp));
    CHECK(theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles)==THERON_NATIVE_FAR_STEP);
   }
   CHECK(n<20 && cpu.pc==far.resume_pc && cpu.sp==0xe4u);
   while(n++<40) {
    CHECK(theron_v1_startup_sprite_resume_frame(&bus,&cpu,jp,target));
    if(cpu.pc==far.resume_pc) {
     ram[0x1e8]^=1; CHECK(!theron_v1_startup_sprite_resume_frame(&bus,&cpu,jp,target)); ram[0x1e8]^=1;
     ram[1]^=1; CHECK(!theron_v1_startup_sprite_resume_frame(&bus,&cpu,jp,target)); ram[1]^=1;
    }
    TheronV1NativeSceneFarCallResult r=
     theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
    CHECK(r!=THERON_NATIVE_FAR_INVALID);
    if(r==THERON_NATIVE_FAR_RETURN) break;
   }
   CHECK(n<40 && cpu.pc==target && cpu.sp==0xe6);
   CHECK(ram[1]==oldlo && ram[2]==oldhi);
   memcpy(ram,saved_ram,sizeof saved_ram); cpu=saved;
  }
  cd[8192u+(0xc1e5u&8191u)]^=1;
  CHECK(theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles)==THERON_NATIVE_FAR_INVALID);
  cd[8192u+(0xc1e5u&8191u)]^=1;
  count=0;
  while(count++<100) {
   CHECK(theron_v1_startup_sprite_post_frame(&bus,&cpu,jp));
   ram[0x1e8]^=1; CHECK(!theron_v1_startup_sprite_post_frame(&bus,&cpu,jp)); ram[0x1e8]^=1;
   TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
   CHECK(r!=THERON_NATIVE_FAR_INVALID && cycles>0);
   if(r==THERON_NATIVE_FAR_DRAW) { CHECK(cpu.pc==0xc515 && cpu.sp==0xe1); break; }
   if(cpu.pc==far.resume_pc) { CHECK(cpu.sp==0xe4); break; }
  }
  CHECK(count<100);
 }
 /* The live US renderer reaches $C200 with its $CE16/$CDF8
  * return frames and the saved $A21C pointer. */
 if(!jp) {
  bus.mpr[3]=0x74; bus.mpr[4]=0x7b; bus.mpr[5]=0x70; bus.mpr[6]=0x69;
  const uint8_t frame[]={0x16,0xce,0xf8,0xcd,0x1c,0xa2,0x07,0x0d,0x4b,0xb3,0xaa,0xb0};
  memcpy(ram+0x1ee,frame,sizeof frame);
  ram[1]=0x42; ram[2]=0xaf; ram[3]=0xf7; ram[4]=0xcd;
  unsigned af=8u*8192u+(0xaf40u&8191u);
  cd[af]=0x20; cd[af+1]=0xf4; cd[af+2]=0xcd;
  cpu=(TheronV1ColdCpu){.pc=0xc200,.sp=0xed,.p=0x10};
  for(unsigned i=0;i<sizeof frame;i++) {
   if(i==5 || i==7 || i==10) continue;
   ram[0x1eeu + i]^=1;
   CHECK(!theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,false));
   ram[0x1eeu + i]^=1;
  }
  CHECK(theron_v1_startup_sprite_target_step(&bus,&cpu,&cycles,false) &&
   cpu.pc==0xc202 && cpu.sp==0xed && cycles==4);
 }
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US startup mapper and $C1DF prefix"); return 0;
}
