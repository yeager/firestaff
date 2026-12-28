#ifndef FIRESTAFF_CSB_V22_SOURCE_HORIZONTAL_H
#define FIRESTAFF_CSB_V22_SOURCE_HORIZONTAL_H

/* ReDMCSB DUNVIEW.C F0128:8357,8409-8410,8574-8575 selects the
 * flipped F31 floor and ceiling together. STARTUP2.C:999-1000 binds
 * their negative bitmap indices to M650 and M651 respectively. */
static inline int csb_v22_source_horizontal_flip(int map_x, int map_y,
                                                 int direction)
{
    return ((unsigned)map_x + (unsigned)map_y + (unsigned)direction) & 1u;
}

#endif
