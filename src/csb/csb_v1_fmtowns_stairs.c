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

/* ReDMCSB DUNVIEW.C:7983-8090 and COORD.C F0635. Keep the live
 * renderer and saved-view parity probe on the same native placement rules. */
int csb_v1_fmtowns_floor_pit_origin(const uint8_t *layout, size_t size,
    int wall_set, int graphic_index, int zone_index, int bitmap_width,
    int bitmap_height, int *out_x, int *out_y)
{
    if ((zone_index == 716 && graphic_index == 94) ||
        (zone_index == 717 && graphic_index == 93)) {
        return csb_v1_media720_f0635_object_origin(
            layout, size,
            zone_index, bitmap_width, bitmap_height, 0, 0, out_x, out_y);
    }
    if ((zone_index == 702 && graphic_index == 104) ||
        (zone_index == 703 && graphic_index == 103) ||
        (zone_index == 707 && graphic_index == 99) ||
        (zone_index == 708 && graphic_index == 98)) {
        return csb_v1_media720_f0635_object_origin(
            layout, size,
            zone_index, bitmap_width, bitmap_height, 0, 0, out_x, out_y);
    }
    if ((zone_index == 704 && graphic_index == 107) ||
        (zone_index == 709 && graphic_index == 102) ||
        (zone_index == 712 && graphic_index == 97) ||
        (zone_index == 710 && graphic_index == 101) ||
        (zone_index == 711 && graphic_index == 100) ||
        (zone_index == 713 && graphic_index == 96) ||
        (zone_index == 714 && graphic_index == 95)) {
        return csb_v1_media720_f0635_object_origin(
            layout, size,
            zone_index, bitmap_width, bitmap_height, 0, 0, out_x, out_y);
    }
    if (zone_index == 811 || zone_index == 812 ||
        zone_index == 824 || zone_index == 825) {
        int down = zone_index >= 824;
        if (wall_set < 0 || wall_set >= 4 ||
            graphic_index != 108 + wall_set * 40 + (down ? 13 : 6)) return 0;
        return csb_v1_media720_f0635_stairs_front_d12_origin(
            layout, size,
            0, zone_index, bitmap_width, bitmap_height, out_x, out_y);
    }
    if ((zone_index >= 805 && zone_index <= 810) ||
        (zone_index >= 818 && zone_index <= 823)) {
        static const int offsets[6] = { 2, 3, 2, 4, 5, 4 };
        int down = zone_index >= 818;
        int lane = zone_index - (down ? 818 : 805);
        if (wall_set < 0 || wall_set >= 4 ||
            graphic_index != 108 + wall_set * 40 + (down ? 7 : 0) +
                offsets[lane]) return 0;
        return csb_v1_media720_f0635_stairs_front_d12_origin(
            layout, size,
            0, zone_index, bitmap_width, bitmap_height, out_x, out_y);
    }
    /* F0116..F0118 use C802..C804/C815..C817 for the visible
     * D3 front stairs, alongside F0676/F0677's C800/C801 and C813/C814. */
    if ((zone_index >= 800 && zone_index <= 804) ||
        (zone_index >= 813 && zone_index <= 817)) {
        int expected;
        if (wall_set < 0 || wall_set >= 4) return 0;
        expected = 108 + wall_set * 40 + (zone_index < 813 ? 0 : 7) +
            (zone_index == 803 || zone_index == 816 ? 1 : 0);
        if (graphic_index != expected) return 0;
        return csb_v1_media720_f0635_stairs_front_d3_origin(
            layout, size,
            0, zone_index, bitmap_width, bitmap_height, out_x, out_y);
    }
    /* F0119/F0120, F0122/F0123 and F0125/F0126 draw C14..C17
     * side stairs at C826..C833 through F0104/F0105 and F0635. */
    if (zone_index >= 826 && zone_index <= 833) {
        if (wall_set < 0 || wall_set >= 4) return 0;
        return csb_v1_fmtowns_stairs_side_origin(layout,
            size, wall_set,
            graphic_index, zone_index, bitmap_width, bitmap_height, out_x, out_y);
    }
    /* F0104/F0635 use the same boot-owned C696 as F0108. Avoid copying
     * the complete graphics data record for every visible pit each frame. */
    return csb_v1_fmtowns_media720_floorpit_layout_origin(
        layout, size,
        graphic_index, zone_index, bitmap_width, bitmap_height, out_x, out_y);
}
