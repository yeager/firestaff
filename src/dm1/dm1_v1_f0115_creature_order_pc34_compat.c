#include "dm1_v1_f0115_creature_order_pc34_compat.h"

int dm1_v1_f0115_door_pass_pc34(unsigned orderWord)
{
    return (orderWord & 8u) ? (int)(orderWord & 1u) + 1 : 0;
}

int dm1_v1_f0115_ordered_cell_pc34(unsigned orderWord, int position)
{
    unsigned nibble;
    if (position < 0 || position > 3) return -1;
    if (orderWord & 8u) orderWord >>= 4;
    nibble = (orderWord >> (position * 4)) & 15u;
    return nibble >= 1u && nibble <= 4u ? (int)nibble - 1 : -1;
}

/* GROUP.C:69-107 F0176, searching from the last member. A half-square
 * creature also fills the neighbouring cell that lies along its body. */
static int member_in_cell(const DM1_F0115CreatureGroupPc34 *group, int cell)
{
    int member;
    if (group->cells == DM1_F0115_CELLS_CENTERED) return 0;
    if (group->size == 1 && ((int)(group->directions & 1u) == (cell & 1)))
        cell = (cell + 3) & 3;
    for (member = group->lastMember; member >= 0; --member) {
        const int own = (int)((group->cells >> (member * 2)) & 3u);
        if (own == cell || (group->size == 1 && own == ((cell + 1) & 3)))
            return member;
    }
    return -1;
}

static int facing_of(const DM1_F0115CreatureGroupPc34 *group, int member)
{
    return (int)((group->directions >> (member * 2)) & 3u);
}

int dm1_v1_f0115_creature_steps_pc34(
    const DM1_F0115CreatureGroupPc34 *group, int partyDirection,
    int relForward, int relSide, unsigned orderWord,
    DM1_F0115CreatureStepPc34 steps[DM1_F0115_CREATURE_MAX_STEPS])
{
    const int pass = dm1_v1_f0115_door_pass_pc34(orderWord);
    int count = 0;
    int position;

    if (!group || !steps || !orderWord || group->lastMember < 0 ||
        group->lastMember > 3 || group->size < 0 || group->size > 2) return 0;
    partyDirection &= 3;
    for (position = 0; position < 4; ++position) {
        const int cell = dm1_v1_f0115_ordered_cell_pc34(orderWord, position);
        const int next = dm1_v1_f0115_ordered_cell_pc34(orderWord, position + 1);
        const int last = next < 0;
        /* 5202: this cell ends the back row. The counter is already 1 at
         * the first cell. */
        const int endsBackRow = (cell <= 1 || position == 0) &&
            (last || next >= 2);
        int member, facing, sideView, viewCell;
        int completed = 0;
        int partner = -1;

        if (cell < 0) break;
        member = member_in_cell(group, (cell + partyDirection) & 3);
        /* 5235-5237: a half-square creature covers two cells but is
         * recorded in one of them. */
        if (member < 0 && group->size != 1) continue;
        facing = facing_of(group, member < 0 ? 0 : member);
        sideView = (partyDirection - facing) & 1;
        viewCell = cell;

        if (group->cells == DM1_F0115_CELLS_CENTERED) {
            /* 5244-5256: above every floor object of the square. */
            if (!last || pass == 1) continue;
            viewCell = group->size == 1 && sideView ? 3 : 4;
            completed = 1;
        } else if (group->size == 1 && (endsBackRow || last || member < 0)) {
            if (endsBackRow && pass != 2) {
                if (member < 0 || !sideView) continue;
                viewCell = 2;
            } else {
                if (pass == 1 || !last) continue;
                if (sideView) {
                    if (member < 0) continue;
                    viewCell = 4;
                } else {
                    int groupCell;
                    completed = 1;
                    if (member < 0) member = 0;
                    groupCell = (int)((group->cells >> (member * 2)) & 3u);
                    viewCell = groupCell == partyDirection ||
                        groupCell == ((partyDirection + 3) & 3) ? 0 : 1;
                    if (group->lastMember > 0) partner = !member;
                }
            }
        } else if (group->size != 0) {
            continue;
        }
        /* 5295: beside the party F0125/F0126 visit view cell 1 or 0, while
         * PC 3.4 tests for 2 or 3. It therefore never draws quarter-square
         * creatures there. Keep that behaviour. */
        if (group->size == 0 && relForward == 0 && !group->quarterBesideParty &&
            ((relSide < 0 && viewCell != 2) ||
             (relSide > 0 && viewCell != 3))) {
            if (completed) break;
            continue;
        }
        steps[count].position = position;
        steps[count].member = member;
        steps[count].facing = facing;
        steps[count].viewCell = viewCell;
        ++count;
        if (partner >= 0) {
            /* 5635-5643: the pair shares the direction that was tested. */
            steps[count] = steps[count - 1];
            steps[count].member = partner;
            steps[count].viewCell = !viewCell;
            ++count;
        }
        if (completed) break;
    }
    return count;
}

int dm1_v1_f0115_creature_row_pc34(int relForward, int relSide)
{
    switch (relForward) {
        case 3:
            switch (relSide) {
                case 0: return 0;
                case -1: return 1;
                case 1: return 2;
                case -2: return 3;
                case 2: return 4;
                default: return -1;
            }
        case 2: return relSide == 0 ? 5 : relSide == -1 ? 6 : relSide == 1 ? 7 : -1;
        case 1: return relSide == 0 ? 8 : relSide == -1 ? 9 : relSide == 1 ? 10 : -1;
        case 0: return relSide == -1 ? 11 : relSide == 1 ? 12 : -1;
        default: return -1;
    }
}

int dm1_v1_f0115_creature_zone_pc34(int coordinateSet, int row, int viewCell,
                                    int *outX, int *outY)
{
    static const short zones[3][13][5][2] = {
        {
            {{97, 67}, {125, 67}, {129, 72}, {95, 72}, {112, 72}},
            {{35, 68}, {63, 68}, {58, 72}, {27, 72}, {45, 72}},
            {{157, 68}, {181, 67}, {200, 72}, {166, 72}, {179, 72}},
            {{-29, 70}, {3, 68}, {-2, 72}, {-40, 70}, {-15, 72}},
            {{219, 68}, {251, 70}, {267, 70}, {226, 70}, {239, 72}},
            {{92, 83}, {131, 83}, {132, 90}, {91, 90}, {112, 85}},
            {{4, 83}, {46, 83}, {35, 90}, {-20, 90}, {20, 85}},
            {{177, 83}, {224, 83}, {243, 90}, {189, 90}, {205, 85}},
            {{83, 106}, {141, 106}, {148, 119}, {76, 119}, {112, 111}},
            {{-54, 103}, {18, 108}, {1, 119}, {-99, 119}, {-21, 111}},
            {{207, 109}, {277, 103}, {321, 119}, {223, 119}, {244, 111}},
            {{0, 0}, {-33, 135}, {0, 0}, {0, 0}, {0, 0}},
            {{256, 135}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}
        },
        {
            {{94, 73}, {128, 73}, {112, 70}, {112, 70}, {112, 73}},
            {{28, 73}, {58, 73}, {49, 70}, {45, 70}, {49, 73}},
            {{166, 73}, {198, 73}, {175, 70}, {179, 70}, {178, 73}},
            {{-40, 75}, {-2, 73}, {-11, 70}, {-15, 70}, {-10, 70}},
            {{226, 73}, {264, 75}, {235, 70}, {239, 70}, {233, 73}},
            {{91, 90}, {132, 90}, {112, 83}, {112, 85}, {112, 89}},
            {{-20, 90}, {35, 90}, {25, 83}, {20, 85}, {26, 89}},
            {{189, 90}, {243, 90}, {199, 83}, {205, 85}, {203, 89}},
            {{81, 119}, {142, 119}, {112, 105}, {112, 111}, {112, 119}},
            {{-97, 119}, {1, 119}, {-16, 105}, {-30, 111}, {-21, 119}},
            {{223, 119}, {321, 119}, {239, 105}, {253, 111}, {246, 119}},
            {{-115, 130}, {-17, 130}, {-43, 121}, {-53, 126}, {-44, 130}},
            {{240, 130}, {338, 130}, {266, 121}, {276, 126}, {266, 130}}
        },
        {
            {{95, 59}, {127, 59}, {129, 61}, {93, 61}, {112, 60}},
            {{39, 59}, {63, 59}, {58, 61}, {25, 61}, {45, 60}},
            {{159, 59}, {185, 59}, {201, 61}, {166, 61}, {179, 60}},
            {{-29, 59}, {3, 59}, {-2, 61}, {-40, 61}, {-15, 60}},
            {{219, 59}, {251, 59}, {267, 61}, {226, 61}, {239, 60}},
            {{92, 65}, {131, 65}, {132, 67}, {91, 67}, {112, 66}},
            {{-1, 65}, {46, 65}, {35, 67}, {-20, 67}, {20, 66}},
            {{177, 65}, {224, 65}, {243, 67}, {189, 67}, {205, 66}},
            {{83, 79}, {141, 79}, {148, 85}, {76, 85}, {112, 81}},
            {{-54, 79}, {18, 79}, {1, 85}, {-99, 85}, {-21, 81}},
            {{207, 79}, {277, 79}, {321, 85}, {223, 85}, {244, 81}},
            {{0, 0}, {-33, 96}, {0, 0}, {0, 0}, {0, 0}},
            {{256, 96}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}
        }
    };
    const short *zone;
    if (coordinateSet < 0 || coordinateSet > 2 || row < 0 || row > 12 ||
        viewCell < 0 || viewCell > 4) return 0;
    zone = zones[coordinateSet][row][viewCell];
    if (!zone[0] && !zone[1]) return 0;
    if (outX) *outX = zone[0];
    if (outY) *outY = zone[1];
    return 1;
}
