#include "theron_v1_scene_surfaces_source.h"
#include "theron_v1_scene_case1_vdc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t raw_offset(size_t offset) {
    return offset / 2048u * 2352u + 16u + offset % 2048u;
}

int main(int argc, char **argv) {
    TheronV1SceneSurfaces surfaces, before;
    Theron_V1_VdcDevice *device;
    FILE *file;
    uint8_t *raw;
    long size;
    size_t start, table;
    memset(&surfaces, 0x5a, sizeof(surfaces));
    before = surfaces;
    assert(!theron_v1_scene_read_surfaces(NULL, 0, NULL, &surfaces));
    assert(!memcmp(&surfaces, &before, sizeof(surfaces)));
    if (argc != 3) return 2;
    if (!strcmp(argv[2], "b7afb338ad31be1025b53f9aff12d73a")) {
        start = 0x81800u; table = 0x842u;
    } else if (!strcmp(argv[2], "f23601102138f87c33025877767ebf76")) {
        start = 0x82000u; table = 0x848u;
    } else return 2;
    file = fopen(argv[1], "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0);
    size = ftell(file);
    assert(size > 0 && fseek(file, 0, SEEK_SET) == 0);
    raw = malloc((size_t)size);
    assert(raw && fread(raw, 1, (size_t)size, file) == (size_t)size);
    assert(fclose(file) == 0);
    assert(theron_v1_scene_read_surfaces(raw, (size_t)size, argv[2], &surfaces));
    for (size_t i = 0; i < sizeof(surfaces.entries); ++i)
        assert(((uint8_t *)surfaces.entries)[i] == raw[raw_offset(start + table + i)]);
    /* The observed JP first-stage surface can execute the bounded case. */
    device = malloc(sizeof(*device));
    assert(device);
    theron_v1_vdc_device_init(device);
    assert(theron_v1_scene_case1_to_vdc(device, 0x5f, 0xaf, 0, 8, 1,
        (const uint8_t (*)[8])surfaces.entries, THERON_V1_SCENE_SURFACE_ENTRIES));
    free(device);
    before = surfaces;
    size_t helper = raw_offset(start + 8u * 8192u + 0x18c3u);
    if (!strcmp(argv[2], "f23601102138f87c33025877767ebf76"))
        helper = raw_offset(start + 8u * 8192u + 0x1946u);
    raw[helper] ^= 1u;
    assert(!theron_v1_scene_read_surfaces(raw, (size_t)size, argv[2], &surfaces));
    assert(!memcmp(&surfaces, &before, sizeof(surfaces)));
    free(raw);
    return 0;
}
