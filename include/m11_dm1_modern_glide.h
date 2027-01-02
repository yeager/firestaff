#ifndef FIRESTAFF_M11_DM1_MODERN_GLIDE_H
#define FIRESTAFF_M11_DM1_MODERN_GLIDE_H

#include "m11_game_view.h"

#include <stdint.h>

/* A step or a turn of the party shows as a short glide in DM1 Modern. The
 * rules have moved the party at once, as in the original (CLIKMENU.C F0365
 * and F0366). Only the picture is late.
 *
 * The view of DM1 Modern is drawn for one place: pages and masks of the
 * original decide what each pixel shows. So the glide draws no new view. It
 * keeps the finished pictures of both squares and lays them on the walls,
 * floor and ceiling of the map, seen from a camera on its way. */

/* Coordinates of a mesh are source pixels of the dungeon view, whose own
 * 224x136 pixels start at 0,0. The side pictures go from -196 to 516 and from
 * -33 to 167. */
typedef struct M11_Dm1GlideVertex {
    float x, y, u, v, alpha;
    float light; /* The torch came nearer (over 1) or went away since. */
} M11_Dm1GlideVertex;
enum { M11_DM1_GLIDE_LEFT = -196, M11_DM1_GLIDE_RIGHT = 516,
       M11_DM1_GLIDE_TOP = -33, M11_DM1_GLIDE_BOTTOM = 167,
       M11_DM1_GLIDE_GRID = 32 };
/* The picture a quad takes its color from: the square left or the new one,
 * and the view, the side picture or the things cut out of it. */
enum { M11_DM1_GLIDE_OLD_VIEW, M11_DM1_GLIDE_OLD_SIDE,
       M11_DM1_GLIDE_NEW_VIEW, M11_DM1_GLIDE_NEW_SIDE,
       M11_DM1_GLIDE_OLD_THINGS, M11_DM1_GLIDE_NEW_THINGS, M11_DM1_GLIDE_LISTS };

typedef struct M11_Dm1GlideList { M11_Dm1GlideVertex *vertex; int quads, capacity; } M11_Dm1GlideList;
typedef struct M11_Dm1GlideMesh { M11_Dm1GlideList list[M11_DM1_GLIDE_LISTS]; } M11_Dm1GlideMesh;

/* Creatures and objects stand before the stone. For each source pixel of a side
 * picture, how far away the nearest one is, in sixteenths of a square from the
 * eye, or 0. The parts are two pixels wide and high, the farthest first. */
typedef struct M11_Dm1GlidePart { uint8_t depth; int16_t x, y; } M11_Dm1GlidePart;
typedef struct M11_Dm1GlideThings {
    uint8_t depth[M11_DM1_GLIDE_BOTTOM - M11_DM1_GLIDE_TOP][M11_DM1_GLIDE_RIGHT - M11_DM1_GLIDE_LEFT];
    /* Pixels that hang together have the same number from 1 up. Whether the
     * left or right end of the picture cuts such a thing off. */
    uint8_t one[M11_DM1_GLIDE_BOTTOM - M11_DM1_GLIDE_TOP][M11_DM1_GLIDE_RIGHT - M11_DM1_GLIDE_LEFT];
    uint8_t cut[256];
    M11_Dm1GlidePart *part;
    int parts, capacity;
} M11_Dm1GlideThings;
/* Read them from a side picture of 712 x 200 times `scale` with one such
 * distance for each pixel. Returns the number of parts. */
int M11_Dm1ModernGlide_ReadThings(M11_Dm1GlideThings *things, const uint8_t *depth, int scale);

/* Squares of the map by row and column: how a ray meets them. */
enum { M11_DM1_GLIDE_OPEN, M11_DM1_GLIDE_SOLID,
       M11_DM1_GLIDE_DOOR_X, /* a closed door that runs east and west */
       M11_DM1_GLIDE_DOOR_Z  /* a closed door that runs north and south */ };
typedef struct M11_Dm1GlidePlace { int x, y, direction; } M11_Dm1GlidePlace;
typedef struct M11_Dm1GlideWay {
    const uint8_t (*square)[M11_DM1_GLIDE_GRID]; /* [y][x] */
    M11_Dm1GlidePlace from, to;
    float done;       /* 0 in the old square, 1 in the new */
    int old_side, new_side; /* The side pictures exist. */
    const M11_Dm1GlideThings *old_things, *new_things; /* or NULL */
    /* The part of the screen to fill besides the view, as 0 to 196 pixels
     * on each side of the 320 pixel page. */
    int bands;
} M11_Dm1GlideWay;

/* Lay both pictures on the map. Returns 0 if out of memory. */
int M11_Dm1ModernGlide_Build(const M11_Dm1GlideWay *way, M11_Dm1GlideMesh *mesh);
void M11_Dm1ModernGlide_FreeMesh(M11_Dm1GlideMesh *mesh);

/* How well the computer keeps up. The pictures on the way cost little here, so
 * a late one is mostly the work of another program, or of the graphics card
 * with the new view. The way then waits a little for it. Only when most
 * pictures are late, in two glides in a row, can the computer not keep up. */
typedef struct M11_Dm1GlidePace { int pictures, late, waited, poor; } M11_Dm1GlidePace;
/* So much time went since the last picture. Returns how much of it, in
 * milliseconds, is not taken from the way. */
int M11_Dm1GlidePace_Picture(M11_Dm1GlidePace *pace, int milliseconds);
/* The glide is over. Returns 1 when still views are better for a while. */
int M11_Dm1GlidePace_End(M11_Dm1GlidePace *pace);

/* Host time in milliseconds. 0 gives still views, as in scripts and tests. */
void M11_Dm1ModernGlide_SetClock(uint64_t milliseconds);
/* Call Begin before the frame of a game view is drawn and End just before it
 * is shown. Stop forgets the pictures, as any other page does. */
void M11_Dm1ModernGlide_Begin(const M11_GameViewState *view);
void M11_Dm1ModernGlide_End(const M11_GameViewState *view);
void M11_Dm1ModernGlide_Stop(void);
int M11_Dm1ModernGlide_Gliding(void);
/* Whether a frame that only a game tick asks for can wait until the glide has
 * ended: the party stands where the glide leads, with no page or dialog up. */
int M11_Dm1ModernGlide_KeepsFrame(const M11_GameViewState *view);
/* Show the next step of the glide from the same pictures. Returns 0 when the
 * whole frame must be drawn again, as at the end. */
int M11_Dm1ModernGlide_Again(void);
/* The same for tests and captures, so many milliseconds after the start. */
int M11_Dm1ModernGlide_TestAt(int milliseconds);
/* Whether this frame should draw the side picture though the display has no
 * room for it. */
int M11_Dm1ModernGlide_WantsSide(void);
/* The side picture of this square is ready. `depth` tells the things in it as
 * ReadThings wants them, or is NULL. `revision` changes with the picture. */
void M11_Dm1ModernGlide_SideReady(const uint8_t *rgba, const uint8_t *depth, int scale,
                                  uint64_t revision);

#endif
