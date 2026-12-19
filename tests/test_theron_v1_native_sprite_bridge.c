/* Test-only access to the bridge owner flags. Seed an explicit caller frame
 * and authenticated mapped code, then use the public clocked step API.
 * This is a bounded routing test, not a cold-boot replay. */
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <assert.h>

static uint8_t *load_file(const char *path,size_t *size)
{
 FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
 long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
 uint8_t *p=malloc((size_t)n); assert(p && fread(p,1,(size_t)n,f)==(size_t)n);
 fclose(f); *size=(size_t)n; return p;
}
static bool rd(void *ctx,uint32_t a,uint8_t *v)
{ (void)ctx; if(a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool wr(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)v; return a>=0x1fe000u && a<=0x1fffffu; }
static bool scan(void *ctx,TheronV1HostScanEvent e,unsigned line,int field)
{ (void)ctx; (void)e; (void)line; (void)field; return true; }
static void word(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{ ram[0x100u|(uint8_t)(sp+off)]=(uint8_t)v;
 ram[0x100u|(uint8_t)(sp+off+1u)]=(uint8_t)(v>>8); }
static void run(const uint8_t *track,size_t n,const char *md5,
 const uint8_t *track19,size_t n19,const char *md19,const TheronV1CdToc *toc,
 const TheronV1JpFontAsset *font,bool jp,unsigned fault)
{
 Theron_V1_BootProfile *profile=calloc(1,sizeof *profile);
 TheronV1NativePowerOn *power=calloc(1,sizeof *power);
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
 uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
 assert(profile && power && vdc && ram && cd);
 assert(theron_v1_scene_cold_bootstrap_read(track,n,md5,&profile->scene_cold_bootstrap));
 profile->assets_verified=1; memcpy(profile->graphics_md5,md5,33); profile->native_jp_font=font;
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,rd,wr,NULL};
 TheronV1VdcDisplayClock display={0}; TheronV1VcePalettePorts vce={0};
 TheronV1AdpcmSchedule audio={0}; uint8_t control=0;
 theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
 assert(theron_v1_vdc_display_frame_begin(&display,vdc));
 assert(theron_v1_adpcm_schedule_init(&audio,44100));
 TheronV1CdMedia *m2=theron_v1_cd_media_open(track,n,md5);
 TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(track19,n19,md19);
 TheronV1CdDrive drive={0}; assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,toc));
 assert(theron_v1_native_power_on_bind(power,&storage,&drive,&display,&vce,&control,&audio,scan,NULL));
 TheronV1NativeGameEntryIo io={jp?0x57:0x58,jp?0x57:0x58,{8,0,0,0,0}};
 TheronV1NativeBootBridge *b=theron_v1_native_boot_bridge_open(power,profile,&io,jp?306:18,7);
 assert(b && theron_v1_native_boot_bridge_enable_game_sources(b,track,n,md5));
 /* The source image and stack below are a test-only entry fixture. */
 TheronV1SceneColdMappedBus *bus=&b->stage.runtime.host.bus;
 size_t base=jp?0x81800u:0x82000u;
 for(unsigned i=0;i<6u*8192u;i++) {
  size_t u=base+i,raw=u/2048u*2352u+16u+u%2048u; assert(raw<n); cd[i]=track[raw];
 }
 memset(b->validity.cd_known,0xff,6u*8192u/8u);
 memset(b->validity.main_known,0xff,sizeof b->validity.main_known);
 const uint8_t mpr[]={0xff,0xf8,0x68,0x28,0x72,0x87,0x69,0};
 memcpy(bus->mpr,mpr,8);
 ram[0]=0x68; ram[0x1e7]=0x34; ram[0x1e8]=0x28;
 word(ram,0xe8,1,jp?0x4621:0x4627); ram[0x1eb]=0x6b;
 word(ram,0xe8,4,jp?0x5dd7:0x5dd9); word(ram,0xe8,6,jp?0xccd6:0xcce4);
 word(ram,0xe8,8,jp?0x4577:0x457d); word(ram,0xe8,10,jp?0x4621:0x4627);
 ram[0x1f4]=0x6a; word(ram,0xe8,13,jp?0xcc1c:0xcc2f);
 word(ram,0xe8,15,jp?0x4577:0x457d); word(ram,0xe8,17,jp?0x4621:0x4627);
 ram[0x1fb]=0x69; word(ram,0xe8,20,jp?0x4204:0x4207); word(ram,0xe8,22,0x403f);
 for(unsigned i=0xe00;i<0x1000;i++) ram[i]=(uint8_t)(i*17u+(i>>4));
 b->stage.runtime.host.cpu=(TheronV1ColdCpu){.pc=jp?0x49fb:0x4a01,
    .sp=0xe6,.a=0x9a,.x=0x34,.y=0x56,.p=4};
 b->previous=4; b->phase=BOOT_LOADED; b->startup_sprite_far=true; b->startup_target_far=true;
 unsigned seen=0,steps=0; bool failed=false,injected=false;
 for(;steps<100000u;steps++) {
  TheronV1ColdCpu c=b->stage.runtime.host.cpu;
  if(c.pc==(jp?0xd909:0xd944) && bus->mpr[6]==0x6d) {
   seen|=1; if(fault==1 && !injected) { cd[5u*8192u+(c.pc&8191u)]^=1; injected=true; }
  }
  if(c.pc==(jp?0x4a00:0x4a06)) seen|=2;
  if(c.pc==0xd70c && bus->mpr[6]==0x6d) {
   seen|=4; if(fault==2 && !injected) { ram[0x1e9]^=1; injected=true; }
  }
  if(c.pc==(jp?0x4a06:0x4a0c) && bus->mpr[6]==0x69) seen|=8;
  if(c.pc==(jp?0x5dd8:0x5dda)) { seen|=16; break; }
  TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(b,32);
  if(r==THERON_BOOT_BRIDGE_BOUNDARY) { failed=true; break; }
  if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(b));
  else assert(r==THERON_BOOT_BRIDGE_STEP);
  int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
  while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,samples,THERON_V1_ADPCM_MIX_MAX));
 }

 if(fault) assert(failed && (seen&(fault==1?1u:4u)));
 else {
  assert(!failed && seen==31u && steps<100000u);
  assert(b->stage.runtime.host.cpu.sp==0xed && bus->mpr[3]==0x28 && bus->mpr[6]==0x6b);
 }
 theron_v1_native_boot_bridge_close(b);
 theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
 free(vdc);free(power);free(profile);free(ram);free(cd);
}
int main(int argc,char **argv)
{
 if(argc!=6) return 77;
 size_t n,n19; uint8_t *track=load_file(argv[1],&n),*track19=load_file(argv[3],&n19);
 TheronV1CdToc toc={0}; FILE *f=fopen(argv[5],"r"); assert(f);
 assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
 for(unsigned i=0;i<toc.count;i++) {
  unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
  toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
 }
 fclose(f);
 bool jp=!strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN);
 TheronV1JpFontAsset font={0}; uint8_t *card=NULL;
 const char *path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
 if(path) {
  size_t size; card=load_file(path,&size); assert(size==262656u);
  assert(theron_v1_jp_font_asset_bind(&font,card+512u+0x10000u,THERON_V1_JP_FONT_BYTES));
 }
 for(unsigned fault=0;fault<3;fault++)
  run(track,n,argv[2],track19,n19,argv[4],&toc,card?&font:NULL,jp,fault);
 puts("PASS: native sprite bridge far calls, returns and guards");
 free(card); free(track19); free(track); return 0;
}
