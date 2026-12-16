#include "theron_v1_scene_main_present.h"
#include "theron_v1_outline_list_vdc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice vdc, expected;

static int run(const char *path, const char *md5, unsigned region)
{
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 1;
    long length = ftell(f);
    if (length <= 0 || fseek(f, 0, SEEK_SET)) return 1;
    uint8_t *bytes = malloc((size_t)length);
    if (!bytes || fread(bytes, 1, (size_t)length, f) != (size_t)length) return 1;
    fclose(f);
    TheronV1SceneMainPresentSource source;
    TheronV1SceneSurfaces surfaces;
    assert(theron_v1_scene_main_present_read(bytes, (size_t)length, md5, &source));
    assert(source.region == region && source.outline[4] == 0xff);
    assert(theron_v1_scene_read_surfaces(bytes, (size_t)length, md5, &surfaces));
    bytes[0] ^= 1u;
    TheronV1SceneMainPresentSource saved = source;
    assert(!theron_v1_scene_main_present_read(bytes, (size_t)length, md5, &source));
    assert(!memcmp(&source, &saved, sizeof source));
    free(bytes);
    TheronV1SceneMainPresent s = {0};
    uint8_t flag = 2, mpr5 = 0, mpr6 = 0, zp07 = 0;
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vdc_device_init(&expected);
    TheronV1RectSurface surface;
    assert(theron_v1_rect_surface_decode(surfaces.entries[10], &surface));
    assert(theron_v1_outline_list_to_vdc(&expected, &surface, 8, source.outline,
                                          sizeof source.outline, NULL));
    assert(theron_v1_scene_main_present_begin(&s, &source, &flag, 0x68,
        &mpr5, &mpr6, &zp07, true, &vdc, &surfaces) == THERON_PRESENT_INVALID);
    assert(flag == 2 && !mpr5 && !zp07);
    assert(theron_v1_scene_main_present_begin(&s, &source, &flag, 0x68,
        &mpr5, &mpr6, &zp07, false, &vdc, &surfaces) == THERON_PRESENT_DONE);
    assert(!flag && mpr5 == 0x70 && !mpr6 && zp07 == 10);
    assert(!memcmp(vdc.vram, expected.vram, sizeof vdc.vram));
    assert(theron_v1_scene_main_present_begin(&s, &source, &flag, 0x68,
        &mpr5, &mpr6, &zp07, false, NULL, NULL) == THERON_PRESENT_CALL_4B7F);
    assert(mpr6 == 0x69);
    flag = 3; /* The saved zero selects the call regardless of live changes. */
    assert(theron_v1_scene_main_present_after_4b7f(&s) == THERON_PRESENT_CALL_C1DF);
    assert(theron_v1_scene_main_present_after_4b7f(&s) == THERON_PRESENT_INVALID);
    return 0;
}

int main(void)
{
    const char *jp = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us = getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp && run(jp, "b7afb338ad31be1025b53f9aff12d73a", 1)) return 1;
    if (us && run(us, "f23601102138f87c33025877767ebf76", 2)) return 1;
    puts("PASS: authenticated main presentation and external call boundary");
    return 0;
}
