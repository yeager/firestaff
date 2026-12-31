/* Included by m11_neural_net.c once for each instruction set. */

/* One line of six values through B^T, for all features. */
static inline KERNEL_TARGET void KERNEL(line_in)(const float *s, size_t step,
                                                 float *d, size_t out)
{
    for (int k = 0; k < F; k += VW, s += VW, d += VW) {
        const V x0 = *(const V *)s, x1 = *(const V *)(s + step);
        const V x2 = *(const V *)(s + 2 * step), x3 = *(const V *)(s + 3 * step);
        const V x4 = *(const V *)(s + 4 * step), x5 = *(const V *)(s + 5 * step);
        const V a = x4 - 4.0f * x2, b = x3 - 4.0f * x1;
        const V c = x4 - x2, e = 2.0f * (x3 - x1);
        *(V *)d = 4.0f * x0 - 5.0f * x2 + x4;
        *(V *)(d + out) = a + b;
        *(V *)(d + 2 * out) = a - b;
        *(V *)(d + 3 * out) = c + e;
        *(V *)(d + 4 * out) = c - e;
        *(V *)(d + 5 * out) = 4.0f * x1 - 5.0f * x3 + x5;
    }
}

/* One line of six products through A^T. */
static inline KERNEL_TARGET void KERNEL(line_out)(const float *s, size_t step,
                                                  float *d, size_t out)
{
    for (int k = 0; k < F; k += VW, s += VW, d += VW) {
        const V m1 = *(const V *)(s + step), m2 = *(const V *)(s + 2 * step);
        const V m3 = *(const V *)(s + 3 * step), m4 = *(const V *)(s + 4 * step);
        const V a = m1 + m2, b = m1 - m2, c = m3 + m4, e = m3 - m4;
        *(V *)d = *(const V *)s + a + c;
        *(V *)(d + out) = b + 2.0f * e;
        *(V *)(d + 2 * out) = a + 4.0f * c;
        *(V *)(d + 3 * out) = b + 8.0f * e + *(const V *)(s + 5 * step);
    }
}

/* Four tiles of one frequency: out = in x weights. */
static inline KERNEL_TARGET void KERNEL(multiply)(const float *in, const float *w, float *out)
{
    for (int o = 0; o < F; o += 16, w += 16 * F) {
        V a0 = {0}, a1 = {0}, b0 = {0}, b1 = {0}, c0 = {0}, c1 = {0}, d0 = {0}, d1 = {0};
        for (int i = 0; i < F; ++i) {
            const V w0 = *(const V *)(w + 16 * i), w1 = *(const V *)(w + 16 * i + 8);
            a0 += w0 * in[i];
            a1 += w1 * in[i];
            b0 += w0 * in[F + i];
            b1 += w1 * in[F + i];
            c0 += w0 * in[2 * F + i];
            c1 += w1 * in[2 * F + i];
            d0 += w0 * in[3 * F + i];
            d1 += w1 * in[3 * F + i];
        }
        *(V *)(out + o) = a0;
        *(V *)(out + o + 8) = a1;
        *(V *)(out + F + o) = b0;
        *(V *)(out + F + o + 8) = b1;
        *(V *)(out + 2 * F + o) = c0;
        *(V *)(out + 2 * F + o + 8) = c1;
        *(V *)(out + 3 * F + o) = d0;
        *(V *)(out + 3 * F + o + 8) = d1;
    }
}

/* from points at the pixel above and left of the first tile. */
static KERNEL_TARGET void KERNEL(convolve)(const float *from, float *to, size_t stride, int tiles,
    const float *weights, const float *bias, const float *slope, float *scratch)
{
    float *in = scratch, *out = scratch + (size_t)FREQ * BATCH * F;
    float half[SPAN * SPAN * F];
    for (int t = 0; t < tiles; ++t) {
        const float *corner = from + (size_t)t * TILE * F;
        for (int x = 0; x < SPAN; ++x)
            KERNEL(line_in)(corner + (size_t)x * F, stride, half + x * F, SPAN * F);
        for (int y = 0; y < SPAN; ++y)
            KERNEL(line_in)(half + y * SPAN * F, F,
                            in + ((size_t)y * SPAN * BATCH + (size_t)t) * F, BATCH * F);
    }
    for (int f = 0; f < FREQ; ++f) {
        float *row = in + (size_t)f * BATCH * F;
        for (int t = tiles; t % ROW4; ++t) memset(row + (size_t)t * F, 0, F * sizeof(float));
        for (int t = 0; t < tiles; t += ROW4)
            KERNEL(multiply)(row + (size_t)t * F, weights + (size_t)f * F * F,
                             out + ((size_t)f * BATCH + (size_t)t) * F);
    }
    for (int t = 0; t < tiles; ++t) {
        float *corner = to + (size_t)t * TILE * F;
        for (int x = 0; x < SPAN; ++x)
            KERNEL(line_out)(out + ((size_t)x * BATCH + (size_t)t) * F, SPAN * BATCH * F,
                             half + x * F, SPAN * F);
        for (int y = 0; y < TILE; ++y) {
            float *row = corner + (size_t)y * stride;
            KERNEL(line_out)(half + y * SPAN * F, F, row, F);
            for (int x = 0; x < TILE; ++x) for (int k = 0; k < F; k += VW) {
                V *pixel = (V *)(row + x * F + k);
                const V value = *pixel + *(const V *)(bias + k);
                const VI negative = value < 0.0f;
                *pixel = (V)(((VI)(value * *(const V *)(slope + k)) & negative) |
                             ((VI)value & ~negative));
            }
        }
    }
}
