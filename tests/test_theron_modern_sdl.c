/* Render an authenticated VDC/VCE capture through the Modern SDL presenter.
 * The Python driver validates the private state before sending its device data. */
#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_viewport_native_frame.h"
#include "render_sdl_m11.h"
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int present(const Theron_V1_Viewport *vp, const uint32_t *pixels, int width, int height, int aspect)
{
    uint8_t palette[256][3]={{0}};
    for (unsigned i=0;i<vp->host_palette_source_count;i++) {
        uint32_t color=vp->palette.entries[vp->host_palette_source_indices[i]].rgba;
        palette[i][0]=(uint8_t)(color>>16);
        palette[i][1]=(uint8_t)(color>>8);
        palette[i][2]=(uint8_t)color;
    }
    if (M11_Render_Init(width,height,M11_SCALE_FIT)!=M11_RENDER_OK) return 1;
    M11_Render_SetModernPresentationActive(1);
    int linear=getenv("FIRESTAFF_THERON_TEST_LINEAR")!=NULL;
    if (linear && (M11_Render_SetScaleFilter(M11_SCALE_FILTER_LINEAR)!=M11_RENDER_OK ||
                   M11_Render_GetScaleFilter()!=M11_SCALE_FILTER_LINEAR)) {
        M11_Render_Shutdown();
        return 1;
    }
    M11_Render_SetDisplayAspectMode(aspect);
    M11_Render_SetScaleMode(M11_SCALE_2X);
    M11_Render_SetIntegerScaling(1);
    M11_Render_SetPresentationFitAspect(1);
    int ok=M11_Render_SetIndexedPaletteRgb8(palette)==M11_RENDER_OK &&
        M11_Render_PresentIndexedToResolution(vp->fb.data,vp->fb.w,vp->fb.h,width,height)==M11_RENDER_OK;
    if (ok && aspect==M11_DISPLAY_ASPECT_32_9 && width==3840 && height==2160) {
        int fx=-1,fy=-1;
        if (!M11_Render_MapWindowToFramebuffer(1920,1080,&fx,&fy) ||
            fx!=1920 || fy!=1080 ||
            M11_Render_MapWindowToFramebuffer(1920,100,&fx,&fy)) ok=0;
    }
    if (ok && aspect==M11_DISPLAY_ASPECT_32_9 && width==7680 && height==2160) {
        int fx=-1,fy=-1;
        if (!M11_Render_MapWindowToFramebuffer(3840,1080,&fx,&fy) ||
            fx!=3840 || fy!=1080 ||
            !M11_Render_MapWindowToFramebuffer(7679,2159,&fx,&fy) ||
            fx!=7679 || fy!=2159 ||
            M11_Render_MapWindowToFramebuffer(7680,2160,&fx,&fy)) ok=0;
    }
    SDL_Surface *surface=ok?SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL):NULL;
    unsigned mismatches=0;
    if (!surface || surface->w!=width || surface->h!=height) ok=0;
    if (!ok) fprintf(stderr,"Modern SDL readback failed at %dx%d, surface %dx%d, SDL %s\n",
        width,height,surface?surface->w:0,surface?surface->h:0,SDL_GetError());
    if (ok) {
        /* Sample the center of every original pixel to avoid edge rounding
         * differences between SDL render drivers. */
        int ratio=aspect==M11_DISPLAY_ASPECT_32_9 ? 32 :
                  aspect==M11_DISPLAY_ASPECT_21_9 ? 21 : 16;
        int ratioHeight=aspect==M11_DISPLAY_ASPECT_16_10 ? 10 : 9;
        int contentWidth=width, contentHeight=width*ratioHeight/ratio;
        if (contentHeight>height) {
            contentHeight=height;
            contentWidth=height*ratio/ratioHeight;
        }
        int left=(width-contentWidth)/2, top=(height-contentHeight)/2;
        for (unsigned y=0;y<(unsigned)vp->fb.h;y++) for (unsigned x=0;x<(unsigned)vp->fb.w;x++) {
            int dx=left+(int)((2u*x+1u)*(unsigned)contentWidth/(2u*(unsigned)vp->fb.w));
            int dy=top+(int)((2u*y+1u)*(unsigned)contentHeight/(2u*(unsigned)vp->fb.h));
            uint8_t r,g,b,a;
            uint32_t expected=pixels[y*(unsigned)vp->fb.w+x];
            if (!SDL_ReadSurfacePixel(surface,dx,dy,&r,&g,&b,&a) || a!=255u ||
                (!linear && (r!=(uint8_t)(expected>>16) ||
                 g!=(uint8_t)(expected>>8) || b!=(uint8_t)expected))) ++mismatches;
        }
        /* Letterbox and pillarbox regions remain black. */
        if (left>0) {
            uint8_t r,g,b,a;
            if (!SDL_ReadSurfacePixel(surface,left/2,height/2,&r,&g,&b,&a) || r || g || b)
                ++mismatches;
        }
        if (top>0) {
            for (int side=0;side<2;side++) {
                uint8_t r,g,b,a;
                int y=side ? height-top/2 : top/2;
                if (!SDL_ReadSurfacePixel(surface,width/2,y,&r,&g,&b,&a) || r || g || b)
                    ++mismatches;
            }
        }
    }
    printf("Modern SDL %dx%d %s, %u mismatches\n",width,height,aspect==M11_DISPLAY_ASPECT_32_9?"32:9":aspect==M11_DISPLAY_ASPECT_21_9?"21:9":aspect==M11_DISPLAY_ASPECT_16_10?"16:10":"16:9",mismatches);
    if (surface) SDL_DestroySurface(surface);
    /* A 32:9 canvas in a 16:9 window must keep pointer coordinates aligned
     * with the letterboxed image after a resize. Dummy video caches sizes. */
    if (ok && aspect==M11_DISPLAY_ASPECT_32_9 && width==7680 && height==2160 &&
        SDL_GetCurrentVideoDriver() && strcmp(SDL_GetCurrentVideoDriver(),"dummy")==0) {
        int fx=-1,fy=-1;
        if (M11_Render_HandleResize(1920,1080)!=M11_RENDER_OK ||
            !M11_Render_MapWindowToFramebuffer(960,540,&fx,&fy) ||
            fx!=3840 || fy!=1080 ||
            !M11_Render_MapWindowToFramebuffer(1919,809,&fx,&fy) ||
            fx!=7676 || fy!=2156 ||
            M11_Render_MapWindowToFramebuffer(960,269,&fx,&fy) ||
            M11_Render_MapWindowToFramebuffer(960,810,&fx,&fy)) ok=0;
    }
    M11_Render_Shutdown();
    return !ok || mismatches!=0;
}

/* Check linear interpolation on contrasting adjacent pixels from the
 * authenticated dungeon raster. Use rows with identical neighbours so the
 * vertical sample cannot affect the expected horizontal blend. */
static int check_linear_boundary(const Theron_V1_Viewport *vp,const uint32_t *pixels)
{
    uint8_t palette[256][3]={{0}};
    for (unsigned i=0;i<vp->host_palette_source_count;i++) {
        uint32_t color=vp->palette.entries[vp->host_palette_source_indices[i]].rgba;
        palette[i][0]=(uint8_t)(color>>16);
        palette[i][1]=(uint8_t)(color>>8);
        palette[i][2]=(uint8_t)color;
    }
    if (vp->fb.w!=320 || vp->fb.h!=200 ||
        M11_Render_Init(640,480,M11_SCALE_FIT)!=M11_RENDER_OK) return 1;
    M11_Render_SetModernPresentationActive(1);
    M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_16_10);
    M11_Render_SetPresentationFitAspect(1);
    if (M11_Render_SetScaleFilter(M11_SCALE_FILTER_LINEAR)!=M11_RENDER_OK ||
        M11_Render_SetIndexedPaletteRgb8(palette)!=M11_RENDER_OK ||
        M11_Render_PresentIndexedToResolution(vp->fb.data,320,200,320,200)!=M11_RENDER_OK) {
        M11_Render_Shutdown();
        return 1;
    }
    SDL_Surface *surface=SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL);
    int ok=surface && surface->w==640 && surface->h==480;
    unsigned checked=0;
    for (unsigned y=0;ok && y<199 && checked<64;y++)
        for (unsigned x=0;x<319 && checked<64;x++) {
            uint32_t left=pixels[y*320+x],right=pixels[y*320+x+1];
            if (left!=pixels[(y+1)*320+x] || right!=pixels[(y+1)*320+x+1]) continue;
            unsigned lr=(left>>16)&255u,lg=(left>>8)&255u,lb=left&255u;
            unsigned rr=(right>>16)&255u,rg=(right>>8)&255u,rb=right&255u;
            int contrast=abs((int)lr-(int)rr);
            if (abs((int)lg-(int)rg)>contrast) contrast=abs((int)lg-(int)rg);
            if (abs((int)lb-(int)rb)>contrast) contrast=abs((int)lb-(int)rb);
            if (contrast<128) continue;
            uint8_t r,g,b,a;
            unsigned er=(3*lr+rr)/4,eg=(3*lg+rg)/4,eb=(3*lb+rb)/4;
            if (!SDL_ReadSurfacePixel(surface,2*x+1,40+2*y+1,&r,&g,&b,&a) ||
                abs((int)r-(int)er)>32 || abs((int)g-(int)eg)>32 ||
                abs((int)b-(int)eb)>32 || a!=255) ok=0;
            checked++;
        }
    printf("Linear authentic boundary samples %u\n",checked);
    if(surface) SDL_DestroySurface(surface);
    M11_Render_Shutdown();
    return !ok || checked<10;
}

int main(int argc, char **argv)
{
    if (argc!=4) return 2;
    int width=atoi(argv[1]), height=atoi(argv[2]);
    int aspect=strcmp(argv[3],"32:9")==0 ? M11_DISPLAY_ASPECT_32_9 :
        strcmp(argv[3],"21:9")==0 ? M11_DISPLAY_ASPECT_21_9 :
        strcmp(argv[3],"16:9")==0 ? M11_DISPLAY_ASPECT_16_9 :
        strcmp(argv[3],"16:10")==0 ? M11_DISPLAY_ASPECT_16_10 : -1;
    if (aspect<0 || !((width==1920 && height==1200 && aspect==M11_DISPLAY_ASPECT_16_10) ||
        (width==2560 && height==1600 && aspect==M11_DISPLAY_ASPECT_16_10) ||
        (width==3840 && height==1600 && aspect==M11_DISPLAY_ASPECT_21_9) ||
        (width==4096 && height==2160 && aspect==M11_DISPLAY_ASPECT_16_9) ||
        (width==3840 && height==2160) ||
        (width==3840 && height==1080 && aspect==M11_DISPLAY_ASPECT_32_9) ||
        (width==5120 && height==1440 && aspect==M11_DISPLAY_ASPECT_32_9) ||
        (width==7680 && height==2160 && aspect==M11_DISPLAY_ASPECT_32_9) ||
        (width==5120 && height==2160 && aspect==M11_DISPLAY_ASPECT_21_9) ||
        (width==3440 && height==1440 && aspect==M11_DISPLAY_ASPECT_21_9))) return 2;
    static Theron_V1_VdcDevice vdc;
    static TheronV1VcePalettePorts vce;
    static uint32_t pixels[320u*200u];
    uint8_t words[1024],registers[8];
    const unsigned indices[]={5,7,8,9};
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    if (fread(vdc.vram,1,sizeof vdc.vram,stdin)!=sizeof vdc.vram ||
        fread(vdc.sat,1,sizeof vdc.sat,stdin)!=sizeof vdc.sat ||
        fread(words,1,sizeof words,stdin)!=sizeof words ||
        fread(registers,1,sizeof registers,stdin)!=sizeof registers ||
        fgetc(stdin)!=EOF || ferror(stdin)) return 1;
    for (unsigned i=0;i<512;i++)
        vce.colors[i]=(uint16_t)(words[2*i]|((unsigned)words[2*i+1]<<8));
    for (unsigned i=0;i<4;i++)
        vdc.ports.registers[indices[i]]=(uint16_t)(registers[2*i]|
            ((unsigned)registers[2*i+1]<<8));
    if (!theron_v1_vdc_vce_render_frame(&vdc,&vce,vdc.ports.registers[7],
        vdc.ports.registers[8],320,200,pixels,320,64000)) return 1;
    Theron_V1_Viewport vp={0};
    vp.initialized=1;
    vp.fb.data=malloc(1);
    if (!vp.fb.data || !theron_vp_publish_native_scanout(&vp,pixels,320,64000,320,200)) {
        free(vp.fb.data);
        return 1;
    }
    if (getenv("FIRESTAFF_THERON_TEST_LINEAR_BOUNDARY")) {
        int result=check_linear_boundary(&vp,pixels);
        free(vp.fb.data);
        return result;
    }
    int result=present(&vp,pixels,width,height,aspect);
    /* Exercise the packed native raster path as well as the legacy canvas,
     * using the same authenticated VDC/VCE input. */
    if (!result && theron_v1_vdc_vce_render_frame(&vdc,&vce,
        vdc.ports.registers[7],vdc.ports.registers[8],256,232,pixels,256,64000) &&
        theron_vp_publish_native_scanout(&vp,pixels,256,64000,256,232)) {
        result=present(&vp,pixels,width,height,aspect);
    } else result=1;
    free(vp.fb.data);
    return result;
}
