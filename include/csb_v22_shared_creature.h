#ifndef FIRESTAFF_CSB_V22_SHARED_CREATURE_H
#define FIRESTAFF_CSB_V22_SHARED_CREATURE_H

#include "csb_v22_actor_packet.h"
#include <stddef.h>
#include <stdint.h>

#define CSB_V22_SHARED_TEXTURE_WIDTH 576
#define CSB_V22_SHARED_TEXTURE_HEIGHT 384
#define CSB_V22_SHARED_TEXTURE_BYTES \
    (CSB_V22_SHARED_TEXTURE_WIDTH * CSB_V22_SHARED_TEXTURE_HEIGHT * 4)
#define CSB_V22_SHARED_CREATURE_COUNT 20

/* Reuse shared PC34 creature geometry. The output is a local triangle
 * stream in the CSB scene shader's position, UV and normal layout. */
int csb_v22_shared_creature_index(int type);
int csb_v22_shared_creature_build(int type, int delta, int attack,
                                  float *vertices, size_t float_capacity,
                                  int *vertex_count);
/* G619 through G622 use shared Bob poses with CSB's 144x96 Skeleton atlas. */
int csb_v22_shared_skeleton_build(int delta, int attack, float *vertices,
                                  size_t float_capacity, int *vertex_count);
/* Apply to a local G630 copy for a noncentered C14 in a packed group. */
void csb_v22_vexirk_fit_cast(float *vertices, int count);
/* Linear tangent normals and roughness for the robe, sash and sparks. */
int csb_v22_vexirk_detail(uint8_t *detail, size_t capacity);
int csb_v22_shared_creature_texture(int type, const uint8_t palette_rgb6[16][3],
                                    uint8_t *rgba, size_t capacity);
/* F31 G606 attack palette for the Rockpile's eye and lightning slots.
 * Other slots retain the front material. */
int csb_v22_rockpile_attack_texture(const uint8_t palette_rgb6[16][3],
                                     uint8_t *rgba, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Rockpile material slots. */
int csb_v22_rockpile_detail(uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Giant Scorpion. */
int csb_v22_scorpion_detail(uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Slime Devil. */
int csb_v22_slime_devil_detail(uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Flying Eye. */
int csb_v22_flying_eye_detail(uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Hellhound. */
int csb_v22_hellhound_detail(uint8_t *detail, size_t capacity);
int csb_v22_screamer_detail(uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Ant Man and club. */
int csb_v22_ant_man_detail(uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the pool and surge. */
int csb_v22_water_elemental_detail(uint8_t *detail, size_t capacity);
/* G657 reconstructs two samples per baked texel on each axis. */
#define CSB_V22_VIPER_FRONT_WIDTH (2 * CSB_V22_SHARED_TEXTURE_WIDTH)
#define CSB_V22_VIPER_FRONT_HEIGHT (2 * CSB_V22_SHARED_TEXTURE_HEIGHT)
#define CSB_V22_VIPER_FRONT_BYTES (4 * CSB_V22_SHARED_TEXTURE_BYTES)
/* Dominant F31 ink at a baked G657 texel, or -1 outside the 576x384 bake. */
int csb_v22_viper_front_ink(int x, int y);
/* G657 blends active colours. Other poses keep the shared atlas. */
int csb_v22_viper_front_material(const uint8_t palette_rgb6[16][3],
                                uint8_t *rgba, uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Viper Demon. */
int csb_v22_viper_demon_detail(uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Red Dragon. */
int csb_v22_red_dragon_detail(uint8_t *detail, size_t capacity);
/* Reconstruct the Red Dragon material at twice the shared atlas size. */
#define CSB_V22_DRAGON_WIDTH (2 * CSB_V22_SHARED_TEXTURE_WIDTH)
#define CSB_V22_DRAGON_HEIGHT (2 * CSB_V22_SHARED_TEXTURE_HEIGHT)
#define CSB_V22_DRAGON_BYTES (4 * CSB_V22_SHARED_TEXTURE_BYTES)
int csb_v22_red_dragon_material(const uint8_t palette_rgb6[16][3],
                                 uint8_t *rgba, uint8_t *detail, size_t capacity);
/* Linear tangent normal RGB and roughness A for the Oitu shell. */
int csb_v22_oitu_detail(uint8_t *detail, size_t capacity);

#endif
