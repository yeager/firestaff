#include "csb_v22_source_environment.h"

#include <math.h>
#include <stdio.h>

static double reference_irradiance(const float *source, int x, int y, int channel)
{
    const double pi = 3.14159265358979323846;
    double theta = pi * (y + 0.5) / CSB_V22_ENV_HEIGHT;
    double phi = 2.0*pi*((x + 0.5)/CSB_V22_ENV_WIDTH - 0.5);
    double nx = cos(phi)*sin(theta), ny = cos(theta), nz = sin(phi)*sin(theta);
    double sum = 0.0;
    for (int sy = 0; sy < CSB_V22_ENV_HEIGHT; ++sy) {
        double t = pi*(sy + 0.5)/CSB_V22_ENV_HEIGHT;
        double area = 2.0*pi*sin(t)/(CSB_V22_ENV_WIDTH*CSB_V22_ENV_HEIGHT);
        for (int sx = 0; sx < CSB_V22_ENV_WIDTH; ++sx) {
            double p = 2.0*pi*((sx + 0.5)/CSB_V22_ENV_WIDTH - 0.5);
            double cosine = nx*cos(p)*sin(t) + ny*cos(t) + nz*sin(p)*sin(t);
            if (cosine > 0.0)
                sum += source[(sy*CSB_V22_ENV_WIDTH+sx)*3+channel] * cosine * area;
        }
    }
    return sum;
}

int main(void)
{
    float source[CSB_V22_ENV_FLOATS];
    float result[CSB_V22_ENV_FLOATS];
    const float constant[3] = {0.1f, 0.5f, 1.0f};
    int x, y, channel;
    for (y = 0; y < CSB_V22_ENV_HEIGHT; ++y)
        for (x = 0; x < CSB_V22_ENV_WIDTH; ++x)
            for (channel = 0; channel < 3; ++channel)
                source[(y * CSB_V22_ENV_WIDTH + x) * 3 + channel] =
                    constant[channel];
    if (!csb_v22_source_environment_irradiance(
            source, CSB_V22_ENV_FLOATS, result, CSB_V22_ENV_FLOATS))
        return 1;
    for (x = 0; x < CSB_V22_ENV_FLOATS; ++x)
        if (fabsf(result[x] - constant[x % 3]) > 0.003f)
            return 2;
    for (y = 0; y < CSB_V22_ENV_HEIGHT; ++y)
        for (x = 0; x < CSB_V22_ENV_WIDTH; ++x)
            for (channel = 0; channel < 3; ++channel)
                source[(y * CSB_V22_ENV_WIDTH + x) * 3 + channel] =
                    y < CSB_V22_ENV_HEIGHT / 2 ? 1.0f : 0.0f;
    if (!csb_v22_source_environment_irradiance(
            source, CSB_V22_ENV_FLOATS, result, CSB_V22_ENV_FLOATS) ||
        result[(CSB_V22_ENV_WIDTH / 2) * 3] < 0.95f ||
        result[((CSB_V22_ENV_HEIGHT - 1) * CSB_V22_ENV_WIDTH +
                CSB_V22_ENV_WIDTH / 2) * 3] > 0.05f)
        return 3;
    result[0] = 7.0f;
    source[0] = NAN;
    if (csb_v22_source_environment_irradiance(
            source, CSB_V22_ENV_FLOATS, result, CSB_V22_ENV_FLOATS) ||
        result[0] != 7.0f)
        return 4;
    /* A high-contrast field exercises interpolation at both poles and
     * across the longitude seam against the full angular quadrature. */
    for (y = 0; y < CSB_V22_ENV_HEIGHT; ++y)
        for (x = 0; x < CSB_V22_ENV_WIDTH; ++x)
            for (channel = 0; channel < 3; ++channel)
                source[(y*CSB_V22_ENV_WIDTH+x)*3+channel] =
                    ((x+y+channel) & 1) ? 64.0f : 0.0f;
    if (!csb_v22_source_environment_irradiance(
            source, CSB_V22_ENV_FLOATS, result, CSB_V22_ENV_FLOATS)) return 5;
    {
        const int xs[] = {0, 1, 31, 64, 126, 127};
        const int ys[] = {0, 1, 16, 32, 62, 63};
        for (unsigned a = 0; a < sizeof(xs)/sizeof(xs[0]); ++a)
            for (unsigned b = 0; b < sizeof(ys)/sizeof(ys[0]); ++b)
                for (channel = 0; channel < 3; ++channel) {
                    double ref = reference_irradiance(source, xs[a], ys[b], channel);
                    float actual = result[(ys[b]*CSB_V22_ENV_WIDTH+xs[a])*3+channel];
                    if (fabs(actual-ref) > 0.015) return 6;
                }
    }
    puts("CSB V2.2 irradiance: constant field, hemisphere direction and invalid-input preservation pass");
    return 0;
}
