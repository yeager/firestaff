#ifndef CSB_V22_ACTOR_DETAIL_H
#define CSB_V22_ACTOR_DETAIL_H

#include <stddef.h>
#include <stdint.h>

/* Most source aspects are small. G86 is the tall D0C door frame.
 * The items shared with DM1 use one 512 page, or two side by side for metal.
 * The authored Golem and G657 Viper Demon use bounded projected atlases. */
static inline int csb_v22_actor_texture_size_valid(int width, int height)
{
    return (width >= 1 && width <= 160 && height >= 1 && height <= 112) ||
           (width == 32 && height == 123) ||
           (width == 512 && height == 512) ||
           (width == 1024 && height == 512) ||
           (width == 576 && height == 384) ||
           (width == 1152 && height == 768) ||
           (width == 2048 && height == 2048);
}

/* Estimate tangent-space normals and roughness from one source actor aspect. */
int csb_v22_actor_detail_build(const uint8_t *albedo_rgba,
                               size_t albedo_size, int width, int height,
                               uint8_t *detail_rgba, size_t detail_size);

/* Extend visible RGB and detail into a one-pixel transparent border for
 * linear filtering. Albedo alpha remains unchanged. */
int csb_v22_actor_detail_extend_border(uint8_t *albedo_rgba,
                                      size_t albedo_size, int width, int height,
                                      uint8_t *detail_rgba, size_t detail_size);

#endif
