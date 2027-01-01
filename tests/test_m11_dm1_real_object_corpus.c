#include "m11_game_view.h"
#include "dm1_source_current_mouse_fixture.h"
#include "dm1_source_release_fixture.h"
#include "asset_loader_m11.h"
#include "dm1_v1_text_message_pc34_compat.h"
#include "font_m11.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_graphic_ids_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned short find_slot_resident(const M11_GameViewState *state,
                                         unsigned short excluded,
                                         unsigned int mask)
{
    static const int types[] = { THING_TYPE_WEAPON, THING_TYPE_ARMOUR,
        THING_TYPE_SCROLL, THING_TYPE_POTION, THING_TYPE_CONTAINER,
        THING_TYPE_JUNK };
    size_t t;
    for (t = 0; t < sizeof(types) / sizeof(types[0]); ++t) {
        int i;
        for (i = 0; i < state->world.things->thingCounts[types[t]]; ++i) {
            unsigned short candidate = (unsigned short)((types[t] << 10) | i);
            if (candidate != excluded &&
                (dm1_v1_dungeon_get_object_allowed_slots_pc34(
                    state->world.things, candidate) & mask)) return candidate;
        }
    }
    return THING_NONE;
}

static int check_original_chests(M11_GameViewState *state)
{
    int c, mode, checked = 0;
    for (c = 0; c < state->world.things->containerCount; ++c) {
        unsigned short contents[8], next = state->world.things->containers[c].slot;
        unsigned short chest = (unsigned short)((THING_TYPE_CONTAINER << 10) | c);
        int count = 0;
        while (next != THING_ENDOFLIST && next != THING_NONE && count < 8) {
            contents[count++] = next;
            next = F0512_DUNGEON_GetThingNext_Compat(state->world.things, next);
        }
        /* Do not silently truncate an unexpected original chain. */
        if (next != THING_ENDOFLIST) {
            fprintf(stderr, "chest=%d original chain count=%d tail=%04x\n", c, count, next);
            return 0;
        }
        for (mode = 0; mode < 2; ++mode) {
            int i;
            state->presentationMode = mode ? M12_PRESENTATION_V21_UPSCALED :
                                            M12_PRESENTATION_V1_ORIGINAL;
            state->inventoryPanelActive = 1;
            state->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = chest;
            DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(state);
            if (!DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(state)) {
                fprintf(stderr, "chest=%d open rejected\n", c); return 0;
            }
            for (i = 0; i < count; ++i) {
                int x, y, w, h, step;
                if (!M11_GameView_GetV1ChestSlotBoxZone(i, &x, &y, &w, &h)) {
                    fprintf(stderr, "chest=%d zone=%d rejected\n", c, i); return 0;
                }
                /* CHEST.C F0333/F0334 and CHAMPION.C F0302: take each
                 * original resident and return it to the same visible slot. */
                for (step = 0; step < 2; ++step) {
                    /* CHEST.C F0333:30-33: refreshing the same owner
                     * must preserve the visual hole after pickup. */
                    if (step && !DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(state)) return 0;
                    unsigned short expected = step ? THING_NONE : contents[i];
                    (void)M11_GameView_HandlePointer(state, x + w / 2, 33 + y + h / 2, 1);
                    if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != expected) {
                        fprintf(stderr, "chest=%d slot=%d step=%d got=%04x expected=%04x\n",
                            c, i, step, DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state), expected);
                        return 0;
                    }
                    if(dm1_test_release_pointer(state,
                        x + w / 2, 33 + y + h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34,1)==M11_GAME_INPUT_IGNORED)return 0;
                    if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != expected) {
                        fprintf(stderr, "chest=%d slot=%d release step=%d got=%04x expected=%04x\n",
                            c, i, step, DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state), expected);
                        return 0;
                    }
                }
            }
            /* Exercise the player-facing inventory toggle that shuts the
             * source chest panel, rather than committing through the test
             * helper.  The original chest chain below is the persistence
             * oracle for CHEST.C F0334. */
            if (M11_GameView_HandleInput(state,
                                         M12_MENU_INPUT_INVENTORY_TOGGLE) !=
                    M11_GAME_INPUT_REDRAW ||
                state->inventoryPanelActive ||
                DM1_V1_M11Runtime_GetOpenChestThingPc34Compat(state) !=
                    THING_NONE) {
                fprintf(stderr,
                        "chest=%d inventory-toggle did not close the original chest panel\n",
                        c);
                return 0;
            }
            next = state->world.things->containers[c].slot;
            for (i = 0; i < count; ++i) {
                if (next != contents[i]) {
                    fprintf(stderr, "chest=%d closed slot=%d got=%04x expected=%04x\n", c, i, next, contents[i]);
                    return 0;
                }
                next = F0512_DUNGEON_GetThingNext_Compat(state->world.things, next);
            }
            if (next != THING_ENDOFLIST) return 0;
            if (count && state->world.things->containerCount > 1) {
                int otherIndex = (c + 1) % state->world.things->containerCount;
                unsigned short other = (unsigned short)((THING_TYPE_CONTAINER << 10) | otherIndex);
                unsigned short otherHead = state->world.things->containers[otherIndex].slot;
                int x, y, w, h;
                /* The player-facing toggle above closed both chest and
                 * inventory. Reopen the panel before the owner-switch case. */
                state->inventoryPanelActive = 1;
                if (!DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(state) ||
                    !M11_GameView_GetV1ChestSlotBoxZone(0, &x, &y, &w, &h)) return 0;
                (void)M11_GameView_HandlePointer(state, x + w / 2, 33 + y + h / 2, 1);
                if(dm1_test_release_pointer(state,
                    x + w / 2, 33 + y + h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34,1)==M11_GAME_INPUT_IGNORED)return 0;
                state->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = other;
                /* F0333:34-41 closes G0426 before changing owner. */
                if (!DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(state) ||
                    DM1_V1_M11Runtime_GetOpenChestThingPc34Compat(state) != other ||
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != contents[0]) return 0;
                next = state->world.things->containers[c].slot;
                for (i = 1; i < count; ++i) {
                    if (next != contents[i]) return 0;
                    next = F0512_DUNGEON_GetThingNext_Compat(state->world.things, next);
                }
                if (next != THING_ENDOFLIST) return 0;
                DM1_V1_M11Runtime_CloseOpenChestPc34Compat(state);
                if (state->world.things->containers[otherIndex].slot != otherHead) return 0;
                /* Restore the disposable test placement through G0425's
                 * close transaction; no original media is modified. */
                state->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = chest;
                if (!DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(state)) return 0;
                for (i = 0; i < 8; ++i)
                    state->v1OpenChestSlots[i] = i < count ? contents[i] : THING_NONE;
                DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(state);
                DM1_V1_M11Runtime_CloseOpenChestPc34Compat(state);
            }
        }
        checked += count;
    }
    state->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] = THING_NONE;
    printf("ok: original chest contents roundtripped (%d residents)\n", checked);
    return checked > 0;
}

/* ReDMCSB CHAMPION.C F0302:689-711 exchanges G4055 and the selected
 * slot. A mouse release must not undo the press-owned exchange. Use each
 * original decoded Thing, including scrolls and containers, in both modes. */
/* Failure-only readout of the actual first assertion; no fixture repairs. */
static int inventory_roundtrip_failure(const M11_GameViewState *state,unsigned short thing,
    const char *stage,int wantedMode,int slot,int hostSlot,int step,
    int expectedKnown,unsigned short expectedHand,unsigned short expectedSlot)
{
    const struct Dm1V1InputCommandQueuePc34Compat *q=&state->dm1V1MovementPipeline.commandQueue;
    unsigned short actualSlot=hostSlot>=0&&hostSlot<CHAMPION_SLOT_COUNT?
        state->world.party.champions[0].inventory[hostSlot]:THING_NONE;
    fprintf(stderr,"INVENTORY_FIRST_FAILURE stage=%s thing%04x wantedMode%d actualMode%d slot%d hostSlot%d step%d expectedKnown%d expectedHand%04x actualHand%04x expectedSlot%04x actualSlot%04x queue%u head%d pending%d locked%d drag%d dragSlot%d normal%d visible%d inventory%d ordinal%d leader%d accepted%llu committed%llu eye%d hidden%d ignore%d GT%u\n",
        stage,thing,wantedMode,(int)state->presentationMode,slot,hostSlot,step,expectedKnown,
        expectedHand,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state),expectedSlot,actualSlot,
        q->count,q->count?q->commands[0].command:0,q->pendingClickPresent,q->locked,
        state->v1InventoryDragActive,state->v1InventoryDragSourceSlotBox,state->dm1NormalPanel,
        state->dm1VisiblePanel,state->inventoryPanelActive,state->dm1InventoryChampionOrdinal,
        state->world.party.activeChampionIndex,q->desktopAcceptedDownSerial,q->desktopCommittedDownSerial,
        state->v1EyePressActive,state->dm1SourcePointerHidden,state->dm1IgnoreMouseMovements,state->world.gameTick);
    return 0;
}
static int check_inventory_roundtrip(M11_GameViewState *state,
                                     unsigned short thing)
{
    int modes[] = { M12_PRESENTATION_V1_ORIGINAL,
                    M12_PRESENTATION_V21_UPSCALED };
    /* DATA.C G0038:1049-1079, independent source slot-mask oracle. */
    static const unsigned int slotMasks[30] = {
        0xffff, 0xffff, 2, 8, 16, 32, 256, 128, 128, 128, 4, 256, 64,
        0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
        0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff
    };
    static const int hostSlots[30] = {
        19, 20, 0, 2, 3, 4, 6, 9, 8, 10, 1, 5, 7,
        11, 12, 13, 14, 15, 16, 17, 18, 21, 22, 23, 24, 25, 26, 27, 28, 29
    };
    unsigned int allowed = dm1_v1_dungeon_get_object_allowed_slots_pc34(
        state->world.things, thing);
    int x, y, w, h;
    int mode, inventorySlot;
    for (mode = 0; mode < 2; ++mode) {
      for (inventorySlot = 0; inventorySlot < 30; ++inventorySlot) {
        int step;
        int hostSlot = hostSlots[inventorySlot];
        int admitted = (allowed & slotMasks[inventorySlot]) != 0;
        if (!M11_GameView_GetV1InventorySourceSlotBoxZone(
                inventorySlot + 8, &x, &y, &w, &h))
            return inventory_roundtrip_failure(state,thing,"slot-zone",modes[mode],inventorySlot,hostSlot,-1,0,THING_NONE,THING_NONE);
        state->presentationMode = modes[mode];
        state->inventoryPanelActive = 1;
        state->world.party.champions[0].inventory[hostSlot] =
            THING_NONE;
        if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(state, thing))
            return inventory_roundtrip_failure(state,thing,"set-held-thing",modes[mode],inventorySlot,hostSlot,-1,1,thing,THING_NONE);
        for (step = 0; step < (admitted ? 2 : 1); ++step) {
            unsigned short hand = (step || !admitted) ? thing : THING_NONE;
            unsigned short slot = (step || !admitted) ? THING_NONE : thing;
            (void)M11_GameView_HandlePointer(state, x + w / 2,
                    33 + y + h / 2, 1);
            if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != hand ||
                state->world.party.champions[0].inventory[hostSlot] != slot) {
                fprintf(stderr, "slot=%d mode=%d admitted=%d step=%d\n",
                        inventorySlot, modes[mode], admitted, step);
                return inventory_roundtrip_failure(state,thing,"simple-press",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
            }
            M11_GameInputResult releaseResult;
            if(!dm1_test_release_pointer_checked(state,x + w / 2,
                33 + y + h / 2,DM1_V1_MOUSE_MASK_LEFT_PC34,1,&releaseResult))
                return inventory_roundtrip_failure(state,thing,"simple-release-protocol",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
            /* An inadmissible Modern placement never started a drag. Its
             * unchecked release is correctly IGNORED, not a helper failure. */
            if(releaseResult!=M11_GAME_INPUT_REDRAW &&
               !(modes[mode]==M12_PRESENTATION_V21_UPSCALED && !admitted &&
                 releaseResult==M11_GAME_INPUT_IGNORED))
                return inventory_roundtrip_failure(state,thing,"simple-release-public-result",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
            if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != hand ||
                state->world.party.champions[0].inventory[hostSlot] != slot)
                return inventory_roundtrip_failure(state,thing,"simple-release-state",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
        }
        /* F0302 tests the incoming object's mask before removing either
         * Thing. Seed a distinct admissible original resident to check both
         * swap directions and rejection without manufacturing object data. */
        {
            unsigned short resident = find_slot_resident(state, thing,
                                                         slotMasks[inventorySlot]);
            if (resident == THING_NONE)
                return inventory_roundtrip_failure(state,thing,"distinct-admissible-resident",modes[mode],inventorySlot,hostSlot,-1,0,THING_NONE,THING_NONE);
            state->world.party.champions[0].inventory[hostSlot] = resident;
            for (step = 0; step < (admitted ? 2 : 1); ++step) {
                unsigned short hand = (step || !admitted) ? thing : resident;
                unsigned short slot = (step || !admitted) ? resident : thing;
                (void)M11_GameView_HandlePointer(state, x + w / 2,
                                                33 + y + h / 2, 1);
                if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != hand ||
                    state->world.party.champions[0].inventory[hostSlot] != slot)
                    return inventory_roundtrip_failure(state,thing,"swap-press",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
                M11_GameInputResult releaseResult;
                if(!dm1_test_release_pointer_checked(state,x + w / 2,
                    33 + y + h / 2,DM1_V1_MOUSE_MASK_LEFT_PC34,1,&releaseResult))
                    return inventory_roundtrip_failure(state,thing,"swap-release-protocol",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
                if(releaseResult!=M11_GAME_INPUT_REDRAW &&
                   !(modes[mode]==M12_PRESENTATION_V21_UPSCALED && !admitted &&
                     releaseResult==M11_GAME_INPUT_IGNORED))
                    return inventory_roundtrip_failure(state,thing,"swap-release-public-result",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
                if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != hand ||
                    state->world.party.champions[0].inventory[hostSlot] != slot)
                    return inventory_roundtrip_failure(state,thing,"swap-release-state",modes[mode],inventorySlot,hostSlot,step,1,hand,slot);
            }
            state->world.party.champions[0].inventory[hostSlot] = THING_NONE;
        }
      }
    }
    return 1;
}

static int check_type(M11_GameViewState *state, int thingType,
                      const char *label, int *outChecked)
{
    const struct DungeonThings_Compat *things = state->world.things;
    int count = things->thingCounts[thingType];
    int i;
    int failures = 0;

    for (i = 0; i < count; ++i) {
        unsigned short thing = (unsigned short)((thingType << 10) | i);
        const unsigned char *raw =
            dm1_v1_dungeon_get_thing_data_pc34(things, thing);
        DM1_V1_ObjectIconSourceZonePc34 zone;
        char name[96];
        int subtype;
        int info;
        int icon;

        if (!raw) {
            fprintf(stderr, "missing raw %s record %d\n", label, i);
            ++failures;
            continue;
        }
        subtype = dm1_v1_dungeon_get_object_subtype_pc34(things, thing);
        info = dm1_v1_dungeon_get_object_info_index_pc34(things, thing);
        icon = dm1_v1_dungeon_get_object_icon_index_pc34(
            things, thing, state->world.party.direction);
        memset(name, 0, sizeof(name));
        if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(state, thing) ||
            !DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(
                state, name, (int)sizeof(name)) || name[0] == '\0' ||
            strncmp(name, "WEAPON ", 7) == 0 ||
            strncmp(name, "ARMOUR ", 7) == 0 ||
            strncmp(name, "POTION ", 7) == 0 ||
            strncmp(name, "JUNK ", 5) == 0 ||
            subtype < 0 || info < 0 || icon < 0 ||
            !dm1_v1_object_icon_source_zone_pc34(icon, &zone) ||
            zone.graphic_index < 0 || zone.w != 16 || zone.h != 16) {
            fprintf(stderr,
                    "invalid real %s[%d]: subtype=%d info=%d icon=%d name='%s'\n",
                    label, i, subtype, info, icon, name);
            ++failures;
        } else if (!check_inventory_roundtrip(state, thing)) {
            fprintf(stderr, "real %s[%d] inventory roundtrip failed\n", label, i);
            return -1; /* Stop before later tests reuse this failed placement. */
        } else if (thingType == THING_TYPE_SCROLL) {
            int mode;
            int scrollOk = 1;
            /* PANEL.C F0342:1126-1131 routes original scrolls to F0341,
             * not the generic object-description dialog. Reading is not
             * an inventory transfer. Test real scroll records in both modes. */
            for (mode = 0; mode < 2; ++mode) {
                unsigned char framebuffer[320 * 200];
                state->presentationMode = mode ? M12_PRESENTATION_V21_UPSCALED :
                                                M12_PRESENTATION_V1_ORIGINAL;
                state->inventoryPanelActive = 1;
                dm1_test_current_mouse(state,20,54,2);
                if (dm1_test_eye_pointer(state, 20, 54, 1) !=
                        M11_GAME_INPUT_REDRAW ||
                    !state->v1ScrollPanelActive || state->v1ScrollPanelThing != thing ||
                    state->v1ObjectDescriptionPanelActive ||
                    M11_GameView_IsDialogOverlayActive(state)) scrollOk = 0;
                {
                    char expectedText[4096], presentedSource[4096];
                    /* PANEL.C F0341 reads the held scroll's own C02
                     * reference with SCROLL|DECODE_EVEN_IF_INVISIBLE.
                     * Verify the M11 owner selection separately from the
                     * common text decoder and presentation localization. */
                    int length = F0508_DUNGEON_DecodeTextStringThing_Compat(
                        state->world.things,
                        state->world.things->scrolls[i].textStringThingIndex,
                        DUNGEON_TEXT_TYPE_SCROLL | DUNGEON_TEXT_MASK_DECODE_EVEN_IF_INVISIBLE,
                        expectedText, sizeof(expectedText));
                    if (length <= 0 ||
                        !DM1_V1_M11Runtime_DecodeInventoryActionHandScrollTextPc34Compat(
                            state, presentedSource, sizeof(presentedSource)) ||
                        strcmp(expectedText, presentedSource) != 0) scrollOk = 0;
                }
                memset(framebuffer, 0, sizeof(framebuffer));
                M11_GameView_Draw(state, framebuffer, 320, 200);
                {
                    const M11_AssetSlot *panel = M11_AssetLoader_Load(&state->assetLoader, 23u);
                    int checkedPixels = 0;
                    /* PANEL.C F0341 uses original C023 at DATA.C G0032's
                     * (80,52). Check its outer edge independently of text
                     * layout; this does not claim glyph pixel parity. */
                    if (!panel || !panel->loaded || !panel->pixels ||
                        panel->width != 144 || panel->height != 73) scrollOk = 0;
                    else for (int py = 0; py < 73; ++py) for (int px = 0; px < 144; ++px) {
                        unsigned char source = panel->pixels[py * 144 + px];
                        if ((px > 1 && px < 142 && py > 1 && py < 71) || source == 8) continue;
                        if (framebuffer[(33 + 52 + py) * 320 + 80 + px] != source) scrollOk = 0;
                        ++checkedPixels;
                    }
                    if (!checkedPixels) scrollOk = 0;
                    if (panel && panel->pixels && panel->width == 144 && panel->height == 73) {
                        unsigned char expected[320 * 200];
                        char text[4096];
                        int inkPixels = 0;
                        DM1_V1_ScrollLayout layout;
                        memcpy(expected, framebuffer, sizeof(expected));
                        for (int py = 0; py < 73; ++py) for (int px = 0; px < 144; ++px)
                            if (panel->pixels[py * 144 + px] != 8)
                                expected[(85 + py) * 320 + 80 + px] = panel->pixels[py * 144 + px];
                        if (!M11_Font_IsLoaded(&state->originalFont) ||
                            !DM1_V1_M11Runtime_DecodeInventoryActionHandScrollTextPc34Compat(
                                state, text, sizeof(text))) scrollOk = 0;
                        else {
                            dm1_v1_text_scroll_measure_layout(text, &layout);
                            /* PANEL.C F0340 maps letters to M653's scroll
                             * alphabet and centers six-pixel character cells.
                             * Layout/font decoding are shared; raster placement
                             * and remapping are checked independently here. */
                            for (int line = 0; line < layout.storedLineCount; ++line) {
                                int length = (int)strlen(layout.lines[line]);
                                for (int character = 0; character < length; ++character) {
                                    unsigned char code = (unsigned char)layout.lines[line][character];
                                    if (code >= 'A' && code <= 'Z') code -= 64;
                                    else if (code >= '{') code -= 96;
                                    for (int y = 0; y < M11_FONT_CHAR_VISIBLE_H; ++y)
                                        for (int x = 0; x < 6; ++x) {
                                            /* Original I34E C696: C560=(0,101,84,35),
                                             * C101=(0,100,152,89), C100=144x73.
                                             * COORD.C F0636 resolves (163,86); PANEL.C
                                             * F0341 and TEXT2.C F0644 give raster top
                                             * 86-((7*n-2)/2)+6-4. Do not reuse the
                                             * renderer's legacy baseline as the oracle. */
                                            int dx = 163 - (length * 6 - 1) / 2 + character * 6 + x; /* F0645 */
                                            int dy = 33 + 86 - ((7 * layout.lineCount - 2) / 2) + 6 - 4 + line * 7 + y;
                                            if (dx >= 0 && dx < 320 && dy >= 0 && dy < 200)
                                                expected[dy * 320 + dx] = 15;
                                            if (dx >= 0 && dx < 320 && dy >= 0 && dy < 200 &&
                                                M11_Font_GetPixel(&state->originalFont,
                                                    code * M11_FONT_CHAR_CELL_WIDTH + M11_FONT_X_OFFSET + x, y)) {
                                                expected[dy * 320 + dx] = 0;
                                                ++inkPixels;
                                            }
                                        }
                                }
                            }
                            for (int py = 0; py < 73; ++py) for (int px = 0; px < 144; ++px)
                                /* F0339's eye lies at (83,57), 16 by 9. */
                                if (!(px >= 3 && px < 19 && py >= 5 && py < 14) &&
                                    expected[(85 + py) * 320 + 80 + px] != framebuffer[(85 + py) * 320 + 80 + px])
                                    scrollOk = 0;
                            if (inkPixels == 0) scrollOk = 0;
                        }
                    }
                }
                dm1_test_current_mouse(state,20,54,0);
                if(dm1_test_release_pointer(state,20,54,DM1_V1_MOUSE_MASK_LEFT_PC34,0)==
                        M11_GAME_INPUT_IGNORED || state->v1EyePressActive ||
                   state->dm1SourcePointerHidden || state->dm1IgnoreMouseMovements)
                    scrollOk = 0;
                if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state) != thing)
                    scrollOk = 0;
            }
            if (!scrollOk) {
                fprintf(stderr, "real scroll[%d] eye route failed\n", i);
                ++failures;
            } else ++*outChecked;
        } else {
            ++*outChecked;
        }
    }
    return failures;
}

static int check_original_food_completion(M11_GameViewState *state)
{
    unsigned char framebuffer[320 * 200];
    unsigned char beforeFrame[320 * 200];
    int panelX, panelY, panelW, panelH;
    unsigned short food = THING_NONE;
    int queuedBefore = state->audioState.queuedSampleCount;
    M11_AudioMarker markerBefore = state->audioState.lastMarker;
    int sampleCount = state->audioState.originalSounds[DM1_SND_SWALLOW].sampleCount;
    for (int i = 0; i < state->world.things->junkCount; ++i) {
        unsigned short candidate = (unsigned short)((THING_TYPE_JUNK << 10) | i);
        const unsigned char *raw = dm1_v1_dungeon_get_thing_data_pc34(
            state->world.things, candidate);
        if (raw && !(raw[0] == 255 && raw[1] == 255) &&
            (raw[2] & 127) >= 29 && (raw[2] & 127) <= 36) {
            food = candidate;
            break;
        }
    }
    if (food == THING_NONE || !state->audioState.initialized || sampleCount <= 0) {
        fprintf(stderr, "food setup thing=%04x audio=%d\n", food, state->audioState.initialized);
        return 0;
    }
    /* Injected edge clock tests order, not the original raster frequency.
     * Food and sound bytes must still come from the loaded original media. */
    if (!M11_GameView_BindI34EVgaFoodClock(state, 1000, 1)) return 0;
    state->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    /* PANEL.C F0355 -> F0347 -> F0345 owns BOTH G2008/G0424. A
     * legacy visible flag alone must not counterfeit this normal panel. */
    if(state->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]!=THING_NONE ||
       state->world.party.activeChampionIndex!=0)return 0;
    if(state->inventoryPanelActive &&
       (M11_GameView_HandleInput(state,M12_MENU_INPUT_INVENTORY_TOGGLE)!=M11_GAME_INPUT_REDRAW ||
        state->inventoryPanelActive))return 0;
    if(M11_GameView_HandleInput(state,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_REDRAW ||
       !state->inventoryPanelActive || state->dm1InventoryChampionOrdinal!=1 ||
       state->dm1NormalPanel!=M11_DM1_PANEL_FOOD || state->dm1VisiblePanel!=M11_DM1_PANEL_FOOD ||
       !state->v1FoodWaterPanelActive)return 0;
    state->world.party.champions[0].food = 0;
    state->audioState.lastSoundIndex = -1;
    if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(state, food)) return 0;
    if (!M11_GameView_GetV1InventoryPanelZone(&panelX, &panelY, &panelW, &panelH))
        return 0;
    /* COORD.C G2068: inventory viewport starts at screen y=33. */
    panelY += 33;
    if (panelX < 0 || panelY < 0 || panelX + panelW > 320 || panelY + panelH > 200)
        return 0;
    memset(beforeFrame, 0, sizeof(beforeFrame));
    M11_GameView_Draw(state, beforeFrame, 320, 200);
    /* This sample is independent of historical accepted input. F0349 only
     * queries LEFT for empty-hand hold; here the actual hand contains food. */
    dm1_test_current_mouse(state,60,54,DM1_V1_MOUSE_MASK_LEFT_PC34);
    (void)M11_GameView_HandlePointer(state, 60, 54, 1);
    if (!state->v1FoodCommandPending || state->world.party.champions[0].food <= 0) {
        fprintf(stderr, "food admission pending=%d food=%d queue%u locked%d pendingClick%d eye%d hidden%d ignore%d mouth%d normal%d visible%d cursor%04x accepted%llu committed%llu\n",
                state->v1FoodCommandPending,state->world.party.champions[0].food,
                state->dm1V1MovementPipeline.commandQueue.count,state->dm1V1MovementPipeline.commandQueue.locked,
                state->dm1V1MovementPipeline.commandQueue.pendingClickPresent,state->v1EyePressActive,
                state->dm1SourcePointerHidden,state->dm1IgnoreMouseMovements,state->dm1PressingMouth,
                state->dm1NormalPanel,state->dm1VisiblePanel,DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state),
                state->dm1V1MovementPipeline.commandQueue.desktopAcceptedDownSerial,
                state->dm1V1MovementPipeline.commandQueue.desktopCommittedDownSerial);
        return 0;
    }
    /* Timer modality must not deadlock F0349's real synchronous wait. */
    SessionTimerRuntime_Init(&state->sessionTimerRuntime, 15);
    (void)M11_GameView_TickSessionTimerMs(state, 900000);
    if (!state->sessionTimerForcedPauseDialogActive ||
        M11_GameView_AdvanceFoodSourceVblank(state) != M11_GAME_INPUT_IGNORED ||
        M11_GameView_AdvanceFoodClockMs(state, 1000) != M11_GAME_INPUT_IGNORED ||
        !state->v1FoodCommandPending || state->v1FoodCompletionCount != 0 ||
        state->audioState.queuedSampleCount != queuedBefore ||
        M11_GameView_HandleInput(state, M12_MENU_INPUT_BACK) != M11_GAME_INPUT_REDRAW ||
        state->sessionTimerForcedPauseDialogActive || state->audioState.hostPaused ||
        !state->v1FoodCommandPending) {
        fputs("timer pause blocked dismissal or advanced pending original food\n", stderr);
        return 0;
    }
    SessionTimerRuntime_Init(&state->sessionTimerRuntime, 0);
    for (int edge = 1; edge <= 36; ++edge) {
        if (state->audioState.lastSoundIndex != -1 ||
            state->audioState.queuedSampleCount != queuedBefore) return 0;
        (void)M11_GameView_AdvanceFoodSourceVblank(state);
        if (state->v1FoodAwaitingPresentation) {
            memset(framebuffer, 0, sizeof(framebuffer));
            M11_GameView_Draw(state, framebuffer, 320, 200);
            for (int row = 0; row < panelH; ++row) {
                size_t offset = (size_t)(panelY + row) * 320 + panelX;
                if (memcmp(framebuffer + offset, beforeFrame + offset, (size_t)panelW)) {
                    fputs("food panel changed before swallow\n", stderr);
                    return 0;
                }
            }
            /* Explicit test-presenter acknowledgement, not a display capture. */
            if (!M11_GameView_AcknowledgeFoodPresentation(
                    state, state->v1FoodPresentationSerial)) return 0;
        }
    }
    if (state->v1FoodCommandPending || state->v1FoodCompletionCount != 1 ||
        state->audioState.lastSoundIndex != DM1_SND_SWALLOW ||
        state->audioState.lastMarker != markerBefore ||
        state->audioState.queuedSampleCount != queuedBefore + sampleCount) {
        fprintf(stderr, "food completion pending=%d count=%u sound=%d queued=%d/%d samples=%d\n",
                state->v1FoodCommandPending, state->v1FoodCompletionCount,
                state->audioState.lastSoundIndex, state->audioState.queuedSampleCount,
                queuedBefore, sampleCount);
        return 0;
    }
    (void)M11_GameView_AdvanceFoodSourceVblank(state);
    if (state->audioState.queuedSampleCount != queuedBefore + sampleCount) return 0;
    dm1_test_current_mouse(state,60,54,0);
    if(dm1_test_release_pointer(state,60,54,DM1_V1_MOUSE_MASK_LEFT_PC34,0)==
            M11_GAME_INPUT_IGNORED)return 0;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(state, framebuffer, 320, 200);
    {
        int changed = 0;
        for (int row = 0; row < panelH; ++row) {
            size_t offset = (size_t)(panelY + row) * 320 + panelX;
            changed |= memcmp(framebuffer + offset, beforeFrame + offset, (size_t)panelW) != 0;
        }
        if (!changed) {
            fputs("food panel did not expose committed food after swallow\n", stderr);
            return 0;
        }
    }
    puts("ok: original DOS food completes with C08 and no generated audio marker");
    return 1;
}

int main(void)
{
    /* Every expectation in this corpus comes from the canonical DOS PC 3.4
     * tables.  Require its archive rather than selecting an arbitrary DM1
     * directory that may contain a different language or revision. */
    const char *dataDir = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    M11_GameViewState state;
    int checked = 0;
    int failures = 0;

    if (!dataDir || !dataDir[0]) {
        puts("skip: FIRESTAFF_DM1_PC34_ARCHIVE is not set");
        return 77;
    }
    M11_GameView_Init(&state);
    if (!M11_GameView_StartDm1(&state, dataDir) || !state.world.things ||
        !state.dm1ObjectNameTableValid || !state.originalFontAvailable) {
        fprintf(stderr, "DM1 real object corpus failed to start\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (state.world.lifecycle.lastCreatureAttackTime != UINT32_MAX - 199u) {
        fputs("FAIL: DOS startup lost PROJEXPL.C:5 attack-time sentinel\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (state.v1FoodVblankHzNumerator != 25175000u ||
        state.v1FoodVblankHzDenominator != 359200u) {
        fputs("FAIL: authenticated I34E archive did not bind VGA food clock\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    F0600_CHAMPION_InitEmpty_Compat(&state.world.party.champions[0]);
    state.world.party.championCount = 1;
    state.world.party.activeChampionIndex = 0;
    state.world.party.champions[0].present = 1;
    state.world.party.champions[0].hp.current = 100;
    state.world.party.champions[0].hp.maximum = 100;
    if (!check_original_chests(&state)) {
        fprintf(stderr, "original chest content/ownership roundtrip failed\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    /* ReDMCSB G0237 has 180 rows.  The key/junk tail is easy to shift when
     * hand-copying the aspect table: a missing row silently selects a later
     * object's art while C still accepts the initializer. */
    {
        static const int expectedJunkAspects[32] = {
            62, 62, 62, 62,
            76, 3, 60, 61, 27, 28, 25, 26,
            71, 70, 5, 66, 15, 15, 58, 59,
            59, 79, 63, 64, 72, 73, 74, 75,
            77, 78, 74, 41
        };
        int i;
        for (i = 0; i < 32; ++i) {
            int subtype = 21 + i;
            if (dm1_item_aspect_index(THING_TYPE_JUNK, subtype) !=
                expectedJunkAspects[i]) {
                fprintf(stderr,
                        "invalid G0237 junk aspect: subtype %d aspect=%d expected=%d\n",
                        subtype,
                        dm1_item_aspect_index(THING_TYPE_JUNK, subtype),
                        expectedJunkAspects[i]);
                ++failures;
            }
        }
    }
    {
        int result=check_type(&state, THING_TYPE_WEAPON, "weapon", &checked);
        if(result<0){M11_GameView_Shutdown(&state);return 1;}
        failures+=result;
    }
    {
        int result=check_type(&state, THING_TYPE_ARMOUR, "armour", &checked);
        if(result<0){M11_GameView_Shutdown(&state);return 1;}
        failures+=result;
    }
    {
        int result=check_type(&state, THING_TYPE_SCROLL, "scroll", &checked);
        if(result<0){M11_GameView_Shutdown(&state);return 1;}
        failures+=result;
    }
    {
        int result=check_type(&state, THING_TYPE_POTION, "potion", &checked);
        if(result<0){M11_GameView_Shutdown(&state);return 1;}
        failures+=result;
    }
    {
        int result=check_type(&state, THING_TYPE_CONTAINER, "container", &checked);
        if(result<0){M11_GameView_Shutdown(&state);return 1;}
        failures+=result;
    }
    {
        int result=check_type(&state, THING_TYPE_JUNK, "junk", &checked);
        if(result<0){M11_GameView_Shutdown(&state);return 1;}
        failures+=result;
    }
    DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&state);
    if (!check_original_food_completion(&state)) {
        fputs("FAIL: original food deferred C08 transport\n", stderr);
        ++failures;
    }
    M11_GameView_Shutdown(&state);

    if (failures != 0) {
        fprintf(stderr, "FAIL: %d real DM1 object records\n", failures);
        return 1;
    }
    printf("ok: real DM1 names/icons and Original/V2.1 inventory roundtrips verified (%d records)\n",
           checked);
    return 0;
}
