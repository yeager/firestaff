/* Exercise the native 10-bit upload and GPU blits without an HDR monitor. */
#include <SDL3/SDL.h>
#include <stdio.h>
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
#define RGB10(r,g,b) (0xc0000000u | (r) | ((g)<<10) | ((b)<<20))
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
    assert(pq->center.pitch==m11_pq_upload_pitch(SDL_GetGPUDeviceDriver(device),2));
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
    static M11_PQDisplay pq;
    /* Metal 3.4.14 reads tightly packed upload rows. Other drivers retain
     * the D3D12-compatible alignment, including widths just over a boundary. */
    assert(m11_pq_upload_pitch("metal",2)==2);
    assert(m11_pq_upload_pitch("metal",65)==65);
    assert(m11_pq_upload_pitch("direct3d12",2)==64);
    assert(m11_pq_upload_pitch("direct3d12",65)==128);
    assert(m11_pq_upload_pitch(NULL,3840)==3840);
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
