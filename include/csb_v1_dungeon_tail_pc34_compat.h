#ifndef CSB_V1_DUNGEON_TAIL_PC34_COMPAT_H
#define CSB_V1_DUNGEON_TAIL_PC34_COMPAT_H

#include <stddef.h>
#include <stdint.h>

#include "csb_v1_dungeon_loader_pc34_compat.h"

/* F0433/F0422 little-endian dungeon stream followed by its additive byte
 * checksum. The live raw dungeon owns square, link and Thing mutations.
 * This encodes only the dungeon tail, with no save header or party data. */
int csb_v1_dungeon_encode_le_tail_pc34_compat(
    const CSB_V1_DungeonData *dungeon, uint8_t *output, size_t output_size);

/* Atari/Amiga F0433 stream from the same normalized runtime buffer.
 * Preserves byte fields and encodes native big-endian words/checksum. */
int csb_v1_dungeon_encode_be_tail_pc34_compat(
    const CSB_V1_DungeonData *dungeon, uint8_t *output, size_t output_size);

#endif
