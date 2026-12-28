/* Fit checks against the actual F31 C696 wall placement and GRAPHICS.DAT
 * raster dimensions. Original wall bitmaps have independently painted
 * perspective, so the single Modern projection has a bounded fit error. */
#include "csb_v22_source_projection.h"
#include "csb_v22_scene_cell.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    static const int items[3]={97,102,107}, zones[3]={712,709,704};
    static const int sizes[3][2]={{160,111},{106,74},{70,49}};
    static const int origins[3][2]={{32,9},{59,19},{77,25}};
    static const int viewports[3][2]={{224,136},{448,272},{768,216}};
    static uint8_t layout[131072],pixels[65536];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL;
    size_t size=0;
    int result=1;
    FILE *f;
    if (argc!=2 || !(f=fopen(argv[1],"rb"))) return 77;
    if (fseek(f,0,SEEK_END)) { fclose(f);return 1; }
    long length=ftell(f);
    if (length<=0||length>32*1024*1024||fseek(f,0,SEEK_SET)||
        !(graphics=malloc((size_t)length))) {fclose(f);return 1;}
    size=(size_t)length;
    if (fread(graphics,1,size,f)!=size) {fclose(f);goto done;}
    fclose(f);
    if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics,size,696,layout,
            sizeof(layout),&receipt)) goto done;
    size_t layout_size=receipt.stream_byte_count;
    for (int d=0;d<3;d++) {
        int x,y;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,size,items[d],pixels,
                sizeof(pixels),&receipt) ||
            receipt.width!=sizes[d][0] || receipt.height!=sizes[d][1] ||
            !csb_v1_media720_f0635_object_origin(layout,layout_size,zones[d],
                receipt.width,receipt.height,0,0,&x,&y) ||
            x!=origins[d][0]||y!=origins[d][1]) goto done;
        for (int v=0;v<3;v++) {
            int w=viewports[v][0],h=viewports[v][1];
            float p[16],z=-(float)(d+1)+0.5f;
            if (!csb_v22_source_projection(w,h,p)) goto done;
            for (int direction=0;direction<4;direction++) {
                int mx,my;
                /* D1C..D3C rotate through the four source map headings.
                 * The party-relative front plane is the same at each. */
                if (!csb_v22_scene_cell_map_position(
                        (int[]){3,6,11}[d],12,12,direction,&mx,&my)) goto done;
                (void)mx;(void)my;
                float cw=p[11]*z+p[15];
                float left=(p[0]*-.5f/cw+1)*w*.5f;
                float right=(p[0]*.5f/cw+1)*w*.5f;
                float top=(1-(p[5]+p[9]*z+p[13])/cw)*h*.5f;
                float bottom=(1-(p[9]*z+p[13])/cw)*h*.5f;
                float scale=(float)h/136.0f;
                float expected_left=w*.5f+(x-112)*scale;
                float expected_right=w*.5f+(x+sizes[d][0]-112)*scale;
                if (fabsf(left-expected_left)>3.0f*scale ||
                    fabsf(right-expected_right)>3.0f*scale ||
                    fabsf(top-y*scale)>3.5f*scale ||
                    fabsf(bottom-(y+sizes[d][1])*scale)>3.5f*scale) {
                    fprintf(stderr,"D%dC projection %.2f %.2f %.2f %.2f\n",
                        d+1,left,right,top,bottom);goto done;
                }
            }
        }
    }
    puts("F31 C696 D1C/D2C/D3C projection fits at 3 extents and 4 headings");
    result=0;
done:
    free(graphics);return result;
}
