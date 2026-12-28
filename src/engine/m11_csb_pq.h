#ifndef FIRESTAFF_M11_CSB_PQ_H
#define FIRESTAFF_M11_CSB_PQ_H

#include "csb_v22_half.h"
#include "dm1_modern_hdr10.h"
#include <stddef.h>

/* Stage linear Rec.709 as binary16 for the native PQ transport. */
static inline void m11_csb_pq_float_to_half(const float *src, uint16_t *dst, size_t count)
{
    for (size_t i=0;i<count*4u;++i) dst[i]=csb_v22_float_to_half(src[i]);
}

/* The source-framed presenter owns a full SDR page and a linear viewport.
 * Convert the page to linear white-relative values before replacing the
 * viewport. The native presenter encodes the resulting image to PQ. */
static inline int m11_csb_pq_page(const uint8_t *page,int w,int h,
    const float *view,int vw,int vh,int ox,int oy,uint16_t *dst,size_t capacity)
{
    if (!page || !view || !dst || w<=0 || h<=0 || vw<=0 || vh<=0 ||
        vw>w || vh>h || ox<0 || oy<0 || ox>w-vw || oy>h-vh ||
        (size_t)w>SIZE_MAX/(size_t)h/8u || (size_t)w*h>capacity) return 0;
    uint16_t linear[256];
    for (int c=0;c<256;++c)
        linear[c]=csb_v22_float_to_half(dm1_modern_srgb8_linear((uint8_t)c));
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        size_t i=((size_t)y*w+x)*4u;
        if (x>=ox && x<ox+vw && y>=oy && y<oy+vh) {
            size_t j=((size_t)(y-oy)*vw+x-ox)*4u;
            for (int c=0;c<3;++c) dst[i+c]=csb_v22_float_to_half(view[j+c]);
        } else {
            for (int c=0;c<3;++c) dst[i+c]=linear[page[i+c]];
        }
        dst[i+3]=0x3c00;
    }
    return 1;
}

#endif
