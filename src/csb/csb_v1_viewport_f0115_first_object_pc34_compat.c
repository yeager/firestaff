#include "csb_v1_viewport_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"

#include <stddef.h>
#include <stdint.h>

#define CSB_FIRST_OBJECT_NATIVE 498
#define CSB_LAST_OBJECT_NATIVE  583
#define C10_COLOR_FLESH 10

static const int weapon_graphics[46] = {
    537, 537, 534, 536, 510, 511, 511, 538, 516, 511, 511, 511,
    511, 511, 511, 511, 541, 511, 512, 512, 520, 520, 532, 542,
    543, 513, 544, 515, 545, 510, 546, 547, 548, 549, 510, 530,
    530, 510, 510, 510, 550, 531, 529, 564, 544, 581
};

static const int armour_graphics[58] = {
    522, 522, 522, 554, 507, 523, 523, 523, 523, 568, 523, 523,
    568, 506, 506, 556, 522, 522, 528, 568, 568, 523, 523, 552,
    552, 508, 508, 508, 553, 553, 509, 553, 518, 518, 518, 518,
    508, 518, 551, 519, 521, 555, 509, 551, 519, 521, 555, 509,
    551, 519, 521, 555, 509, 551, 518, 521, 580, 583
};

/* ReDMCSB DUNGEON.C G0237 row 179 maps the final JUNK subtype (Bones)
 * through ObjectAspectIndex 41; DUNVIEW.C G0209 row 41 selects M612 + 41. */
static const int junk_graphics[53] = {
    533, 505, 514, 514, 539, 540, 503, 582, 503, 517, 517, 517,
    517, 517, 517, 517, 517, 561, 561, 561, 561, 561, 561, 561,
    561, 575, 559, 560, 526, 527, 524, 525, 570, 569, 504, 565,
    514, 514, 557, 558, 558, 578, 562, 563, 571, 572, 573, 574,
    576, 577, 573, 540, 539
};

static const int potion_graphics[21] = {
    /* ReDMCSB DUNGEON.C G0237 rows 2..22 -> DUNVIEW.C G0209:
     * M612 (498) + FirstNativeBitmapRelativeIndex.  These are viewport
     * images, not the adjacent icon-family entries. */
    566, 566, 566, 566, 566, 566,
    501, 501, 501, 501, 501, 501, 501, 501, 501, 501,
    567, 567, 567, 567,
    579
};

int csb_v1_viewport_f0115_object_native_graphic_pc34(
    int thingType, int subtype, int alcoveSlot)
{
    if (subtype < 0) return -1;
    switch (thingType) {
        case THING_TYPE_CONTAINER:
            if (subtype != 0 || alcoveSlot < 0 || alcoveSlot > 1) return -1;
            return CSB_FIRST_OBJECT_NATIVE + alcoveSlot;
        case THING_TYPE_SCROLL:
            if (subtype != 0) return -1;
            return 500;
        case THING_TYPE_POTION:
            if (subtype >= 21) return -1;
            return potion_graphics[subtype];
        case THING_TYPE_WEAPON:
            if (subtype >= 46) return -1;
            return weapon_graphics[subtype];
        case THING_TYPE_ARMOUR:
            if (subtype >= 58) return -1;
            return armour_graphics[subtype];
        case THING_TYPE_JUNK:
            if (subtype >= 53) return -1;
            return junk_graphics[subtype];
        default:
            return -1;
    }
}

int csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
    int thingType, int subtype, int sourceZone)
{
    /* ReDMCSB DUNVIEW.C F0115:4802-4808 selects G2029/C2548 for the
     * alcove pass, then F0115:4854-4860 chooses the adjacent native bitmap
     * only when the object aspect has MASK0x0010_ALCOVE.  The mapping above
     * owns that aspect-specific decision (currently the chest family), so
     * do not infer it from pile order or substitute a shared DM1 sprite. */
    const int alcovePass = sourceZone >= 2548 && sourceZone < 2569;
    return csb_v1_viewport_f0115_object_native_graphic_pc34(
        thingType, subtype, alcovePass);
}

int csb_v1_viewport_f0115_first_object_native_graphic_pc34(
    int thingType, int subtype)
{
    return csb_v1_viewport_f0115_object_native_graphic_pc34(
        thingType, subtype, 0);
}

int csb_v1_viewport_f0115_native_floor_mirror_pc34(
    int native_graphic, int source_zone, int source_zone_row, int view_cell)
{
    /* ReDMCSB DUNVIEW.C G2026/G2028 map C2500 rows back to the
     * MEDIA720 view lane. G0209 aspects 0, 63 and 79 have FLIP_ON_RIGHT.
     * F0115: the right lane always flips; the center flips its right cells.
     */
    static const signed char lane_by_row[12] = {
        0, -1, 1, -2, 2, 0, -1, 1, 0, -1, 1, 0
    };
    const int zone = source_zone & ~0x8000;
    int lane;
    if (source_zone < 0 || zone < 2500 || zone >= 2548 ||
        source_zone_row < 0 || source_zone_row >= 12 ||
        view_cell < 0 || view_cell > 3) return -1;
    lane = lane_by_row[source_zone_row];
    if (native_graphic != 498 && native_graphic != 562 &&
        native_graphic != 578) return 0;
    return lane > 0 || (lane == 0 && (view_cell == 1 || view_cell == 3));
}

const uint8_t *csb_v1_viewport_f0115_amiga_object_palette_pc34(int scale_index)
{
    /* ReDMCSB DUNVIEW.C F0115 MEDIA721 converts the G2030 scale index
     * to (index + 1) >> 1. STARTUP2.C binds G2031[0] to NULL,
     * [1] to G0214 and [2] to G0213. The shared tables contain those
     * exact MEDIA379 palette indices. */
    if (scale_index == 1 || scale_index == 2) return DM1_FloorOrnPalette_D2;
    if (scale_index == 3 || scale_index == 4) return DM1_FloorOrnPalette_D3;
    return NULL;
}
