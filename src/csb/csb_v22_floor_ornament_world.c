#include "csb_v22_floor_ornament_world.h"
#include "csb_v22_source_projection.h"

#include <math.h>
#include <stdint.h>

static unsigned word(const uint8_t *p)
{
    return (unsigned)p[0] | (unsigned)p[1] << 8;
}

static int signed_word(const uint8_t *p)
{
    unsigned v = word(p);
    return v >= 32768u ? (int)v - 65536 : (int)v;
}

/* The F31 floor zones C1500..1510 are children of C4. F0635
 * aligns the bitmap against their anchor. The general native helper
 * clips to C004; retain offscreen anchors for the wider world. */
static int floor_anchor(const uint8_t *layout, size_t size, int zone,
                        int width, int height, int *out_x, int *out_y)
{
    size_t cursor;
    unsigned ranges;
    int found = 0, x = 0, y = 0;
    if (!layout || size < 4 || word(layout) != 0xfc0d || zone < 1500 ||
        zone > 1510 || width < 1 || width > 512 || height < 1 || height > 512)
        return 0;
    ranges = word(layout + 2);
    if (!ranges || ranges > (size-4)/4) return 0;
    cursor = 4u + (size_t)ranges*4u;
    for (unsigned r=0; r<ranges; ++r) {
        unsigned first=word(layout+4+4*r), last=word(layout+6+4*r);
        size_t count;
        if (last < first || last > 32767u) return 0;
        count=(size_t)last-first+1u;
        if (count > (size-cursor)/8u) return 0;
        for (size_t i=0; i<count; ++i, cursor+=8) {
            if (first+i != (unsigned)zone) continue;
            unsigned type=word(layout+cursor), parent=word(layout+cursor+2);
            if (found || parent != 4 || type > 8) return 0;
            found=1;
            x=signed_word(layout+cursor+4);
            y=signed_word(layout+cursor+6);
            switch (type) {
            case 0: x-=(width+1)/2; y-=(height+1)/2; break;
            case 1: break;
            case 2: x-=width-1; break;
            case 3: x-=width-1; y-=height-1; break;
            case 4: y-=height-1; break;
            case 5: x-=(width+1)/2; break;
            case 6: x-=width-1; y-=(height+1)/2; break;
            case 7: x-=(width+1)/2; y-=height-1; break;
            case 8: y-=(height+1)/2; break;
            }
        }
    }
    if (!found) return 0;
    *out_x=x; *out_y=y;
    return 1;
}

int csb_v22_floor_ornament_world_build(
    const uint8_t *layout, size_t layout_size,
    const CSB_V22_WideFloorOrnament *ornament,
    const CSB_V22_WideCell *cell, int width, int height,
    CSB_V22_FloorOrnamentWorld *output)
{
    static const int depth_by_slot[11]={3,3,3,3,3,2,2,2,1,1,1};
    static const int side_by_slot[11]={-2,2,-1,0,1,-1,0,1,-1,0,1};
    CSB_V22_FloorOrnamentWorld next;
    int x,y,slot;
    if (!ornament || !cell || !output || !ornament->present ||
        ornament->source_slot < 0 || ornament->source_slot > 10 ||
        ornament->zone_index != 1500+ornament->source_slot ||
        ornament->mirror != (ornament->source_slot == 1) ||
        cell->lateral < -16 || cell->lateral > 16) return 0;
    slot=ornament->source_slot;
    if (cell->depth != depth_by_slot[slot] ||
        !floor_anchor(layout,layout_size,ornament->zone_index,width,height,&x,&y))
        return 0;
    /* Check the same nearest-lane policy as the source adapter. */
    int expected;
    if (cell->depth == 3)
        expected=cell->lateral <= -2 ? 0 : cell->lateral >= 2 ? 1 : cell->lateral+3;
    else if (cell->depth == 2)
        expected=cell->lateral < 0 ? 5 : cell->lateral > 0 ? 7 : 6;
    else
        expected=cell->lateral < 0 ? 8 : cell->lateral > 0 ? 10 : 9;
    if (slot != expected) return 0;
    for (int i=0; i<4; ++i) {
        /* Bitmap edges use the native 224x136 viewport's pixel-edge space.
         * Invert the calibrated projection at Y=0. */
        int right=(i==1 || i==2), bottom=(i>=2);
        double px=x+(right ? width : 0), py=y+(bottom ? height : 0);
        double ndcx=2.0*px/224.0-1.0, ndcy=1.0-2.0*py/136.0;
        double denominator=CSB_V22_PROJECTION_HORIZON-ndcy;
        if (denominator <= 1e-6) return 0;
        double w=(111.0/136.0)*CSB_V22_PROJECTION_EYE_Y/denominator;
        double wx=ndcx*w/(160.0/224.0) + cell->lateral-side_by_slot[slot];
        double wz=(CSB_V22_PROJECTION_A-w)/CSB_V22_PROJECTION_B;
        if (!isfinite(wx) || !isfinite(wz) || fabs(wx)>1e6 || fabs(wz)>1e6)
            return 0;
        next.position[i][0]=(float)wx;
        next.position[i][1]=0;
        next.position[i][2]=(float)wz;
        next.uv[i][0]=(float)(ornament->mirror ? !right : right);
        next.uv[i][1]=(float)bottom;
        /* Projection W cancels the rasterizer's perspective weighting
         * when the caller uses homogeneous texture coordinates. */
        next.q[i]=(float)w;
    }
    *output=next;
    return 1;
}
