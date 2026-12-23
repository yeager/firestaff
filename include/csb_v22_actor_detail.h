#ifndef CSB_V22_ACTOR_DETAIL_H
#define CSB_V22_ACTOR_DETAIL_H

#include <stddef.h>
#include <stdint.h>

/* Estimate tangent-space normals and roughness from one source actor aspect. */
int csb_v22_actor_detail_build(const uint8_t *albedo_rgba,
                               size_t albedo_size, int width, int height,
                               uint8_t *detail_rgba, size_t detail_size);

#endif
