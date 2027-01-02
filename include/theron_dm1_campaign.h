#ifndef THERON_DM1_CAMPAIGN_H
#define THERON_DM1_CAMPAIGN_H

#include <stddef.h>
#include <stdint.h>

/*
 * Theron's Quest runs on the Dungeon Master engine.  Each of the seven
 * dungeons on the Super CD-ROM is one 256 KB block that holds the game
 * program, a dungeon in Dungeon Master's own record layout and the graphics
 * that dungeon needs.  This module reads such a block in memory and rebuilds
 * the two files the Dungeon Master engine starts from: a PC 3.4 DUNGEON.DAT
 * image and a PC 3.4 GRAPHICS.DAT image.  Nothing is written to disk and no
 * original data is stored in the source.
 */

#define THERON_DM1_DUNGEON_COUNT 7
#define THERON_DM1_GRAPHIC_COUNT 713

typedef enum {
    THERON_DM1_EDITION_NONE = 0,
    THERON_DM1_EDITION_US = 1,
    THERON_DM1_EDITION_JP = 2
} TheronDm1Edition;

typedef struct {
    const uint8_t* userData;   /* Track 02 as 2048-byte user sectors */
    size_t userDataSize;
    TheronDm1Edition edition;
} TheronDm1Disc;

/* Recognise the user data of Track 02.  Returns 1 and fills `disc`, which
 * keeps a borrowed pointer to `userData`. */
int theron_dm1_disc_open(const uint8_t* userData, size_t userDataSize,
                         TheronDm1Disc* disc);

/* Turn a raw 2352-byte-per-sector image (or 2048-byte user data) of Track 02
 * into 2048-byte user data.  The caller frees *outUserData. */
int theron_dm1_user_data_alloc(const uint8_t* image, size_t imageSize,
                               uint8_t** outUserData, size_t* outSize);

/* Build the DUNGEON.DAT image of dungeon 0..6.  The caller frees *outBytes. */
int theron_dm1_build_dungeon(const TheronDm1Disc* disc, int dungeon,
                             uint8_t** outBytes, size_t* outSize);

/* What a thing to eat gives in this dungeon (0 to 6), junk types 29 to 36.
 * 0 when that dungeon has no such food. */
int theron_dm1_food_amount(int dungeon, int junkType);

/* Build the GRAPHICS.DAT image of dungeon 0..6.  The caller frees *outBytes. */
int theron_dm1_build_graphics(const TheronDm1Disc* disc, int dungeon,
                              uint8_t** outBytes, size_t* outSize);

/* Borrowed JP source text. The original TextString offset is a byte offset,
 * and strings end in NUL. The disc must outlive the pool and its strings. */
typedef struct {
    const uint8_t* records;
    const uint8_t* bytes;
    size_t byte_count;
    unsigned record_count;
} TheronDm1JpTextPool;
int theron_dm1_jp_text_pool(const TheronDm1Disc* disc, int dungeon,
                            TheronDm1JpTextPool* out);
int theron_dm1_jp_text(const TheronDm1JpTextPool* pool, unsigned index,
                       const uint8_t** text, size_t* length);

/* The Japanese program's own words (CP932), borrowed from the disc.  The
 * action names follow Dungeon Master's action numbers. */
typedef enum {
    THERON_DM1_JP_FIGHTER, THERON_DM1_JP_NINJA, THERON_DM1_JP_PRIEST, THERON_DM1_JP_WIZARD,
    THERON_DM1_JP_NEEDS_PRACTICE, THERON_DM1_JP_MEANINGLESS, THERON_DM1_JP_NEEDS_FLASK,
    THERON_DM1_JP_OF, THERON_DM1_JP_LEVEL_GAINED, THERON_DM1_JP_HEADS, THERON_DM1_JP_TAILS,
    THERON_DM1_JP_CANNOT_REACH, THERON_DM1_JP_NO_AMMUNITION,
    THERON_DM1_JP_THERON_IS_DEAD, THERON_DM1_JP_RESURRECTED,
    THERON_DM1_JP_EDIBLE, THERON_DM1_JP_POISONED, THERON_DM1_JP_BROKEN, THERON_DM1_JP_CURSED,
    THERON_DM1_JP_EMPTY, THERON_DM1_JP_ALMOST_EMPTY, THERON_DM1_JP_ALMOST_FULL,
    THERON_DM1_JP_FULL, THERON_DM1_JP_FACING, THERON_DM1_JP_NORTH, THERON_DM1_JP_EAST,
    THERON_DM1_JP_SOUTH, THERON_DM1_JP_WEST, THERON_DM1_JP_WEIGHT, THERON_DM1_JP_KILOGRAMS,
    THERON_DM1_JP_BURNT_OUT, THERON_DM1_JP_WORDS
} TheronDm1JpWord;
int theron_dm1_jp_word(const TheronDm1Disc* disc, int dungeon, TheronDm1JpWord word,
                       const uint8_t** text, size_t* length);
int theron_dm1_jp_action(const TheronDm1Disc* disc, int dungeon, int action,
                         const uint8_t** text, size_t* length);

/* What the original's screen has and Dungeon Master's does not: its palette
 * for the six light levels and for switched-off panels, in the engine's
 * colour numbers, and the party figure seen from above, facing up.  Figure
 * pixels are colour numbers, 0xff where the champion's colour goes. */
enum { THERON_DM1_LIGHT_LEVELS = 6, THERON_DM1_DIM_LEVEL = 6, THERON_DM1_CREATURE_BYTES = 131072,
    THERON_DM1_SQUARE_MEMORY = 0xC000,
    THERON_DM1_SOUNDS = 34,
    THERON_DM1_EFFECT_BYTES = 98304 };
typedef struct {
    uint8_t rgb[THERON_DM1_LIGHT_LEVELS + 1][16][3];
    uint8_t figure[16 * 16];
    /* Objects on the floor: the size and place of each picture, and the
     * original's tables of places (ten view squares of five cells, for three
     * heights).  Graphic numbers start at THERON_DM1_FIRST_OBJECT. */
    struct { uint8_t known, x, width, height, heights; } objects[90];
    int8_t objectX[50];
    uint8_t objectBottom[150];
    /* Six floor patterns, six more and the door button. */
    struct { uint8_t known; int16_t x, y; } origins[13];
    /* The door button three and two squares ahead; 0xff is transparent. */
    struct { uint8_t known; int16_t x, y; uint8_t pixels[8 * 16]; } farButtons[2];
    /* What hangs on walls: the box of each picture in the view, and how far
     * the original moves it at each of its thirteen places. */
    struct {
        uint8_t known, x, y, width, height;
        int8_t canvasX, canvasY;   /* place of the box in the engine's picture */
        int8_t moveX[13], moveY[13];
    } fittings[112];
    /* Monsters: every picture in three sizes, the nearest first, and how far
     * the original moves it for each coordinate set, view square and cell.
     * Pixels are engine colours, 0xff is transparent. */
    struct { uint16_t graphic; uint8_t x, y, width, height; uint32_t at; } creatures[36];
    int8_t creatureX[3][60], creatureY[3][60];
    uint8_t creatureSet[27];           /* coordinate set of a type, 0xff: absent */
    /* Two fields of the original's record of a type that differ from Dungeon
     * Master PC 3.4 for some: the ranges and the properties (caution, fear). */
    uint16_t creatureRanges[27], creatureProperties[27];
    /* The program's memory from address 0x4000 on, as the dungeon's block loads
     * it: a monster's look past the last map reads it as squares. */
    uint8_t squareMemory[THERON_DM1_SQUARE_MEMORY];
    /* What lies at the cells of each of 256 active groups. There are 60; the
     * program does not check, so the rest is whatever comes after them. */
    uint8_t activeCells[256];
    uint8_t creaturePixels[THERON_DM1_CREATURE_BYTES];
    /* Pictures 0-41 fly: three for each of 14 kinds, from the front, from
     * behind and from the side.  42-45 burst: fire, sparks, poison, smoke. */
    struct { uint8_t x, y, width, height, span, known; uint32_t at; } effects[59];
    int8_t effectX[50];                /* column of each square's five cells */
    uint8_t effectShown[50];
    uint8_t burstY[4][15];             /* middle, all cells: X, Y, left X, right X */
    uint8_t effectPixels[THERON_DM1_EFFECT_BYTES];
    /* How many squares away, counted along both axes, each of the program's
     * sounds is no longer heard; 0 when unknown. */
    uint8_t soundReach[THERON_DM1_SOUNDS];
    /* The star behind a blow's damage: up to 15, up to 40 and more.  0xff is
     * transparent. */
    struct { uint8_t width, height, pixels[88 * 48]; } stars[3];
} TheronDm1Screen;

/* Where and how a spell in flight or an explosion is drawn. */
typedef struct {
    int x, y, width, height;           /* on the view, after scaling */
    int size32, darkness, mirrored;
    int sourceWidth, sourceHeight;
    const uint8_t* pixels;             /* PC 3.4 colours, 0xff transparent */
} TheronDm1Effect;
enum { THERON_DM1_FIRST_OBJECT = 498, THERON_DM1_FIRST_WALL = 259 };
/* Where the original draws an object that lies in view square `square`: 0-2
 * three squares ahead (straight on, left, right), 3-5 two, 6-8 one and 9 the
 * party's own.  Cells 0-1 are the far half, 2-3 the near half and 4 is an
 * alcove.  `shiftX` and `shiftY` are the indices of the pile shift.
 * Returns 1 with the rectangle, -1 when the original leaves the object out
 * and 0 when it is not known.  *size is in
 * 32nds and *darkness is 0, 1 or 2. */
int theron_dm1_object_place(const TheronDm1Screen* screen, int graphic, int square,
                            int cell, int shiftX, int shiftY, int* x, int* y,
                            int* width, int* height, int* size, int* darkness);
/* Where the original draws a picture of a monster of `type`: `square` as above with 10 and 11 beside the party, cells 0-3 or 4
 * for the middle.  Returns 1 with the picture and its place, -1 when the
 * original leaves it out and 0 when it is not known. */
int theron_dm1_creature_place(const TheronDm1Screen* screen, int graphic, int type,
                              int square, int cell, int mirrored, int* x, int* y,
                              int* width, int* height, const uint8_t** pixels);

/* The reach of a sound named by its Dungeon Master sound graphic (671-712).
 * The weak explosion is the strong one's recording with a reach of its own. */
int theron_dm1_sound_reach(const TheronDm1Screen* screen, int graphic, int weak);

/* A flying picture.  aspect is the kind (0-13), turn its direction against the
 * party's, energy its remaining force; square and cell as for objects.
 * 1 drawn, 0 unknown, -1 out of sight. */
int theron_dm1_flight_place(const TheronDm1Screen* screen, int aspect, int turn,
                            int square, int cell, int energy, TheronDm1Effect* out);
/* An explosion of a type (0-101) away from the party's own square.  cell is
 * the view cell or -1 for the middle.  The original mirrors at random. */
int theron_dm1_burst_place(const TheronDm1Screen* screen, int type, int attack,
                           int square, int cell, int mirrored, TheronDm1Effect* out);
/* The 32 by 32 pixels that fill the view when it happens on the party's own
 * square; 0xff is transparent.  NULL: not known. */
const uint8_t* theron_dm1_burst_near(const TheronDm1Screen* screen, int type, int attack,
                                     unsigned tick, int* shiftY, int* darkness);
/* An engine colour as the original shows it at that darkness: 1 and 2 are the
 * farther objects, 3 and 4 the farther wall fittings and 5 the farther monsters. */
uint8_t theron_dm1_object_colour(int darkness, uint8_t colour);
int theron_dm1_build_screen(const TheronDm1Disc* disc, int dungeon,
                            TheronDm1Screen* screen);

/* Pictures of the dungeon view whose place differs from Dungeon Master's. */
enum {
    THERON_DM1_PLACE_PIECE = 0,   /* door frames, pits and stairs */
    THERON_DM1_PLACE_BUTTON,      /* on a door frame */
    THERON_DM1_PLACE_FLOOR        /* floor ornaments */
};
/* Where the canvas of a floor pattern or door button starts in the view, on
 * the left or in the middle.  0 when the dungeon has no such picture. */
int theron_dm1_picture_origin(const TheronDm1Screen* screen, int graphic, int* x, int* y);
/* Where and how large a wall fitting is at one of the thirteen places of the
 * DM1 view (0 to 12 as in ReDMCSB's M575_VIEW_WALL_D3L_RIGHT and on).  *size is
 * in 32nds; darkness suits theron_dm1_object_colour.  0 when not known. */
int theron_dm1_fitting_place(const TheronDm1Screen* screen, int graphic, int view,
                             int* x, int* y, int* width, int* height, int* size,
                             int* darkness);
/* A door in view.  The engine's pictures of doors are cut a little smaller than
 * the original's; this widens the rectangle to the whole picture and moves it.
 * `side` is -1, 0 or 1. */
void theron_dm1_door_rect(int graphic, int side, int pictureWidth, int pictureHeight,
                          int* srcX, int srcY, int* x, int* y, int* width, int* height);
/* Draw the stone panel behind a wall text into the 224 by 136 view, for one of
 * the engine's view walls (0 to 12).  0 when the original shows none there. */
int theron_dm1_text_panel(int view, uint8_t* pixels, int stride);
/* The upper left corner of a wall text line on the nearest panel. */
#define THERON_DM1_WALL_TEXT_X(glyphs) (112 - 8 * ((glyphs) / 2))
#define THERON_DM1_WALL_TEXT_Y(line, lines) (64 - 5 * (lines) + 12 * (line))
/* The whole original picture of a door frame, pit or stair that the engine is
 * about to draw at the given rectangle of the view: replaces the rectangle and
 * says whether to mirror the picture.  0 when the original has none there. */
int theron_dm1_piece_rect(int graphic, int* x, int* y, int* width, int* height, int* flip);
/* How far to move a door frame, pit or stair that the engine is about to draw
 * at (x, y) of the view.  0 when it stays. */
int theron_dm1_piece_shift(int graphic, int x, int y, int width, int height,
                           int* dx, int* dy);

/* Place in the 224 by 136 view of a wall picture (graphics 93 to 107). */
int theron_dm1_wall_rect(int graphic, int* x, int* y, int* width, int* height);

const char* theron_dm1_source_evidence(void);

#endif
