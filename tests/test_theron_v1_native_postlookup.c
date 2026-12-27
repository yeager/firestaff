/* Compare authentic CPU, MPR, main RAM and CD RAM at source boundaries.
 * Native cycle counts are reported. Reference timing is not compared. */
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_scene_tile_gate.h"
#include "theron_v1_native_scene_tile_lookup.h"
#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_track02.h"
#include "theron_v1_native_loaded_entry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SIZE 8214u
#define CD_SIZE 262144u
#define MAX 864u
static unsigned char raw[8+2*CD_SIZE+MAX*SIZE], ram[8192], cd[CD_SIZE], backup[2048];
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static int fail(const char *s) { fprintf(stderr,"%s\n",s); return 1; }
int main(int argc,char **argv)
{
 if(argc!=3) return fail("usage: compare FILE-or-stdin-dash JP-ISO");
 FILE *media=fopen(argv[2],"rb");
 if(!media || fseek(media,0,SEEK_END)) return fail("cannot open media");
 long size=ftell(media);
 if(size<=0 || size>128L*1024*1024 || fseek(media,0,SEEK_SET)) return fail("invalid media size");
 unsigned char *iso=malloc((size_t)size);
 if(!iso || fread(iso,1,(size_t)size,media)!=(size_t)size) return fail("cannot read media");
 fclose(media);
 TheronV1NativeSceneTileGateSource gate;
 TheronV1NativeSceneTileLookupSource lookup;
 TheronV1NativeMainInitSource main_source;
 if(!theron_v1_native_scene_tile_gate_read(iso,(size_t)size,THERON_TRACK02_MD5_JP_ISO,&gate) ||
    !theron_v1_native_scene_tile_lookup_read(iso,(size_t)size,THERON_TRACK02_MD5_JP_ISO,&lookup) ||
    !theron_v1_native_main_init_read(iso,(size_t)size,THERON_TRACK02_MD5_JP_ISO,&main_source))
  return fail("native source rejected original media");
 free(iso);
 FILE *f=strcmp(argv[1],"-")==0 ? stdin : fopen(argv[1],"rb");
 if(!f) return fail("cannot open capture");
 size_t n=fread(raw,1,sizeof raw,f);
 if(fgetc(f)!=EOF || ferror(f)) return fail("capture too large or read error");
 if(f!=stdin) fclose(f);
 if(n<8+2*CD_SIZE || memcmp(raw,"TPST0002",8) ||
    (n-8-2*CD_SIZE)%SIZE) return fail("invalid capture format");
 unsigned count=(unsigned)((n-8-2*CD_SIZE)/SIZE);
 if(count<81 || count>=MAX) return fail("invalid capture length");
 unsigned char *records=raw+8+CD_SIZE, *final_cd=records+count*SIZE;
 unsigned char *last=records+(count-1)*SIZE;
 unsigned final_pc=last[0]|(last[1]<<8);
 if((final_pc!=0xc332 && count<89) ||
    (final_pc!=0xc332 && final_pc!=0xc446 && final_pc!=0xc48b &&
     final_pc!=0x502f && final_pc!=0xc14e && final_pc!=0xc48e && final_pc!=0x5104 && final_pc!=0xc4a3 &&
     final_pc!=0xc4dc && final_pc!=0xc6fc && final_pc!=0xc4e0 && final_pc!=0xc55c && final_pc!=0xd156 && final_pc!=0xd15a && final_pc!=0xd165 && final_pc!=0xd17e && final_pc!=0xd1b7 && final_pc!=0x4578 && final_pc!=0x4622 && final_pc!=0xc51f && final_pc!=0xc554 && final_pc!=0xc559 && final_pc!=0xc565 && final_pc!=0xc734 && final_pc!=0xc576 && final_pc!=0xc14e && final_pc!=0x5d4a && final_pc!=0xc23e && final_pc!=0xc24d && final_pc!=0xc282 && final_pc!=0xc28a && final_pc!=0x50f4 && final_pc!=0x4fbb && final_pc!=0x50f9 && final_pc!=0x50fd && final_pc!=0xc28d && final_pc!=0xc2a6 && final_pc!=0x5034 && final_pc!=0x4fc2 && final_pc!=0x453a && final_pc!=0x4fc6 && final_pc!=0x4fd0 && final_pc!=0x4ff1 && final_pc!=0x4ff4 && final_pc!=0x5021))
  return fail("invalid final boundary");
 memcpy(cd,raw+8,CD_SIZE);
 for(unsigned i=0;i<count;i++) {
  unsigned char *r=records+i*SIZE; unsigned pc=r[0]|(r[1]<<8);
  unsigned bank=r[7+(pc>>13)], off=pc&8191;
  if(bank<0x68 || bank>0x87 || off>8192-7 || r[8]!=0xf8 ||
     (r[13]!=0x6e && !((final_pc==0xc23eu || final_pc==0xc24du || final_pc==0xc282u || final_pc==0xc28au || final_pc==0x50f4u || final_pc==0x4fbbu || final_pc==0x50f9u || final_pc==0x50fdu || final_pc==0xc28du || final_pc==0xc2a6u || final_pc==0x5034u || final_pc==0x4fc2u || final_pc==0x453au || final_pc==0x4fc6u || final_pc==0x4fd0u || final_pc==0x4ff1u || final_pc==0x4ff4u || final_pc==0x5021u) && r[13]==0x6d)))
   return fail("invalid mapping");
 }
 memcpy(ram,records+22,sizeof ram);
 TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 if(!theron_v1_scene_cold_bus_bind(&bus,&storage,records+7,false)) return fail("bus bind failed");
 unsigned char *r=records;
 TheronV1ColdCpu cpu={r[0]|(r[1]<<8),r[2],r[3],r[4],r[5],r[6]};
 /* The verified command path is inside the active outer scene frame.
  * Only target and active are required by the selected C332 branch. */
 TheronV1NativeMainInit main_state={.target=0xc141,.active=true};
 int phase=0, boundary=0;
 TheronV1NativePoseFar far={0};
 for(unsigned i=0;i<count-1;i++) {
  unsigned cycles=0,pc=cpu.pc;
  r=records+i*SIZE;
  unsigned bank=r[7+(pc>>13)], off=pc&8191;
  if(bank<0x68 || bank>0x87 || off>8192-7 ||
     memcmp(cd+(bank-0x68)*8192+off,r+15,7)) return fail("live instruction window mismatch");
  if(phase==10 && pc>=0x4622u && pc<=0x4629u) phase=9;
  if(phase==9 && (pc==0xc51fu || pc==0xc559u) && !far.phase) phase=11;
  if(phase==9 && pc==0xc23eu && far.phase==2 &&
     (final_pc==0xc24du || final_pc==0xc282u || final_pc==0xc28au || final_pc==0x50f4u || final_pc==0x4fbbu || final_pc==0x50f9u || final_pc==0x50fdu || final_pc==0xc28du || final_pc==0xc2a6u || final_pc==0x5034u || final_pc==0x4fc2u || final_pc==0x453au || final_pc==0x4fc6u || final_pc==0x4fd0u || final_pc==0x4ff1u || final_pc==0x4ff4u || final_pc==0x5021u)) phase=12;
  if(pc==0xd156 && phase==9) phase=10;
  if(pc==0x45dd && phase==8) {
   if(!theron_v1_native_pose_far_begin(&bus,&cpu,true,&far)) return fail("far begin rejected");
   phase=9;
  }
  if(pc==gate.gate_pc && phase==0) phase=1;
  if(pc==lookup.lookup_pc && phase==1) phase=2;
  if(pc==0xc332 && phase==3) phase=4;
  if(pc==0xc48e && phase==4) phase=5;
  if(pc==0xc4a3 && phase==5) phase=6;
  if(pc==0xc4dc && phase==6) phase=7;
  if(pc==0xc4e0 && phase==7) phase=8;
  if(phase==4) {
   TheronV1NativeMainInitResult result=theron_v1_native_main_init_step(
       &main_source,&main_state,&bus,&cpu,&cycles);
   if(result!=THERON_MAIN_INIT_STEP || !cycles) return fail("native main select rejected step");
   boundary=cpu.pc==final_pc && (final_pc!=0xc14eu || count==98u);
  } else if(phase==10) {
   if(pc==0xd15eu) {
    TheronV1NativeLoadedTia transfer={.src=0x208a,.dst=0x20b6,.mode=3,
      .len=2,.ratio=3,.left=51,.cpu=cpu,.active=true};
    memcpy(transfer.mpr,bus.mpr,sizeof transfer.mpr);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    unsigned char control=0;
    if(!vdc) return fail("cannot allocate clock device");
    theron_v1_vdc_device_init(vdc);
    if(!theron_v1_vdc_display_frame_begin(&display,vdc) ||
       !theron_v1_adpcm_schedule_init(&audio,44100) ||
       !theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL) ||
       !theron_v1_host_audio_clock_bind(&clock,&line,&audio)) {
     free(vdc); return fail("cannot bind transfer clock");
    }
    TheronV1NativeTiaResult result;
    do { result=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,1000); }
    while(result==THERON_NATIVE_TIA_STEP);
    free(vdc);
    if(result!=THERON_NATIVE_TIA_DONE) return fail("timed TII rejected");
    cycles=29; boundary=cpu.pc==0xd165u && final_pc==0xd165u;
   } else {
    bool restore=pc>=0x4578u && pc<=0x459eu;
    bool ok=restore ?
     theron_v1_native_game_command_reference_restore_step(&bus,&cpu,true,&cycles) :
     (pc==0xd156u || pc==0xd15au || pc==0xd15cu || (pc>=0xd165u && pc<=0xd1b7u)) ?
     theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles) :
     theron_v1_native_game_command_helper_step(&bus,&cpu,true,&cycles);
    if(!ok || !cycles) return fail("postwait helper rejected");
    boundary=cpu.pc==0xd15au && final_pc==0xd15au;
    if(cpu.pc==final_pc && (final_pc==0xd17eu || final_pc==0xd1b7u || final_pc==0x4578u || final_pc==0x4622u)) boundary=1;
   }
  } else if(phase==11 || phase==12) {
   if(pc==0xc51fu || pc==0xc14fu || pc==0xc246u) {
    bool slot_copy=pc==0xc14fu;
    bool gateway_copy=pc==0xc246u;
    TheronV1NativeLoadedTia transfer={.src=gateway_copy?0x2036:slot_copy?0x20ba:0x292b,
      .dst=gateway_copy?0x20a8:slot_copy?0x2036:0x292e,.mode=(slot_copy || gateway_copy)?3:2,
      .len=(slot_copy || gateway_copy)?2:3,.ratio=3,.left=51,.cpu=cpu,.active=true};
    memcpy(transfer.mpr,bus.mpr,sizeof transfer.mpr);
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    unsigned char control=0;
    if(!vdc) return fail("cannot allocate clock device");
    theron_v1_vdc_device_init(vdc);
    if(!theron_v1_vdc_display_frame_begin(&display,vdc) ||
       !theron_v1_adpcm_schedule_init(&audio,44100) ||
       !theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL) ||
       !theron_v1_host_audio_clock_bind(&clock,&line,&audio)) {
     free(vdc); return fail("cannot bind transfer clock");
    }
    TheronV1NativeTiaResult result;
    do { result=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,1000); }
    while(result==THERON_NATIVE_TIA_STEP);
    free(vdc);
    if(result!=THERON_NATIVE_TIA_DONE) return fail("postwait TII rejected");
    cycles=(slot_copy || gateway_copy)?29:35;
   } else if(phase==12) {
    bool ok=pc==0xc23eu || (pc>=0xc242u && pc<=0xc2a6u) || pc==0x5034u || pc==0x503bu || pc==0x4fc2u || pc==0x50f1u || pc==0x50f4u || pc==0x50f6u || pc==0x50f9u ||
      (pc>=0x4fb2u && pc<=0x5021u) || pc==0x50fbu ||
      (pc>=0x50c7u && pc<=0x50f0u) ||
      (pc>=0x50c7u && pc<=0x50f0u) || (pc>=0x50fdu && pc<=0x5100u) || (pc>=0x4fa7u && pc<=0x4fb1u) ||
      (pc>=0x44e7u && pc<=0x44f0u) ?
      theron_v1_native_pose_target_step(&bus,&cpu,true,&far,&cycles) :
      pc>=0x4578u && pc<=0x459eu ?
      theron_v1_native_game_command_reference_restore_step(&bus,&cpu,true,&cycles) :
      theron_v1_native_game_command_helper_step(&bus,&cpu,true,&cycles);
    if(!ok || !cycles) return fail("slot gateway rejected");
   } else if(pc==0xc14eu || pc==0xc156u || pc==0xc157u) {
    if(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) || !cycles)
     return fail("slot copy return rejected");
   } else if(!theron_v1_native_game_command_postwait_return_step(&bus,&cpu,&cycles) || !cycles)
    return fail("postwait return rejected");
   if(pc==0xc554u) {
    if(!theron_v1_native_pose_far_begin(&bus,&cpu,true,&far)) return fail("repeat far begin rejected");
    phase=9;
   }
   if(pc==0x5d4au) {
    if(!theron_v1_native_pose_far_begin(&bus,&cpu,true,&far)) return fail("slot far begin rejected");
    phase=9;
   }
   boundary=cpu.pc==final_pc && (final_pc==0xc554u || final_pc==0xc565u || final_pc==0xc734u || final_pc==0xc576u || final_pc==0xc14eu || final_pc==0x5d4au || final_pc==0xc24du || final_pc==0xc282u || final_pc==0xc28au || final_pc==0x50f4u || final_pc==0x4fbbu || final_pc==0x50f9u || final_pc==0x50fdu || final_pc==0xc28du || final_pc==0xc2a6u || final_pc==0x5034u || final_pc==0x4fc2u || (final_pc==0x453au && cpu.sp==0xdau) ||
     ((final_pc==0x4fc6u || final_pc==0x4fd0u || final_pc==0x4ff1u || final_pc==0x4ff4u || final_pc==0x5021u) && cpu.sp==0xdau));
  } else if(phase==9) {
   if(!theron_v1_native_pose_far_step(&bus,&cpu,true,&far,&cycles) || !cycles)
    return fail("far step rejected");
   boundary=cpu.pc==final_pc && (far.phase==2 || (final_pc==0xc559u && !far.phase));
  } else if(phase==5 || phase==6 || phase==7 || phase==8) {
   if(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) || !cycles)
    return fail("native facing handoff rejected step");
   boundary=cpu.pc==final_pc;
  } else if(phase==2) {
   TheronV1NativeSceneTileLookupResult result=theron_v1_native_scene_tile_lookup_step(&lookup,&bus,&cpu,&cycles);
   if(result==THERON_NATIVE_TILE_LOOKUP_INVALID || !cycles) return fail("native lookup rejected step");
   if(result==THERON_NATIVE_TILE_LOOKUP_RETURN) phase=1;
  } else if(phase==1) {
   TheronV1NativeSceneTileGateResult result=theron_v1_native_scene_tile_gate_step(&gate,&bus,&cpu,&cycles);
   if(result==THERON_NATIVE_TILE_GATE_INVALID || !cycles) return fail("native gate rejected step");
   if(result==THERON_NATIVE_TILE_GATE_RETURN) phase=3;
  } else if(!theron_v1_native_game_command_step(&bus,&cpu,true,&cycles) || !cycles)
   return fail("native command rejected step");
  if(phase==3 && cpu.pc==0xc332 && final_pc==0xc332) boundary=1;
  r=records+(i+1)*SIZE; unsigned expected=r[0]|(r[1]<<8);
  unsigned diffs=0; for(unsigned j=0;j<sizeof ram;j++) if(ram[j]!=r[22+j]) ++diffs;
  int ok=cpu.pc==expected && cpu.a==r[2] && cpu.x==r[3] && cpu.y==r[4] &&
         cpu.p==r[5] && cpu.sp==r[6] && !memcmp(bus.mpr,r+7,8) && !diffs;
  printf("%03u %04x -> %04x native-cycles=%u RAM-diff=%u %s\n",i,pc,cpu.pc,cycles,diffs,ok?"OK":"MISMATCH");
  if(!ok) return fail("native state mismatch");
  if(boundary && i!=count-2) return fail("premature source boundary");
 }
 if(!boundary) return fail("missing source boundary");
 r=records+(count-1)*SIZE;
 unsigned final_bank=r[7+(final_pc>>13)], final_off=final_pc&8191;
 if(final_bank<0x68 || final_bank>0x87 || final_off>8192-7 ||
    memcmp(cd+(final_bank-0x68)*8192+final_off,r+15,7))
  return fail("final live instruction window mismatch");
 if(memcmp(cd,final_cd,CD_SIZE)) return fail("final CD RAM mismatch");
 puts("source boundary reached, CD RAM matches");
 return 0;
}
