#ifndef NEXUS_V1_SCENE_MATERIAL_BINDING_H
#define NEXUS_V1_SCENE_MATERIAL_BINDING_H
#include <stddef.h>
#include <stdint.h>

/* Reproduce the conditional face-material relocation at SH-2
 * 0x060184ce..0x060184e6. The loader supplies the material base.
 * The original stores the low 16 bits of the sum. */
uint16_t nexus_v1_scene_material_relocate(uint16_t flags, uint16_t material,
                                         uint16_t material_base);

/* Compare corresponding big-endian Structure3 face rows. Indices and flags
 * must agree, and all eligible material words must imply the same base.
 * At least one eligible row is required. This observes a base for an already
 * bound mesh and does not establish its origin. Output is unchanged on failure. */
int nexus_v1_scene_material_binding(const uint8_t *source, size_t source_size,
                                    const uint8_t *runtime, size_t runtime_size,
                                    size_t face_count, uint16_t *offset);
#endif
