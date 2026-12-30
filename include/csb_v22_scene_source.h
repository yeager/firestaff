#ifndef FIRESTAFF_CSB_V22_SCENE_SOURCE_H
#define FIRESTAFF_CSB_V22_SCENE_SOURCE_H

#include "csb_v1_boot.h"

#include <stddef.h>
#include <stdint.h>

/* One set of original graphics for the 3D scene, whatever the edition.
 *
 * The scene knows every picture by its number in the FM Towns GRAPHICS.DAT
 * (F31). FM Towns media is used as it is. The Amiga holds the same pictures
 * under the same numbers in another byte order, and the Atari ST holds them
 * under other numbers with wider margins. For those editions the pictures
 * are repacked in memory, from the player's own files, into the F31 order.
 * Nothing is written to disk. */
typedef struct CSB_V22_SceneSource {
    uint8_t *graphics;
    size_t graphics_size;
    /* C696 zones in little-endian order. */
    uint8_t *layout;
    size_t layout_size;
    /* The six light levels, RGB6. FM Towns reads them from its executable. */
    uint8_t palettes[6][16][3];
    int palette_count;
} CSB_V22_SceneSource;

/* Editions whose original pictures the scene can use. */
static inline int csb_v22_scene_variant_fmtowns(int variant)
{
    return variant == CSB_V1_VARIANT_FMTOWNS_EN || variant == CSB_V1_VARIANT_FMTOWNS_JA;
}
static inline int csb_v22_scene_variant_amiga(int variant)
{
    return variant == CSB_V1_VARIANT_AMIGA31_EN || variant == CSB_V1_VARIANT_AMIGA31_MULTI ||
        variant == CSB_V1_VARIANT_AMIGA35_EN || variant == CSB_V1_VARIANT_AMIGA35_MULTI;
}
static inline int csb_v22_scene_variant_atari(int variant)
{
    return variant == CSB_V1_VARIANT_ST20_EN || variant == CSB_V1_VARIANT_ST21_EN;
}
static inline int csb_v22_scene_variant_supported(int variant)
{
    return csb_v22_scene_variant_fmtowns(variant) || csb_v22_scene_variant_amiga(variant) ||
        csb_v22_scene_variant_atari(variant);
}

/* Make the profile's pictures available to the scene. Repeated calls are
 * cheap. Returns zero when the edition or its files cannot be used. */
int csb_v22_scene_source_prepare(CSB_V1_BootProfile *profile);
void csb_v22_scene_source_free(CSB_V22_SceneSource *source);

/* Borrowed until the profile's media changes. */
const uint8_t *csb_v22_scene_graphics(const CSB_V1_BootProfile *profile, size_t *size);
const uint8_t *csb_v22_scene_layout(const CSB_V1_BootProfile *profile);
size_t csb_v22_scene_layout_size(const CSB_V1_BootProfile *profile);

/* The unmodified palette of a light level, 0 (brightest) to 5. */
int csb_v22_scene_base_palette_rgb6(const CSB_V1_BootProfile *profile, int light,
                                    uint8_t palette_rgb6[256][3]);

/* The byte container that csb_v1_fmtowns_graphics_decode_item reads. The
 * callback returns the pixels of one item, at most capacity, or zero when
 * the item is absent. Exposed for tests. */
typedef int (*CSB_V22_SceneItem)(void *context, int index, uint8_t *pixels,
                                 size_t capacity, uint16_t *width, uint16_t *height);
int csb_v22_scene_container_build(CSB_V22_SceneItem item, void *context,
                                  uint8_t **output, size_t *size);

#endif
