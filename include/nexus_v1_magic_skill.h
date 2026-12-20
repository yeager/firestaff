#ifndef NEXUS_V1_MAGIC_SKILL_H
#define NEXUS_V1_MAGIC_SKILL_H

#include "nexus_v1_magic_composer.h"

/* Resolve the spell's unflagged skill index using a Saturn champion row
 * in bus byte order. fixed_level is the byte at 060800c1. Return -1
 * for invalid input. The row contains the original skill entries at +0x70. */
int nexus_v1_magic_skill_level_from_row(const Nexus_V1_MagicSpellRecord *record,
    const uint8_t *row, size_t row_size, uint8_t fixed_level);

#endif
