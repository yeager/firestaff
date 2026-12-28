#ifndef FIRESTAFF_DM2_V1_POTION_STAMINA_PC34_H
#define FIRESTAFF_DM2_V1_POTION_STAMINA_PC34_H

#include <stdint.h>
#include "dm2_v1_party.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Apply only SKULLWIN PLAYER_CONSUME_OBJECT potion kind 5. The caller
 * validates the live DB8 record and GDAT food/water precedence, and owns
 * flask replacement, redraw, sound, and transaction rollback. Powers 35+
 * are rejected because the source intermediate divisor is nonpositive.
 * Returns 1 on application, 0 without mutation for unsupported input. */
int dm2_v1_potion_stamina_apply_pc34(uint16_t item, uint16_t potion_word,
                                    DM2_V1_Hero *hero);

/* SKULLWIN kind 9 shares the same flask transaction. Only water changes. */
int dm2_v1_potion_water_apply_pc34(uint16_t item, uint16_t potion_word,
                                    DM2_V1_Hero *hero);

/* SKULLWIN kind 7 restores mana with diminishing gains above maxMP. */
int dm2_v1_potion_mana_apply_pc34(uint16_t item, uint16_t potion_word,
                                   DM2_V1_Hero *hero);

/* SKULLWIN kind 8 with no body injuries. Injured heroes require the
 * source RNG owner and are rejected without mutation. */
int dm2_v1_potion_heal_apply_pc34(uint16_t item, uint16_t potion_word,
                                   DM2_V1_Hero *hero);

#ifdef __cplusplus
}
#endif
#endif
