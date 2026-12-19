#ifndef NEXUS_V1_SATURN_STATS_H
#define NEXUS_V1_SATURN_STATS_H

#include <stdint.h>

typedef struct {
    int32_t written_stamina; /* first write at 06036158 */
    int32_t stamina;         /* after the source's clamp */
    int32_t pending_damage;  /* argument to 06035c44 when stamina is exhausted */
    int exhausted;
    int update_flags;
    int wrote_stamina;
} Nexus_V1_SaturnStaminaResult;

/* Model the bounded arithmetic of SH-2 060360fc. modifier is the signed
 * word at champion +0x114. Return 0 for inputs outside the supported
 * non-overflowing range, leaving output unchanged. The caller owns damage
 * dispatch and the source's subsequent flag and load updates. */
int nexus_v1_saturn_stamina_step(int32_t stamina, int32_t maximum,
    int32_t cost, int16_t modifier, Nexus_V1_SaturnStaminaResult *output);

/* Clamp the recovery amount at the source's remaining mana capacity,
 * as at 0603625c..06036272. Return 0 for unsupported arithmetic. */
int nexus_v1_saturn_mana_recover(int32_t mana, int32_t maximum,
    int32_t recovery, int32_t *output);

#endif
