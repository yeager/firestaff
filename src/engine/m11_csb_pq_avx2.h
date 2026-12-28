#ifndef FIRESTAFF_M11_CSB_PQ_AVX2_H
#define FIRESTAFF_M11_CSB_PQ_AVX2_H

#include "m11_dm1_pq.h"

/* Keep the portable encoder on other architectures and compilers. Builds
 * that enable fused arithmetic or fast math can round the scalar matrix
 * differently, so they also retain the portable encoder. The caller must
 * check SDL_HasAVX2 before entering these functions. */
#if (defined(__x86_64__) || defined(__i386__)) && \
    (defined(__GNUC__) || defined(__clang__)) && !defined(_MSC_VER) && \
    !defined(__FMA__) && !defined(__FAST_MATH__)
#define CSB_PQ_HAS_AVX2 1
#include <immintrin.h>

/* Match m11_pq_code's lower-bound lookup and correction exactly. */
__attribute__((target("avx2")))
static __m256i m11_csb_pq_codes_avx2(const M11_PQTable *table, __m256 nits)
{
    __m256i high = _mm256_srli_epi32(_mm256_castps_si256(nits), 16);
    /* x86 is little-endian. Each gather reads two adjacent uint16_t
     * entries, and the low half is the requested entry. */
    __m256i code = _mm256_and_si256(
        _mm256_i32gather_epi32((const int *)table->first, high, 2),
        _mm256_set1_epi32(65535));
    for (;;) {
        __m256 threshold = _mm256_i32gather_ps(table->threshold, code, 4);
        __m256 above = _mm256_cmp_ps(nits, threshold, _CMP_GE_OQ);
        if (!_mm256_movemask_ps(above)) return code;
        code = _mm256_sub_epi32(code, _mm256_castps_si256(above));
    }
}

__attribute__((target("avx2")))
static void m11_csb_pq_pack_avx2(const M11_PQTable *table,
    const uint16_t *src, uint32_t *dst, int width, int height, int pitch)
{
    const __m256i offsets = _mm256_setr_epi32(0, 4, 8, 12, 16, 20, 24, 28);
    const __m256i mask = _mm256_set1_epi32(65535);
    uint32_t repeated[7680];
    if (width < 1 || width > 7680 || pitch < width) return;
    for (int y = 0; y < height;) {
        int count = 1;
        while (count < height-y &&
               !memcmp(src, src+(size_t)count*width*4u, (size_t)width*8u))
            ++count;
        uint32_t *row = count > 1 ? repeated : dst;
        int x = 0;
        for (; x+8 <= width; x += 8) {
            uint64_t first;
            memcpy(&first, src+x*4, sizeof(first));
            __m256i same = _mm256_set1_epi64x((long long)first);
            __m256i lo = _mm256_loadu_si256((const __m256i *)(src+x*4));
            __m256i hi = _mm256_loadu_si256((const __m256i *)(src+x*4+16));
            /* Flat blocks are common in the sky and HUD. Encode once
             * instead of gathering and converting eight equal pixels. */
            if (_mm256_movemask_epi8(_mm256_and_si256(
                    _mm256_cmpeq_epi64(lo, same),
                    _mm256_cmpeq_epi64(hi, same))) == -1) {
                _mm256_storeu_si256((__m256i *)(row+x), _mm256_set1_epi32(
                    (int)m11_pq_pixel(table, src+x*4)));
                continue;
            }
            const int *s = (const int *)(src+x*4);
            __m256i ri = _mm256_and_si256(_mm256_i32gather_epi32(s, offsets, 2), mask);
            __m256i gi = _mm256_and_si256(_mm256_i32gather_epi32(s,
                _mm256_add_epi32(offsets, _mm256_set1_epi32(1)), 2), mask);
            __m256i bi = _mm256_and_si256(_mm256_i32gather_epi32(s,
                _mm256_add_epi32(offsets, _mm256_set1_epi32(2)), 2), mask);
            __m256 r = _mm256_i32gather_ps(table->nits, ri, 4);
            __m256 g = _mm256_i32gather_ps(table->nits, gi, 4);
            __m256 b = _mm256_i32gather_ps(table->nits, bi, 4);
            /* Keep the same multiply/add order as m11_pq_pixel. */
#define CSB_PQ_MIX(a,c,d) _mm256_add_ps(_mm256_add_ps( \
    _mm256_mul_ps(_mm256_set1_ps(a),r),_mm256_mul_ps(_mm256_set1_ps(c),g)), \
    _mm256_mul_ps(_mm256_set1_ps(d),b))
            __m256i red = m11_csb_pq_codes_avx2(table, CSB_PQ_MIX(
                0.627403896f,0.329283038f,0.043313066f));
            __m256i green = m11_csb_pq_codes_avx2(table, CSB_PQ_MIX(
                0.069097289f,0.919540395f,0.011362316f));
            __m256i blue = m11_csb_pq_codes_avx2(table, CSB_PQ_MIX(
                0.016391439f,0.088013308f,0.895595253f));
#undef CSB_PQ_MIX
            __m256i packed = _mm256_or_si256(_mm256_or_si256(red,
                _mm256_slli_epi32(green,10)), _mm256_or_si256(
                _mm256_slli_epi32(blue,20),_mm256_set1_epi32((int)0xc0000000u)));
            _mm256_storeu_si256((__m256i *)(row+x), packed);
        }
        for (; x < width; ++x) row[x] = m11_pq_pixel(table, src+x*4);
        if (count > 1)
            for (int i = 0; i < count; ++i)
                memcpy(dst+(size_t)i*pitch, row, (size_t)width*4u);
        src += (size_t)count*width*4u;
        dst += (size_t)count*pitch;
        y += count;
    }
}
#else
#define CSB_PQ_HAS_AVX2 0
#endif

#endif
