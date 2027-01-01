#ifndef FIRESTAFF_M11_MODERN_ITEM_PICTURES_H
#define FIRESTAFF_M11_MODERN_ITEM_PICTURES_H

#include <stdint.h>

/* Pictures of the carried objects, rendered from the item models by
 * tools/render_dm1_item_pictures.py and tools/render_dm2_item_pictures.py.
 * Dungeon Master and Chaos Strikes Back share the numbers of the object icons,
 * 0 to 199. Dungeon Master II names an object by its GDAT category (16 to
 * 21), type and picture frame. Where it looks as in Dungeon Master, both use
 * the same picture. Theron's Quest uses Dungeon Master's numbers; the things
 * it draws differently have M11_MODERN_THERON_ITEM added to theirs.
 *
 * The numbers from 201 on are the empty hand of an attack button and the
 * outlines of a champion's empty places.
 *
 * An empty FIRESTAFF_ITEM_PICTURES turns them off, another value names their
 * directory. */

enum { M11_MODERN_ITEM_PICTURES = 200, M11_MODERN_THERON_ITEM = 1000 };

/* RGBA8 with straight alpha, M11_MODERN_ICON_SIDE pixels wide and high. NULL
 * when there is no picture. The pixels stay valid until the program ends. */
const uint8_t *m11_modern_item_picture(int icon);

/* The number of a Dungeon Master II object for the function above. `field` is
 * the GDAT entry of the icon, 24 for the first frame. */
int m11_modern_dm2_item_number(int category, int type, int field);

/* A picture from the same directory for m11_modern_page_pictures.h, of any
 * size. The name must stay valid. */
const uint8_t *m11_modern_page_picture(const char *name, int *width, int *height);

#endif
