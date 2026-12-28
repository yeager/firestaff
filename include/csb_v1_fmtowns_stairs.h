#ifndef FIRESTAFF_CSB_V1_FMTOWNS_STAIRS_H
#define FIRESTAFF_CSB_V1_FMTOWNS_STAIRS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ReDMCSB DEFS.H MEDIA720: M645 begins the 18 F31 stair images inside each
 * 40-image wall-set bank (M647). */
int csb_v1_fmtowns_stairs_graphic_index(int wall_set,
                                       int requested_graphic_index,
                                       unsigned int *out_graphic_index);

/* F31 C826..C833 use the active wall set's C14..C17 side stair images. */
int csb_v1_fmtowns_stairs_side_origin(const uint8_t *layout, size_t size,
                                     int wall_set, int graphic, int zone,
                                     int width, int height, int *x, int *y);

/* Shared F31 F0104/F0105/F0108 placement for stairs, pits and doors.
 * The selected map's wall set is supplied by the caller. */
int csb_v1_fmtowns_floor_pit_origin(const uint8_t *layout, size_t size,
    int wall_set, int graphic, int zone, int width, int height, int *x, int *y);

#ifdef __cplusplus
}
#endif

#endif
