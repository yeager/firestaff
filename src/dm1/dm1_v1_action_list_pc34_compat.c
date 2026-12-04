#include "dm1_v1_action_list_pc34_compat.h"

#include <string.h>

int dm1_v1_action_list_read_atari_c560_pc34(
    const unsigned char *bytes, size_t byteCount, unsigned int setIndex,
    DM1_V1_ActionSetPc34 *outSet, unsigned char outActionSkills[44])
{
    size_t setOffset;
    const size_t skillOffset = 108u;
    unsigned int i;
    DM1_V1_ActionSetPc34 next;
    /* MENU.C MEDIA007/F0383 consumes the selected native C560 banks.
     * Original ST12 EN/DE C560 owners are 1256/1356 bytes: G0489 begins
     * at 672/772 (44 eight-byte DEFS.H:1786 records), and G0496 at 108.
     * Declaration order is NOT the linked graphic's memory order. These
     * offsets were checked through the native loader against both owners;
     * do not infer other fields from an unverified reverse-globals layout. */
    if (!bytes || !outSet || !outActionSkills || setIndex >= 44u ||
        (byteCount != 1256u && byteCount != 1356u)) return 0;
    setOffset = byteCount - 584u;
    /* Validate the selected owner's complete action/skill banks, including
     * its all-NONE sentinel; padding bytes remain source-owned. */
    if (bytes[setOffset] != 255u || bytes[setOffset + 1u] != 255u || bytes[setOffset + 2u] != 255u)
        return 0;
    for (i = 0; i < 44u; ++i) {
        unsigned int j;
        if (bytes[skillOffset + i] >= 20u) return 0;
        for (j = 0; j < 3u; ++j) {
            unsigned char action = bytes[setOffset + i * 8u + j];
            if (action != 255u && action >= 44u) return 0;
        }
    }
    memcpy(next.actionIndices, bytes + setOffset + setIndex * 8u, 3u);
    next.actionProperties[0] = bytes[setOffset + setIndex * 8u + 4u];
    next.actionProperties[1] = bytes[setOffset + setIndex * 8u + 5u];
    *outSet = next;
    memcpy(outActionSkills, bytes + skillOffset, 44u);
    return 1;
}

int dm1_v1_action_list_read_atari_c560_menu_box_pc34(
    const unsigned char *bytes, size_t byteCount, int actionCount, int outBox[4])
{
    int box[4], i;
    size_t offset;
    /* ACTIDRAW.C F0387:333-354 selects native G0501/G0500/G0499.
     * Selected ST12 EN/DE C560 confirms these BE boxes at 24/32/40;
     * M520 uses C048_BYTE_WIDTH and the full 96x45 C010 source bitmap. */
    if (!bytes || !outBox || (byteCount != 1256u && byteCount != 1356u) ||
        actionCount < 1 || actionCount > 3) return 0;
    offset = 16u + (size_t)actionCount * 8u;
    for (i = 0; i < 4; ++i)
        box[i] = ((int)bytes[offset + (size_t)i * 2u] << 8) |
                  bytes[offset + (size_t)i * 2u + 1u];
    if (box[0] != 224 || box[1] != 319 || box[2] != 77 ||
        box[3] != 85 + actionCount * 12) return 0;
    outBox[0] = box[0]; outBox[1] = box[2];
    outBox[2] = box[1] - box[0] + 1;
    outBox[3] = box[3] - box[2] + 1;
    return 1;
}

static int dm1_v1_action_list_has_skill_receipt(
    const DM1_V1_ActionListBuildInputPc34 *input,
    unsigned char actionIndex)
{
    return input->actionSkillLevels &&
           actionIndex != DM1_V1_ACTION_NONE_PC34 &&
           actionIndex < input->actionSkillLevelCount;
}

int dm1_v1_action_list_set_f0383_pc34(
    DM1_V1_ActionListPc34 *list,
    const DM1_V1_ActionListBuildInputPc34 *input,
    DM1_V1_ActionListBuildReceiptPc34 *receipt)
{
    DM1_V1_ActionListPc34 next;
    unsigned int nextAvailableIndex;
    unsigned int actionListIndex;

    if (receipt) memset(receipt, 0, sizeof(*receipt));
    if (!list || !input || !input->actionSet ||
        !input->actionSkillLevels || input->actionSkillLevelCount <= 0) {
        return 0;
    }

    if (input->actionSet->actionIndices[0] == DM1_V1_ACTION_NONE_PC34) {
        return 0;
    }

    /* Preserve the source's untouched minimum-skill words in vacant slots. */
    next = *list;
    next.actionIndices[0] = input->actionSet->actionIndices[0];
    next.minimumSkillLevel[0] = 1;
    nextAvailableIndex = 1;

    for (actionListIndex = 1;
         actionListIndex < DM1_V1_ACTION_LIST_CAPACITY_PC34;
         ++actionListIndex) {
        unsigned char actionIndex = input->actionSet->actionIndices[actionListIndex];
        unsigned short minimumSkillLevel;

        if (actionIndex == DM1_V1_ACTION_NONE_PC34) continue;
        if (!dm1_v1_action_list_has_skill_receipt(input, actionIndex)) return 0;

        minimumSkillLevel = input->actionSet->actionProperties[actionListIndex - 1];
        if ((minimumSkillLevel & DM1_V1_ACTION_REQUIRES_CHARGE_PC34) != 0) {
            if (!input->actionObjectChargeCountKnown) return 0;
            if (input->actionObjectChargeCount <= 0) continue;
        }
        minimumSkillLevel &= (unsigned short)~DM1_V1_ACTION_REQUIRES_CHARGE_PC34;
        if (input->actionSkillLevels[actionIndex] < minimumSkillLevel) continue;

        next.actionIndices[nextAvailableIndex] = actionIndex;
        next.minimumSkillLevel[nextAvailableIndex] = minimumSkillLevel;
        ++nextAvailableIndex;
    }

    for (actionListIndex = nextAvailableIndex;
         actionListIndex < DM1_V1_ACTION_LIST_CAPACITY_PC34;
         ++actionListIndex) {
        next.actionIndices[actionListIndex] = DM1_V1_ACTION_NONE_PC34;
    }

    *list = next;
    if (receipt) {
        receipt->valid = 1;
        receipt->actionCount = (int)nextAvailableIndex;
    }
    return 1;
}
