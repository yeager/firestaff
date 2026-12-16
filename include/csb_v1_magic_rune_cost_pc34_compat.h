#ifndef FIRESTAFF_CSB_V1_MAGIC_RUNE_COST_PC34_COMPAT_H
#define FIRESTAFF_CSB_V1_MAGIC_RUNE_COST_PC34_COMPAT_H

#include <stddef.h>
#include <stdint.h>
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"

/* CSBWin's separately decoded menu-data payload uses entry 0x230. Data.h
 * places Byte19016 at 0x4ca and Byte19010 at 0x4d0 of its fixed 0x4e8-byte
 * payload. This parser is for an already authenticated CSBWin payload only.
 * Original Atari, Amiga and FM Towns CSB have edition-specific G0485--G0487
 * admission. This CSBWin parser does not authenticate those original tables. */
#define CSB_V1_MAGIC_RUNE_TABLE_GRAPHICS_ENTRY_PC34 0x230u
#define CSB_V1_MAGIC_RUNE_TABLE_DECODED_SIZE_PC34 0x4e8u
#define CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 0x4cau
#define CSB_V1_MAGIC_RUNE_BASE_COST_OFFSET_PC34 0x4d0u
#define CSB_V1_MAGIC_RUNE_ROW_COUNT_PC34 4
#define CSB_V1_MAGIC_RUNE_SYMBOLS_PER_ROW_PC34 6
/* CSBCode.cpp reads graphic 0x230 at d.Byte20244 + 2. Offsets
 * are relative to that destination. CSBWin Data.h: `SPELL Spells[25]` is immediately before Byte19016 in
 * graphic 0x230. CSBCode.cpp:10284 byte-swaps spellID/word6 after decoding.
 */
#define CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 0x402u
#define CSB_V1_MAGIC_SPELL_COUNT_PC34 25u
#define CSB_V1_MAGIC_SPELL_MAX_COUNT 29u
#define CSB_V1_MAGIC_SPELL_RECORD_SIZE_PC34 8u

typedef struct {
    int valid;
    uint32_t decoded_payload_fnv1a;
    uint8_t power_multiplier[CSB_V1_MAGIC_RUNE_SYMBOLS_PER_ROW_PC34];
    uint8_t base_cost[CSB_V1_MAGIC_RUNE_ROW_COUNT_PC34]
                     [CSB_V1_MAGIC_RUNE_SYMBOLS_PER_ROW_PC34];
} CSB_V1_MagicRuneCostTablePc34;

typedef struct {
    uint32_t spell_id;
    uint8_t skill_required;
    uint8_t skill_kind;
    uint16_t descriptor;
} CSB_V1_MagicSpellPc34;

typedef struct {
    int valid;
    uint32_t decoded_payload_fnv1a;
    unsigned int spell_count;
    CSB_V1_MagicSpellPc34 spells[CSB_V1_MAGIC_SPELL_MAX_COUNT];
} CSB_V1_MagicSpellTablePc34;

/* Parses only the exact decoded original graphic payload. It has no default
 * table or compatibility fallback. */
int csb_v1_magic_rune_cost_table_from_decoded_graphic_pc34(
    const uint8_t *decoded_graphic, size_t decoded_size,
    CSB_V1_MagicRuneCostTablePc34 *out_table);


/* Decodes CSBWin's own 25-entry SPELL table from the same exact source
 * payload. `spell_id` is the source big-endian rune sequence packed into a
 * uint32; callers must not substitute DM1 spell definitions. */
int csb_v1_magic_spell_table_from_decoded_graphic_pc34(
    const uint8_t *decoded_graphic, size_t decoded_size,
    CSB_V1_MagicSpellTablePc34 *out_table);


/* ReDMCSB STARTUP2.C F0750 loads C560 into G0505+1 on S20/S21.
 * Admit the original Atari G0487 bytes, never a compiled spell table. */
int csb_v1_atari_st_magic_spell_table_from_loader_pc34(
    const CSB_AtariStLoader *loader, CSB_V1_MagicSpellTablePc34 *out_table);

/* Mirrors ReDMCSB MENU.C F0409 / CSBWin Magic.cpp::Incantation2Spell. The
 * entered power rune is assembled in bits 31..24; normal source entries
 * leave that byte zero so their lookup deliberately ignores power. The
 * remaining three runes occupy bits 23..0 (Data.h: 4-4 is 0x00696f00). */
const CSB_V1_MagicSpellPc34 *csb_v1_magic_spell_lookup_pc34(
    const CSB_V1_MagicSpellTablePc34 *table, const uint8_t runes[4]);

/* CSBWin CSBCode.cpp:9076-9083. power_rune is the first encoded symbol
 * (96..101), or -1 for row zero where no multiplier is applied. */
int csb_v1_magic_rune_cost_compute_pc34(
    const CSB_V1_MagicRuneCostTablePc34 *table,
    int symbol_step, int symbol_index, int power_rune, int *out_cost);

#endif
