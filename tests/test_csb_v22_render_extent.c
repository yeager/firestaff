#include "csb_v22_render_extent.h"
#include <assert.h>
#include <limits.h>

int main(void)
{
    assert(csb_v22_render_extent_valid(1920, 1080));
    assert(csb_v22_render_extent_valid(3840, 2160));
    assert(csb_v22_render_extent_valid(4096, 4096));
    assert(csb_v22_render_extent_valid(7680, 2160));
    assert(!csb_v22_render_extent_valid(8193, 1080));
    assert(!csb_v22_render_extent_valid(8192, 4096));
    assert(!csb_v22_render_extent_valid(0, 2160));
    assert(!csb_v22_render_extent_valid(INT_MAX, INT_MAX));
    assert(csb_v22_contact_cache_needed(3840, 2160, 2688, 1512));
    assert(csb_v22_contact_cache_needed(3840, 2160, 3072, 1728));
    assert(!csb_v22_contact_cache_needed(3840, 2160, 3073, 1728));
    assert(!csb_v22_contact_cache_needed(3840, 2160, 3264, 1836));
    assert(!csb_v22_contact_cache_needed(2560, 1440, 1280, 720));
    assert(csb_v22_contact_cache_needed(7680, 2160, 5376, 1512));
    assert(!csb_v22_contact_cache_needed(7680, 2160, 7680, 2160));
    assert(!csb_v22_contact_cache_needed(3840, 2160, 3840, 2160));
    assert(!csb_v22_contact_cache_needed(1920, 1080, 1920, 1080));
    assert(!csb_v22_contact_cache_needed(7680, 2160, 0, 1512));
    assert(!csb_v22_contact_cache_needed(7680, 2160, 7681, 1512));
    for (int percent = 50; percent <= 100; ++percent) {
        const int dimensions[] = {1080, 1440, 2160, 3840, 5120, 7680};
        for (unsigned i = 0; i < sizeof(dimensions) / sizeof(dimensions[0]); ++i)
            assert(csb_v22_scaled_dimension(dimensions[i], percent / 100.0f) ==
                   (dimensions[i] * percent + 99) / 100);
    }
    assert(csb_v22_scaled_dimension(1440, 0.60f) == 864);
    assert(csb_v22_scaled_dimension(101, 0.625f) == 64);
    assert(!csb_v22_scaled_dimension(8193, 0.6f));
    assert(!csb_v22_scaled_dimension(1, 0.49f));
    return 0;
}
