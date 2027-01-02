#ifndef FIRESTAFF_DM2_MODERN_SCENE_H
#define FIRESTAFF_DM2_MODERN_SCENE_H

#include <stdint.h>

/* One DM2 dungeon view for the Modern renderer. Distances are in squares.
 * The party stands at the origin and looks along +Z; X points right. */

enum {
    DM2_SCENE_AHEAD = 6,  /* squares 0..5 in front of the party */
    DM2_SCENE_BEHIND = 2, /* rows behind it, for light and near walls */
    DM2_SCENE_ROWS = DM2_SCENE_AHEAD + DM2_SCENE_BEHIND,
    DM2_SCENE_ASIDE = 10, /* enough for the side views at 32:9 */
    DM2_SCENE_COLUMNS = 2 * DM2_SCENE_ASIDE + 1,
    DM2_SCENE_QUAD_MAX = 640,
    DM2_SCENE_BLOB_MAX = 48,
    DM2_SCENE_LAMP_MAX = 8,
    DM2_SCENE_NICHE_MAX = 24,
    DM2_SCENE_FIXTURE_MAX = 96,
    DM2_SCENE_BODY_MAX = 160,
    DM2_SCENE_SHADE_MAX = 32
};

/* The pinhole that fits DM2's own wall pictures. The eye is EYE squares
 * behind the party and FOCAL is in source pixels of the 224x136 view. */
#define DM2_SCENE_EYE 1.3125f
#define DM2_SCENE_FOCAL 290.0f
#define DM2_SCENE_CENTER_X 112.0f
#define DM2_SCENE_HORIZON 38.5f
/* The part of the picture plane beside the view, in source pixels. A 32:9
 * window shows 196 beyond each edge of the 320x200 page. */
#define DM2_SCENE_SIDE 196.0f
#define DM2_SCENE_ROOF 0.1965f
#define DM2_SCENE_GROUND 0.518f

/* Bits of an open square. */
enum { DM2_SCENE_SOLID = 0, DM2_SCENE_OPEN = 1, DM2_SCENE_PIT = 2,
       DM2_SCENE_HOLE = 4, /* a pit in the floor above */
       DM2_SCENE_STAIRS = 8, DM2_SCENE_STAIRS_UP = 16,
       /* Two bits: the side with the entrance, seen from the party.
        * 0 is far, 1 right, 2 near and 3 left. */
       DM2_SCENE_ENTRANCE_SHIFT = 5 };

/* How a picture lies in its square. FACING turns to the eye. The others are
 * painted for an eye `aside` squares to the right of the party's, on the side
 * wall at x = `plane` or on the floor. */
enum { DM2_QUAD_FACING = 0, DM2_QUAD_WALL, DM2_QUAD_FLOOR };

enum { DM2_SCENE_EXPECTED_MAX = 6 };

typedef struct DM2_ModernQuad {
    float x, y, w, h;     /* place in the 224x136 view */
    float z;              /* depth in front of the party, for hiding */
    float order;          /* far to near drawing order */
    int flip;             /* bit 0 columns, bit 1 rows */
    uint64_t key;         /* identity of the texture */
    const uint8_t *rgba;  /* straight alpha */
    int texture_w, texture_h;
    float part[4];        /* left, top, width and height of the part that is
                             shown, from 0 to 1; all 0 is the whole picture */
    float relight;        /* 0 keeps the painted colors */
    int sky;              /* so far away that it only turns with the party;
                             2 is a reflection beside another one */
    float thick;          /* depth of the solid behind the picture */
    float dim;            /* the share of its light that it lacks */
    int lies;             /* DM2_QUAD_FACING, _WALL or _FLOOR */
    float aside, plane;
    int effect;           /* 0 the picture, 1 flames, 2 water, 3 blood, 4 a ball
                             of fire, 5 of cold and 6 of green light, 7 a
                             pale shine, 8 the rim of a gate, 9 a whirlwind,
                             10 living fire and 11 the same from behind,
                             12 a puff of smoke, 13 smoke, 14 fire or 15
                             lightning all around the party, 16 lightning
                             between two hands; far away 17 clouds, 18 the
                             edge of the forest or the castle wall, 19 a tower,
                             20 the castle and 21 a bolt of lightning; 22 the
                             lightning in the ring of the reactor and 23 the
                             green gate at the end of the void; 24 the night
                             outside a window and 25 a picture of the
                             land behind a gateway with rain over it; 26 to
                             28 the earth that the tusk plant throws up; with
                             sixteen colors 29 living fire, 30 its face and 31
                             its blow, and 32 to 35 a star that goes out */
    float tone[4];        /* 12 to 16: its color and how dense it is. 17 to 20:
                             its mean color, and 0 in the forest, 1 at the
                             castle, 2 at the graves. 21: which bolt. 25:
                             how the rain slants and how dense it is */
    float dark[3], bright[3]; /* 17 to 21: the ends of its colors */
    float cover;          /* 17: 0 to 3, how stormy it is */
} DM2_ModernQuad;

/* An alcove in the wall of an open square. Side 0 is the far wall, 1 the
 * right, 2 the near and 3 the left. */
typedef struct DM2_ModernNiche {
    int8_t row, column, side;
    int8_t kind;          /* 0 has dressed stone inside, 1 raw rock, 2 is a round hole,
                           * 3 dressed stone under an arch */
    float half, low, high; /* half of the width, sill and lintel */
    float across;         /* how far its middle is to the right on the wall */
} DM2_ModernNiche;

/* A still object that is built as geometry. The type is its number in the
 * GDAT category CREATURES, where DM2 keeps pillars and furniture. On a wall
 * it is the number in the category WALL_GFX. */
/* The board of a wall text, among the types of wall fixtures. */
#define DM2_MODERN_BOARD 0x200

typedef struct DM2_ModernFixture {
    int type;
    int heading;          /* map direction, 0 north to 3 west; on a wall 1
                             for the mirror image */
    float x, z;           /* middle of its foot, or of the wall */
    int wall;             /* 0 stands free, 1 on a wall across the way, 2 on
                             the right side of the way, 3 on the left */
    float out;            /* how far rock or leaves stand out from the wall */
    int state;            /* on a wall, 0 for its first picture: a lever that is
                             up, a cold torch or hearth, open curtains */
    int figure;           /* 1 when a sculpted body stands for its main part */
} DM2_ModernFixture;

/* Doors (GDAT category 14) are crafted items whose subtype is their shape:
 * bits 0 to 3 hold the type, 4 to 7 the fitting if that is built, 8 is set
 * when the door is broken, and 9 and 10 name the leaf: 0 for all of it, 1 for
 * the left one and 2 for the right one. */
enum { DM2_MODERN_DOOR_BUTTON = 0x1000 };

static inline int dm2_modern_door_known(int type)
{
    return type >= 0 && type <= 10 && type != 6 && type != 8;
}

static inline int dm2_modern_door_shape(int type, int fitting, int broken, int leaf)
{
    if (!((type == 1 && fitting == 15) || (type == 10 && fitting == 9))) fitting = 0;
    return type | fitting << 4 | (broken != 0) << 8 | leaf << 9;
}

/* A jointed creature or a loose item. */
typedef struct DM2_ModernBody {
    int kind;             /* 0 creature, 1 item, 2 crafted item */
    int model;            /* creature: number of its files */
    int item, subtype, graphic; /* item: DM1's type, subtype and graphic */
    float x, y, z;        /* place of its foot; y is up from the eye */
    float turn;           /* radians, 0 looks away from the party */
    float lean;           /* radians that its top leans away from its way */
    float size;           /* 1 is the size of the DM1 graphic */
    float width;          /* item: source pixels of its width one square
                             ahead, negative for the mirrored model.
                             creature: negative for the mirrored model */
    float part;           /* crafted item: its size, 1 or 0 is that of its picture
                             one square ahead. creature: how long it is along
                             its way, 1 or 0 as modeled */
    float tint[3];        /* 1 keeps the colors of the model; a flask takes
                             it as the linear color of its drink */
    float phase, attack;  /* walk in radians, blow from 0 to 1 */
    float tall;           /* creature: its height, 1 or 0 as modeled */
    float gone;           /* creature: 1 has not appeared yet, 0 is whole */
    float band[3];        /* item: a yellow strap, where along its length from 0 to
                             1, half its width or 0 for none, and its slant */
    float asleep;         /* creature: 1 when what glows on it is out */
} DM2_ModernBody;

/* Returns zero for a type that keeps its picture. */
int dm2_modern_fixture_known(int type);
/* 1 for a wall picture that is built, 2 for one that keeps its picture within
 * built parts, 0 for a picture alone. */
int dm2_modern_wall_fixture_known(int type);

typedef struct DM2_ModernScene {
    int width, height;    /* output pixels */
    float frame[4];       /* left, top, width and height of the picture in
                             source pixels; all 0 is the 224x136 view */
    float reach;          /* source pixels from the middle column that some
                             frame of this scene shows; 0 is the view */
    float gap[2];         /* columns from gap[0] to gap[1] are not needed */
    int party_x, party_y, direction;
    uint8_t cells[DM2_SCENE_ROWS][DM2_SCENE_COLUMNS];
    DM2_ModernNiche niches[DM2_SCENE_NICHE_MAX];
    int niche_count;
    DM2_ModernFixture fixtures[DM2_SCENE_FIXTURE_MAX];
    int fixture_count;
    DM2_ModernBody bodies[DM2_SCENE_BODY_MAX];
    int body_count;
    int style;            /* 0 masonry, 1 cave, 2 grass and hedges */
    int sixteen;          /* 1 for the editions with sixteen colors, Amiga and
                             FM Towns, which draw some things differently */
    int towns;            /* 1 for the FM Towns edition */
    int hollow;           /* the last level: no stone, only glowing clouds */
    uint32_t land[DM2_SCENE_ROWS]; /* its squares with clouds, a bit a column */
    int sky;              /* open air: no ceiling */
    float top;            /* height of the wall tops, up to the roof */
    float day;            /* light of the sky, 1 at noon */
    float wall[3], floor[3], ceiling[3]; /* linear tint of the stone */
    float light;          /* 1 is a fresh torch */
    float fog[3];         /* linear color of the distance */
    float mist;           /* 1 where thick mist lies on the ground */
    float mist_shown[3];  /* its color on the screen */
    uint32_t generation;  /* counts the recorded frames */
    /* On its way the party is not in the middle of its square yet: how far
     * right and ahead it is, and how far it has turned right, in radians.
     * `start` is where that began. All 0 once it has arrived. */
    float camera[3], start[3];
    /* Files of creatures near the party, seen or not, nearest first, then 0. */
    int expected[DM2_SCENE_EXPECTED_MAX];
    int hurry;            /* 1 draws two thirds of the pixels, on a slow card */
    int wait;             /* 1 reads the maps of items before it draws them,
                           * for captures. Else they come when they are read */
    int rain;             /* strength from 1 to 4, or 0 */
    float slant;          /* the wind pushes it right, or left below zero */
    float seconds;        /* clock of flames, water and creatures */
    DM2_ModernQuad quads[DM2_SCENE_QUAD_MAX]; /* far to near */
    int quad_count;
    float blobs[DM2_SCENE_BLOB_MAX][4]; /* x, z, radius, strength */
    int blob_count;
    /* The same for creatures. They move, so these are drawn on the finished
     * stone, which can then be kept. */
    float shades[DM2_SCENE_SHADE_MAX][4];
    int shade_count;
    /* Fires and spells that light the stone near them. */
    float lamps[DM2_SCENE_LAMP_MAX][4];     /* x, y, z, strength */
    float lamp_tones[DM2_SCENE_LAMP_MAX][3];
    int lamp_count;
} DM2_ModernScene;

/* The camera after `done`, 0 to 1, of a step of `side` squares right and
 * `ahead` squares forward, or of `turn` quarters to the right. */
static inline void dm2_modern_glide_pose(int side, int ahead, int turn, float done,
    DM2_ModernScene *from, DM2_ModernScene *to)
{
    const float whole[3] = { (float)side, (float)ahead, (float)turn * 1.57079633f };
    /* The square ahead has all that the way there shows. To the side and
     * round the corner each view knows only its own half. */
    const float share = side || turn ? 0.5f : 0.0f;
    for (int i = 0; i < 3; ++i) {
        /* Seen from the old square, and from the new one. A step is along
         * the direction that both share. */
        from->camera[i] = whole[i] * done;
        from->start[i] = whole[i] * share;
        to->camera[i] = whole[i] * (done - 1.0f);
        to->start[i] = whole[i] * (share - 1.0f);
    }
}


/* Writes width x height RGBA8, top row first. Returns zero on failure. */
typedef int (*DM2_ModernRender)(const DM2_ModernScene *scene, uint8_t *rgba,
                                int stride);

/* Whether the renderer has a model for a body. */
typedef int (*DM2_ModernBodyKnown)(const DM2_ModernBody *body);

int dm2_modern_gl_render(const DM2_ModernScene *scene, uint8_t *rgba,
                         int stride);
void dm2_modern_gl_close(void);

#endif
