/* Exercise the native 10-bit upload and GPU blits without an HDR monitor. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#if SDL_VERSION_ATLEAST(3, 4, 0)
/* Exercise a real SDL GPU renderer on SDR. Only display properties
 * and advertised composition support are simulated for this test. */
static SDL_PropertiesID simulatedWindow;
static int supportsPQ,probes;
static SDL_PropertiesID window_properties(SDL_Window *window)
{
    return simulatedWindow?simulatedWindow:SDL_GetWindowProperties(window);
}
static bool supports_composition(SDL_GPUDevice *device,SDL_Window *window,
                                  SDL_GPUSwapchainComposition composition)
{
    if (!simulatedWindow) return SDL_WindowSupportsGPUSwapchainComposition(device,window,composition);
    assert(composition==SDL_GPU_SWAPCHAINCOMPOSITION_HDR10_ST2084);
    probes++;
    return supportsPQ;
}
#define SDL_GetWindowProperties window_properties
#define SDL_WindowSupportsGPUSwapchainComposition supports_composition
#include "../src/engine/m11_dm1_pq_gpu.h"
#undef SDL_WindowSupportsGPUSwapchainComposition
#undef SDL_GetWindowProperties

static void verify_standby(M11_PQDisplay *pq,SDL_Window *window)
{
    simulatedWindow=SDL_CreateProperties();
    assert(simulatedWindow);
    assert(SDL_SetFloatProperty(simulatedWindow,SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT,1));
    assert(SDL_SetFloatProperty(simulatedWindow,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,4));
    supportsPQ=1;
    SDL_Renderer *renderer=m11_pq_create(pq,window);
    assert(renderer && pq->device && !pq->active && probes==1);
    assert(!m11_pq_display_range(pq,window));
    assert(SDL_RenderClear(renderer) && SDL_RenderPresent(renderer));
    assert(SDL_SetBooleanProperty(simulatedWindow,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,true));
    assert(m11_pq_display_range(pq,window)==4 && probes==2);
    /* Lose support between staging and presentation. Recheck before
     * touching the swapchain, then retry after returning to HDR. */
    supportsPQ=0;
    assert(!m11_pq_switch(pq,window,1,1) && !pq->active && probes==3);
    assert(!m11_pq_display_range(pq,window));
    assert(SDL_SetBooleanProperty(simulatedWindow,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,false));
    assert(!m11_pq_display_range(pq,window));
    supportsPQ=1;
    assert(SDL_SetBooleanProperty(simulatedWindow,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,true));
    assert(m11_pq_display_range(pq,window)==4);
    assert(SDL_RenderClear(renderer) && SDL_RenderPresent(renderer));
    SDL_DestroyRenderer(renderer);
    supportsPQ=0;
    assert(!m11_pq_create(pq,window) && !pq->device);
    SDL_DestroyProperties(simulatedWindow);
    simulatedWindow=0;
}
#endif

#if SDL_VERSION_ATLEAST(3, 4, 0)
/* Compare the DM1 upload encoder against the scalar reference across
 * multiple stripes, repeated rows, vector tails and padded uploads. */
static void verify_parallel_encoding(void)
{
    enum { W=2051,H=1025,PITCH=2112 };
    static M11_PQTable table;
    uint16_t *src=malloc((size_t)W*H*4*sizeof(*src));
    uint32_t *scalar=malloc((size_t)PITCH*H*sizeof(*scalar));
    uint32_t *parallel=malloc((size_t)PITCH*H*sizeof(*parallel));
    assert(src && scalar && parallel);
    uint32_t seed=0x93241234u;
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) for (int c=0;c<4;c++) {
        seed=seed*1664525u+1013904223u;
        src[((size_t)y*W+x)*4+c]=(uint16_t)(seed>>16);
    }
    for (int y=1;y<H;y+=4)
        memcpy(src+(size_t)y*W*4,src+(size_t)(y-1)*W*4,(size_t)W*8);
    memset(scalar,0xa5,(size_t)PITCH*H*sizeof(*scalar));
    memset(parallel,0xa5,(size_t)PITCH*H*sizeof(*parallel));
    m11_pq_prepare(&table,203);
    m11_pq_pack(&table,src,scalar,W,H,PITCH);
    m11_pq_pack_parallel(&table,src,parallel,W,H,PITCH);
    assert(!memcmp(scalar,parallel,(size_t)PITCH*H*sizeof(*scalar)));
    free(parallel);
    free(scalar);
    free(src);
}

#define RGB10(r,g,b) (0xc0000000u | (r) | ((g)<<10) | ((b)<<20))
/* A real side-strip width exposes Metal's tight upload stride. Download
 * with an aligned destination and compare every visible pixel. */
static void verify_side_upload(M11_PQDisplay *pq)
{
    enum { W=2848,H=3,READ_PITCH=2880 };
    uint16_t *src=malloc((size_t)W*H*8);
    assert(src);
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
        uint16_t *p=src+((size_t)y*W+x)*4;
        p[0]=(uint16_t)(0x3000+((x*13+y*71)&1023));
        p[1]=(uint16_t)(0x3400+((x*7+y*137)&1023));
        p[2]=(uint16_t)(0x3800+((x*3+y*29)&1023));
        p[3]=0x3c00;
    }
    SDL_GPUDevice *device=pq->device;
    m11_pq_prepare(&pq->table,203);
    assert(m11_pq_stage(pq,&pq->sides,src,W,H));
    SDL_GPUTransferBufferCreateInfo info={0};
    info.usage=SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    info.size=READ_PITCH*H*4;
    SDL_GPUTransferBuffer *download=SDL_CreateGPUTransferBuffer(device,&info);
    SDL_GPUCommandBuffer *cmd=SDL_AcquireGPUCommandBuffer(device);
    assert(download && cmd);
    SDL_GPUCopyPass *pass=SDL_BeginGPUCopyPass(cmd);
    assert(pass);
    m11_pq_upload(pass,&pq->sides);
    SDL_EndGPUCopyPass(pass);
    pass=SDL_BeginGPUCopyPass(cmd);
    assert(pass);
    SDL_GPUTextureRegion region={pq->sides.texture,0,0,0,0,0,W,H,1};
    SDL_GPUTextureTransferInfo dest={download,0,READ_PITCH,H};
    SDL_DownloadFromGPUTexture(pass,&region,&dest);
    SDL_EndGPUCopyPass(pass);
    assert(SDL_SubmitGPUCommandBuffer(cmd) && SDL_WaitForGPUIdle(device));
    const uint32_t *pixels=SDL_MapGPUTransferBuffer(device,download,false);
    assert(pixels);
    for (int y=0;y<H;y++) for (int x=0;x<W;x++)
        assert(pixels[(size_t)y*READ_PITCH+x]==m11_pq_pixel(&pq->table,src+((size_t)y*W+x)*4));
    SDL_UnmapGPUTransferBuffer(device,download);
    SDL_ReleaseGPUTransferBuffer(device,download);
    m11_pq_release(device,&pq->sides);
    free(src);
}

static void verify_blits(M11_PQDisplay *pq)
{
    const uint16_t center[]={
        0x3c00,0,0,0x3c00, 0,0x3c00,0,0x3c00,
        0,0,0x3c00,0x3c00, 0x3c00,0x3c00,0x3c00,0x3c00
    };
    SDL_GPUDevice *device=pq->device;
    m11_pq_prepare(&pq->table,203);
    assert(!m11_pq_stage(pq,&pq->center,center,3841,1));
    assert(m11_pq_stage(pq,&pq->center,center,2,2));
    assert(m11_pq_stage(pq,&pq->sides,center,2,2));
    int pitch=!strcmp(SDL_GetGPUDeviceDriver(device),"metal")?2:64;
    assert(pq->center.pitch==pitch && pq->sides.pitch==pitch);
    SDL_GPUTextureCreateInfo targetInfo={0};
    targetInfo.type=SDL_GPU_TEXTURETYPE_2D;
    targetInfo.format=SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM;
    targetInfo.usage=SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    targetInfo.width=6;
    targetInfo.height=2;
    targetInfo.layer_count_or_depth=targetInfo.num_levels=1;
    SDL_GPUTexture *target=SDL_CreateGPUTexture(device,&targetInfo);
    SDL_GPUTransferBufferCreateInfo read={0};
    read.usage=SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    read.size=2*256;
    SDL_GPUTransferBuffer *download=SDL_CreateGPUTransferBuffer(device,&read);
    assert(target && download);
    for (int wide=0;wide<=1;wide++) {
        SDL_GPUCommandBuffer *cmd=SDL_AcquireGPUCommandBuffer(device);
        assert(cmd);
        SDL_GPUCopyPass *pass=SDL_BeginGPUCopyPass(cmd);
        assert(pass);
        m11_pq_upload(pass,&pq->center);
        m11_pq_upload(pass,&pq->sides);
        SDL_EndGPUCopyPass(pass);
        Dm1LateralLayout sides={{{0,0,1,2},{1,0,1,2}},{{1,0,1,2},{4,0,1,2}}};
        m11_pq_blit(cmd,target,pq,(SDL_Rect){2,0,2,2},wide?&sides:NULL);
        pass=SDL_BeginGPUCopyPass(cmd);
        assert(pass);
        SDL_GPUTextureRegion region={target,0,0,0,0,0,6,2,1};
        SDL_GPUTextureTransferInfo dest={download,0,64,2};
        SDL_DownloadFromGPUTexture(pass,&region,&dest);
        SDL_EndGPUCopyPass(pass);
        assert(SDL_SubmitGPUCommandBuffer(cmd));
        assert(SDL_WaitForGPUIdle(device));
        const uint32_t *p=SDL_MapGPUTransferBuffer(device,download,false);
        assert(p);
        assert(p[2]==RGB10(545,335,225) && p[3]==RGB10(479,585,355));
        assert(p[66]==RGB10(296,201,582) && p[67]==RGB10(594,594,594));
        assert(p[0]==RGB10(0,0,0) && p[69]==RGB10(0,0,0));
        assert(p[1]==(wide?p[66]:p[0]) && p[4]==(wide?p[67]:p[0]));
        assert(p[65]==(wide?p[2]:p[0]) && p[68]==(wide?p[3]:p[0]));
        SDL_UnmapGPUTransferBuffer(device,download);
    }
    SDL_ReleaseGPUTransferBuffer(device,download);
    SDL_ReleaseGPUTexture(device,target);
    m11_pq_release(device,&pq->center);
    m11_pq_release(device,&pq->sides);
}
#endif

int main(void)
{
#if SDL_VERSION_ATLEAST(3, 4, 0)
    /* At 4x the side texture is 2848 pixels across. Its second
     * row starts 128 bytes earlier on Metal than on D3D12. */
    assert(m11_pq_upload_pitch("metal",2848)==2848);
    assert(m11_pq_upload_pitch("direct3d12",2848)==2880);
    assert(m11_pq_upload_pitch("vulkan",2848)==2880);
    assert(m11_pq_upload_pitch("metal",3840)==3840);
    static M11_PQDisplay pq;
    verify_parallel_encoding();
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    SDL_Window *window=SDL_CreateWindow("PQ readback",320,200,SDL_WINDOW_HIDDEN);
    SDL_Renderer *renderer=window?SDL_CreateGPURenderer(NULL,window):NULL;
    int result=77;
    if (renderer) {
        pq.device=SDL_GetGPURendererDevice(renderer);
        assert(pq.device);
        int supported=SDL_WindowSupportsGPUSwapchainComposition(pq.device,window,
            SDL_GPU_SWAPCHAINCOMPOSITION_HDR10_ST2084);
        printf("GPU %s, HDR10 swapchain supported=%d\n",SDL_GetGPUDeviceDriver(pq.device),supported);
        if (SDL_GPUTextureSupportsFormat(pq.device,SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM,
                SDL_GPU_TEXTURETYPE_2D,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER)) {
            verify_blits(&pq);
            verify_side_upload(&pq);
            if (supported && m11_pq_headroom(SDL_GetWindowProperties(window))) {
                assert(m11_pq_switch(&pq,window,1,1));
                assert(m11_pq_switch(&pq,window,1,0));
            }
            assert(SDL_RenderClear(renderer) && SDL_RenderPresent(renderer));
            result=0;
        }
        SDL_DestroyRenderer(renderer);
        if (!result) verify_standby(&pq,window);
    }
    if (result==77) fprintf(stderr,"GPU readback unavailable: %s\n",SDL_GetError());
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
#else
    return 77;
#endif
}
