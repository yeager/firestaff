#include "theron_v1_native_game_command.h"
#include "theron_v1_native_collision_glyph_address.h"
#include "theron_v1_native_command_draw.h"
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
 /* Exercise the source-qualified nested glyph address and mapper return
  * against the actual regional bank, independently of the outer caller. */
 {
  for(unsigned i=0;i<8192;i++) {
   size_t u=base+9u*8192u+i, physical=(u/2048u)*2352u+16u+u%2048u;
   CHECK(physical<(size_t)len); cd[9u*8192u+i]=raw[physical];
  }
  bus.mpr[5]=0x71; bus.mpr[6]=0x6b;
  word(ram,0x1da,jp?0xa12e:0xa11d);
  ram[0x1dc]=0x54; word(ram,0x1dd,jp?0xa4aa:0xa331);
  TheronV1ColdCpu c={.pc=jp?0xa415:0xa291,.sp=0xd9,.a=0x54};
  unsigned n=0;
  cd[9u*8192u+((jp?0xa415u:0xa291u)&8191u)]^=1;
  CHECK(!theron_v1_collision_glyph_address_step(&bus,&c,&n,jp,0xdc));
  cd[9u*8192u+((jp?0xa415u:0xa291u)&8191u)]^=1;
  CHECK(theron_v1_collision_glyph_address_step(&bus,&c,&n,jp,0xdc) &&
        c.pc==(jp?0x5de6:0x5de8) && c.sp==0xd7 && n==7);
  CHECK(theron_v1_collision_glyph_mapper_step(&bus,&c,&n,jp,0xdc) && n==5);
  CHECK(theron_v1_collision_glyph_mapper_step(&bus,&c,&n,jp,0xdc) &&
        c.pc==(jp?0x45dd:0x45e3) && c.sp==0xd5 && n==7);
  /* The far owner has returned and restored its two-byte call frame. */
  c.pc=jp?0x5dee:0x5df0; c.sp=0xd7;
  if(!jp) {
   Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
   TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
   TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
   TheronV1NativeLoadedTia t={0}; uint8_t control=0;
   CHECK(vdc); theron_v1_vdc_device_init(vdc);
   CHECK(theron_v1_vdc_display_frame_begin(&display,vdc));
   CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
   CHECK(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
   CHECK(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
   CHECK(theron_v1_collision_glyph_mapper_transfer_begin(&t,&bus,&c,0xdc,3));
   TheronV1NativeTiaResult r;
   do { r=theron_v1_native_loaded_tia_step(&t,&bus,&c,&clock,20); }
   while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
   CHECK(r==THERON_NATIVE_TIA_DONE && c.pc==0x5df7 && c.sp==0xd7);
   free(vdc);
   CHECK(theron_v1_collision_glyph_mapper_step(&bus,&c,&n,jp,0xdc) && n==5);
  }
  CHECK(theron_v1_collision_glyph_mapper_step(&bus,&c,&n,jp,0xdc));
  CHECK(c.pc==(jp?0xa418:0xa294) && c.sp==0xd9 && n==7);
  for(unsigned i=0;c.pc!=(jp?0xa12fu:0xa11eu) && i<300;i++)
   CHECK(theron_v1_collision_glyph_address_step(&bus,&c,&n,jp,0xdc));
  CHECK(c.pc==(jp?0xa12f:0xa11e) && c.sp==0xdb);
  memset(ram,0,8192); bus.mpr[5]=mpr[5]; bus.mpr[6]=mpr[6];
 }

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
  if(kind) {
   /* $D0A7 enters the bank-$6F $CF8F gateway. Use the original
    * negative table entry, then execute both iterations and the
    * reverse trampolines without synthesizing a callee return. */
   cd[7u*8192u+(0xcac7u&8191u)]=2;
   ram[0xbb]=0; cpu.x=0;
   cd[7u*8192u+(0xcf8fu&8191u)]^=1;
   CHECK(!theron_v1_native_game_command_second_step(&bus,&cpu,jp,&cycles));
   cd[7u*8192u+(0xcf8fu&8191u)]^=1;
   ram[0x1de]^=1;
   CHECK(!theron_v1_native_game_command_second_step(&bus,&cpu,jp,&cycles));
   ram[0x1de]^=1;
   unsigned count=0,returns=0;
   while((cpu.pc!=(jp?0x4578u:0x457eu) || cpu.sp!=0xe1u) && count++<500u) {
    if(cpu.pc==0xd0aau) ++returns;
    if(!theron_v1_native_game_command_second_step(&bus,&cpu,jp,&cycles)) {
     fprintf(stderr,"second jp=%d step=%u pc=%04x sp=%02x p=%02x stack=%02x %02x %02x %02x %02x %02x self=%02x\n",
       jp,count,cpu.pc,cpu.sp,cpu.p,ram[0x1da],ram[0x1db],ram[0x1dc],ram[0x1dd],ram[0x1de],ram[0x1df],
       cd[(((jp?0x453au:0x4540u)&8191u)+0x37u)]); goto done;
    }
    CHECK(cycles>0);
   }
   CHECK(count<500u && returns==2 && cpu.sp==0xe1u &&
         cd[7u*8192u+(0xcac7u&8191u)]==0);
   /* Exercise the three coordinate branches using the original code and
    * mapper, with controlled table values in test RAM. */
   for(unsigned k=0;k<3;k++) {
    bus.mpr[2]=0x68; bus.mpr[6]=0x6f; ram[0]=0x71;
    word(ram,0x1dc,jp?0x4577:0x457d); word(ram,0x1de,0xd0a9);
    cd[12u*8192u+0x16beu]=k==0?0x90:k==1?0x50:0x20;
    cd[12u*8192u+0x16bfu]=0;
    cpu=(TheronV1ColdCpu){0xcfb1,0x00,0x00,0,0,0xdb};
    cd[7u*8192u+(0xcfb1u&8191u)]^=1;
    CHECK(!theron_v1_command_draw_step(&bus,&cpu,jp,&cycles));
    cd[7u*8192u+(0xcfb1u&8191u)]^=1;
    unsigned steps=0;
    while(cpu.pc!=0xd018u && steps++<100u) {
     if(!theron_v1_command_draw_step(&bus,&cpu,jp,&cycles) || !cycles) {
      fprintf(stderr,"draw jp=%d branch=%u pc=%04x sp=%02x p=%02x step=%u\n",
              jp,k,cpu.pc,cpu.sp,cpu.p,steps); goto done;
     }
    }
    CHECK(steps<100u && cpu.pc==0xd018u && cpu.sp==0xdbu &&
          cpu.a==(k==0?10:k==1?6:5) &&
          ram[0xb2]==(k==0?0x11:k==1?0x0b:0x09) &&
          bus.mpr[3]==0x74);
   }
   /* The returned tile builder leaves a pointer for the two packed
    * attribute writes and the selector branch. */
   for(unsigned empty=0;empty<2;empty++) {
    bus.mpr[6]=0x6f; word(ram,0x1dc,jp?0x4577:0x457d);
    word(ram,0x1de,0xd0a9); word(ram,0x3a,0x2300);
    ram[0x302]=0x80; ram[0x303]=1; ram[0xb2]=0x15;
    ram[0xb5]=6; ram[0xb8]=empty?0xff:0;
    cpu=(TheronV1ColdCpu){0xd01f,0,0,0,0,0xdb};
    CHECK(theron_v1_command_draw_step(&bus,&cpu,jp,&cycles) &&
          cpu.pc==(jp?0x5142u:0x5147u) && cpu.sp==0xd9 &&
          ram[0x1da]==0x21 && ram[0x1db]==0xd0);
    /* The separately verified tile builder returns to $D022. */
    cpu.pc=0xd022; cpu.sp=0xdb;
    unsigned steps=0;
    while(cpu.pc!=0xd03au && cpu.pc!=0xd03fu && steps++<30u)
     CHECK(theron_v1_command_draw_step(&bus,&cpu,jp,&cycles) && cycles);
    CHECK(steps<30u && cpu.pc==(empty?0xd03fu:0xd03au) &&
          ram[0x302]==0x95 && ram[0x303]==7);
    steps=0;
    while(cpu.pc!=0xd046u && steps++<100u)
     CHECK(theron_v1_command_draw_step(&bus,&cpu,jp,&cycles) && cycles);
    CHECK(steps<100u);
    uint8_t facing=(uint8_t)((ram[0x37]&0x3fu)|((cpu.a&3u)<<6));
    while(cpu.pc!=0xd049u && steps++<130u)
     CHECK(theron_v1_command_draw_step(&bus,&cpu,jp,&cycles) && cycles);
    CHECK(steps<130u && ram[0x37]==facing && cpu.sp==0xdbu);
    TheronV1NativeLoadedTia transfer={0};
    CHECK(theron_v1_command_draw_transfer(&transfer,&bus,&cpu,jp,3) &&
          transfer.src==0x20b9 && transfer.dst==0x2045 && transfer.len==2 &&
          transfer.left==51 && transfer.mode==3);
   }
   /* A negative table word calls the original selector and returns
    * through its nested JSR before the loop branch. */
   for(unsigned seed=0;seed<4;seed++) {
    bus.mpr[2]=0x68; bus.mpr[6]=0x6f; ram[0]=0x71;
    word(ram,0x1dc,jp?0x4577:0x457d); word(ram,0x1de,0xd0a9);
    cd[12u*8192u+0x16beu]=1; cd[12u*8192u+0x16bfu]=0x80;
    ram[0x8b9]=(uint8_t)seed; ram[0x8ba]=0x31;
    cpu=(TheronV1ColdCpu){0xcfb1,0,0,0,0,0xdb};
    unsigned steps=0; bool called=false;
    while((!called || (cpu.pc!=0xcfdbu && cpu.pc!=0xcfb9u)) && steps++<100u) {
     if(cpu.pc==0xcfd6u) called=true;
     CHECK(theron_v1_command_draw_step(&bus,&cpu,jp,&cycles) && cycles);
    }
    CHECK(steps<100u && called && cpu.sp==0xdbu &&
          ram[0x8b9]!=(uint8_t)seed && cpu.a<=1u);
   }
  }
 }
 /* Resume the actual selected command return, including both JP
  * branch outcomes and the regional C14E caller frame. */
 for(unsigned i=0;i<8192u;i++) {
  size_t off=base+6u*8192u+i, physical=(off/2048u)*2352u+16u+off%2048u;
  CHECK(physical<(size_t)len); cd[6u*8192u+i]=raw[physical];
 }
 bus.mpr[6]=0x6e; bus.mpr[2]=0x68; bus.mpr[3]=0x74;
 word(ram,0x1eb,jp?0x4621:0x4627); ram[0x1ed]=0x6a;
 word(ram,0x1ee,jp?0x5d8f:0x5d91); word(ram,0x1f0,jp?0xcdbc:0xcdcf);
 word(ram,0x1f3,jp?0x4577:0x457d); word(ram,0x1f5,jp?0xcca9:0xccbc);
 word(ram,0x1f7,jp?0x4577:0x457d); word(ram,0x1f9,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0x1fc,jp?0x4204:0x4207); word(ram,0x1fe,0x403f);
 for(unsigned zero=0;zero<2;zero++) {
  cpu=(TheronV1ColdCpu){.pc=jp?0xc45d:0xc46b,.sp=0xe6,.p=zero?2:0};
  cd[6u*8192u+((jp?0xc45du:0xc46bu)&8191u)]^=1;
  CHECK(!theron_v1_native_game_command_resume_step(&bus,&cpu,jp,&cycles));
  cd[6u*8192u+((jp?0xc45du:0xc46bu)&8191u)]^=1;
  ram[0x1fb]^=1;
  CHECK(!theron_v1_native_game_command_resume_step(&bus,&cpu,jp,&cycles));
  ram[0x1fb]^=1;
  if(jp && !zero) {
   CHECK(theron_v1_native_game_command_resume_step(&bus,&cpu,jp,&cycles));
   CHECK(cpu.pc==0xc48b && cpu.sp==0xe6 && cycles==4);
   continue;
  }
  for(unsigned j=0;j<20 && cpu.pc!=(jp?0xc466u:0xc474u);j++) {
   if(cpu.pc==0xc14fu) {
    CHECK(cpu.sp==0xe3 && ram[0x1e5]==(jp?0x61:0x6d) && ram[0x1e6]==0xc4);
    /* The timed TII owner completes before PLP. */
    ram[0x36]=ram[0xba]; ram[0x37]=ram[0xbb]; cpu.pc=0xc156;
   } else CHECK(theron_v1_native_game_command_resume_step(&bus,&cpu,jp,&cycles));
  }
  CHECK(cpu.pc==(jp?0xc466:0xc474) && cpu.sp==0xe6 &&
        cpu.x==ram[0xb4] && cpu.y==ram[0xb5]);
  if(!jp) CHECK(cpu.a==2);
  CHECK(!theron_v1_native_game_command_resume_step(&bus,&cpu,jp,&cycles));
 }
 if(jp) {
  /* The second Japanese call at $C466 is the $D07F target.
   * Keep the real $C468 return through the gateway and resume its caller. */
  bus.mpr[6]=0x6f;
  word(ram,0x1e2,0x4621); ram[0x1e4]=0x6e; word(ram,0x1e5,0xc46a);
  cd[7u*8192u+(0xcac7u&8191u)]=0;
  cpu=(TheronV1ColdCpu){.pc=0xd07f,.sp=0xe1};
  CHECK(theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles));
  for(unsigned j=0;cpu.pc!=0xd083u && j<40;j++)
   CHECK(theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==0xd083u && cpu.sp==0xdfu);
  for(unsigned j=0;cpu.pc!=0x4578u && j<10;j++)
   CHECK(theron_v1_native_game_command_far_target_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==0x4578u && cpu.sp==0xe1u);
  for(unsigned j=0;cpu.pc!=0x4622u && j<30;j++)
   CHECK(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==0x4622u && cpu.sp==0xe3u);
  mapped=(TheronV1SystemIrq1Cpu){.core={.pc=cpu.pc,.sp=cpu.sp,.p=cpu.p},
                                  .a=cpu.a,.x=cpu.x,.y=cpu.y};
  r=THERON_START_FRET_STEP;
  for(unsigned j=0;j<5 && r==THERON_START_FRET_STEP;j++)
   r=theron_v1_startup_far_return_step(&far,0x6e,&mapped,bus.mpr,&io);
  CHECK(r==THERON_START_FRET_CALLER && mapped.core.pc==0xc46b &&
        mapped.core.sp==0xe6 && bus.mpr[6]==0x6e);
  cpu=(TheronV1ColdCpu){.pc=mapped.core.pc,.sp=mapped.core.sp,.p=mapped.core.p,
                         .a=mapped.a,.x=mapped.x,.y=mapped.y};
  for(unsigned j=0;j<20 && cpu.pc!=0xc474u;j++) {
   if(cpu.pc==0xc14fu) { cpu.pc=0xc156u; }
   else if (!theron_v1_native_game_command_resume_step(&bus,&cpu,jp,&cycles)) {
    for(unsigned k=0;k<32;k++) fprintf(stderr,"%02x ",cd[6u*8192u+((0xc45du+k)&8191u)]);
    fputc('\n',stderr);
    fprintf(stderr,"next pc=%04x sp=%02x p=%02x slot=%d\n",cpu.pc,cpu.sp,cpu.p,
      theron_v1_native_game_command_slot_frame(&bus,jp)); goto done;
   }
  }
  CHECK(cpu.pc==0xc474u && cpu.sp==0xe6u && cpu.a==2 &&
        cpu.x==ram[0xb4] && cpu.y==ram[0xb5]);
  CHECK(!theron_v1_native_game_command_resume_step(&bus,&cpu,jp,&cycles));
 }

 if (!jp) {
  /* The third command is selected by the US $C474 descriptor. The
   * preceding two calls share a target in both regions, this one does not. */
  bus.mpr[2]=0x68; bus.mpr[3]=0x74; bus.mpr[6]=0x6f;
  word(ram,0x1e2,0x4627); ram[0x1e4]=0x6e; word(ram,0x1e5,0xc478);
  word(ram,0x1eb,0x4627); ram[0x1ed]=0x6a;
  word(ram,0x1ee,0x5d91); word(ram,0x1f0,0xcdcf);
  word(ram,0x1f3,0x457d); word(ram,0x1f5,0xccbc);
  word(ram,0x1f7,0x457d); word(ram,0x1f9,0x4627);
  ram[0x1fb]=0x69; word(ram,0x1fc,0x4207); word(ram,0x1fe,0x403f);
  ram[0xd6]=0x68;
  cpu=(TheronV1ColdCpu){.pc=0xd0b0,.a=0x12,.x=0x34,.y=0x56,.sp=0xe1};
  ram[0x1ed]^=1;
  CHECK(!theron_v1_native_game_command_third_step(&bus,&cpu,jp,&cycles));
  ram[0x1ed]^=1;
  CHECK(theron_v1_native_game_command_third_step(&bus,&cpu,jp,&cycles) &&
        cpu.pc==0x4540 && cpu.sp==0xdf && cycles==7);
  for(unsigned i=0;cpu.pc!=0xd0b4 && i<40;i++) {
   if(!theron_v1_native_game_command_helper_step(&bus,&cpu,jp,&cycles)) {
    fprintf(stderr,"third helper failed pc=%04x sp=%02x p=%02x d6=%02x\n",cpu.pc,cpu.sp,cpu.p,ram[0xd6]); fprintf(stderr,"stack %02x %02x %02x %02x %02x %02x\n",ram[0x1de],ram[0x1df],ram[0x1e0],ram[0x1e1],ram[0x1e2],ram[0x1e3]); goto done;
   }
  }
  CHECK(cpu.pc==0xd0b4 && cpu.sp==0xdf && ram[0x1e0]==0x7d);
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
  for(unsigned part=0;part<2;part++) {
   TheronV1NativeLoadedTia transfer={0};
   uint8_t a=ram[part?0x3a:0x36], z=ram[part?0x3b:0x37];
   TheronV1ColdCpu before=cpu;
   CHECK(theron_v1_native_game_command_third_transfer(&transfer,&bus,&cpu,jp,3));
   TheronV1NativeTiaResult tr;
   do { tr=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,20); }
   while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
   CHECK(tr==THERON_NATIVE_TIA_DONE && cpu.pc==(part?0xd0cdu:0xd0bbu) &&
         cpu.sp==before.sp && cpu.a==before.a && cpu.x==before.x &&
         cpu.y==before.y && cpu.p==before.p);
   CHECK(ram[part?0xb5:0xb9]==a && ram[part?0xb6:0xba]==z);
   if(!part) {
    for(unsigned i=0;cpu.pc!=0x5147u && i<5;i++)
     CHECK(theron_v1_native_game_command_third_step(&bus,&cpu,jp,&cycles));
    CHECK(cpu.pc==0x5147 && cpu.sp==0xdd && ram[0xb8]==0x12 &&
          ram[0xba]==0x34 && ram[0xbb]==0x56 && ram[0x1de]==0xc3);
    /* Builder is independently tested. Resume with its architectural RTS
     * state and the actual caller frame, not an invented game routine. */
    cpu.pc=0xd0c4; cpu.sp=0xdf;
    CHECK(theron_v1_native_game_command_third_step(&bus,&cpu,jp,&cycles));
   }
  }
  free(vdc);
  for(unsigned i=0;cpu.pc!=0xd0d7u && i<5;i++)
   CHECK(theron_v1_native_game_command_third_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==0xd0d7 && !theron_v1_native_game_command_third_step(&bus,&cpu,jp,&cycles));
  /* Execute the real address mapper, then take the empty-attribute
   * branch with a controlled live RAM descriptor. */
  for(unsigned i=0;i<8192u;i++) {
   size_t off=base+11u*8192u+i, physical=(off/2048u)*2352u+16u+off%2048u;
   CHECK(physical<(size_t)len); cd[11u*8192u+i]=raw[physical];
  }
  ram[0]=0x68;
  cd[0x1476]^=1;
  CHECK(!theron_v1_native_game_command_third_address_step(&bus,&cpu,jp,&cycles));
  cd[0x1476]^=1;
  for(unsigned i=0;cpu.pc!=0xd0da && i<32;i++)
   CHECK(theron_v1_native_game_command_third_address_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==0xd0da && cpu.sp==0xdf && bus.mpr[4]==0x73);
  ram[0x14]=0x40; ram[0x15]=0x20; ram[0x43]=0;
  ram[0xb5]=0x48; ram[0xb6]=0x20; ram[0x4a]=0xfe; ram[0x4b]=0xff;
  ram[0xb0]=0; ram[0xb8]=0;
  for(unsigned i=0;cpu.pc!=0x457e && i<40;i++)
   CHECK(theron_v1_native_game_command_third_address_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==0x457e && cpu.sp==0xe1 && bus.mpr[3]==0x68 &&
        ram[0xb3]==0xfe && ram[0xb4]==0xff && ram[0xb7]==4);
  for(unsigned i=0;cpu.pc!=0x4628 && i<30;i++)
   CHECK(theron_v1_native_game_command_reference_restore_step(&bus,&cpu,jp,&cycles));
  CHECK(cpu.pc==0x4628 && cpu.sp==0xe3 && ram[0xd6]==0x68);
  mapped=(TheronV1SystemIrq1Cpu){.core={.pc=cpu.pc,.sp=cpu.sp,.p=cpu.p},
                               .a=cpu.a,.x=cpu.x,.y=cpu.y};
  r=THERON_START_FRET_STEP;
  for(unsigned i=0;i<5 && r==THERON_START_FRET_STEP;i++)
   r=theron_v1_startup_far_return_step(&far,0x6e,&mapped,bus.mpr,&io);
  CHECK(r==THERON_START_FRET_CALLER && mapped.core.pc==0xc479 &&
        mapped.core.sp==0xe6 && bus.mpr[6]==0x6e);
  /* Positive attribute path, with an authentic source code window and
   * controlled RAM descriptor. Exercise both coordinate helper branches. */
  for(unsigned equal=0;equal<2;equal++) {
   bus.mpr[6]=0x6f; bus.mpr[3]=0x74;
   word(ram,0x1e0,0x457d);
   ram[0x3a]=0x40; ram[0x3b]=0x20; ram[0x4e]=0x20; ram[0x45]=0x0c;
   ram[0x3e]=equal?0x0c:0x0d;
   ram[0x29]=2; ram[0xb8]=0;
   cpu=(TheronV1ColdCpu){.pc=0xd0e2,.sp=0xdf};
   cd[(0x53c7u&8191u)]^=1;
   CHECK(!theron_v1_native_game_command_third_positive_step(&bus,&cpu,&cycles));
   cd[(0x53c7u&8191u)]^=1;
   for(unsigned i=0;cpu.pc!=0xcf8fu && i<100;i++) {
    if(!theron_v1_native_game_command_third_positive_step(&bus,&cpu,&cycles)) {
     fprintf(stderr,"positive failed pc=%04x sp=%02x p=%02x\n",cpu.pc,cpu.sp,cpu.p);
     goto done;
    }
    CHECK(cycles);
   }
   CHECK(cpu.pc==0xcf8f && cpu.sp==0xdd && ram[0x1de]==0x07 &&
         ram[0x1df]==0xd1 && ram[0xaf]==1);
   CHECK(ram[0x8a]==3 && (!equal ? ram[0xad]==0x0c : bus.mpr[4]==0x73));
   ram[0x1de]^=1;
   CHECK(!theron_v1_native_game_command_second_step(&bus,&cpu,false,&cycles));
   ram[0x1de]^=1;
   CHECK(theron_v1_native_game_command_second_step(&bus,&cpu,false,&cycles) &&
         cpu.pc==0x4540 && cpu.sp==0xdb);
  }
  /* The third command's $CF8F caller has a different saved return.
   * Check both table branches with the original helper and trampoline. */
  for(unsigned positive=0;positive<2;positive++) {
   bus.mpr[6]=0x6f;
   word(ram,0x1de,0xd107); word(ram,0x1e0,0x457d);
   cd[7u*8192u+(0xd064u&8191u)]=positive?0x20:0x80;
   cpu=(TheronV1ColdCpu){.pc=0xcf8f,.sp=0xdd,.x=0};
   unsigned steps=0;
   while(cpu.pc!=0xcfb1u && cpu.pc!=0xd108u && steps++<200u)
    CHECK(theron_v1_native_game_command_second_step(&bus,&cpu,false,&cycles) && cycles);
   CHECK(steps<200u && cpu.pc==(positive?0xcfb1u:0xd108u) &&
         cpu.sp==(positive?0xdbu:0xdfu));
   if(positive) {
    CHECK(theron_v1_command_draw_step(&bus,&cpu,false,&cycles) && cpu.pc==0xcfb3u);
    ram[0x1de]^=1;
    CHECK(!theron_v1_command_draw_step(&bus,&cpu,false,&cycles));
    ram[0x1de]^=1;
   }
  }
  /* Source-qualified drawing instructions. External callees are independent
   * owners, so these checks enter each continuation with its live frame. */
  {
   static const uint16_t pcs[]={0xd122,0xd12c,0xd133,0xd14b,0xd155};
   static const uint16_t src[]={0x20b3,0x2036,0x20b3,0x20ba,0x20b1};
   static const uint16_t dst[]={0x2036,0x20b1,0x2036,0x2045,0x20b3};
   Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
   TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
   TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
   uint8_t control=0;
   CHECK(vdc); theron_v1_vdc_device_init(vdc);
   CHECK(theron_v1_vdc_display_frame_begin(&display,vdc));
   CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
   CHECK(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
   CHECK(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
   for(unsigned k=0;k<5;k++) {
    TheronV1NativeLoadedTia transfer={0};
    cpu=(TheronV1ColdCpu){.pc=pcs[k],.sp=0xdf,.a=0x12,.x=0x34,.y=0x56,.p=0};
    uint8_t lo,hi;
    CHECK(theron_v1_scene_cold_bus_read(&bus,src[k],&lo) &&
          theron_v1_scene_cold_bus_read(&bus,(uint16_t)(src[k]+1),&hi));
    cd[7u*8192u+(0xd122u&8191u)]^=1;
    CHECK(!theron_v1_native_game_command_third_draw_transfer(&transfer,&bus,&cpu,3));
    cd[7u*8192u+(0xd122u&8191u)]^=1;
    CHECK(theron_v1_native_game_command_third_draw_transfer(&transfer,&bus,&cpu,3));
    TheronV1NativeTiaResult tr;
    do { tr=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,20); }
    while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
    uint8_t outlo,outhi;
    CHECK(tr==THERON_NATIVE_TIA_DONE && cpu.pc==pcs[k]+7u && cpu.sp==0xdf &&
          cpu.a==0x12 && cpu.x==0x34 && cpu.y==0x56 && cpu.p==0 &&
          theron_v1_scene_cold_bus_read(&bus,dst[k],&outlo) &&
          theron_v1_scene_cold_bus_read(&bus,(uint16_t)(dst[k]+1),&outhi) &&
          outlo==lo && outhi==hi);
   }
   cpu=(TheronV1ColdCpu){.pc=0xd129,.sp=0xdf};
   CHECK(theron_v1_native_game_command_third_draw_step(&bus,&cpu,&cycles) &&
         cpu.pc==0x517e && cpu.sp==0xdd && ram[0x1de]==0x2b && ram[0x1df]==0xd1);
   /* $D129 calls the same pointer reader with a distinct return frame.
    * The empty sentinel returns directly, and ordinary cases call
    * the authenticated tile builder with its own BSR frame. */
   for(unsigned mode=0;mode<3;mode++) {
    cpu=(TheronV1ColdCpu){.pc=0xd129,.sp=0xdf,.p=0};
    ram[0x36]=mode<2?0xfe:0x12; ram[0x37]=mode==0?0xff:0x34;
    CHECK(theron_v1_native_game_command_third_draw_step(&bus,&cpu,&cycles) &&
          cpu.pc==0x517e && cpu.sp==0xdd && cycles==7);
    ram[0x1de]^=1;
    CHECK(!theron_v1_native_game_command_third_pointer_step(&bus,&cpu,&cycles));
    ram[0x1de]^=1;
    unsigned count=0;
    while(cpu.pc>=0x517eu && cpu.pc<=0x5196u && count++<30u)
     CHECK(theron_v1_native_game_command_third_pointer_step(&bus,&cpu,&cycles) && cycles);
    CHECK(count<30u);
    if(mode==0) CHECK(cpu.pc==0xd12c && cpu.sp==0xdf);
    else CHECK(cpu.pc==0x5147 && cpu.sp==0xdb && ram[0x1dc]==0x8b && ram[0x1dd]==0x51);
   }
   cpu=(TheronV1ColdCpu){.pc=0xd176,.sp=0xdf};
   CHECK(theron_v1_native_game_command_third_draw_step(&bus,&cpu,&cycles) &&
         cpu.pc==0x5d64 && cpu.sp==0xdd && ram[0x1de]==0x78 && ram[0x1df]==0xd1);
   /* The banked collision target starts with an inline-helper JSR.
    * Its trampoline and all outer command frames remain live. */
   {
    size_t off=base+3u*8192u+0x112fu;
    for(unsigned i=0;i<8;i++) {
     size_t u=off+i, physical=(u/2048u)*2352u+16u+u%2048u;
     CHECK(physical<(size_t)len); cd[3u*8192u+0x112fu+i]=raw[physical];
    }
    bus.mpr[6]=0x6b;
    word(ram,0x1d7,0x4627); ram[0x1d9]=0x6f;
    word(ram,0x1da,0x5d68);
    word(ram,0x1dc,0x5d66); word(ram,0x1de,0xd178);
    cpu=(TheronV1ColdCpu){.pc=0xd12f,.sp=0xd6,.p=0};
    ram[0x1d9]^=1;
    CHECK(!theron_v1_native_game_command_third_collision_step(&bus,&cpu,&cycles));
    ram[0x1d9]^=1;
    cd[3u*8192u+0x112fu]^=1;
    CHECK(!theron_v1_native_game_command_third_collision_step(&bus,&cpu,&cycles));
    cd[3u*8192u+0x112fu]^=1;
    CHECK(theron_v1_native_game_command_third_collision_step(&bus,&cpu,&cycles) &&
          cpu.pc==0x45a5 && cpu.sp==0xd4 && cycles==7 &&
          ram[0x1d5]==0x31 && ram[0x1d6]==0xd1);
    /* Execute the real US inline helper, including its self-modified
     * destination and interrupt-atomic RAM copy. */
    {
     Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
     TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
     TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
     uint8_t control=0, expected[10];
     CHECK(vdc); theron_v1_vdc_device_init(vdc);
     CHECK(theron_v1_vdc_display_frame_begin(&display,vdc));
     CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
     CHECK(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
     CHECK(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
     ram[0xd7]=0x20;
     for(unsigned i=0;i<10;i++) expected[i]=rd(&bus,(uint16_t)(0x2935+i));
     cd[0x5a5]^=1;
     CHECK(!theron_v1_native_game_command_collision_inline_step(&bus,&cpu,&cycles));
     cd[0x5a5]^=1;
     ram[0x1d5]^=1;
     CHECK(!theron_v1_native_game_command_collision_inline_step(&bus,&cpu,&cycles));
     ram[0x1d5]^=1;
     for(unsigned i=0;cpu.pc!=0x45c3u && i<24;i++)
      CHECK(theron_v1_native_game_command_collision_inline_step(&bus,&cpu,&cycles));
     CHECK(cpu.pc==0x45c3 && cpu.sp==0xd2 && ram[0xd7]==0x2a);
     TheronV1NativeLoadedTia transfer={0};
     CHECK(!theron_v1_native_game_command_collision_transfer_begin(&transfer,&bus,&cpu,4));
     CHECK(theron_v1_native_game_command_collision_transfer_begin(&transfer,&bus,&cpu,3));
     TheronV1NativeTiaResult tr;
     do { tr=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,20); }
     while(tr==THERON_NATIVE_TIA_STEP || tr==THERON_NATIVE_TIA_FRAME);
     CHECK(tr==THERON_NATIVE_TIA_DONE && cpu.pc==0x45ca && cpu.sp==0xd2);
     for(unsigned i=0;i<10;i++) CHECK(rd(&bus,(uint16_t)(0x2420+i))==expected[i]);
     CHECK(theron_v1_native_game_command_collision_inline_step(&bus,&cpu,&cycles));
     CHECK(theron_v1_native_game_command_collision_inline_step(&bus,&cpu,&cycles));
     CHECK(cpu.pc==0xd132 && cpu.sp==0xd4 && cycles==7);
     /* Authenticate the entire collision bank from the original track.
      * First exercise the mismatched-mode return, then the call path. */
     for(unsigned i=0;i<8192;i++) {
      size_t u=base+3u*8192u+i, physical=(u/2048u)*2352u+16u+u%2048u;
      CHECK(physical<(size_t)len); cd[3u*8192u+i]=raw[physical];
     }
     ram[0x8a]=1; ram[0x29]=0x22; ram[0x3e]=0x23;
     cpu=(TheronV1ColdCpu){.pc=0xd132,.sp=0xd4,.a=1,.x=5,.y=7,.p=0};
     cd[3u*8192u+0x1132u]^=1;
     CHECK(!theron_v1_native_game_command_collision_body_step(&bus,&cpu,&cycles));
     cd[3u*8192u+0x1132u]^=1;
     for(unsigned i=0;cpu.pc!=0x45cdu && i<24;i++)
      CHECK(theron_v1_native_game_command_collision_body_step(&bus,&cpu,&cycles));
     CHECK(cpu.pc==0x45cd && cpu.sp==0xd6 && cpu.a==0x22 && cpu.x==7 &&
           ram[0x8b]==1 && ram[0x8c]==5 && ram[0x8d]==7 &&
           !(cpu.p&1u) && (cpu.p&0x80u));
     ram[0x8a]=2; ram[0x3e]=ram[0x29];
     cpu=(TheronV1ColdCpu){.pc=0xd132,.sp=0xd4,.a=3,.x=6,.y=8,.p=0};
     for(unsigned i=0;cpu.pc!=0x47a2u && i<24;i++)
      CHECK(theron_v1_native_game_command_collision_body_step(&bus,&cpu,&cycles));
     CHECK(cpu.pc==0x47a2 && cpu.sp==0xd2 && cpu.x==0x22 && cpu.a==1 &&
           ram[0x1d3]==0x55 && ram[0x1d4]==0xd1 && cycles==7);
     /* The distance path compares against the original bank table.
      * At index zero the threshold is seven. Exercise both outcomes. */
     ram[0x8a]=0; ram[0x41]=0;
     for(unsigned distance=0;distance<=10;distance+=10) {
      ram[0x40]=(uint8_t)distance;
      cpu=(TheronV1ColdCpu){.pc=0xd132,.sp=0xd4,.a=0,.x=0,.y=0,.p=0};
      uint16_t end=distance?0x45cdu:0xd199u;
      for(unsigned i=0;cpu.pc!=end && i<32;i++)
       CHECK(theron_v1_native_game_command_collision_body_step(&bus,&cpu,&cycles));
      CHECK(cpu.pc==end && ram[0xc4]==distance);
      if(distance) CHECK(cpu.sp==0xd6 && (cpu.p&1u));
      else CHECK(cpu.sp==0xd2 && ram[0x1d3]==0x96 &&
                 ram[0x1d4]==0xd1 && cycles==8);
     }
     free(vdc);
    }
   }
   free(vdc);
  }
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
