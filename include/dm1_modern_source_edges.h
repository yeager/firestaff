#ifndef DM1_MODERN_SOURCE_EDGES_H
#define DM1_MODERN_SOURCE_EDGES_H

#include "dm1_modern_scene.h"

/* PC34 F0104 side walls meet the F0098 floor or ceiling in integer
 * steps. Only follow the same pair of source writers, moving at most
 * one row per column in the direction of perspective. */
static inline int dm1_edge_continues(const uint8_t *page,int step,int x,int y,
                                    unsigned above,unsigned below)
{
    return x>=0 && x<224 && y>0 && y<136 &&
        (page[((y-1)*224+x)*step]&3u)==above &&
        (page[(y*224+x)*step]&3u)==below;
}

/* Return the signed sum of the next two heights relative to this row.
 * Stop at a missing writer or an abrupt change of depth. */
static inline int dm1_edge_heights(const uint8_t *page,int step,int x,int y,
    unsigned above,unsigned below,int dx,int dy,int *first)
{
    int rise=0;
    *first=0;
    for(int n=1;n<=2;n++){
        x+=dx;
        if(!dm1_edge_continues(page,step,x,y+rise,above,below)){
            if(!dm1_edge_continues(page,step,x,y+rise+dy,above,below))break;
            rise+=dy;
        }
        if(n==1)*first=rise;
    }
    return *first+rise;
}

/* CPU input is a top-down owner page and material buffer. The GL
 * readback is bottom-up with the material in its private alpha byte,
 * and owner in the low bits of the packed source surface texture.
 * No mask, ID, depth, alpha or indexed sample is modified here. */
static inline void dm1_modern_resolve_source_edges_hdr(const uint8_t *owner,
    const uint16_t *material,uint8_t *rgba,int width,int height,uint16_t *hdr)
{
    int scale=dm1_modern_source_pixel_scale(width,height);
    if(!owner||!rgba||scale<4)return;
    const int step=material?1:4;
    for(int y=1;y<136;y++)for(int x=0;x<224;x++){
        int at=y*224+x;
        unsigned top=owner[(at-224)*step]&3u,bottom=owner[at*step]&3u;
        if(!((top==3u&&bottom==1u)||(top==1u&&bottom==2u)))continue;
        int dir=(x<112?1:-1)*(top==3u?1:-1);
        int l,r;
        int left=dm1_edge_heights(owner,step,x,y,top,bottom,-1,-dir,&l);
        int right=dm1_edge_heights(owner,step,x,y,top,bottom,1,dir,&r);
        /* Four-column means at the two ends of the pixel. Clamp
         * coverage to the bordering half of each source cell. */
        int a=left+r,b=right+l;
        if(!a&&!b)continue;
        if(a>2)a=2;
        if(a< -2)a=-2;
        if(b>2)b=2;
        if(b< -2)b=-2;
        unsigned aboveId=top==3u?7u:0u,belowId=bottom==2u?1u:0u;
        /* Interpolate at subpixel centers in eighths of an output row.
         * Retain at least one eighth of each original writer's color. */
        for(int k=0;k<scale;k++){
            int d=(2*scale-2*k-1)*a+(2*k+1)*b;
            if(!d)continue;
            int side=d>0?1:-1;
            int row=y*scale-(d>0);
            int src=(material?row:height-1-row)*width+x*scale+k;
            unsigned srcId=d>0?aboveId:belowId;
            unsigned dstId=d>0?belowId:aboveId;
            if((material?material[src]:rgba[4*src+3])!=srcId)continue;
            for(int j=1,weight=side*d;weight>0;j++,weight-=8){
                int dst=src+(material?side:-side)*j*width;
                if((material?material[dst]:rgba[4*dst+3])!=dstId)break;
                if(hdr)hdr[4*dst+3]=0;
                int w=weight>7?7:weight;
                for(int c=0;c<3;c++)
                    rgba[4*dst+c]=(uint8_t)((rgba[4*src+c]*w+rgba[4*dst+c]*(8-w)+4)/8);
            }
        }
    }
}

static inline void dm1_modern_resolve_source_edges(const uint8_t *owner,
    const uint16_t *material,uint8_t *rgba,int width,int height)
{
    dm1_modern_resolve_source_edges_hdr(owner,material,rgba,width,height,NULL);
}

#endif
