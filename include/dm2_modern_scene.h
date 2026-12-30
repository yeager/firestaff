#ifndef FIRESTAFF_DM2_MODERN_SCENE_H
#define FIRESTAFF_DM2_MODERN_SCENE_H

#include <stdint.h>

/* One DM2 dungeon view for the Modern renderer. Distances are in squares.
 * The party stands at the origin and looks along +Z; X points right. */

enum {
    DM2_SCENE_AHEAD = 6,  /* squares 0..5 in front of the party */
    DM2_SCENE_BEHIND = 2, /* rows behind it, for light and near walls */
    DM2_SCENE_ROWS = DM2_SCENE_AHEAD + DM2_SCENE_BEHIND,
    DM2_SCENE_ASIDE = 5,
    DM2_SCENE_COLUMNS = 2 * DM2_SCENE_ASIDE + 1,
    DM2_SCENE_QUAD_MAX = 192,
    DM2_SCENE_BLOB_MAX = 16,
    DM2_SCENE_NICHE_MAX = 12
};

/* The pinhole that fits DM2's own wall pictures. The eye is EYE squares
 * behind the party and FOCAL is in source pixels of the 224x136 view. */
#define DM2_SCENE_EYE 1.3125f
#define DM2_SCENE_FOCAL 290.0f
#define DM2_SCENE_CENTER_X 112.0f
#define DM2_SCENE_HORIZON 38.5f
#define DM2_SCENE_ROOF 0.1965f
#define DM2_SCENE_GROUND 0.518f

/* Bits of an open square. */
enum { DM2_SCENE_SOLID = 0, DM2_SCENE_OPEN = 1, DM2_SCENE_PIT = 2,
       DM2_SCENE_HOLE = 4, /* a pit in the floor above */
       DM2_SCENE_STAIRS = 8, DM2_SCENE_STAIRS_UP = 16,
       /* Two bits: the side with the entrance, seen from the party.
        * 0 is far, 1 right, 2 near and 3 left. */
       DM2_SCENE_ENTRANCE_SHIFT = 5 };

/* A picture facing the eye. */
typedef struct DM2_ModernQuad {
    float x, y, w, h;     /* place in the 224x136 view */
    float z;              /* depth in front of the party, for hiding */
    float order;          /* far to near drawing order */
    int flip;             /* bit 0 columns, bit 1 rows */
    uint64_t key;         /* identity of the texture */
    const uint8_t *rgba;  /* straight alpha */
    int texture_w, texture_h;
    float relight;        /* 0 keeps the painted colors */
    float thick;          /* depth of the solid behind the picture */
} DM2_ModernQuad;

/* An alcove in the wall of an open square. Side 0 is the far wall, 1 the
 * right, 2 the near and 3 the left. */
typedef struct DM2_ModernNiche {
    int8_t row, column, side;
    int8_t kind;          /* 0 has dressed stone inside, 1 raw rock */
    float half, low, high; /* half of the width, sill and lintel */
} DM2_ModernNiche;

typedef struct DM2_ModernScene {
    int width, height;    /* output pixels */
    int party_x, party_y, direction;
    uint8_t cells[DM2_SCENE_ROWS][DM2_SCENE_COLUMNS];
    DM2_ModernNiche niches[DM2_SCENE_NICHE_MAX];
    int niche_count;
    int style;            /* 0 masonry, 1 cave, 2 grass and hedges */
    int sky;              /* open air: no ceiling */
    float top;            /* height of the wall tops, up to the roof */
    float day;            /* light of the sky, 1 at noon */
    float wall[3], floor[3], ceiling[3]; /* linear tint of the stone */
    float light;          /* 1 is a fresh torch */
    float fog[3];         /* linear color of the distance */
    DM2_ModernQuad quads[DM2_SCENE_QUAD_MAX]; /* far to near */
    int quad_count;
    float blobs[DM2_SCENE_BLOB_MAX][4]; /* x, z, radius, strength */
    int blob_count;
} DM2_ModernScene;

/* Writes width x height RGBA8, top row first. Returns zero on failure. */
typedef int (*DM2_ModernRender)(const DM2_ModernScene *scene, uint8_t *rgba,
                                int stride);

int dm2_modern_gl_render(const DM2_ModernScene *scene, uint8_t *rgba,
                         int stride);
void dm2_modern_gl_close(void);

#endif
