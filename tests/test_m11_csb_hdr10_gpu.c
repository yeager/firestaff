/* Verify CSB's native PQ upload without requiring an HDR display. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if SDL_VERSION_ATLEAST(3, 4, 0)
#include "../src/engine/m11_dm1_pq_gpu.h"
#include "../src/engine/m11_csb_pq_threads.h"

static int check_stage_bounds(void)
{
    M11_PQDisplay pq={0};
    M11_PQImage image={0}, before;
    uint16_t pixel[4]={0};
    image.w=7;
    image.h=9;
    image.pitch=64;
    before=image;
    /* All rejected requests must leave the existing allocation untouched.
     * No GPU device is needed to exercise these guards. */
    if (m11_pq_stage_encoded(&pq,&image,pixel,1,1,m11_csb_pq_pack))
        return 0; /* The table has not been prepared. */
    m11_pq_prepare(&pq.table,203.0f);
    if (m11_pq_stage_encoded(&pq,&image,NULL,1,1,m11_csb_pq_pack) ||
        m11_pq_stage_encoded(&pq,&image,pixel,1,1,NULL) ||
        m11_pq_stage_encoded(&pq,&image,pixel,0,1,m11_csb_pq_pack) ||
        m11_pq_stage_encoded(&pq,&image,pixel,1,-1,m11_csb_pq_pack) ||
        m11_pq_stage_encoded(&pq,&image,pixel,7681,1,m11_csb_pq_pack) ||
        m11_pq_stage_encoded(&pq,&image,pixel,1,4321,m11_csb_pq_pack))
        return 0;
    return image.texture==before.texture && image.upload==before.upload &&
        image.w==before.w && image.h==before.h && image.pitch==before.pitch &&
        m11_pq_upload_pitch("metal",67)==67 &&
        m11_pq_upload_pitch("vulkan",67)==128 &&
        m11_pq_upload_pitch("direct3d12",64)==64;
}

static int check_upload(M11_PQDisplay *pq, int width)
{
    enum { HEIGHT=3 };
    int pitch=m11_pq_upload_pitch(SDL_GetGPUDeviceDriver(pq->device),width);
    uint16_t *src=malloc((size_t)width*HEIGHT*8u);
    SDL_GPUTransferBuffer *download=NULL;
    SDL_GPUTransferBufferCreateInfo info={0};
    int ok=0;
    if (!src) goto done;
    for (int y=0;y<HEIGHT;++y) for (int x=0;x<width;++x) {
        size_t i=((size_t)y*width+x)*4u;
        /* Two identical rows also exercise the repeated-row encoder. */
        unsigned seed=(unsigned)x*40503u+(y==2?71u:0u);
        src[i]=(uint16_t)seed;
        src[i+1]=(uint16_t)(seed*25173u+91u);
        src[i+2]=(uint16_t)(seed*109u+0x3800u);
        src[i+3]=0x3c00;
    }
    if (!m11_pq_stage_encoded(pq,&pq->center,src,width,HEIGHT,m11_csb_pq_pack))
        goto done;
    info.usage=SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    info.size=(Uint32)((size_t)pitch*HEIGHT*4u);
    download=SDL_CreateGPUTransferBuffer(pq->device,&info);
    if (!download) goto done;
    SDL_GPUCommandBuffer *cmd=SDL_AcquireGPUCommandBuffer(pq->device);
    if (!cmd) goto done;
    SDL_GPUCopyPass *pass=SDL_BeginGPUCopyPass(cmd);
    if (!pass) { SDL_CancelGPUCommandBuffer(cmd); goto done; }
    m11_pq_upload(pass,&pq->center);
    SDL_GPUTextureRegion region={pq->center.texture,0,0,0,0,0,width,HEIGHT,1};
    SDL_GPUTextureTransferInfo dest={download,0,pitch,HEIGHT};
    SDL_DownloadFromGPUTexture(pass,&region,&dest);
    SDL_EndGPUCopyPass(pass);
    if (!SDL_SubmitGPUCommandBuffer(cmd) || !SDL_WaitForGPUIdle(pq->device)) goto done;
    const uint32_t *pixels=SDL_MapGPUTransferBuffer(pq->device,download,false);
    if (!pixels) goto done;
    ok=1;
    for (int y=0;y<HEIGHT && ok;++y) for (int x=0;x<width;++x) {
        uint32_t expected=m11_pq_pixel(&pq->table,src+((size_t)y*width+x)*4u);
        if (pixels[(size_t)y*pitch+x]!=expected) {
            fprintf(stderr,"PQ readback mismatch at %d,%d, width %d\n",x,y,width);
            ok=0;
            break;
        }
    }
    SDL_UnmapGPUTransferBuffer(pq->device,download);
done:
    if (download) SDL_ReleaseGPUTransferBuffer(pq->device,download);
    m11_pq_release(pq->device,&pq->center);
    free(src);
    return ok;
}
#endif

int main(void)
{
#if SDL_VERSION_ATLEAST(3, 4, 0)
    static M11_PQDisplay pq;
    SDL_Window *window=NULL;
    SDL_Renderer *renderer=NULL;
    int result=77;
    if (!check_stage_bounds()) {
        fprintf(stderr,"CSB PQ staging bounds or pitch check failed\n");
        return 1;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    window=SDL_CreateWindow("CSB PQ readback",320,200,SDL_WINDOW_HIDDEN);
    if (window) renderer=SDL_CreateGPURenderer(NULL,window);
    if (!renderer) goto done;
    pq.device=SDL_GetGPURendererDevice(renderer);
    if (!pq.device || !SDL_GPUTextureSupportsFormat(pq.device,
        SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM,SDL_GPU_TEXTURETYPE_2D,
        SDL_GPU_TEXTUREUSAGE_SAMPLER)) goto done;
    m11_pq_prepare(&pq.table,203.0f);
    result=0;
    const int widths[]={67,2848,5120,7680};
    for (unsigned i=0;i<sizeof(widths)/sizeof(widths[0]);++i)
        if (!check_upload(&pq,widths[i])) { result=1; break; }
    if (!result) printf("CSB PQ upload readback passed on %s\n",
                        SDL_GetGPUDeviceDriver(pq.device));
done:
    if (result==77) fprintf(stderr,"GPU readback unavailable: %s\n",SDL_GetError());
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
#else
    return 77;
#endif
}
