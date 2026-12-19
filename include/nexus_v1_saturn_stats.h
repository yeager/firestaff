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

typedef struct {
    int32_t accumulator;
    int32_t countdown;
    uint32_t phase;
} Nexus_V1_SaturnStatClock;

/* Normal-mode portion of 060366b8. The caller supplies the source elapsed
 * delta and must establish the mode and clock state. An event returns its
 * phase argument for the per-champion updater. Unsupported inputs leave the
 * clock and outputs unchanged. */
int nexus_v1_saturn_stat_clock_step(Nexus_V1_SaturnStatClock *clock,
    int32_t delta, int *event, int32_t *phase_argument);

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
