#ifndef THERON_V1_SCENE_STAGE_WORDS_H
#define THERON_V1_SCENE_STAGE_WORDS_H
#include <stdbool.h>
#include <stdint.h>

/* Model the two $4661 calls and $05DC additions at $D52A..D548.
 * seed is the little-endian word at $28B9/$28BA. The resulting words
 * correspond to $29AF,X/$29B3,X and $29B7,X/$29BB,X in JP.
 * The caller owns X and the destination arrays. Decimal mode is unsupported.
 * On failure neither output nor seed changes. */
bool theron_v1_scene_stage_words(uint16_t *seed, bool decimal_mode,
    uint16_t words[2]);
#endif
