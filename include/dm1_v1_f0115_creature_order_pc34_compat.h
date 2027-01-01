#ifndef DM1_V1_F0115_CREATURE_ORDER_PC34_COMPAT_H
#define DM1_V1_F0115_CREATURE_ORDER_PC34_COMPAT_H

#include <stdint.h>

/* PC 3.4 DUNVIEW.C F0115, lines 5201-5297 and 5635-5644: which members of
 * a group are drawn on one visible square, after which cell, and in which
 * of the five C3200 view cells. This is a plan only. The caller draws the
 * objects of a cell, then its creatures, then its projectiles. */

enum {
    DM1_F0115_CREATURE_MAX_STEPS = 6,
    /* ACTIVE_GROUP.Cells of a single creature standing in the middle. */
    DM1_F0115_CELLS_CENTERED = 0xff
};

typedef struct DM1_F0115CreatureGroupPc34 {
    int size;            /* G0243 Attributes & 3: 0 quarter, 1 half, 2 full */
    int lastMember;      /* GROUP.Count: 0 means one creature */
    unsigned cells;      /* ACTIVE_GROUP.Cells, two bits per member */
    unsigned directions; /* ACTIVE_GROUP.Directions, two bits per member */
    int quarterBesideParty; /* Atari ST and Amiga 2.x show small creatures there */
} DM1_F0115CreatureGroupPc34;

typedef struct DM1_F0115CreatureStepPc34 {
    int position; /* 0 for the first ordered cell of the call */
    int member;
    int facing;   /* direction used to choose the bitmap */
    int viewCell; /* C3200 column 0..4 */
} DM1_F0115CreatureStepPc34;

/* One decoded cell of an F0115 order word, or -1 past the end. */
int dm1_v1_f0115_ordered_cell_pc34(unsigned orderWord, int position);

/* 0 for an ordinary square, 1 behind the door frame, 2 in front of it. */
int dm1_v1_f0115_door_pass_pc34(unsigned orderWord);

/* relSide and relForward place the square in the view. Returns the number
 * of steps written, in drawing order. */
int dm1_v1_f0115_creature_steps_pc34(
    const DM1_F0115CreatureGroupPc34 *group, int partyDirection,
    int relForward, int relSide, unsigned orderWord,
    DM1_F0115CreatureStepPc34 steps[DM1_F0115_CREATURE_MAX_STEPS]);

/* G2033: the C3200 row of a visible square, or -1 where F0115 draws no
 * creatures at all. */
int dm1_v1_f0115_creature_row_pc34(int relForward, int relSide);

/* GRAPHICS.DAT item 696, zones C3200..C3394. The y coordinate is the last
 * bitmap row drawn. Returns 0 for a zone that the original left empty. */
int dm1_v1_f0115_creature_zone_pc34(int coordinateSet, int row, int viewCell,
                                    int *outX, int *outY);

#endif
