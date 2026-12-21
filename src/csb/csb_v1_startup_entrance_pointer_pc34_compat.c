#include "firestaff/csb/v1/startup_entrance_pointer_pc34_compat.h"

static CSB_V1_StartupEntrancePointerAction_PC34
csb_v1_startup_entrance_pointer_action_for_command(unsigned int command_id)
{
    switch (command_id) {
        case 200u:
            return CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_ENTER_DUNGEON_PC34;
        case 201u:
            return CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_ENTER_BONUS_DUNGEON_PC34;
        case 202u:
            return CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_RESUME_PC34;
        case 203u:
            return CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_DRAW_CREDITS_PC34;
        case 216u:
            return CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_QUIT_PC34;
        default:
            return CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34;
    }
}

int csb_v1_startup_entrance_pointer_action_pc34(
    int credits_active,
    int x,
    int y,
    unsigned int button_mask,
    CSB_V1_StartupEntrancePointerAction_PC34 *out_action)
{
    EntranceMouseRouteCompat route;
    CSB_V1_StartupEntrancePointerAction_PC34 action =
        CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34;

    if (!out_action) {
        return 0;
    }
    *out_action = CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34;
    if (credits_active) {
        return 1;
    }
    if (button_mask & 1u) {
        button_mask |= ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT;
    }
    if (!ENTRANCE_Compat_HitTestMouseRoute(
            x,
            y,
            button_mask,
            &route)) {
        return 0;
    }
    action = csb_v1_startup_entrance_pointer_action_for_command(
        route.commandId);
    *out_action = action;
    return action != CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34;
}

int csb_v1_startup_entrance_command_for_pointer_action_pc34(
    CSB_V1_StartupEntrancePointerAction_PC34 action)
{
    switch (action) {
        case CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_ENTER_DUNGEON_PC34:
            return 200;
        case CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_ENTER_BONUS_DUNGEON_PC34:
            return 201;
        case CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_RESUME_PC34:
            return 202;
        case CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_DRAW_CREDITS_PC34:
            return 203;
        case CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_QUIT_PC34:
            return 216;
        case CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34:
        default:
            return 0;
    }
}

int csb_v1_startup_entrance_command_for_pointer_pc34(
    int credits_active,
    int x,
    int y,
    unsigned int button_mask,
    int *out_command)
{
    CSB_V1_StartupEntrancePointerAction_PC34 action =
        CSB_V1_STARTUP_ENTRANCE_POINTER_ACTION_NONE_PC34;
    int handled = csb_v1_startup_entrance_pointer_action_pc34(
        credits_active,
        x,
        y,
        button_mask,
        &action);
    int command =
        csb_v1_startup_entrance_command_for_pointer_action_pc34(action);

    if (out_command) {
        *out_command = command;
    }
    return handled;
}

const char *csb_v1_startup_entrance_pointer_source_evidence_pc34(void)
{
    return "ReDMCSB ENTRANCE.C F0806/F0438 entrance mouse-command startup; "
           "shared entrance_mouse_routes_pc34_compat command ids";
}

/* COMMAND.C G0445/F0673 resolves C407/C409/C434/C411 through
 * COORD.C F0638/F0635. F31E/J C696 uses a type-1 top-left anchor
 * or type-4 bottom-left anchor against a type-9 parent rectangle.
 * The selected language owns these coordinates. */
typedef struct {
    unsigned type, parent;
    int x, y;
} CSB_F31PointerRecord;

static unsigned f31_pointer_u16(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static int f31_pointer_record(const unsigned char *data, size_t size,
                              unsigned wanted, CSB_F31PointerRecord *out)
{
    if (!data || !out || size < 4 || f31_pointer_u16(data) != 0xfc0du) return 0;
    unsigned ranges = f31_pointer_u16(data + 2);
    if (!ranges || ranges > (size - 4u) / 4u) return 0;
    size_t at = 4u + (size_t)ranges * 4u;
    int found = 0;
    for (unsigned r = 0; r < ranges; ++r) {
        unsigned first = f31_pointer_u16(data + 4u + r * 4u);
        unsigned last = f31_pointer_u16(data + 6u + r * 4u);
        if (last < first || last > 32767u ||
            (size_t)(last - first + 1u) > (size - at) / 8u) return 0;
        for (unsigned i = first; i <= last; ++i, at += 8u) {
            if (i != wanted) continue;
            if (found) return 0;
            out->type = f31_pointer_u16(data + at);
            out->parent = f31_pointer_u16(data + at + 2u);
            out->x = (short)f31_pointer_u16(data + at + 4u);
            out->y = (short)f31_pointer_u16(data + at + 6u);
            found = 1;
        }
    }
    return found;
}

int csb_v1_startup_entrance_command_for_fmtowns_pointer_pc34(
    const unsigned char *layout, size_t size, int credits_active,
    int x, int y, unsigned int button_mask, int *out_command)
{
    static const unsigned zones[] = {407u, 407u, 409u, 434u, 411u};
    static const unsigned parents[] = {406u, 406u, 408u, 433u, 410u};
    static const unsigned masks[] = {2u, 16u, 2u, 2u, 2u};
    static const int commands[] = {200, 201, 202, 216, 203};
    if (!out_command) return 0;
    *out_command = 0;
    if (credits_active) return 1; /* Credits consumes the click as dismiss. */
    if (!button_mask) return 0;
    if (button_mask & 1u) button_mask |= 2u;
    for (unsigned i = 0; i < sizeof(zones) / sizeof(zones[0]); ++i) {
        CSB_F31PointerRecord point, box, screen, root;
        if (!(button_mask & masks[i])) continue;
        if (!f31_pointer_record(layout, size, zones[i], &point) ||
            point.parent != parents[i] ||
            point.type != (zones[i] == 411u ? 4u : 1u) ||
            !f31_pointer_record(layout, size, point.parent, &box) ||
            box.type != 9u || box.parent != 2u ||
            !f31_pointer_record(layout, size, 2u, &screen) ||
            screen.type != 1u || screen.parent != 1u ||
            screen.x != 0 || screen.y != 0 ||
            !f31_pointer_record(layout, size, 1u, &root) ||
            root.type != 9u || root.parent != 0u ||
            root.x != 320 || root.y != 200 ||
            box.x <= 0 || box.y <= 0 || box.x > 320 || box.y > 200)
            return 0;
        int left = point.x, top = point.y;
        if (point.type == 4u) top -= box.y - 1;
        if (left < 0 || top < 0 || left + box.x > 320 || top + box.y > 200)
            return 0;
        if (x >= left && x < left + box.x && y >= top && y < top + box.y) {
            *out_command = commands[i];
            return 1;
        }
    }
    return 0;
}
