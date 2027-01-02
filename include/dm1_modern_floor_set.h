#ifndef DM1_MODERN_FLOOR_SET_H
#define DM1_MODERN_FLOOR_SET_H

/* Plates, grates and pits that Modern models in the floor, and the global floor
 * ornament of each. The numbers are those of dm1_modern_floor_set_gl.inc. */
enum { DM1_MODERN_SQUARE_PLATE=1, DM1_MODERN_ROUND_PLATE, DM1_MODERN_TINY_PLATE,
       DM1_MODERN_FIRE_PIT, DM1_MODERN_SQUARE_GRATE, DM1_MODERN_ROUND_GRATE };
static inline int dm1_modern_floor_set(int global)
{
    static const unsigned char kinds[8]={DM1_MODERN_SQUARE_GRATE,DM1_MODERN_SQUARE_PLATE,0,
        DM1_MODERN_ROUND_GRATE,DM1_MODERN_ROUND_PLATE,DM1_MODERN_FIRE_PIT,0,DM1_MODERN_TINY_PLATE};
    return global>=0 && global<8 ? kinds[global] : 0;
}

#endif
