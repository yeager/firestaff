#ifndef FIRESTAFF_DM1_MODERN_SOURCE_VISIBILITY_H
#define FIRESTAFF_DM1_MODERN_SOURCE_VISIBILITY_H

/* ReDMCSB DUNVIEW.C F0111/F0128: a door in travel states 1..3 draws a
 * clipped panel, leaving source squares behind it potentially visible.
 * State 4 is the fully closed slab; states 0/5 are open. This predicate is
 * deliberately conservative for Modern's unsupported-art fallback. */
static inline int dm1_modern_source_square_blocks_view(unsigned char square)
{
    unsigned element = (square >> 5) & 7u;
    return element == 0u || (element == 4u && (square & 7u) == 4u);
}

#endif
