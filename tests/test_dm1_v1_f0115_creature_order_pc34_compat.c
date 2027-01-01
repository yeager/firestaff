/* DUNVIEW.C F0115 on PC 3.4: which members of a group are drawn after which
 * cell of a square, and at which GRAPHICS.DAT item 696 point. */
#undef NDEBUG
#include "dm1_v1_f0115_creature_order_pc34_compat.h"

#include <assert.h>
#include <stdio.h>

enum {
    ORDER_ALL = 0x3421, /* back left, back right, front right, front left */
    ORDER_PASS1 = 0x0218,
    ORDER_PASS2 = 0x0349
};

static void check(const DM1_F0115CreatureStepPc34 *step, int position,
                  int member, int facing, int cell)
{
    assert(step->position == position);
    assert(step->member == member);
    assert(step->facing == facing);
    assert(step->viewCell == cell);
}

int main(void)
{
    DM1_F0115CreatureStepPc34 s[DM1_F0115_CREATURE_MAX_STEPS];
    /* Members 0..3 in absolute cells 2, 0, 3, 1 facing 0, 1, 2, 3. */
    DM1_F0115CreatureGroupPc34 four = {0, 3, 0x72, 0xe4, 0};
    DM1_F0115CreatureGroupPc34 pair = {1, 1, 0, 0, 0};
    DM1_F0115CreatureGroupPc34 one = {0, 0, DM1_F0115_CELLS_CENTERED, 2, 0};
    int x, y, set, row, cell;

    assert(dm1_v1_f0115_door_pass_pc34(ORDER_ALL) == 0);
    assert(dm1_v1_f0115_door_pass_pc34(ORDER_PASS1) == 1);
    assert(dm1_v1_f0115_door_pass_pc34(ORDER_PASS2) == 2);
    assert(dm1_v1_f0115_ordered_cell_pc34(ORDER_ALL, 0) == 0);
    assert(dm1_v1_f0115_ordered_cell_pc34(ORDER_ALL, 2) == 3);
    assert(dm1_v1_f0115_ordered_cell_pc34(ORDER_PASS2, 0) == 3);
    assert(dm1_v1_f0115_ordered_cell_pc34(ORDER_PASS2, 2) == -1);

    /* A member is found by the cell it stands in, not by its number. */
    assert(dm1_v1_f0115_creature_steps_pc34(&four, 0, 1, 0, ORDER_ALL, s) == 4);
    check(&s[0], 0, 1, 1, 0);
    check(&s[1], 1, 3, 3, 1);
    check(&s[2], 2, 2, 2, 3);
    check(&s[3], 3, 0, 0, 2);
    /* The view turns with the party. */
    assert(dm1_v1_f0115_creature_steps_pc34(&four, 2, 1, 0, ORDER_ALL, s) == 4);
    check(&s[0], 0, 0, 0, 0);
    /* A door square is drawn in two halves with the panel between them. */
    assert(dm1_v1_f0115_creature_steps_pc34(&four, 0, 1, 0, ORDER_PASS1, s) == 2);
    assert(s[0].viewCell == 0 && s[1].viewCell == 1);
    assert(dm1_v1_f0115_creature_steps_pc34(&four, 0, 1, 0, ORDER_PASS2, s) == 2);
    assert(s[0].viewCell == 3 && s[1].viewCell == 2);
    /* PC 3.4 never draws quarter-square creatures beside the party. */
    assert(dm1_v1_f0115_creature_steps_pc34(&four, 0, 0, -1, 0x0002, s) == 0);
    /* Atari ST and Amiga 2.x do. */
    four.quarterBesideParty = 1;
    assert(dm1_v1_f0115_creature_steps_pc34(&four, 0, 0, -1, 0x0002, s) == 1);
    check(&s[0], 0, 3, 3, 1);
    four.quarterBesideParty = 0;

    /* A lone creature in the middle is drawn once, after the last cell and
     * on a door square only in front of the panel. */
    assert(dm1_v1_f0115_creature_steps_pc34(&one, 0, 2, 0, ORDER_ALL, s) == 1);
    check(&s[0], 3, 0, 2, 4);
    assert(dm1_v1_f0115_creature_steps_pc34(&one, 0, 2, 0, ORDER_PASS1, s) == 0);
    assert(dm1_v1_f0115_creature_steps_pc34(&one, 0, 2, 0, ORDER_PASS2, s) == 1);
    assert(s[0].viewCell == 4);

    /* Two half-square creatures side by side, both facing south and seen
     * from the front: they are drawn together, next to each other. */
    pair.cells = 0x4; /* members in cells 0 (north-west) and 1 */
    pair.directions = 0xa;
    assert(dm1_v1_f0115_creature_steps_pc34(&pair, 0, 1, 0, ORDER_ALL, s) == 2);
    check(&s[0], 3, 1, 2, 1);
    check(&s[1], 3, 0, 2, 0);
    /* The same pair seen by a party looking east: the eastern member is
     * the far one and comes first. */
    assert(dm1_v1_f0115_creature_steps_pc34(&pair, 1, 1, 0, ORDER_ALL, s) == 2);
    check(&s[0], 1, 1, 2, 2);
    check(&s[1], 3, 0, 2, 4);

    /* Beside the corridor only two cells are visited. The cell counter is 1
     * at the first of them, so a pair of worms seen from the front waits for
     * the second and is not lost. */
    assert(dm1_v1_f0115_creature_steps_pc34(&pair, 0, 1, -1, 0x0032, s) == 2);
    assert(s[0].position == 1 && s[1].position == 1 && s[0].viewCell != s[1].viewCell);
    assert(dm1_v1_f0115_creature_steps_pc34(&pair, 0, 1, 1, 0x0041, s) == 2);
    assert(s[0].position == 1 && s[1].position == 1 && s[0].viewCell != s[1].viewCell);

    assert(dm1_v1_f0115_creature_steps_pc34(&four, 0, 1, 0, 0, s) == 0);

    assert(dm1_v1_f0115_creature_row_pc34(3, 0) == 0);
    assert(dm1_v1_f0115_creature_row_pc34(3, -2) == 3);
    assert(dm1_v1_f0115_creature_row_pc34(2, 1) == 7);
    assert(dm1_v1_f0115_creature_row_pc34(1, -1) == 9);
    assert(dm1_v1_f0115_creature_row_pc34(0, 1) == 12);
    assert(dm1_v1_f0115_creature_row_pc34(0, 0) == -1);
    assert(dm1_v1_f0115_creature_row_pc34(2, 2) == -1);

    /* tools/verify_v1_viewport_source_zone_tables.py compares all points. */
    assert(dm1_v1_f0115_creature_zone_pc34(0, 8, 4, &x, &y) && x == 112 && y == 111);
    assert(dm1_v1_f0115_creature_zone_pc34(0, 9, 4, &x, &y) && x == -21 && y == 111);
    assert(dm1_v1_f0115_creature_zone_pc34(2, 2, 0, &x, &y) && x == 159 && y == 59);
    assert(!dm1_v1_f0115_creature_zone_pc34(0, 11, 0, &x, &y));
    assert(!dm1_v1_f0115_creature_zone_pc34(3, 0, 0, &x, &y));
    /* The point of a lane is always on that side of the centre square. */
    for (set = 0; set < 3; ++set)
        for (row = 0; row < 12; ++row)
            for (cell = 0; cell < 5; ++cell) {
                static const signed char side[13] =
                    {0, -1, 1, -1, 1, 0, -1, 1, 0, -1, 1, -1, 1};
                if (!side[row] ||
                    !dm1_v1_f0115_creature_zone_pc34(set, row, cell, &x, &y))
                    continue;
                assert(side[row] < 0 ? x < 112 : x > 112);
            }
    puts("PASS: DM1 PC 3.4 F0115 creature order and points");
    return 0;
}
