#ifndef FIRESTAFF_DM1_MODERN_ENTRANCE_H
#define FIRESTAFF_DM1_MODERN_ENTRANCE_H

#include <stdint.h>

/* The entrance of Modern: the original page with the two doors, painted again
 * as stone, metal and leaves with relief. Every shape is read from the page of
 * the player's own game files (GRAPHICS.DAT items 2, 3 and 4), so nothing here
 * holds original art, and all buttons stay where they are. Behind the doors
 * lies the corridor of ENTRANCE.C F0797, drawn in the stone and light of the
 * Modern dungeon. Original mode must not call this. */

enum { DM1_ENTRANCE_W=320, DM1_ENTRANCE_H=200, DM1_ENTRANCE_VIEW_W=224 };

typedef struct Dm1ModernEntrance {
    int scale,ready;
    uint8_t closed[320*200],screen[320*200],palette[256][3];
    uint8_t *shut,*open; /* Painted pages, each 320*scale x 200*scale RGBA. */
} Dm1ModernEntrance;

/* Where the doors stand on a page, in pixels of the original. The left door
 * shows its columns from moved on, and the right door has gone moved columns
 * to the right. Left and right start at column 0 and column seam. */
typedef struct Dm1ModernEntranceDoors { int top,height,seam,right,moved; } Dm1ModernEntranceDoors;

/* Paint the page. Closed is the complete page with closed doors, screen the
 * page without doors (item 4). Both are 320 x 200 indexes. Pictures are kept
 * until one of the pages, the palette or the scale changes. Brightness is 256
 * for the full picture, less during a fade. Scale is 2 to 16. Returns zero
 * without drawing when memory runs out. */
int dm1_modern_entrance_draw(Dm1ModernEntrance *entrance,const uint8_t *closed,
    const uint8_t *screen,const uint8_t palette[256][3],
    const Dm1ModernEntranceDoors *doors,int brightness,int scale,uint8_t *rgba);

/* Draw a title picture with smooth edges instead of steps, 1280 x 800 RGBA.
 * It reads the page alone, so it suits every frame of an animation. */
enum { DM1_TITLE_SCALE=4 };
void dm1_modern_title_draw(const uint8_t *indexed,const uint8_t palette[256][3],uint8_t *rgba);

/* The same for a film whose shades are speckles, as the ending of the PC game
 * (ANIM END). The speckles become even shades, and the edges stay. */
void dm1_modern_film_draw(const uint8_t *indexed,const uint8_t palette[256][3],uint8_t *rgba);

void dm1_modern_entrance_free(Dm1ModernEntrance *entrance);

#endif
