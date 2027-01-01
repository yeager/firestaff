#ifndef FIRESTAFF_MENU_TEXT_M12_H
#define FIRESTAFF_MENU_TEXT_M12_H

/*
 * Launcher text in the embedded Alegreya faces (assets/fonts).
 *
 * Only Firestaff's own launcher uses this. Text that belongs to the original
 * games keeps its own fonts. Sizes are given as the height of a capital letter
 * in pixels, and y is the top of the capitals, so a caller can swap between
 * this and the bitmap letters without moving anything.
 *
 * Every function returns 0 when the text cannot be drawn this way: the build
 * has no SDL_ttf, or no available font has all the characters. The caller then
 * uses its bitmap letters.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    M12_TEXT_FACE_TEXT = 0,
    M12_TEXT_FACE_STRONG,
    M12_TEXT_FACE_TITLE,
    M12_TEXT_FACE_COUNT
} M12_TextFace;

extern const unsigned char g_m12FontText[];
extern const unsigned int g_m12FontTextSize;
extern const unsigned char g_m12FontStrong[];
extern const unsigned int g_m12FontStrongSize;
extern const unsigned char g_m12FontTitle[];
extern const unsigned int g_m12FontTitleSize;

int M12_MenuText_Measure(M12_TextFace face, int capHeight, const char* utf8,
                         int* outWidth);

/* Blend utf8 into an RGBA canvas. rgbTop and rgbBottom give a vertical
 * gradient over the capital height; pass the same colour twice for none. */
int M12_MenuText_Draw(unsigned char* rgba, int canvasWidth, int canvasHeight,
                      int x, int y, M12_TextFace face, int capHeight,
                      const char* utf8, const unsigned char rgbTop[3],
                      const unsigned char rgbBottom[3], int alpha);

#ifdef __cplusplus
}
#endif

#endif
