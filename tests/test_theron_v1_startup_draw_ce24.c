#include "theron_v1_startup_draw_ce24.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define C(x) do { if(!(x)) {fprintf(stderr,"FAIL %d %s pc=%04x sp=%02x\n",__LINE__,#x,c.pc,c.sp); goto done;} } while(0)
static void w(uint8_t *r,unsigned a,unsigned v)
{r[a&8191]=v; r[(a+1)&8191]=v>>8;}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool run(const char *path,const char *md5,bool jp)
{
 bool ok=false; TheronV1ColdCpu c={.pc=0xce24,.sp=0xd6,.a=0x44,.p=0};
 FILE *f=fopen(path,"rb"); uint8_t *raw=NULL,*ram=NULL,*cd=NULL; uint8_t backup[2048]={0};
 C(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
 C(n>0 && !fseek(f,0,SEEK_SET)); raw=malloc(n); ram=calloc(1,8192); cd=calloc(1,262144);
 C(raw && ram && cd && fread(raw,1,n,f)==(size_t)n);
 fclose(f); f=NULL;
 C(theron_v1_track02_raw_bytes_match_md5(raw,n,md5));
 size_t base=jp?0x81800:0x82000;
 for(unsigned i=0;i<32*8192;i++) {size_t o=base+i, q=o/2048*2352+16+o%2048; C(q<(size_t)n); cd[i]=raw[q];}
 uint8_t mpr[]={0xff,0xf8,0x68,0x75,0x69,0x6a,0x6e,0};
 TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
 TheronV1SceneColdMappedBus b={0}; C(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
 w(ram,0x1d7,jp?0x4621:0x4627); ram[0x1d9]=0x6f;
 w(ram,0x1da,0xd01c); w(ram,0x1dc,jp?0x4577:0x457d); w(ram,0x1de,0xd0a9);
 ram[0]=0x68; ram[0xd6]=0x80; unsigned cyc; uint8_t lo,hi;
 C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc) && c.pc==0xce25 && c.x==0 && cyc==2);
 C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc) && c.pc==(jp?0x453a:0x4540) && c.sp==0xd4 && cyc==7);
 unsigned steps=0;
 while(c.pc!=(jp?0x4578:0x457e) && steps++<100) {
  C(theron_v1_native_game_command_helper_step(&b,&c,jp,&cyc));
  if(c.pc==0xce29) break;
 }
 C(c.pc==0xce29 && c.sp==0xd4);
 /* The inline length is skipped. The helper leaves its synthetic
  * return beneath the resumed instruction stream. */
 C(dc_word(&b,0x21d5,jp?0x4577:0x457d));
 steps=0;
 while(c.pc!=0xce51u && steps++<100u)
  C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc));
 C(c.pc==0xce51u && c.sp==0xd4u);
 Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); C(vdc);
 TheronV1VdcDisplayClock display={0}; TheronV1HostLineClock line={0};
 TheronV1AdpcmSchedule adpcm={0}; TheronV1HostAudioClockBridge clock={0};
 uint8_t control=0; theron_v1_vdc_device_init(vdc);
 C(theron_v1_vdc_display_frame_begin(&display,vdc));
 C(theron_v1_adpcm_schedule_init(&adpcm,44100));
 C(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
 C(theron_v1_host_audio_clock_bind(&clock,&line,&adpcm));
 ram[0xb8]=0x12; ram[0xb9]=0x34;
 TheronV1NativeLoadedTia tia={0};
 C(theron_v1_startup_draw_ce24_transfer_begin(&tia,&b,&c,jp,3));
 TheronV1NativeTiaResult tr;
 unsigned ticks=0;
 do { tr=theron_v1_native_loaded_tia_step(&tia,&b,&c,&clock,100000u); }
 while(tr==THERON_NATIVE_TIA_STEP && ticks++<50u);
 C(tr==THERON_NATIVE_TIA_DONE && c.pc==0xce58u && c.sp==0xd4u);
 C(line.master.elapsed_master==29u*3u && ram[0xb6]==0x12 && ram[0xb7]==0x34);
 free(vdc);
 steps=0;
 while(c.pc!=(jp?0x5146u:0x514bu) && steps++<20u)
  C(theron_v1_startup_draw_ce24_step(&b,&c,jp,&cyc));
 C(c.sp==0xd2u && dc_word(&b,0x21d3,0xce67u));
 /* Enter the real interior builder and retain the selected
  * caller frame across mapper and product subroutines. */
 TheronV1NativeSceneTileHelperSource tile={0};
 C(theron_v1_native_scene_tile_helper_read(raw,n,md5,&tile));
 ram[0x1d3]^=1u; bool finished=false;
 C(!theron_v1_startup_draw_ce24_builder_step(&tile,&b,&c,jp,&cyc,&finished));
 ram[0x1d3]^=1u;
 steps=0;
 while(!finished && steps++<20000u)
  C(theron_v1_startup_draw_ce24_builder_step(&tile,&b,&c,jp,&cyc,&finished));
 C(finished && c.pc==0xce68u && c.sp==0xd4u);
 /* The remaining drawing loop is outside the builder's scope.
  * Independently exercise its saved gateway return. */
 c.pc=jp?0x4578u:0x457eu; c.sp=0xd6u;
 ram[0]=0x68; ram[0xd6]=0x80; ram[0x37f]=6;
 steps=0;
 while(c.pc!=(jp?0x4622u:0x4628u) && steps++<50u)
  C(theron_v1_native_game_command_reference_restore_step(&b,&c,jp,&cyc));
 C(c.pc==(jp?0x4622u:0x4628u) && c.sp==0xd8u);
 /* Alternate ground caller: two saved bytes, same inline helper. */
 memset(ram,0,8192); b.mpr[6]=0x6b;
 w(ram,0x1ea,jp?0xc819:0xc827); w(ram,0x1ec,jp?0x4577:0x457d);
 w(ram,0x1ee,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
 w(ram,0x1f1,jp?0xce0b:0xce1e); w(ram,0x1f3,jp?0x4577:0x457d);
 w(ram,0x1f5,jp?0xcca9:0xccbc); w(ram,0x1f7,jp?0x4577:0x457d);
 w(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
 w(ram,0x1fc,jp?0x4204:0x4207); w(ram,0x1fe,0x403f);
 ram[0xd6]=0x80; c=(TheronV1ColdCpu){.pc=jp?0xc81e:0xc82c,.sp=0xe9};
 C(dc_push(&b,&c,jp?0xc8:0xc8)&&dc_push(&b,&c,jp?0x20:0x2e));
 c.pc=jp?0x453a:0x4540;
 ram[0x1ea]^=1;
 C(!theron_v1_native_game_command_helper_step(&b,&c,jp,&cyc));
 ram[0x1ea]^=1;
 steps=0;
 while(c.pc!=(jp?0xc822u:0xc830u) && steps++<100u)
  C(theron_v1_native_game_command_helper_step(&b,&c,jp,&cyc));
 C(c.sp==0xe7u && dc_word(&b,0x21e8,jp?0x4577:0x457d));
 C(dc_pop(&b,&c,&lo)&&dc_pop(&b,&c,&hi));
 c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
 C(c.pc==(jp?0x4578u:0x457eu) && c.sp==0xe9u);
 ram[0xd6]=0x80; ram[0x37f]=2;
 steps=0;
 while(c.pc!=(jp?0xc81au:0xc828u) && steps++<50u)
  C(theron_v1_native_game_command_reference_restore_step(&b,&c,jp,&cyc));
 C(c.sp==0xebu);
 ok=true;
done:
 if(f) fclose(f); free(raw); free(ram); free(cd); return ok;
}
int main(void)
{
 const char *j=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*u=getenv("FIRESTAFF_THERON_TRACK02_RAW");
 if(!j||!u) return 77;
 return !(run(j,THERON_TRACK02_MD5_JP_BIN,true)&&run(u,THERON_TRACK02_MD5_US_BIN,false));
}
