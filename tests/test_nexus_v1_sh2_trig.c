#include "nexus_v1_sh2_trig.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    /* Anchor the producer, fixed multiply and trig entry points in DM.BIN.
     * The producer at loaded 0x0601ac26 adds sin(angle)*scale to +0
     * and cos(angle)*scale to +8. The multiply at 0x060873b4 uses
     * dmuls.l and xtrct to return the signed product shifted right 16. */
    {
        static const uint8_t producer[] = {0x60, 0x63, 0xd3, 0x55, 0x7f, 0xf0,
                                            0x2f, 0x42, 0x1f, 0x51};
        static const uint8_t multiply[] = {0x35, 0x4d, 0x03, 0x0a, 0x00, 0x1a,
                                            0x41, 0x0a, 0x42, 0x1a, 0x00, 0x0b, 0x20, 0x3d};
        static const uint8_t cosine[] = {0x07, 0x2a, 0x64, 0x4d, 0x44, 0x09};
        static const uint8_t sine[] = {0x07, 0x2a, 0xd0, 0x01, 0xaf, 0xe7, 0x34, 0x0c};
        unsigned i;
        if (memcmp(data + 0xac26, producer, sizeof(producer)) ||
            memcmp(data + 0x773b4, multiply, sizeof(multiply)) ||
            memcmp(data + 0x77424, cosine, sizeof(cosine)) ||
            memcmp(data + 0x77450, sine, sizeof(sine))) {
            free(data);
            return 1;
        }
        for (i = 0; i < 4; ++i) {
            static const int32_t dx[] = {0, 65536, 0, -65536};
            static const int32_t dy[] = {65536, 0, -65536, 0};
            if (!nexus_v1_sh2_trig(data, size, (uint16_t)(i * 0x4000u), &c, &s) ||
                s != dx[i] || c != dy[i]) {
                free(data);
                return 1;
            }
        }
    }
    {
        /* The paired New Game capture starts at X=0x24e000, Z=0x3b6000.
         * Thirty Up frames at heading 0x8000 reduce Z by 0x7800. */
        int32_t position[3] = {0x24e000, 123, 0x3b6000};
        unsigned frame;
        if (nexus_v1_sh2_move_horizontal(data, size - 1, 0x8000, 0x400, position) ||
            position[0] != 0x24e000 || position[1] != 123 || position[2] != 0x3b6000) {
            free(data);
            return 1;
        }
        for (frame = 0; frame < 30; ++frame) {
            if (!nexus_v1_sh2_move_horizontal(data, size, 0x8000, 0x400, position)) {
                free(data);
                return 1;
            }
        }
        if (position[0] != 0x24e000 || position[1] != 123 || position[2] != 0x3ae800 ||
            !nexus_v1_sh2_move_horizontal(data, size, 0x4000, -0x400, position) ||
            position[0] != 0x24dc00 || position[2] != 0x3ae800 ||
            !nexus_v1_sh2_move_horizontal(data, size, 0xc000, -0x400, position) ||
            position[0] != 0x24e000 ||
            nexus_v1_sh2_move_horizontal(data, size, 0, 0, NULL)) {
            free(data);
            return 1;
        }
    }
    /* Values at non-cardinal angles from the retail table and SH-2 shifts. */
    if (!nexus_v1_sh2_trig(data, size, 0x1234, &c, &s) || c != 59112 || s != 28292 ||
        !nexus_v1_sh2_trig(data, size, 0x789a, &c, &s) || c != -64448 || s != 11896 ||
        !nexus_v1_sh2_trig(data, size, 0xffff, &c, &s) || c != 65532 || s != -104) {
        free(data);
        return 1;
    }
    {
        /* 0601974e extracts the product before shifting it six bits.
         * The low bits differ from multiplying by a scaled input. */
        int32_t position[3] = {0, 123, 0};
        if (nexus_v1_sh2_move_scaled_horizontal(data, size - 1, 0x1234, 40550, position) ||
            position[0] != 0 || position[1] != 123 || position[2] != 0 ||
            !nexus_v1_sh2_move_scaled_horizontal(data, size, 0x1234, 40550, position) ||
            position[0] != 1120320 || position[1] != 123 || position[2] != 2340800 ||
            !nexus_v1_sh2_move_scaled_horizontal(data, size, 0x1234, -40550, position) ||
            position[0] != -64 || position[2] != -64 ||
            nexus_v1_sh2_move_scaled_horizontal(data, size, 0, 0, NULL)) {
            free(data);
            return 1;
        }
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
