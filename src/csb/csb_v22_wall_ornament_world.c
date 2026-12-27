#include "csb_v22_wall_ornament_world.h"
#include "csb_v22_source_projection.h"

#include <math.h>

static unsigned word(const uint8_t *p)
{
    return (unsigned)p[0] | (unsigned)p[1] << 8;
}

static int signed_word(const uint8_t *p)
{
    unsigned v=word(p);
    return v>=32768u ? (int)v-65536 : (int)v;
}

/* F0635 C696 wall zones are viewport children. Retain the origin even
 * when the native C004 clip would discard it. F31 uses anchor types 0..8
 * for these zones. */
static int anchor(const uint8_t *layout, size_t size, int zone,
                  int width, int height, int *out_x, int *out_y)
{
    size_t cursor;
    unsigned ranges;
    int found=0,x=0,y=0;
    if (!layout || size<4 || word(layout)!=0xfc0d) return 0;
    ranges=word(layout+2);
    if (!ranges || ranges>(size-4)/4) return 0;
    cursor=4u+(size_t)ranges*4u;
    for (unsigned r=0; r<ranges; ++r) {
        unsigned first=word(layout+4+4*r), last=word(layout+6+4*r);
        size_t count;
        if (last<first || last>32767u) return 0;
        count=(size_t)last-first+1u;
        if (count>(size-cursor)/8u) return 0;
        for (size_t i=0; i<count; ++i, cursor+=8) {
            if (first+i!=(unsigned)zone) continue;
            unsigned type=word(layout+cursor), parent=word(layout+cursor+2);
            if (found || parent!=4 || type>8) return 0;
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

int csb_v22_wall_ornament_world_build(
    const uint8_t *layout, size_t layout_size, int coordinate_set,
    const CSB_V22_WideCell *cell, CSB_V22_WallOrnamentFace face,
    int source_width, int source_height, int max_height,
    CSB_V22_WallOrnamentWorld *output)
{
    static const int lane[15]={-2,2,-1,1,-1,0,1,-1,1,-1,0,1,-1,1,0};
    CSB_V22_WallOrnamentWorld next={0};
    int slot, sx,sy,full_height,shift;
    float plane_x, plane_z;
    if (!cell || !output || coordinate_set<0 || coordinate_set>8 ||
        cell->depth<1 || cell->depth>3 || cell->lateral< -16 ||
        cell->lateral>16 || source_width<1 || source_width>512 ||
        source_height<1 || source_height>512 || max_height<0) return 0;
    if (face==CSB_V22_WALL_ORNAMENT_FRONT) {
        if (cell->depth==3) slot=cell->lateral<0 ? 4 : cell->lateral>0 ? 6 : 5;
        else if (cell->depth==2) slot=cell->lateral<0 ? 9 : cell->lateral>0 ? 11 : 10;
        else slot=14;
    } else if (face==CSB_V22_WALL_ORNAMENT_RIGHT && cell->lateral<0) {
        slot=cell->depth==3 ? (cell->lateral<=-2 ? 0 : 2) :
             cell->depth==2 ? 7 : 12;
    } else if (face==CSB_V22_WALL_ORNAMENT_LEFT && cell->lateral>0) {
        slot=cell->depth==3 ? (cell->lateral>=2 ? 1 : 3) :
             cell->depth==2 ? 8 : 13;
    } else return 0;
    /* MEDIA720 F0107/F0675 uses C30/C14 for D3, C21 for D2,
     * native D1. F0635 anchors the resulting bitmap. */
    int scale_x=slot<=1 ? 30 : slot<=6 ? 14 : slot<=11 ? 21 : 32;
    int scale_y=slot<=6 ? 14 : slot<=11 ? 21 : 32;
    next.width=(source_width*scale_x+(scale_x>>1))>>5;
    full_height=(source_height*scale_y+(scale_y>>1))>>5;
    if (next.width<1 || full_height<1) return 0;
    next.height=max_height && max_height<full_height ? max_height : full_height;
    next.source_slot=slot;
    next.zone_index=1004+coordinate_set*15+slot;
    next.mirror=slot==1 || slot==3 || slot==8 || slot==13;
    if (!anchor(layout,layout_size,next.zone_index,next.width,next.height,&sx,&sy))
        return 0;
    shift=cell->lateral-lane[slot];
    plane_x=(float)lane[slot]+(face==CSB_V22_WALL_ORNAMENT_RIGHT ? 0.5f : -0.5f);
    plane_z=-(float)cell->depth+0.5f;
    if (face==CSB_V22_WALL_ORNAMENT_FRONT) next.normal[2]=1;
    else next.normal[0]=face==CSB_V22_WALL_ORNAMENT_RIGHT ? 1 : -1;
    for (int i=0; i<4; ++i) {
        int right=i==1 || i==2, bottom=i>=2;
        double nx=2.0*(sx+(right ? next.width : 0))/224.0-1.0;
        double ny=1.0-2.0*(sy+(bottom ? next.height : 0))/136.0;
        double w;
        if (face==CSB_V22_WALL_ORNAMENT_FRONT)
            w=CSB_V22_PROJECTION_A-CSB_V22_PROJECTION_B*plane_z;
        else {
            if (fabs(nx)<1e-6) return 0;
            w=plane_x*(160.0/224.0)/nx;
        }
        if (w<=0.05 || !isfinite(w) || w>1e5) return 0;
        double x=nx*w/(160.0/224.0)+shift;
        double y=CSB_V22_PROJECTION_EYE_Y+
            (ny-CSB_V22_PROJECTION_HORIZON)*w/(111.0/136.0);
        double z=(CSB_V22_PROJECTION_A-w)/CSB_V22_PROJECTION_B;
        if (!isfinite(x) || !isfinite(y) || !isfinite(z)) return 0;
        next.position[i][0]=(float)x;
        next.position[i][1]=(float)y;
        next.position[i][2]=(float)z;
        next.uv[i][0]=(float)(next.mirror ? !right : right);
        next.uv[i][1]=bottom ? (float)next.height/full_height : 0;
        next.q[i]=(float)w;
    }
    *output=next;
    return 1;
}
