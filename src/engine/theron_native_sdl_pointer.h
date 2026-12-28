#ifndef THERON_NATIVE_SDL_POINTER_H
#define THERON_NATIVE_SDL_POINTER_H

#include <stdint.h>
#include "render_sdl_m11.h"
#include "theron_v1_native_frontend.h"

/* Map SDL content coordinates to the presented 320x200 page. A point
 * outside the presented image represents a leave. */
typedef struct {
    int x,y,width,height;
} TheronNativeSdlPoint;

/* SDL mapping returns a position in the configured target. The nearest
 * presenter may upload a different size before drawing that texture. Undo
 * the upload's floor sampling before the native raster is hit-tested. */
static inline int theron_native_sdl_source_axis(int position,int target,int upload,
                                               int source)
{
    if (position<0 || position>=target || target<=0 || upload<=0 || source<=0)
        return -1;
    int64_t pixel=(((int64_t)position+1)*upload+target-1)/target-1;
    if (pixel<0 || pixel>=upload) return -1;
    return (int)(pixel*source/upload);
}

static inline TheronNativeSdlPoint theron_native_sdl_point(int window_x,int window_y)
{
    TheronNativeSdlPoint p={-1,-1,0,0};
    int upload_w=0,upload_h=0;
    if (!M11_Render_MapWindowToFramebuffer(window_x,window_y,&p.x,&p.y) ||
        !M11_Render_GetContentSize(&p.width,&p.height)) {
        p.x=p.y=-1;
        return p;
    }
    if (!M11_Render_GetPresentedSize(&upload_w,&upload_h)) {
        upload_w=p.width;
        upload_h=p.height;
    }
    /* m11_theron_native_present writes the 320x200 source page before
     * the renderer resamples it into the upload texture. */
    p.x=theron_native_sdl_source_axis(p.x,p.width,upload_w,320);
    p.y=theron_native_sdl_source_axis(p.y,p.height,upload_h,200);
    p.width=320;
    p.height=200;
    return p;
}

static inline bool theron_native_sdl_button(TheronV1NativeFrontend *native,
    TheronNativeSdlPoint p,bool right,bool down,bool focused)
{
    return theron_v1_native_frontend_pointer_button_framebuffer(native,p.x,p.y,
        p.width,p.height,right,down,focused);
}

static inline bool theron_native_sdl_motion(TheronV1NativeFrontend *native,
    TheronNativeSdlPoint p,bool focused)
{
    return theron_v1_native_frontend_pointer_motion_framebuffer(native,p.x,p.y,
        p.width,p.height,focused);
}

#endif
