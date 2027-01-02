#ifndef FIRESTAFF_DM1_PC34_FAR_FLOOR_ITEM_REAL_H
#define FIRESTAFF_DM1_PC34_FAR_FLOOR_ITEM_REAL_H

/* Of the things on the square ahead, only those in its nearer half can be taken
 * (DUNVIEW.C F0115, CLIKVIEW.C F0377). When the script clicks on a thing that
 * lies farther in, it does what a player does: step onto the square, take the
 * thing from there and step back. */
static unsigned short head(M11_GameViewState *s, int m, int x, int y);

static int far_item_in_half(M11_GameViewState *s, int x, int y, int half)
{
    const int direction = s->world.party.direction & 3;
    unsigned short thing = head(s, s->world.party.mapIndex, x, y);
    for (int guard = 0; guard < 2048 && thing != THING_NONE &&
         thing != THING_ENDOFLIST; ++guard) {
        const int type = THING_GET_TYPE(thing);
        if (type >= THING_TYPE_WEAPON && type <= THING_TYPE_JUNK &&
            (((THING_GET_CELL(thing) - direction) & 3) >> 1) == half) return 1;
        thing = F0512_DUNGEON_GetThingNext_Compat(s->world.things, thing);
    }
    return 0;
}

static int far_item_step(M11_GameViewState *s, M12_MenuInput step)
{
    const int x = s->world.party.mapX, y = s->world.party.mapY;
    for (int guard = 0; guard < 40; ++guard) {
        (void)M11_GameView_HandleInput(s, step);
        for (int i = 0; i < 6; ++i) {
            idle(s, 1);
            if (s->world.party.mapX != x || s->world.party.mapY != y) return 1;
        }
    }
    return 0;
}

/* Moves the click with the thing. Returns 1 when the party has stepped up, and
 * the caller must call far_item_leave after its click. */
static int far_item_reach(M11_GameViewState *s, unsigned char *fb, int *x, int *y)
{
    M11_Dm1FloorItemHostPresentationReceipt item;
    const int map = s->world.party.mapIndex;
    int dx, dy;
    if (s->inventoryPanelActive ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE) return 0;
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
    if (!item.valid || !item.floorItemLane ||
        *x != item.destinationX + item.destinationW / 2 ||
        *y != item.destinationY + item.destinationH / 2) return 0;
    F0701_MOVEMENT_GetStepDelta_Compat(s->world.party.direction & 3,
                                       MOVE_FORWARD, &dx, &dy);
    dx += s->world.party.mapX;
    dy += s->world.party.mapY;
    if (far_item_in_half(s, s->world.party.mapX, s->world.party.mapY, 0) ||
        far_item_in_half(s, dx, dy, 1) || !far_item_in_half(s, dx, dy, 0) ||
        !far_item_step(s, M12_MENU_INPUT_UP)) return 0;
    if (s->world.party.mapIndex != map) return 0;
    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
    *x = item.destinationX + item.destinationW / 2;
    *y = item.destinationY + item.destinationH / 2;
    return 1;
}

static void far_item_leave(M11_GameViewState *s)
{
    (void)far_item_step(s, M12_MENU_INPUT_DOWN);
}

#endif
