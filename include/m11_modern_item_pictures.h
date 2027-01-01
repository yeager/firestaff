#ifndef FIRESTAFF_M11_MODERN_ITEM_PICTURES_H
#define FIRESTAFF_M11_MODERN_ITEM_PICTURES_H

#include <stdint.h>

/* Pictures of the carried objects of Dungeon Master and Chaos Strikes Back,
 * rendered from the item models by tools/render_dm1_item_pictures.py. The
 * number is that of the object icon, 0 to 199, which the games share.
 *
 * An empty FIRESTAFF_ITEM_PICTURES turns them off, another value names their
 * directory. */

enum { M11_MODERN_ITEM_PICTURES = 200 };

/* RGBA8 with straight alpha, M11_MODERN_ICON_SIDE pixels wide and high. NULL
 * when there is no picture. The pixels stay valid until the program ends. */
const uint8_t *m11_modern_item_picture(int icon);

#endif
