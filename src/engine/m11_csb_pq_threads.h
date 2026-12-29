#ifndef FIRESTAFF_M11_CSB_PQ_THREADS_H
#define FIRESTAFF_M11_CSB_PQ_THREADS_H

#include "m11_dm1_pq.h"
#include "m11_csb_pq_avx2.h"
#include <SDL3/SDL.h>

typedef struct M11_CsbPqStripe {
    const M11_PQTable *table;
    const uint16_t *src;
    uint32_t *dst;
    int width, height, pitch, avx2;
} M11_CsbPqStripe;

static int SDLCALL m11_csb_pq_stripe(void *data)
{
    const M11_CsbPqStripe *s=data;
#if CSB_PQ_HAS_AVX2
    if (s->avx2) {
        m11_csb_pq_pack_avx2(s->table,s->src,s->dst,s->width,s->height,s->pitch);
        return 0;
    }
#endif
    m11_pq_pack(s->table,s->src,s->dst,s->width,s->height,s->pitch);
    return 0;
}

/* Each worker owns complete rows in the mapped upload. The table is
 * immutable until all workers have joined. Failed thread creation simply
 * leaves that stripe to the calling thread. */
static inline void m11_pq_pack_parallel(const M11_PQTable *table,const uint16_t *src,
    uint32_t *dst,int width,int height,int pitch)
{
    enum { MAX_WORKERS=8 };
    M11_CsbPqStripe stripes[MAX_WORKERS];
    SDL_Thread *threads[MAX_WORKERS]={0};
    int count=SDL_GetNumLogicalCPUCores();
    int limit=(int)(((size_t)width*height)/1048576u);
    if (count>MAX_WORKERS) count=MAX_WORKERS;
    if (count>limit) count=limit;
    if (count>height) count=height;
    int avx2=0;
#if CSB_PQ_HAS_AVX2
    avx2=SDL_HasAVX2();
#endif
    if (count<2) {
        M11_CsbPqStripe stripe={table,src,dst,width,height,pitch,avx2};
        m11_csb_pq_stripe(&stripe);
        return;
    }
    for (int i=0;i<count;++i) {
        int first=height*i/count, end=height*(i+1)/count;
        stripes[i]=(M11_CsbPqStripe){table,src+(size_t)first*width*4u,
            dst+(size_t)first*pitch,width,end-first,pitch,avx2};
        if (i) threads[i]=SDL_CreateThread(m11_csb_pq_stripe,"CSB PQ", &stripes[i]);
    }
    m11_csb_pq_stripe(&stripes[0]);
    for (int i=1;i<count;++i) {
        if (threads[i]) SDL_WaitThread(threads[i],NULL);
        else m11_csb_pq_stripe(&stripes[i]);
    }
}

/* Both games use the same BT.709 to BT.2020 PQ encoding. */
static inline void m11_csb_pq_pack(const M11_PQTable *table,const uint16_t *src,
    uint32_t *dst,int width,int height,int pitch)
{
    m11_pq_pack_parallel(table,src,dst,width,height,pitch);
}

#endif
