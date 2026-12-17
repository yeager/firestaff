#include "dm1_v1_action_list_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
    ++failures; } } while (0)

/* Exercise native C560 set 6 and F0383 compaction without game data. */
static void test_atari_c560_charge_and_skill_gates(void)
{
    unsigned char raw[1256] = {0}, skills[44];
    unsigned short levels[44] = {0};
    DM1_V1_ActionSetPc34 set = {0};
    DM1_V1_ActionListPc34 list = {{0}, {0}};
    DM1_V1_ActionListBuildReceiptPc34 receipt;
    DM1_V1_ActionListBuildInputPc34 input;
    size_t off = 672u;
    raw[off] = raw[off + 1] = raw[off + 2] = 255u;
    raw[off + 6u * 8u] = 13u;
    raw[off + 6u * 8u + 1u] = 20u;
    raw[off + 6u * 8u + 2u] = 255u;
    raw[off + 6u * 8u + 4u] = 0x87u;
    raw[108u + 20u] = 12u;
    CHECK(dm1_v1_action_list_read_atari_c560_pc34(raw, sizeof(raw), 6, &set, skills));
    CHECK(skills[20] == 12 && set.actionProperties[0] == 0x87u);
    memset(&input, 0, sizeof(input));
    input.actionSet = &set;
    input.actionSkillLevels = levels;
    input.actionSkillLevelCount = 44;
    input.actionObjectChargeCountKnown = 1;
    levels[20] = 7;
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.actionCount == 1 && list.actionIndices[1] == 255u);
    input.actionObjectChargeCount = 1;
    levels[20] = 6;
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.actionCount == 1 && list.actionIndices[1] == 255u);
    levels[20] = 7;
    CHECK(dm1_v1_action_list_set_f0383_pc34(&list, &input, &receipt));
    CHECK(receipt.actionCount == 2 && list.actionIndices[1] == 20u &&
          list.minimumSkillLevel[1] == 7u && list.actionIndices[2] == 255u);
}

int main(void)
{
    test_atari_c560_charge_and_skill_gates();
    return failures != 0;
}
