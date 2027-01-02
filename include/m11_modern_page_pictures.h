#ifndef FIRESTAFF_M11_MODERN_PAGE_PICTURES_H
#define FIRESTAFF_M11_MODERN_PAGE_PICTURES_H

#include <stdint.h>

/* Modern pictures for fixed parts of the source page: the eye, the mouth, the
 * empty places of a champion, the movement arrows and the small buttons. They
 * are painted by tools/paint_modern_page_pictures.py.
 *
 * A part is recognised by the pattern of equal and different neighbours in a
 * 16x16 window, whatever its colors and its place. Every edition, language and
 * palette is covered that way, and a pressed button with its colors exchanged
 * too. A part that differs from the known ones keeps its enlarged pixels. */

enum { M11_PAGE_WINDOW = 16, M11_PAGE_PARTS = 64 };

enum { M11_PAGE_PLAIN, M11_PAGE_INKED, M11_PAGE_DARK, M11_PAGE_WORD, M11_PAGE_CLOTH, M11_PAGE_LINE, M11_PAGE_FLOW };

/* A picture at a place on the page, in source pixels. */
typedef struct M11_PagePart {
    int x, y, width, height;
    uint8_t ground, ink; /* Page colors under the picture and of its lines. */
    int inked; /* M11_PAGE_INKED: grey, takes the ink's color. M11_PAGE_DARK: darkened.
                * M11_PAGE_WORD: inked, over the page itself instead of a ground.
                * M11_PAGE_CLOTH: inked where the picture is pure grey.
                * M11_PAGE_LINE: no picture, only a line of the ink's color.
                * M11_PAGE_FLOW: no picture, the page's own with its lines followed. */
    const uint8_t *rgba; /* Straight alpha. */
    int pictureWidth, pictureHeight;
    /* An object in the middle 16x16 pixels, if any, and its shadow. */
    const uint8_t *object;
    int objectTone; /* Percent of the object's brightness, without its colors. 0 keeps both. */
    int greyed;     /* The whole part is dimmed. */
    int over;       /* Percent of the picture shown over what is drawn, without a ground. */
    int mirrored;   /* Left and right exchanged. */
    float line[4];  /* From x,y to x,y, where whole numbers are pixel centers. */
} M11_PagePart;

/* The pattern of a window. Zero is never returned. */
uint64_t m11_modern_page_pattern(const uint8_t *window, int stride);

/* Find the first window with the pattern on a 320x200 page. */
int m11_modern_page_search(const uint8_t *page, uint64_t pattern, int *x, int *y);

/* Remember the dark shape of an object that was just drawn with two colors on
 * a 320x200 page, as on the attack buttons. The number is that of its icon. */
void m11_modern_page_note_shape(const uint8_t *page, int width, int height,
    int icon, int x, int y);

/* Remember a wooden hand button of Dungeon Master II that was just drawn on a
 * page. The number is that of the object on it, or -1. */
void m11_modern_page_note_board(const uint8_t *page, int stride, int x, int y,
    int object, int tone, int pressed, int greyed);

/* Remember the party's board of Dungeon Master II, 43x43 pixels from x,y, that
 * was just drawn on a page. */
typedef struct M11_PageSquad {
    int x, y, ground; /* 0 clouds, 1 sand, 2 earth, 3 cobbles, 4 cobbles in water, 5 grass. */
    struct { int shown, x, y, direction, faint; uint8_t cloth; } champions[4];
    /* The bubble that casts spells and the hand that leads, 24x19 pixels. */
    struct { int shown, x, y, low, mirrored, chosen, leader, dimBubble, dimCard; } corners[4];
} M11_PageSquad;
void m11_modern_page_note_squad(const uint8_t *page, int stride, const M11_PageSquad *squad);

/* Remember a box of a page that is about to get every second pixel black, so
 * that the parts in it are still known and shown darker. Two boxes, 0 and 1. */
void m11_modern_page_note_dimming(const uint8_t *page, int width, int height,
    int box, int x, int y, int boxWidth, int boxHeight);

/* List the known parts on a 320x200 page, and the noted shapes that `drawn`
 * still shows, also with every second pixel black. `drawn` is the page as the
 * game drew it, `page` may have such boxes filled in. With skipViewport, the
 * 224x136 pixels from viewportX,viewportY are not looked at. */
int m11_modern_page_parts(const uint8_t *page, const uint8_t *drawn, int viewportX, int viewportY,
    int skipViewport, M11_PagePart parts[M11_PAGE_PARTS]);

/* Draw a part on the enlarged page, 320*scale pixels wide. */
void m11_modern_page_draw(const M11_PagePart *part, const uint8_t palette[256][3],
    int scale, uint8_t *rgba);

#endif
