#include "nexus_v1_sh2_trig.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    FILE *f;
    uint8_t *data;
    size_t size;
    int32_t c, s, c2, s2;
    unsigned angle;
    const char *path = argc > 1 ? argv[1] : getenv("FIRESTAFF_NEXUS_DATA_DIR");
    char filename[4096];
    int written;
    if (!path) return 77;
    written = snprintf(filename, sizeof(filename), "%s/DM.BIN", path);
    if (written < 0 || (size_t)written >= sizeof(filename)) return 1;
    f = fopen(filename, "rb");
    if (!f) return 77;
    size = NEXUS_V1_SH2_TRIG_OFFSET + 2 * NEXUS_V1_SH2_TRIG_WORDS;
    data = malloc(size);
    if (!data || fread(data, 1, size, f) != size) {
        free(data);
        fclose(f);
        return 1;
    }
    fclose(f);
    if (nexus_v1_sh2_trig(data, size - 1, 0, &c, &s) ||
        !nexus_v1_sh2_trig(data, size, 0, &c, &s) || c != 65536 || s != 0 ||
        !nexus_v1_sh2_trig(data, size, 0x4000, &c, &s) || c != 0 || s != 65536 ||
        !nexus_v1_sh2_trig(data, size, 0x8000, &c, &s) || c != -65536 || s != 0 ||
        !nexus_v1_sh2_trig(data, size, 0xc000, &c, &s) || c != 0 || s != -65536) {
        free(data);
        return 1;
    }
    /* Values at non-cardinal angles from the retail table and SH-2 shifts. */
    if (!nexus_v1_sh2_trig(data, size, 0x1234, &c, &s) || c != 59112 || s != 28292 ||
        !nexus_v1_sh2_trig(data, size, 0x789a, &c, &s) || c != -64448 || s != 11896 ||
        !nexus_v1_sh2_trig(data, size, 0xffff, &c, &s) || c != 65532 || s != -104) {
        free(data);
        return 1;
    }
    if (nexus_v1_sh2_dsp_trig(data, NEXUS_V1_SH2_DSP_TRIG_OFFSET + 515, 0, &c, &s) ||
        !nexus_v1_sh2_dsp_trig(data, size, 0, &c, &s) || c != 65535 || s != 0 ||
        !nexus_v1_sh2_dsp_trig(data, size, 0x4000, &c, &s) || c != 0 || s != 65535 ||
        !nexus_v1_sh2_dsp_trig(data, size, 0x8000, &c, &s) || c != -65535 || s != 0 ||
        !nexus_v1_sh2_dsp_trig(data, size, 0xc000, &c, &s) || c != 0 || s != -65535 ||
        !nexus_v1_sh2_dsp_trig(data, size, 0x1234, &c, &s) || c != 59101 || s != 28314 ||
        !nexus_v1_sh2_dsp_trig(data, size, 0x789a, &c, &s) || c != -64457 || s != 11834 ||
        !nexus_v1_sh2_dsp_trig(data, size, 0xffff, &c, &s) || c != 65535 || s != -6) {
        free(data);
        return 1;
    }
    for (angle = 0; angle < 65536; ++angle) {
        if (!nexus_v1_sh2_trig(data, size, (uint16_t)angle, &c, &s) ||
            !nexus_v1_sh2_trig(data, size, (uint16_t)(angle & 0xfff0u), &c2, &s2) ||
            c != c2 || s != s2 ||
            !nexus_v1_sh2_trig(data, size, (uint16_t)(0x10000u - (angle & 0xfff0u)), &c2, &s2) ||
            c != c2) {
            free(data);
            return 1;
        }
    }
    for (angle = 0; angle < 65536; ++angle) {
        if (!nexus_v1_sh2_dsp_trig(data, size, (uint16_t)angle, &c, &s) ||
            !nexus_v1_sh2_dsp_trig(data, size, (uint16_t)(0x10000u - angle), &c2, &s2) ||
            c != c2 || s != -s2 || c < -65535 || c > 65535 ||
            s < -65535 || s > 65535) {
            free(data);
            return 1;
        }
    }
    free(data);
    return 0;
}
