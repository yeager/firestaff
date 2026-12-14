#include "dm1_v1_input_command_queue_pc34_compat.h"
#include "menu_input_m12.h"
#include <string.h>

/* Source lock (ReDMCSB WIP20210206, Toolchains/Common/Source):
 * - COMMAND.C:72-84 and 375-405 source-order active mouse tables: G0447 primary interface is searched before G0448 movement/viewport/right-button secondary.
 * - COMMAND.C:106-121 G0448 movement mouse rows for C001/C003/C002/C006/C005/C004/C080/C083.
 * - COMMAND.C:252-260 / 272-305 legacy ST/Amiga movement keyboard rows still covered for shared-route probes.
 * - COMMAND.C:579-610 MEDIA707_I34E_I34M primary interface keyboard rows use 0x0002..0x0005, 0x081F, and 1.
 * - COMMAND.C:636-685 MEDIA707_I34E_I34M movement keyboard rows use 0x004B..0x0051.
 * - IO2.C:27-61 F0540_INPUT_Crawcin reads IODRV_00_GetKeyboardInput and normalizes shifted PC-34 arrow scancodes to the same 0x004B/0x004C/0x004D/0x004F/0x0050/0x0051 command-table codes.
 * - COMMAND.C:1379-1449 F0358 hit matcher walks mouse rows, checks button mask, returns command.
 * - COMMAND.C:1452-1661 / 2831-2928 F0359 queues mouse commands; if locked it records G0436..G0439 pending click, otherwise enqueues command/x/y.
 * - COMMAND.C:1692-1707 F0360 replays one pending click after unlock.
 * - COMMAND.C:729-812 and COMMAND.C:1709-1813 F0361 queues primary/secondary keyboard commands while G2153_i_QueuedCommandsCount < C5, then replays pending click; DEFS.H:3263-3264 gives PC-34 queue storage size 8 and DEFS.H:3507 defines C5.
 * - DEFS.H:3263-3264 sets M529_COMMAND_QUEUE_SIZE to 8 for later I34 builds; COMMAND.C:1506-1511 lets release/stop mouse events use the queue while regular events stop at C5 and reserve two slots.
 * - COMMAND.C:1632-1638 maps C33 leave-champion-icon to C129 and C04
 *   left-button-up to C254 before normal mouse-table lookup; COMMAND.C:2129-2147
 *   and 2169-2171 dispatch those release/stop commands before movement.
 * - COMMAND.C:2045-2156 F0380 locks, checks empty/movement-disabled gate, dequeues one command, replays pending click, dispatches turns to F0365 and moves to F0366.
 * - COMMAND.C:1304-1377 F0357 flushes queued input after blocked movement and preserves later-platform release/stop commands.
 * - CLIKMENU.C:142-174 F0365 executes turn boundaries; CLIKMENU.C:180-330 F0366 executes move boundaries.
 */

#define DM1_V1_QUEUE_MAX_REGULAR 5u
#define DM1_V1_QUEUE_MAX_RESERVED 7u

int DM1_V1_InputSourceIsActivePc34Compat(int active, const char* sourceId)
{
    return active && sourceId && strcmp(sourceId, "dm1") == 0;
}

int DM1_V1_InputMenuTokenIsImmediateTurnPc34Compat(int menuInput)
{
    /* ReDMCSB: CLIKMENU.C F0365 lines 142-180 dispatches C001/C002
     * turns immediately; COMMAND.C F0380 lines 2095-2100 only holds
     * C003..C006 movement while cooldowns are active. */
    return menuInput == M12_MENU_INPUT_TURN_LEFT ||
           menuInput == M12_MENU_INPUT_TURN_RIGHT ||
           menuInput == M12_MENU_INPUT_LEFT ||
           menuInput == M12_MENU_INPUT_RIGHT;
}

void DM1_V1_PendingMotionQueue_InitPc34Compat(
    struct Dm1V1PendingMotionQueuePc34Compat* queue)
{
    if (queue) {
        memset(queue, 0, sizeof(*queue));
    }
}

void DM1_V1_PendingMotionQueue_ClearPc34Compat(
    struct Dm1V1PendingMotionQueuePc34Compat* queue)
{
    if (queue) {
        queue->head = 0u;
        queue->count = 0u;
    }
}

int DM1_V1_PendingMotionQueue_PushPc34Compat(
    struct Dm1V1PendingMotionQueuePc34Compat* queue,
    int menuInput)
{
    unsigned int tail;
    if (!queue) {
        return 0;
    }
    if (queue->count >= DM1_V1_PENDING_MOTION_QUEUE_CAPACITY_PC34_COMPAT) {
        queue->droppedFullCount++;
        return 0;
    }
    tail = (queue->head + queue->count) %
           DM1_V1_PENDING_MOTION_QUEUE_CAPACITY_PC34_COMPAT;
    queue->inputs[tail] = menuInput;
    queue->count++;
    return 1;
}

int DM1_V1_PendingMotionQueue_PopPc34Compat(
    struct Dm1V1PendingMotionQueuePc34Compat* queue,
    int* outMenuInput)
{
    if (!queue || queue->count == 0u) {
        return 0;
    }
    if (outMenuInput) {
        *outMenuInput = queue->inputs[queue->head];
    }
    queue->head = (queue->head + 1u) %
                  DM1_V1_PENDING_MOTION_QUEUE_CAPACITY_PC34_COMPAT;
    queue->count--;
    if (queue->count == 0u) {
        queue->head = 0u;
    }
    return 1;
}

unsigned int DM1_V1_PendingMotionQueue_CountPc34Compat(
    const struct Dm1V1PendingMotionQueuePc34Compat* queue)
{
    return queue ? queue->count : 0u;
}

static int normalize_dir(int value)
{
    while (value < 0) {
        value += 4;
    }
    return value & 3;
}

static int is_move_command(int command)
{
    return command >= DM1_V1_COMMAND_MOVE_FORWARD && command <= DM1_V1_COMMAND_MOVE_LEFT;
}

static int command_for_key(int keyCode)
{
    switch (keyCode) {
    /* Source lock: COMMAND.C:579-610 searches G0458 primary interface
     * keyboard rows before G0459 secondary movement rows in F0361.
     */
    case 0x0002:
        return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_0;
    case 0x0003:
        return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_1;
    case 0x0004:
        return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_2;
    case 0x0005:
        return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_3;
    case 0x081F:
        return DM1_V1_COMMAND_SAVE_GAME;
    case 0x0001:
        return DM1_V1_COMMAND_FREEZE_GAME;

    /* PC-34/I34E movement rows from COMMAND.C:677-684 plus the
     * host-facing keypad/arrow aliases already used by Firestaff probes.
     */
    case 0xAB34: case 0x007F: case 0x9BFF: case 0x004B:
        return DM1_V1_COMMAND_TURN_LEFT;
    case 0xAB36: case 0x9B3F: case 0x9B6F: case 0x004D:
        return DM1_V1_COMMAND_TURN_RIGHT;
    case 0xAB35: case 0x9B41: case 0x9B54: case 0x004C:
        return DM1_V1_COMMAND_MOVE_FORWARD;
    case 0xAB33: case 0x9B43: case 0x9B60: case 0x0051:
        return DM1_V1_COMMAND_MOVE_RIGHT;
    case 0xAB32: case 0x9B42: case 0x9B53: case 0x0050:
        return DM1_V1_COMMAND_MOVE_BACKWARD;
    case 0xAB31: case 0x9B44: case 0x9B61: case 0x004F:
        return DM1_V1_COMMAND_MOVE_LEFT;
    default:
        return DM1_V1_COMMAND_NONE;
    }
}

static int in_box(int x, int y, int left, int right, int top, int bottom)
{
    return x >= left && x <= right && y >= top && y <= bottom;
}

static int in_box_wh(int x, int y, int left, int top, int width, int height)
{
    return in_box(x, y, left, left + width - 1, top, top + height - 1);
}

static int command_for_primary_mouse(int x, int y, int buttonMask)
{
    if ((buttonMask & DM1_V1_BUTTON_RIGHT) != 0) {
        if (in_box_wh(x, y, 0,   0, 67, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_0;
        if (in_box_wh(x, y, 69,  0, 67, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_1;
        if (in_box_wh(x, y, 138, 0, 67, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_2;
        if (in_box_wh(x, y, 207, 0, 67, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_3;
    }

    if ((buttonMask & DM1_V1_BUTTON_LEFT) != 0) {
        if (in_box_wh(x, y, 43,   0, 24, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_0;
        if (in_box_wh(x, y, 112,  0, 24, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_1;
        if (in_box_wh(x, y, 181,  0, 24, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_2;
        if (in_box_wh(x, y, 250,  0, 24, 29)) return DM1_V1_COMMAND_TOGGLE_INVENTORY_CHAMPION_3;
        if (in_box_wh(x, y, 0,   0, 67, 29)) return DM1_V1_COMMAND_CLICK_CHAMPION_STATUS_0;
        if (in_box_wh(x, y, 69,  0, 67, 29)) return DM1_V1_COMMAND_CLICK_CHAMPION_STATUS_1;
        if (in_box_wh(x, y, 138, 0, 67, 29)) return DM1_V1_COMMAND_CLICK_CHAMPION_STATUS_2;
        if (in_box_wh(x, y, 207, 0, 67, 29)) return DM1_V1_COMMAND_CLICK_CHAMPION_STATUS_3;
        if (in_box_wh(x, y, 281,  0, 19, 14)) return DM1_V1_COMMAND_CHAMPION_ICON_TOP_LEFT;
        if (in_box_wh(x, y, 301,  0, 19, 14)) return DM1_V1_COMMAND_CHAMPION_ICON_TOP_RIGHT;
        if (in_box_wh(x, y, 301, 15, 19, 14)) return DM1_V1_COMMAND_CHAMPION_ICON_BOTTOM_RIGHT;
        if (in_box_wh(x, y, 281, 15, 19, 14)) return DM1_V1_COMMAND_CHAMPION_ICON_BOTTOM_LEFT;
        if (in_box_wh(x, y, 233, 42, 87, 33)) return DM1_V1_COMMAND_CLICK_IN_SPELL_AREA;
        if (in_box_wh(x, y, 233, 77, 87, 45)) return DM1_V1_COMMAND_CLICK_IN_ACTION_AREA;
    }
    return DM1_V1_COMMAND_NONE;
}

static int command_for_secondary_mouse(int x, int y, int buttonMask)
{
    if ((buttonMask & DM1_V1_BUTTON_LEFT) != 0) {
        if (in_box(x, y, 234, 261, 125, 145)) return DM1_V1_COMMAND_TURN_LEFT;
        if (in_box(x, y, 263, 289, 125, 145)) return DM1_V1_COMMAND_MOVE_FORWARD;
        if (in_box(x, y, 291, 318, 125, 145)) return DM1_V1_COMMAND_TURN_RIGHT;
        if (in_box(x, y, 234, 261, 147, 167)) return DM1_V1_COMMAND_MOVE_LEFT;
        if (in_box(x, y, 263, 289, 147, 167)) return DM1_V1_COMMAND_MOVE_BACKWARD;
        if (in_box(x, y, 291, 318, 147, 167)) return DM1_V1_COMMAND_MOVE_RIGHT;
        if (in_box(x, y, 0, 223, 33, 168)) return DM1_V1_COMMAND_CLICK_IN_DUNGEON_VIEW;
    }
    if ((buttonMask & DM1_V1_BUTTON_RIGHT) != 0 && in_box(x, y, 0, 319, 0, 199)) {
        return DM1_V1_COMMAND_TOGGLE_INVENTORY_LEADER;
    }
    return DM1_V1_COMMAND_NONE;
}

static int command_for_mouse(int x, int y, int buttonMask)
{
    int command = command_for_primary_mouse(x, y, buttonMask);
    if (command != DM1_V1_COMMAND_NONE) {
        return command;
    }
    /* Source lock: COMMAND.C:1632-1638 handles these mouse event ordinals
     * before scanning primary/secondary mouse input tables. They are not
     * coordinate hit-tests and must survive regular queue saturation through
     * the reserved release-command slots.
     */
    if (buttonMask == DM1_V1_MOUSE_EVENT_LEAVE_CHAMPION_ICON_REGION) {
        return DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
    }
    if (buttonMask == DM1_V1_BUTTON_LEFT_UP) {
        return DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL;
    }
    return command_for_secondary_mouse(x, y, buttonMask);
}

static int is_reserved_release_command(int command)
{
    return command == DM1_V1_COMMAND_RELEASE_CHAMPION_ICON ||
           command == DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL;
}

static int enqueue_command_with_limit(struct Dm1V1InputCommandQueuePc34Compat* queue, int command, int x, int y, unsigned int limit)
{
    if (command == DM1_V1_COMMAND_NONE) {
        return 0;
    }
    if (queue->count >= limit) {
        queue->droppedFullCount++;
        return 0;
    }
    memset(&queue->commands[queue->count], 0, sizeof(queue->commands[queue->count]));
    queue->commands[queue->count].command = command;
    queue->commands[queue->count].x = x;
    queue->commands[queue->count].y = y;
    queue->count++;
    return 1;
}

static int enqueue_command(struct Dm1V1InputCommandQueuePc34Compat* queue, int command, int x, int y)
{
    return enqueue_command_with_limit(queue, command, x, y, DM1_V1_QUEUE_MAX_REGULAR);
}

static int enqueue_mouse_command(struct Dm1V1InputCommandQueuePc34Compat* queue, int command, int x, int y)
{
    const unsigned int limit = is_reserved_release_command(command)
        ? DM1_V1_QUEUE_MAX_RESERVED
        : DM1_V1_QUEUE_MAX_REGULAR;
    return enqueue_command_with_limit(queue, command, x, y, limit);
}

void DM1_V1_InputCommandQueue_ResolvePendingMousePc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    Dm1V1PendingMouseResolverPc34Compat resolver, void* user)
{
    if(!queue || !queue->pendingClickPresent || queue->pendingClickCommand || !resolver)return;
    struct Dm1V1QueuedCommandPc34Compat resolved;
    memset(&resolved,0,sizeof(resolved));
    resolved.desktop=queue->pendingClickDesktop;
    if(resolver(user,queue->pendingClickX,queue->pendingClickY,queue->pendingClickButtons,&resolved)){
        queue->pendingClickCommand=resolved.command;
        queue->pendingClickDesktop=resolved.desktop;
    }else{
        queue->pendingClickPresent=0;
        queue->pendingReplayCount++;
        memset(&queue->pendingClickDesktop,0,sizeof(queue->pendingClickDesktop));
    }
}

static void process_pending_click_with_resolver(struct Dm1V1InputCommandQueuePc34Compat* queue,
    Dm1V1PendingMouseResolverPc34Compat resolver, void* user)
{
    int x;
    int y;
    int buttons;
    int command;
    struct Dm1V1DesktopDragMetadataPc34Compat desktop;
    DM1_V1_InputCommandQueue_ResolvePendingMousePc34Compat(queue,resolver,user);
    if (!queue->pendingClickPresent) {
        return;
    }
    x = queue->pendingClickX;
    y = queue->pendingClickY;
    buttons = queue->pendingClickButtons;
    command = queue->pendingClickCommand;
    desktop = queue->pendingClickDesktop;
    memset(&queue->pendingClickDesktop, 0, sizeof(queue->pendingClickDesktop));
    queue->pendingClickPresent = 0;
    queue->pendingClickCommand = DM1_V1_COMMAND_NONE;
    queue->pendingReplayCount++;
    if (command == DM1_V1_COMMAND_NONE) {
        command = command_for_mouse(x, y, buttons);
    }
    if (enqueue_mouse_command(queue, command, x, y))
        queue->commands[queue->count - 1u].desktop = desktop;
}

/* COMMAND.C F0361:1811-1813 calls F0360 after EACH raw word, not just
 * pending classification. Reuse its exact enqueue/clear/full policy. */
void DM1_V1_InputCommandQueue_ProcessPendingWithResolverPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat *queue,
    Dm1V1PendingMouseResolverPc34Compat resolver, void *user)
{
    if (queue) process_pending_click_with_resolver(queue,resolver,user);
}


void DM1_V1_InputCommandQueue_InitPc34Compat(struct Dm1V1InputCommandQueuePc34Compat* queue)
{
    memset(queue, 0, sizeof(*queue));
}

int F0357_COMMAND_DiscardAllInputWithRawKeyboardPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    Dm1V1PendingMouseResolverPc34Compat resolver, void* user,
    Dm1V1RawKeyboardDiscardPc34Compat discardRaw, void *rawUser)
{
    unsigned int readIndex;
    unsigned int writeIndex = 0u;
    if (!queue) return 0;
    /* COMMAND.C F0357:1324-1326: ring first, then FIFO lock/compaction. */
    if (discardRaw && discardRaw(rawUser) != 1) return 0;

    /* Source lock: CLIKMENU.C:317-323 calls F0357_COMMAND_DiscardAllInput
     * after a blocked party step. COMMAND.C:1304-1377 flushes buffered input
     * and compacts only C129_COMMAND_RELEASE_CHAMPION_ICON and
     * C254_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL into the queue.
     */
    queue->locked = 1;
    for (readIndex = 0u; readIndex < queue->count; ++readIndex) {
        if (is_reserved_release_command(queue->commands[readIndex].command)) {
            if (writeIndex != readIndex) {
                queue->commands[writeIndex] = queue->commands[readIndex];
            }
            writeIndex++;
        }
    }
    queue->count = writeIndex;
    queue->desktopCommittedDownSerial = 0;
    queue->desktopCommittedFormationSerial = 0;
    /* COMMAND.C F0357:1373-1375 unlocks before F0360 replays the
     * actual pending click. Do not erase its typed command/evidence. */
    queue->locked = 0;
    process_pending_click_with_resolver(queue,resolver,user);
    return 1;
}

void F0357_COMMAND_DiscardAllInputWithPendingResolverPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat *queue,
    Dm1V1PendingMouseResolverPc34Compat resolver, void *user)
{
    (void)F0357_COMMAND_DiscardAllInputWithRawKeyboardPc34Compat(
        queue, resolver, user, NULL, NULL);
}

void DM1_V1_InputCommandQueue_DiscardAllInputPc34Compat(struct Dm1V1InputCommandQueuePc34Compat* queue)
{
    F0357_COMMAND_DiscardAllInputWithPendingResolverPc34Compat(queue,NULL,NULL);
}

void F0357_COMMAND_DiscardAllInput(struct Dm1V1InputCommandQueuePc34Compat* queue)
{
    DM1_V1_InputCommandQueue_DiscardAllInputPc34Compat(queue);
}

int DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    int command,
    int x,
    int y)
{
    if (!queue) {
        return 0;
    }
    return enqueue_command(queue, command, x, y);
}

static int enqueue_host_adapter(struct Dm1V1InputCommandQueuePc34Compat* queue,
    int kind, int value)
{
    if (!queue) return 0;
    if (queue->count >= DM1_V1_QUEUE_MAX_REGULAR) {
        queue->droppedFullCount++;
        return 0;
    }
    struct Dm1V1QueuedCommandPc34Compat *accepted = &queue->commands[queue->count++];
    memset(accepted, 0, sizeof(*accepted));
    accepted->hostGameplayPresent = 1;
    accepted->hostGameplayKind = kind;
    accepted->hostGameplayInput = value;
    return 1;
}

int DM1_V1_InputCommandQueue_EnqueueHostGameplayPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue, int menuInput)
{
    if(menuInput == M12_MENU_INPUT_NONE) return 0;
    return enqueue_host_adapter(queue, DM1_V1_HOST_GAMEPLAY_MENU_PC34, menuInput);
}

int DM1_V1_InputCommandQueue_EnqueueHostDropPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue, int x, int y,
    const struct Dm1V1DesktopDragMetadataPc34Compat* desktop)
{
    if(!queue || !desktop || !desktop->downSerial || !desktop->destinationPresent ||
       (desktop->kind != DM1_V1_DESKTOP_DRAG_RELEASE_PC34 &&
        desktop->kind != DM1_V1_DESKTOP_FORMATION_RELEASE_PC34))return 0;
    int kind=desktop->kind == DM1_V1_DESKTOP_DRAG_RELEASE_PC34
        ?DM1_V1_HOST_GAMEPLAY_INVENTORY_DROP_PC34:DM1_V1_HOST_GAMEPLAY_FORMATION_DROP_PC34;
    if(!enqueue_host_adapter(queue,kind,0))return 0;
    queue->commands[queue->count-1u].x=x;queue->commands[queue->count-1u].y=y;
    queue->commands[queue->count-1u].desktop=*desktop;
    return 1;
}

int DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue, int x, int y, int buttonMask,
    const struct Dm1V1DesktopDragMetadataPc34Compat* desktop)
{
    if(!queue || !queue->locked)return 0;
    queue->pendingClickPresent=1;queue->pendingClickX=x;queue->pendingClickY=y;
    queue->pendingClickButtons=buttonMask;queue->pendingClickCommand=DM1_V1_COMMAND_NONE;
    memset(&queue->pendingClickDesktop,0,sizeof(queue->pendingClickDesktop));
    if(desktop)queue->pendingClickDesktop=*desktop;
    return 1;
}

int DM1_V1_InputCommandQueue_EnqueueMouseCommandWithDesktopPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    int command, int x, int y, int buttonMask,
    const struct Dm1V1DesktopDragMetadataPc34Compat* desktop)
{
    if (!queue) return 0;
    if (desktop && desktop->kind != DM1_V1_DESKTOP_DRAG_NONE_PC34 &&
        !((desktop->kind == DM1_V1_DESKTOP_DRAG_DOWN_PC34 && desktop->downSerial &&
            ((command >= 12 && command <= 15) || (command >= 28 && command <= 57) || command == 81)) ||
          (desktop->kind == DM1_V1_DESKTOP_FORMATION_DOWN_PC34 && desktop->downSerial &&
            command >= 125 && command <= 128)))
        return 0;
    if (queue->locked) {
        queue->pendingClickPresent = 1;
        queue->pendingClickX = x;
        queue->pendingClickY = y;
        queue->pendingClickButtons = buttonMask;
        queue->pendingClickCommand = command;
        memset(&queue->pendingClickDesktop, 0, sizeof(queue->pendingClickDesktop));
        if (desktop && desktop->kind != DM1_V1_DESKTOP_DRAG_NONE_PC34)
            queue->pendingClickDesktop = *desktop;
        return 0;
    }
    if (!enqueue_mouse_command(queue, command, x, y)) return 0;
    if (desktop && desktop->kind != DM1_V1_DESKTOP_DRAG_NONE_PC34)
        queue->commands[queue->count - 1u].desktop = *desktop;
    return 1;
}

int DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    int command, int x, int y, int buttonMask)
{
    return DM1_V1_InputCommandQueue_EnqueueMouseCommandWithDesktopPc34Compat(
        queue, command, x, y, buttonMask, NULL);
}

int DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    struct Dm1V1InputEventPc34Compat event)
{
    int command;
    if (event.kind == DM1_V1_INPUT_KIND_KEY) {
        command = command_for_key(event.keyCode);
        return enqueue_command(queue, command, event.x, event.y);
    }
    if (event.kind == DM1_V1_INPUT_KIND_MOUSE && queue->locked) {
        queue->pendingClickPresent = 1;
        queue->pendingClickX = event.x;
        queue->pendingClickY = event.y;
        queue->pendingClickButtons = event.buttonMask;
        queue->pendingClickCommand = command_for_mouse(event.x, event.y, event.buttonMask);
        memset(&queue->pendingClickDesktop, 0, sizeof(queue->pendingClickDesktop));
        return 0;
    }
    command = command_for_mouse(event.x, event.y, event.buttonMask);
    return DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(
        queue, command, event.x, event.y, event.buttonMask);
}

int F1173_AddUsioDataToInputQueue(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    const struct Dm1V1UsioDataPc34Compat* usioData)
{
    struct Dm1V1InputEventPc34Compat event;

    if (queue == 0 || usioData == 0) {
        return 0;
    }

    memset(&event, 0, sizeof(event));
    if (usioData->usioType == DM1_V1_USIO_DATA_TYPE_KEYBOARD) {
        event.kind = DM1_V1_INPUT_KIND_KEY;
        event.keyCode = usioData->rawKeyCode;
        return DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(queue, event);
    }
    if (usioData->usioType == DM1_V1_USIO_DATA_TYPE_MOUSE) {
        event.kind = DM1_V1_INPUT_KIND_MOUSE;
        event.x = usioData->mouseX;
        event.y = usioData->mouseY;
        event.buttonMask = usioData->mouseButtons;
        return DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(queue, event);
    }
    return 0;
}

int F1174_AddPendingUsioDataToInputQueue(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    struct Dm1V1UsioDataPc34Compat* pendingUsioData,
    int* pendingPresent)
{
    int accepted;

    if (pendingPresent == 0 || *pendingPresent == 0) {
        return 0;
    }

    accepted = F1173_AddUsioDataToInputQueue(queue, pendingUsioData);
    if (accepted) {
        *pendingPresent = 0;
        if (pendingUsioData != 0) {
            memset(pendingUsioData, 0, sizeof(*pendingUsioData));
        }
    }
    return accepted;
}

int F1684_GetMouseStatus(
    struct Dm1V1UsioMouseStatusPc34Compat* outMouseStatus,
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    if (outMouseStatus == 0 || callerOwnedMouseStatus == 0) {
        return 0;
    }
    *outMouseStatus = *callerOwnedMouseStatus;
    return 1;
}

int F1694_AddMouseInputToQueue(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    int mouseX,
    int mouseY,
    int mouseButtons)
{
    struct Dm1V1UsioDataPc34Compat usioData;

    memset(&usioData, 0, sizeof(usioData));
    usioData.usioType = DM1_V1_USIO_DATA_TYPE_MOUSE;
    usioData.mouseX = mouseX;
    usioData.mouseY = mouseY;
    usioData.mouseButtons = mouseButtons;
    return F1173_AddUsioDataToInputQueue(queue, &usioData);
}

static int is_left_mouse_button_down(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return callerOwnedMouseStatus != 0 &&
           ((callerOwnedMouseStatus->mouseButtons & DM1_V1_BUTTON_LEFT) != 0);
}

int F1128_IsLeftMouseButtonDown(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return is_left_mouse_button_down(callerOwnedMouseStatus);
}

int F2008_IsLeftMouseButtonDown(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return is_left_mouse_button_down(callerOwnedMouseStatus);
}

int F2024_IsLeftMouseButtonDown(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return is_left_mouse_button_down(callerOwnedMouseStatus);
}

int F2009_GetMouseX(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return callerOwnedMouseStatus != 0 ? callerOwnedMouseStatus->mouseX : 0;
}

int F2010_GetMouseY(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return callerOwnedMouseStatus != 0 ? callerOwnedMouseStatus->mouseY : 0;
}

int F2047_GetMouseX(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return F2009_GetMouseX(callerOwnedMouseStatus);
}

int F2048_GetMouseY(
    const struct Dm1V1UsioMouseStatusPc34Compat* callerOwnedMouseStatus)
{
    return F2010_GetMouseY(callerOwnedMouseStatus);
}

int F1172_QueueMouseAndKeyboardInput(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    const struct Dm1V1UsioDataPc34Compat* callerOwnedUsioData,
    unsigned int callerOwnedUsioDataCount)
{
    unsigned int i;
    int accepted = 0;

    if (queue == 0 || callerOwnedUsioData == 0) {
        return 0;
    }

    for (i = 0u; i < callerOwnedUsioDataCount; ++i) {
        if (F1173_AddUsioDataToInputQueue(queue, &callerOwnedUsioData[i])) {
            accepted++;
        }
    }
    return accepted;
}

struct Dm1V1InputQueueProcessResultPc34Compat DM1_V1_InputCommandQueue_ProcessOneWithPendingResolverPc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue,
    int partyDirection,
    int disabledMovementTicks,
    int projectileDisabledMovementTicks,
    int lastProjectileDisabledMovementDirection,
    Dm1V1PendingMouseResolverPc34Compat resolver, void* user)
{
    struct Dm1V1InputQueueProcessResultPc34Compat result;
    unsigned int i;
    memset(&result, 0, sizeof(result));
    queue->locked = 1;
    if (queue->count == 0u) {
        queue->locked = 0;
        process_pending_click_with_resolver(queue,resolver,user);
        result.pendingReplayCount = (int)queue->pendingReplayCount;
        return result;
    }
    result.command = queue->commands[0].command;
    if ((result.command == DM1_V1_COMMAND_NONE) != (queue->commands[0].hostGameplayPresent != 0)) {
        queue->locked = 0;
        process_pending_click_with_resolver(queue,resolver,user);
        return result;
    }
    if (is_move_command(result.command) &&
        (disabledMovementTicks ||
         (projectileDisabledMovementTicks &&
          lastProjectileDisabledMovementDirection == normalize_dir(partyDirection + result.command - DM1_V1_COMMAND_MOVE_FORWARD)))) {
        result.movementDisabledGate = 1;
        queue->locked = 0;
        process_pending_click_with_resolver(queue,resolver,user);
        result.pendingReplayCount = (int)queue->pendingReplayCount;
        return result;
    }
    for (i = 1; i < queue->count; ++i) {
        queue->commands[i - 1] = queue->commands[i];
    }
    queue->count--;
    result.dequeued = 1;
    queue->locked = 0;
    process_pending_click_with_resolver(queue,resolver,user);
    if (result.command == DM1_V1_COMMAND_TURN_LEFT || result.command == DM1_V1_COMMAND_TURN_RIGHT) {
        result.dispatchedTurn = 1;
    } else if (is_move_command(result.command)) {
        result.dispatchedMove = 1;
    }
    result.pendingReplayCount = (int)queue->pendingReplayCount;
    return result;
}

struct Dm1V1InputQueueProcessResultPc34Compat DM1_V1_InputCommandQueue_ProcessOnePc34Compat(
    struct Dm1V1InputCommandQueuePc34Compat* queue, int partyDirection,
    int disabledMovementTicks, int projectileDisabledMovementTicks,
    int lastProjectileDisabledMovementDirection)
{
    return DM1_V1_InputCommandQueue_ProcessOneWithPendingResolverPc34Compat(queue,
        partyDirection,disabledMovementTicks,projectileDisabledMovementTicks,
        lastProjectileDisabledMovementDirection,NULL,NULL);
}

int DM1_V1_InputCommandQueue_PeekPc34Compat(
    const struct Dm1V1InputCommandQueuePc34Compat* queue,
    struct Dm1V1QueuedCommandPc34Compat* outCommand)
{
    if (queue->count == 0u) {
        return 0;
    }
    if (outCommand != 0) {
        *outCommand = queue->commands[0];
    }
    return 1;
}

const char* DM1_V1_InputCommandQueue_SourceEvidencePc34Compat(void)
{
    return "COMMAND.C:6,72-84,106-121,252-260,272-305,579-610,636-685,677-684,729-812,1304-1377,1379-1449,1452-1661,1506-1511,1632-1638,1692-1707,1709-1813,2045-2156,2129-2147,2169-2171,2831-2928; DEFS.H:223-226,3263-3264,3507-3509; IO2.C:27-61; CLIKMENU.C:90-109,115-250; MENUDRAW.C:5-19";
}

const char* F0357_COMMAND_DiscardAllInput_SourceEvidence(void)
{
    return "COMMAND.C:1304-1377 F0357_COMMAND_DiscardAllInput; CLIKMENU.C:317-323 blocked-step caller; CHAMPION.C:1382-1414 wake-up caller";
}

const char* F1172_QueueMouseAndKeyboardInput_SourceEvidence(void)
{
    return "USIO2.C:13 F1172_QueueMouseAndKeyboardInput; USIO2.C:278 and 295 local raw-key/mouse-button sampling; PC34 consumes only caller-owned USIO data and does not poll host input.";
}

const char* F1173_AddUsioDataToInputQueue_SourceEvidence(void)
{
    return "USIO1.C:177 F1173_AddUsioDataToInputQueue; DM1 PC34 maps caller-owned keyboard/mouse USIO data through COMMAND.C key/mouse command tables without synthesizing input.";
}

const char* F1174_AddPendingUsioDataToInputQueue_SourceEvidence(void)
{
    return "USIO2.C:264 F1174_AddPendingUsioDataToInputQueue; G3452/G3453 pending-USIO source state is represented by caller-owned pending data and is cleared only after an accepted enqueue.";
}

const char* F1684_GetMouseStatus_SourceEvidence(void)
{
    return "USIO1.C:80 F1684_GetMouseStatus; output mouse X/Y parameters are populated only from explicit caller-owned mouse status, with no host cursor polling.";
}

const char* F1694_AddMouseInputToQueue_SourceEvidence(void)
{
    return "USIO1.C:164 F1694_AddMouseInputToQueue; P5030/P5031/P5032 mouse X/Y/buttons are mapped through the existing COMMAND.C mouse command tables and queue limits.";
}

const char* F1128_IsLeftMouseButtonDown_SourceEvidence(void)
{
    return "FILLBOX.C:6 F1128_IsLeftMouseButtonDown; PC34 reads only explicit caller-owned mouse button status and does not poll a host cursor.";
}

const char* F2008_F2024_IsLeftMouseButtonDown_SourceEvidence(void)
{
    return "CEDT006.C:1323 F2008_IsLeftMouseButtonDown and HINT001.C:219 F2024_IsLeftMouseButtonDown; both share the caller-owned left-button status contract without synthetic mouse events.";
}

const char* F2009_F2010_F2047_F2048_MouseCoordinate_SourceEvidence(void)
{
    return "CEDT006.C:1324 F2009_GetMouseX/F2010_GetMouseY and FILLBOX.C:837/843 F2047_GetMouseX/F2048_GetMouseY; coordinates are copied only from caller-owned mouse status.";
}
