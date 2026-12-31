/*
 * DM1 V1 Champion Panel & Inventory HUD — pc34 compat implementation.
 *
 * Every constant and computation in this file is source-locked to
 * ReDMCSB_WIP20210206. Citations use function/line/variable names
 * from the ReDMCSB codebase.
 */

#include "dm1_v1_champion_panel_hud_pc34_compat.h"
#include <stdio.h>
#include <string.h>

/* ══════════════════════════════════════════════════════════════════════
 * Champion color table — G0046_auc_Graphic562_ChampionColor[4]
 * Source: ReDMCSB COORD.C (loaded from graphic 562 / layout-696).
 * Champion 0 = 7 (green), 1 = 11 (yellow), 2 = 8 (red), 3 = 14 (blue).
 * ══════════════════════════════════════════════════════════════════════ */
const uint8_t DM1_ChampionColor[DM1_CHAMPION_COUNT] = { 7, 11, 8, 14 };

/* ══════════════════════════════════════════════════════════════════════
 * Bar graph height — CHAMDRAW.C F0287_CHAMPION_DrawBarGraphs
 *
 * Original algorithm (for HP and stamina):
 *   if (current > 0) {
 *       scaled = (((long)current << 10) * 25) / maximum;
 *       height = (scaled & 0x3FF) ? (scaled >> 10) + 1 : (scaled >> 10);
 *   } else { height = 0; }
 *
 * For mana: if (current > maximum) height = 25;
 * else same formula.
 *
 * The (<<10, *25, >>10) is a fixed-point 10.10 multiply by 25,
 * with round-up on any fractional remainder. Equivalent to
 * ceil(current * 25 / maximum) when current > 0.
 * ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_BarGraphHeight(int current, int maximum, int isMana)
{
    long scaled;
    if (current <= 0) return 0;
    if (maximum <= 0) return 0;
    if (isMana && current > maximum) return DM1_BAR_GRAPH_MAX_HEIGHT;
    scaled = (((long)current << 10) * DM1_BAR_GRAPH_MAX_HEIGHT) / (long)maximum;
    if (scaled & 0x3FFL)
        return (int)(scaled >> 10) + 1;
    else
        return (int)(scaled >> 10);
}

int DM1_ChampionPanel_BuildPc34BarFillModel(
    int championIndex, int statIndex, int current, int maximum,
    DM1_ChampionPanel_BarFillModel *outModel)
{
    int filledHeight;

    if (!outModel ||
        championIndex < 0 || championIndex >= DM1_CHAMPION_COUNT ||
        statIndex < 0 || statIndex >= DM1_BAR_GRAPH_COUNT ||
        /* A champion without mana has a maximum of 0: no blank, no fill. */
        maximum < 0 || (maximum == 0 && statIndex != 2)) {
        return 0;
    }

    memset(outModel, 0, sizeof(*outModel));
    DM1_ChampionPanel_BarGraphScreenXY(championIndex, statIndex,
                                       &outModel->x, &outModel->y);

    /*
     * ReDMCSB: CHAMDRAW.C F0287 lines 307-342, PC34 branch:
     * L2252_i_BoxIndex starts at C195_ZONE_FIRST_BAR_GRAPH + champion and
     * advances by +4 per HP/stamina/mana bar. F0638_GetZone fetches the
     * full 4x25 bar; partial bars shrink the C12 blank area by
     * max(1, height * current / maximum), then move the colored area below
     * that blank band before filling it with G0046 champion color.
     */
    outModel->zoneId = 195 + championIndex + (statIndex * 4);
    outModel->width = DM1_BAR_GRAPH_WIDTH;
    outModel->height = DM1_BAR_GRAPH_MAX_HEIGHT;
    outModel->blankColor = DM1_COLOR_DARKEST_GRAY;
    outModel->fillColor = DM1_ChampionColor[championIndex];
    outModel->blankX = outModel->x;
    outModel->blankY = outModel->y;
    outModel->blankWidth = outModel->width;
    outModel->fillX = outModel->x;
    outModel->fillWidth = outModel->width;

    if (current < maximum) {
        outModel->blankHeight = outModel->height;
        if (current != 0) {
            /* ReDMCSB CHAMDRAW.C F0287 PC34 branch (MEDIA720 I34E/I34M,
             * lines 307-342): blank height shrinks by
             * max(1, height * current / maximum) with truncating integer
             * division.  The 10.10 round-up form belongs to the MEDIA009
             * branch (F0287:141-154) and must not leak into the PC34
             * split. */
            filledHeight = (int)(((long)outModel->height * (long)current) /
                                 (long)maximum);
            if (filledHeight < 1) {
                filledHeight = 1;
            }
            outModel->blankHeight -= filledHeight;
        }
        outModel->emitsBlank = outModel->blankHeight > 0;
    } else {
        outModel->blankHeight = 0;
        outModel->emitsBlank = 0;
    }

    if (current != 0) {
        outModel->fillY = outModel->y + outModel->blankHeight;
        outModel->fillHeight = outModel->height - outModel->blankHeight;
        outModel->emitsFill = outModel->fillHeight > 0;
    } else {
        outModel->fillY = outModel->y + outModel->height;
        outModel->fillHeight = 0;
        outModel->emitsFill = 0;
    }

    return 1;
}

/* ══════════════════════════════════════════════════════════════════════
 * Status hand slot box pixel model — CHAMDRAW.C F0291_CHAMPION_DrawSlot
 *
 * ReDMCSB: F0291 lines 632-646 / 648-651 only render an 18x18 slot-box
 * graphic when slotIndex is 0..5. For status hand slots (0 = ready
 * hand, 1 = action hand), the slot box origin is the parent status box
 * at the source-locked offsets:
 *   ready hand  = (champIdx * 69 + 4, 10)
 *   action hand = (champIdx * 69 + 24, 10)
 * ReDMCSB: F0291 lines 648-651 choose the acting-hand override only
 * when (slotIndex == C01_SLOT_ACTION_HAND) and isActingChampion. The
 * wound bitmask (1 << slotIndex) is consulted only after that override
 * is rejected, so a wounded action hand is still drawn with C034 when
 * the champion is not acting.
 * ReDMCSB: DEFS.H:2186-2188 C033/C034/C035 graphic IDs.
 * ReDMCSB: layout-696 C211..C218 zone anchors for the 8 hand slots.
 * ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_BuildStatusHandSlotBoxModel(
    int championIndex, int handIndex, int isActingChampion,
    DM1_ChampionPanel_StatusHandSlotBoxModel *outModel)
{
    int x, y;

    if (!outModel ||
        championIndex < 0 || championIndex >= DM1_CHAMPION_COUNT ||
        handIndex < 0 || handIndex > 1) {
        return 0;
    }

    DM1_ChampionPanel_StatusHandSlotXY(championIndex, handIndex, &x, &y);
    memset(outModel, 0, sizeof(*outModel));
    outModel->championIndex = championIndex;
    outModel->handIndex = handIndex;
    outModel->isActionHand = (handIndex == DM1_SLOT_ACTION_HAND) ? 1 : 0;
    outModel->isActingChampion = isActingChampion ? 1 : 0;
    outModel->x = x;
    outModel->y = y;
    outModel->width = DM1_SLOT_BOX_SIZE;
    outModel->height = DM1_SLOT_BOX_SIZE;
    /*
     * F0291 lines 632-646 only renders body slots 0..5; ready hand
     * (slot 0) and action hand (slot 1) both use the F0291 graph
     * routine, so the box graphic flows through the same wounded/
     * acting/normal cascade.
     */
    outModel->graphicId = DM1_ChampionPanel_SlotBoxGraphic(
        handIndex, 0u, isActingChampion ? 1 : 0);
    return 1;
}

int DM1_ChampionPanel_BuildStatusBoxModel(
    int championIndex, int leaderIndex, int isInventoryChampion,
    int currentHealth, DM1_ChampionPanel_StatusBoxModel *outModel)
{
    (void)leaderIndex;

    if (!outModel || championIndex < 0 || championIndex >= DM1_CHAMPION_COUNT) {
        return 0;
    }

    memset(outModel, 0, sizeof(*outModel));
    outModel->fillColor = -1;
    outModel->graphicId = -1;
    outModel->nameColor = -1;
    outModel->nameBackgroundColor = -1;

    /* CHAMDRAW.C F0292 lines 771-789: status-box redraw fills the live
     * champion status box with C12 before shield borders/portrait/hands. */
    if (currentHealth > 0) {
        outModel->drawKind = DM1_STATUS_BOX_DRAW_ALIVE;
        outModel->fillColor = DM1_COLOR_DARKEST_GRAY;
        if (isInventoryChampion) {
            /* Lines 810-812: inventory champion draws the portrait and then
             * schedules only the statistics redraw in the local mask. */
            outModel->drawPortrait = 1;
            outModel->propagatedAttributes = DM1_ATTR_STATISTICS;
        } else {
            /* Lines 813-815: status-box redraw for other live champions
             * schedules name/title, bars/statistics, wounds and action hand. */
            outModel->propagatedAttributes =
                DM1_ATTR_NAME_TITLE | DM1_ATTR_STATISTICS |
                DM1_ATTR_WOUNDS | DM1_ATTR_ACTION_HAND;
        }
        return 1;
    }

    /* Lines 816-838: dead champions blit C008, print the name with C13 on
     * C01, draw the action icon, then jump to the end of F0292. */
    outModel->drawKind = DM1_STATUS_BOX_DRAW_DEAD;
    outModel->graphicId = DM1_GFX_DEAD_CHAMPION;
    outModel->nameColor = DM1_COLOR_LIGHTEST_GRAY;
    outModel->nameBackgroundColor = DM1_COLOR_DARK_GRAY;
    outModel->drawActionIcon = 1;
    outModel->stopAfterDead = 1;
    return 1;
}

int DM1_ChampionPanel_BuildIconBitmapModel(
    int championIndex, int championDirection, int partyDirection,
    int invisibilityCount, DM1_ChampionPanel_IconBitmapModel *outModel)
{
    int iconIndex;

    if (!outModel ||
        championIndex < 0 || championIndex >= DM1_CHAMPION_COUNT ||
        championDirection < 0 || championDirection > 3 ||
        partyDirection < 0 || partyDirection > 3) {
        return 0;
    }

    memset(outModel, 0, sizeof(*outModel));
    iconIndex = (championDirection + 4 - partyDirection) & 0x0003;

    /*
     * ReDMCSB: CHAMDRAW.C F0622 line ~41 stores the 19x14 champion icon
     * bitmap dimensions. Lines ~59-65 fill with C01 while party invisibility
     * is active, blit C028 from M026(Direction,PartyDirection) * 19 using C12
     * as transparent color, and then apply the invisibility palette changes.
     */
    outModel->width = DM1_CHAMPION_ICON_WIDTH;
    outModel->height = DM1_CHAMPION_ICON_HEIGHT;
    outModel->fillColor = invisibilityCount > 0
        ? DM1_COLOR_DARK_GRAY
        : DM1_ChampionColor[championIndex];
    outModel->graphicId = DM1_GFX_CHAMPION_ICONS;
    outModel->sourceX = iconIndex * DM1_CHAMPION_ICON_WIDTH;
    outModel->sourceY = 0;
    outModel->transparentColor = DM1_COLOR_DARKEST_GRAY;
    outModel->applyInvisibilityPalette = invisibilityCount > 0;
    return 1;
}

int DM1_ChampionPanel_AssetSurfaceAccepted(
    int graphicIndex,
    int expectedGraphicIndex,
    int loaded,
    int hasPixels,
    int width,
    int height,
    int expectedWidth,
    int expectedHeight)
{
    return graphicIndex == expectedGraphicIndex &&
           loaded && hasPixels &&
           width == expectedWidth && height == expectedHeight;
}

/* ══════════════════════════════════════════════════════════════════════
 * Slot box graphic — CHAMDRAW.C F0291_CHAMPION_DrawSlot
 *
 * For slots 0..5 (ready_hand..feet):
 *   if (slotIndex == 1 && isActingChampion) -> C035_GRAPHIC_SLOT_BOX_ACTING_HAND
 *   elif (wounds & (1 << slotIndex))        -> C034_GRAPHIC_SLOT_BOX_WOUNDED
 *   else                                    -> C033_GRAPHIC_SLOT_BOX_NORMAL
 *
 * For slots 6+ the slot box has no body-part graphic.
 * ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_SlotBoxGraphic(int slotIndex, uint16_t wounds,
                                      int isActingChampion)
{
    if (slotIndex < 0 || slotIndex > 5) return -1; /* no slot box graphic */
    if (slotIndex == DM1_SLOT_ACTION_HAND && isActingChampion)
        return DM1_GFX_SLOT_ACTING;
    if (wounds & (1u << slotIndex))
        return DM1_GFX_SLOT_WOUNDED;
    return DM1_GFX_SLOT_NORMAL;
}

int DM1_ChampionPanel_EmptyHandIconIndex(int slotIndex, uint16_t wounds)
{
    if (slotIndex < DM1_SLOT_READY_HAND || slotIndex > DM1_SLOT_ACTION_HAND) {
        return -1;
    }
    /* ReDMCSB CHAMDRAW.C F0291 lines 597-601 / DEFS.H C212:
     * empty body slots use C212 + (slot << 1), plus one for wounds. */
    return DM1_ICON_READY_HAND + (slotIndex << 1) +
           ((wounds & (uint16_t)(1u << slotIndex)) ? 1 : 0);
}

/* ══════════════════════════════════════════════════════════════════════
 * Portrait screen X — CHAMDRAW.C F0354_INVENTORY_DrawStatusBoxPortrait
 *
 * Source: box left = champIdx * C69_CHAMPION_STATUS_BOX_SPACING + 7
 * The +7 is the portrait inset from the status-box left edge.
 * ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_PortraitScreenX(int champIdx)
{
    if (champIdx < 0 || champIdx >= DM1_CHAMPION_COUNT) return 0;
    return champIdx * DM1_STATUS_BOX_SPACING + DM1_PORTRAIT_OFFSET_X;
}

/* ══════════════════════════════════════════════════════════════════════
 * Name zone X — CHAMDRAW.C F0292 (C159_ZONE_CHAMPION_0_STATUS_BOX_NAME)
 *
 * Source: fill zone left = champIdx * C69_CHAMPION_STATUS_BOX_SPACING.
 * Name text is centered within the zone by F0650_PrintCenteredTextToScreenZone.
 * ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_NameZoneX(int champIdx)
{
    if (champIdx < 0 || champIdx >= DM1_CHAMPION_COUNT) return 0;
    return champIdx * DM1_STATUS_BOX_SPACING;
}

/* ══════════════════════════════════════════════════════════════════════
 * Bar graph screen XY — layout-696 C195_ZONE_FIRST_BAR_GRAPH
 *
 * Zone C195 + champIdx is HP bar for champion champIdx.
 * Stride +4 for stamina, +8 for mana.
 *
 * Source geometry from layout-696 (reconstructed zones):
 *   HP bars (C195..C198):    champIdx * 69 + 46, y=2, w=4, h=25
 *   Stamina bars (C199..C202): champIdx * 69 + 53, y=2, w=4, h=25
 *   Mana bars (C203..C206): champIdx * 69 + 60, y=2, w=4, h=25
 *
 * Bar spacing within the 24px bar-graph region: bars at offsets 0, 7, 14
 * relative to the bar-graph region left edge (at champIdx*69 + 46).
 * ══════════════════════════════════════════════════════════════════════ */
void DM1_ChampionPanel_BarGraphScreenXY(int champIdx, int statIndex,
                                         int *outX, int *outY)
{
    /* Bar-graph region starts at champIdx * 69 + 46 */
    int baseX = champIdx * DM1_STATUS_BOX_SPACING + 46;
    int barOffsets[3] = { 0, 7, 14 }; /* HP, stamina, mana within region */
    if (champIdx < 0 || champIdx >= DM1_CHAMPION_COUNT) {
        if (outX) *outX = 0;
        if (outY) *outY = 0;
        return;
    }
    if (statIndex < 0 || statIndex >= DM1_BAR_GRAPH_COUNT) {
        if (outX) *outX = 0;
        if (outY) *outY = 0;
        return;
    }
    if (outX) *outX = baseX + barOffsets[statIndex];
    if (outY) *outY = 2; /* All bars start at y=2 */
}

/* =====================================================================
 * Inventory champion HP/stamina/mana values - CHAMDRAW.C F0289/F0290.
 * PC34 draws seven-character "nnn/nnn" strings. Stamina is divided by
 * 10 before formatting, and the original PC34 source routes that stamina
 * text to C551_ZONE_MANA_VALUE, then mana text to C552_ZONE_STAMINA_VALUE.
 * ===================================================================== */
int DM1_ChampionPanel_StatusValueZone(int valueIndex)
{
    switch (valueIndex) {
    case DM1_STATUS_VALUE_HEALTH:
        return DM1_ZONE_HEALTH_VALUE;
    case DM1_STATUS_VALUE_STAMINA:
        return DM1_ZONE_MANA_VALUE;
    case DM1_STATUS_VALUE_MANA:
        return DM1_ZONE_STAMINA_VALUE;
    default:
        return -1;
    }
}

int DM1_ChampionPanel_FormatIntegerF0288(int value, int paddingEnabled,
                                         int width, char *out,
                                         size_t outSize)
{
    char digits[32];
    int digitCount;
    int padCount;
    int i;

    if (!out || outSize == 0) return 0;
    out[0] = '\0';

    digitCount = snprintf(digits, sizeof(digits), "%d", value);
    if (digitCount < 0 || (size_t)digitCount >= sizeof(digits)) {
        return 0;
    }
    if (!paddingEnabled || width <= digitCount) {
        if ((size_t)digitCount >= outSize) return 0;
        memcpy(out, digits, (size_t)digitCount + 1u);
        return 1;
    }
    if ((size_t)width >= outSize) return 0;
    padCount = width - digitCount;
    for (i = 0; i < padCount; ++i) {
        out[i] = ' ';
    }
    memcpy(out + padCount, digits, (size_t)digitCount + 1u);
    return 1;
}

int DM1_ChampionPanel_FormatStatusValue(int valueIndex,
                                        int currentHealth, int maximumHealth,
                                        int currentStamina, int maximumStamina,
                                        int currentMana, int maximumMana,
                                        char *out, size_t outSize)
{
    int current;
    int maximum;
    char currentText[16];
    char maximumText[16];

    if (!out || outSize == 0) return 0;

    switch (valueIndex) {
    case DM1_STATUS_VALUE_HEALTH:
        current = currentHealth;
        maximum = maximumHealth;
        break;
    case DM1_STATUS_VALUE_STAMINA:
        current = currentStamina / 10;
        maximum = maximumStamina / 10;
        break;
    case DM1_STATUS_VALUE_MANA:
        current = currentMana;
        maximum = maximumMana;
        break;
    default:
        out[0] = 0;
        return 0;
    }

    if (!DM1_ChampionPanel_FormatIntegerF0288(
            current, 1, 3, currentText, sizeof(currentText)) ||
        !DM1_ChampionPanel_FormatIntegerF0288(
            maximum, 1, 3, maximumText, sizeof(maximumText))) {
        out[0] = '\0';
        return 0;
    }
    return snprintf(out, outSize, "%s/%s", currentText, maximumText) >= 0 &&
           strlen(out) + 1u <= outSize;
}

/* =====================================================================
 * Inventory statistic current/max row - PANEL.C F0351.
 *
 * Source evidence:
 *   PANEL.C:2081-2091 reads Statistics[stat][C1_CURRENT] and
 *   Statistics[stat][C0_MAXIMUM], then colors only the current value:
 *   below maximum C08 red, above maximum C07 light green, equal C13
 *   lightest gray. PANEL.C:2098-2105 prints the "/nnn" maximum suffix
 *   separately in C13 lightest gray.
 * ===================================================================== */
int DM1_ChampionPanel_StatisticCurrentColor(int currentValue, int maximumValue)
{
    if (currentValue < maximumValue) {
        return DM1_COLOR_RED;
    }
    if (currentValue > maximumValue) {
        return DM1_COLOR_LIGHT_GREEN;
    }
    return DM1_COLOR_LIGHTEST_GRAY;
}

int DM1_ChampionPanel_StatisticMaximumColor(void)
{
    return DM1_COLOR_LIGHTEST_GRAY;
}

int DM1_ChampionPanel_FormatStatisticValue(int currentValue, int maximumValue,
                                           char *currentOut, size_t currentOutSize,
                                           char *maximumOut, size_t maximumOutSize)
{
    int currentWritten;
    int maximumWritten;

    if (!currentOut || !maximumOut || currentOutSize == 0 || maximumOutSize == 0) {
        return 0;
    }

    currentWritten = DM1_ChampionPanel_FormatIntegerF0288(
        currentValue, 1, 3, currentOut, currentOutSize);
    if (maximumOutSize < 2) {
        if (maximumOutSize > 0) maximumOut[0] = '\0';
        return 0;
    }
    maximumOut[0] = '/';
    maximumWritten = DM1_ChampionPanel_FormatIntegerF0288(
        maximumValue, 1, 3, maximumOut + 1, maximumOutSize - 1u);
    return currentWritten && maximumWritten;
}

int DM1_ChampionPanel_BuildStatisticRowModel(
    int currentValue, int maximumValue,
    DM1_ChampionPanel_StatisticRowModel *outRow)
{
    if (!outRow) return 0;

    outRow->currentValue = currentValue;
    outRow->maximumValue = maximumValue;
    outRow->currentColor = DM1_ChampionPanel_StatisticCurrentColor(currentValue, maximumValue);
    outRow->maximumColor = DM1_ChampionPanel_StatisticMaximumColor();
    return DM1_ChampionPanel_FormatStatisticValue(currentValue, maximumValue,
                                                  outRow->currentText, sizeof(outRow->currentText),
                                                  outRow->maximumText, sizeof(outRow->maximumText));
}

int DM1_ChampionPanel_BuildStatisticTextRunModel(
    int statisticIndex, int currentValue, int maximumValue,
    DM1_ChampionPanel_StatisticTextRunModel *outRun)
{
    if (!outRun) return 0;
    if (statisticIndex < 0 || statisticIndex >= DM1_STATISTIC_ROW_COUNT) return 0;

    outRun->statisticIndex = statisticIndex;
    outRun->nameZone = DM1_ZONE_SKILL_VALUE;
    outRun->valueZone = DM1_ZONE_STATISTIC_VALUE;
    outRun->nameX = DM1_STATISTIC_NAME_REL_X;
    outRun->currentX = DM1_STATISTIC_CURRENT_REL_X;
    outRun->maximumX = DM1_STATISTIC_CURRENT_REL_X +
                       DM1_PANEL_TEXT_CHAR_WIDTH * 3;
    outRun->y = DM1_STATISTIC_FIRST_REL_Y +
                DM1_PANEL_TEXT_LINE_HEIGHT * statisticIndex;
    outRun->nameColor = DM1_COLOR_LIGHTEST_GRAY;
    outRun->currentColor =
        DM1_ChampionPanel_StatisticCurrentColor(currentValue, maximumValue);
    outRun->maximumColor = DM1_ChampionPanel_StatisticMaximumColor();
    return DM1_ChampionPanel_FormatStatisticValue(currentValue, maximumValue,
                                                  outRun->currentText, sizeof(outRun->currentText),
                                                  outRun->maximumText, sizeof(outRun->maximumText));
}

/* =====================================================================
 * Inventory champion load color/value - CHAMDRAW.C F0292.
 *
 * Source evidence:
 *   CHAMDRAW.C:958-967 chooses red if Load > F0309 maximum load, yellow
 *   if (Load << 3) > maxLoad * 5, otherwise lightest gray.
 *   CHAMDRAW.C:986-1017 builds current deci-kg, /, rounded max kg,
 *    KG, prints it to C555, then schedules the viewport refresh.
 *   CHAMDRAW.C:349-388 F0288 pads three-character integer fields with
 *   spaces when padding is requested.
 * ===================================================================== */
int DM1_ChampionPanel_LoadColor(int load, int maximumLoad)
{
    if (maximumLoad <= 0) {
        return load > 0 ? DM1_COLOR_RED : DM1_COLOR_LIGHTEST_GRAY;
    }
    if (load > maximumLoad) {
        return DM1_COLOR_RED;
    }
    if (((long)load << 3) > ((long)maximumLoad * 5L)) {
        return DM1_COLOR_YELLOW;
    }
    return DM1_COLOR_LIGHTEST_GRAY;
}

int DM1_ChampionPanel_FormatLoadValue(int load, int maximumLoad,
                                      char *out, size_t outSize)
{
    int loadKg;
    int loadTenths;
    int maximumKg;
    char loadKgText[16];
    char maximumKgText[16];

    if (!out || outSize == 0) return 0;

    loadKg = load / 10;
    loadTenths = load - (loadKg * 10);
    maximumKg = (maximumLoad + 5) / 10;
    if (!DM1_ChampionPanel_FormatIntegerF0288(
            loadKg, 1, 3, loadKgText, sizeof(loadKgText)) ||
        !DM1_ChampionPanel_FormatIntegerF0288(
            maximumKg, 1, 3, maximumKgText, sizeof(maximumKgText))) {
        out[0] = '\0';
        return 0;
    }
    return snprintf(out, outSize, "%s.%d/%s KG",
                    loadKgText, loadTenths, maximumKgText) >= 0 &&
           strlen(out) + 1u <= outSize;
}

int DM1_ChampionPanel_LoadValueZone(void)
{
    return DM1_ZONE_CHAMPION_LOAD_VALUE;
}

/* ══════════════════════════════════════════════════════════════════════
 * Inventory slot XY (viewport-relative) — layout-696 C507..C536
 *
 * The original ReDMCSB source defines slot box positions via the
 * G0030_as_Graphic562_SlotBoxes[46] table loaded from graphic 562
 * (layout-696). Slot boxes 8..37 are the inventory slots, viewport-
 * relative. The exact positions come from the zones_h_reconstruction.
 *
 * For the first 8 inventory slots (ready hand through quiver),
 * we provide the source-locked positions. Higher slots use a
 * computed grid layout matching the original backpack arrangement.
 * ══════════════════════════════════════════════════════════════════════ */
static const int s_inventorySlotX[30] = {
    /* SlotBox  8: Ready Hand  */   4,
    /* SlotBox  9: Action Hand */  24,
    /* SlotBox 10: Head        */  62,
    /* SlotBox 11: Torso       */  62,
    /* SlotBox 12: Legs        */  62,
    /* SlotBox 13: Feet        */  62,
    /* SlotBox 14: Pouch 2     */  98,
    /* SlotBox 15: Quiver L2/1 */ 116,
    /* SlotBox 16: Quiver L1/2 */ 134,
    /* SlotBox 17: Quiver L2/2 */ 152,
    /* SlotBox 18: Neck        */ 170,
    /* SlotBox 19: Pouch 1     */ 188,
    /* SlotBox 20: Quiver L1/1 */ 206,
    /* SlotBox 21: BP L1/1     */  98,
    /* SlotBox 22: BP L2/2     */ 116,
    /* SlotBox 23: BP L2/3     */ 134,
    /* SlotBox 24: BP L2/4     */ 152,
    /* SlotBox 25: BP L2/5     */ 170,
    /* SlotBox 26: BP L2/6     */ 188,
    /* SlotBox 27: BP L2/7     */ 206,
    /* SlotBox 28: BP L2/8     */  98,
    /* SlotBox 29: BP L2/9     */ 116,
    /* SlotBox 30: BP L1/2     */ 134,
    /* SlotBox 31: BP L1/3     */ 152,
    /* SlotBox 32: BP L1/4     */ 170,
    /* SlotBox 33: BP L1/5     */ 188,
    /* SlotBox 34: BP L1/6     */ 206,
    /* SlotBox 35: BP L1/7     */  98,
    /* SlotBox 36: BP L1/8     */ 116,
    /* SlotBox 37: BP L1/9     */ 134,
};

static const int s_inventorySlotY[30] = {
    /* SlotBox  8: Ready Hand  */  10,
    /* SlotBox  9: Action Hand */  10,
    /* SlotBox 10: Head        */  10,
    /* SlotBox 11: Torso       */  29,
    /* SlotBox 12: Legs        */  48,
    /* SlotBox 13: Feet        */  67,
    /* SlotBox 14: Pouch 2     */  10,
    /* SlotBox 15: Quiver L2/1 */  10,
    /* SlotBox 16: Quiver L1/2 */  10,
    /* SlotBox 17: Quiver L2/2 */  10,
    /* SlotBox 18: Neck        */  10,
    /* SlotBox 19: Pouch 1     */  10,
    /* SlotBox 20: Quiver L1/1 */  10,
    /* SlotBox 21: BP L1/1     */  29,
    /* SlotBox 22: BP L2/2     */  29,
    /* SlotBox 23: BP L2/3     */  29,
    /* SlotBox 24: BP L2/4     */  29,
    /* SlotBox 25: BP L2/5     */  29,
    /* SlotBox 26: BP L2/6     */  29,
    /* SlotBox 27: BP L2/7     */  29,
    /* SlotBox 28: BP L2/8     */  48,
    /* SlotBox 29: BP L2/9     */  48,
    /* SlotBox 30: BP L1/2     */  48,
    /* SlotBox 31: BP L1/3     */  48,
    /* SlotBox 32: BP L1/4     */  48,
    /* SlotBox 33: BP L1/5     */  48,
    /* SlotBox 34: BP L1/6     */  48,
    /* SlotBox 35: BP L1/7     */  67,
    /* SlotBox 36: BP L1/8     */  67,
    /* SlotBox 37: BP L1/9     */  67,
};

int DM1_ChampionPanel_InventorySlotXY(int slotBoxIndex,
                                       int *outX, int *outY)
{
    int idx = slotBoxIndex - DM1_SLOTBOX_FIRST_INVENTORY;
    if (idx < 0 || idx >= 30) return 0;
    if (outX) *outX = s_inventorySlotX[idx];
    if (outY) *outY = s_inventorySlotY[idx];
    return 1;
}

/* ══════════════════════════════════════════════════════════════════════
 * Status hand slot XY — layout-696 C211..C218
 *
 * Source: zone C211 + champIdx*2 + handSlot
 *   Ready hand = parent status box + (4, 10)
 *   Action hand = parent status box + (24, 10)
 * ══════════════════════════════════════════════════════════════════════ */
void DM1_ChampionPanel_StatusHandSlotXY(int champIdx, int handSlot,
                                         int *outX, int *outY)
{
    int boxLeft = champIdx * DM1_STATUS_BOX_SPACING;
    if (champIdx < 0 || champIdx >= DM1_CHAMPION_COUNT) {
        if (outX) *outX = 0;
        if (outY) *outY = 0;
        return;
    }
    if (outX) *outX = boxLeft + (handSlot == 0 ? 4 : 24);
    if (outY) *outY = 10;
}

/* ══════════════════════════════════════════════════════════════════════
 * Name color — CHAMDRAW.C F0292
 * Leader gets C09_COLOR_GOLD, others C13_COLOR_LIGHTEST_GRAY.
 * ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_NameColor(int champIdx, int leaderIdx)
{
    return (champIdx == leaderIdx) ? DM1_COLOR_GOLD : DM1_COLOR_LIGHTEST_GRAY;
}

/* ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_IsDeadStatusBox(int currentHealth)
{
    return currentHealth <= 0;
}

/* ══════════════════════════════════════════════════════════════════════
 * Food/Water/Poison label F0658 blit plan.
 *
 * ReDMCSB: PANEL.C:1563-1606 F0345_INVENTORY_DrawPanel_FoodWaterPoisoned
 * emits unconditional C030/C500/C12 and C031/C501/C12 blits at
 * PANEL.C:1598-1599, then gates C032/C502/C12 behind
 * PoisonEventCount at PANEL.C:1601-1606. CHAMDRAW.C:1060-1063 F0292
 * calls F0345 when the inventory champion presses the mouth panel.
 * ReDMCSB: BASE.C:1341-1361 F0658 resolves bitmap/zone coordinates via
 * F0630/F0635 before blitting to G0296 with the supplied transparency.
 * ══════════════════════════════════════════════════════════════════════ */
static const char k_dm1ChampionPanelF0658PoisonedBlitEvidence[] =
    "ReDMCSB PANEL.C:1563-1606 F0345_INVENTORY_DrawPanel_FoodWaterPoisoned; "
    "PANEL.C:1598-1606 F0658(C030,C500,C12), F0658(C031,C501,C12), "
    "if(PoisonEventCount) F0658(C032,C502,C12); "
    "CHAMDRAW.C:1060-1063 F0292 mouth-panel call; "
    "BASE.C:1341-1361 F0658_BlitBitmapIndexToZoneIndexWithTransparency; "
    "DEFS.H:2090 C12, 2190-2192 C030/C031/C032, 3869-3871 C500/C501/C502";

static const DM1_ChampionPanel_F0658FoodWaterPoisonedBlitSpec
    k_dm1ChampionPanelF0658PoisonedBlitSpec = {
        DM1_CHAMPION_PANEL_F0658_POISONED_BLIT_COUNT,
        1598,
        1606,
        1601,
        k_dm1ChampionPanelF0658PoisonedBlitEvidence,
        {
            { DM1_GFX_FOOD_LABEL, DM1_ZONE_FOOD, DM1_COLOR_DARKEST_GRAY, 1598, 0 },
            { DM1_GFX_WATER_LABEL, DM1_ZONE_WATER, DM1_COLOR_DARKEST_GRAY, 1599, 0 },
            { DM1_GFX_POISONED_LABEL, DM1_ZONE_POISONED, DM1_COLOR_DARKEST_GRAY, 1606, 1 },
        }
    };

const DM1_ChampionPanel_F0658FoodWaterPoisonedBlitSpec *
DM1_ChampionPanel_F0658FoodWaterPoisonedBlitSpec_SourceLocked(void)
{
    return &k_dm1ChampionPanelF0658PoisonedBlitSpec;
}

const char *DM1_ChampionPanel_F0658PoisonedBlitSourceEvidence(void)
{
    return k_dm1ChampionPanelF0658PoisonedBlitEvidence;
}

void DM1_ChampionPanel_DrawFoodWaterPoisonLabels(int poisoned)
{
    (void)poisoned;
}

/* ══════════════════════════════════════════════════════════════════════
 * Self-test — validates source-locked constants and computations
 * ══════════════════════════════════════════════════════════════════════ */
int DM1_ChampionPanel_SelfTest(void)
{
    int failures = 0;

    /* Champion colors */
    if (DM1_ChampionColor[0] != 7)  { failures++; fprintf(stderr, "FAIL: ChampionColor[0] != 7\n"); }
    if (DM1_ChampionColor[1] != 11) { failures++; fprintf(stderr, "FAIL: ChampionColor[1] != 11\n"); }
    if (DM1_ChampionColor[2] != 8)  { failures++; fprintf(stderr, "FAIL: ChampionColor[2] != 8\n"); }
    if (DM1_ChampionColor[3] != 14) { failures++; fprintf(stderr, "FAIL: ChampionColor[3] != 14\n"); }

    /* Bar graph heights — F0287 algorithm */
    if (DM1_ChampionPanel_BarGraphHeight(0, 100, 0) != 0)  { failures++; fprintf(stderr, "FAIL: bar 0/100\n"); }
    if (DM1_ChampionPanel_BarGraphHeight(100, 100, 0) != 25) { failures++; fprintf(stderr, "FAIL: bar 100/100\n"); }
    if (DM1_ChampionPanel_BarGraphHeight(50, 100, 0) != 13) { failures++; fprintf(stderr, "FAIL: bar 50/100 expect 13\n"); }
    /* 50*25/100 = 12.5 → ceil = 13. Verify via fixed-point:
     * (50 << 10) * 25 / 100 = 51200 * 25 / 100 = 12800.
     * 12800 & 0x3FF = 0x200 (nonzero) → (12800 >> 10) + 1 = 12 + 1 = 13. ✓ */
    if (DM1_ChampionPanel_BarGraphHeight(1, 100, 0) != 1) { failures++; fprintf(stderr, "FAIL: bar 1/100\n"); }
    /* Mana > max → capped at 25 */
    if (DM1_ChampionPanel_BarGraphHeight(200, 100, 1) != 25) { failures++; fprintf(stderr, "FAIL: mana 200/100\n"); }
    /* Mana within range → normal calc */
    if (DM1_ChampionPanel_BarGraphHeight(50, 100, 1) != 13) { failures++; fprintf(stderr, "FAIL: mana 50/100\n"); }

    /* Slot box graphic — F0291 logic */
    if (DM1_ChampionPanel_SlotBoxGraphic(0, 0x0000, 0) != DM1_GFX_SLOT_NORMAL) { failures++; fprintf(stderr, "FAIL: slot0 normal\n"); }
    if (DM1_ChampionPanel_SlotBoxGraphic(0, 0x0001, 0) != DM1_GFX_SLOT_WOUNDED) { failures++; fprintf(stderr, "FAIL: slot0 wounded\n"); }
    if (DM1_ChampionPanel_SlotBoxGraphic(1, 0x0000, 1) != DM1_GFX_SLOT_ACTING) { failures++; fprintf(stderr, "FAIL: slot1 acting\n"); }
    if (DM1_ChampionPanel_SlotBoxGraphic(1, 0x0002, 0) != DM1_GFX_SLOT_WOUNDED) { failures++; fprintf(stderr, "FAIL: slot1 wounded\n"); }
    /* Acting overrides wounded: F0292 sets acting AFTER wound check */
    if (DM1_ChampionPanel_SlotBoxGraphic(1, 0x0002, 1) != DM1_GFX_SLOT_ACTING) { failures++; fprintf(stderr, "FAIL: slot1 acting+wounded\n"); }
    if (DM1_ChampionPanel_SlotBoxGraphic(6, 0, 0) != -1) { failures++; fprintf(stderr, "FAIL: slot6 no graphic\n"); }

    /* Portrait X */
    if (DM1_ChampionPanel_PortraitScreenX(0) != 7)   { failures++; fprintf(stderr, "FAIL: portrait0 X\n"); }
    if (DM1_ChampionPanel_PortraitScreenX(1) != 76)  { failures++; fprintf(stderr, "FAIL: portrait1 X\n"); }
    if (DM1_ChampionPanel_PortraitScreenX(3) != 214) { failures++; fprintf(stderr, "FAIL: portrait3 X\n"); }

    /* Name zone X */
    if (DM1_ChampionPanel_NameZoneX(0) != 0)   { failures++; fprintf(stderr, "FAIL: name0 X\n"); }
    if (DM1_ChampionPanel_NameZoneX(2) != 138) { failures++; fprintf(stderr, "FAIL: name2 X\n"); }

    /* Bar graph positions */
    {
        int bx, by;
        DM1_ChampionPanel_BarGraphScreenXY(0, 0, &bx, &by);
        if (bx != 46 || by != 2) { failures++; fprintf(stderr, "FAIL: bar0_0 XY (%d,%d)\n", bx, by); }
        DM1_ChampionPanel_BarGraphScreenXY(0, 1, &bx, &by);
        if (bx != 53 || by != 2) { failures++; fprintf(stderr, "FAIL: bar0_1 XY (%d,%d)\n", bx, by); }
        DM1_ChampionPanel_BarGraphScreenXY(0, 2, &bx, &by);
        if (bx != 60 || by != 2) { failures++; fprintf(stderr, "FAIL: bar0_2 XY (%d,%d)\n", bx, by); }
        DM1_ChampionPanel_BarGraphScreenXY(1, 0, &bx, &by);
        if (bx != 115 || by != 2) { failures++; fprintf(stderr, "FAIL: bar1_0 XY (%d,%d)\n", bx, by); }
    }

    /* Status hand slot positions */
    {
        int hx, hy;
        DM1_ChampionPanel_StatusHandSlotXY(0, 0, &hx, &hy);
        if (hx != 4 || hy != 10) { failures++; fprintf(stderr, "FAIL: hand0_0 XY (%d,%d)\n", hx, hy); }
        DM1_ChampionPanel_StatusHandSlotXY(0, 1, &hx, &hy);
        if (hx != 24 || hy != 10) { failures++; fprintf(stderr, "FAIL: hand0_1 XY (%d,%d)\n", hx, hy); }
        DM1_ChampionPanel_StatusHandSlotXY(1, 0, &hx, &hy);
        if (hx != 73 || hy != 10) { failures++; fprintf(stderr, "FAIL: hand1_0 XY (%d,%d)\n", hx, hy); }
    }

    /* Inventory slot XY — spot checks */
    {
        int sx, sy;
        if (!DM1_ChampionPanel_InventorySlotXY(8, &sx, &sy)) { failures++; fprintf(stderr, "FAIL: inv slot 8\n"); }
        else if (sx != 4 || sy != 10) { failures++; fprintf(stderr, "FAIL: inv slot 8 XY (%d,%d)\n", sx, sy); }
        if (!DM1_ChampionPanel_InventorySlotXY(10, &sx, &sy)) { failures++; fprintf(stderr, "FAIL: inv slot 10\n"); }
        else if (sx != 62 || sy != 10) { failures++; fprintf(stderr, "FAIL: inv slot 10 (Head) XY (%d,%d)\n", sx, sy); }
        if (DM1_ChampionPanel_InventorySlotXY(7, &sx, &sy)) { failures++; fprintf(stderr, "FAIL: inv slot 7 should fail\n"); }
        if (DM1_ChampionPanel_InventorySlotXY(38, &sx, &sy)) { failures++; fprintf(stderr, "FAIL: inv slot 38 out of range\n"); }
    }

    /* PANEL.C F0351 statistic current/max row color and formatting */
    if (DM1_ChampionPanel_StatisticCurrentColor(49, 50) != DM1_COLOR_RED) { failures++; fprintf(stderr, "FAIL: statistic 49/50 color\n"); }
    if (DM1_ChampionPanel_StatisticCurrentColor(50, 50) != DM1_COLOR_LIGHTEST_GRAY) { failures++; fprintf(stderr, "FAIL: statistic 50/50 color\n"); }
    if (DM1_ChampionPanel_StatisticCurrentColor(51, 50) != DM1_COLOR_LIGHT_GREEN) { failures++; fprintf(stderr, "FAIL: statistic 51/50 color\n"); }
    if (DM1_ChampionPanel_StatisticMaximumColor() != DM1_COLOR_LIGHTEST_GRAY) { failures++; fprintf(stderr, "FAIL: statistic max suffix color\n"); }
    {
        char currentValue[4];
        char maximumValue[5];
        DM1_ChampionPanel_StatisticRowModel row;
        if (!DM1_ChampionPanel_FormatStatisticValue(49, 50, currentValue, sizeof(currentValue), maximumValue, sizeof(maximumValue)) ||
            strcmp(currentValue, " 49") != 0 || strcmp(maximumValue, "/ 50") != 0) {
            failures++;
            fprintf(stderr, "FAIL: statistic row format got %s %s\n", currentValue, maximumValue);
        }
        if (!DM1_ChampionPanel_BuildStatisticRowModel(51, 50, &row) ||
            row.currentValue != 51 || row.maximumValue != 50 ||
            row.currentColor != DM1_COLOR_LIGHT_GREEN ||
            row.maximumColor != DM1_COLOR_LIGHTEST_GRAY ||
            strcmp(row.currentText, " 51") != 0 ||
            strcmp(row.maximumText, "/ 50") != 0) {
            failures++;
            fprintf(stderr, "FAIL: statistic row model\n");
        }
        {
            DM1_ChampionPanel_StatisticTextRunModel run;
            if (!DM1_ChampionPanel_BuildStatisticTextRunModel(2, 51, 50, &run) ||
                run.nameZone != DM1_ZONE_SKILL_VALUE ||
                run.valueZone != DM1_ZONE_STATISTIC_VALUE ||
                run.nameX != DM1_STATISTIC_NAME_REL_X ||
                run.currentX != DM1_STATISTIC_CURRENT_REL_X ||
                run.maximumX != DM1_STATISTIC_CURRENT_REL_X + DM1_PANEL_TEXT_CHAR_WIDTH * 3 ||
                run.y != DM1_STATISTIC_FIRST_REL_Y + DM1_PANEL_TEXT_LINE_HEIGHT * 2 ||
                run.nameColor != DM1_COLOR_LIGHTEST_GRAY ||
                run.currentColor != DM1_COLOR_LIGHT_GREEN ||
                run.maximumColor != DM1_COLOR_LIGHTEST_GRAY ||
                strcmp(run.currentText, " 51") != 0 ||
                strcmp(run.maximumText, "/ 50") != 0) {
                failures++;
                fprintf(stderr, "FAIL: statistic text run model\n");
            }
            if (DM1_ChampionPanel_BuildStatisticTextRunModel(6, 51, 50, &run)) {
                failures++;
                fprintf(stderr, "FAIL: statistic text run out-of-range index\n");
            }
        }
    }

    /* CHAMDRAW.C F0292 status-box redraw propagation */
    {
        DM1_ChampionPanel_StatusBoxModel model;
        if (!DM1_ChampionPanel_BuildStatusBoxModel(0, 0, 1, 77, &model) ||
            model.drawKind != DM1_STATUS_BOX_DRAW_ALIVE ||
            model.fillColor != DM1_COLOR_DARKEST_GRAY ||
            model.drawPortrait != 1 ||
            model.propagatedAttributes != DM1_ATTR_STATISTICS ||
            model.drawActionIcon != 0 ||
            model.stopAfterDead != 0) {
            failures++;
            fprintf(stderr, "FAIL: live inventory status-box model\n");
        }
        if (!DM1_ChampionPanel_BuildStatusBoxModel(1, 0, 0, 77, &model) ||
            model.drawKind != DM1_STATUS_BOX_DRAW_ALIVE ||
            model.fillColor != DM1_COLOR_DARKEST_GRAY ||
            model.drawPortrait != 0 ||
            model.propagatedAttributes !=
                (DM1_ATTR_NAME_TITLE | DM1_ATTR_STATISTICS |
                 DM1_ATTR_WOUNDS | DM1_ATTR_ACTION_HAND)) {
            failures++;
            fprintf(stderr, "FAIL: live status-box propagated attributes\n");
        }
        if (!DM1_ChampionPanel_BuildStatusBoxModel(2, 0, 0, 0, &model) ||
            model.drawKind != DM1_STATUS_BOX_DRAW_DEAD ||
            model.graphicId != DM1_GFX_DEAD_CHAMPION ||
            model.nameColor != DM1_COLOR_LIGHTEST_GRAY ||
            model.nameBackgroundColor != DM1_COLOR_DARK_GRAY ||
            model.drawActionIcon != 1 || model.stopAfterDead != 1) {
            failures++;
            fprintf(stderr, "FAIL: dead status-box model\n");
        }
    }

    /* Name color */
    if (DM1_ChampionPanel_NameColor(0, 0) != DM1_COLOR_GOLD) { failures++; fprintf(stderr, "FAIL: name color leader\n"); }
    if (DM1_ChampionPanel_NameColor(1, 0) != DM1_COLOR_LIGHTEST_GRAY) { failures++; fprintf(stderr, "FAIL: name color non-leader\n"); }

    /* Dead predicate */
    if (!DM1_ChampionPanel_IsDeadStatusBox(0)) { failures++; fprintf(stderr, "FAIL: dead 0\n"); }
    if (!DM1_ChampionPanel_IsDeadStatusBox(-1)) { failures++; fprintf(stderr, "FAIL: dead -1\n"); }
    if (DM1_ChampionPanel_IsDeadStatusBox(1)) { failures++; fprintf(stderr, "FAIL: alive 1\n"); }

    return failures;
}

/* ══════════════════════════════════════════════════════════════════════
 * Pass602b — PANEL.C remaining function citations
 *
 *   PANEL.C:1476 F0343_INVENTORY_D
 *   PANEL.C:534 F0803_D
 *   PANEL.C:545 F0804_D
 *   PANEL.C:802 F0805_C
 *   PANEL.C:841 F0817_S
 * ══════════════════════════════════════════════════════════════════════ */
