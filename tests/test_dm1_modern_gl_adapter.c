#include "dm1_modern_gl_adapter.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <assert.h>
#include <math.h>
#include <stdlib.h>

int main(void){
    enum { W=96,H=64,N=W*H };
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
    int i;
    static const uint8_t dark[4]={40,40,40,255};
    dm1_modern_scene_init(&scene);
    camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
    frame.width=W;frame.height=H;
    frame.hdrRgb=(float *)calloc(N*3,sizeof(float));
    frame.depth=(float *)calloc(N,sizeof(float));
    frame.materialId=(uint16_t *)calloc(N,sizeof(uint16_t));
    assert(frame.hdrRgb&&frame.depth&&frame.materialId);
    assert(!dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame));
    assert(adapter.unavailable);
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
    assert(SDL_GL_MakeCurrent(window,original));
    setViewport=(void *)SDL_GL_GetProcAddress("glViewport");
    getInteger=(void *)SDL_GL_GetProcAddress("glGetIntegerv");
    if(!setViewport||!getInteger)return 4;
    setViewport(7,9,16,24);
    for(i=0;i<8;i++)assert(dm1_modern_scene_set_cell(&scene,8,i+3,1,0));
    assert(dm1_modern_gl_adapter_render(&adapter,&scene,&camera,1,&frame));
    assert(SDL_GL_GetCurrentContext()==original&&SDL_GL_GetCurrentWindow()==window);
    getInteger(0x0BA2u,viewport);
    if(viewport[0]!=7||viewport[1]!=9||viewport[2]!=16||viewport[3]!=24)return 5;
    before=frame.hdrRgb[((H/2)*W+W/2)*3];
    scene.materials[0].albedo=(Dm1ModernTexture){dark,1,1,4};
    assert(dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame));
    assert(fabsf(frame.hdrRgb[((H/2)*W+W/2)*3]-before)>0.001f);
    for(i=0;i<20;i++)assert(dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame));
    assert(SDL_GL_GetCurrentContext()==original&&SDL_GL_GetCurrentWindow()==window);
    {
        enum { RW=W+16,RH=H+8,RN=RW*RH };
        free(frame.hdrRgb);free(frame.depth);free(frame.materialId);
        frame.width=RW;frame.height=RH;
        frame.hdrRgb=(float *)calloc(RN*3,sizeof(float));
        frame.depth=(float *)calloc(RN,sizeof(float));
        frame.materialId=(uint16_t *)calloc(RN,sizeof(uint16_t));
        if(!frame.hdrRgb||!frame.depth||!frame.materialId||
           !dm1_modern_gl_adapter_render(&adapter,&scene,&camera,2,&frame)||
           SDL_GL_GetCurrentContext()!=original||SDL_GL_GetCurrentWindow()!=window)return 3;
        getInteger(0x0BA2u,viewport);
        if(viewport[0]!=7||viewport[1]!=9||viewport[2]!=16||viewport[3]!=24)return 6;
    }
    dm1_modern_gl_adapter_destroy(&adapter);
    assert(SDL_GL_GetCurrentContext()==original&&SDL_GL_GetCurrentWindow()==window);
    assert(adapter.state==NULL);
    SDL_GL_DestroyContext(original);SDL_DestroyWindow(window);SDL_Quit();
    free(frame.hdrRgb);free(frame.depth);free(frame.materialId);
    return 0;
}
