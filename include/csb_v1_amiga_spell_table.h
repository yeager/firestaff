#ifndef CSB_V1_AMIGA_SPELL_TABLE_H
#define CSB_V1_AMIGA_SPELL_TABLE_H

#include "csb_v1_magic_rune_cost_pc34_compat.h"

typedef enum {
    CSB_AMIGA_SPELL_A31E,
    CSB_AMIGA_SPELL_A31M,
    CSB_AMIGA_SPELL_A33M,
    CSB_AMIGA_SPELL_A35E,
    CSB_AMIGA_SPELL_A35M
} CSB_AmigaSpellEdition;

/* The caller authenticates the selected original program MD5. This decoder
 * also checks the edition's complete file fingerprint, FTL checksums and
 * G0487 span before publishing any records. */
int csb_v1_amiga_spell_table_from_program(
    const uint8_t *program, size_t size, CSB_AmigaSpellEdition edition,
    CSB_V1_MagicSpellTablePc34 *out);
/* Publish both source-owned G0485/G0486 and G0487 from the same
 * authenticated DATA hunk. Both outputs are cleared on failure. */
int csb_v1_amiga_spell_table_and_cost_from_program(
    const uint8_t *program, size_t size, CSB_AmigaSpellEdition edition,
    CSB_V1_MagicSpellTablePc34 *out, CSB_V1_MagicRuneCostTablePc34 *out_cost);
#endif
