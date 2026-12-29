/* Geometry-only fixture. The pixel pattern is a test oracle for presentation
 * and is never used as game data. Functions under test are extracted from
 * production sources by test_theron_native_presentation_geometry.sh. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
    struct { uint8_t *data; int w,h,stride; } fb;
    int native_vdc_frame_ready;
} Theron_V1_Viewport;
#include "theron_presentation_functions.inc"

static void check_sdl_pointer_axis(int target,int upload,int source)
{
    assert(theron_native_sdl_source_axis(-1,target,upload,source)==-1);
    assert(theron_native_sdl_source_axis(target,target,upload,source)==-1);
    for (int position=0;position<target;position++) {
        /* The SDL adapter and the legacy control mapper must select the
         * same uploaded pixel before undoing the renderer's sampling. */
        assert(theron_native_sdl_source_axis(position,target,upload,source)==
            m11_theron_target_axis_to_source(position,target,upload,source));
    }
}

int main(void)
{
    enum { SW=256, SH=224, STRIDE=263 };
    uint8_t *source=calloc(STRIDE,SH);
    assert(source);
    for (int y=0;y<SH;y++)
        for (int x=0;x<SW;x++)
            source[y*STRIDE+x]=(uint8_t)(x*17+y*29);
    Theron_V1_Viewport vp={{source,SW,SH,STRIDE},1};
    unsigned char canvas[320*200];
    /* Direct presentation requires a packed raster and an unchanged canvas. */
    m11_theron_native_present(&vp,canvas,320,200);
    assert(!m11_theron_native_raster_matches(&vp,canvas));
    vp.fb.stride=SW;
    m11_theron_native_present(&vp,canvas,320,200);
    assert(m11_theron_native_raster_matches(&vp,canvas));
    canvas[123]^=1;
    assert(!m11_theron_native_raster_matches(&vp,canvas));
    canvas[123]^=1;
    vp.fb.stride=STRIDE;
    const int sizes[][2]={{3840,2160},{3840,1080},{5120,1440},{7680,2160},
                          {256,224},{127,113},{1,1},{319,200}};
    for (unsigned i=0;i<sizeof sizes/sizeof sizes[0];i++) {
        int w=sizes[i][0],h=sizes[i][1];
        size_t count=(size_t)w*h;
        uint8_t *out=malloc(count+2);
        assert(out);
        out[0]=0x71; out[count+1]=0x72;
        m11_theron_native_present(&vp,out+1,w,h);
        assert(out[0]==0x71 && out[count+1]==0x72);
        for (int y=0;y<h;y++) for (int x=0;x<w;x++) {
            int sx=(int)((uint64_t)x*SW/w);
            int sy=(int)((uint64_t)y*SH/h);
            assert(out[1+(size_t)y*w+x]==source[sy*STRIDE+sx]);
            assert(m11_theron_target_axis_to_source(x,w,w,SW)==sx);
            assert(m11_theron_target_axis_to_source(y,h,h,SH)==sy);
        }
        /* The renderer can upload a smaller nearest-resampled image. Check
         * inverse mapping against its last covering pixel. */
        const int upload_w=w/2+1,upload_h=h/2+1;
        check_sdl_pointer_axis(w,w,320);
        check_sdl_pointer_axis(h,h,200);
        check_sdl_pointer_axis(w,upload_w,320);
        check_sdl_pointer_axis(h,upload_h,200);
        check_sdl_pointer_axis(w,w+1,320);
        for (int x=0;x<w;x++) {
            int pixel=(int)((((int64_t)x+1)*upload_w+w-1)/w-1);
            assert(m11_theron_target_axis_to_source(x,w,upload_w,SW)==
                pixel*SW/upload_w);
        }
        for (int y=0;y<h;y++) {
            int pixel=(int)((((int64_t)y+1)*upload_h+h-1)/h-1);
            assert(m11_theron_target_axis_to_source(y,h,upload_h,SH)==
                pixel*SH/upload_h);
        }
        vp.native_vdc_frame_ready=0;
        m11_theron_native_present(&vp,out+1,w,h);
        for (size_t j=0;j<count;j++) assert(out[j+1]==0);
        vp.native_vdc_frame_ready=1;
        free(out);
    }
    assert(m11_theron_target_axis_to_source(-1,3840,3840,SW)==-1);
    assert(m11_theron_target_axis_to_source(3840,3840,3840,SW)==-1);
    free(source);
    puts("Theron native presentation geometry passed");
    return 0;
}
