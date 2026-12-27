#ifndef FIRESTAFF_DM2_V1_POTION_ABILITY_PC34_H
#define FIRESTAFF_DM2_V1_POTION_ABILITY_PC34_H

#include <stdint.h>
#include "dm2_v1_party.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Apply the immediate ability effect of DB8 potion kinds 0..3.
 * The caller owns GDAT food/water precedence, flask replacement,
 * transaction rollback, redraw and sound. Returns 0 without mutation
 * for unsupported input or the source's zero-divisor power. */
int dm2_v1_potion_ability_apply_pc34(uint16_t item, uint16_t potion_word,
                                    DM2_V1_Hero *hero);

#ifdef __cplusplus
}
#endif
#endif
