#include "dm1_v1_wall_inscription_presentation_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_projection_enum(void)
{
    int clear = DM1_V1_INSCRIPTION_PROJECTION_CLEAR_ONLY_PC34;
    int front = DM1_V1_INSCRIPTION_PROJECTION_D1C_FRONT_PC34;
    int side = DM1_V1_INSCRIPTION_PROJECTION_SIDE_OR_DEPTH_PC34;
    (void)clear;
    (void)front;
    (void)side;
    assert(clear == 0);
    assert(front == 1);
    assert(side == 2);
}

static void test_receipt_struct_layout(void)
{
    DM1_V1_WallInscriptionPresentationReceiptPc34 receipt;
    memset(&receipt, 0, sizeof(receipt));
    assert(receipt.valid == 0);
    assert(receipt.lineCount == 0);
}

static void test_viewport_receipt_struct_layout(void)
{
    DM1_V1_ViewportInscriptionReceiptPc34 receipt;
    memset(&receipt, 0, sizeof(receipt));
    assert(receipt.valid == 0);
    assert(receipt.clearPreviousMaterial == 0);
    assert(receipt.drawFrontMaterial == 0);
}

/* DUNVIEW.C F0107:3886-3891: an empty line counts towards the height of the
 * unreadable plaque. */
static void test_empty_line_counts(void)
{
#define WORD(a, b, c) (unsigned short)((a) << 10 | (b) << 5 | (c))
    /* "A", nothing, "B", "C", end */
    unsigned short data[3] = {WORD(0, 28, 28), WORD(1, 28, 2), WORD(31, 31, 31)};
    unsigned char record[4] = {0xfe, 0xff, 1, 0}; /* visible, word 0 */
    struct DungeonThings_Compat things;
    DM1_V1_WallInscriptionPresentationReceiptPc34 receipt;
    memset(&things, 0, sizeof(things));
    things.loaded = 1;
    things.rawThingData[THING_TYPE_TEXTSTRING] = record;
    things.thingCounts[THING_TYPE_TEXTSTRING] = 1;
    things.textData = data;
    things.textDataWordCount = 3;
    assert(dm1_v1_wall_inscription_presentation_from_selected_wall_pc34(
        &things, 0, &receipt));
    assert(receipt.lineCount == 4 && receipt.visibleLineMask == 0xdu);
}

int main(void)
{
    test_projection_enum();
    test_receipt_struct_layout();
    test_viewport_receipt_struct_layout();
    test_empty_line_counts();
    puts("ok: DM1 wall inscription presentation (Q-DM1-03) 4 tests passed");
    return 0;
}
