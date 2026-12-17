#include "csb_v1_keyboard_commands_pc34_compat.h"
#include <stdio.h>
int main(void) {
    M12_MenuInput input = M12_MENU_INPUT_NONE;
    int fail = 0;
    if (!CSB_V1_KeyboardCommandToMenuInputPc34Compat(CSB_V1_KEYBOARD_KEY_DELETE, 0, &input)
        || input != M12_MENU_INPUT_TURN_LEFT) { fprintf(stderr, "Delete failed\n"); ++fail; }
    if (!CSB_V1_KeyboardCommandToMenuInputPc34Compat(CSB_V1_KEYBOARD_KEY_HELP, 0, &input)
        || input != M12_MENU_INPUT_TURN_RIGHT) { fprintf(stderr, "Help failed\n"); ++fail; }
    return fail != 0;
}
