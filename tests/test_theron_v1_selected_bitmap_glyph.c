#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_selected_caller.h"
#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_startup_46f9_caller.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t test_read(void *ctx,uint16_t a)
{ uint8_t v=0; (void)theron_v1_scene_cold_bus_read(ctx,a,&v); return v; }
static void test_write(void *ctx,uint16_t a,uint8_t v)
{ (void)theron_v1_scene_cold_bus_write(ctx,a,v); }
static bool io_read(void *,uint32_t,uint8_t *);
static bool io_write(void *,uint32_t,uint8_t);
static void word(uint8_t *r,unsigned off,uint16_t v)
{ r[off]=(uint8_t)v; r[off+1]=(uint8_t)(v>>8); }
static bool io_read(void *ctx,uint32_t a,uint8_t *v)
{ (void)ctx; (void)a; *v=0; return true; }
static bool io_write(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)a; (void)v; return true; }
bool glyph_test_scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
int main(void)
{
 const char *path=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 if(!path) return 77;
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
 uint8_t *raw=malloc(n),*cd=calloc(1,262144),ram[8192]={0},backup[2048]={0};
 assert(raw && cd && fread(raw,1,n,f)==(size_t)n); fclose(f);
 TheronV1StartupFarSource far;
 assert(theron_v1_startup_far_source_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&far));
 TheronV1SelectedBitmapSource s; TheronV1SelectedRectAddressSource rect;
 TheronV1SelectedPixelSource pixel;
 assert(theron_v1_selected_pixel_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&pixel));
 assert(theron_v1_selected_bitmap_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&s));
 assert(theron_v1_selected_rect_address_read(raw,n,THERON_TRACK02_MD5_JP_BIN,&rect));
 for(unsigned i=0;i<9;i++)
  assert(scene_media_copy_user(raw,n,THERON_TRACK02_MD5_JP_BIN,
         0x81800u+i*8192u,cd+i*8192u,8192));
 free(raw);
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
 TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0}; uint8_t control=0;
 extern bool glyph_test_scan(void *,TheronV1HostScanEvent,unsigned,int);
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,glyph_test_scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x75,0x70,0x6d,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,io_read,io_write,NULL};
 TheronV1SceneColdMappedBus bus;
 assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 const uint8_t anchors[]={0xcf,0xd0,0xd2,0xe8,0xdb};
 for(unsigned k=0;k<sizeof anchors;k++) {
  memset(ram+0x100,0,256);
  uint8_t sp=anchors[k]; unsigned a=0x100u+sp;
  if(sp==0xdb) {
   const uint8_t nested[]={0x3a,0xda,0x71,0x21,0x46,0x6a,0xed,0x5d,
      0x17,0xa4,0x2e,0xa1,0x00,0x00,0xaa,0xa4,0x00,0x1b,0x5e,
      0x75,0x70,0x00,0x00,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,
      0x69,0x04,0x42,0x3f,0x40};
   memcpy(ram+a+1,nested,sizeof nested);
  } else if(sp==0xe8) {
   const uint8_t direct[]={0x3a,0xda,0x70,0x21,0x46,0x6a,0xed,0x5d,
    0x18,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,
    0x04,0x42,0x3f,0x40};
   memcpy(ram+a+1,direct,sizeof direct);
  } else {
  ram[a+3]=0x71; word(ram,a+4,0x4621); ram[a+6]=0x6b;
  word(ram,a+7,0x5deb); word(ram,a+9,0xa417);
  word(ram,a+11,0xa12e); word(ram,a+14,0xa4aa);
  }
  word(ram,1,0xda3a);
  TheronV1ColdCpu cpu={0xb92a,0x55,0x12,0x34,0,sp};
  unsigned cycles=0;
  assert(theron_v1_selected_bitmap_glyph_owns(&bus,&cpu,true));
  if(sp==0xe8) {
   TheronV1ColdCpu entry={0xb920,0x55,0x12,0x34,0,sp};
   TheronV1NativeLoadedTia tia={0};
   assert(theron_v1_startup_row_bitmap_owns(&bus,&entry,true));
   assert(theron_v1_startup_row_bitmap_begin(&tia,&bus,&entry,true,3));
   for(unsigned j=1;j<=23;j++) {
    ram[a+j]^=1;
    assert(!theron_v1_startup_row_bitmap_owns(&bus,&entry,true));
    ram[a+j]^=1;
   }
  }
  if(sp==0xe8 || sp==0xdb) {
   /* The inline helper consumed the return and reused its bytes for
    * saved X/Y before jumping to $B92A. */
   ram[a+1]=0; ram[a+2]=0;
   word(ram,3,0xb92a);
   assert(theron_v1_selected_bitmap_glyph_owns(&bus,&cpu,true));
  }
  for(unsigned i=3;i<=15;i++) {
   if((sp==0xdb && (i==13 || i==14)) || (i==13 && sp!=0xe8)) continue;
   ram[a+i]^=1;
   assert(!theron_v1_selected_bitmap_body_step(&s,&bus,&cpu,&cycles));
   ram[a+i]^=1;
  }
  /* Both sentinels, horizontal/vertical nonzero and the rectangle JSR. */
  for(unsigned mode=0;mode<3;mode++) {
   uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
   uint8_t v=0;
   assert(theron_v1_scene_cold_bus_read(&bus,0xda3du,&v));
   /* Exercise actual source bytes for the normal case. Other modes
    * provide a controlled pointer into writable RAM. */
   unsigned off=5u*8192u+(0x1a3au&8191u);
   uint8_t original[3]; memcpy(original,cd+off+3,3);
   if(mode) {
    /* Set the selected source stream at its real mapped address. */
    cd[off+3]=2; cd[off+4]=mode==1?0:3; cd[off+5]=4;
   }
   cpu=(TheronV1ColdCpu){0xb92a,0x55,0x12,0x34,0,sp};
   unsigned steps=0,total=0;
   while(cpu.pc!=0xb8c3 && cpu.pc!=0xb946 && cpu.pc!=0xb985 && steps++<100) {
    if(!theron_v1_selected_bitmap_body_step(&s,&bus,&cpu,&cycles)) { fprintf(stderr,"FAIL pc=%04x sp=%02x mode=%u k=%u\n",cpu.pc,cpu.sp,mode,k); abort(); }
    total+=cycles;
   }
   assert(steps<100 && total);
   if(cpu.pc==0xb8c3) {
    while(cpu.pc!=0xb946 && steps++<150)
     if(!theron_v1_selected_bitmap_body_step(&s,&bus,&cpu,&cycles)) { fprintf(stderr,"FAIL pc=%04x sp=%02x mode=%u k=%u\n",cpu.pc,cpu.sp,mode,k); abort(); }
    assert(cpu.pc==0xb946 && cpu.sp==sp);
   } else assert(cpu.sp==sp);
   if(cpu.pc==0xb946 || cpu.pc==0xb985) {
    unsigned guard=0;
    while(cpu.pc!=0xb9a1 && cpu.pc!=0xda40 && guard++<300) {
     TheronV1NativeLoadedTia tia={0};
     if(cpu.pc==0xb952 || cpu.pc==0xb8f8 || cpu.pc==0xb90c || cpu.pc==0xb985) {
      bool ok=cpu.pc==0xb985 ?
       theron_v1_selected_bitmap_zero_begin(&s,&tia,&bus,&cpu,3) :
       theron_v1_selected_bitmap_glyph_tii_begin(&s,&tia,&bus,&cpu,3);
      assert(ok);
      uint64_t before=line.master.elapsed_master;
      TheronV1NativeTiaResult tr;
      do { tr=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,1000); }
      while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
      assert(tr==THERON_NATIVE_TIA_DONE);
      assert(line.master.elapsed_master-before==(17u+6u*(tia.len))*3u);
     } else {
      assert(theron_v1_selected_bitmap_tail_step(&rect,&s,&bus,&cpu,&cycles) && cycles);
     }
    }
    assert(guard<300 && (cpu.pc==0xb9a1 || cpu.pc==0xda40));
    if(cpu.pc==0xb9a1) {
     unsigned count=0;
     while(cpu.pc!=0xb9cd && count++<100) {
      TheronV1NativeLoadedTia tia={0};
      if(cpu.pc==0xb9bc || cpu.pc==0xb9c5) {
       assert(theron_v1_selected_pixel_transfer_begin(&tia,&pixel,&bus,&cpu,3));
       TheronV1NativeTiaResult tr;
       do { tr=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,1000); }
       while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
       assert(tr==THERON_NATIVE_TIA_DONE);
      } else assert(theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&cycles) && cycles);
     }
     assert(count<100 && cpu.pc==0xb9cd && cpu.sp==(uint8_t)(sp-2u));
     count=0;
     while(cpu.pc!=0xb95b && count++<1000) {
      TheronV1NativeLoadedTia tia={0};
      if(cpu.pc==0xb9f3 || cpu.pc==0xb9fc) {
       assert(theron_v1_selected_bitmap_transfer_begin(&s,&tia,&bus,&cpu,3));
       TheronV1NativeTiaResult tr;
       do { tr=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,1000); }
       while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
       assert(tr==THERON_NATIVE_TIA_DONE);
      } else if(cpu.pc>=0xba05 && cpu.pc<=0xba49) {
       if (cpu.pc==0xba05) {
        uint8_t anchor=0;
        assert(theron_v1_selected_bitmap_glyph_frame(&bus,true,&anchor));
        assert(cpu.sp==(uint8_t)(anchor-4u));
        assert(bus.mpr[6]==0x6d);
       }
       assert(theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&cycles) && cycles);
      }
      else assert(theron_v1_selected_bitmap_mask_step(&s,&bus,&cpu,&cycles) && cycles);
     }
     assert(count<1000 && cpu.pc==0xb95b && cpu.sp==sp);
    }
   }
   memcpy(ram,saved,sizeof saved);
   memcpy(cd+off+3,original,3);
  }
 }
 /* The live $59B6 indexed jump can select $DA40, a second JSR
  * $B920. Its inline helper consumes $DA42, not $DA3A. */
 for(unsigned nested=0;nested<2;nested++) {
  memset(ram+0x100,0,256);
  bus.mpr[5]=0x70;
  uint8_t sp=nested?0xdb:0xe8;
  const uint8_t frame[]={0x70,0x21,0x46,0x6a,0xed,0x5d,0x18,0xce,
   0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
  if(nested) {
   const uint8_t deep[]={0x71,0x21,0x46,0x6a,0xed,0x5d,0x17,0xa4,0x2e,0xa1,
    0x00,0x00,0xaa,0xa4,0x00,0x1b,0x5e,0x75,0x70,0x00,0x00,
    0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
   memcpy(ram+0x1de,deep,sizeof deep);
   word(ram,0x1dc,0xda3a);
  } else memcpy(ram+0x1eb,frame,sizeof frame); /* $4036 is authenticated CD RAM. */
  /* $59B6 jumps through the restored helper pointer. $01/$02
   * no longer holds the glyph caller after the helper's two PLA/STAs. */
  for(unsigned k=0;k<3;k++) {
   uint16_t target=k==0?0xda40u:k==1?0xda48u:0xda49u;
   if(!nested) word(ram,0x1e9,0);
   word(ram,1,0x1234); word(ram,3,target);
   TheronV1ColdCpu jump={.pc=0x59b6,.sp=(uint8_t)(sp+2u)};
   unsigned ncycles=0;
   bool ok=theron_v1_selected_bitmap_tail_step(&rect,&s,&bus,&jump,&ncycles);
   assert(ok==(k<2));
   if(ok) assert(jump.pc==target && ncycles==7);
  }
  word(ram,3,0xda40);
  /* A stale $DA42 pointer must not override a new $DA3A JSR. */
  if(!nested) word(ram,0x1e9,0xda3a);
  word(ram,1,0xda42);
  TheronV1ColdCpu first={.pc=0xb920,.sp=sp};
  TheronV1NativeLoadedTia first_tia={0};
  assert(theron_v1_startup_row_bitmap_owns(&bus,&first,true));
  assert(theron_v1_startup_row_bitmap_begin(&first_tia,&bus,&first,true,3));
  if(!nested) {
  /* The second glyph uses $DA42 as its inline caller pointer. The
   * same clocked TII instructions remain live after that call. */
  {
   uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
   ram[0x1e9]=ram[0x1ea]=0; word(ram,1,0xda42);
   word(ram,0x1e7,0xb947);
   ram[0xaa]=0x12; ram[0xab]=0x34;
   for(unsigned k=0;k<3;k++) {
    TheronV1ColdCpu transfer={.pc=k==0?0xb8f8:k==1?0xb90c:0xb952,
      .sp=k==2?0xe8:0xe6};
    TheronV1NativeLoadedTia tt={0};
    assert(theron_v1_selected_bitmap_tail_owns(&s,&bus,&transfer));
    assert(theron_v1_selected_bitmap_glyph_tii_begin(&s,&tt,&bus,&transfer,3));
    uint64_t before=line.master.elapsed_master;
    TheronV1NativeTiaResult tr;
    do { tr=theron_v1_native_loaded_tia_step(&tt,&bus,&transfer,&clock,1000); }
    while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
    assert(tr==THERON_NATIVE_TIA_DONE && line.master.elapsed_master-before==29u*3u);
    assert(transfer.pc==(k==0?0xb8ff:k==1?0xb913:0xb959));
   }
   TheronV1ColdCpu transfer={.pc=0xb8f8,.sp=0xe6};
   TheronV1NativeLoadedTia tt={0};
   word(ram,1,0xda43);
   assert(!theron_v1_selected_bitmap_glyph_tii_begin(&s,&tt,&bus,&transfer,3));
   word(ram,1,0xda42); word(ram,0x1e7,0xb948);
   assert(!theron_v1_selected_bitmap_glyph_tii_begin(&s,&tt,&bus,&transfer,3));
   memcpy(ram,saved,sizeof saved);
  }
  }
  ram[0x100u|(uint8_t)(sp+1u)]=ram[0x100u|(uint8_t)(sp+2u)]=0; word(ram,1,0xda3a);
  TheronV1ColdCpu cpu={.pc=0xda40,.sp=(uint8_t)(sp+2u)}; unsigned cycles=0;
  assert(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,true));
  assert(cpu.pc==0xb920 && cpu.sp==sp && cycles==7);
  assert(theron_v1_startup_row_bitmap_owns(&bus,&cpu,true));
  TheronV1NativeLoadedTia tia={0};
  assert(theron_v1_startup_row_bitmap_begin(&tia,&bus,&cpu,true,3));
  TheronV1NativeTiaResult tr;
  do { tr=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,1000); }
  while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
  assert(tr==THERON_NATIVE_TIA_DONE && cpu.pc==0xb927);
  unsigned steps=0;
  while(cpu.pc!=0xb92a && steps++<40)
   assert(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,true) && cycles);
  assert(steps<40 && ram[1]==0x42 && ram[2]==0xda);
  assert(theron_v1_selected_bitmap_glyph_owns(&bus,&cpu,true));
  assert(theron_v1_selected_bitmap_body_step(&s,&bus,&cpu,&cycles) && cycles);
  /* The bitmap helper consumed its JSR. The second glyph resumes at
   * $DA48 after the bitmap's indirect jump, then restores MPR5. */
  /* The rectangle helper restored the earlier $01/$02 before
   * jumping to $DA48. $03/$04 retain the actual return target. */
  word(ram,1,0x1234); word(ram,3,0xda48);
  cpu.pc=0x59b6; cpu.sp=(uint8_t)(sp+2u);
  assert(theron_v1_selected_bitmap_tail_step(&rect,&s,&bus,&cpu,&cycles));
  assert(cpu.pc==0xda48 && cycles==7);
  cpu.sp=(uint8_t)(sp+2u);
  assert(theron_v1_selected_bitmap_tail_step(&rect,&s,&bus,&cpu,&cycles));
  assert(cpu.pc==0xda49 && cpu.sp==(uint8_t)(sp+3u) && cpu.a==(nested?0x71:0x70) && cycles==4);
  assert(theron_v1_selected_bitmap_tail_step(&rect,&s,&bus,&cpu,&cycles));
  assert(cpu.pc==0xda4b && bus.mpr[5]==(nested?0x71:0x70) && cycles==5);
  assert(theron_v1_selected_bitmap_tail_step(&rect,&s,&bus,&cpu,&cycles));
  assert(cpu.pc==0x4622 && cpu.sp==(uint8_t)(sp+5u) && cycles==7);
  if (!nested) {
   uint8_t saved_ram[8192],saved_mpr[8]; memcpy(saved_ram,ram,sizeof ram); memcpy(saved_mpr,bus.mpr,8);
   TheronV1SystemIrq1Cpu c={.core={cpu.pc,cpu.p,cpu.sp},.a=cpu.a,.x=cpu.x,.y=cpu.y};
   TheronV1HostCpuIrqBus io={.context=&bus,.read=test_read,.peek=test_read,.write=test_write};
   assert(theron_v1_startup_far_return_step(&far,0x6bu,&c,bus.mpr,&io)==THERON_START_FRET_INVALID);
   for(unsigned i=0;i<5;i++) {
    TheronV1StartupFarReturn r=theron_v1_startup_far_return_step(&far,0x6a,&c,bus.mpr,&io);
    if(r!=(i==4?THERON_START_FRET_CALLER:THERON_START_FRET_STEP)) {
     fprintf(stderr,"return failed i=%u pc=%04x sp=%02x p=%02x mpr6=%02x\n",i,c.core.pc,c.core.sp,c.core.p,bus.mpr[6]); abort();
    }
   }
   assert(c.core.pc==0x5dee && c.core.sp==0xf0 && bus.mpr[6]==0x6a);
   ram[0x1f3]^=1u;
   assert(!theron_v1_startup_selected_glyph_resume_step(&far,&c,bus.mpr,&io,&cycles));
   ram[0x1f3]^=1u;
   assert(theron_v1_startup_selected_glyph_resume_step(&far,&c,bus.mpr,&io,&cycles));
   assert(c.core.pc==0xce19 && c.core.sp==0xf2 && cycles==7);
   ram[0]=0x68; /* live mapper base at $2000 */
   TheronV1ColdCpu cc={c.core.pc,c.a,c.x,c.y,c.core.p,c.core.sp};
   unsigned steps=0;
   while(cc.pc!=0xce2cu && steps++<2000) {
    if(!theron_v1_startup_selected_caller_step(&bus,&cc,true,&cycles)) {
     fprintf(stderr,"caller failed a=%02x p=%02x x=%02x y=%02x pc=%04x sp=%02x mpr3=%02x\n",cc.a,cc.p,cc.x,cc.y,cc.pc,cc.sp,bus.mpr[3]); abort();
    }
   }
   assert(cc.pc==0xce2c && steps<2000);
   fprintf(stderr,"PASS direct DA48->4622->5DEE->CE19 selected caller to CE2C steps=%u\n",steps);
   memcpy(ram,saved_ram,sizeof ram); memcpy(bus.mpr,saved_mpr,8);
  }
  uint8_t *code=cd+5u*8192u+(0xda40u&8191u);
  code[0]^=1; assert(!theron_v1_selected_bitmap_glyph_owns(&bus,&cpu,true)); code[0]^=1;
 }
 free(vdc); free(cd); puts("PASS: authentic JP glyph bitmap body"); return 0;
}
