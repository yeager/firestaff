#include "theron_v1_native_game_command.h"
#include "theron_v1_startup_far_return.h"
#include "theron_v1_startup_cf91.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while(0)
static void word(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1u]=(uint8_t)(v>>8); }
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; if(!theron_v1_scene_cold_bus_read(ctx,a,&v)) abort(); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ if(!theron_v1_scene_cold_bus_write(ctx,a,v)) abort(); }
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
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
 for(unsigned i=0;i<3u*8192u;i++) {
  size_t off=base+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[i]=raw[physical];
 }
 uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x69,0x6a,0x6a,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus bus;
 CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
 /* Explicit CPU/stack and RAM context for the source-bound gateway.
  * The saved bytes are test state, not a game asset. */
 word(ram,0x1f3,jp?0xd7d9:0xd7ec);
 word(ram,0x1f5,jp?0xcc94:0xcca7);
 word(ram,0x1f7,jp?0x4577:0x457d);
 word(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
 ram[0xd6]=0x68;
 for(unsigned i=0;i<7;i++) ram[0xb5+i]=(uint8_t)(0x31u+i);
 uint8_t saved[7]; memcpy(saved,ram+0xb5,7);
 TheronV1ColdCpu cpu={jp?0x453a:0x4540,0x12,0x34,0x56,0,0xf2};
 unsigned cycles=0;
 ram[0x1f5]^=1;
 CHECK(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
 ram[0x1f5]^=1;
 cd[2u*8192u+((jp?0xd7d7u:0xd7eau)&8191u)+3u]^=1;
 CHECK(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
 cd[2u*8192u+((jp?0xd7d7u:0xd7eau)&8191u)+3u]^=1;
 for(unsigned i=0;cpu.pc!=(jp?0xd7dbu:0xd7eeu) && i<40;i++)
  CHECK(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
 CHECK(cpu.pc==(jp?0xd7dbu:0xd7eeu) && cpu.sp==0xf2 && ram[0xd6]==0x70);
 CHECK(bus.mpr[6]==0x6a && bus.mpr[5]==0x6a && ram[0x36f]==7);
 unsigned wrapper=(jp?0x453au:0x4540u)&8191u;
 CHECK(cd[wrapper+0x35u]==0x6e && cd[wrapper+0x37u]==7);
 CHECK(!memcmp(ram+0x368,saved,7));
 CHECK(ram[0x1f3]==(jp?0x77:0x7d) && ram[0x1f4]==0x45);
 /* The body is a separate owner. Its RTS consumes the synthetic
  * return; exercise the reverse gateway from that architectural state. */
 cpu.pc=jp?0x4578:0x457e; cpu.sp=0xf4;
 ram[0x1f5]^=1;
 CHECK(!theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
 ram[0x1f5]^=1;
 for(unsigned i=0;cpu.pc!=(jp?0xcc95u:0xcca8u) && i<30;i++)
  CHECK(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
 CHECK(cpu.pc==(jp?0xcc95u:0xcca8u) && cpu.sp==0xf6 &&
       ram[0xd6]==0x68 && !memcmp(ram+0xb5,saved,7) && cycles==7);
 CHECK(bus.mpr[6]==0x6a && bus.mpr[5]==0x6a);
 CHECK(cd[wrapper+0x5au]==0x6e && cd[wrapper+0x5eu]==7);
 /* The selected $CF91 target has an additional six-byte inline
  * context. Its RTS reaches the same reverse code with SP=$ED. */
 bus.mpr[6]=0x6e;
 word(ram,0x1ee,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
 word(ram,0x1f1,jp?0xd83d:0xd850);
 word(ram,0x1f3,jp?0x4577:0x457d);
 word(ram,0x1f5,jp?0xcc94:0xcca7);
 word(ram,0x1f7,jp?0x4577:0x457d);
 word(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
 ram[0xd6]=0x70; ram[0x36f]=6;
 uint8_t six[6];
 for(unsigned i=0;i<6;i++) ram[0x36e - i]=six[i]=(uint8_t)(0x90+i);
 cpu=(TheronV1ColdCpu){jp?0x4578:0x457e,0x23,0x45,0x67,0,0xed};
 ram[0x1f0]^=1;
 CHECK(!theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
 ram[0x1f0]^=1;
 for(unsigned i=0;cpu.pc!=(jp?0x4622u:0x4628u) || cpu.sp!=0xefu;i++) {
  CHECK(i<30);
  CHECK(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
 }
 CHECK(cycles==7 && bus.mpr[6]==0x6e && cpu.pc==(jp?0x4622u:0x4628u));
 for(unsigned i=0;i<6;i++) CHECK(ram[0xbb-i]==six[i]);
 /* The live selected-scene far call saves MPR6=$6A, then restores it
  * before returning to $D83E/$D851. The outer $69 remains stacked. */
 TheronV1StartupFarSource far={0};
 CHECK(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&far));
 TheronV1HostCpuIrqBus io={.context=&bus,.read=rd,.peek=rd,.write=wr};
 TheronV1SystemIrq1Cpu mapped={.core={.pc=cpu.pc,.sp=cpu.sp,.p=cpu.p},
                               .a=cpu.a,.x=cpu.x,.y=cpu.y};
 CHECK(theron_v1_startup_far_return_step(&far,0x69,&mapped,bus.mpr,&io)==THERON_START_FRET_INVALID);
 TheronV1StartupFarReturn r=THERON_START_FRET_STEP;
 for(unsigned i=0;i<5 && r==THERON_START_FRET_STEP;i++)
  r=theron_v1_startup_far_return_step(&far,0x6a,&mapped,bus.mpr,&io);
 CHECK(r==THERON_START_FRET_CALLER && mapped.core.pc==(jp?0xd83eu:0xd851u) &&
       mapped.core.sp==0xf2 && bus.mpr[6]==0x6a);
 CHECK(ram[0x1f3]==(jp?0x77:0x7d) && ram[0x1f4]==0x45 &&
       ram[0x1fb]==0x69);
 /* Selected command calls enter bank $6F with the $4621 trampoline
  * above the original slot frame. Execute the real inline helper and
  * the bounded caller continuation, including the US zero branch. */
 for(unsigned i=0;i<8192u;i++) {
  size_t off=base+7u*8192u+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[7u*8192u+i]=raw[physical];
 }
 for(unsigned kind=0;kind<2;kind++) for(unsigned branch=0;branch<2;branch++) {
  bus.mpr[0]=0xff; bus.mpr[1]=0xf8; bus.mpr[2]=0x68;
  bus.mpr[3]=0x74; bus.mpr[4]=0x69; bus.mpr[5]=0x6a; bus.mpr[6]=0x6f; bus.mpr[7]=0;
  word(ram,0x1e2,jp?0x4621:0x4627); ram[0x1e4]=0x6e;
  word(ram,0x1e5,kind?0xc46a:0xc45c);
  word(ram,0x1eb,jp?0x4621:0x4627); ram[0x1ed]=0x6a;
  word(ram,0x1ee,jp?0x5d8f:0x5d91); word(ram,0x1f0,jp?0xcdbc:0xcdcf);
  word(ram,0x1f3,jp?0x4577:0x457d); word(ram,0x1f5,jp?0xcca9:0xccbc);
  word(ram,0x1f7,jp?0x4577:0x457d); word(ram,0x1f9,jp?0x4621:0x4627);
  ram[0x1fb]=0x69; word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
  ram[0xd6]=0x68; cd[7u*8192u+(0xcac7u&8191u)]=branch?1:0;
  cpu=(TheronV1ColdCpu){kind?0xd07f:0xdac3,0x12,0x34,0x56,0,0xe1};
  ram[0x1ed]^=1;
  CHECK(!theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles));
  ram[0x1ed]^=1;
  CHECK(theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles) &&
        cycles==7 && cpu.pc==(jp?0x453a:0x4540) && cpu.sp==0xdf);
  uint8_t saved_len=kind?3:4;
  for(unsigned i=0;cpu.pc!=(kind?0xd083u:0xdac7u) && i<40;i++) {
   if(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles)) {
    fprintf(stderr,"helper failed kind=%u jp=%u pc=%04x sp=%02x d6=%02x\n",kind,jp,cpu.pc,cpu.sp,ram[0xd6]); goto done;
   }
  }
  CHECK(cpu.pc==(kind?0xd083:0xdac7) && cpu.sp==0xdf);
  CHECK(cd[((jp?0x453au:0x4540u)&8191u)+0x37u]==saved_len);
  CHECK(theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles) && cycles==4);
  if(!kind) {
   CHECK(cpu.pc==0xdac9);
   TheronV1NativeLoadedTia transfer={0};
   TheronV1ColdCpu before=cpu;
   uint8_t src[2]={ram[0x36],ram[0x37]};
   cd[7u*8192u+(0xdac9u&8191u)]^=1;
   CHECK(!theron_v1_native_game_command_far_transfer_begin(&transfer,&bus,&cpu,jp,3));
   cd[7u*8192u+(0xdac9u&8191u)]^=1;
   CHECK(!theron_v1_native_game_command_far_transfer_begin(&transfer,&bus,&cpu,jp,4));
   CHECK(theron_v1_native_game_command_far_transfer_begin(&transfer,&bus,&cpu,jp,3));
   CHECK(!theron_v1_native_game_command_far_transfer_begin(&transfer,&bus,&cpu,jp,3));
   Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
   TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
   TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
   uint8_t control=0;
   CHECK(vdc);
   theron_v1_vdc_device_init(vdc);
   CHECK(theron_v1_vdc_display_frame_begin(&display,vdc));
   CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
   CHECK(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
   CHECK(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
   TheronV1NativeTiaResult r;
   do { r=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,20); }
   while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
   CHECK(r==THERON_NATIVE_TIA_DONE && cpu.pc==0xdad0 && cpu.sp==before.sp &&
         cpu.a==before.a && cpu.x==before.x && cpu.y==before.y && cpu.p==before.p);
   CHECK(ram[0xba]==src[0] && ram[0xbb]==src[1]);
   uint8_t src2[2]={ram[0x7cd],ram[0x7ce]};
   transfer=(TheronV1NativeLoadedTia){0};
   CHECK(theron_v1_native_game_command_far_transfer_begin(&transfer,&bus,&cpu,jp,3));
   do { r=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,20); }
   while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
   CHECK(r==THERON_NATIVE_TIA_DONE && cpu.pc==0xdad7 &&
         cpu.sp==before.sp && cpu.a==before.a && cpu.x==before.x &&
         cpu.y==before.y && cpu.p==before.p && ram[0x36]==src2[0] && ram[0x37]==src2[1]);
   free(vdc);
   cd[7u*8192u+(0xdad7u&8191u)]^=1;
   CHECK(!theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles));
   cd[7u*8192u+(0xdad7u&8191u)]^=1;
   CHECK(theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles) &&
         cycles==7 && cpu.pc==(jp?0x5142:0x5147) && cpu.sp==0xdd &&
         ram[0x1de]==0xd9 && ram[0x1df]==0xda);
   continue;
  }
  for(unsigned i=0;cpu.pc!=0xd08cu && cpu.pc!=0x4578u && cpu.pc!=0x457eu && i<8;i++)
   CHECK(theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles));
  if(branch) {
   CHECK(cpu.pc==0xd08c && cpu.sp==0xdf);
   ram[0x1e0]^=1;
   CHECK(!theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles));
   ram[0x1e0]^=1;
   CHECK(theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles) &&
         cycles==7 && cpu.pc==(jp?0x5142:0x5147) && cpu.sp==0xdd &&
         ram[0x1de]==0x8e && ram[0x1df]==0xd0);
   continue;
  }
  CHECK(cpu.pc==(jp?0x4578:0x457e) && cpu.sp==0xe1);
  for(unsigned i=0;cpu.pc!=(jp?0x4622u:0x4628u) && i<30;i++)
   CHECK(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xe3 && cycles==7);
 }
 /* The builder's two callers resume at distinct addresses in both regions.
  * Execute their source prefixes through the next JSR. */
 for(unsigned kind=0;kind<2;kind++) {
  word(ram,0x1e5,kind?0xc46a:0xc45c);
  ram[0x3a]=0x40; ram[0x3b]=0x20; ram[0x44]=0x35;
  ram[0xba]=0x12; ram[0xbb]=0x34;
  cpu=(TheronV1ColdCpu){.pc=kind?0xd08f:0xdada,.sp=0xdf};
  cd[7u*8192u+((kind?0xd08fu:0xdadau)&8191u)]^=1;
  CHECK(!theron_v1_native_game_command_builder_post_step(&bus,&cpu,jp,&cycles));
  cd[7u*8192u+((kind?0xd08fu:0xdadau)&8191u)]^=1;
  unsigned steps=0;
  uint16_t target=kind?0xcf8fu:jp?0x44e7u:0x44edu;
  while(cpu.pc!=target && steps++<20u)
   CHECK(theron_v1_native_game_command_builder_post_step(&bus,&cpu,jp,&cycles));
  CHECK(steps<20u && cpu.pc==target && cpu.sp==0xddu);
  CHECK(ram[kind?0xb9:0xb8]==0x35);
  CHECK(ram[0x1de]==(kind?0xa9:0xe4) && ram[0x1df]==(kind?0xd0:0xda));
  if(kind) CHECK(ram[0x8b]==2);
 }
 ok=true;
done:
 if(f) fclose(f);
 free(raw);
 free(ram);
 free(cd);
 return ok;
}
int main(void)
{
 const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
 const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
 if(!jp || !us) return 77;
 if(!run(jp,THERON_TRACK02_MD5_JP_BIN,true) || !run(us,THERON_TRACK02_MD5_US_BIN,false)) return 1;
 puts("PASS: authentic JP/US selected gateway and reverse context"); return 0;
}
