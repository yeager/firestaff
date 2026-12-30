#ifndef DM1_MODERN_LATERAL_LAYOUT_H
#define DM1_MODERN_LATERAL_LAYOUT_H

#include <stdint.h>

typedef struct Dm1LateralRect {
    float x,y,w,h;
} Dm1LateralRect;

typedef struct Dm1LateralLayout {
    Dm1LateralRect source[2],destination[2];
} Dm1LateralLayout;

/* The side texture covers a 32:9 view. Crop its outer edges for narrower
 * ultrawide displays, preserving the projection at the central seam. */
static inline int dm1_modern_lateral_drawable(int width,int height)
{
    return width>0 && height>0 && (int64_t)width*5>(int64_t)height*8;
}

static inline int dm1_modern_lateral_layout_ratio(int dw,int dh,int cx,int cy,int cw,int ch,
    int textureW,int textureH,int left,int right,int ratioW,int ratioH,Dm1LateralLayout *out)
{
    if(!out || !dm1_modern_lateral_drawable(dw,dh) || cy!=0 || ch!=dh ||
       cw<=0 || cx<0 || cw>dw-cx || textureH<=0 || left<=0 ||
       right<=left || right>=textureW || ratioH<=0 ||
       (int64_t)ratioW*9>(int64_t)ratioH*32)return 0;
    int fullW=(int)(((int64_t)dh*32)/9);
    int fullX=(dw-fullW)/2;
    int maxW=(int)(((int64_t)dh*ratioW)/ratioH);
    int outerW=maxW<dw?maxW:dw;
    int outerX=(dw-outerW)/2;
    int leftFull=cx-fullX,rightFull=fullX+fullW-cx-cw;
    int leftVisible=cx-outerX,rightVisible=outerX+outerW-cx-cw;
    if(leftFull<=0 || rightFull<=0 || leftVisible<=0 || rightVisible<=0 ||
       leftVisible>leftFull || rightVisible>rightFull)return 0;
    float lw=(float)left*(float)leftVisible/(float)leftFull;
    float rw=(float)(textureW-right)*(float)rightVisible/(float)rightFull;
    out->source[0]=(Dm1LateralRect){(float)left-lw,0,lw,(float)textureH};
    out->source[1]=(Dm1LateralRect){(float)right,0,rw,(float)textureH};
    out->destination[0]=(Dm1LateralRect){(float)outerX,0,(float)leftVisible,(float)dh};
    out->destination[1]=(Dm1LateralRect){(float)(cx+cw),0,(float)rightVisible,(float)dh};
    return 1;
}

static inline int dm1_modern_lateral_layout(int dw,int dh,int cx,int cy,int cw,int ch,
    int textureW,int textureH,int left,int right,Dm1LateralLayout *out)
{
    return dm1_modern_lateral_layout_ratio(dw,dh,cx,cy,cw,ch,textureW,textureH,
                                           left,right,32,9,out);
}

#endif
