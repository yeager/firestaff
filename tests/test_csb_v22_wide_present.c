#include "csb_v22_wide_present.h"
#include "csb_v22_world_pick.h"
#include "csb_v22_render_extent.h"
#include "csb_v22_source_projection.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <string.h>

/* The HUD's opening holds exactly the original view: a world point lands on
 * its source pixel there, and a click on that place finds the same pixel. */
static void check_opening(const CSB_V22_WideFrame *f, int oy)
{
    static const float points[][3] = {{0,0,-1.5f},{-0.4f,1,-2},{0.5f,0.3f,-0.5f},{1,0.9f,-4}};
    CSB_V22_WidePresenter shown = {0};
    const double scale = f->hud.height / 200.0;
    const double left = (f->hud.width - 320 * scale) / 2;
    float source[16];
    shown.active = 1;
    shown.frame = *f;
    assert(csb_v22_source_projection(224, 136, source));
    for (unsigned i = 0; i < sizeof(points) / sizeof(points[0]); ++i) {
        double a[4], b[4];
        for (int r = 0; r < 4; ++r) {
            a[r] = source[12 + r]; b[r] = f->projection[12 + r];
            for (int c = 0; c < 3; ++c) {
                a[r] += source[4 * c + r] * points[i][c];
                b[r] += f->projection[4 * c + r] * points[i][c];
            }
        }
        const double x = (a[0] / a[3] + 1) * 112, y = (1 - a[1] / a[3]) * 68 + oy;
        assert(fabs((b[0] / b[3] + 1) * f->hud.width / 2 - left - x * scale) < 0.02 * scale);
        assert(fabs((1 - b[1] / b[3]) * f->hud.height / 2 - y * scale) < 0.02 * scale);
        assert(fabs(a[2] / a[3] - b[2] / b[3]) < 1e-5);
    }
    for (int y = oy + 1; y < oy + 135; y += 7) for (int x = 1; x < 223; x += 9) {
        int sx = -1, sy = -1;
        assert(csb_v22_wide_present_map_source(&shown, f->hud.width, f->hud.height,
            (int)(left + (x + 0.5) * scale), (int)((y + 0.5) * scale), &sx, &sy));
        assert(sx == x && sy == y);
    }
}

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
                check_opening(&f, y);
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
