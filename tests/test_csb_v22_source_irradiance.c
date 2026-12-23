#include "csb_v22_source_environment.h"

#include <math.h>
#include <stdio.h>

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
    puts("CSB V2.2 irradiance: constant field, hemisphere direction and invalid-input preservation pass");
    return 0;
}
