#include "dm1_modern_gl_adapter.h"
#include "dm1_modern_gl.h"
#include "dm1_modern_hdr10.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int check_display_hdr(void){
  enum {IW=7,IH=7,IN=IW*IH};
  Dm1ModernGl impulseGl={0};Dm1ModernPostFx post={0};
  float hdr[IN*3]={0},depth[IN]={0},normal[IN*3]={0};
  float velocity[IN*2]={0},scratch[IN*3];uint16_t ids[IN]={0};
  uint8_t cpuLdr[IN*4],gpuLdr[IN*4],plain[IN*4];
  Dm1ModernFrame frame={IW,IH,hdr,depth,normal,velocity,ids};
  int channel;
  for(channel=0;channel<3;channel++)hdr[(3*IW+3)*3+channel]=4.0f;
  post.bloomStrength=0.12f;post.bloomThreshold=1.0f;
  post.gaussianBloom=1;
  if(!dm1_modern_gl_create(&impulseGl,IW,IH)||
     !dm1_modern_gl_upload_reference_hdr(&impulseGl,&frame)||
     !dm1_modern_gl_present_bloom_rgba8(&impulseGl,plain,IW*4,1.0f,
          0.0f,post.bloomThreshold,0.0f,0.0f,1)||
     !dm1_modern_gl_present_bloom_rgba8(&impulseGl,gpuLdr,IW*4,1.0f,
          post.bloomStrength,post.bloomThreshold,0.0f,0.0f,1)||
     !dm1_modern_postprocess(&frame,scratch,&post)||
     !dm1_modern_tonemap_rgba8(&frame,cpuLdr,IW*4,1.0f))return 44;
  /* A second linear attachment preserves highlights without changing
   * the SDR screenshot. Compare every post-bloom sample before clipping. */
  {
   uint16_t half[IN*4];
   float linear[IN*4];
   uint8_t sdr[IN*4];
   Dm1ModernHdrPlane output={half,IN,IW,IH,4.0f,100,0};
   if(!dm1_modern_gl_present_dof_dual(&impulseGl,sdr,IW*4,1.0f,
      post.bloomStrength,post.bloomThreshold,0,0,1,0,0,&output) ||
      !output.valid || memcmp(sdr,gpuLdr,sizeof(sdr)) ||
      !SDL_ConvertPixelsAndColorspace(IW,IH,SDL_PIXELFORMAT_RGBA64_FLOAT,
        SDL_COLORSPACE_SRGB_LINEAR,0,half,IW*8,SDL_PIXELFORMAT_RGBA128_FLOAT,
        SDL_COLORSPACE_SRGB_LINEAR,0,linear,IW*16))return 51;
   for(int i=0;i<IN;i++){
    float expected[3];
    int row=IH-1-i/IW,at=4*(row*IW+i%IW);
    dm1_modern_hdr_linear_rgb(hdr+3*i,1,4,expected);
    for(int c=0;c<3;c++)
     if(fabsf(linear[at+c]-expected[c])>0.003f || linear[at+3]!=1)return 52;
   }
   if(linear[4*(IW*3+3)]<=2.5f)return 53;
   output.capacity=IN-1;
   if(!dm1_modern_gl_present_dof_dual(&impulseGl,sdr,IW*4,1.0f,
      post.bloomStrength,post.bloomThreshold,0,0,1,0,0,&output) ||
      output.valid || memcmp(sdr,gpuLdr,sizeof(sdr)))return 54;
   memset(hdr,0,sizeof(hdr));hdr[0]=4;hdr[1]=2;hdr[2]=1;
   output.capacity=IN;output.brightness=50;
   if(!dm1_modern_gl_upload_reference_hdr(&impulseGl,&frame) ||
      !dm1_modern_gl_present_dof_dual(&impulseGl,sdr,IW*4,2,0,0,0,0,0,0,0,&output) ||
      !output.valid || half[0] || half[(IH-1)*IW*4]!=0x4100 ||
      half[(IH-1)*IW*4+1]!=0x3d00 || half[(IH-1)*IW*4+2]!=0x3900)return 55;
  }
  dm1_modern_gl_destroy(&impulseGl);
  return 0;
}

int main(void){
    enum { W=448,H=272,N=W*H };
    Dm1ModernGlAdapter adapter={0};
    Dm1ModernScene scene;
    Dm1ModernCamera camera={0};
    Dm1ModernFrame frame={0};
    SDL_Window *window;
    SDL_GLContext original;
    float before;
    void (APIENTRY *setViewport)(int,int,int,int);
    void (APIENTRY *getInteger)(unsigned int,int *);
    int viewport[4];
    uint8_t *cpuLdr,*gpuLdr;
    float *postScratch;
    Dm1ModernTemporalHistory history={0};
    Dm1ModernPostFx post={0};
    int i;
    static const uint8_t dark[4]={40,40,40,255};
    dm1_modern_scene_init(&scene);
    camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
    frame.width=W;frame.height=H;
    frame.hdrRgb=(float *)calloc(N*3,sizeof(float));
    frame.depth=(float *)calloc(N,sizeof(float));
    frame.normalXyz=(float *)calloc(N*3,sizeof(float));
    frame.velocityXy=(float *)calloc(N*2,sizeof(float));
    frame.materialId=(uint16_t *)calloc(N,sizeof(uint16_t));
    postScratch=(float *)calloc(N*3,sizeof(float));
    history.width=W;history.height=H;
    history.hdrRgb=(float *)calloc(N*3,sizeof(float));
    history.depth=(float *)calloc(N,sizeof(float));
    history.normalXyz=(float *)calloc(N*3,sizeof(float));
    if(!frame.hdrRgb||!frame.depth||!frame.normalXyz||!frame.velocityXy||!frame.materialId||!postScratch||
       !history.hdrRgb||!history.depth||!history.normalXyz)return 13;
    if(dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 14;
    if(!adapter.unavailable)return 15;
    dm1_modern_gl_adapter_destroy(&adapter);
    if(!SDL_Init(SDL_INIT_VIDEO)){
        SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
        if(!SDL_Init(SDL_INIT_VIDEO))return 77;
    }
    if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
    window=SDL_CreateWindow("GL adapter caller",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if(!window)return 77;
    original=SDL_GL_CreateContext(window);
    if(!original)return 77;
    if(!SDL_GL_MakeCurrent(window,original))return 16;
    int hdrError=check_display_hdr();
    if(hdrError)return hdrError;
    setViewport=(void *)SDL_GL_GetProcAddress("glViewport");
    getInteger=(void *)SDL_GL_GetProcAddress("glGetIntegerv");
    if(!setViewport||!getInteger)return 4;
    setViewport(7,9,16,24);
    for(i=0;i<8;i++)if(!dm1_modern_scene_set_cell(&scene,8,i+3,1,0))return 17;
    if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 18;
    if(SDL_GL_GetCurrentContext()!=original||SDL_GL_GetCurrentWindow()!=window)return 19;
    getInteger(0x0BA2u,viewport);
    if(viewport[0]!=7||viewport[1]!=9||viewport[2]!=16||viewport[3]!=24)return 5;
    cpuLdr=(uint8_t *)malloc(N*4);
    gpuLdr=(uint8_t *)malloc(N*4);
    if(!cpuLdr||!gpuLdr||
       !dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,1.3f)||
       !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,1.3f,
                                      &post,0.0f,0))return 7;
    {
        static uint16_t half[N*4];
        static uint8_t sdr[N*4];
        Dm1ModernHdrPlane plane={half,N,W,H,4,100,0};
        post.hdrOutput=&plane;
        if(!dm1_modern_gl_adapter_present(&adapter,&scene,&camera,sdr,W*4,1.3f,
                                          &post,0,0)||!plane.valid||memcmp(sdr,gpuLdr,N*4))return 115;
        if(dm1_modern_gl_adapter_present(&adapter,&scene,&camera,sdr,W*4-1,1.3f,
                                         &post,0,0)||plane.valid)return 116;
        plane.width--;
        if(!dm1_modern_gl_adapter_present(&adapter,&scene,&camera,sdr,W*4,1.3f,
                                          &post,0,0)||plane.valid||memcmp(sdr,gpuLdr,N*4))return 117;
        post.hdrOutput=NULL;
    }
    {
        /* Use an independent lateral context. Verify both edges against
         * its untone-mapped scene and keep the SDR attachment identical. */
        Dm1ModernGlAdapter side={0};
        static uint16_t half[N*4];
        static uint8_t sdr[N*4],dual[N*4];
        static float linear[N*4];
        Dm1ModernHdrPlane plane={half,N,W,H,4,100,0};
        /* The reference readback predates optional floor reflections. */
        const char *hint=SDL_GetHint("FIRESTAFF_DM1_MODERN_SSR");
        char *previous=hint?SDL_strdup(hint):NULL;
        if((hint&&!previous) ||
           !SDL_SetHintWithPriority("FIRESTAFF_DM1_MODERN_SSR","0",SDL_HINT_OVERRIDE))return 121;
        if(!dm1_modern_gl_adapter_lateral(&side,&scene,&camera,1,W,H,sdr,32) ||
           !dm1_modern_gl_adapter_lateral_hdr(&side,&scene,&camera,1,W,H,dual,32,&plane) ||
           !plane.valid || memcmp(sdr,dual,sizeof(sdr)) ||
           !SDL_ConvertPixelsAndColorspace(W,H,SDL_PIXELFORMAT_RGBA64_FLOAT,
               SDL_COLORSPACE_SRGB_LINEAR,0,half,W*8,SDL_PIXELFORMAT_RGBA128_FLOAT,
               SDL_COLORSPACE_SRGB_LINEAR,0,linear,W*16))return 118;
        int bright[2]={0};
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            if(x>=W/4 && x<W*3/4)continue;
            int at=((H-1-y)*W+x)*4;
            float expected[3];
            dm1_modern_hdr_linear_rgb(frame.hdrRgb+(y*W+x)*3,32,4,expected);
            for(int c=0;c<3;c++)
                if(fabsf(linear[at+c]-expected[c])>0.004f)return 119;
            bright[x>=W/2]+=linear[at]>1;
        }
        if(!bright[0] || !bright[1] ||
           dm1_modern_gl_adapter_lateral_hdr(&side,&scene,&camera,1,0,H,dual,32,&plane) ||
           plane.valid)return 120;
        dm1_modern_gl_adapter_destroy(&side);
        SDL_ResetHint("FIRESTAFF_DM1_MODERN_SSR");
        if(previous){
            SDL_SetHint("FIRESTAFF_DM1_MODERN_SSR",previous);
            SDL_free(previous);
        }
    }
    {
        uint16_t ids[7*5];
        Dm1ModernMaterialRegion patch={W/2-3,H/2-1,7,5,ids,7*5,0};
        if(post.materialRegion)return 110;
        post.materialRegion=&patch;
        if(!dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,1.3f,
                                         &post,0.0f,0)||!patch.valid)return 111;
        for(int y=0;y<patch.height;y++)
            if(memcmp(ids+y*7,frame.materialId+(y+patch.y)*W+patch.x,7*sizeof(*ids)))return 112;
        /* A rejected input cannot reauthorize the previous material page.
         * Missing optional coverage leaves the normal presentation intact. */
        if(dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4-1,1.3f,
                                        &post,0.0f,0)||patch.valid)return 113;
        patch.capacity--;
        if(!dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,1.3f,
                                         &post,0.0f,0)||patch.valid)return 114;
        post.materialRegion=NULL;
    }
    {
        double error=0;
        int pixel,channel;
        for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
            error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
        printf("adapter viewport CPU/GPU LDR MAE %.3f/255\n",error/(N*3));
        if(error/(N*3)>2.0||SDL_GL_GetCurrentContext()!=original||
           SDL_GL_GetCurrentWindow()!=window)return 8;
    }
    /* FSR 1: flat areas stay exact, sharpening overshoots an edge only a
     * little and pixels outside the mask neither change nor bleed. */
    {
        enum { MW=16,MH=8,IN=4,OUT=8,SW=MW*IN,SH=MH*IN,DW=MW*OUT,DH=MH*OUT };
        static uint8_t in[SW*SH*4],out[DW*DH*4],mask[MW*MH];
        int soft=0,low=255,high=0;
        for(int y=0;y<MH;y++)for(int x=0;x<MW;x++)mask[y*MW+x]=x<12?1:2;
        for(int y=0;y<SH;y++)for(int x=0;x<SW;x++){
            uint8_t value=x>=12*IN?255:x+y/2>=24?200:40;
            uint8_t pixel[4]={value,value,x>=12*IN?0:value,255};
            memcpy(in+(y*SW+x)*4,pixel,4);
        }
        if(!dm1_modern_gl_adapter_upscale(&adapter,in,SW,SH,mask,MW,MH,out,DW,DH))return 130;
        for(int y=0;y<DH;y++)for(int x=0;x<DW;x++){
            const uint8_t *p=out+(y*DW+x)*4;
            int column=x/2+(y/2)/2;
            if(p[3]!=255)return 131;
            if(x>=12*OUT){if(p[0]!=255||p[1]!=255||p[2]!=0)return 132;continue;}
            if(p[0]!=p[1]||p[1]!=p[2])return 133;
            if(p[0]<low)low=p[0];
            if(p[0]>high)high=p[0];
            if(column<20&&abs(p[0]-40)>1)return 134;
            if(column>28&&abs(p[0]-200)>1)return 135;
            soft+=p[0]>45&&p[0]<195;
        }
        /* The slanted edge is smoothed instead of copied in blocks. */
        if(soft<DH/2)return 136;
        if(dm1_modern_gl_adapter_upscale(&adapter,in,SW,SH,mask,MW,MH,out,SW-1,DH) ||
           dm1_modern_gl_adapter_upscale(&adapter,in,SW,SH,mask,MW+1,MH,out,DW,DH) ||
           SDL_GL_GetCurrentContext()!=original)return 137;
        printf("FSR 1: %d softened edge pixels, range %d to %d\n",soft,low,high);
        if(low<10||high>240)return 138;
    }
    /* The viewport-only API cannot alter caller-owned HUD pixels. */
    {
        enum { OUT_W=W+32,OUT_H=H+32,OUT_N=OUT_W*OUT_H*4 };
        uint8_t cpuHud[OUT_N],gpuHud[OUT_N];int x,y;
        for(i=0;i<OUT_N;i++)cpuHud[i]=gpuHud[i]=(uint8_t)((i*17)%251);
        for(y=0;y<H;y++)for(x=0;x<W;x++){
            memcpy(cpuHud+((y+16)*OUT_W+x+16)*4,cpuLdr+(y*W+x)*4,4);
            memcpy(gpuHud+((y+16)*OUT_W+x+16)*4,gpuLdr+(y*W+x)*4,4);
        }
        for(y=0;y<OUT_H;y++)for(x=0;x<OUT_W;x++)
            if((x<16||x>=16+W||y<16||y>=16+H)&&
               memcmp(cpuHud+(y*OUT_W+x)*4,gpuHud+(y*OUT_W+x)*4,4))return 9;
    }
    {
        uint64_t cpuNs=0,gpuNs=0,renderNs=0;int run;
        Dm1ModernExposure exposureState={0};
        Dm1ModernExposureSettings exposureSettings={0.18f,0.2f,4.0f,2.0f};
        for(run=0;run<30;run++){
            uint64_t start=SDL_GetTicksNS();
            if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 24;
            renderNs+=SDL_GetTicksNS()-start;
            if(!dm1_modern_exposure_update(&frame,&exposureState,&exposureSettings,1.0f/60.0f))return 25;
            start=SDL_GetTicksNS();
            if(!dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,1.3f))return 26;
            cpuNs+=SDL_GetTicksNS()-start;
            start=SDL_GetTicksNS();
            if(!dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,1.3f,
                                               &post,0.0f,0))return 27;
            gpuNs+=SDL_GetTicksNS()-start;
        }
        printf("adapter HDR render+readback %.3f ms; CPU tone %.3f ms; GPU present+LDR readback %.3f ms\n",
            renderNs/30000000.0,cpuNs/30000000.0,gpuNs/30000000.0);
        if(!exposureState.valid||
           !dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,exposureState.value)||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                            exposureState.value,&post,0.0f,0))return 29;
        {
            double error=0;int pixel,channel;
            for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
                error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
            printf("adapted exposure %.3f, viewport LDR MAE %.3f/255\n",
                   exposureState.value,error/(N*3));
            if(error/(N*3)>2.0)return 30;
        }
    }
    if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame)||
       !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,1.3f,
                                      &post,0.8f,1))return 28;
    {
        float *scratch=(float *)malloc(N*3*sizeof(float));
        double error=0;int pixel,channel;
        post.bloomStrength=0.12f;post.bloomThreshold=1.0f;
        post.motionBlurStrength=0.20f;post.contactAoStrength=0.15f;
        if(!scratch||!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame)||
           !dm1_modern_postprocess(&frame,scratch,&post)||
           !dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,1.3f)||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                            1.3f,&post,0.0f,0))return 33;
        for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
            error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
        printf("combined post CPU/GPU LDR MAE %.3f/255\n",error/(N*3));
        if(error/(N*3)>2.0)return 34;
        post=(Dm1ModernPostFx){0};
        free(scratch);
    }
    if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame))return 35;
    before=frame.hdrRgb[((H/2)*W+W/2)*3];
    scene.materials[0].albedo=(Dm1ModernTexture){dark,1,1,4};
    if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame))return 20;
    if(fabsf(frame.hdrRgb[((H/2)*W+W/2)*3]-before)<=0.001f)return 21;
    if(!dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,1.3f)||
       !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                      1.3f,&post,0.8f,0))return 31;
    {
        double error=0;int pixel,channel;
        for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
            error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
        if(error/(N*3)>2.0)return 32;
    }
    for(i=0;i<20;i++)if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame))return 20;
    if(SDL_GL_GetCurrentContext()!=original||SDL_GL_GetCurrentWindow()!=window)return 19;
    {
        Dm1ModernPrimitive object={0};
        object.kind=DM1_MODERN_ITEM;object.x=7.0f;object.z=5.5f;
        object.width=0.4f;object.height=0.4f;object.materialId=5;
        if(!dm1_modern_scene_add_primitive(&scene,&object))return 10;
        scene.primitiveContactShadowStrength=0.6f;
        post.bloomStrength=0.2f;
        post.bloomThreshold=0.7f;post.motionBlurStrength=0.3f;
        post.contactAoStrength=0.2f;
        post.motionBlurQuality=1;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                          1.3f,&post,0.8f,1))return 12;
        if(!dm1_modern_temporal_resolve(&frame,&history,postScratch,0.8f)||
           !dm1_modern_postprocess(&frame,postScratch,&post)||
           !dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,1.3f))return 33;
        {double error=0;int pixel,channel;
         for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
          error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
         printf("combined contacts/temporal/post MAE %.3f/255\n",error/(N*3));
         if(error/(N*3)>2.0)return 34;
        }
        camera.previousX=camera.x;camera.x+=0.018f;
        dm1_modern_camera_advance_jitter(&camera,1);
        post.motionJitterX=camera.jitterX-camera.previousJitterX;
        post.motionJitterY=camera.jitterY-camera.previousJitterY;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                          1.3f,&post,0.8f,0)||
           !dm1_modern_temporal_resolve(&frame,&history,postScratch,0.8f)||
           !dm1_modern_postprocess(&frame,postScratch,&post)||
           !dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,1.3f))return 35;
        {double error=0;int pixel,channel;
         for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
          error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
         printf("moving combined contacts/temporal/post MAE %.3f/255\n",error/(N*3));
         if(error/(N*3)>3.0)return 36;
        }
        dm1_modern_temporal_reset(&history);
        dm1_modern_camera_advance_jitter(&camera,2);
        post.motionJitterX=camera.jitterX-camera.previousJitterX;
        post.motionJitterY=camera.jitterY-camera.previousJitterY;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                          1.3f,&post,0.8f,1)||
           !dm1_modern_temporal_resolve(&frame,&history,postScratch,0.8f)||
           !dm1_modern_postprocess(&frame,postScratch,&post)||
           !dm1_modern_tonemap_rgba8(&frame,cpuLdr,W*4,1.3f))return 37;
        {double error=0;int pixel,channel;
         for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
          error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
         printf("camera-cut combined MAE %.3f/255\n",error/(N*3));
         if(error/(N*3)>2.0)return 38;
        }
        {uint64_t elapsed,start;int run;
         start=SDL_GetTicksNS();
         for(run=0;run<30;run++){
          dm1_modern_camera_advance_jitter(&camera,(uint32_t)(run+3));
          if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
             !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                            1.3f,&post,0.8f,0))return 39;
         }
         elapsed=SDL_GetTicksNS()-start;
         printf("warm combined render/readback/contact/TAA/post/present %.3f ms\n",
                elapsed/30000000.0);
        }
        scene.primitives[0].x=9.0f;scene.primitives[0].z=5.5f;
        scene.primitives[0].previousX=9.0f;scene.primitives[0].previousZ=5.5f;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,gpuLdr,W*4,
                                          1.3f,&post,0.8f,1))return 40;
        scene.primitiveContactShadowStrength=0.0f;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,cpuLdr,W*4,
                                          1.3f,&post,0.8f,1))return 41;
        {double error=0;int pixel,channel;
         for(pixel=0;pixel<N;pixel++)for(channel=0;channel<3;channel++)
          error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
         printf("occluded primitive contact response %.3f/255\n",error/(N*3));
         if(error/(N*3)>0.05)return 42;
        }
    }
    {
        enum { RW=W+16,RH=H+8,RN=RW*RH };
        free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
        free(frame.velocityXy);free(frame.materialId);
        frame.width=RW;frame.height=RH;
        frame.hdrRgb=(float *)calloc(RN*3,sizeof(float));
        frame.depth=(float *)calloc(RN,sizeof(float));
        frame.normalXyz=(float *)calloc(RN*3,sizeof(float));
        frame.velocityXy=(float *)calloc(RN*2,sizeof(float));
        frame.materialId=(uint16_t *)calloc(RN,sizeof(uint16_t));
        if(!frame.hdrRgb||!frame.depth||!frame.normalXyz||!frame.velocityXy||!frame.materialId||
           !dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
           SDL_GL_GetCurrentContext()!=original||SDL_GL_GetCurrentWindow()!=window)return 3;
        getInteger(0x0BA2u,viewport);
        if(viewport[0]!=7||viewport[1]!=9||viewport[2]!=16||viewport[3]!=24)return 6;
    }
    /* The 4K and 32:9 drawables use the same high-resolution shading.
     * Returning to a short drawable must restore the base image exactly. */
    {
        enum { VW=896,VH=544,VN=VW*VH };
        static uint16_t ids[2][VN];
        static uint8_t rgba[3][4*VN];
        static const int sizes[][2]={{3840,1080},{3840,2160},{5120,1440},{1280,800}};
        Dm1ModernFrame viewport={VW,VH,NULL,NULL,NULL,NULL,ids[0]};
        Dm1ModernPostFx fx={0};
        dm1_modern_scene_init(&scene);
        for(i=3;i<9;i++)if(!dm1_modern_scene_set_cell(&scene,8,i,1,0))return 43;
        camera=(Dm1ModernCamera){0};
        camera.x=camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
        camera.yawRadians=0.07f;
        SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(),"FIRESTAFF_DM1_MODERN_SSAA");
        SDL_ResetHint("FIRESTAFF_DM1_MODERN_SSAA");
        for(i=0;i<4;i++){
            adapter.drawableWidth=sizes[i][0];adapter.drawableHeight=sizes[i][1];
            viewport.materialId=ids[i!=0];
            if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport)||
               !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[i<2?i:2],
                   VW*4,1.3f,&fx,0,1))return 44;
            if(i&&memcmp(ids[0],ids[1],sizeof(ids[0])))return 45;
            if(i==1&&!memcmp(rgba[0],rgba[1],sizeof(rgba[0])))return 46;
            if(i==2&&memcmp(rgba[2],rgba[1],sizeof(rgba[0])))return 47;
            if(i==3&&memcmp(rgba[2],rgba[0],sizeof(rgba[0])))return 48;
        }
        /* A zero ownership page enables PC34 grid traversal without
         * changing the material inputs. Compare with the all-face path
         * in an enclosed room, with additional walls behind each face. */
        static const uint8_t owner[224*136]={0};
        for(int z=0;z<12;z++)for(int x=0;x<12;x++)
            if((x<3 || x>7 || z<3 || z>7) &&
               !dm1_modern_scene_set_cell(&scene,x,z,1,0))return 49;
        scene.sourceSurfaceOwnerStride=224;
        for(int dir=0;dir<4;dir++){
            camera.yawRadians=(dir-1)*1.570796327f;
            for(int pass=0;pass<2;pass++){
                scene.sourceSurfaceOwner=pass?owner:NULL;
                viewport.materialId=ids[pass];
                if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport) ||
                   !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[pass],
                       VW*4,1.3f,&fx,0,1))return 50;
            }
            if(memcmp(ids[0],ids[1],sizeof(ids[0])) ||
               memcmp(rgba[0],rgba[1],sizeof(rgba[0])))return 51;
        }
        /* Source pages are mutable in place. Cached uploads must observe
         * changed contents, including after the page was temporarily absent. */
        static uint8_t mutableOwner[224*136],ornaments[224*136*4];
        memset(mutableOwner,1,sizeof(mutableOwner));
        memset(ornaments,0,sizeof(ornaments));
        for(size_t p=0;p<224u*136u;p++){
            ornaments[4*p]=220;ornaments[4*p+3]=255;
        }
        scene.sourceSurfaceOwner=mutableOwner;
        scene.sourceWallOrnamentsRgba=ornaments;
        scene.sourceSmoothSurfaces=0;
        viewport.materialId=ids[0];
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport) ||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[0],
               VW*4,1.3f,&fx,0,1))return 61;
        scene.sourceWallOrnamentsRgba=NULL;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport))return 62;
        for(size_t p=0;p<224u*136u;p++){
            ornaments[4*p]=0;ornaments[4*p+1]=220;
        }
        scene.sourceWallOrnamentsRgba=ornaments;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport) ||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[1],
               VW*4,1.3f,&fx,0,1) || !memcmp(rgba[0],rgba[1],sizeof(rgba[0])))return 63;
        for(size_t p=0;p<224u*136u;p++){
            ornaments[4*p]=220;ornaments[4*p+1]=0;
        }
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport) ||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[2],
               VW*4,1.3f,&fx,0,1) || memcmp(rgba[0],rgba[2],sizeof(rgba[0])))return 64;
        scene.sourceWallOrnamentsRgba=NULL;
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport) ||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[0],
               VW*4,1.3f,&fx,0,1))return 65;
        memset(mutableOwner,2,sizeof(mutableOwner));
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport) ||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[1],
               VW*4,1.3f,&fx,0,1) || !memcmp(rgba[0],rgba[1],sizeof(rgba[0])))return 66;
        memset(mutableOwner,1,sizeof(mutableOwner));
        if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,3,&viewport) ||
           !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,rgba[2],
               VW*4,1.3f,&fx,0,1) || memcmp(rgba[0],rgba[2],sizeof(rgba[0])))return 67;
        scene.sourceSurfaceOwner=NULL;
    }
    /* A dynamic scale change must retain the adapter and reproduce a fresh
     * target, including a temporal reset and subsequent presentation. */
    {
        static const int sizes[][2]={{448,272},{672,408},{896,544},{448,272}};
        const size_t capacity=896u*544u*4u;
        uint8_t *resized=malloc(capacity),*reference=malloc(capacity);
        Dm1ModernGlAdapter fresh={0};
        Dm1ModernFrame target={0};
        Dm1ModernPostFx fx={0};
        void *ownedState=adapter.state;
        if(!resized||!reference)return 52;
        {
            Dm1ModernGl backend={0};
            if(!dm1_modern_gl_create(&backend,224,136))return 56;
            if(dm1_modern_gl_resize(&backend,0,136) ||
               dm1_modern_gl_resize(&backend,224,0) ||
               dm1_modern_gl_resize(&backend,2147483647,136))return 57;
            if(!SDL_GL_MakeCurrent(NULL,NULL))return 58;
            if(dm1_modern_gl_resize(&backend,448,272))return 59;
            if(!SDL_GL_MakeCurrent(window,original) ||
               !dm1_modern_gl_resize(&backend,448,272) ||
               !dm1_modern_gl_resize(&backend,224,136))return 60;
            dm1_modern_gl_destroy(&backend);
        }
        SDL_SetHint("FIRESTAFF_DM1_MODERN_SSAA","0");
        dm1_modern_scene_init(&scene);
        for(int x=3;x<9;x++)if(!dm1_modern_scene_set_cell(&scene,8,x,1,0))return 53;
        camera=(Dm1ModernCamera){0};
        camera.x=camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
        for(i=0;i<4;i++){
            target.width=sizes[i][0];target.height=sizes[i][1];
            size_t bytes=(size_t)target.width*target.height*4u;
            if(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,4,&target)||
               adapter.state!=ownedState||
               !dm1_modern_gl_adapter_present(&adapter,&scene,&camera,resized,
                   target.width*4,1.3f,&fx,0.8f,1)||
               !dm1_modern_gl_adapter_render(&fresh,&scene,&camera,4,&target)||
               !dm1_modern_gl_adapter_present(&fresh,&scene,&camera,reference,
                   target.width*4,1.3f,&fx,0.8f,1)||
               memcmp(resized,reference,bytes))return 54;
            dm1_modern_gl_adapter_destroy(&fresh);
            if(SDL_GL_GetCurrentContext()!=original||
               SDL_GL_GetCurrentWindow()!=window)return 55;
        }
        SDL_ResetHint("FIRESTAFF_DM1_MODERN_SSAA");
        free(resized);free(reference);
    }
    dm1_modern_gl_adapter_destroy(&adapter);
    if(SDL_GL_GetCurrentContext()!=original||SDL_GL_GetCurrentWindow()!=window)return 19;
    if(adapter.state!=NULL)return 23;
    SDL_GL_DestroyContext(original);SDL_DestroyWindow(window);SDL_Quit();
    free(cpuLdr);free(gpuLdr);free(postScratch);
    free(history.hdrRgb);free(history.depth);free(history.normalXyz);
    free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
    free(frame.velocityXy);free(frame.materialId);
    return 0;
}
