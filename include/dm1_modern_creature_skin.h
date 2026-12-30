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

#endif
