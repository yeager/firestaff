#include "theron_v1_startup_46f9_caller.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
 ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8);
}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static void bitmap(TheronV1SceneColdMappedBus *bus,uint8_t *ram,uint8_t *cd,bool jp,bool direct)
{
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
 TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0}; uint8_t control=0;
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 bus->mpr[3]=0x6b; bus->mpr[5]=0x70; bus->mpr[6]=0x6b;
 uint8_t sp=direct?0xe9:0xea;
 if(direct) {
  word(ram,sp,1,jp?0xc800:0xc80e);
  word(ram,sp,3,jp?0x4577:0x457d); word(ram,sp,5,jp?0x4621:0x4627);
  ram[0x1f0]=0x6a; word(ram,sp,8,jp?0xce0b:0xce1e);
  word(ram,sp,10,jp?0x4577:0x457d); word(ram,sp,12,jp?0xcca9:0xccbc);
  word(ram,sp,14,jp?0x4577:0x457d); word(ram,sp,16,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; word(ram,sp,19,jp?0x4204:0x4207); word(ram,sp,21,0x403f);
 } else {
  word(ram,sp,1,jp?0x4c50:0x4c56); ram[0x1ed]=0x83;
  word(ram,sp,4,jp?0xcd0a:0xcd18);
 }
 TheronV1ColdCpu cpu={jp?0xb920:0xb9a3,0x53,0x86,0x91,3,sp};
 TheronV1NativeLoadedTia tia={0}; unsigned cycles=0;
 assert(theron_v1_startup_row_bitmap_owns(bus,&cpu,jp));
 for(unsigned i=1;i<=(direct?22u:5u);i++) {
  if(!direct && i==3) continue;
  unsigned a=0x100u|((sp+i)&255u); ram[a]^=1;
  assert(!theron_v1_startup_row_bitmap_begin(&tia,bus,&cpu,jp,3)); ram[a]^=1;
 }
 for(unsigned i=0;i<10;i++) {
  unsigned a=8u*8192u+(cpu.pc&8191u)+i; cd[a]^=1;
  assert(!theron_v1_startup_row_bitmap_begin(&tia,bus,&cpu,jp,3)); cd[a]^=1;
 }
 uint8_t expected[21]; memcpy(expected,ram+0xa7,sizeof expected);
 assert(theron_v1_startup_row_bitmap_begin(&tia,bus,&cpu,jp,3));
 TheronV1NativeTiaResult r;
 do { r=theron_v1_native_loaded_tia_step(&tia,bus,&cpu,&clock,1000); }
 while(r==THERON_NATIVE_TIA_STEP);
 assert(r==THERON_NATIVE_TIA_DONE && !tia.active && cpu.sp==sp);
 assert(line.master.elapsed_master==(17u+6u*21u)*3u);
 assert(cpu.pc==(jp?0xb927:0xb9aa) && cpu.a==0x53 && cpu.x==0x86 && cpu.y==0x91 && cpu.p==3);
 assert(!memcmp(expected,ram+(jp?0xf2c:0xf09),sizeof expected));
 ram[1]=0x12; ram[2]=0x34;
 unsigned count=0;
 while(cpu.pc!=(jp?0xb92a:0xb9ad) && count++<40) {
  unsigned a=cpu.pc>=0x8000 ? 8u*8192u+(cpu.pc&8191u) : (cpu.pc&8191u);
  cd[a]^=1; assert(!theron_v1_startup_46f9_caller_step(bus,&cpu,&cycles,jp)); cd[a]^=1;
  assert(theron_v1_startup_row_bitmap_owns(bus,&cpu,jp));
  assert(theron_v1_startup_46f9_caller_step(bus,&cpu,&cycles,jp) && cycles);
 }
 assert(count<40 && cpu.sp==sp && ram[1]==(direct?(jp?0x00:0x0e):(jp?0x50:0x56)) && ram[2]==(direct?0xc8:0x4c));
 assert(ram[3]==(jp?0x2a:0xad) && ram[4]==0xb9);
 assert(ram[0x100u|((sp+2u)&255u)]==0x34 && ram[0x100u|((sp+1u)&255u)]==0x12);
 free(vdc);
}
/* Selected glyph far caller shares the $B920 initializer. */
static void glyph_bitmap(TheronV1SceneColdMappedBus *bus,uint8_t *ram,uint8_t *cd)
{
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
 TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
 TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0}; uint8_t control=0;
 theron_v1_vdc_device_init(vdc);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
 const uint8_t anchors[]={0xcf,0xd0,0xd2,0xe8};
 for(unsigned k=0;k<sizeof anchors;k++) {
  uint8_t sp=anchors[k]; bus->mpr[5]=0x70; bus->mpr[6]=0x6d;
  word(ram,sp,1,0xda3a);
  if(sp==0xe8) {
   const uint8_t tail[]={0x70,0x21,0x46,0x6a,0xed,0x5d,0x18,0xce,
    0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
   memcpy(ram+0x1eb,tail,sizeof tail);
  } else {
   ram[0x100u|(uint8_t)(sp+3u)]=0x71;
   word(ram,sp,4,0x4621); ram[0x100u|(uint8_t)(sp+6u)]=0x6b;
   word(ram,sp,7,0x5deb); word(ram,sp,9,0xa417);
   word(ram,sp,11,0xa12e); word(ram,sp,14,0xa4aa);
  }
  TheronV1ColdCpu cpu={0xb920,0x08,0x35,0x19,1,sp};
  TheronV1NativeLoadedTia tia={0}; unsigned cycles=0;
  assert(theron_v1_startup_row_bitmap_owns(bus,&cpu,true));
  for(unsigned i=1;i<=15;i++) {
   if(i==13) continue; /* saved register */
   unsigned a=0x100u|(uint8_t)(sp+i); ram[a]^=1;
   assert(!theron_v1_startup_row_bitmap_begin(&tia,bus,&cpu,true,3)); ram[a]^=1;
  }
  for(unsigned i=0;i<9;i++) {
   unsigned a=8u*8192u+0x1920u+i; cd[a]^=1;
   assert(!theron_v1_startup_row_bitmap_begin(&tia,bus,&cpu,true,3)); cd[a]^=1;
  }
  uint8_t expected[21]; memcpy(expected,ram+0xa7,21);
  uint64_t before=line.master.elapsed_master;
  assert(theron_v1_startup_row_bitmap_begin(&tia,bus,&cpu,true,3));
  TheronV1NativeTiaResult r;
  do { r=theron_v1_native_loaded_tia_step(&tia,bus,&cpu,&clock,1000); }
  while(r==THERON_NATIVE_TIA_STEP);
  assert(r==THERON_NATIVE_TIA_DONE && cpu.pc==0xb927 && cpu.sp==sp);
  assert(line.master.elapsed_master-before==(17u+6u*21u)*3u);
  assert(!memcmp(expected,ram+0xf2c,21));
  unsigned n=0;
  while(cpu.pc!=0xb92a && n++<40) {
   assert(theron_v1_startup_row_bitmap_owns(bus,&cpu,true));
   if(sp==0xe8 && cpu.pc==0x5996) {
    assert(cpu.sp==0xe9 && ram[0x1eb]==0x70);
    for(unsigned a=0x1eb;a<=0x1ff;a++) {
     ram[a]^=1; assert(!theron_v1_startup_row_bitmap_owns(bus,&cpu,true)); ram[a]^=1;
    }
   }
   assert(theron_v1_startup_46f9_caller_step(bus,&cpu,&cycles,true) && cycles);
  }
  assert(n<40 && cpu.sp==sp && ram[1]==0x3a && ram[2]==0xda &&
         ram[3]==0x2a && ram[4]==0xb9);
 }
 bus->mpr[6]=0x6b;
 free(vdc);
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
 for(unsigned i=0;i<9u*8192u;i++) {
  size_t off=base+i,physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x6b,0x69,0x6a,0x6b,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 word(ram,0xef,1,jp?0x4577:0x457d); word(ram,0xef,3,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xef,6,jp?0xcc1c:0xcc2f);
 word(ram,0xef,8,jp?0x4577:0x457d); word(ram,0xef,10,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xef,13,jp?0x4204:0x4207); word(ram,0xef,15,0x403f);
 uint16_t pc=jp?0xcc9e:0xccac; unsigned cycles=0;
 TheronV1ColdCpu cpu={pc,0,0,0,0,0xef};
 for(unsigned i=0;i<16;i++) {
  unsigned a=0x100u|(uint8_t)(0xf0u+i); ram[a]^=1;
  CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc);
  ram[a]^=1;
 }
 /* Zero branch calls $4C3C/$4C42 with a real JSR frame. */
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles==5);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles==5);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.pc==pc+8);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.a==0);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) &&
  cpu.pc==(jp?0x4c3c:0x4c42) && cpu.sp==0xed && cycles==7);
 CHECK(ram[0x1ee]==(jp?0xa9:0xb7) && ram[0x1ef]==0xcc);
 cpu.pc=pc+12; cpu.sp=0xef; /* Simulated external owner has returned. */
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles==4);
 CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cpu.pc==0x4578+(jp?0:6) && cpu.sp==0xf1);
 /* Nonzero branch, then the $5B60/$5B62 return and $5DD3/$5DD5 call. */
 cpu=(TheronV1ColdCpu){pc,0,0,0,0,0xef}; ram[jp?0x977:0x978]=1;
 for(unsigned i=0;i<7;i++) CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp));
 CHECK(cpu.pc==(jp?0x5b60:0x5b62) && cpu.sp==0xed && ram[0xb8]==1);
 cpu.pc=pc+24; cpu.sp=0xef; cpu.a=0x44; ram[0x36]=0; ram[0x14]=0; ram[0x15]=0x22; ram[0x202]=1;
 for(unsigned i=0;i<20 && cpu.pc!=(jp?0x5dd3:0x5dd5);i++) CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp));
 CHECK(cpu.pc==(jp?0x5dd3:0x5dd5) && cpu.sp==0xed && ram[0xb9]==0x44);
 /* Return from the selected sprite, then exercise all row conditions. */
 for(unsigned mode=0;mode<4;mode++) {
  cpu=(TheronV1ColdCpu){jp?0xccd7:0xcce5,0,3,0,0,0xef};
  ram[0xbb]=4; ram[0xdf9]=mode==0?1:0; ram[0xdfa]=mode==1?1:0;
  if(mode==0) ram[0xdf9]=1;
  else if(mode==1) ram[0xdfa]=1;
  else if(mode==2) ram[(jp?0x973:0x974)+4]=0x80;
  else ram[(jp?0x973:0x974)+4]=0x01;
  /* US $2DFA is also the first JP flag. */
  ram[jp?0xdf9:0xdfa]=mode==0?1:0;
  ram[jp?0xdfa:0xdfb]=mode==1?1:0;
  ram[0xb8]=0; ram[0x926]=0;
  for(unsigned i=0;i<16;i++) {
   unsigned a=0x100u|(uint8_t)(0xf0u+i); ram[a]^=1;
   CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp)); ram[a]^=1;
  }
  unsigned steps=0; uint8_t expected_first,expected_second;
  CHECK(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp?0xcd0e:0xcd1c)+4),&expected_first));
  CHECK(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp?0xcd12:0xcd20)+4),&expected_second));
  while(cpu.pc!=(jp?0x4c3c:0x4c42) && steps++<30) {
   unsigned a=3u*8192u+(cpu.pc&8191u);
   cd[a]^=1; CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp)); cd[a]^=1;
   CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles>0);
  }
  CHECK(steps<30 && cpu.sp==0xed && cycles==7 && ram[0x926]==1);
  CHECK(ram[jp?0xe3du:0xe3eu]==expected_first);
  CHECK(ram[jp?0xebdu:0xebeu]==(uint8_t)(expected_second+0x0e));
  CHECK(ram[0xb8]==(mode!=3?2:0));
  CHECK(ram[0x1ee]==(jp?0x0a:0x18) && ram[0x1ef]==0xcd);
 }
 /* The row JSR retains the selected sprite caller and saves X. */
 bus.mpr[6]=0x6b; bus.mpr[3]=0x6b;
 word(ram,0xed,1,jp?0xcd0a:0xcd18);
 for(unsigned i=0;i<256;i++) {
  cpu=(TheronV1ColdCpu){jp?0x4c3c:0x4c42,(uint8_t)i,(uint8_t)(255u-i),0x55,0,0xed};
  uint8_t first,second,actual;
  CHECK(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp?0x4c5c:0x4c62)+cpu.a),&first));
  CHECK(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp?0x4c58:0x4c5e)+cpu.x),&second));
  if(i==0) {
   for(unsigned a=0x1ee;a<=0x1ff;a++) {
    ram[a]^=1; CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp)); ram[a]^=1;
   }
   for(unsigned a=0;a<3;a++) {
    unsigned code=3u*8192u+((jp?0xcd08u:0xcd16u)&8191u)+a;
    cd[code]^=1; CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp)); cd[code]^=1;
   }
  }
  unsigned n=0;
  while(cpu.pc!=(jp?0x48a8:0x48ae) && n++<12) {
   unsigned off=(cpu.pc&8191u);
   cd[off]^=1; CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp)); cd[off]^=1;
   CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles>0);
  }
  CHECK(n==9 && cpu.sp==0xea && cycles==7 && ram[0x1ed]==(uint8_t)(255u-i));
  CHECK(theron_v1_scene_cold_bus_read(&bus,jp?0x4c51:0x4c57,&actual) && actual==first);
  CHECK(theron_v1_scene_cold_bus_read(&bus,jp?0x4c52:0x4c58,&actual) && actual==second);
  CHECK(ram[7]==9 && ram[0x1eb]==(jp?0x50:0x56) && ram[0x1ec]==0x4c);
  ram[0]=0x68;
  unsigned mapped=0,steps=0;
  while(cpu.pc!=(jp?0xb920:0xb9a3) && steps++<20) {
   unsigned off=cpu.pc&8191u;
   cd[off]^=1; CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp)); cd[off]^=1;
   uint16_t at=cpu.pc;
   CHECK(theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp) && cycles>0);
   if(at==(jp?0x4500:0x4506)) { CHECK(bus.mpr[5]==0x70); mapped++; }
  }
  CHECK(steps<20 && mapped==1 && cpu.sp==0xea && cpu.a==8 &&
   cpu.x==(uint8_t)(255u-i) && cpu.y==(uint8_t)i && bus.mpr[5]==0x70 && cycles==4);
  bus.mpr[5]=0x6a;
  ram[0x1ed]^=1;
  cpu.pc=(jp?0x4c3cu:0x4c42u)+1u; cpu.sp=0xec;
  CHECK(!theron_v1_startup_46f9_caller_step(&bus,&cpu,&cycles,jp)); ram[0x1ed]^=1;
 }
 /* Both actual caller shapes share the bank-$70 TII/inline helper. */
 bitmap(&bus,ram,cd,jp,false);
 bitmap(&bus,ram,cd,jp,true);
 if(jp) glyph_bitmap(&bus,ram,cd);
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true)||!run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US $46F9 caller branches"); return 0;
}
