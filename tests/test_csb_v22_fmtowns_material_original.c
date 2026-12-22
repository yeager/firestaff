#include "csb_v22_fmtowns_material.h"

#include <stdio.h>
#include <stdlib.h>

static uint8_t *read_bounded(const char *path, size_t *out_size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !out_size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length))) {
        fclose(file);
        return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)length;
    return bytes;
}

int main(int argc, char **argv)
{
    static const int expected_width[] = {224, 224, 160, 96};
    static const int expected_height[] = {97, 39, 111, 88};
    uint8_t *graphics, *executable;
    uint8_t palette[256][3];
    CSB_V22_MaterialPixel *pixels;
    size_t graphics_size = 0, executable_size = 0;
    int surface;
    if (argc != 3) {
        fputs("usage: test original-GRAPHICS.DAT original-CHTW.EXP\n", stderr);
        return 2;
    }
    graphics = read_bounded(argv[1], &graphics_size);
    executable = read_bounded(argv[2], &executable_size);
    pixels = (CSB_V22_MaterialPixel *)malloc(
        224u * 136u * sizeof(CSB_V22_MaterialPixel));
    if (!graphics || !executable || !pixels ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette) ||
        palette[1][0] != 27 || palette[1][1] != 27 ||
        palette[1][2] != 27) {
        fputs("FAIL: original source palette or media\n", stderr);
        free(graphics); free(executable); free(pixels);
        return 1;
    }
    for (surface = 0; surface < 4; ++surface) {
        int width = 0, height = 0;
        size_t i, count;
        float min_luma = 3.0f, max_luma = 0.0f;
        if (!csb_v22_fmtowns_material_from_graphics(
                graphics, graphics_size, (CSB_V22_F31Surface)surface,
                palette, pixels, 224u * 136u, &width, &height) ||
            width != expected_width[surface] ||
            height != expected_height[surface]) {
            fprintf(stderr, "FAIL: original F31 material %d\n", surface);
            free(graphics); free(executable); free(pixels);
            return 1;
        }
        count = (size_t)width * height;
        for (i = 0; i < count; ++i) {
            float luma = pixels[i].albedo_linear[0] * 0.2126f +
                         pixels[i].albedo_linear[1] * 0.7152f +
                         pixels[i].albedo_linear[2] * 0.0722f;
            if (luma < min_luma) min_luma = luma;
            if (luma > max_luma) max_luma = luma;
            if (pixels[i].normal[2] != 1.0f ||
                pixels[i].roughness != 1.0f ||
                pixels[i].metallic != 0.0f) {
                fputs("FAIL: default material parameters changed\n", stderr);
                free(graphics); free(executable); free(pixels);
                return 1;
            }
        }
        if (max_luma - min_luma < 0.01f) {
            fputs("FAIL: original material lacks color variation\n", stderr);
            free(graphics); free(executable); free(pixels);
            return 1;
        }
        printf("original F31 material item %d: %dx%d luma %.3f..%.3f\n",
               surface, width, height, min_luma, max_luma);
    }
    free(graphics); free(executable); free(pixels);
    return 0;
}
