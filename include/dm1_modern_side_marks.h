#ifndef FIRESTAFF_DM1_MODERN_SIDE_MARKS_H
#define FIRESTAFF_DM1_MODERN_SIDE_MARKS_H

#include <stdint.h>

/* What one column of a wide side view shows. */
typedef struct {
    float depth;  /* Distance of the wall from the camera, in squares. */
    float along;  /* Place on the wall face, 0 at its left edge, 1 at its right. */
    int page;     /* Index of the drawing on that face, or -1. */
} Dm1ModernSideColumn;

/* Add wall fittings and texts (ReDMCSB DUNVIEW.C F0107) to the finished
 * columns first to last - 1 of a side view with 712 x 200 source pixels.
 * Each page holds the drawing at its place on the wall ahead: a palette index,
 * with bit 7 for text, or 255. Indices below 16 are smoothed as stone. The alpha channel holds the material of each
 * pixel, so creatures and items stay in front. A fitting takes the light of
 * the stone around it. Linear may hold the same view as half floats with 4
 * values per pixel. Gain is the linear value of white there. */
void dm1_modern_side_marks_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,const uint8_t (*pages)[224*136],
    const uint8_t (*palette)[3],uint16_t *linear,float gain);

/* The part of the view that a creature or an item can cover, in source pixels,
 * and its distance from the camera in squares. */
typedef struct { float left,right,top,bottom,depth; } Dm1ModernSideThing;

/* Note how far away the creature or item in each pixel is, in sixteenths of a
 * square, or 0 where there is none. Out has one value per pixel of the view.
 * The alpha channel must still hold the materials. Call it before the doors. */
void dm1_modern_side_things_note(uint8_t *out,const uint8_t *rgba,int scale,
    int first,int last,const Dm1ModernSideThing *things,int count);
/* The same distances for a page of source pixels that starts at left and top.
 * A pixel that things cover at least half of holds the nearest, or else 0. */
void dm1_modern_side_things_page(float *page,int pageWidth,int pageHeight,
    const uint8_t *things,int scale,int left,int top);

/* How a door stands. Closed is 0.25 for each quarter, or 1. */
typedef struct { float closed; uint8_t vertical,seeThrough,button,beams; } Dm1ModernSideDoor;

/* The door ornament with the crossed beams, as F0109 counts them. */
enum { DM1_MODERN_DOOR_BEAMS=3 };

/* The crossed beams of a wooden door, two lines below the place of its 96 x 88
 * panel: 1 for the two level ones, 2 and 3 for the rising and the falling one
 * behind it. */
static inline unsigned dm1_modern_door_beam(float x,float y)
{
    if(x<2.0f || x>=94.0f || y<10.0f || y>=80.0f)return 0u;
    if(y<21.0f || y>=69.0f)return 1u;
    y-=21.0f;
    if(x>=73.5f-1.45f*y && x<94.0f-1.51f*y)return 2u;
    return x>=5.0f+1.47f*y && x<20.5f+1.51f*y?3u:0u;
}

/* The place of the button bitmap (F0110) in the page of its door. */
enum { DM1_MODERN_BUTTON_X=124, DM1_MODERN_BUTTON_W=8, DM1_MODERN_BUTTON_H=9 };

/* Paint door panels (F0111) in the same way. Along runs over the door square,
 * and each page holds a panel as 88 rows of 96 pixels. Solid panels cover the
 * leaf that is already drawn. A grate or a hole lets the view behind through.
 * A button goes on the right jamb, whether the door is open or not. Things
 * may hold the noted distances. The bars then cover what stands behind them.
 * A doorway without a panel gets only the stone above it. */
enum { DM1_SIDE_DOORWAY=-2 };
void dm1_modern_side_doors_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,const Dm1ModernSideDoor *doors,
    const uint8_t (*pages)[224*136],const uint8_t (*palette)[3],
    uint16_t *linear,float gain,const uint8_t *things);

/* The squares with a floor ornament. Page is an index, or -1. Side 0 is the
 * lane of the party and forward 0 its own square. */
/* The distance of the wall ahead in the side bands, in squares. */
#define DM1_SIDE_WALL_DEPTH 1.8125f
enum { DM1_SIDE_FLOOR_AHEAD=8, DM1_SIDE_FLOOR_LANES=12 };
typedef struct {
    int8_t page[DM1_SIDE_FLOOR_AHEAD][2*DM1_SIDE_FLOOR_LANES+1];
    float center,focal,back; /* The camera: middle column, focal length and
                              * squares behind the party. */
} Dm1ModernSideFloor;

/* Add floor ornaments (F0108) in the same way, up to the wall that columns
 * give. Each page holds the ornament as it lies on the square ahead. */
void dm1_modern_side_floor_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,const Dm1ModernSideFloor *floor,
    const uint8_t (*pages)[224*136],const uint8_t (*palette)[3],
    uint16_t *linear,float gain);

/* Draw teleporter fields (F0113) into columns first to last - 1. Columns
 * hold the place where each ray enters the field. Page -1 has none. Things may
 * hold the noted distances. What stands nearer than the field hides it. */
void dm1_modern_side_field_draw(uint8_t *rgba,int scale,int first,int last,
    const Dm1ModernSideColumn *columns,float seconds,const uint8_t *things);

/* Write one color of the 8-bit view into the half float view. */
void dm1_modern_side_linear(uint16_t *out,const uint8_t *rgba,float gain);

#endif
