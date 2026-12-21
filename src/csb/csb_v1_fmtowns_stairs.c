#include "csb_v1_fmtowns_stairs.h"
#include "csb_v1_inscription_presentation.h"

enum {
    CSB_V1_FMTOWNS_M645_FIRST_STAIRS = 108,
    CSB_V1_FMTOWNS_M647_WALL_SET_GRAPHIC_COUNT = 40,
    CSB_V1_FMTOWNS_STAIRS_GRAPHIC_COUNT = 18,
    CSB_V1_FMTOWNS_MAX_WALL_SET = 15
};

int csb_v1_fmtowns_stairs_graphic_index(int wall_set,
                                       int requested_graphic_index,
                                       unsigned int *out_graphic_index)
{
    if (out_graphic_index) *out_graphic_index = 0u;
    if (!out_graphic_index || wall_set < 0 ||
        wall_set > CSB_V1_FMTOWNS_MAX_WALL_SET ||
        requested_graphic_index < CSB_V1_FMTOWNS_M645_FIRST_STAIRS ||
        requested_graphic_index >= CSB_V1_FMTOWNS_M645_FIRST_STAIRS +
            CSB_V1_FMTOWNS_STAIRS_GRAPHIC_COUNT) {
        return 0;
    }
    *out_graphic_index = (unsigned int)(wall_set *
        CSB_V1_FMTOWNS_M647_WALL_SET_GRAPHIC_COUNT +
        requested_graphic_index);
    return 1;
}

int csb_v1_fmtowns_stairs_side_origin(const uint8_t *layout, size_t size,
                                     int wall_set, int graphic, int zone,
                                     int width, int height, int *x, int *y)
{
    unsigned int expected;
    int offset;
    /* ReDMCSB DUNVIEW.C:6982,7175,7470-7486,7638-7654,7983-7986,
     * 8087-8090 use C14 for D2 sides, C15/C16 for D1 up/down and
     * C17 for D0 sides. F0104/F0105 resolve each C696 zone via F0635. */
    if (zone < 826 || zone > 833) return 0;
    offset = zone <= 827 ? 14 : zone <= 829 ? 15 : zone <= 831 ? 16 : 17;
    if (!csb_v1_fmtowns_stairs_graphic_index(wall_set, 108 + offset, &expected) ||
        graphic < 0 || (unsigned int)graphic != expected) return 0;
    return csb_v1_media720_f0635_object_origin(layout, size, zone,
        width, height, 0, 0, x, y);
}
