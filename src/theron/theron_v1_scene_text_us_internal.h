#ifndef THERON_V1_SCENE_TEXT_US_INTERNAL_H
#define THERON_V1_SCENE_TEXT_US_INTERNAL_H
#include <stdbool.h>
#include <stdint.h>

/* Internal bounded decoder. A valid bounds result does not imply a
 * valid 32-byte tail. The tail is written only when *tail_valid is true. */
bool theron_v1_scene_text_decode_us(const uint8_t bank[8192], uint16_t packed,
    uint16_t words[3], uint8_t tail[32], bool *tail_valid);
#endif
