#ifndef FIRESTAFF_CSB_V22_BOB_CREATURE_H
#define FIRESTAFF_CSB_V22_BOB_CREATURE_H

#include "csb_v22_mummy_mesh.h"

#define CSB_V22_BOB_TEXTURE_WIDTH 144
#define CSB_V22_BOB_TEXTURE_HEIGHT 96
#define CSB_V22_BOB_TEXTURE_BYTES \
    (CSB_V22_BOB_TEXTURE_WIDTH * CSB_V22_BOB_TEXTURE_HEIGHT * 4)

/* Build one of the authored Modern models. Direction delta follows
 * ReDMCSB F0115, party direction minus creature direction modulo four.
 * The palette is the active F31 16-color DAC row. */
int csb_v22_bob_creature_build(
    int creature_type, int direction_delta, int attacking,
    const uint8_t palette[16][3], uint8_t *rgba, size_t rgba_capacity,
    const uint8_t *source_rgba, int source_width, int source_height,
    int source_mirror,
    CSB_V22_MummyMesh *mesh);

/* Folded shroud with a smoother central eye for F31 G647, G648 and G650. */
int csb_v22_bob_zytaz_detail(uint8_t *rgba, size_t capacity);

/* Modern brushed plate normals in RGB and roughness in A for the armour atlas. */
int csb_v22_bob_armour_detail(uint8_t *rgba, size_t capacity);

/* Align visible plate relief to the selected F31 aspect. */
int csb_v22_bob_armour_surface_detail(const uint8_t *albedo, size_t albedo_size,
                                        uint8_t *detail, size_t capacity);

/* Modern cloth normals in RGB and roughness in A for the Mummy atlas. */
int csb_v22_bob_mummy_detail(uint8_t *rgba, size_t capacity);

/* Derive Mummy relief from the same projected atlas used for its albedo. */
int csb_v22_bob_mummy_surface_detail(const uint8_t *albedo, size_t albedo_size,
                                      uint8_t *detail, size_t capacity);

/* Authored cloth, skin and metal finish for the unillustrated Lord Order. */
int csb_v22_bob_lord_order_detail(uint8_t *rgba, size_t capacity);

/* Deform a complete expanded C10/C18/C25 Bob packet in place. Vertices use
 * XYZ, UV, normal XYZ. Origin is the world-space ground anchor, including
 * Y. State is 0 idle, 1 walking, 2 attacking; locomotion is in [0,1].
 * Returns 1 on success, 0 for an unsupported or unrecognized packet, and
 * -1 for invalid arguments. On 0 or -1 the packet is unchanged. */
int csb_v22_humanoid_skin(float *vertices, size_t count, const float origin[3],
    int creature_type, int direction_delta, int state, float locomotion,
    uint32_t tick);

#endif
