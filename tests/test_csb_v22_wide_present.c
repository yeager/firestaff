#include "csb_v22_wide_present.h"
#include "csb_v22_world_pick.h"
#include "csb_v22_render_extent.h"
#include <assert.h>
#include <limits.h>
#include <string.h>

int main(void)
{
    CSB_V22_WideFrame f, saved;
    CSB_V22_WidePresenter presenter = {0};
    CSB_V22_PointerHit hit;
    static const int sizes[][2] = {{1600,1000},{1920,1080},{3840,2160},
        {5120,1440},{7680,2160},{768,216},{1602,1001},{3201,1801},{7679,2160}};
    for (unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i)
        for (int percent=50;percent<=100;++percent)
            for (int y=31;y<=33;y+=2) {
                int w=sizes[i][0], h=sizes[i][1];
                assert(csb_v22_wide_frame_build(w,h,0,y,percent,&f));
                assert(f.world.x==0 && f.world.y==0 &&
                       f.world.width==w && f.world.height==h);
                assert(f.render_width == csb_v22_scaled_dimension(w, percent/100.0f));
                assert(f.render_height == csb_v22_scaled_dimension(h, percent/100.0f));
                assert(csb_v22_wide_pointer_route_window(&f.hud,&f.world,
                    w/2,h/2,w/4,h/4,f.projection,&hit)==CSB_V22_POINTER_WORLD);
                assert(csb_v22_wide_pointer_route_window(&f.hud,&f.world,
                    w/2,h/2,w/4+h/4,0,f.projection,&hit)==CSB_V22_POINTER_HUD);
                /* The HUD never spreads out to the edges of a wide output. */
                assert(f.hud.destination[0].x==(w-f.hud.destination[0].width-
                                                f.hud.destination[2].width)/2);
                assert(f.hud.destination[2].x==f.hud.destination[0].x+
                                               f.hud.destination[0].width);
            }
    saved=f;
    assert(!csb_v22_wide_frame_build(8193,3000,0,31,100,&f));
    assert(!csb_v22_wide_frame_build(8192,3000,0,31,100,&f));
    assert(!csb_v22_wide_frame_build(INT_MAX,1,0,31,100,&f));
    assert(!csb_v22_wide_frame_build(1920,1080,1,31,100,&f));
    assert(!csb_v22_wide_frame_build(1920,1080,0,32,100,&f));
    assert(!csb_v22_wide_frame_build(1920,1080,0,31,49,&f));
    assert(!memcmp(&saved,&f,sizeof(f)));
    assert(csb_v22_wide_present_route_window(&presenter,1,1,0,0,&hit)==
           CSB_V22_POINTER_INVALID);
    assert(!csb_v22_wide_present_capture(&presenter,NULL,0,0));
    csb_v22_wide_present_reset(&presenter);
    return 0;
}
