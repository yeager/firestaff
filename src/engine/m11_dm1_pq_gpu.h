#ifndef FIRESTAFF_M11_DM1_PQ_GPU_H
#define FIRESTAFF_M11_DM1_PQ_GPU_H

#include <SDL3/SDL.h>
#include "m11_dm1_pq.h"
#include "m11_csb_pq_threads.h"
#include "dm1_modern_lateral_layout.h"

#if SDL_VERSION_ATLEAST(3, 4, 0)
typedef struct M11_PQImage {
    SDL_GPUTexture *texture;
    SDL_GPUTransferBuffer *upload;
    int w,h,pitch; /* Transfer row stride in pixels. */
} M11_PQImage;

typedef struct M11_PQDisplay {
    SDL_GPUDevice *device; /* Borrowed from the window's SDL GPU renderer. */
    M11_PQTable table;
    M11_PQImage center,sides;
    int active;
    SDL_DisplayID display;
    Uint64 nextProbe;
    int supported;
} M11_PQDisplay;

static inline void m11_pq_release(SDL_GPUDevice *device,M11_PQImage *image)
{
    if (image->texture) SDL_ReleaseGPUTexture(device,image->texture);
    if (image->upload) SDL_ReleaseGPUTransferBuffer(device,image->upload);
    *image=(M11_PQImage){0};
}

static inline float m11_pq_white(SDL_PropertiesID props)
{
    float white=SDL_GetFloatProperty(props,SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT,0);
    if (!isfinite(white) || white<=0) return 0;
#ifdef SDL_PLATFORM_WINDOWS
    /* Windows scRGB units are 80 cd/m2 at 1.0. */
    return white<125 ? white*80.0f : 0;
#else
    /* ITU-R BT.2408 HDR reference white where SDL supplies no nit scale. */
    return 203.0f;
#endif
}

static inline float m11_pq_headroom(SDL_PropertiesID props)
{
    if (!props || !SDL_GetBooleanProperty(props,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,false)) return 0;
    float white=m11_pq_white(props);
    float range=SDL_GetFloatProperty(props,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,0);
    return white>0 && isfinite(range) && range>1 ? fminf(range,10000.0f/white) : 0;
}

/* Vulkan queries the current surface formats and D3D12 checks the
 * swapchain colour space (SDL 3.4.14 SDL_gpu_vulkan.c:9853-9899 and
 * SDL_gpu_d3d12.c:6609-6657). Avoid repeating those calls for each
 * layer. Recheck immediately on HDR activation or a monitor change.
 * A transient unsupported result must not disable later HDR frames. */
static inline float m11_pq_display_range(M11_PQDisplay *pq,SDL_Window *window)
{
    float range=m11_pq_headroom(SDL_GetWindowProperties(window));
    SDL_DisplayID display=range?SDL_GetDisplayForWindow(window):0;
    if (!display) {
        pq->display=0;
        return 0;
    }
    Uint64 now=SDL_GetTicks();
    if (display!=pq->display || now>=pq->nextProbe) {
        pq->display=display;
        pq->supported=SDL_WindowSupportsGPUSwapchainComposition(pq->device,window,
            SDL_GPU_SWAPCHAINCOMPOSITION_HDR10_ST2084);
        pq->nextProbe=now+1000;
    }
    return pq->supported?range:0;
}

/* SDL 3.4.14 SDL_render_gpu.c:1786-1814. The renderer claims the
 * window itself. Do not claim it a second time or destroy its device. */
static inline SDL_Renderer *m11_pq_create(M11_PQDisplay *pq,SDL_Window *window)
{
    pq->device=NULL;
    /* The GPU renderer starts with an SDR backbuffer. Keep it when
     * the surface advertises PQ even if the current monitor is SDR. */
    pq->display=0;
    SDL_Renderer *renderer=SDL_CreateGPURenderer(NULL,window);
    if (!renderer) return NULL;
    SDL_GPUDevice *device=SDL_GetGPURendererDevice(renderer);
    if (!device || !SDL_WindowSupportsGPUSwapchainComposition(device,window,
                       SDL_GPU_SWAPCHAINCOMPOSITION_HDR10_ST2084) ||
        !SDL_GPUTextureSupportsFormat(device,SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM,
                                       SDL_GPU_TEXTURETYPE_2D,SDL_GPU_TEXTUREUSAGE_SAMPLER)) {
        SDL_DestroyRenderer(renderer);
        return NULL;
    }
    pq->device=device;
    return renderer;
}

/* Match SDL_render_gpu.c ChoosePresentMode for the ordinary renderer. */
static inline int m11_pq_switch(M11_PQDisplay *pq,SDL_Window *window,int vsync,int active)
{
    if (active && !pq->active) pq->display=0;
    if (active && !m11_pq_display_range(pq,window)) return 0;
    if (active==pq->active)
        return !active || SDL_GetGPUSwapchainTextureFormat(pq->device,window)==
                          SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM;
    SDL_GPUPresentMode mode=SDL_GPU_PRESENTMODE_VSYNC;
    SDL_GPUDevice *device=pq->device;
    if (!vsync) {
        if (SDL_WindowSupportsGPUPresentMode(device,window,SDL_GPU_PRESENTMODE_MAILBOX))
            mode=SDL_GPU_PRESENTMODE_MAILBOX;
        else if (SDL_WindowSupportsGPUPresentMode(device,window,SDL_GPU_PRESENTMODE_IMMEDIATE))
            mode=SDL_GPU_PRESENTMODE_IMMEDIATE;
    }
    /* Force an SDR restore even when swapchain recreation fails midway. */
    pq->active=1;
    if (!SDL_SetGPUSwapchainParameters(device,window,
        active?SDL_GPU_SWAPCHAINCOMPOSITION_HDR10_ST2084:SDL_GPU_SWAPCHAINCOMPOSITION_SDR,
        mode)) return 0;
    pq->active=active;
    return !active || SDL_GetGPUSwapchainTextureFormat(device,window)==
                      SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM;
}

/* SDL 3.4.22 SDL_gpu_metal.m:1816 uses destination width for
 * sourceBytesPerRow even when pixels_per_row is larger. Pack Metal
 * rows tightly. Keep 256-byte alignment for D3D12 and Vulkan. */
static inline int m11_pq_upload_pitch(const char *driver,int width)
{
    return driver && !strcmp(driver,"metal") ? width : ((width+63)&~63);
}

typedef void (*M11_PQEncoder)(const M11_PQTable *,const uint16_t *,uint32_t *,int,int,int);

static inline int m11_pq_stage_encoded(M11_PQDisplay *pq,M11_PQImage *image,
                               const uint16_t *src,int w,int h,M11_PQEncoder encode)
{
    if (!src || !encode || w<=0 || h<=0 || w>7680 || h>4320 || !pq->table.white) return 0;
    SDL_GPUDevice *device=pq->device;
    if (w!=image->w || h!=image->h) {
        m11_pq_release(device,image);
        SDL_GPUTextureCreateInfo texture={0};
        texture.type=SDL_GPU_TEXTURETYPE_2D;
        texture.format=SDL_GPU_TEXTUREFORMAT_R10G10B10A2_UNORM;
        texture.usage=SDL_GPU_TEXTUREUSAGE_SAMPLER;
        texture.width=w;
        texture.height=h;
        texture.layer_count_or_depth=texture.num_levels=1;
        image->texture=SDL_CreateGPUTexture(device,&texture);
        SDL_GPUTransferBufferCreateInfo upload={0};
        upload.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        image->pitch=m11_pq_upload_pitch(SDL_GetGPUDeviceDriver(device),w);
        upload.size=image->pitch*h*4;
        image->upload=SDL_CreateGPUTransferBuffer(device,&upload);
        if (!image->texture || !image->upload) {
            m11_pq_release(device,image);
            return 0;
        }
        image->w=w;
        image->h=h;
    }
    uint32_t *dst=SDL_MapGPUTransferBuffer(device,image->upload,true);
    if (!dst) return 0;
    encode(&pq->table,src,dst,w,h,image->pitch);
    SDL_UnmapGPUTransferBuffer(device,image->upload);
    return 1;
}

static inline int m11_pq_stage(M11_PQDisplay *pq,M11_PQImage *image,
                               const uint16_t *src,int w,int h)
{
    /* DM1's staged layers retain their original bounds. CSB's wide
     * presenter uses the explicit encoder entry point above. */
    if (w>3840 || h>2400) return 0;
    return m11_pq_stage_encoded(pq,image,src,w,h,m11_pq_pack_parallel);
}

static inline void m11_pq_upload(SDL_GPUCopyPass *pass,const M11_PQImage *image)
{
    SDL_GPUTextureTransferInfo source={image->upload,0,image->pitch,image->h};
    SDL_GPUTextureRegion region={image->texture,0,0,0,0,0,image->w,image->h,1};
    SDL_UploadToGPUTexture(pass,&source,&region,true);
}

/* No encoded values enter an sRGB texture. SDL 3.4.14 VULKAN_Blit
 * uses vkCmdBlitImage. D3D12_Blit uses SDL_GPU_BlitCommon with a
 * sampling shader. Both endpoints are ordinary 10-bit UNORM. */
static inline void m11_pq_blit(SDL_GPUCommandBuffer *cmd,SDL_GPUTexture *target,
    const M11_PQDisplay *pq,SDL_Rect rect,const Dm1LateralLayout *sides)
{
    SDL_GPUBlitInfo blit={0};
    blit.source.texture=pq->center.texture;
    blit.source.w=pq->center.w;
    blit.source.h=pq->center.h;
    blit.destination=(SDL_GPUBlitRegion){target,0,0,rect.x,rect.y,rect.w,rect.h};
    blit.load_op=SDL_GPU_LOADOP_CLEAR;
    blit.clear_color.a=1;
    blit.filter=SDL_GPU_FILTER_LINEAR;
    SDL_BlitGPUTexture(cmd,&blit);
    if (!sides) return;
    blit.load_op=SDL_GPU_LOADOP_LOAD;
    blit.flip_mode=SDL_FLIP_VERTICAL;
    for (int i=0;i<2;i++) {
        Dm1LateralRect src=sides->source[i],dst=sides->destination[i];
        unsigned width=(unsigned)fmaxf(1,roundf(src.w));
        unsigned left=i?(unsigned)src.x:(unsigned)roundf(src.x+src.w)-width;
        blit.source=(SDL_GPUBlitRegion){pq->sides.texture,0,0,left,0,width,pq->sides.h};
        blit.destination=(SDL_GPUBlitRegion){target,0,0,dst.x,dst.y,dst.w,dst.h};
        SDL_BlitGPUTexture(cmd,&blit);
    }
}

static inline int m11_pq_present(M11_PQDisplay *pq,SDL_Window *window,int vsync,
                                 int dw,int dh,SDL_Rect rect,const Dm1LateralLayout *sides,
                                 int uploadSides)
{
    /* Display changes can race the upload. Send this frame to the
     * SDR presenter and let the next valid display retry. */
    if (!m11_pq_switch(pq,window,vsync,1)) return -1;
    SDL_GPUCommandBuffer *cmd=SDL_AcquireGPUCommandBuffer(pq->device);
    if (!cmd) return 0;
    SDL_GPUCopyPass *pass=SDL_BeginGPUCopyPass(cmd);
    if (!pass) {
        SDL_CancelGPUCommandBuffer(cmd);
        return 0;
    }
    m11_pq_upload(pass,&pq->center);
    if (uploadSides) m11_pq_upload(pass,&pq->sides);
    SDL_EndGPUCopyPass(pass);
    SDL_GPUTexture *target=NULL;
    Uint32 width=0,height=0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd,window,&target,&width,&height)) {
        SDL_CancelGPUCommandBuffer(cmd);
        return 0;
    }
    /* A minimized window can return a null target. After acquisition
     * submission is mandatory even if the drawable changed size. */
    int match=width==(unsigned)dw && height==(unsigned)dh;
    if (target) {
        if (match) m11_pq_blit(cmd,target,pq,rect,sides);
        else {
            SDL_GPUColorTargetInfo clear={0};
            clear.texture=target;
            clear.load_op=SDL_GPU_LOADOP_CLEAR;
            clear.store_op=SDL_GPU_STOREOP_STORE;
            clear.clear_color.a=1;
            SDL_GPURenderPass *draw=SDL_BeginGPURenderPass(cmd,&clear,1,NULL);
            if (draw) SDL_EndGPURenderPass(draw);
        }
    }
    if (!SDL_SubmitGPUCommandBuffer(cmd)) return 0;
    return target && !match ? -1 : 1;
}
#endif
#endif
