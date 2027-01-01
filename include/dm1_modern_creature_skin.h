#ifndef DM1_MODERN_CREATURE_SKIN_H
#define DM1_MODERN_CREATURE_SKIN_H

#include <stddef.h>
#include <stdint.h>

/* Surface maps for one jointed creature. NN is the creature type.
 *
 * NN_surface.jpg holds sRGB colour.
 * NN_slope.jpg stacks the tangent slopes along +u and +v.
 * NN_masks.jpg stacks roughness, ambient occlusion and glow at half size.
 * Zero roughness cuts a hole.
 *
 * They unpack to two DM1_MODERN_SKIN_SIZE square RGBA pages: colour and
 * roughness, then slopes, occlusion and glow. Maps at half the page size
 * are enlarged. The files live in
 * assets-v2/creatures/skins and are installed below share/firestaff. */
#define DM1_MODERN_SKIN_SIZE 2048
#define DM1_MODERN_SKIN_BYTES (DM1_MODERN_SKIN_SIZE * DM1_MODERN_SKIN_SIZE * 4)

/* Returns the two pages, which the caller frees, or NULL when a file is
 * missing or malformed. */
uint8_t *dm1_modern_creature_skin_load(int type);

/* Finds the directory with the maps of a creature. FIRESTAFF_CREATURE_SKINS
 * overrides it, and an empty value turns the maps off. */
int dm1_modern_creature_skin_directory(int type,char *directory,size_t size);

/* The fine surface of a floor item, by the number of its floor graphic.
 *
 * NNN_color.jpg holds the square root of a quarter of the ratio between the
 * linear colour and the colour that the vertices give.
 * NNN_relief.jpg stacks the tangent slopes along +u and +v and the change
 * in roughness.
 * NNN_corners.uv has a place in these maps for every corner of the mesh.
 *
 * tools/bake_dm1_item_skin.py makes them. They live in assets-v2/items/skins and are
 * installed below share/firestaff. */
#define DM1_MODERN_ITEM_SKIN_SIZE (DM1_MODERN_SKIN_SIZE / 2)
#define DM1_MODERN_ITEM_SKIN_BYTES (DM1_MODERN_ITEM_SKIN_SIZE * DM1_MODERN_ITEM_SKIN_SIZE * 4)

/* Returns the corners as pairs in steps of 1/65535, which the caller frees, or NULL. */
uint16_t *dm1_modern_item_skin_corners(unsigned graphic,unsigned corners);
/* Returns two RGBA pages, which the caller frees, or NULL: the colour ratio and the
 * roughness, then the slopes. */
uint8_t *dm1_modern_item_skin_load(unsigned graphic);

#endif
