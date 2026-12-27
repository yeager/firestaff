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
    return 0;
}
