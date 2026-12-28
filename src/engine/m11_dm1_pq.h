#ifndef FIRESTAFF_M11_DM1_PQ_H
#define FIRESTAFF_M11_DM1_PQ_H

#include <math.h>
#include <stdint.h>
#include <string.h>

/* SMPTE ST 2084, ITU-R BT.2100 Table 4. Thresholds at half codes
 * implement round-to-nearest in PQ without six powers per pixel. */
typedef struct M11_PQTable {
    float threshold[1024];
    uint16_t first[32768];
    float nits[65536];
    float white;
} M11_PQTable;

static inline void m11_pq_prepare(M11_PQTable *table,float white)
{
    if (!table->white) {
        for (int i=0;i<1023;i++) {
            double q=pow((i+0.5)/1023.0,32.0/2523.0);
            table->threshold[i]=(float)(10000.0*pow((q-3424.0/4096.0)/
                (2413.0/128.0-q*2392.0/128.0),16384.0/2610.0));
        }
        table->threshold[1023]=INFINITY;
        /* The high half of a positive IEEE binary32 value indexes
         * a monotonically increasing lower bound on the code. */
        _Static_assert(sizeof(float)==sizeof(uint32_t),"32-bit float required");
        unsigned code=0;
        for (uint32_t i=0;i<0x7f80;i++) {
            uint32_t bits=i<<16;
            float low;
            memcpy(&low,&bits,sizeof(low));
            while (code<1023 && low>=table->threshold[code]) code++;
            table->first[i]=(uint16_t)code;
        }
    }
    if (white==table->white) return;
    /* The zero-initialized upper entries map negative and non-finite
     * binary16 inputs to black. Preserve subnormals near the toe. */
    for (unsigned i=0;i<0x7c00;i++) {
        int exponent=i>>10;
        table->nits[i]=white*ldexpf((float)((i&1023)+(exponent?1024:0)),
                                   exponent?exponent-25:-24);
    }
    table->white=white;
}

static inline uint32_t m11_pq_code(const M11_PQTable *table,float nits)
{
    /* Input is finite and nonnegative after the binary16 lookup. */
    uint32_t bits;
    memcpy(&bits,&nits,sizeof(bits));
    unsigned code=table->first[bits>>16];
    while (code<1023 && nits>=table->threshold[code]) ++code;
    return code;
}

/* ITU-R BT.2087 M2, D65 linear BT.709 to BT.2020. SDL_GPU uses
 * R10G10B10A2_UNORM for the full-range ST2084 swapchain. */
static inline uint32_t m11_pq_pixel(const M11_PQTable *table,const uint16_t *src)
{
    float r=table->nits[src[0]],g=table->nits[src[1]],b=table->nits[src[2]];
    uint32_t red=m11_pq_code(table,0.627403896f*r+0.329283038f*g+0.043313066f*b);
    uint32_t green=m11_pq_code(table,0.069097289f*r+0.919540395f*g+0.011362316f*b);
    uint32_t blue=m11_pq_code(table,0.016391439f*r+0.088013308f*g+0.895595253f*b);
    return 0xc0000000u | red | (green<<10) | (blue<<20);
}

/* The upload can be write-combined. Encode a repeated row into
 * ordinary CPU memory, then copy only the visible columns to each
 * destination row. Distinct rows go straight to the upload. */
static inline void m11_pq_pack(const M11_PQTable *table,const uint16_t *src,
                               uint32_t *dst,int w,int h,int pitch)
{
    uint32_t repeated[3840];
    if (w<1 || w>3840 || pitch<w) return;
    for (int y=0;y<h;) {
        int count=1;
        while (count<h-y && !memcmp(src,src+count*w*4,(size_t)w*8)) count++;
        uint32_t *row=count>1?repeated:dst;
        uint64_t previous=0;
        uint32_t packed=0xc0000000u;
        for (int x=0;x<w;x++,src+=4) {
            uint64_t sample;
            memcpy(&sample,src,sizeof(sample));
            if (sample!=previous) {
                packed=m11_pq_pixel(table,src);
                previous=sample;
            }
            row[x]=packed;
        }
        if (count>1) {
            for (int i=0;i<count;i++) memcpy(dst+i*pitch,row,(size_t)w*4);
            src+=(count-1)*w*4;
        }
        dst+=count*pitch;
        y+=count;
    }
}

#endif
