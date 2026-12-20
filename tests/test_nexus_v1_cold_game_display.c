#include "nexus_v1_vdp2_scene_compositor.h"

#include <stdio.h>
#include <stdlib.h>

static int read_capture(const char *root, const char *name, void *data, size_t size)
{
    char path[1024];
    FILE *file;
    int length = snprintf(path, sizeof(path), "%s/%s", root, name);
    int ok;
    if (length < 0 || (size_t)length >= sizeof(path)) return 0;
    file = fopen(path, "rb");
    if (!file) return 0;
    ok = fread(data, 1, size, file) == size && fgetc(file) == EOF;
    fclose(file);
    return ok;
}

int main(int argc, char **argv)
{
    uint8_t *fb = malloc(0x80000U), *vram = malloc(0x80000U), *cram = malloc(4096U);
    uint8_t registers[512];
    Nexus_V1_SceneVdp1WordSurface *surface = calloc(1, sizeof(*surface));
    Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    int result = 1;
    if (argc != 2 || !fb || !vram || !cram || !surface || !frame ||
        !read_capture(argv[1], "vdp1-fbs.bin", fb, 0x80000U) ||
        !read_capture(argv[1], "vdp2-vram.bin", vram, 0x80000U) ||
        !read_capture(argv[1], "vdp2-cram.bin", cram, 4096U) ||
        !read_capture(argv[1], "vdp2-registers.bin", registers, sizeof(registers))) goto done;
    /* Ymir stores the captured 512-word framebuffer rows in bus order. */
    for (size_t y = 0; y < NEXUS_FB_H; ++y) {
        for (size_t x = 0; x < NEXUS_FB_W; ++x) {
            size_t offset = (y * 512U + x) * 2U;
            surface->words[y * NEXUS_FB_W + x] =
                (uint16_t)(((unsigned)fb[offset] << 8U) | fb[offset + 1U]);
        }
    }
    input.display = surface;
    input.vram = vram; input.vram_size = 0x80000U;
    input.cram = cram; input.cram_size = 4096U;
    input.registers = registers; input.registers_size = sizeof(registers);
    input.display_state_verified = 1;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) goto done;
    /* The Python verifier compares this portable RGB stream to the screenshot. */
    for (size_t i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        uint32_t color = frame->rgba[i];
        uint8_t rgb[3] = {(uint8_t)(color >> 16U), (uint8_t)(color >> 8U), (uint8_t)color};
        if (fwrite(rgb, 1, sizeof(rgb), stdout) != sizeof(rgb)) goto done;
    }
    result = 0;
done:
    free(frame); free(surface); free(cram); free(vram); free(fb);
    return result;
}
