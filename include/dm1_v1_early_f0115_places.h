#ifndef DM1_V1_EARLY_F0115_PLACES_H
#define DM1_V1_EARLY_F0115_PLACES_H

#include <stddef.h>
#include <stdint.h>

/* Creatures, projectiles and explosions of DUNVIEW.C F0115 on Atari ST and
 * Amiga 2.x (MEDIA009). Graphic 558 holds the places and sizes. Widths count
 * words of two pixels, D2 is 20/32 and D3 is 16/32, and F0129 rounds its steps
 * in another way than on PC 3.4. Rows are the PC 3.4 rows of
 * dm1_v1_f0115_creature_row_pc34. */
typedef struct DM1_EarlyPlace {
    int left, top;      /* viewport position, before clipping */
    int width, height;  /* drawn size in pixels */
    int sourceWidth, sourceHeight;
    int scale;          /* in 32nds; 32 is the bitmap itself */
    int scaleIndex;     /* G0215, projectiles only */
} DM1_EarlyPlace;

enum { DM1_EARLY_POSE_FRONT, DM1_EARLY_POSE_SIDE, DM1_EARLY_POSE_ATTACK };

/* Each returns 1 when the picture has a place in this square. */
int dm1_v1_early_creature_place(const uint8_t *c558, size_t size, int type,
    int pose, int row, int viewCell, int shiftX, int shiftY, DM1_EarlyPlace *out);
int dm1_v1_early_projectile_place(const uint8_t *c558, size_t size, int aspect,
    int row, int viewCell, int energy, DM1_EarlyPlace *out);
int dm1_v1_early_explosion_place(int relForward, int relSide, int viewCell,
    int type, int attack, DM1_EarlyPlace *out);

/* F0129: out holds width * height indexed pixels. */
int dm1_v1_early_shrink(const uint8_t *source, int stride, int sourceWidth,
    int sourceHeight, uint8_t *out, int width, int height,
    const uint8_t palette[16]);

#endif
