#include "csb_v1_command_input_geometry_pc34_compat.h"
#include <stdio.h>

int main(void)
{
    /* ReDMCSB COMMAND.C:109-114, inclusive screen coordinates. */
    static const struct {
        int left, right, top, bottom, command;
        M12_MenuInput input;
    } boxes[] = {
        {234,261,125,145,1,M12_MENU_INPUT_TURN_LEFT},
        {263,289,125,145,3,M12_MENU_INPUT_UP},
        {291,318,125,145,2,M12_MENU_INPUT_TURN_RIGHT},
        {234,261,147,167,6,M12_MENU_INPUT_STRAFE_LEFT},
        {263,289,147,167,5,M12_MENU_INPUT_DOWN},
        {291,318,147,167,4,M12_MENU_INPUT_STRAFE_RIGHT}
    };
    CSB_V1_CommandInputGeometryResultPc34Compat r;
    unsigned i;
    for (i = 0; i < sizeof(boxes)/sizeof(boxes[0]); ++i) {
        for (int y = boxes[i].top; y <= boxes[i].bottom; ++y) {
            for (int x = boxes[i].left; x <= boxes[i].right; ++x) {
                if (!CSB_V1_AtariMovementFromPointer(x,y,2,&r) ||
                    r.command != boxes[i].command || r.input != boxes[i].input)
                    return fprintf(stderr,"miss at %d,%d\n",x,y), 1;
            }
        }
        if (CSB_V1_AtariMovementFromPointer(boxes[i].left,boxes[i].top,1,&r))
            return 2;
    }
    for (int x = 230; x <= 319; ++x)
        if (CSB_V1_AtariMovementFromPointer(x,146,2,&r)) return 3;
    if (CSB_V1_AtariMovementFromPointer(262,130,2,&r) ||
        CSB_V1_AtariMovementFromPointer(290,130,2,&r)) return 4;
    /* Every other screen pixel must remain unclaimed by G0448. */
    for (int y = 0; y < 200; ++y) {
        for (int x = 0; x < 320; ++x) {
            int expected = 0;
            for (i = 0; i < sizeof(boxes)/sizeof(boxes[0]); ++i)
                if (x >= boxes[i].left && x <= boxes[i].right &&
                    y >= boxes[i].top && y <= boxes[i].bottom)
                    expected = 1;
            if (!!CSB_V1_AtariMovementFromPointer(x,y,2,&r) != expected)
                return fprintf(stderr,"unexpected hit at %d,%d\n",x,y), 5;
        }
    }
    /* F31E CDATA C696 has the same full-size native rectangles.
     * Check every pixel including the turn areas beyond PC34's width. */
    for (i = 0; i < sizeof(boxes)/sizeof(boxes[0]); ++i)
        for (int y = boxes[i].top; y <= boxes[i].bottom; ++y)
            for (int x = boxes[i].left; x <= boxes[i].right; ++x)
                if (!CSB_V1_NativeMovementFromPointer(x,y,2,&r) ||
                    r.command != boxes[i].command || r.input != boxes[i].input)
                    return fprintf(stderr,"native miss at %d,%d\n",x,y), 6;
    return 0;
}
