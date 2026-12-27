#ifndef FIRESTAFF_DM1_V1_CHAMPION_PANEL_HUD_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_CHAMPION_PANEL_HUD_PC34_COMPAT_H

/*
 * DM1 V1 Champion Panel & Inventory HUD — pc34 compat layer.
 *
 * Source reference: ReDMCSB CHAMDRAW.C
 *   F0287_CHAMPION_DrawBarGraphs (line 67):
 *     Bar graph zone iteration: C195_ZONE_FIRST_BAR_GRAPH + champIdx,
 *     stride 4 for HP/stamina/mana. Each bar is 4px wide, 25px max height.
 *     Blank = C12_COLOR_DARKEST_GRAY, fill = G0046_auc_Graphic562_ChampionColor[idx].
 *
 *   F0289_CHAMPION_DrawHealthOrStaminaOrManaValue (line 274):
 *     Numeric display in C550_ZONE_HEALTH_VALUE, C551_ZONE_MANA_VALUE,
 *     C552_ZONE_STAMINA_VALUE. Format: "nnn/nnn" with 3-char padding.
 *
 *   F0290_CHAMPION_DrawHealthStaminaManaValues (line 294):
 *     Calls F0289 for each stat. Note: stamina display divides by 10.
 *
 *   F0291_CHAMPION_DrawSlot (line 307):
 *     Slot rendering: icon from THING, slot box = C033 normal / C034 wounded /
 *     C035 acting. Body slots 0..5 check wound bitmask (1 << slotIndex).
 *
 *   F0292_CHAMPION_DrawState (line 470):
 *     Master draw: dirty-flag driven via Attributes bitmask.
 *
 *   F0622_PrepareChampionIconBitmap (line 32):
 *     Icon: G2080_C19 x G2081_C14 filled with ChampionColor, overlaid from C028.
 *
 * Source reference: ReDMCSB INVNTORY.C
 *   F0354_INVENTORY_DrawStatusBoxPortrait (line 1503):
 *     Portrait: 32x29 from CHAMPION.Portrait, zones C175..C178.
 *
 *   F0355_INVENTORY_Toggle_CPSE (line 1533):
 *     Inventory: C017 backdrop, iterates slots 0..29 via F0291.
 *
 * Source reference: ReDMCSB DEFS.H
 *   Slot indices: C00(0)..C37(37). Attribute masks: 0x0080..0x8000.
 *   Bar: 4px wide, 25px max. Colors: G0046[4] = {7,11,8,14}.
 *   Status box stride: C69 = 69. Portrait: 32x29.
 *   Champion icon: 19x14. Slot box: 18x18.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
/* F0658 blit — defined in src/shared/base_frontend_pc34.c and
 * src/memory/memory_champion_state_pc34_compat.c, both in firestaff_m10
 * via GLOB_RECURSE.  The historical note about the core amalgam
 * file is stale: src/shared/firestaff_pc34_core_amalgam.c is
 * unbuilt legacy code (see docs/audits/REDMSB_FIRESTAFF_AUDIT_2026-06-16.md
 * Bug 2). */
extern void F0658_BlitBitmapIndexToZoneIndexWithTransparency(int16_t bitmapIndex, int16_t zoneIndex, int16_t transparentColor);

/* ── Champion color table — G0046_auc_Graphic562_ChampionColor[4] ── */
#define DM1_CHAMPION_COUNT 4
extern const uint8_t DM1_ChampionColor[DM1_CHAMPION_COUNT];

/* ── Bar graph constants — CHAMDRAW.C F0287 ── */
#define DM1_BAR_GRAPH_WIDTH      4
#define DM1_BAR_GRAPH_MAX_HEIGHT 25
#define DM1_BAR_GRAPH_COUNT      3

/* ── VGA palette indices — DEFS.H ── */
#define DM1_COLOR_BLACK         0
#define DM1_COLOR_DARK_GRAY     1
#define DM1_COLOR_LIGHT_GREEN   7
#define DM1_COLOR_RED           8
#define DM1_COLOR_GOLD          9
#define DM1_COLOR_YELLOW        11
#define DM1_COLOR_DARKEST_GRAY  12
#define DM1_COLOR_LIGHTEST_GRAY 13
#define DM1_COLOR_WHITE         15

/* ── Attribute dirty flags — DEFS.H ── */
#define DM1_ATTR_NAME_TITLE   0x0080
#define DM1_ATTR_STATISTICS   0x0100
#define DM1_ATTR_LOAD         0x0200
#define DM1_ATTR_ICON         0x0400
#define DM1_ATTR_PANEL        0x0800
#define DM1_ATTR_STATUS_BOX   0x1000
#define DM1_ATTR_WOUNDS       0x2000
#define DM1_ATTR_VIEWPORT     0x4000
#define DM1_ATTR_ACTION_HAND  0x8000

/* ── Slot indices — DEFS.H ── */
#define DM1_SLOT_READY_HAND    0
#define DM1_SLOT_ACTION_HAND   1
#define DM1_SLOT_HEAD          2
#define DM1_SLOT_TORSO         3
#define DM1_SLOT_LEGS          4
#define DM1_SLOT_FEET          5
#define DM1_SLOT_CHEST_1      30
#define DM1_SLOT_CHEST_8      37

/* ── Status box geometry — DEFS.H ── */
#define DM1_STATUS_BOX_SPACING  69
#define DM1_STATUS_BOX_WIDTH    67
#define DM1_STATUS_BOX_HEIGHT   29

/* ── Portrait — DEFS.H, 32x29, graphic 26 ── */
#define DM1_PORTRAIT_WIDTH      32
#define DM1_PORTRAIT_HEIGHT     29
#define DM1_PORTRAIT_OFFSET_X    7

/* ── Champion icon — G2080/G2081 ── */
#define DM1_CHAMPION_ICON_WIDTH  19
#define DM1_CHAMPION_ICON_HEIGHT 14

/* ── Slot box — 18x18 ── */
#define DM1_SLOT_BOX_SIZE       18

/* ── Graphic IDs (DM1 PC 3.4) ── */
#define DM1_GFX_DEAD_CHAMPION    8
#define DM1_GFX_INVENTORY       17
#define DM1_GFX_PANEL_EMPTY     20
#define DM1_GFX_PORTRAITS       26
#define DM1_GFX_CHAMPION_ICONS  28
#define DM1_GFX_SLOT_NORMAL     33
#define DM1_GFX_SLOT_WOUNDED    34
#define DM1_GFX_SLOT_ACTING     35
#define DM1_ICON_READY_HAND    212

/* Food/Water/Poison label graphics — DEFS.H C030/C031/C032 */
#define DM1_GFX_FOOD_LABEL     30
#define DM1_GFX_WATER_LABEL    31
#define DM1_GFX_POISONED_LABEL 32

/* ── Viewport — DEFS.H ── */
#define DM1_VIEWPORT_X   0
#define DM1_VIEWPORT_Y  33
#define DM1_VIEWPORT_W 224
#define DM1_VIEWPORT_H 136

/* Inventory champion HP/stamina/mana value zones */
#define DM1_ZONE_HEALTH_VALUE  550
#define DM1_ZONE_MANA_VALUE    551
#define DM1_ZONE_STAMINA_VALUE 552

/* Food/Water/Poison label zones — PANEL.C:1598-1606 */
#define DM1_ZONE_FOOD     500
#define DM1_ZONE_WATER    501
#define DM1_ZONE_POISONED 502

/* Inventory empty-hand eye statistics panel zones - PANEL.C F0351 */
#define DM1_ZONE_SKILL_VALUE      557
#define DM1_ZONE_STATISTIC_VALUE  559
#define DM1_STATISTIC_ROW_COUNT     6
#define DM1_PANEL_TEXT_CHAR_WIDTH   6
#define DM1_PANEL_TEXT_LINE_HEIGHT  7
#define DM1_STATISTIC_NAME_REL_X    28
#define DM1_STATISTIC_CURRENT_REL_X 94
/* PANEL.C F0351:2062-2108 starts statistic text at the C559 zone origin. */
#define DM1_STATISTIC_FIRST_REL_Y   30

/* ── Slot box index ranges — DEFS.H ── */
#define DM1_SLOTBOX_FIRST_STATUS    0
#define DM1_SLOTBOX_FIRST_INVENTORY 8
#define DM1_SLOTBOX_FIRST_CHEST    38

/* Inventory champion load label/value zones - CHAMDRAW.C F0292 */
#define DM1_ZONE_CHAMPION_LOAD_LABEL 554
#define DM1_ZONE_CHAMPION_LOAD_VALUE 555

enum {
    DM1_STATUS_VALUE_HEALTH = 0,
    DM1_STATUS_VALUE_STAMINA,
    DM1_STATUS_VALUE_MANA
};

enum {
    DM1_STATUS_BOX_DRAW_NONE = 0,
    DM1_STATUS_BOX_DRAW_ALIVE,
    DM1_STATUS_BOX_DRAW_DEAD
};

typedef struct DM1_ChampionPanel_StatusBoxModel {
    int drawKind;
    int fillColor;
    int graphicId;
    int nameColor;
    int nameBackgroundColor;
    int propagatedAttributes;
    int drawPortrait;
    int drawActionIcon;
    int stopAfterDead;
} DM1_ChampionPanel_StatusBoxModel;

typedef struct DM1_ChampionPanel_IconBitmapModel {
    int width;
    int height;
    int fillColor;
    int graphicId;
    int sourceX;
    int sourceY;
    int transparentColor;
    int applyInvisibilityPalette;
} DM1_ChampionPanel_IconBitmapModel;

/* A CHAMDRAW surface may be drawn only when the caller retained the exact
 * GRAPHICS.DAT graphic and its original indexed dimensions. */
int DM1_ChampionPanel_AssetSurfaceAccepted(
    int graphicIndex,
    int expectedGraphicIndex,
    int loaded,
    int hasPixels,
    int width,
    int height,
    int expectedWidth,
    int expectedHeight);

typedef struct DM1_ChampionPanel_BarFillModel {
    int zoneId;
    int x;
    int y;
    int width;
    int height;
    int blankColor;
    int fillColor;
    int blankX;
    int blankY;
    int blankWidth;
    int blankHeight;
    int fillX;
    int fillY;
    int fillWidth;
    int fillHeight;
    int emitsBlank;
    int emitsFill;
} DM1_ChampionPanel_BarFillModel;

/* ── Status hand slot box pixel model — CHAMDRAW.C F0291 ──
 *
 * 18x18 hand-slot box anchored at the parent status box at the
 * source-locked offsets C211..C218:
 *   ready hand  = champIdx * 69 + 4
 *   action hand = champIdx * 69 + 24
 *   y = 10
 * The model collapses the F0291 wound/acting/normal logic plus
 * the F0292 action-hand redraw so the per-slot graphic id, hand
 * index, and champion index are all retrievable in one model.
 */
typedef struct DM1_ChampionPanel_StatusHandSlotBoxModel {
    int championIndex;
    int handIndex;
    int isActionHand;
    int isActingChampion;
    int x;
    int y;
    int width;
    int height;
    int graphicId;
} DM1_ChampionPanel_StatusHandSlotBoxModel;

int DM1_ChampionPanel_BuildStatusBoxModel(
    int championIndex, int leaderIndex, int isInventoryChampion,
    int currentHealth, DM1_ChampionPanel_StatusBoxModel *outModel);

int DM1_ChampionPanel_BuildIconBitmapModel(
    int championIndex, int championDirection, int partyDirection,
    int invisibilityCount, DM1_ChampionPanel_IconBitmapModel *outModel);

/* ── Source-locked bar height — CHAMDRAW.C F0287 ── */
int DM1_ChampionPanel_BarGraphHeight(int current, int maximum, int isMana);

/* ── PC34 bar fill rectangles — CHAMDRAW.C F0287 lines 307-342 ── */
int DM1_ChampionPanel_BuildPc34BarFillModel(
    int championIndex, int statIndex, int current, int maximum,
    DM1_ChampionPanel_BarFillModel *outModel);

/* ── Status hand slot box pixel model — CHAMDRAW.C F0291 ── */
int DM1_ChampionPanel_BuildStatusHandSlotBoxModel(
    int championIndex, int handIndex, int isActingChampion,
    DM1_ChampionPanel_StatusHandSlotBoxModel *outModel);

/* ── Slot box graphic — CHAMDRAW.C F0291 ── */
int DM1_ChampionPanel_SlotBoxGraphic(int slotIndex, uint16_t wounds,
                                      int isActingChampion);
int DM1_ChampionPanel_EmptyHandIconIndex(int slotIndex, uint16_t wounds);

/* ── Portrait screen X — CHAMDRAW.C F0354 ── */
int DM1_ChampionPanel_PortraitScreenX(int champIdx);

/* ── Name zone X — layout-696 C159..C162 ── */
int DM1_ChampionPanel_NameZoneX(int champIdx);

/* ── Bar graph screen XY — layout-696 C195..C206 ── */
void DM1_ChampionPanel_BarGraphScreenXY(int champIdx, int statIndex,
                                         int *outX, int *outY);

/* Inventory HP/stamina/mana numeric value format - CHAMDRAW.C F0289/F0290 */
int DM1_ChampionPanel_FormatIntegerF0288(int value, int paddingEnabled,
                                         int width, char *out,
                                         size_t outSize);
int DM1_ChampionPanel_FormatStatusValue(int valueIndex,
                                        int currentHealth, int maximumHealth,
                                        int currentStamina, int maximumStamina,
                                        int currentMana, int maximumMana,
                                        char *out, size_t outSize);
int DM1_ChampionPanel_StatusValueZone(int valueIndex);

/* Inventory statistic current/max row color and value format - PANEL.C F0351 */
typedef struct DM1_ChampionPanel_StatisticRowModel {
    int currentValue;
    int maximumValue;
    int currentColor;
    int maximumColor;
    char currentText[4];
    char maximumText[5];
} DM1_ChampionPanel_StatisticRowModel;

typedef struct DM1_ChampionPanel_StatisticTextRunModel {
    int statisticIndex;
    int nameZone;
    int valueZone;
    int nameX;
    int currentX;
    int maximumX;
    int y;
    int nameColor;
    int currentColor;
    int maximumColor;
    char currentText[4];
    char maximumText[5];
} DM1_ChampionPanel_StatisticTextRunModel;

int DM1_ChampionPanel_StatisticCurrentColor(int currentValue, int maximumValue);
int DM1_ChampionPanel_StatisticMaximumColor(void);
int DM1_ChampionPanel_FormatStatisticValue(int currentValue, int maximumValue,
                                           char *currentOut, size_t currentOutSize,
                                           char *maximumOut, size_t maximumOutSize);
int DM1_ChampionPanel_BuildStatisticRowModel(
    int currentValue, int maximumValue,
    DM1_ChampionPanel_StatisticRowModel *outRow);
int DM1_ChampionPanel_BuildStatisticTextRunModel(
    int statisticIndex, int currentValue, int maximumValue,
    DM1_ChampionPanel_StatisticTextRunModel *outRun);

/* Inventory load label/value color and value format - CHAMDRAW.C F0292 */
int DM1_ChampionPanel_LoadColor(int load, int maximumLoad);
int DM1_ChampionPanel_FormatLoadValue(int load, int maximumLoad,
                                      char *out, size_t outSize);
int DM1_ChampionPanel_LoadValueZone(void);

/* ── Inventory slot XY (viewport-relative) ── */
int DM1_ChampionPanel_InventorySlotXY(int slotBoxIndex,
                                       int *outX, int *outY);

/* ── Status hand slot XY — layout-696 C211..C218 ── */
void DM1_ChampionPanel_StatusHandSlotXY(int champIdx, int handSlot,
                                         int *outX, int *outY);

/* ── Name color (leader=gold, else=lightest gray) ── */
int DM1_ChampionPanel_NameColor(int champIdx, int leaderIdx);

/* ── Dead status box predicate ── */
int DM1_ChampionPanel_IsDeadStatusBox(int currentHealth);

/* Food/Water/Poison label blits — PANEL.C:1598-1606 F0345 */
#define DM1_CHAMPION_PANEL_F0658_POISONED_BLIT_COUNT 3

typedef struct DM1_ChampionPanel_F0658BlitStepSpec {
    int bitmapId;
    int zoneId;
    int transparentColor;
    int sourceLine;
    int requiresPoisoned;
} DM1_ChampionPanel_F0658BlitStepSpec;

typedef struct DM1_ChampionPanel_F0658FoodWaterPoisonedBlitSpec {
    int blitCount;
    int sourceStartLine;
    int sourceEndLine;
    int conditionalLine;
    const char *sourceEvidence;
    DM1_ChampionPanel_F0658BlitStepSpec blits[DM1_CHAMPION_PANEL_F0658_POISONED_BLIT_COUNT];
} DM1_ChampionPanel_F0658FoodWaterPoisonedBlitSpec;

const DM1_ChampionPanel_F0658FoodWaterPoisonedBlitSpec *
DM1_ChampionPanel_F0658FoodWaterPoisonedBlitSpec_SourceLocked(void);
const char *DM1_ChampionPanel_F0658PoisonedBlitSourceEvidence(void);
void DM1_ChampionPanel_DrawFoodWaterPoisonLabels(int poisoned);

/* ── Self-test: returns number of failures ── */
int DM1_ChampionPanel_SelfTest(void);

#ifdef __cplusplus
}
#endif

#endif
