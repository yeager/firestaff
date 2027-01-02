/* Authentic PC34 empty-flask/Vi potion route, continued from the first key door.
 * ReDMCSB MENU.C F0411:1745-1749 searches the caster's action hand, then
 * ready hand, for an empty flask; PANEL.C F0349:1824-1919 uses the selected inventory owner;
 * CHAMDRAW.C F0296 refreshes the leader hand after a potion is consumed. */
#ifndef DM1_PC34_HEALING_ROUTE_REAL_H
#define DM1_PC34_HEALING_ROUTE_REAL_H

#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"

/* COMMAND.C:92-95: on the Atari ST only the right button opens and closes an
 * inventory from a champion's bars. */
static int dm1heal_button(const M11_GameViewState *s, int x, int y)
{
    return s->assetLoader.atariStDm1 && y < 29 && x < 276 &&
        x % 69 >= 43 && x % 69 < 67
        ? M11_DM1_MOUSE_MASK_RIGHT : M11_DM1_MOUSE_MASK_LEFT;
}

static int dm1heal_click(M11_GameViewState *s, unsigned char *fb, int x, int y)
{
    const int button = dm1heal_button(s, x, y);
    M11_GameView_Draw(s, fb, 320, 200);
    const int steppedUp = far_item_reach(s, fb, &x, &y);
    int result = M11_GameView_HandlePointerButton(s, x, y, button);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 &&
             s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    (void)M11_GameView_HandlePointerButtonRelease(s, x, y, button);
    if (M11_GameView_UsesDm1SourceCommandQueue(s))
        for (int guard = 0; guard < 64 &&
             s->dm1V1MovementPipeline.commandQueue.count; ++guard)
            (void)M11_GameView_PollDm1SourceCommands(s);
    if (steppedUp) far_item_leave(s);
    return result != M11_GAME_INPUT_IGNORED;
}

/* The rectangle of the ornament drawn ahead. PC 3.4 takes it from C696 and
 * the picture's own size, Atari ST and Amiga from the G0205 box. */
static int dm1heal_front_ornament_zone(M11_GameViewState *s, int global,
    unsigned graphic, DM1_WallOrnamentZoneBlitPc34 *zone)
{
    int set = dm1_v1_wall_ornament_coord_set_index_pc34(global);
    const M11_AssetSlot *slot;
    if (s->dm1PcWallOrnamentLayoutStatus <= 0) {
        memset(zone, 0, sizeof(*zone));
        return M11_GameView_GetD1CWallOrnamentZone(s, &zone->dstX, &zone->dstY,
                                                    &zone->width, &zone->height);
    }
    slot = M11_AssetLoader_Load(&s->assetLoader, graphic);
    return set >= 0 && set <= 8 && slot && slot->loaded && slot->pixels &&
        dm1_v1_wall_ornament_layout_zone_pc34(s->dm1PcWallOrnamentLayout[set * 15 + 14],
            slot->width, slot->height, zone);
}

/* Click what is drawn on the wall ahead. Most locks and mirrors cover the
 * middle of the view; a small switch has its own zone, as in the original. */
static int dm1heal_click_wall(M11_GameViewState *s, unsigned char *fb)
{
    int x, y, w, h, cx = 112, cy = 82;
    if (M11_GameView_GetD1CWallOrnamentZone(s, &x, &y, &w, &h) &&
        !(cx >= x && cx < x + w && cy >= 33 + y && cy < 33 + y + h)) {
        cx = x + w / 2;
        cy = 33 + y + h / 2;
    }
    return dm1heal_click(s, fb, cx, cy);
}

/* F0702 graph search across the two original map transitions; replay every
 * edge through M11 input and normal cooldown ticks. F0705 projects stairs.
 * This test planner does not simulate F0267 fall/teleporter chains or sensor
 * state changes: reject open real pits and active teleporters until their
 * actual source state admits a non-transitioning step. An explicit late
 * policy may admit a source-proven non-transporting active portal; the
 * original wrapper below always passes NULL and keeps the old blocking. */
static int dm1heal_walk_with_teleporter_policy(M11_GameViewState *s,
    int tm, int tx, int ty, int td,
    int (*allowActiveTeleporter)(const M11_GameViewState *,int,int,int))
{
    enum { MAPS = 2, SIDE = 32, N = MAPS * SIDE * SIDE * 4 };
    static const int moves[6] = { MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
        MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT };
    static const M12_MenuInput inputs[6] = { M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_LEFT };
    int q[N], prev[N], via[N], route[N], head = 0, tail = 0, goal = -1, count = 0;
    int widths[MAPS], heights[MAPS], maps;
    if (!s || !s->world.dungeon || tm < 0 || tm >= MAPS) return 0;
    maps = s->world.dungeon->header.mapCount < MAPS
        ? s->world.dungeon->header.mapCount : MAPS;
    if (maps < 2) return 0;
    for (int m = 0; m < maps; ++m) {
        widths[m] = s->world.dungeon->maps[m].width;
        heights[m] = s->world.dungeon->maps[m].height;
        if (widths[m] > SIDE || heights[m] > SIDE) return 0;
    }
#define HEAL_NODE(m,x,y,d) (((((m) * SIDE + (y)) * SIDE + (x)) << 2) | ((d) & 3))
    for (int i = 0; i < N; ++i) prev[i] = -2;
    int start = HEAL_NODE(s->world.party.mapIndex, s->world.party.mapX,
                          s->world.party.mapY, s->world.party.direction);
    if (start < 0 || start >= N) return 0;
    prev[start] = -1; q[tail++] = start;
    while (head < tail) {
        int node = q[head++], d = node & 3;
        int x = (node >> 2) % SIDE, y = (node >> 7) % SIDE;
        int m = (node >> 12);
        struct PartyState_Compat p = s->world.party;
        if (m == tm && x == tx && y == ty && d == td) { goal = node; break; }
        p.mapIndex = m; p.mapX = x; p.mapY = y; p.direction = d;
        for (int k = 0; k < 6; ++k) {
            struct MovementResult_Compat r;
            if (!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon, &p, moves[k], &r) ||
                r.resultCode == MOVE_BLOCKED_DOOR || r.newMapIndex < 0 ||
                r.newMapIndex >= maps || r.newMapX < 0 || r.newMapY < 0)
                continue;
            if (r.newMapX >= widths[r.newMapIndex] ||
                r.newMapY >= heights[r.newMapIndex]) continue;
            if (k < 4) {
                unsigned char square = s->world.dungeon->tiles[r.newMapIndex].squareData[
                    r.newMapX * heights[r.newMapIndex] + r.newMapY];
                int element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
                if ((element == DUNGEON_ELEMENT_PIT &&
                     (square & 8) && !(square & 1)) ||
                    (element == DUNGEON_ELEMENT_TELEPORTER && (square & 8) &&
                     (!allowActiveTeleporter || !allowActiveTeleporter(
                         s,r.newMapIndex,r.newMapX,r.newMapY)))) continue;
            }
            /* F0702 deliberately reports only the step onto a stair square.
             * Source F0705 resolves the level transition as the next phase. */
            if (k < 4) {
                struct PartyState_Compat projected = p;
                struct StairsTransitionResult_Compat stairs;
                projected.mapIndex = r.newMapIndex;
                projected.mapX = r.newMapX;
                projected.mapY = r.newMapY;
                projected.direction = r.newDirection;
                if (F0705_MOVEMENT_ResolveStairsTransition_Compat(
                        s->world.dungeon, &projected, &stairs) && stairs.transitioned) {
                    r.newMapIndex = stairs.toMapIndex;
                    r.newMapX = stairs.newMapX;
                    r.newMapY = stairs.newMapY;
                    r.newDirection = stairs.newDirection;
                }
            }
            if (r.newMapIndex < 0 || r.newMapIndex >= maps ||
                r.newMapX >= widths[r.newMapIndex] || r.newMapY >= heights[r.newMapIndex])
                continue;
            int next = HEAL_NODE(r.newMapIndex, r.newMapX, r.newMapY, r.newDirection);
            if (next >= 0 && next < N && prev[next] == -2) {
                prev[next] = node; via[next] = k; q[tail++] = next;
            }
        }
    }
    if (goal < 0) {
        fprintf(stderr, "healing route BFS has no path from %d:(%d,%d,d%d) to %d:(%d,%d,d%d)\n",
                s->world.party.mapIndex, s->world.party.mapX, s->world.party.mapY,
                s->world.party.direction, tm, tx, ty, td);
        return 0;
    }
    while (prev[goal] >= 0) { route[count++] = via[goal]; goal = prev[goal]; }
    while (count > 0) {
        int k = route[--count], beforeM = s->world.party.mapIndex;
        int beforeX = s->world.party.mapX, beforeY = s->world.party.mapY;
        int beforeD = s->world.party.direction;
        /* A creature may stand in the way for a while: step again then. */
        for (int attempt = 0; attempt < 8; ++attempt) {
            (void)M11_GameView_HandleInput(s, inputs[k]);
            for (int tick = 0; tick < 5; ++tick) (void)M11_GameView_AdvanceIdleTick(s);
            for (int tick = 0; tick < 30 && beforeM == s->world.party.mapIndex &&
                 beforeX == s->world.party.mapX && beforeY == s->world.party.mapY &&
                 beforeD == s->world.party.direction; ++tick)
                (void)M11_GameView_AdvanceIdleTick(s);
            if (beforeM != s->world.party.mapIndex || beforeX != s->world.party.mapX ||
                beforeY != s->world.party.mapY || beforeD != s->world.party.direction)
                break;
        }
        if (beforeM == s->world.party.mapIndex && beforeX == s->world.party.mapX &&
            beforeY == s->world.party.mapY && beforeD == s->world.party.direction) {
            fprintf(stderr, "healing route replay stalled at %d:(%d,%d,d%d), input=%d\n",
                    beforeM, beforeX, beforeY, beforeD, k);
            return 0;
        }
    }
#undef HEAL_NODE
    return s->world.party.mapIndex == tm && s->world.party.mapX == tx &&
           s->world.party.mapY == ty && s->world.party.direction == td;
}

/* Earlier prefixes retain the original no-active-teleporter policy. */
static int dm1heal_walk(M11_GameViewState *s,int tm,int tx,int ty,int td)
{
    return dm1heal_walk_with_teleporter_policy(s,tm,tx,ty,td,NULL);
}

static int dm1heal_open_inventory(M11_GameViewState *s, unsigned char *fb, int champion)
{
    if (s->inventoryPanelActive && s->dm1InventoryChampionOrdinal == champion + 1)
        return 1;
    for (int y = 0; y < 29; ++y) for (int x = 0; x < 320; ++x) {
        int space = DM1_V1_MOUSE_SPACE_NONE_PC34, zone = 0;
        int cmd = DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
            DM1_V1_MOUSE_LIST_INTERFACE_PC34, x, y, M11_DM1_MOUSE_MASK_LEFT,
            &space, &zone);
        if (cmd == 7 + champion && zone == 187 + champion)
            return dm1heal_click(s, fb, x, y) && s->inventoryPanelActive &&
                   s->dm1InventoryChampionOrdinal == champion + 1;
    }
    return 0;
}

static int dm1heal_close_inventory(M11_GameViewState *s, unsigned char *fb, int champion)
{
    for (int y = 0; y < 29; ++y) for (int x = 0; x < 320; ++x) {
        int space = DM1_V1_MOUSE_SPACE_NONE_PC34, zone = 0;
        int cmd = DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
            DM1_V1_MOUSE_LIST_INTERFACE_PC34, x, y, M11_DM1_MOUSE_MASK_LEFT,
            &space, &zone);
        if (cmd == 7 + champion && zone == 187 + champion)
            return dm1heal_click(s, fb, x, y) && !s->inventoryPanelActive;
    }
    return 0;
}

static int dm1heal_click_slot(M11_GameViewState *s, unsigned char *fb, int slot)
{
    int box = M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(slot);
    int x, y, w, h;
    return box >= 0 && M11_GameView_GetV1InventorySourceSlotBoxZone(box, &x, &y, &w, &h) &&
           dm1heal_click(s, fb, x + w / 2, 33 + y + h / 2);
}

/* REVIVE.C F0280:188-195 reads champion text on the approach square.
 * Discover the real owner there; portrait/catalog ordinals are not names. */
static int dm1heal_find_wuuf_pose(M11_GameViewState *s, int *outX, int *outY,
                                  int *outD, int *outOrdinal)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const struct DungeonMapDesc_Compat *map = &s->world.dungeon->maps[0];
    for (int x = 0; x < map->width; ++x) for (int y = 0; y < map->height; ++y) {
        unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
            s->world.dungeon, s->world.things, 0, x, y);
        for (int guard = 0; t != THING_NONE && t != THING_ENDOFLIST && guard < 64; ++guard) {
            if (THING_GET_TYPE(t) == THING_TYPE_SENSOR) {
                int si = (int)THING_GET_INDEX(t);
                if (si < s->world.things->sensorCount &&
                    s->world.things->sensors[si].sensorType == DM1_SENSOR_WALL_CHAMPION_PORTRAIT) {
                    int cell = THING_GET_CELL(t), ax = x + dx[cell], ay = y + dy[cell];
                    if (ax >= 0 && ay >= 0 && ax < map->width && ay < map->height) {
                        unsigned short text = F0511_DUNGEON_GetSquareFirstThing_Compat(
                            s->world.dungeon, s->world.things, 0, ax, ay);
                        for (int n = 0; text != THING_NONE && text != THING_ENDOFLIST && n < 64; ++n) {
                            struct ChampionState_Compat source;
                            if (THING_GET_TYPE(text) == THING_TYPE_TEXTSTRING &&
                                F0607_CHAMPION_ParseMirrorTextString_Compat(
                                    s->world.things, THING_GET_INDEX(text), &source) &&
                                memcmp(source.name, "WUUF", 4) == 0 && source.name[4] == ' ') {
                                *outX = ax; *outY = ay; *outD = (cell + 2) & 3;
                                *outOrdinal = s->world.things->sensors[si].sensorData;
                                return 1;
                            }
                            text = F0512_DUNGEON_GetThingNext_Compat(s->world.things, text);
                        }
                    }
                }
            }
            t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
        }
    }
    return 0;
}

/* Reuse the already-recruited WUUF flask through original inventory,
 * Lo Vi, selected-recipient mouth and gear-return UI. No recruitment or
 * world-position change is needed for subsequent local doses. */
/* Test receipt only: set after an exact native Vi result actually raises HP. */
static int dm1heal_positive_hp_verified;
static int dm1heal_vi_resource_loop_for_recipient(M11_GameViewState *s, unsigned char *fb,
                                    int resumeInitialRoute, int preferredRecipient)
{
    int wuufFlask = -1, emptyBox = -1, weaponSlot = -1, storageChampion = -1, potionIndex, heal;
    unsigned short flaskThing, potionThing, outgoing;
    struct ChampionState_Compat *wuuf, *iaido, *recipient;
    int recipientIndex = -1;
    if (!s || s->world.party.championCount != 3 || s->partyDead)
        return 0;
    wuuf = &s->world.party.champions[2]; iaido = &s->world.party.champions[1];
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
        unsigned short t = wuuf->inventory[slot];
        if (t != THING_NONE && t != THING_ENDOFLIST && THING_GET_TYPE(t) == THING_TYPE_POTION &&
            s->world.things->potions[THING_GET_INDEX(t)].type == 20) {
            wuufFlask = slot; flaskThing = t; break;
        }
    }
    if (wuufFlask < 0) {
        fprintf(stderr, "WUUF accepted inventory lacks Empty Flask; items:");
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            unsigned short t = wuuf->inventory[slot];
            if (t != THING_NONE && t != THING_ENDOFLIST) {
                fprintf(stderr," slot%d=%04x/type%d",slot,t,THING_GET_TYPE(t));
                if (THING_GET_TYPE(t)==THING_TYPE_POTION)
                    fprintf(stderr,"(sub%d)",s->world.things->potions[THING_GET_INDEX(t)].type);
            }
        }
        fputc('\n',stderr); return 0;
    }
    outgoing = iaido->inventory[CHAMPION_SLOT_ACTION_HAND];
    if (outgoing == THING_NONE || outgoing == THING_ENDOFLIST) {
        fprintf(stderr, "IAIDO lacks the expected original action-hand object\n"); return 0;
    }
    if (!dm1heal_open_inventory(s, fb, 2) || !dm1heal_click_slot(s, fb, wuufFlask)) {
        fprintf(stderr, "could not pick up WUUF's source Empty Flask\n"); return 0;
    }
    /* IAIDO's authentic Katana is displaced into a free backpack box. Prefer
     * IAIDO, then use another real party inventory if his pack is full. */
    if (!dm1heal_open_inventory(s, fb, 1) || !dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND)) {
        fprintf(stderr,"could not switch to IAIDO and equip WUUF flask\n"); return 0;
    }
    {
        unsigned short displaced = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
        if (displaced != outgoing) {
            fprintf(stderr, "IAIDO action-hand swap returned %04x, expected outgoing item %04x\n",
                    displaced, outgoing); return 0;
        } else {
            static const int owners[3] = {1, 0, 2};
            for (int owner = 0; owner < 3 && emptyBox < 0; ++owner) {
                int candidateChampion = owners[owner];
                for (int box = 21; box < 38; ++box) {
                    int slot = M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(box);
                    if (candidateChampion == 2 && slot == wuufFlask) continue;
                    if (slot >= 0 && slot < CHAMPION_SLOT_COUNT &&
                        s->world.party.champions[candidateChampion].inventory[slot] == THING_NONE) {
                        emptyBox = box; weaponSlot = slot;
                        storageChampion = candidateChampion; break;
                    }
                }
            }
            if (emptyBox < 0 || storageChampion < 0 || weaponSlot < 0) {
                fprintf(stderr,"no party backpack box can temporarily hold IAIDO's original gear\n");
                return 0;
            }
            int x, y, w, h;
            if (!dm1heal_open_inventory(s, fb, storageChampion) ||
                !M11_GameView_GetV1InventorySourceSlotBoxZone(emptyBox,&x,&y,&w,&h) ||
                !dm1heal_click(s,fb,x+w/2,33+y+h/2) ||
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
                s->world.party.champions[storageChampion].inventory[weaponSlot] != outgoing ||
                !dm1heal_close_inventory(s, fb, storageChampion)) return 0;
            fprintf(stderr,"natural Vi temporarily stows IAIDO gear%04x in champion%d slot%d via backpack box%d\n",
                    outgoing,storageChampion,weaponSlot,emptyBox);
        }
    }
    if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        iaido->inventory[CHAMPION_SLOT_ACTION_HAND] != flaskThing ||
        s->world.party.champions[storageChampion].inventory[weaponSlot] != outgoing) {
        fprintf(stderr,"could not stow IAIDO's original gear in the selected party backpack\n"); return 0;
    }
    /* Select IAIDO through F0393's live tabs, whose positions depend on
     * the currently expanded caster name. F0408 retains an open panel. */
    if (!s->spellPanelOpen && !dm1heal_click(s, fb, 319, 74)) {
        fprintf(stderr, "could not open the native spell panel\n"); return 0;
    }
    if (s->dm1SpellCasting.magicCasterIndex != 1) {
        int tabX = s->dm1SpellCasting.magicCasterIndex == 0 ? 281 : 248;
        if (!dm1heal_click(s, fb, tabX, 43) || s->dm1SpellCasting.magicCasterIndex != 1) {
            fprintf(stderr, "could not select IAIDO caster: actual=%d\n", s->dm1SpellCasting.magicCasterIndex);
            return 0;
        }
    }
    static const int spellClicks[3][2] = {{236,52},{250,52},{250,68}};
    unsigned short manaBefore = iaido->mana.current;
    if (manaBefore < 4) return 0;
    for (int step = 0; step < 3; ++step) {
        unsigned short manaAtClick = iaido->mana.current;
        uint32_t tickAtClick = s->world.gameTick;
        if (!dm1heal_click(s, fb, spellClicks[step][0], spellClicks[step][1])) {
            fprintf(stderr, "normal Lo Vi pointer step%d failed, caster=%d mana=%u panel=%d runes=%d\n",
                    step, s->dm1SpellCasting.magicCasterIndex, iaido->mana.current,
                    s->spellPanelOpen, s->spellBuffer.runeCount); return 0;
        }
        /* F0399 pays Lo=1 and Vi=3 at rune entry. The cast
         * advances a real F0331 needs tick, which can regenerate mana.
         * Its non-resting gain is at most 1 + MaximumMana / 40. */
        if (step < 2) {
            unsigned short expected = (unsigned short)(manaBefore - (step == 0 ? 1 : 4));
            if (iaido->mana.current != expected) {
                fprintf(stderr, "Lo Vi rune debit mismatch at step%d expected%u actual%u\n",
                        step, expected, iaido->mana.current);
                return 0;
            }
        } else {
            unsigned int maxGain = 1u + iaido->mana.maximum / 40u;
            if (iaido->mana.current < manaAtClick ||
                (iaido->mana.current != manaAtClick &&
                 (s->world.gameTick == tickAtClick ||
                  iaido->mana.current - manaAtClick > maxGain))) {
                fprintf(stderr, "Lo Vi cast mana outside source tick recovery: %u->%u tick%u->%u\n",
                        manaAtClick, iaido->mana.current, tickAtClick, s->world.gameTick);
                return 0;
            }
        }
    }
    potionThing = iaido->inventory[CHAMPION_SLOT_ACTION_HAND];
    if (potionThing != flaskThing || THING_GET_TYPE(potionThing) != THING_TYPE_POTION ||
        key_owner_count(s, flaskThing) != 1) {
        fprintf(stderr,"Lo Vi cast did not leave a potion in IAIDO action hand (thing=%04x)\n",
                potionThing); return 0;
    }
    potionIndex = (int)THING_GET_INDEX(potionThing);
    if (s->world.things->potions[potionIndex].type != 14) {
        fprintf(stderr,"cast potion has type %u, expected Vi=14\n",
                s->world.things->potions[potionIndex].type); return 0;
    }
    int power = s->world.things->potions[potionIndex].power;
    const unsigned char *raw = s->world.things->rawThingData[THING_TYPE_POTION] + potionIndex * 4;
    if (raw[2] != power || (raw[3] & 0x7fu) != 14) return 0;
    /* PANEL.C F0349:1828 and 1902 use InventoryChampionOrdinal for the
     * recipient, independently of the leader/caster. Source-correct action
     * RNG may leave CHANI healthy and IAIDO hurt; keep actual healing. */
    for (int hero = 0; hero < (preferredRecipient >= 0 ? 3 : 2); ++hero) {
        if (preferredRecipient >= 0 && hero != preferredRecipient) continue;
        const struct ChampionState_Compat *candidate = &s->world.party.champions[hero];
        if (candidate->hp.current > 0 && candidate->hp.current < candidate->hp.maximum) {
            recipientIndex = hero;
            break;
        }
    }
    /* PANEL.C F0349:1898/1918 permits a healthy recipient too: HP is
     * clamped to MaximumHealth. The initial resource loop need not demand
     * that a correctly played earlier fight has already injured somebody. */
    if (recipientIndex < 0 && resumeInitialRoute && preferredRecipient < 0 &&
        s->world.party.champions[0].hp.current > 0) recipientIndex = 0;
    if (recipientIndex < 0) {
        fprintf(stderr, "no selected champion has natural missing HP before Vi drink\n");
        return 0;
    }
    recipient = &s->world.party.champions[recipientIndex];
    if (!dm1heal_open_inventory(s, fb, 1) ||
        !dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != potionThing ||
        !dm1heal_open_inventory(s, fb, recipientIndex) ||
        s->dm1InventoryChampionOrdinal != recipientIndex + 1 ||
        s->world.party.activeChampionIndex != 1 || s->dm1SpellCasting.magicCasterIndex != 1) {
        fprintf(stderr,"could not transfer Vi potion to mouse hand and select the actually injured recipient inventory\n"); return 0;
    }
    unsigned int counter = ((511u - (unsigned)power) /
        (32u + (((unsigned)power + 1u) / 8u))) >> 1;
    if (!counter) counter = 1;
    unsigned short hpBeforeDrink[3];
    for (int hero = 0; hero < 3; ++hero)
        hpBeforeDrink[hero] = s->world.party.champions[hero].hp.current;
    unsigned short recipientBefore = recipient->hp.current;
    if (!recipientBefore || (recipientBefore >= recipient->hp.maximum && !resumeInitialRoute)) {
        fprintf(stderr,"recipient%d no longer has natural missing HP before drinking (%u/%u)\n",
                recipientIndex,recipientBefore,recipient->hp.maximum); return 0;
    }
    heal = recipient->hp.maximum / (int)counter;
    int expectedHp = recipientBefore + heal;
    if (expectedHp > recipient->hp.maximum) expectedHp = recipient->hp.maximum;
    int drank = dm1heal_click(s, fb, 64, 54), otherHpUnchanged = 1;
    for (int hero = 0; hero < 3; ++hero)
        if (hero != recipientIndex && s->world.party.champions[hero].hp.current != hpBeforeDrink[hero])
            otherHpUnchanged = 0;
    if (!drank || recipient->hp.current != expectedHp || !otherHpUnchanged ||
        s->dm1InventoryChampionOrdinal != recipientIndex + 1 ||
        s->world.party.activeChampionIndex != 1 || s->dm1SpellCasting.magicCasterIndex != 1 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != flaskThing ||
        key_owner_count(s, flaskThing) != 1 ||
        s->world.things->potions[potionIndex].type != 20 || (raw[3] & 0x7fu) != 20 || raw[2] != power ||
        DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s) != 195) {
        fprintf(stderr, "potion drink mismatch: recipient%d=%u before=%u expected=%d otherHpUnchanged=%d cursor=%d\n",
                recipientIndex,recipient->hp.current,recipientBefore,expectedHp,otherHpUnchanged,
                DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(s)); return 0;
    }
    if(recipient->hp.current>recipientBefore)dm1heal_positive_hp_verified=1;
    fprintf(stderr,"natural Vi recipient%d HP%u->%u sourceExpected%d leader/caster1 flask%04x rawType20 cursor195\n",
        recipientIndex,recipientBefore,recipient->hp.current,expectedHp,flaskThing);
    /* Finish the resource loop through ordinary F0302/F0366 input: return
     * the same empty flask to WUUF, restore IAIDO's displaced weapon, and
     * optionally descend into the first campaign route after recruitment. */
    if (!dm1heal_open_inventory(s, fb, 2) || !dm1heal_click_slot(s, fb, wuufFlask) ||
        wuuf->inventory[wuufFlask] != flaskThing ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        !dm1heal_open_inventory(s, fb, storageChampion) ||
        s->world.party.champions[storageChampion].inventory[weaponSlot] != outgoing ||
        !dm1heal_click_slot(s, fb, weaponSlot) ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != outgoing ||
        !dm1heal_open_inventory(s, fb, 1) ||
        !dm1heal_click_slot(s, fb, CHAMPION_SLOT_ACTION_HAND) ||
        iaido->inventory[CHAMPION_SLOT_ACTION_HAND] != outgoing ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE ||
        !dm1heal_close_inventory(s, fb, 1) ||
        (resumeInitialRoute && !dm1heal_walk(s, 1, 1, 3, 2))) {
        fprintf(stderr, "healing loop could not restore original equipment and resume dungeon play\n");
        return 0;
    }
    /* The original HoC return walk naturally pays the cooldown. A later
     * local dose instead waits actual source ticks without moving/staging. */
    uint64_t recoveryReceiptCursor = s->world.dm1RuntimeEventSequence;
    /* A creature that followed the party may strike meanwhile. */
    int recipientWounds = 0;
    if (!resumeInitialRoute)
        for (int tick = 0; tick < 256 && s->actionDisabledTicks[1] > 0 && !s->partyDead; ++tick) {
            unsigned short hp[3], poison[3];
            for (int hero = 0; hero < 3; ++hero) {
                hp[hero] = s->world.party.champions[hero].hp.current;
                poison[hero] = s->world.party.champions[hero].poisonDose;
            }
            (void)M11_GameView_AdvanceIdleTick(s);
            if (recipient->hp.current < hp[recipientIndex])
                recipientWounds += hp[recipientIndex] - recipient->hp.current;
            if (getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))
                for (int hero = 0; hero < 3; ++hero) {
                    const struct ChampionState_Compat *champion = &s->world.party.champions[hero];
                    if (hp[hero] != champion->hp.current)
                        fprintf(stderr, "VI_RECOVERY_HP tick%u hero%d HP%u->%u poison%u->%u food%d water%d\n",
                            s->world.gameTick, hero, hp[hero], champion->hp.current,
                            poison[hero], champion->poisonDose, champion->food, champion->water);
                }
        }
    if (getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")) {
        DM1RuntimeEventReceipt_Compat events[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
        uint64_t dropped = 0;
        size_t count = DM1_RuntimeEventReceiptsSince_Compat(
            &s->world, &recoveryReceiptCursor, events,
            DM1_RUNTIME_EVENT_RECEIPT_CAPACITY, &dropped);
        for (size_t i = 0; i < count; ++i) {
            const DM1RuntimeEventReceipt_Compat *e = &events[i];
            fprintf(stderr, "VI_RECOVERY_EVENT kind%d tick%u group%d type%d hero%d damage%d HP%d->%d from%d,%d to%d,%d dropped%llu\n",
                e->kind, e->gameTick, e->groupIndex, e->creatureType,
                e->championIndex, e->damage, e->hpBefore, e->hpAfter,
                e->fromX, e->fromY, e->toX, e->toY, (unsigned long long)dropped);
        }
    }
    if (key_owner_count(s, flaskThing) != 1 || key_owner_count(s, outgoing) != 1 ||
        recipient->hp.current + recipientWounds < expectedHp || s->world.party.champions[0].hp.current == 0 ||
        iaido->hp.current == 0 || wuuf->hp.current == 0 ||
        s->world.things->groups[169].health[0] != 0 ||
        key_owner_count(s, (THING_TYPE_GROUP << 10) | 169) != 0 ||
        s->actionDisabledTicks[1] != 0) {
        fprintf(stderr, "healing loop lost ownership, health, dead-monster state or cast cooldown: HP%u/%u/%u recipient%d expected%d flaskOwners%d gearOwners%d group169HP%u owners%d cooldown%u tick%u\n",
            s->world.party.champions[0].hp.current, iaido->hp.current, wuuf->hp.current,
            recipientIndex, expectedHp, key_owner_count(s, flaskThing), key_owner_count(s, outgoing),
            s->world.things->groups[169].health[0],
            key_owner_count(s, (THING_TYPE_GROUP << 10) | 169),
            s->actionDisabledTicks[1], s->world.gameTick);
        return 0;
    }
    return 1;
}

static int dm1heal_vi_resource_loop(M11_GameViewState *s,unsigned char *fb,int resumeInitialRoute)
{
    return dm1heal_vi_resource_loop_for_recipient(s,fb,resumeInitialRoute,-1);
}

static int dm1_pc34_healing_route_real(M11_GameViewState *s, unsigned char *fb)
{
    int wx, wy, wd, ordinal;
    unsigned short chaniBefore, iaidoBefore;
    if (!s || s->world.party.championCount != 2 || s->world.party.mapIndex != 1 ||
        !dm1heal_find_wuuf_pose(s,&wx,&wy,&wd,&ordinal))
        return 0;
    chaniBefore = s->world.party.champions[0].hp.current;
    iaidoBefore = s->world.party.champions[1].hp.current;
    if (!chaniBefore || !iaidoBefore) {
        fprintf(stderr,"healing route needs both original champions genuinely alive (HP %u/%u)\n",
                chaniBefore,iaidoBefore); return 0;
    }
    /* Return by the already-open original Gold Key door and stairs. */
    if (!dm1heal_walk(s, 0, wx, wy, wd) ||
        M11_GameView_GetFrontMirrorOrdinal(s) != ordinal) {
        fprintf(stderr, "healing route did not reach WUUF approach; pose=%d:(%d,%d,d%d) target=(%d,%d,d%d) front=%d\n",
                s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,
                s->world.party.direction,wx,wy,wd,M11_GameView_GetFrontMirrorOrdinal(s));
        return 0;
    }
    M11_Dm1HoCMirrorHostPresentationReceipt receipt;
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_Draw(s, fb, 320, 200);
    M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(&receipt);
    if (!receipt.valid && s->assetLoader.legacyDm1 + s->assetLoader.atariStDm1 +
            s->assetLoader.dm1Amiga36) {
        /* Only PC reports where it drew the portrait; it hangs at the same
         * place in the other editions. */
        receipt.valid = 1; receipt.renderIndex = ordinal;
        receipt.portraitDestinationX = 96; receipt.portraitWidth = 32;
        receipt.portraitDestinationY = 68; receipt.portraitHeight = 29;
    }
    if (!receipt.valid || receipt.renderIndex != ordinal) {
        fprintf(stderr,"WUUF host receipt mismatch valid=%d render=%d\n",
                receipt.valid,receipt.renderIndex); return 0;
    }
    if (!dm1heal_click(s, fb, receipt.portraitDestinationX + receipt.portraitWidth / 2,
                       receipt.portraitDestinationY + receipt.portraitHeight / 2) ||
        !s->candidateMirrorPanelActive || s->candidateMirrorOrdinal != ordinal) {
        fprintf(stderr,"WUUF C127 portrait click failed: active=%d ordinal=%d pose=%d:(%d,%d,d%d)\n",
                s->candidateMirrorPanelActive,s->candidateMirrorOrdinal,
                s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,
                s->world.party.direction); return 0;
    }
    if (!dm1heal_click(s, fb, 130, 115) || s->world.party.championCount != 3) {
        fprintf(stderr,"WUUF C040 click failed: count=%d panel=%d candidate=%d\n",
                s->world.party.championCount,s->candidateMirrorPanelActive,
                s->candidateMirrorOrdinal); return 0;
    }
    return dm1heal_vi_resource_loop(s, fb, 1);
}

#endif
