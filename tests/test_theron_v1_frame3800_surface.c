/* Private capture regression. Run through test_theron_v1_frame3800_surface.py
 * so that the capture files are authenticated before this program reads them.
 * The pinned register values are from the hash-verified frame state. */
#include "theron_v1_vram_trace_loader.h"
#include "theron_v1_vdc_device.h"
#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_viewport_native_frame.h"
#include "theron_v1_boot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice native_vdc;
static uint16_t native_frame[320 * 200];
static uint32_t native_rgba[320 * 200];
static uint8_t native_indexed[320 * 200];
static uint8_t host_frame[320 * 200];
static uint8_t resized_frame[324 * 204 + 2];

/* Check presentation against the authenticated frame, with independent
 * coordinates for both letterboxing and symmetric cropping. */
static int check_resized_present(Theron_V1_World *world,
    Theron_V1_Viewport *viewport, TrAssetBundle *assets,
    int width, int height, int src_x, int src_y, int dst_x, int dst_y,
    int copy_w, int copy_h)
{
    size_t n = (size_t)width * (size_t)height;
    memset(resized_frame, 0xff, sizeof(resized_frame));
    if (!theron_v1_boot_runtime_render_frame(world, viewport, assets, 0, 0,
            resized_frame + 1, width, height) ||
        resized_frame[0] != 0xff || resized_frame[n + 1] != 0xff)
        return 0;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            uint8_t expected = 0;
            if (x >= dst_x && x < dst_x + copy_w &&
                y >= dst_y && y < dst_y + copy_h)
                expected = native_indexed[(size_t)(y - dst_y + src_y) * 320 +
                                          (size_t)(x - dst_x + src_x)];
            if (resized_frame[1 + (size_t)y * (size_t)width + (size_t)x] != expected)
                return 0;
        }
    }
    return 1;
}


static int read_capture(const char *prefix, const char *suffix,
                        unsigned char *data, size_t size) {
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s.%s", prefix, suffix);
    if (n < 0 || (size_t)n >= sizeof(path)) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int ok = fread(data, 1, size, f) == size && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    return ok;
}

int main(int argc, char **argv) {
    unsigned char vram[THERON_VRAM_SIZE], vce[THERON_VCE_SIZE];
    unsigned char sat[THERON_VDC_SAT_SIZE], surface[512 * 242 * 4];
    Theron_V1_Viewport *vp = calloc(1, sizeof(*vp));
    Theron_V1_Viewport *live = calloc(1, sizeof(*live));
    Theron_V1_World *world = calloc(1, sizeof(*world));
    TrAssetBundle *assets = calloc(1, sizeof(*assets));
    int result = 1;
    int us = argc == 3 && !strcmp(argv[2], "--us-5135");
    int gameplay = us || (argc == 3 && !strcmp(argv[2], "--gameplay-4300"));
    if ((argc != 2 && !gameplay) || !vp || !live || !world || !assets) {
        fprintf(stderr, "usage: frame3800_surface CAPTURE_PREFIX\n");
        free(vp); free(live); free(world); free(assets);
        return 2;
    }
    if (!read_capture(argv[1], "vram", vram, sizeof(vram)) ||
        !read_capture(argv[1], "vce", vce, sizeof(vce)) ||
        !read_capture(argv[1], "sat", sat, sizeof(sat)) ||
        !read_capture(argv[1], "surface", surface, sizeof(surface))) {
        fprintf(stderr, "Cannot read complete capture\n");
        goto done;
    }
    vp->fb.w = vp->fb.stride = 320;
    vp->fb.h = 200;
    vp->fb.data = calloc(320 * 200, 1);
    if (!vp->fb.data ||
        theron_v1_vram_trace_load_raw(vp, vram, sizeof(vram), vce, sizeof(vce)))
        goto done;
    /* Borrow SAT for the duration of rendering. */
    vp->vdc_sat_trace_data = sat;
    vp->vdc_sat_loaded = 1;
    vp->vdc_state_loaded = 1;
    vp->vdc_bxr = 0;
    vp->vdc_byr = gameplay ? 0u : 0x00c8u;
    vp->vdc_cr = 0x00c8;
    vp->vdc_mwr = 0x005a;
    vp->vdc_bat_width = vp->vdc_bat_height = 64;
    vp->vdc_display_width = 320;
    vp->vdc_display_height = 200;
    if (theron_v1_vram_trace_populate_tiles(vp, 0, 64, 64) <= 0 ||
        theron_v1_vram_trace_render_authenticated_screen(vp) <= 0)
        goto done;

    theron_v1_vdc_device_init(&native_vdc);
    memcpy(native_vdc.vram, vram, sizeof(vram));
    memcpy(native_vdc.sat, sat, sizeof(sat));
    native_vdc.ports.registers[5] = vp->vdc_cr;
    native_vdc.ports.registers[9] = vp->vdc_mwr;
    if (!theron_v1_vdc_device_render_frame(&native_vdc, vp->vdc_bxr,
            vp->vdc_byr, 320, 200, native_frame, 320, 320 * 200))
        goto done;

    TheronV1VcePalettePorts native_vce;
    theron_v1_vce_palette_init(&native_vce);
    for (size_t i = 0; i < sizeof(vce); ++i)
        if (!theron_v1_vce_palette_write(&native_vce, (uint8_t)(4u + (i & 1u)), vce[i]))
            goto done;
    if (!theron_v1_vdc_vce_render_frame(&native_vdc, &native_vce, vp->vdc_bxr,
            vp->vdc_byr, 320, 200, native_rgba, 320, 320 * 200))
        goto done;

    TheronV1HostPalette host_palette;
    if (!theron_v1_vce_compact_frame(&native_vce, native_frame, 320 * 200,
                                     native_indexed, &host_palette))
        goto done;
    if (!theron_vp_init(live) ||
        !theron_vp_publish_native_frame(live, &native_vdc, &native_vce,
                                       vp->vdc_bxr, vp->vdc_byr, 320, 200) ||
        !live->native_vdc_frame_ready || live->vram_trace_loaded ||
        live->host_palette_source_count != host_palette.count ||
        memcmp(live->fb.data, native_indexed, sizeof(native_indexed)))
        goto done;
    uint8_t *previous_frame = live->fb.data;
    if (theron_vp_publish_native_frame(live, &native_vdc, &native_vce,
                                      0, 0, 0, 200) ||
        live->fb.data != previous_frame || !live->native_vdc_frame_ready)
        goto done;
    memset(host_frame, 0xff, sizeof(host_frame));
    if (!theron_v1_boot_runtime_render_frame(world, live, assets, 0, 0,
                                               host_frame, 320, 200) ||
        memcmp(host_frame, native_indexed, sizeof(host_frame)))
        goto done;
    if (!check_resized_present(world, live, assets, 324, 204, 0, 0, 2, 2, 320, 200) ||
        !check_resized_present(world, live, assets, 316, 196, 2, 2, 0, 0, 316, 196) ||
        !check_resized_present(world, live, assets, 324, 196, 0, 2, 2, 0, 320, 196)) {
        fprintf(stderr, "Centered native presentation mismatch\n");
        goto done;
    }
    size_t mismatches = 0;
    for (size_t y = 0; y < 200; ++y) {
        for (size_t x = 0; x < 320; ++x) {
            size_t p = y * 320 + x;
            size_t s = ((y + 23) * 512 + x + 10) * 4;
            /* Captured surface is little-endian XRGB8888. Ignore padding. */
            unsigned expected = (unsigned)surface[s] |
                ((unsigned)surface[s + 1] << 8) | ((unsigned)surface[s + 2] << 16);
            unsigned source = vp->host_palette_source_indices[vp->fb.data[p]];
            unsigned actual = vp->palette.entries[source].rgba & 0x00ffffffu;
            if (actual != expected || (native_rgba[p] & 0xffffffu) != expected ||
                host_palette.rgba[native_indexed[p]] != native_rgba[p] ||
                native_frame[p] != vp->vdc_source_frame[p])
                ++mismatches;
        }
    }
    printf("%s frame %u: %zu / 64000 active pixels differ\n",
           us ? "US" : "JP", us ? 5135u : gameplay ? 4300u : 3800u, mismatches);
    result = mismatches ? 1 : 0;
done:
    vp->vdc_sat_trace_data = NULL;
    theron_v1_vram_trace_unload(vp);
    free(vp->fb.data);
    if (live && live->initialized) theron_vp_free(live);
    free(live); free(world); free(assets);
    free(vp);
    return result;
}
