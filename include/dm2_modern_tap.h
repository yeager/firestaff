#ifndef FIRESTAFF_DM2_MODERN_TAP_H
#define FIRESTAFF_DM2_MODERN_TAP_H

#include <stdint.h>

/* The list of pictures that the DM2 V1 renderer placed in the dungeon view
 * of its last frame, in draw order. Modern mode puts them at the depth of
 * their square instead of guessing where objects belong. Nothing is stored
 * unless the tap is armed, and it never changes a V1 pixel. */

enum { DM2_MODERN_VIEW_W = 224, DM2_MODERN_VIEW_H = 136,
       DM2_MODERN_PICTURE_MAX = 192, DM2_MODERN_SIDE_MAX = 4 };

typedef enum DM2_ModernPictureKind {
    DM2_MODERN_OTHER = 0, /* weather and the like: no square */
    DM2_MODERN_ENVIRONMENT, /* sky and landscape behind the walls */
    DM2_MODERN_PLANE,     /* floor and ceiling */
    DM2_MODERN_WALL,
    DM2_MODERN_ORNAMENT,  /* on the wall of its square */
    DM2_MODERN_ALCOVE,    /* a niche in the wall of its square */
    DM2_MODERN_DOOR_FRAME,
    DM2_MODERN_DOOR,
    DM2_MODERN_FLOOR,     /* plates, moss and outdoor tiles */
    DM2_MODERN_PIT,
    DM2_MODERN_PIT_ROOF,
    DM2_MODERN_STAIRS,
    DM2_MODERN_ITEM,
    DM2_MODERN_CREATURE,
    DM2_MODERN_MISSILE,
    DM2_MODERN_TELEPORTER /* a marker without pixels */
} DM2_ModernPictureKind;

typedef struct DM2_ModernPicture {
    uint8_t kind;
    int8_t forward, side; /* square relative to the party */
    uint8_t flip;         /* bit 0 mirrors columns, bit 1 rows */
    uint8_t index;        /* WALL_GFX number of an alcove */
    /* The GDAT image, when the source names one. 15 is CREATURES and 16 to
     * 21 are the item categories. */
    uint8_t category, type, field;
    uint8_t heading;      /* creature: 0 away from the party, 1 right,
                             2 towards it, 3 left */
    uint8_t spot;         /* creature: cell of its 5x5 grid, 255 unknown */
    uint8_t command;      /* creature: CCM command of its AI slot */
    uint16_t object;      /* creature: record handle */
    int16_t x, y, w, h;   /* place in the 224x136 view */
    int16_t source_w, source_h;
    int16_t key;          /* transparent index, or -1 */
    uint8_t map[256];     /* source index to screen palette index */
    uint32_t hash;        /* identity of pixels and map */
    uint8_t *pixels;      /* source_w * source_h, owned by the list */
} DM2_ModernPicture;

typedef struct DM2_ModernPictures {
    uint32_t generation;
    int complete; /* the frame ended and no picture was left out */
    int map, x, y, direction, outdoor, moving;
    int graphicsset;
    int rain;      /* strength from 1 to 4, or 0 */
    int rain_turn; /* quarter turns from the party's way to the wind's */
    /* The finished view, before the interface is drawn over it. */
    uint8_t view[DM2_MODERN_VIEW_W * DM2_MODERN_VIEW_H];
    int count;
    DM2_ModernPicture pictures[DM2_MODERN_PICTURE_MAX];
} DM2_ModernPictures;

/* The host has a renderer for the 3D view. Without one, a launch in Modern
 * mode falls back to the enlarged Original view. */
void dm2_modern_set_available(int available);
int dm2_modern_available(void);

/* Disarming frees the list. */
void dm2_modern_tap_arm(int armed);
int dm2_modern_tap_armed(void);
/* NULL while disarmed or before the first complete frame. */
const DM2_ModernPictures *dm2_modern_tap_pictures(void);

/* The side views of a wide window show squares that the V1 view leaves out.
 * With `squares` set, the runtime first draws the view of a party that many
 * squares to each side, into a page that nobody sees, and the pictures of
 * each such view get a list of their own. Negative numbers are to the left. */
void dm2_modern_tap_set_sides(int squares);
const DM2_ModernPictures *dm2_modern_tap_pictures_beside(int aside);
/* For the runtime: starts a frame and returns the number of squares, and
 * selects the list for the next view. */
int dm2_modern_tap_sides(void);
int dm2_modern_tap_beside(int aside);

#endif
