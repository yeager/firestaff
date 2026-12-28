#include "csb_v22_source_environment.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    static uint8_t bytes[256 * 128 * 3 * 4];
    static float environment[CSB_V22_ENV_FLOATS];
    char header[32];
    FILE *file;
    int bright = 0;
    if (argc != 2 || !(file = fopen(argv[1], "rb"))) return 1;
    if (!fgets(header, sizeof(header), file) || strcmp(header, "PF\n") ||
        !fgets(header, sizeof(header), file) || strcmp(header, "256 128\n") ||
        !fgets(header, sizeof(header), file) || strcmp(header, "-1.0\n") ||
        fread(bytes, 1, sizeof(bytes), file) != sizeof(bytes) ||
        fgetc(file) != EOF) {
        fclose(file);
        return 2;
    }
    fclose(file);
    if (!csb_v22_source_environment_load_pfm(argv[1], environment,
                                             CSB_V22_ENV_FLOATS)) return 3;
    /* Independently integrate each 2x2 source footprint in solid angle.
     * PFM rows run from south to north. */
    for (int y = 0; y < CSB_V22_ENV_HEIGHT; ++y) {
        for (int x = 0; x < CSB_V22_ENV_WIDTH; ++x) {
            for (int c = 0; c < 3; ++c) {
                double sum = 0.0, weight = 0.0;
                for (int dy = 0; dy < 2; ++dy) {
                    int sy = 2*y + dy;
                    double w = sin(3.14159265358979323846 * (sy + 0.5) / 128.0);
                    for (int dx = 0; dx < 2; ++dx) {
                        size_t i = ((size_t)(127-sy)*256 + 2*x+dx)*3u*4u + c*4u;
                        uint32_t bits = (uint32_t)bytes[i] |
                            (uint32_t)bytes[i+1] << 8 |
                            (uint32_t)bytes[i+2] << 16 |
                            (uint32_t)bytes[i+3] << 24;
                        float value;
                        memcpy(&value, &bits, sizeof(value));
                        sum += value*w;
                        weight += w;
                    }
                }
                float actual = environment[(y*CSB_V22_ENV_WIDTH+x)*3+c];
                if (!isfinite(actual) || fabs(actual-sum/weight) > 0.00002)
                    return 4;
                if (actual > 1.0f) bright = 1;
            }
        }
    }
    if (!bright) return 5;
    puts("CSB HDRI: all 128x64 solid-angle footprints match the PFM");
    return 0;
}
