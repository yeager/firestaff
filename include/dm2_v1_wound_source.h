#ifndef FIRESTAFF_DM2_V1_WOUND_SOURCE_H
#define FIRESTAFF_DM2_V1_WOUND_SOURCE_H

#include <stdint.h>
#include "dm2_v1_party.h"

/* SKWINDOS/dm2byf.cpp:880-1024. Callbacks retain the source RNG and
 * equipment owners. Injury bits are deferred until PROCESS_PLAYERS_DAMAGE. */
typedef struct {
    void *context;
    int16_t (*defense)(void *, int, int);
    int16_t (*skill)(void *, int);
    int16_t (*ability)(void *, DM2_Ability);
    uint32_t (*random)(void *);
    uint16_t (*random16)(void *, uint16_t);
    int (*random_dir)(void *);
} DM2_V1_WoundSourceOps;

typedef struct {
    int16_t damage;
    uint8_t injury_mask;
    uint8_t wake;
} DM2_V1_WoundSourceResult;

/* Resolve one admitted, living hero. The caller owns eligibility, pending
 * damage, and waking. A zero damage type bypasses armor and RNG entirely.
 * The high bit of damage_type selects used hand defense, not a body slot. */
int dm2_v1_wound_source_resolve(const DM2_V1_Hero *hero, int16_t damage,
    uint16_t body_mask, int16_t damage_type, int sleeping,
    const DM2_V1_WoundSourceOps *ops, DM2_V1_WoundSourceResult *result);

#endif
