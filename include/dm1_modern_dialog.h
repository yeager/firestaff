#ifndef DM1_MODERN_DIALOG_H
#define DM1_MODERN_DIALOG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The original's own dialogs of DM1 (DIALOG.C F0427, LOADSAVE.C) in Modern.
 * Their picture fills the dungeon view of a 320x200 page. */

/* Copies the page without the single light pixels at the corners of the
 * buttons, which would grow into round blots when enlarged. */
void dm1_modern_dialog_clean(const uint8_t page[320 * 200], uint8_t out[320 * 200]);

/* Gives the enlarged dialog the surfaces of worn iron and dark wood. Letters,
 * edges and places stay as they are. Rgba is 320 by 200 pixels times scale. */
void dm1_modern_dialog_finish(const uint8_t page[320 * 200], uint8_t *rgba, int scale);

#ifdef __cplusplus
}
#endif
#endif
