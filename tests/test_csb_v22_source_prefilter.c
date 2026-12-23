#include "csb_v22_source_environment.h"

#include <math.h>
#include <stdio.h>

int main(void)
{
    float source[CSB_V22_ENV_FLOATS];
    float result[CSB_V22_ENV_PREFILTER_FLOATS];
    const float constant[3] = {0.1f, 0.5f, 1.0f};
    size_t i, offset;
    int level;
    for (i = 0; i < CSB_V22_ENV_FLOATS; ++i)
        source[i] = constant[i % 3];
    if (!csb_v22_source_environment_prefilter(
            source, CSB_V22_ENV_FLOATS, result,
            CSB_V22_ENV_PREFILTER_FLOATS)) return 1;
    for (i = 0; i < CSB_V22_ENV_PREFILTER_FLOATS; ++i)
        if (!isfinite(result[i]) ||
            fabsf(result[i] - constant[i % 3]) > 0.003f)
            return 2;
    for (i = 0; i < CSB_V22_ENV_FLOATS; ++i) source[i] = 0.0f;
    source[((CSB_V22_ENV_HEIGHT / 2) * CSB_V22_ENV_WIDTH +
            CSB_V22_ENV_WIDTH / 4) * 3] = 1.0f;
    if (!csb_v22_source_environment_prefilter(
            source, CSB_V22_ENV_FLOATS, result,
            CSB_V22_ENV_PREFILTER_FLOATS) ||
        result[((CSB_V22_ENV_HEIGHT / 2) * CSB_V22_ENV_WIDTH +
                CSB_V22_ENV_WIDTH / 4) * 3] != 1.0f)
        return 3;
    offset = CSB_V22_ENV_FLOATS;
    for (level = 1; level < CSB_V22_ENV_PREFILTER_LEVELS; ++level) {
        int width = CSB_V22_ENV_WIDTH >> level;
        int height = CSB_V22_ENV_HEIGHT >> level;
        for (i = 0; i < (size_t)width * height * 3u; ++i)
            if (!isfinite(result[offset + i]) ||
                result[offset + i] < 0.0f || result[offset + i] > 1.0f)
                return 4;
        offset += (size_t)width * height * 3u;
    }
    if (result[CSB_V22_ENV_PREFILTER_FLOATS - 6] >= 0.1f ||
        result[CSB_V22_ENV_PREFILTER_FLOATS - 6] <=
            result[CSB_V22_ENV_PREFILTER_FLOATS - 3])
        return 5;
    result[0] = 7.0f;
    source[0] = NAN;
    if (csb_v22_source_environment_prefilter(
            source, CSB_V22_ENV_FLOATS, result,
            CSB_V22_ENV_PREFILTER_FLOATS) || result[0] != 7.0f)
        return 6;
    puts("CSB V2.2 GGX prefilter: constant light, exact level zero, bounded rough levels and invalid-input preservation pass");
    return 0;
}
