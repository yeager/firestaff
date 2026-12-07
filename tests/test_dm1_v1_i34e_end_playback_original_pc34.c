/* Optional real-media SDL transport check, not a natural campaign or
 * independent original-binary image/audio oracle. Media never leaves RAM. */
#include "dm1_v1_i34e_end_playback_pc34.h"
#include "asset_find_by_hash.h"
#include "firestaff_x68k_media_receipt.h"
#include "audio_sdl_m11.h"
#include "render_sdl_m11.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { M11_AudioState audio; unsigned queued, rgbFrames; uint8_t palette[256][3];int paletteValid; } Host;
static uint64_t ticks(void *v){(void)v;return SDL_GetTicks();}
static int pump(void *v,int *key){SDL_Event e;(void)v;(void)key;while(SDL_PollEvent(&e))if(e.type==SDL_EVENT_QUIT)return 0;return 1;}
static void idle(void *v){(void)v;SDL_Delay(1);}
static int present(void *v,const uint8_t *pixels,const uint8_t (*palette)[3],DM1_V1I34EEndEventKindPc34 op,uint32_t frame){
 Host *h=v;uint8_t *fb=M11_Render_GetFramebuffer();
 if(!fb)return 0;
 if(palette){memcpy(h->palette,palette,sizeof(h->palette));h->paletteValid=1;if(M11_Render_SetIndexedPaletteRgb6(palette)!=M11_RENDER_OK)return 0;}
 memcpy(fb,pixels,64000);
 if(M11_Render_PresentIndexed(fb,320,200)!=M11_RENDER_OK)return 0;
 if(h->paletteValid){
  int w=0,t=0;const uint8_t *rgba=M11_Render_GetPresentedRGBA(&w,&t);if(!rgba||w<=0||t<=0)return 0;
  for(int y=0;y<t;y++)for(int x=0;x<w;x++){
   unsigned index=pixels[(size_t)(y*200/t)*320+(unsigned)(x*320/w)];
   const uint8_t *actual=rgba+((size_t)y*(size_t)w+(unsigned)x)*4;
   for(unsigned c=0;c<3;c++){unsigned value=h->palette[index][c];if(actual[c]!=(uint8_t)((value<<2)|(value>>4)))return 0;}
   if(actual[3]!=255)return 0;
  }
  if(op==DM1_V1_I34E_END_CURTAIN&&frame>h->rgbFrames){
   int visible=0;for(unsigned i=0;i<16;i++)for(unsigned c=0;c<3;c++)visible|=h->palette[i][c];
   if(visible){if(frame!=h->rgbFrames+1)return 0;h->rgbFrames=frame;}
  }
 }
 return 1;
}
static int sound(void *v,const uint8_t *p,size_t n,int sign,unsigned divisor,unsigned volume){Host *h=v;int queued=0;int ok=M11_Audio_PlayDm1Pc34EndPcm(&h->audio,p,n,sign,divisor,volume,&queued);h->queued+=queued!=0;return ok;}
static int sound_done(void *v){return M11_Audio_SfxDrained(&((Host*)v)->audio);}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL original END playback line%d: %s\n",__LINE__,#x);goto done;}}while(0)
int main(void){
 const char *end=getenv("FIRESTAFF_DM1_I34E_END"),*dat=getenv("FIRESTAFF_DM1_I34E_GRAPHICS");
 uint8_t *script=NULL,*graphics=NULL;size_t ns=0,ng=0;char digest[65];Host h;int initialized=0,result=1;
 DM1_V1I34EEndPlaybackReceiptPc34 receipt;
 memset(&h,0,sizeof(h));
 if((!end||!*end)&&(!dat||!*dat)){puts("SKIP: configure original I34E END and GRAPHICS paths");return 77;}
 CHECK(end&&*end&&dat&&*dat);
 CHECK(asset_read_path_alloc(end,&script,&ns)&&asset_read_path_alloc(dat,&graphics,&ng));
 CHECK(ns==364196&&ng==363417&&asset_memory_matches_md5(graphics,ng,"fa6b1aa29e191418713bf2cda93d962e"));
 CHECK(!firestaff_x68k_media_receipt_sha256_hex(script,ns,digest,sizeof(digest))&&!strcmp(digest,"b08c847af22f09617000f45f3699ac7b3e9090c8b4344eb3a3e4984aa44b90d3"));
 M11_Render_SetBackendPreference(1);
 CHECK(M11_Render_InitWithWindowMode(320,200,M11_SCALE_1X,M11_WINDOW_MODE_WINDOWED)==M11_RENDER_OK);initialized=1;
 CHECK(M11_Audio_Init(&h.audio)&&M11_Audio_IsAvailable(&h.audio));
 CHECK(M11_Audio_SetVolumes(&h.audio,128,128,0,0));
 CHECK(M11_Render_ClearFramebuffer(0)>=0);
 DM1_V1I34EEndPlaybackHostPc34 host={&h,ticks,pump,idle,present,sound,sound_done};
 uint64_t started=SDL_GetTicks();
 CHECK(dm1_v1_i34e_end_playback_pc34_run(script,ns,graphics,ng,M11_Render_GetFramebuffer(),1,1,0,&host,&receipt)==1);
 CHECK(receipt.completed&&!receipt.interrupted&&!receipt.host_quit&&receipt.frames==900&&receipt.sounds==43&&
       receipt.resources==7&&receipt.counter_waits==900&&receipt.erases==2&&h.queued==43&&h.rgbFrames==900);
 CHECK(!firestaff_x68k_media_receipt_sha256_hex(script,ns,digest,sizeof(digest))&&!strcmp(digest,"b08c847af22f09617000f45f3699ac7b3e9090c8b4344eb3a3e4984aa44b90d3"));
 CHECK(asset_memory_matches_md5(graphics,ng,"fa6b1aa29e191418713bf2cda93d962e"));
 printf("PASS original END SDL playback:900 source frames/RGBA matches,43 queued PCM cues,2 erases,elapsed-ms=%llu; no original-binary/natural-ending claim\n",(unsigned long long)(SDL_GetTicks()-started));result=0;
done:
 M11_Audio_StopDm1Pc34EndPcm(&h.audio);M11_Audio_Shutdown(&h.audio);
 if(initialized)M11_Render_Shutdown();
 free(graphics);free(script);return result;
}
