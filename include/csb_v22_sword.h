#ifndef CSB_V22_SWORD_H
#define CSB_V22_SWORD_H

#include "csb_v22_shared_chest.h"

int csb_v22_sword_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_sword_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_dagger_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_dagger_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_dagger_textures(const uint8_t palette[16][3], uint8_t *color,
                            uint8_t *detail, size_t capacity);
int csb_v22_axe_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_axe_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_axe_textures(const uint8_t palette[16][3], uint8_t *color,
                        uint8_t *detail, size_t capacity);
int csb_v22_stone_club_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_stone_club_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_stone_club_textures(const uint8_t palette[16][3], uint8_t *color,
                                uint8_t *detail, size_t capacity);
int csb_v22_wood_club_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_wood_club_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_wood_club_textures(const uint8_t palette[16][3], uint8_t *color,
                               uint8_t *detail, size_t capacity);
int csb_v22_bow_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_bow_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_bow_textures(const uint8_t palette[16][3], uint8_t *color,
                        uint8_t *detail, size_t capacity);
int csb_v22_crossbow_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_crossbow_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_crossbow_textures(const uint8_t palette[16][3], uint8_t *color,
                             uint8_t *detail, size_t capacity);
int csb_v22_slayer_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_slayer_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_slayer_flight_transform(float *vertices, int vertex_count,
                                    int relative_direction, float x, float z);
int csb_v22_slayer_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity);
int csb_v22_arrow_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity);
int csb_v22_arrow_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_arrow_build(float *vertices, size_t capacity, int *vertex_count);
/* F31 G536 Flamitt, a single dark glove with red accents. */
int csb_v22_flamitt_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_flamitt_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_flamitt_textures(const uint8_t palette[16][3], uint8_t *color,
                              uint8_t *detail, size_t capacity);
/* F31 G549 crooked wooden stick. */
int csb_v22_stick_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_stick_build(float *vertices, size_t capacity, int *vertex_count);
/* F31 G546 Rock, sharing the Stone Club material. */
int csb_v22_rock_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_rock_build(float *vertices, size_t capacity, int *vertex_count);
/* F31 G548 throwing star and its directional projectile pose. */
int csb_v22_throwing_star_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_throwing_star_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_throwing_star_textures(const uint8_t palette[16][3], uint8_t *color,
                                    uint8_t *detail, size_t capacity);
int csb_v22_throwing_star_flight_transform(float *vertices, int vertex_count,
                                          int direction, float x, float z);
/* F31 G547 poison dart, with a needle, four collars and swept vanes. */
int csb_v22_dart_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_dart_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_dart_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity);
int csb_v22_dart_flight_transform(float *vertices, int vertex_count,
                                  int relative_direction, float x, float z);
int csb_v22_arrow_flight_transform(float *vertices, int vertex_count,
                                   int relative_direction, float x, float z);
int csb_v22_blade_flight_transform(float *vertices, int vertex_count,
                                   int graphic, int relative_direction,
                                   float x, float z);
int csb_v22_club_flight_transform(float *vertices, int vertex_count,
                                  int object_graphic, int projectile_graphic,
                                  int flip_flags, float x, float z);
int csb_v22_staff_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_staff_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_staff_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity);
int csb_v22_mace_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_mace_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity);
int csb_v22_vorpal_blade_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_vorpal_blade_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_vorpal_blade_textures(const uint8_t palette[16][3], uint8_t *color,
                                  uint8_t *detail, size_t capacity);
int csb_v22_serpent_staff_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_serpent_staff_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_serpent_staff_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_sceptre_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_sceptre_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_sceptre_textures(const uint8_t palette[16][3], uint8_t *color,
                             uint8_t *detail, size_t capacity);
int csb_v22_dragon_spit_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_dragon_spit_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_dragon_spit_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity);
int csb_v22_horn_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_horn_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_horn_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity);
int csb_v22_wand_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_wand_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity);
int csb_v22_ring_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_ring_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity);
int csb_v22_complete_staff_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_complete_staff_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_magnifier_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_magnifier_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_lock_picks_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_lock_picks_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_lock_picks_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_choker_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_choker_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_choker_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_rabbit_foot_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_rabbit_foot_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_rope_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_rope_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_rope_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_dawn_mirror_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_dawn_mirror_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_dawn_mirror_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_moonstone_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_moonstone_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_moonstone_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_pendant_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_pendant_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_pendant_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_green_box_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_blue_box_build(float *vertices, size_t capacity, int *vertex_count);
void csb_v22_magical_box_mirror(float *vertices, int count, float center_x);
int csb_v22_green_box_textures(const uint8_t palette[16][3], uint8_t *color,
                               uint8_t *detail, size_t capacity);
int csb_v22_blue_box_textures(const uint8_t palette[16][3], uint8_t *color,
                              uint8_t *detail, size_t capacity);
int csb_v22_ashes_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_ashes_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_ashes_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_bones_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_distant_bones_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_bones_textures(const uint8_t palette[16][3], uint8_t *color,
                                   uint8_t *detail, size_t capacity);
int csb_v22_morningstar_build(float *vertices, size_t capacity, int *vertex_count);
int csb_v22_morningstar_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity);
int csb_v22_sword_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity);

#endif
