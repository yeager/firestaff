#include "csb_v1_command_input_geometry_pc34_compat.h"

#include "dm1_v1_mouse_routes_pc34_compat.h"

#include <string.h>

const char* CSB_V1_CommandInputGeometrySourceEvidencePc34Compat(void)
{
    return "ReDMCSB COMMAND.C G0448_as_Graphic561_SecondaryMouseInput_Movement; "
           "F0358_COMMAND_GetCommandFromMouseInput_CPSC; "
           "F0359_COMMAND_ProcessClick_CPSC; "
           "F0380_COMMAND_ProcessQueue_CPSC; "
           "CLIKMENU.C F0365/F0366 C001-C006";
}

int CSB_V1_CommandInputGeometryFromPointerPc34Compat(
    int screen_x,
    int screen_y,
    int button_mask,
    CSB_V1_CommandInputGeometryResultPc34Compat* out_result)
{
    CSB_V1_CommandInputGeometryResultPc34Compat result;
    int coordinate_space = DM1_V1_MOUSE_SPACE_NONE_PC34;
    int command;

    if (!out_result) {
        return 0;
    }
    memset(&result, 0, sizeof(result));
    result.input = M12_MENU_INPUT_NONE;

    if ((button_mask & DM1_V1_MOUSE_MASK_LEFT_PC34) == 0) {
        *out_result = result;
        return 0;
    }

    command = DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
        DM1_V1_MOUSE_LIST_MOVEMENT_PC34,
        screen_x,
        screen_y,
        button_mask,
        &coordinate_space,
        &result.zone_id);
    if (coordinate_space != DM1_V1_MOUSE_SPACE_SCREEN_PC34) {
        *out_result = result;
        return 0;
    }

    switch (command) {
    case 1: result.input = M12_MENU_INPUT_TURN_LEFT; break;
    case 2: result.input = M12_MENU_INPUT_TURN_RIGHT; break;
    case 3: result.input = M12_MENU_INPUT_UP; break;
    case 4: result.input = M12_MENU_INPUT_STRAFE_RIGHT; break;
    case 5: result.input = M12_MENU_INPUT_DOWN; break;
    case 6: result.input = M12_MENU_INPUT_STRAFE_LEFT; break;
    default:
        *out_result = result;
        return 0;
    }

    result.matched = 1;
    result.command = command;
    *out_result = result;
    return 1;
}

int CSB_V1_NativeMovementFromPointer(
    int screen_x, int screen_y, int button_mask,
    CSB_V1_CommandInputGeometryResultPc34Compat *out_result)
{
    /* ReDMCSB COMMAND.C G0448, S20/S21 and F31E. The turn boxes extend to
     * x=261 and x=318, beyond the PC34 arrow rectangles. */
    static const struct {
        int left, right, top, bottom, command, zone;
        M12_MenuInput input;
    } boxes[] = {
        {234, 261, 125, 145, 1, 68, M12_MENU_INPUT_TURN_LEFT},
        {263, 289, 125, 145, 3, 70, M12_MENU_INPUT_UP},
        {291, 318, 125, 145, 2, 69, M12_MENU_INPUT_TURN_RIGHT},
        {234, 261, 147, 167, 6, 73, M12_MENU_INPUT_STRAFE_LEFT},
        {263, 289, 147, 167, 5, 72, M12_MENU_INPUT_DOWN},
        {291, 318, 147, 167, 4, 71, M12_MENU_INPUT_STRAFE_RIGHT}
    };
    unsigned int i;
    if (!out_result) return 0;
    memset(out_result, 0, sizeof(*out_result));
    out_result->input = M12_MENU_INPUT_NONE;
    if (!(button_mask & DM1_V1_MOUSE_MASK_LEFT_PC34)) return 0;
    for (i = 0; i < sizeof(boxes) / sizeof(boxes[0]); ++i) {
        if (screen_x < boxes[i].left || screen_x > boxes[i].right ||
            screen_y < boxes[i].top || screen_y > boxes[i].bottom) continue;
        out_result->matched = 1;
        out_result->command = boxes[i].command;
        out_result->zone_id = boxes[i].zone;
        out_result->input = boxes[i].input;
        return 1;
    }
    return 0;
}

int CSB_V1_CommandInputGeometryProcessPointerPc34Compat(
    CSB_V1_RuntimeProfile* profile,
    int screen_x,
    int screen_y,
    int button_mask,
    int disabled_movement_ticks,
    int projectile_disabled_movement_ticks,
    int last_projectile_disabled_movement_direction,
    CSB_V1_CommandInputGeometryResultPc34Compat* out_geometry,
    CSB_V1_InputCommandBridgeResult* out_bridge)
{
    CSB_V1_CommandInputGeometryResultPc34Compat geometry;
    CSB_V1_InputCommandBridgeResult bridge;
    int dispatch;

    if (!profile || !out_geometry || !out_bridge) {
        return -1;
    }
    memset(&geometry, 0, sizeof(geometry));
    memset(&bridge, 0, sizeof(bridge));
    geometry.input = M12_MENU_INPUT_NONE;

    /* ReDMCSB COMMAND.C F0358 resolves a G0448 movement box before F0359
     * queues C001..C006.  F0380 later dispatches that exact command.  Keep
     * the pointer route and the source keyboard queue bound together rather
     * than minting a separate host-only movement path. */
    if (!CSB_V1_CommandInputGeometryFromPointerPc34Compat(
            screen_x, screen_y, button_mask, &geometry)) {
        *out_geometry = geometry;
        *out_bridge = bridge;
        return 0;
    }

    dispatch = CSB_V1_InputCommandBridge_ProcessMenuInputPc34Compat(
        profile,
        geometry.input,
        screen_x,
        screen_y,
        disabled_movement_ticks,
        projectile_disabled_movement_ticks,
        last_projectile_disabled_movement_direction,
        &bridge);
    *out_geometry = geometry;
    *out_bridge = bridge;
    return dispatch;
}

int CSB_V1_AtariMovementFromPointer(
    int screen_x, int screen_y, int button_mask,
    CSB_V1_CommandInputGeometryResultPc34Compat *out_result)
{
    return CSB_V1_NativeMovementFromPointer(screen_x, screen_y, button_mask,
                                           out_result);
}

int CSB_V1_AtariInventoryControlFromPointer(
    int viewport_x, int viewport_y, int screen_x, int screen_y,
    int *out_command)
{
    /* ReDMCSB COMMAND.C G0449:412-414 uses literal Atari screen
     * coordinates. COORD.C G2067/G2068 places its viewport at (0,33).
     * These boxes do not come from the PC34 C562/C564/C566 zones. */
    static const struct { int command, left, right; } boxes[] = {
        {140, 174, 182}, {145, 188, 204}, {11, 210, 218}
    };
    int x = screen_x - viewport_x;
    int y = screen_y - viewport_y;
    unsigned int i;
    if (out_command) *out_command = 0;
    if (y < 3 || y > 11) return 0;
    for (i = 0; i < sizeof(boxes) / sizeof(boxes[0]); ++i) {
        if (x >= boxes[i].left && x <= boxes[i].right) {
            if (out_command) *out_command = boxes[i].command;
            return 1;
        }
    }
    return 0;
}

int CSB_V1_AtariChampionStatusCommandFromPointer(
    int champion_index, int inventory_ordinal, int candidate_ordinal,
    int local_x, int screen_y)
{
    /* COMMAND.C F0380:2158-2161 rejects G0299. CLIKCHAM.C F0367
     * resolves the selected inventory first, then G0455's name and
     * two hand boxes from COMMAND.C:204-215. */
    if (champion_index < 0 || champion_index >= 4 || candidate_ordinal ||
        local_x < 0 || local_x > 42 || screen_y < 0 || screen_y > 28)
        return 0;
    if (inventory_ordinal == champion_index + 1 || screen_y <= 6)
        return 16 + champion_index;
    if (screen_y >= 10 && screen_y <= 25) {
        if (local_x >= 4 && local_x <= 19) return 20 + 2 * champion_index;
        if (local_x >= 24 && local_x <= 39) return 21 + 2 * champion_index;
    }
    return 0;
}
