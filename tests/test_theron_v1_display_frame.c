#include "theron_v1_display_frame.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static Theron_V1_Viewport viewport, explicit_frame;

int main(void)
{
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    viewport.initialized = explicit_frame.initialized = 1;
    viewport.fb.data = calloc(1, 1);
    explicit_frame.fb.data = calloc(1, 1);
    assert(viewport.fb.data && explicit_frame.fb.data);

    /* Frame 4300's captured HDR/VDR/BXR/BYR, with the reserved bits set
     * to ensure they cannot affect the active dimensions or offsets. */
    vdc.ports.registers[0x0b] = 0xff27;
    vdc.ports.registers[0x0d] = 0xfec7;
    vdc.ports.registers[0x07] = 0xfc00;
    vdc.ports.registers[0x08] = 0xfe00;
    assert(theron_vp_publish_native_display_start(&viewport, &vdc, &vce));
    assert(theron_vp_publish_native_frame(&explicit_frame, &vdc, &vce,
                                          0, 0, 320, 200));
    assert(viewport.fb.w == 320 && viewport.fb.h == 200);
    assert(!memcmp(viewport.fb.data, explicit_frame.fb.data, 320 * 200));
    assert(viewport.host_palette_source_count == explicit_frame.host_palette_source_count);
    assert(!memcmp(viewport.host_palette_source_indices,
                   explicit_frame.host_palette_source_indices,
                   sizeof viewport.host_palette_source_indices));
    unsigned char *previous = viewport.fb.data;
    assert(!theron_vp_publish_native_display_start(&viewport, NULL, &vce));
    assert(viewport.fb.data == previous);
    vdc.ports.registers[0x0b] = 0x0001;
    vdc.ports.registers[0x0d] = 0x0002;
    vdc.ports.registers[0x07] = 0x03fe;
    vdc.ports.registers[0x08] = 0x01ff;
    assert(theron_vp_publish_native_display_start(&viewport, &vdc, &vce));
    assert(theron_vp_publish_native_frame(&explicit_frame, &vdc, &vce,
                                          0x03fe, 0x01ff, 16, 3));
    assert(viewport.fb.w == 16 && viewport.fb.h == 3);
    assert(!memcmp(viewport.fb.data, explicit_frame.fb.data, 48));
    free(viewport.fb.data);
    free(explicit_frame.fb.data);
    return 0;
}
