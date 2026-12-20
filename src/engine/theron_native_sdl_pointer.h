#ifndef THERON_NATIVE_SDL_POINTER_H
#define THERON_NATIVE_SDL_POINTER_H

#include "render_sdl_m11.h"
#include "theron_v1_native_frontend.h"

/* Keep the renderer's content pixels until the native frontend has resolved
 * inventory targets. World steering still uses the frontend's normalized
 * coordinate path. A point outside the presented image represents a leave.
 */
typedef struct {
    int x,y,width,height;
} TheronNativeSdlPoint;

static inline TheronNativeSdlPoint theron_native_sdl_point(int window_x,int window_y)
{
    TheronNativeSdlPoint p={-1,-1,0,0};
    if (!M11_Render_MapWindowToFramebuffer(window_x,window_y,&p.x,&p.y) ||
        !M11_Render_GetContentSize(&p.width,&p.height))
        p.x=p.y=-1;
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
